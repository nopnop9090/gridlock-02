// GRIDLOCK '02 - what the dead do: come, climb, hammer, hold on, bite, scream, charge, preach
#include <algorithm>
#include <cmath>

#include "audio/audio.h"
#include "destruction/destruction.h"
#include "game/snapshot.h"
#include "map/jersey.h"
#include "night/night.h"
#include "night/progress.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "physics/debris.h"
#include "places/beacons.h"
#include "player/player_step.h"
#include "police/police.h"
#include "render/fx.h"
#include "ui/dash.h"
#include "vehicles/car_solid.h"
#include "vehicles/garage.h"
#include "world/events.h"
#include "world/world.h"
#include "zombies/horde.h"

const char *const BIJAN_LINES[] = {"IT KNOWS YOUR STREET.",
                                   "THE BIJAN IS NOT COMING. THE BIJAN IS ARRIVING.",
                                   "It is closer than yesterday.",
                                   "We said the name once. Once.",
                                   "Do not look up when it gets quiet.",
                                   "You will be so ashamed that you ran.",
                                   "THE BIJAN. THE BIJAN. THE BIJAN.",
                                   "It has already been in your apartment.",
                                   "There is no line. There is no waiting. There is only THE BIJAN.",
                                   "Ask the pigeons what they saw. Ask them why they stay.",
                                   "All trains now stop at THE BIJAN.",
                                   "It does not hate you. That would be better.",
                                   "Lock the door. It likes doors.",
                                   "We were the lucky ones."};
const int BIJAN_N = sizeof BIJAN_LINES / sizeof *BIJAN_LINES;

static float toYaw(vec3 d) { return atan2f(d.z, d.x); }

void Horde::state(Zom &a, ZomState s, float span) {
  a.st = s;
  a.t = 0;
  a.span = span;
  a.struck = false;
}

// Where the prey is: hull is the point to go for, gap the metres between that and the zombie's own middle.
vec3 Horde::preyAt(const Zom &a, float &gap, vec3 &hull) const {
  vec3 p = hero.p;
  if (a.prey >= 0) p = life.npc[a.prey].p;
  hull = p;
  if (a.prey == ZT_HERO && hero.veh >= 0) {
    const Vehicle &c = cars.v[hero.veh];
    const VehSpec &s = c.s();
    const vec3 l = c.local(a.p + vec3{0, .6f, 0});
    hull = c.at({clampf(l.x, -s.half.x, s.half.x), clampf(l.y, .2f, 1.4f), clampf(l.z, -s.half.z, s.half.z)});
    p = c.p;
  }
  gap = len(flat(hull - a.p));
  return p;
}

void Horde::hear() {
  for (const Event &e : gEvents.last) switch (e.type) {
      case EV_SHOT: zombies.noise(e.p, 62); break;
      case EV_CRASH: if (e.mag > 3) zombies.noise(e.p, std::min(90.f, 14 + e.mag * 4)); break;
      case EV_HORN: zombies.noise(e.p, 45); break;
      case EV_PROP: zombies.noise(e.p, 24); break;
      case EV_SPLASH: zombies.noise(e.p, 16); break;
      case EV_PED_SCARED: zombies.noise(e.p, 18); break;
      case EV_EXPLODE: {
        zombies.noise(e.p, 130);
        // an exploding car hurts them, unless blast() has already been told about this one
        bool known = false;
        for (const auto &q : told)
          if (gTime - q.w < .2f && gTime >= q.w && len(vec3{q.x, q.y, q.z} - e.p) < 4) known = true;
        if (!known) zombies.blast(e.p, 7.5f, 1, e.by);
        break;
      }
      default: break;
    }
}

// Anything in front that he could get over, or has to break.
bool Horde::obstacle(Zom &a, vec3 d) {
  const float s = a.scale, reach = a.radius() + .45f;
  if (a.legless()) return false;
  int car = -1;
  const vec3 o = a.p + vec3{0, .55f, 0};
  const float tc = carsRay(o, d, reach + .3f, &car);
  if (car >= 0 && tc < reach + .3f && dot(cars.v[car].v, cars.v[car].v) < 1) {  // up on the car
    const vec3 q = a.p + d * (tc + .55f);
    const float y = carsGround(q, a.p.y + 2.3f, nullptr);
    if (y > a.p.y + .4f && y < a.p.y + 2.2f && a.kind != ZK_BRUTE) {
      a.from = a.p;
      a.to = {q.x, y, q.z};
      a.rise = y - a.p.y;
      state(a, ZS_CLIMB, (.55f + .55f * a.rise) * (a.sp > 2.5f ? .6f : 1));
      return true;
    }
    a.car = car;
    return false;
  }
  for (float h : {.62f, 1.0f, 1.4f, 1.85f, 2.3f}) {
    if (h > 1.9f && a.kind == ZK_BRUTE) break;
    if (W.ray(a.p + vec3{0, h * s, 0}, d, reach + .85f, true) < reach + .84f || W.ray(a.p + vec3{0, h * s + .5f, 0}, d, reach + .85f, true) < reach + .84f) continue;
    const vec3 q = a.p + d * (reach + .55f);
    const float y = std::max(W.ground(q.x, q.z, a.p.y + h * s + .06f).y, waterY(q.x, q.z) - 1.35f);
    vec3 b{q.x, y, q.z}, n;
    if (W.collide(b, .22f, .4f, 1.6f, n) && len(flat(b - q)) > .3f) continue;
    a.from = a.p;
    a.to = {q.x, y, q.z};
    a.rise = std::max(h * s - .1f, y - a.p.y);
    state(a, ZS_CLIMB, (.5f + .55f * a.rise) * (a.sp > 2.5f || a.rage > .4f ? .6f : 1));
    return true;
  }
  return false;
}

void Horde::move(Zom &a, vec3 want, float speed, float dt) {
  const bool skate = a.kind == ZK_SKATER;
  a.wallT = std::max(0.f, a.wallT - dt * .5f);
  a.car = -1;
  a.sol = -1;
  const float acc = skate ? 1.6f : a.st == ZS_CHARGE ? 2.2f : a.sp > 2.5f ? 6.f : 5.f;
  if (speed > .01f) {
    const float y = toYaw(want), turn = (skate ? 2.0f : a.st == ZS_CHARGE ? .7f : speed > 2.5f ? 5.5f : 2.6f + a.rage * 2) * dt, e = wrapPi(y - a.yaw);
    a.yaw = wrapPi(a.yaw + clampf(e, -turn, turn));
    a.lean = damp(a.lean, clampf(e * .4f, -.5f, .5f) * smooth(1.5f, 5, a.sp), 6, dt);
    speed *= .30f + .70f * sat(cosf(e) * 1.2f + .2f);
    want = skate || speed > 2.5f || a.st == ZS_CHARGE ? yawDir(a.yaw) : norm(want * .6f + yawDir(a.yaw));
  } else
    a.lean = damp(a.lean, 0, 6, dt);
  // the drag of the bad foot: they do not go evenly
  const float lame = a.legless() ? .65f + .5f * std::max(0.f, sinf(a.phase * 2)) : speed < 2.5f && a.kind != ZK_BRUTE && !skate ? .62f + .55f * std::max(0.f, sinf(a.phase + (a.seed & 1 ? 0.f : PI))) : 1.f;
  vec3 v = want * (speed * lame);
  a.v = damp(flat(a.v), v, acc, dt);
  vec3 p = a.p + a.v * dt, n;
  const float rad = a.radius(), tall = (a.legless() ? .5f : 1.65f) * a.scale;
  int who = -1;
  const vec3 free = p;
  if (W.collide(p, rad, skate ? .22f : .46f, tall, n, -1, &who)) {
    a.sol = who;
    a.wallN = n;
    const float in = dot(a.v, n);
    if (in < 0) a.v -= n * in;
    if (dot(n, want) < -.35f && speed > .1f) a.wallT += dt * 1.5f;
  }
  for (const Vehicle &c : cars.v) {
    if (!c.on || !carNear(c, p, rad + .2f)) continue;
    vec3 m;
    const float d = carBall(c, p + vec3{0, a.legless() ? .3f : .62f, 0}, rad, m);
    if (d <= 0) continue;
    const vec3 f = norm(flat(m) + vec3{1e-5f, 0, 0});
    p += f * std::min(d, .10f);
    a.car = c.id;
    a.wallN = f;
    const float in = dot(a.v, f);
    if (in < 0) a.v -= f * in;
    if (dot(f, want) < -.3f && speed > .1f && len(c.v) < 1.5f) a.wallT += dt * 1.5f;
  }
  (void)free;
  a.p = p;
  const float real = len(flat(a.p - a.was)) / std::max(dt, 1e-4f);
  a.was = a.p;
  a.sp = damp(a.sp, std::min(real, speed * 1.3f + .3f), 10, dt);
  const float st = a.legless() ? .62f : strideOf(a.sp) * (a.kind == ZK_BRUTE ? 1.15f : a.sp < 2.4f ? .80f : 1.f) * a.scale;
  const float ph0 = a.phase;
  a.phase += (a.sp + (a.legless() ? .02f : 0)) * dt * TAU / st;
  if (a.phase > TAU * 512) a.phase -= TAU * 512;
  if ((int)(a.phase / PI) != (int)(ph0 / PI) && dot(a.p - hero.p, a.p - hero.p) < 26 * 26 && !skate) {
    if (a.kind == ZK_BRUTE) {
      noiseAt(SX_THUD, a.p, .55f, .55f);
      if (len(a.p - hero.p) < 12) player.shake = std::max(player.shake, .10f * (1 - len(a.p - hero.p) / 13));
    } else if (r.chance(.5f))
      cry(a.sp > 2.5f ? SX_STEP : SX_Z_SHUFFLE, a.p, .20f + .05f * a.sp, r.r(.8f, 1.15f));
    if (a.lost & (ZL_ARMS | ZL_LEGS) && r.chance(.22f)) splat(a.p + yawDir(a.yaw) * -.2f, r.r(.05f, .15f), .8f);
  }
}

void Horde::fallOrStand(Zom &a, float dt) {
  const float wy = waterY(a.p.x, a.p.z);
  const float g0 = std::max(W.ground(a.p.x, a.p.z, a.p.y + .5f).y, carsGround(a.p, a.p.y + .5f, nullptr));
  const bool wet = g0 < wy - 1.2f && a.p.y < wy + .2f;
  const float g = g0 < wy - 1.35f ? wy - 1.35f : g0;  // in deep water they tread along with the head out
  if (wet && !a.wet) fx.splash({a.p.x, wy, a.p.z}, .6f, a.v + vec3{0, a.vy, 0});
  a.wet = wet;
  if (a.st != ZS_AIR) {
    if (a.p.y > g + .55f) {
      a.vy = 0;
      a.top = a.p.y;
      state(a, ZS_AIR);
    } else
      a.p.y = a.p.y > g ? std::max(g, a.p.y - 3.2f * dt) : damp(a.p.y, g, 22, dt);
    return;
  }
  a.vy -= 9.8f * dt;
  a.p.y += a.vy * dt;
  vec3 p = a.p + a.v * dt, n;
  if (W.collide(p, a.radius(), .3f, 1.5f, n)) a.v = a.v * .4f;
  a.p.x = p.x;
  a.p.z = p.z;
  if (a.p.y > g) return;
  const float fell = a.top - g, hit = -a.vy;
  a.p.y = g;
  a.vy = 0;
  if (wet || g == wy - 1.35f)
    state(a, ZS_ROAM);
  else if (hit > 14.5f) {
    splat(a.p, .8f, 1);
    cry(SX_Z_BONE, a.p, 1, .8f);
    limpen(a, a.v + vec3{0, -3, 0}, r.dir() * 2.f, true);
    a.glow = 0;
  } else if (hit > 6.2f) {
    cry(SX_Z_BONE, a.p, .5f, 1);
    if (hit > 9.5f && r.chance(.5f)) sever(a, r.chance(.5f) ? ZL_SHIN_L : ZL_SHIN_R, {0, 1, 0});
    limpen(a, a.v * .8f + vec3{0, -1, 0}, r.dir() * 1.5f, false);
  } else
    state(a, ZS_ROAM);
  (void)fell;
}

// Ten pairs of hands are worse than one, but not ten times worse: what has just been taken softens what comes next, and leaves him a moment to get away.
void Horde::wound(float d) {
  d /= 1 + 5 * sore;
  sore += d;
  hero.hurt(d);
}

void Horde::strike(Zom &a) {  // the moment the blow lands
  float gap;
  vec3 hull;
  preyAt(a, gap, hull);
  const ZomSpec &s = a.s();
  const vec3 f = yawDir(a.yaw), hand = a.p + vec3{0, (a.legless() ? .35f : 1.2f) * a.scale, 0} + f * (.55f * a.scale);
  const float force = a.kind == ZK_BRUTE ? 14.f : a.kind == ZK_RIOT ? 4.f : 2.2f;
  if (a.prey != ZT_NOBODY && gap < s.reach * 1.25f + (a.kind == ZK_BRUTE ? .3f : 0) && fabsf(hull.y - a.p.y) < 2.1f && dot(norm(flat(hull - a.p) + f * .05f), f) > .2f) {
    const float worn = (a.lost & ZL_ARMS ? .7f : 1) * (1 + .3f * a.rage);
    if (a.prey >= 0) {
      auto &n = life.npc[a.prey];
      life.hit(a.prey, n.p + vec3{0, 1.25f, 0}, f * (a.kind == ZK_BRUTE ? 7.f : n.hp < .5f ? 2.6f : 1.6f) + vec3{0, .3f, 0}, .30f * worn);
      n.by = -1;  // not the player's doing
      bleed(n.p + vec3{0, 1.3f, 0}, f, 1);
      cry(SX_Z_BITE, n.p, .7f, r.r(.9f, 1.1f));
      if (n.rag >= 0 || n.hp <= 0 || (a.prey >= NPC_N && police.a[a.prey - NPC_N].out)) {
        bool known = false;
        for (auto &t : turned) known |= t.npc == a.prey && t.id == n.id;
        if (!known && turned.size() < 24) turned.push_back({a.prey, n.id, r.r(5, 11)});
        state(a, ZS_FEED, r.r(3, 7));
      }
      return;
    }
    if (hero.mode == PM_CAR && hero.veh >= 0) {
      Vehicle &c = cars.v[hero.veh];
      cars.hurt(c.id, hull, f, a.kind == ZK_BRUTE ? .16f : .012f * worn, -1);
      c.v += f * (a.kind == ZK_BRUTE ? 2.6f : .10f) * (1300.f / std::max(300.f, c.s().mass));
      c.w += vec3{f.z, 0, -f.x} * (a.kind == ZK_BRUTE ? .9f : .06f);
      noiseAt(SX_THUD, hull, a.kind == ZK_BRUTE ? 1.f : .55f, r.r(.8f, 1.25f));
      player.shake = std::max(player.shake, a.kind == ZK_BRUTE ? .5f : .07f);
      const uint32_t panes = 1u << VP_GLASS_L | 1u << VP_GLASS_RT | 1u << VP_GLASS_F;
      if (c.broken & panes && len(c.v) < 4 && r.chance(.5f)) {  // through the window
        wound(s.dmg * .45f);
        progress.bitten(s.bite * .3f);
      }
      return;
    }
    if (hero.dead || hero.mode == PM_ENTER) return;
    if (hero.mode == PM_BIKE || hero.mode == PM_BOARD) {  // off with him
      wound(s.dmg * .6f);
      if (len(hero.v) < 9 || a.kind == ZK_BRUTE) player.thrown(hero.v * .4f + f * 2.4f + vec3{0, 1.6f, 0}, {0, 1, 0});
      cry(SX_Z_FLESH, hand, .7f);
      return;
    }
    const bool bite = a.blow == 3;
    wound(s.dmg * worn * (bite ? 1.15f : .8f) * (hero.mode == PM_RAGDOLL ? .6f : 1));
    if (bite) progress.bitten(s.bite);
    cry(bite ? SX_Z_BITE : SX_Z_FLESH, hand, .8f, r.r(.9f, 1.1f));
    bleed(hero.p + vec3{0, 1.2f, 0}, -f, .5f);
    player.shake = std::max(player.shake, a.kind == ZK_BRUTE ? .8f : .28f);
    if (a.kind == ZK_BRUTE)
      player.thrown(f * 6.5f + vec3{0, 3.4f, 0}, {f.z * 2, 0, -f.x * 2});
    else
      player.hv += f * 1.6f;
    return;
  }
  // nobody there, but something in the way
  vec3 at = hand;
  int sol = -1;
  const vec3 o = a.p + vec3{0, .9f * a.scale, 0};
  const float t = W.ray(o, f, a.radius() + .9f * a.scale, true, &sol);
  int car = -1;
  const float tc = carsRay(o, f, t, &car);
  if (car >= 0 && tc < t) {
    at = o + f * tc;
    cars.hurt(car, at, f, a.kind == ZK_BRUTE ? .12f : .008f, -1);
    if (a.kind == ZK_BRUTE) {
      if (cars.v[car].mode != VM_SIM) cars.v[car].mode = VM_SIM;
      cars.v[car].v += f * 4.2f + vec3{0, .8f, 0};
      cars.v[car].w += r.dir() * .7f;
      noiseAt(SX_CRASH, at, .7f, .8f);
    } else
      noiseAt(SX_THUD, at, .4f, r.r(.9f, 1.3f));
  } else if (sol >= 0) {
    at = o + f * t;
    wreckage.hit(at, f, force, sol, -1);
    cry(SX_Z_HAMMER, at, a.kind == ZK_BRUTE ? 1.f : .5f, r.r(.8f, 1.2f));
    if (a.kind == ZK_BRUTE) {
      fx.dust(at, f * -1.f, 1);
      player.shake = std::max(player.shake, .25f * smooth(20, 5, len(hero.p - at)));
    }
  }
}

void Horde::herald(Zom &a, float dt) {
  for (Zom &b : z)
    if (b.walks() && &b != &a && dot(b.p - a.p, b.p - a.p) < 20 * 20) b.rage = std::max(b.rage, .75f);
  const float beat = powf(std::max(0.f, sinf(gTime * 2.3f)) * std::max(0.f, sinf(gTime * 7.9f + 1)), 2);
  if (r.chance(dt * 5)) fx.shine(a.p + vec3{r.r(-5, 5), r.r(1.5f, 4.5f), r.r(-5, 5)}, vec3{.10f, .85f, .30f} * (.4f + beat), 13, r.r(.08f, .35f));
  if (r.chance(dt * 7)) fx.smoke(a.p + vec3{r.r(-.8f, .8f), .1f, r.r(-.8f, .8f)}, {0, .25f, 0}, .9f, .85f, 2.4f);
  sayT -= dt;
  const float d = len(a.p - hero.p);
  if (sayT < 0 && d < 55 && a.st == ZS_ROAM) {
    say(-1);
    sayT = r.r(10, 17);
    cry(SX_Z_HERALD, a.p + vec3{0, 1.8f, 0}, 1.2f, r.r(.92f, 1.04f));
    state(a, ZS_SPEAK, 3.6f);
    debt += 2;
  }
}

void Horde::say(int k) {
  if (k < 0) {
    k = r.i(BIJAN_N);
    if (k == said) k = (k + 1) % BIJAN_N;
  }
  said = k;
  gDash.talk("THE HERALD", BIJAN_LINES[k]);
}

void Horde::voice(Zom &a, float dt) {  // few at a time: a horde is a carpet of its own
  a.voice -= dt * (1 + a.rage);
  if (a.voice > 0) return;
  const float d2 = dot(a.p - hero.p, a.p - hero.p);
  a.voice = r.r(3.f, 9.f) * (1 + alive * .035f);
  if (d2 > 60 * 60 || a.lost & ZL_HEAD) return;
  const bool fem = zomFem(a.dress.body), near = a.prey == ZT_HERO && a.sees;
  const float p = (fem ? 1.28f : 1.f) * r.r(.9f, 1.1f) / a.scale;
  const vec3 m = chest(a);
  if (a.lost & ZL_JAW || a.kind == ZK_BLOATER) cry(SX_Z_GURGLE, m, .75f, p);
  else if (a.kind == ZK_BRUTE) cry(SX_Z_ROAR, m, .8f, r.r(.85f, 1.f));
  else if (a.kind == ZK_RUNNER || a.kind == ZK_SKATER) cry(near ? SX_Z_SCREECH : SX_Z_GROWL, m, .8f, p);
  else cry(near && r.chance(.5f) ? SX_Z_GROWL : SX_Z_GROAN, m, .75f, p);
}

void Horde::feelFire(Zom &a, int i, float dt) {
  if (a.burn <= 0) return;
  a.burn -= dt;
  a.char_ = std::min(1.f, a.char_ + dt * .16f);
  a.rage = std::max(a.rage, .6f);
  const bool wet = a.wet || a.p.y < waterY(a.p.x, a.p.z) - .3f;
  if (wet || gEnv.rain > .7f) a.burn -= dt * (wet ? 30 : 1.5f);
  const float far = dot(a.p - hero.p, a.p - hero.p);
  if (far < 70 * 70 && r.chance(dt * (far < 400 ? 26 : 9))) {
    const Skel k = skelOf(a);
    static const int J[] = {J_CHEST, J_PELVIS, J_HEAD, J_ELL, J_ELR, J_KNL, J_KNR, J_CHEST};
    fx.fire(k.j[J[r.i(8)]], a.v * .5f + vec3{0, 1.3f, 0}, r.r(.20f, .42f) * a.scale, r.r(.35f, .7f));
    if (r.chance(.2f)) fx.smoke(k.j[J_HEAD], {0, 1.6f, 0}, .5f, .9f, 1.6f);
    if (r.chance(.12f)) fx.shine(k.j[J_CHEST], {2.2f, .9f, .22f}, 6, .3f);
  }
  if (r.chance(dt * 2.2f))  // sets others alight
    for (Zom &b : z)
      if (b.walks() && b.burn <= 0 && &b != &a && dot(b.p - a.p, b.p - a.p) < 1.0f && r.chance(.5f)) b.burn = r.r(5, 9);
  if (a.walks() && a.st != ZS_RISE) {
    a.hp -= dt * .24f;
    if (a.hp <= 0) die(i, a.p + vec3{0, 1, 0}, a.v * .2f, WP_MOLOTOV, a.by, false);
  }
}

void Horde::think(Zom &a, int i, float dt) {
  const ZomSpec &s = a.s();
  a.t += dt;
  a.cool -= dt;
  a.trick -= dt;
  a.goalT -= dt;
  a.flinch = damp(a.flinch, {0, 0, 0}, 7, dt);
  a.rage = std::max(0.f, a.rage - dt * .12f);
  feelFire(a, i, dt);
  if (!a.walks()) return;
  if (a.shock > 0) {
    a.shock -= dt;
    a.v = {};
    a.sp = 0;
    if (r.chance(dt * 16)) fx.sparks(chest(a) + r.dir() * .3f, r.dir() * 2.f, 3);
    if (a.st != ZS_RISE && a.st != ZS_AIR && a.st != ZS_DOWN && a.st != ZS_GETUP) {
      if (a.st != ZS_ROAM) state(a, ZS_ROAM);
      return;
    }
  }
  voice(a, dt);
  if (a.kind == ZK_HERALD) herald(a, dt);

  // ---- who it is after
  if ((a.look -= dt) < 0) {
    a.look = r.r(.22f, .45f);
    const vec3 eye = a.p + vec3{0, 1.5f * a.scale, 0}, to = hero.p + vec3{0, 1.1f, 0};
    const float d = len(to - eye);
    a.sees = !hero.dead && d < 48 && W.ray(eye, (to - eye) / std::max(d, .1f), d) > d - .7f;
    if (a.sees && d < 30) a.hunts = true;
    if (a.prey >= 0 && !(life.npc[a.prey].on && life.npc[a.prey].id == a.preyId && life.npc[a.prey].rag < 0 && len(life.npc[a.prey].p - a.p) < 22)) a.prey = ZT_HERO;
    if (hero.dead && a.prey == ZT_HERO) a.prey = ZT_NOBODY;
    if (!hero.dead && a.prey == ZT_NOBODY) a.prey = ZT_HERO;
    if (a.prey < 0 && d > 5 && a.kind != ZK_HERALD && !alone) {  // somebody else is nearer
      float best = std::min(14.f, d * .7f);
      for (int k = 0; k < NPC_ALL; k++) {
        const auto &n = life.npc[k];
        if (!n.on || n.rag >= 0) continue;
        const float e = len(n.p - a.p);
        if (e < best && fabsf(n.p.y - a.p.y) < 2) best = e, a.prey = k, a.preyId = n.id;
      }
    }
  }
  const float rage = 1 + .22f * night.heat + (night.phase == NP_FRENZY ? .18f : 0) + .35f * a.rage + (a.burn > 0 ? .5f : 0);

  switch (a.st) {
    case ZS_RISE:
      a.v = {};
      if (r.chance(dt * 5) && a.t < a.span * .7f && !a.wall) fx.burst(a.p + vec3{r.r(-.3f, .3f), .05f, r.r(-.3f, .3f)}, {0, 1.2f, 0}, 3, .8f, {.13f, .10f, .07f}, .8f, .018f, Fx::DROP, 9.8f, .6f);
      if (a.t >= a.span) state(a, ZS_ROAM);
      return;
    case ZS_AIR: fallOrStand(a, dt); return;
    case ZS_CLIMB: {
      const float k = sat(a.t / a.span), up = smooth(.05f, .70f, k), over = smooth(.45f, 1, k);
      const float peak = std::max(a.to.y, a.from.y + a.rise);
      a.p = {lerp(a.from.x, a.to.x, over), k < .7f ? lerp(a.from.y, peak, up) : lerp(peak, a.to.y, smooth(.7f, 1, k)), lerp(a.from.z, a.to.z, over)};
      a.was = a.p;
      a.v = {};
      if (k >= 1) {
        a.v = norm(flat(a.to - a.from)) * .8f;
        a.wallT = 0;
        state(a, ZS_ROAM);
      }
      return;
    }
    case ZS_FEED:
      a.v = {};
      if (r.chance(dt * 1.2f)) {
        const vec3 q = a.p + yawDir(a.yaw) * .4f + vec3{0, .2f, 0};
        cry(SX_Z_BITE, q, .45f, r.r(.8f, 1.1f));
        bleed(q, {0, .6f, 0}, .5f);
      }
      if (a.t > a.span || (a.sees && len(a.p - hero.p) < 4)) state(a, ZS_ROAM), a.prey = ZT_HERO;
      return;
    case ZS_SPEAK:
    case ZS_SCREAM: {
      a.v = damp(a.v, {0, 0, 0}, 8, dt);
      a.sp = 0;
      a.yaw = wrapPi(a.yaw + clampf(wrapPi(toYaw(hero.p - a.p) - a.yaw), -2 * dt, 2 * dt));
      if (a.st == ZS_SCREAM && !a.struck && a.t > a.span * .16f) {
        a.struck = true;
        cry(SX_Z_SCREAM, chest(a), 1.2f, r.r(.95f, 1.05f));
        zombies.noise(a.p, 85);
        debt += 5;
        for (Zom &b : z)
          if (b.walks() && dot(b.p - a.p, b.p - a.p) < 35 * 35) b.rage = 1, b.hunts = true;
        if (len(hero.p - a.p) < 16) player.shake = std::max(player.shake, .45f);
      }
      if (a.t > a.span) state(a, ZS_ROAM);
      return;
    }
    default: break;
  }

  float gap;
  vec3 hull;
  const vec3 at = preyAt(a, gap, hull);
  const float high = hull.y - a.p.y;
  const vec3 to = norm(flat(hull - a.p) + vec3{1e-4f, 0, 0});
  a.reach = damp(a.reach, a.prey != ZT_NOBODY && (a.sees || a.prey >= 0) && gap < 9 ? sat(1.3f - gap / 9) : 0, 3, dt);

  if (a.st == ZS_THROW) {  // the brute
    a.v = damp(a.v, {0, 0, 0}, 8, dt);
    a.yaw = wrapPi(a.yaw + clampf(wrapPi(toYaw(at - a.p) - a.yaw), -2.4f * dt, 2.4f * dt));
    if (!a.struck && a.t > a.span * .58f) {
      a.struck = true;
      const vec3 o = a.p + vec3{0, 2.5f, 0} + yawDir(a.yaw) * .5f;
      const vec3 aim = hero.p + hero.v * .7f + vec3{0, .9f, 0}, e = aim - o;
      const float T = clampf(len(flat(e)) / 15.f, .35f, 1.7f);
      ZomBit *b = newBit(ZomBit::ROCK, o, e / T + vec3{0, 4.9f * T, 0} + r.dir() * .7f, .24f);
      b->by = -9;
      b->scale = r.r(2.4f, 3.4f);
      cry(SX_Z_ROAR, o, .9f, 1.1f);
      noiseAt(SX_WHOOSH, o, .7f, .7f);
    }
    if (a.t > a.span) state(a, ZS_ROAM);
    fallOrStand(a, dt);
    return;
  }
  if (a.st == ZS_CHARGE) {
    const vec3 f = yawDir(a.yaw);
    move(a, norm(f * 2.f + to), 8.6f, dt);
    if (r.chance(dt * 14)) fx.dust(a.p, f * -1.f + vec3{0, .5f, 0}, .7f);
    if (!a.struck && a.prey == ZT_HERO && gap < 1.5f && fabsf(high) < 1.8f) {
      a.struck = true;
      a.blow = 2;
      strike(a);
    }
    if (a.car >= 0 && !a.struck) {
      Vehicle &c = cars.v[a.car];
      if (c.mode != VM_SIM) c.mode = VM_SIM;
      cars.hurt(c.id, a.p + vec3{0, .8f, 0} + f * .6f, f, .18f, -1);
      c.v += f * (5200.f / std::max(700.f, c.s().mass)) + vec3{0, .9f, 0};
      c.w += vec3{r.r(-.6f, .6f), r.r(-1.2f, 1.2f), r.r(-.6f, .6f)};
      noiseAt(SX_CRASH, a.p, 1, .75f);
      gEvents.push(EV_CRASH, a.p, 8, c.id, -1);
      a.struck = true;
    } else if (a.sol >= 0 && a.wallT > .05f) {
      wreckage.hit(a.p + vec3{0, 1, 0} + f * .7f, f, 24, a.sol, -1);
      cry(SX_Z_HAMMER, a.p, 1, .6f);
      player.shake = std::max(player.shake, .4f * smooth(26, 5, len(hero.p - a.p)));
      a.flinch = -f;
      a.cool = 1.4f;
      state(a, ZS_ROAM);
    }
    for (int k = 0; k < ALL; k++)  // through its own kind as well
      if (Zom &b = z[k]; &b != &a && b.walks() && b.st != ZS_DOWN && b.st != ZS_GETUP && b.st != ZS_RISE && b.kind != ZK_BRUTE && dot(b.p - a.p, b.p - a.p) < 1.1f)
        limpen(b, f * 6.f + r.dir() * 1.5f + vec3{0, 2.5f, 0}, r.dir() * 4.f, false);
    if (a.t > a.span || (a.struck && a.t > .5f)) state(a, ZS_ROAM), a.cool = 1.2f;
    fallOrStand(a, dt);
    return;
  }
  if (a.st == ZS_STRIKE) {
    const bool lunge = a.sp > 1.2f || a.kind == ZK_RUNNER;
    a.yaw = wrapPi(a.yaw + clampf(wrapPi((a.prey == ZT_NOBODY || gap > 3 ? a.yaw : toYaw(hull - a.p)) - a.yaw), -3.2f * dt, 3.2f * dt));
    move(a, yawDir(a.yaw), gap > s.reach * .7f && gap < 3 ? (lunge ? 2.2f : .8f) : 0, dt);
    if (!a.struck && a.t > a.span * .47f) {
      a.struck = true;
      strike(a);
      if (a.st != ZS_STRIKE) return;
    }
    if (a.t > a.span) state(a, ZS_ROAM), a.cool = s.every * r.r(.25f, .7f) / rage;
    fallOrStand(a, dt);
    return;
  }
  if (a.st == ZS_HOLD) {
    if (hero.mode != PM_FOOT || hero.dead || gap > 1.7f || fabsf(high) > 1.2f) {
      state(a, ZS_ROAM);
      a.cool = .8f;
      return;
    }
    a.yaw = wrapPi(a.yaw + clampf(wrapPi(toYaw(at - a.p) - a.yaw), -7 * dt, 7 * dt));
    move(a, to, gap > .62f ? 3.2f : 0, dt);
    if (a.cool < 0) {
      a.cool = 1.25f / rage;
      wound(s.dmg * .55f);
      progress.bitten(s.bite * .6f);
      cry(SX_Z_BITE, chest(a), .8f, r.r(.9f, 1.1f));
      player.shake = std::max(player.shake, .22f);
      bleed(hero.p + vec3{0, 1.3f, 0}, -yawDir(a.yaw), .4f);
    }
    fallOrStand(a, dt);
    return;
  }

  // ---- free to go
  const bool near_ = a.prey != ZT_NOBODY && gap < s.reach + (a.kind == ZK_RUNNER ? .5f : a.kind == ZK_SKATER ? .4f : 0) && high < 1.7f * a.scale && high > -1.5f;
  if (near_ && a.cool < 0 && fabsf(wrapPi(toYaw(hull - a.p) - a.yaw)) < 1.1f) {
    const float u = r.f();
    if (a.prey == ZT_HERO && hero.mode == PM_FOOT && (a.kind == ZK_SHAMBLER || a.kind == ZK_CRAWLER) && u < .26f + .14f * night.heat && holders < 5 && !(a.lost & (ZL_ARM_L | ZL_ARM_R))) {
      state(a, ZS_HOLD);
      a.cool = .7f;
      return;
    }
    if (a.kind == ZK_BLOATER && a.prey == ZT_HERO && u < .30f) {  // it does not mind
      a.hp = 0;
      die(i, chest(a), {0, 0, 0}, -1, -1, false);
      return;
    }
    a.blow = a.legless() ? r.i(2) : u < .30f ? 3 : u < .55f ? 2 : u < .78f ? 0 : 1;
    if (a.kind == ZK_BRUTE) a.blow = 2;
    if (a.lost & (ZL_ARM_L | ZL_FORE_L) && a.blow == 1) a.blow = 0;
    if (a.lost & (ZL_ARM_R | ZL_FORE_R) && a.blow == 0) a.blow = 3;
    if (a.lost & ZL_JAW && a.blow == 3) a.blow = 2;
    state(a, ZS_STRIKE, std::min(1.35f, s.every * .72f) / (.5f + .5f * rage));
    return;
  }
  if (a.prey == ZT_HERO && a.sees && a.trick < 0) {
    if (a.kind == ZK_SCREAMER && gap < 30) {
      a.trick = r.r(9, 15);
      state(a, ZS_SCREAM, 2.1f);
      return;
    }
    if (a.kind == ZK_BRUTE && fabsf(high) < 4) {
      if (gap > 6 && gap < 24 && r.chance(.55f) && fabsf(high) < 1.2f) {
        a.trick = r.r(5, 9);
        cry(SX_Z_ROAR, chest(a), 1.2f, .85f);
        a.yaw = toYaw(to);
        state(a, ZS_CHARGE, 2.8f);
        return;
      }
      if (gap > 9 && gap < 38) {
        a.trick = r.r(4, 8);
        state(a, ZS_THROW, 1.7f);
        return;
      }
    }
    if (a.kind == ZK_SKATER && a.sp > 3) {  // because he can
      a.trick = r.r(2.5f, 6);
      a.vy = 3.6f;
      noiseAt(SX_POP, a.p, .8f);
    }
  }

  // ---- which way
  const bool hot = a.hunts || a.goalT > 0 || a.prey >= 0;
  float want = hot ? s.run : s.walk;
  vec3 dir = to;
  bool lost_ = false;
  float up = 0;
  if (a.prey >= 0) {
    if (gap > 1.2f && a.wallT > .4f) dir = norm(to + cross(to, {0, 1, 0}) * (a.seed & 2 ? 1.4f : -1.4f));
  } else if (hot && a.prey == ZT_HERO && (a.hunts || len(a.goal - hero.p) < 6)) {
    const bool straight = a.sees && gap < 13 && fabsf(high) < 1.3f && a.wallT < .15f;
    if (!straight) {
      float way;
      const vec3 w = zomNav.way(a.p, way, up);
      if (way < ZomNav::FAR && len(w) > .5f)
        dir = w;
      else
        lost_ = true;
    }
  } else if (a.goalT > 0) {
    if (len(flat(a.goal - a.p)) < 2) a.goalT = 0;
    dir = norm(flat(a.goal - a.p) + vec3{1e-4f, 0, 0});
  } else {  // just about: a slow curve, with stops
    const float w = sinf(gTime * .21f + a.seed % 100) + sinf(gTime * .13f + a.seed % 37);
    dir = yawDir(a.yaw + .9f * w);
    if (sinf(gTime * .31f + a.seed % 61) < -.35f) want = 0;
    if (a.wallT > .2f) dir = norm(a.wallN + cross(a.wallN, {0, 1, 0}) * .6f), a.wallT = std::max(a.wallT, .3f);
  }
  if (lost_ && a.wallT > .6f) dir = norm(to + cross(a.wallN, {0, 1, 0}) * (a.seed & 2 ? 1.6f : -1.6f));  // feels its way along the wall
  if (a.kind != ZK_SKATER && a.kind != ZK_HERALD && hot) want *= rage;
  if (a.kind == ZK_RUNNER && hot && !a.sees && gap > 30) want *= .8f;
  if (a.wet) want = std::min(want, .95f);
  if (a.lost & (ZL_SHIN_L | ZL_SHIN_R) || a.legless()) want = std::min(want, 1.15f * rage);
  if (a.prey != ZT_NOBODY && gap < .70f + (a.prey == ZT_HERO && hero.veh >= 0 ? -.2f : 0) && fabsf(high) < 1.5f && a.kind != ZK_SKATER) want = 0, a.yaw = wrapPi(a.yaw + clampf(wrapPi(toYaw(to) - a.yaw), -4 * dt, 4 * dt));
  if (fabsf(high) > 2.4f && gap < 1.5f) want *= .4f;  // stands below him and reaches up
  // ---- barred: over it, or through it
  if (want > .1f && ((a.wallT > .22f) || (up > .5f && a.wallT > .04f))) {
    if (a.kind != ZK_BRUTE && a.kind != ZK_BLOATER && a.kind != ZK_SKATER && obstacle(a, dir)) return;
    if (a.kind == ZK_SKATER && a.wallT > .5f && a.sp < 1) {  // stuck with the board: leaves it
      ZomBit *b = newBit(ZomBit::BOARD, a.p + vec3{0, .12f, 0}, {r.r(-1, 1), 1, r.r(-1, 1)}, .06f);
      b->q = qaxis({0, 1, 0}, -a.yaw);
      a.kind = ZK_RUNNER;
    }
    if (a.cool < 0 && (a.sol >= 0 || a.car >= 0) && (hot || a.kind == ZK_BRUTE) && gap < 40 && a.wallT > .4f) {
      a.yaw = toYaw(-flat(a.wallN));
      a.blow = r.i(3);
      state(a, ZS_STRIKE, std::min(1.35f, s.every * .72f));
      a.wallT = .25f;
      return;
    }
  }
  move(a, dir, want, dt);
  if (a.kind == ZK_SKATER && a.vy > 0) {  // the hop is only seen, he does not leave the ground for long
    a.rise += dt;
    if (a.rise > .62f) {
      a.vy = 0;
      a.rise = 0;
      noiseAt(SX_LAND, a.p, .7f);
    }
  }
  fallOrStand(a, dt);
}

void Horde::apart(float) {
  static int list[ALL];
  int n = 0;
  for (int i = 0; i < ALL; i++)
    if (z[i].walks() && z[i].st != ZS_DOWN && z[i].st != ZS_GETUP && z[i].st != ZS_CLIMB && z[i].st != ZS_RISE) list[n++] = i;
  for (int i = 0; i < n; i++)
    for (int k = i + 1; k < n; k++) {
      Zom &a = z[list[i]], &b = z[list[k]];
      const float dx = b.p.x - a.p.x, dz = b.p.z - a.p.z, rr = (a.radius() + b.radius()) * 1.12f, d2 = dx * dx + dz * dz;
      if (d2 > rr * rr || fabsf(a.p.y - b.p.y) > 1.4f) continue;
      const float d = sqrtf(d2) + 1e-4f, e = (rr - d) * .22f, ma = a.s().mass, mb = b.s().mass, f = mb / (ma + mb);
      const vec3 u = d2 > 1e-6f ? vec3{dx / d, 0, dz / d} : vec3{1, 0, 0};
      a.p -= u * (e * f);
      b.p += u * (e * (1 - f));
    }
  if (hero.mode != PM_FOOT || hero.dead) return;
  for (int i = 0; i < n; i++) {
    Zom &a = z[list[i]];
    const vec3 d = flat(a.p - hero.p);
    const float l = len(d), rr = a.radius() + .26f;
    if (l > rr || l < 1e-3f || fabsf(a.p.y - hero.p.y) > 1.4f) continue;
    const float heavy = sat(a.s().mass / 150);
    a.p += d / l * ((rr - l) * (1 - .6f * heavy));
    vec3 q = hero.p - d / l * ((rr - l) * .55f * heavy), nn;
    W.collide(q, .29f, .43f, 1.62f, nn);
    hero.p.x = q.x;
    hero.p.z = q.z;
  }
}

void Horde::traffic(float) {  // cars, motorcycles, and whatever else rolls into them
  static int near_[VEH_MAX];
  int n = 0;
  for (const Vehicle &c : cars.v)
    if (c.on && dot(c.v, c.v) > 1.2f && dot(c.p - hero.p, c.p - hero.p) < 90 * 90) near_[n++] = c.id;
  for (int q = 0; q < n; q++) {
    Vehicle &c = cars.v[near_[q]];
    for (int i = 0; i < ALL; i++) {
      Zom &a = z[i];
      if (!a.on || a.st == ZS_ASH || !carNear(c, a.p, .7f)) continue;
      if (a.st >= ZS_DEAD || a.st == ZS_DOWN) {  // over what already lies there
        if (a.spill >= 0 && len(flat(a.p - c.p)) < c.s().half.x && r.chance(.03f) && len(c.v) > 3) {
          bleed(a.p + vec3{0, .15f, 0}, norm(c.v), .9f);
          cry(SX_Z_FLESH, a.p, .5f, .7f);
        }
        continue;
      }
      vec3 m;
      float d = 0;
      for (float h : {.35f, .8f, 1.3f}) {
        if (h > .5f && a.legless()) break;
        d = std::max(d, carBall(c, a.p + vec3{0, h * a.scale, 0}, a.radius(), m));
        if (d > 0) break;
      }
      if (d <= 0) continue;
      const vec3 f = norm(flat(m) + vec3{1e-5f, 0, 0}), cv = carVel(c, a.p);
      const float close = dot(cv - a.v, f), mc = std::max(120.f, c.s().mass), ms = a.s().mass, share = ms / (ms + mc);
      if (close < 2.6f) continue;
      const vec3 at_ = a.p + vec3{0, .8f * a.scale, 0};
      const int by = c.driver == DR_PLAYER ? 0 : c.driver;
      c.v -= flat(cv) * std::min(.75f, share * (a.kind == ZK_BRUTE ? 1.7f : 1.15f));  // it costs speed
      if (c.s().cls == VC_CAR)
        cars.hurt(c.id, at_, -f, std::min(.10f, .0016f * close * (ms / 70)), by);
      else if (close > 6 && c.driver == DR_PLAYER && r.chance(.35f + .03f * close))
        player.thrown(hero.v * .7f + vec3{0, 2.5f, 0}, cross(vec3{0, 1, 0}, norm(hero.v)) * 2.f);
      if (c.driver == DR_PLAYER) player.shake = std::max(player.shake, std::min(.6f, close * .035f));
      noiseAt(close > 9 ? SX_CRASH : SX_THUD, at_, std::min(1.f, close * .06f), 1.25f);
      cry(SX_Z_BONE, at_, std::min(1.f, .2f + close * .05f), r.r(.8f, 1.1f));
      const vec3 dv = f * (close * .75f) + flat(cv) * .35f + vec3{0, 1.2f + close * .16f, 0};
      bleed(at_, norm(dv), std::min(3.f, .5f + close * .13f));
      for (int k = 0; k < (int)(close * .22f); k++) splat(a.p + flat(cv) * r.r(.02f, .16f), r.r(.10f, .34f), .9f);
      if (a.kind == ZK_BRUTE && close < 13) {
        a.hp -= close * .16f;
        a.flinch = f;
        if (a.hp <= 0) die(i, at_, dv, -1, by, false);
        else if (close > 8) limpen(a, dv * .5f, r.dir() * 1.5f, false);
        continue;
      }
      if (close > 15 && zombies.gore > 1)
        for (int w : {ZL_ARM_L, ZL_LEG_R, ZL_ARM_R, ZL_LEG_L})
          if (r.chance((close - 13) * .045f)) sever(a, w, dv);
      a.by = by;
      if (close > 7.5f || a.legless() || a.hp < close * .1f) {
        a.hp = 0;
        die(i, at_, dv * 1.0f, -1, by, false);
        if (a.rag >= 0 && close > 7) rag[a.rag].start(a.limp, dv, cross(vec3{0, 1, 0}, f) * -(1.f + close * .25f), -1, 1 / 60.f);
      } else {
        a.hp -= close * .1f;
        limpen(a, dv, cross(vec3{0, 1, 0}, f) * -(1.f + close * .2f), false);
      }
    }
  }
  if (hero.mode == PM_BOARD && len(hero.v) > 3.2f)  // on the skateboard: whoever is fast enough knocks them over, once or twice
    for (int i = 0; i < ALL; i++) {
      Zom &a = z[i];
      if (!a.walks() || a.st == ZS_DOWN || a.st == ZS_GETUP || a.st == ZS_RISE) continue;
      const vec3 d = a.p - hero.p;
      if (fabsf(d.y) > 1.1f || len(flat(d)) > .62f || dot(flat(d), hero.v) < 0) continue;
      const float v = len(hero.v);
      const vec3 f = norm(flat(hero.v));
      bleed(a.p + vec3{0, 1, 0}, f, .8f);
      cry(SX_Z_BONE, a.p, .8f);
      if (v > 6.5f && a.kind != ZK_BRUTE && a.kind != ZK_BLOATER)
        limpen(a, f * (v * .7f) + vec3{0, 1.8f, 0}, cross(vec3{0, 1, 0}, f) * 2.f, false), player.shake = std::max(player.shake, .3f);
      else {
        player.thrown(hero.v * .5f + vec3{0, 1.8f, 0}, cross(vec3{0, 1, 0}, f) * 2.f);
        if (a.s().mass < 150) limpen(a, f * (v * .5f) + vec3{0, 1, 0}, {0, 0, 0}, false);
        break;
      }
    }
}

void Horde::pry(float dt) {  // at the doors of a car that does not get away: sooner or later one of them opens
  if (hero.mode != PM_CAR || hero.veh < 0 || hero.dead) {
    pull = 0;
    return;
  }
  Vehicle &c = cars.v[hero.veh];
  int n = 0;
  vec3 from;
  float best = 1e9f;
  for (const Zom &a : z) {
    if (!a.walks() || a.prey != ZT_HERO || a.legless() || (a.st != ZS_ROAM && a.st != ZS_STRIKE) || dot(a.p - c.p, a.p - c.p) > 36) continue;
    float gap;
    vec3 hull;
    preyAt(a, gap, hull);
    if (gap > .95f * a.scale || fabsf(hull.y - a.p.y) > 1.8f) continue;
    n += a.kind == ZK_BRUTE ? 3 : 1;
    const float side = fabsf(c.local(a.p).x);  // the one closest to a door gets him
    if (side < best) best = side, from = a.p;
  }
  const uint32_t panes = 1u << VP_GLASS_L | 1u << VP_GLASS_RT;
  if (n && len(c.v) < 3) pull += dt * .065f * std::min(n, 6) * (c.broken & panes ? 1.7f : 1.f);
  else pull = std::max(0.f, pull - dt * .4f);
  if (pull > .3f) gDash.hint("DRIVE. They have the door", .15f);
  if (pull < 1) return;
  pull = 0;
  const vec3 f = norm(flat(from - c.p) + vec3{1e-3f, 0, 0});
  noiseAt(SX_DOOR, c.p, 1, .8f);
  noiseAt(SX_GLASS, c.p, .6f);
  cry(SX_Z_GROWL, from, 1);
  wound(.06f);
  player.thrown(f * 3.6f + vec3{0, 1.4f, 0}, {f.z, 0, -f.x});
  player.shake = std::max(player.shake, .5f);
}

void Horde::grab(float dt) {  // hands on him: each one slows him down, three hold him
  pry(dt);
  holders = 0;
  for (Zom &a : z) holders += a.on && a.st == ZS_HOLD;
  if (!holders || hero.mode != PM_FOOT) {
    mash = 0;
    held = std::max(0.f, held - dt);
    return;
  }
  const float k = holders >= 3 ? .02f : holders == 2 ? .35f : .62f;
  const float v = len(flat(player.hv)), top = 4.2f * k;
  if (v > top) player.hv = player.hv * (top / v);
  held += dt;
  gDash.hint("[E] [E] [E]  Get them OFF", .15f);
  if (!gKeys.act) return;
  gKeys.act = false;
  mash++;
  player.shake = std::max(player.shake, .12f);
  if (mash < 2 + 2 * std::min(3, holders)) return;
  mash = 0;
  snd.play(SX_SWING, .8f, 0, .7f);
  snd.play(SX_SHOUT, .6f);
  for (Zom &a : z)
    if (a.on && a.walks() && len(a.p - hero.p) < 1.9f && a.st != ZS_RISE && a.st != ZS_DOWN && a.st != ZS_GETUP) {
      const vec3 f = norm(flat(a.p - hero.p) + vec3{1e-3f, 0, 0});
      if (a.kind != ZK_BRUTE && a.kind != ZK_RIOT && r.chance(.55f))
        limpen(a, f * 3.4f + vec3{0, 1.2f, 0}, cross(vec3{0, 1, 0}, f) * 1.6f, false);
      else {
        a.flinch = f;
        a.v = f * 3.f;
        state(a, ZS_ROAM);
        a.cool = 1.6f;
      }
    }
}
