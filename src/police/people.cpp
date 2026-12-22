// GRIDLOCK '02 - police and gangsters on foot
#include "police/people.h"

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "world/solids.h"
#include "world/world.h"
#include "world/events.h"
#include "people/skeleton.h"
#include "people/gait.h"
#include "people/looks.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "render/fx.h"
#include "ui/dash.h"
#include "vehicles/car_solid.h"
#include "people/ragdoll.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "physics/debris.h"
#include "ai/streets.h"
#include "people/walk_net.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "police/police.h"
#include "player/player.h"
#include "player/player_step.h"

// ---- police and gangsters: how they act (what they are is in police/police.h) ----
float pilotRisk(int slot, vec3 &p, vec3 &v) {
  if (slot > NPC_ALL) return -1;
  if (slot == NPC_ALL) {
    if (hero.mode != PM_FOOT && hero.mode != PM_BOARD && hero.mode != PM_RAGDOLL) return 0;
    p = hero.p;
    v = hero.v;
    return .45f;
  }
  const auto &n = life.npc[slot];
  if (!n.on) return 0;
  p = n.p;
  v = n.rag >= 0 ? vec3{0, 0, 0} : n.v;
  return n.rag >= 0 ? .7f : .32f;
}

// ---- people -----------------------------------------------------------------
int Police::person(int role, vec3 p, float yaw, int weapon, int un) {
  for (int k = 0; k < LAW_N; k++)
    if (!a[k].on) {
      Actor n;
      n.on = true;
      n.role = role;
      n.id = 20000 + (++ids % 9000);
      n.p = p;
      n.p.y = W.ground(p.x, p.z, p.y + .8f).y;
      n.yaw = yaw;
      n.dir = yawDir(yaw);
      n.weapon = weapon;
      n.unit = un;
      n.hp = role == AR_SWAT ? 1.1f : .6f;
      n.fire = r.r(.4f, 1.3f);
      n.phase = r.r(0, 6);
      n.job = Actor::HUNT;
      n.hostile = true;
      n.look = roleLook(RL_COP, r);
      if (role == AR_SWAT) {
        n.look.hatT = 7;
        n.look.hat = n.look.top = rgb(0x14161a);
        n.look.pants = rgb(0x181a1f);
        n.look.topT = 5;
        n.look.top = rgb(0x1d2025);
        n.look.top2 = rgb(0x0c0d10);
        n.look.wear = WR_BELT;
        n.look.baggy = 1.3f;
        n.look.shoeT = 2;
        n.look.shoe = rgb(0x0e0e10);
        n.look.glasses = true;
        n.look.belly = 0;
      }
      a[k] = n;
      auto &o = life.npc[NPC_N + k];
      o = {};
      o.on = true;
      o.id = n.id;
      o.p = n.p;
      o.yaw = yaw;
      dress(k, n.look);
      return k;
    }
  return -1;
}

void Police::dress(int k, const Look &l) { a[k].look = life.npc[NPC_N + k].look = faces[a[k].id & 63] = l; }

int Police::thug(vec3 p, float yaw, int weapon, const Look &k, bool hostile, float hp) {
  int i = person(AR_THUG, p, yaw, weapon);
  if (i < 0) return -1;
  dress(i, k);
  a[i].hostile = hostile;
  a[i].job = hostile ? Actor::HUNT : Actor::BEAT;
  a[i].hp = hp;
  return NPC_N + i;
}

void Police::drop(int k) {
  Actor &n = a[k];
  if (n.rag >= 0) ragOf[n.rag] = -1;
  n.on = false;
  n.rag = -1;
  life.npc[NPC_N + k].on = false;
}

void Police::say(Actor &n, const char *s, float t) {
  if (n.sayT > 0) return;
  n.say = s;
  n.sayT = t;
  if (len(n.p - hero.p) < 30) noiseAt(SX_SHOUT, n.p + vec3{0, 1.6f, 0}, .5f, n.look.fem ? 1.5f : r.r(.86f, 1.05f));
}

// Somebody strikes or shoots one of them. dmg 0..1 of an ordinary man's health.
void Police::hit(int k, vec3 at, vec3 dv, float dmg) {
  Actor &n = a[k];
  if (!n.on) return;
  n.struck = gTime;
  n.hp -= dmg;
  n.react = 1;
  n.hold = 0;
  n.duck = 0;
  if (n.role == AR_THUG && !n.hostile) {
    n.hostile = true;
    n.job = Actor::HUNT;
  }
  if (n.hp <= 0 && !n.out) {
    n.out = true;
    if (n.unit >= 0) u[n.unit].t = 0;
    n.unit = -1;
  }
  if (n.rag < 0 && (n.out || len(dv) > (n.role == AR_SWAT ? 6.f : 3.4f))) {
    for (int i = 0; i < RAG_ALL - RAG_N; i++)
      if (ragOf[i] < 0) {
        n.rag = i;
        ragOf[i] = k;
        rag[i].start(walkSkel(n.p, n.yaw, n.phase, n.sp, 0, 0, false, n.look, n.id), n.v);
        break;
      }
    if (n.rag < 0) {
      n.stun = 1.2f;
      if (n.out) n.downT = .01f;
    }
  }
  if (n.rag >= 0) {
    Ragdoll &g = rag[n.rag];
    if (g.upT >= 0) g.start(g.skel(n.look), {0, 0, 0});
    g.hit(at, dv);
  } else {
    n.v += flat(dv) * .5f;
    n.stun = std::max(n.stun, .28f + .1f * len(dv));
    n.swing = -1;
  }
}

vec3 Police::outOfCars(vec3 p, float r) {
  for (auto &c : cars.v) {
    if (!c.on || fabsf(c.p.x - p.x) > 7 || fabsf(c.p.z - p.z) > 7 || !carNear(c, p, r)) continue;
    vec3 l = c.local(p), h = c.s().half;
    if (l.y > c.s().cy + h.y || l.y < -1.6f || fabsf(l.x) > h.x + r || fabsf(l.z) > h.z + r) continue;
    float x = h.x + r - fabsf(l.x), z = h.z + r - fabsf(l.z);
    if (x < z)
      l.x += sgn(l.x) * x;
    else
      l.z += sgn(l.z) * z;
    vec3 q = c.at(l);
    p.x = q.x;
    p.z = q.z;
  }
  return p;
}

// Which way to walk to get on in direction d: straight on, or along whatever stands in the way.
vec3 Police::course(Actor &n, vec3 d, float L) {
  vec3 o = n.p + vec3{0, .75f, 0};
  auto open = [&](vec3 w, float l) { return W.ray(o, w, l, true) >= l && carsRay(o, w, l) >= l; };
  if (open(d, L)) {
    n.turn = 0;
    return d;
  }
  const int s0 = n.turn ? n.turn : open(turned(d, .9f), 2.6f) ? 1 : -1;
  for (float g : {.5f, .95f, 1.4f, 1.9f, 2.5f})
    for (int s : {s0, -s0}) {
      if (s != s0 && n.turn) continue;
      vec3 w = turned(d, g * s);
      if (open(w, 1.5f)) {
        n.turn = s;
        return w;
      }
    }
  n.turn = -s0;
  return -d;
}

void Police::go(Actor &n, vec3 to, float sp, float dt, bool face) {
  vec3 e = flat(to - n.p), w{0, 0, 0};
  float l = len(e);
  if (l > .12f && sp > 0 && n.stun <= 0) {
    if ((n.probe -= dt) <= 0) {
      n.probe = .12f;
      n.dir = course(n, e / l, std::min(l, 3.2f));
    }
    w = n.dir * std::min(sp, l * 4);
  }
  n.v = lerp(flat(n.v), w, 1 - expf(-7 * dt));
  vec3 q = n.p + n.v * dt, nn;
  for (int i = 0; i < LAW_N; i++)
    if (a[i].on && !a[i].out && &a[i] != &n) {
      vec3 s = flat(q - a[i].p);
      float m = len(s);
      if (m < .62f && m > .01f) q += s * ((.62f - m) * .12f / m);
    }
  W.collide(q, .3f, .45f, 1.6f, nn);
  q = outOfCars(q, .3f);
  n.v = slower(flat(q - n.p) / dt, 9);
  q.y = n.p.y;
  float g = W.ground(q.x, q.z, n.p.y + .5f).y;
  q.y = g > n.p.y ? g : std::max(g, n.p.y - 7 * dt);
  n.p = q;
  n.sp = len(n.v);
  n.phase += n.sp * dt * TAU / strideOf(n.sp);
  if (face && n.sp > .3f) n.yaw = lerpAng(n.yaw, atan2f(n.v.z, n.v.x), 1 - expf(-9 * dt));
}

// ---- fighting ---------------------------------------------------------------
// Where to aim: at his chest, or at the car he sits in, or at one of its tyres.
vec3 Police::mark(bool tyre) {
  if (hero.veh < 0 || hero.mode != PM_CAR) return hero.p + vec3{0, hero.mode == PM_RAGDOLL ? .3f : hero.mode == PM_BIKE ? 1.0f : 1.15f, 0};
  const Vehicle &c = cars.v[hero.veh];
  return tyre ? c.at(wheelHub(c.kind, 2 + r.i(2), c.susp[2], nullptr)) : c.at({r.r(-.6f, .5f), c.s().cy + .25f, 0});
}

bool Police::lineFree(vec3 o, vec3 to, int self) {
  vec3 d = to - o;
  float L = len(d);
  d = d / std::max(L, .1f);
  if (!W.clear(o, to)) return false;
  for (int i = 0; i < NPC_ALL; i++) {
    const auto &n = life.npc[i];
    if (!n.on || i == self) continue;
    vec3 e = n.p + vec3{0, 1, 0} - o;
    float t = dot(e, d);
    if (t < .3f || t > L - .4f) continue;
    e -= d * t;
    if (e.x * e.x + e.z * e.z < .2f && fabsf(e.y) < 1.1f) return false;
  }
  int c = -1;
  float t = carsRay(o, d, L, &c);
  return t > L - 1.5f || c == hero.veh;
}

void Police::shoot(int k) {
  Actor &n = a[k];
  const bool smg = n.weapon == WP_SMG, tyre = hero.stars() >= 4 && n.role != AR_THUG && r.chance(.35f);
  vec3 to = mark(tyre), f = yawDir(n.yaw), o = eye(n) + f * .62f + vec3{-f.z, 0, f.x} * .14f - vec3{0, .14f, 0};
  float d = len(to - o), hv = len(hero.riding() ? hero.v * .5f : hero.v),
        ok = lerp(.42f, .10f, sat((d - 4) / 26)) *
             (hv > 5      ? .5f
              : hv > 2.5f ? .75f
                          : 1) *
             (smg ? .62f : 1) * (n.shots == 0 ? .25f : 1) *
             (dot(norm(flat(n.p - hero.p)), norm(flat(hero.look) + vec3{1e-3f, 0, 0})) < .3f ? .5f : 1);  // from behind his back they seldom hit
  n.shots++;
  n.flash = .05f;
  n.kick = 1;
  vec3 e = norm(to - o), sd{-e.z, 0, e.x};
  if (!r.chance(ok)) to += sd * (r.r(.5f, 1.3f) * (r.chance(.5f) ? 1 : -1)) + vec3{0, r.r(-.1f, .7f), 0};
  e = norm(to - o);
  noiseAt(smg ? SX_SMG : SX_SHOT, o, .75f, r.r(.9f, 1.02f));
  fx.flash(o + e * .2f, e);
  gEvents.push(EV_SHOT, o, 1, NPC_N + k, n.role == AR_THUG ? DR_GANG : DR_COP);
  float t = player.bullet(o, e, 70, (smg ? .13f : .22f) * (hero.mode == PM_CAR ? .5f : 1.f), n.role == AR_THUG ? DR_GANG : DR_COP, NPC_N + k);
  if (tyre && hero.veh >= 0)
    for (int w = 0; w < 4; w++)
      if (len(o + e * t - cars.v[hero.veh].at(wheelHub(cars.v[hero.veh].kind, w, .4f, nullptr))) < .5f && r.chance(.3f)) puncture(hero.veh, w);
}

// Fists, a bat or a nightstick: two at a time come close, the others wait around him.
void Police::brawl(int k, vec3 h, float d, float dt) {
  Actor &n = a[k];
  const bool bat = n.weapon != WP_FISTS;
  const float reach = bat ? 1.35f : 1.0f;
  n.aim = damp(n.aim, 0, 10, dt);
  vec3 e = norm(flat(h - n.p) + vec3{1e-3f, 0, 0});
  if (n.swing >= 0) {
    float at = n.blow == 0 ? .09f : n.blow == 1 ? .13f : n.blow == 2 ? .19f : .26f, t0 = n.swing;
    n.swing += dt;
    go(n, n.p + e * std::max(0.f, d - .8f), 2.4f, dt, false);
    if (t0 < at && n.swing >= at && d < reach + .45f && fabsf(hero.p.y - n.p.y) < 1.1f && !hero.dead && hero.mode != PM_CAR) {
      float hurt = bat ? .085f : n.blow == 2 ? .06f : .035f;
      hero.hurt(hurt * (n.role == AR_THUG ? 1.f : .8f));
      hurtT = 0;
      player.shake = std::max(player.shake, .16f);
      snd.play(SX_PUNCH, .8f, 0, bat ? .8f : r.r(.95f, 1.1f));
      gEvents.push(EV_PUNCH, h + vec3{0, 1.3f, 0}, 1, PED_HERO, n.role == AR_THUG ? DR_GANG : DR_COP);
      if (bat && r.chance(.22f) && hero.mode == PM_FOOT) player.thrown(e * 3.4f + vec3{0, .8f, 0});
    }
    if (n.swing > (bat ? .62f : n.blow == 2 ? .48f : .34f)) {
      n.swing = -1;
      n.fire = !bat && n.blow < 2 && r.chance(.6f) ? .05f : r.r(.55f, 1.5f);
      n.blow = bat ? 4 : n.fire < .1f ? n.blow + 1 : 0;
    }
    return;
  }
  const bool mine = melee < 2;
  if (d < 6) melee += mine;
  vec3 ring = h - turned(e, sinf(gTime * .35f + k * 2.4f) * 1.0f) * (mine ? reach * .85f : 2.7f);
  n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-(d < 4 ? 9 : 0) * dt));
  go(n, d > 4 ? h : ring, d > 4 ? (n.role == AR_THUG ? 5.4f : 5.7f) : mine ? 3 : 1.8f, dt, d > 4);
  if (d < 3) n.fire -= dt;
  if (mine && d < reach + .3f && n.fire <= 0 && n.stun <= 0) {
    n.swing = 0;
    n.blow = bat ? 4 : n.blow > 2 ? 0 : n.blow;
    snd.play(SX_SWING, .4f, 0, bat ? .8f : 1.1f);
  }
}

void Police::shootout(int k, vec3 h, float d, float dt) {
  Actor &n = a[k];
  const int most[] = {1, 1, 2, 3, 3, 4};
  const float R = n.weapon == WP_SMG ? 20.f : 16.f;
  vec3 e = norm(flat(h - n.p) + vec3{1e-3f, 0, 0});
  const bool ready = n.sees && d < R * 1.7f && n.stun <= 0;
  n.aim = damp(n.aim, ready && n.duck <= 0 ? 1.f : 0.f, 9, dt);
  n.duck -= dt;
  if ((n.think -= dt) <= 0) {  // a new place to stand: behind a car, a step aside, or closer
    n.think = r.r(1.1f, 2.3f);
    n.block = -1;
    const vec3 m = mark(), tall{0, 1.38f, 0};
    n.post = n.p + e * (d > R * .8f ? 4.f : d < 5 ? -3.f : 0.f);
    auto clearAt = [&](vec3 q) { return lineFree(q + tall + norm(m - q - tall) * .5f, m, NPC_N + k); };
    if (!clearAt(n.post) || r.chance(.6f))
      for (int i = 0; i < 6; i++) {
        vec3 q = n.p + turned(e, ((i + n.id) & 1 ? 1.4f : -1.4f)) * (1.2f + i * .9f) + e * r.r(-1.5f, 1.5f);
        if (len(q - h) > 4 && clearAt(q)) {
          n.post = q;
          break;
        }
      }
    float best = 9;
    if (n.job != Actor::POST)
      for (auto &c : cars.v)
        if (c.on && c.id != hero.veh && c.s().cls == VC_CAR && len(c.v) < .5f && !c.wrecked && len(c.p - n.p) < 14) {
          vec3 w = norm(flat(c.p - h)), q = c.p + w * (fabsf(dot(w, c.fwd())) * c.s().half.x + fabsf(dot(w, c.right())) * c.s().half.z + .55f) +
                                            turned(w, PI / 2) * ((k % 4 - 1.5f) * .95f);
          float g = len(flat(q - n.p)), x = len(flat(q - h));
          if (g < best && x > 5 && x < R * 1.2f && clearAt(q)) {
            best = g;
            n.post = q;
            n.block = c.id;
          }
        }
  }
  const bool shelter = n.block >= 0 && len(flat(n.post - n.p)) < .7f;
  n.crouch = damp(n.crouch, shelter && n.duck > 0 ? 1.f : ready && n.sp < .5f ? .28f : 0.f, 6, dt);
  if (!n.sees || d > R * 1.4f) {
    if (n.job == Actor::POST)
      go(n, n.p, 0, dt);
    else
      go(n, h, n.role == AR_SWAT ? 5.0f : 5.6f, dt);
    return;
  }
  n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-10 * dt));
  go(n, n.job == Actor::POST ? n.p : n.post, len(flat(n.post - n.p)) > 3 ? 4.6f : 1.7f, dt, false);
  vec3 m = mark();
  n.pitch = damp(n.pitch, atan2f(m.y - eye(n).y + .1f, std::max(1.f, d)), 9, dt);
  n.at = m;
  n.fire -= dt;
  if (n.aim > .85f && n.fire <= 0 && shooters < most[std::min(5, hero.stars())] + (n.role == AR_THUG) && !hero.dead && !hero.busted &&
      hero.mode != PM_RAGDOLL) {
    n.open = lineFree(eye(n) - vec3{0, .24f, 0}, m, NPC_N + k);
    if (!n.open) {
      n.fire = .4f;
      n.think = std::min(n.think, .15f);
      return;
    }
    shoot(k);
    if (n.weapon == WP_SMG && ++n.blow % 4)
      n.fire = .11f;
    else {
      n.fire = r.r(.95f, 1.7f);
      if (n.block >= 0 && r.chance(.5f)) n.duck = r.r(.9f, 1.7f);
    }
  }
  if (n.fire < 1.0f && n.aim > .5f && n.open) shooters++;
}

// His round: along the pavement, now and then a stop to look about. Never over the road, and never standing in it.
void Police::stroll(Actor &n, float d, float dt) {
  const auto &net = life.net;
  auto off = [&](int i) {
    const auto &q = net.link[i];
    return len(flat(n.p - q.p - q.d * clampf(dot(n.p - q.p, q.d), 0, q.len)));
  };
  if (n.block < 0 || n.block >= (int)net.link.size() || off(n.block) > 9) {
    n.block = net.find(n.p, 40);
    if (n.block < 0) {
      go(n, n.p, 0, dt);
      return;
    }
  }
  const auto *q = &net.link[n.block];
  float s = dot(n.p - q->p, q->d);
  if (s > q->len - 1.2f) {
    int b = q->rev, c = 0;
    for (int o : net.node[q->b].out)
      if (o != q->rev && net.link[o].kind != WalkNet::CROSS && r.i(++c) == 0) b = o;
    n.block = b;
    q = &net.link[b];
    s = std::max(0.f, dot(n.p - q->p, q->d));
  }
  n.beat -= dt;
  if (n.beat < -9) n.beat = off(n.block) < 2.5f && q->kind != WalkNet::CROSS ? r.r(4, 14) : -5;
  go(n, n.beat > 0 ? n.p : q->p + q->d * std::min(q->len, s + 2.5f) + WalkNet::side(q->d) * lerp(q->lo, q->hi, .3f + .4f * ((n.id & 7) / 7.f)), 1.25f, dt);
  if (n.beat > 0 && d < 12) {
    vec3 e = flat(hero.p - n.p);
    n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-3 * dt));
  }
}

void Police::act(int k, float dt) {
  Actor &n = a[k];
  auto &o = life.npc[NPC_N + k];
  n.t += dt;
  n.react = std::max(0.f, n.react - dt * 1.5f);
  n.stun = std::max(0.f, n.stun - dt);
  n.kick = damp(n.kick, 0, 14, dt);
  n.flash -= dt;
  if ((n.sayT -= dt) <= 0) n.say = nullptr;
  vec3 h = hero.p;
  float d = len(h - n.p);
  if (n.rag >= 0) {
    Ragdoll &g = rag[n.rag];
    g.step(dt);
    n.p = g.p[0];
    n.p.y = W.ground(n.p.x, n.p.z, n.p.y + .2f).y;
    n.v = {0, 0, 0};
    n.sp = 0;
    if (n.out) {
      n.downT += dt;
      if (n.downT > 6 && (n.downT > 45 || ::unseen(n.p, 18))) {
        drop(k);
        return;
      }
    } else {
      if (g.upT < 0 && g.settled()) g.rise();
      if (g.standing()) {
        n.p = g.foot;
        n.yaw = g.yaw;
        ragOf[n.rag] = -1;
        n.rag = -1;
        n.stun = .2f;
      }
    }
  } else if (n.out) {
    n.downT += dt;
    n.sp = 0;
    if (n.downT > 45 || (n.downT > 6 && ::unseen(n.p, 18))) {
      drop(k);
      return;
    }
  } else {
    const bool law = n.role != AR_THUG, wantd = law ? hero.heat > 0 : n.hostile;
    const float hv = len(flat(hero.v));
    n.lost += dt;
    if ((k + tick) % 22 == 0) {
      n.sees = d < (law ? 32.f + 4 * hero.stars() : 60.f) && W.clear(eye(n), h + vec3{0, 1.1f, 0});
      if (n.sees) {
        n.lost = 0;
        bool odd = hero.riding() && hero.veh >= 0 && known != cars.v[hero.veh].gen + 1;
        if (law && wantd && (!odd || d < 14 || unseen < 1)) spotted();
      }
    }
    if (d > 115 && ::unseen(n.p, 30)) {
      drop(k);
      return;
    }
    // a car bearing down on him: out of the way
    bool dodge = false;
    if (hero.riding() && hero.veh >= 0 && hv > 6 && d < 22 && (n.id & 3)) {
      vec3 f = norm(flat(hero.v)), e = flat(n.p - h);
      float al = dot(e, f), sd = dot(e, vec3{-f.z, 0, f.x});
      if (al > 0 && al < hv * .85f && fabsf(sd) < 1.9f) {
        dodge = true;
        n.probe = 0;
        go(n, n.p + vec3{-f.z, 0, f.x} * (sd < 0 ? -3.f : 3.f), 6.2f, dt);
        n.aim = damp(n.aim, 0, 8, dt);
      }
    }
    if (dodge) {
    } else if (n.job == Actor::FLEE) {
      const vec3 bad = n.hostile ? h : n.post;
      go(n, n.p + norm(flat(n.p - bad) + vec3{.01f, 0, 0}) * 8.f, 5.9f, dt);
      if (len(n.p - bad) > 50 && ::unseen(n.p, 30)) {
        drop(k);
        return;
      }
    } else if (n.job == Actor::BOARD || (law && !wantd && n.unit >= 0 && (n.beat -= dt) <= 0)) {
      Squad &m = u[std::max(0, n.unit)];
      const Vehicle *c = n.unit >= 0 && m.on && cars.v[m.car].on && cars.v[m.car].gen == m.gen ? &cars.v[m.car] : nullptr;
      n.aim = damp(n.aim, 0, 8, dt);
      n.crouch = damp(n.crouch, 0, 8, dt);
      if (!c || c->wrecked || c->driver == DR_PLAYER) {
        n.unit = -1;
        n.job = law ? Actor::HUNT : Actor::BEAT;
      } else {
        vec3 q = c->s().door;
        if (k & 1) q.z = -q.z;
        q = c->at(q);
        float l = len(flat(q - n.p));
        go(n, q, wantd ? 5.8f : 1.9f, dt);
        if (l < .7f) {
          m.crew++;
          m.still = 0;
          snd.play(SX_DOOR, .3f);
          drop(k);
          return;
        }
        if (n.t > 14 && (l > 60 || ::unseen(n.p, 30))) {
          drop(k);
          return;
        }
      }
    } else if (!wantd || hero.dead || hero.busted) {  // nothing to do: walk the round, or stand and watch
      n.aim = damp(n.aim, 0, 5, dt);
      n.crouch = damp(n.crouch, 0, 5, dt);
      n.hold = 0;
      if (law && n.job == Actor::HUNT) n.job = Actor::BEAT;
      if (law && n.unit >= 0 && len(flat(n.post - n.p)) > 1.2f && !hero.busted)
        go(n, n.post, 1.7f, dt);
      else if (!law || n.unit >= 0 || hero.busted) {
        go(n, n.p, 0, dt);
        if (d < 9) {
          vec3 e = flat(h - n.p);
          n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-2 * dt));
        }
      } else
        stroll(n, d, dt);
    } else {
      const int st = law ? hero.stars() : 0;
      const bool deadly = n.gun() && (law ? st >= 3 || (armed > 0 && st >= 2) : true), moving = hero.riding() && hv > 5.5f;
      vec3 to = n.sees || !law || unseen < 1.5f ? h : last;
      Squad *m = n.unit >= 0 ? &u[n.unit] : nullptr;
      if (m && m->on && n.job == Actor::HUNT && ((moving && d > 14) || d > 60)) {
        n.job = Actor::BOARD;
        n.t = 0;
      }
      if (law && n.job == Actor::POST && d < 9 && !moving) n.job = Actor::HUNT;
      if (!law && n.hp < .22f && n.hp > 0 && n.job != Actor::FLEE && (n.id & 1)) {
        n.job = Actor::FLEE;
        say(n, "I'm outta here!");
      }
      const bool down = hero.mode == PM_RAGDOLL || hero.hp < .22f, grab = law && (!deadly || (down && d < 7)) && !(fought > 0 && !down && hero.mode != PM_CAR);
      if (law && !deadly && !grab) {
        int w = n.weapon;
        n.weapon = WP_BAT;
        brawl(k, h, d, dt);
        n.weapon = w;
      } else if (!grab && (deadly || !law)) {
        if (n.gun()) {
          if (n.sees && n.sayT < -4 && r.chance(.004f)) say(n, law ? (r.chance(.5f) ? "Drop the weapon!" : "Police! Get down!") : "Smoke him!");
          shootout(k, to, d, dt);
        } else
          brawl(k, h, d, dt);
      } else {  // the arrest: catch up with him, take hold, keep hold
        vec3 q = to + flat(hero.v) * std::min(d / 8, .8f);
        const bool car = hero.riding() && hero.veh >= 0;
        if (car) {
          const Vehicle &c = cars.v[hero.veh];
          vec3 dr = c.s().door;
          dr.z = (c.local(n.p).z < 0 ? -1.f : 1.f) * (fabsf(dr.z) - .25f);
          q = c.at(dr);
        }
        float l = len(flat(q - n.p));
        n.aim = damp(n.aim, n.sees && d < 12 && l > .9f ? .9f : 0.f, 6, dt);
        n.crouch = 0;
        n.pitch = 0;
        n.at = mark();
        if (moving && d > 9)
          go(n, n.p, 0, dt);
        else
          go(n, q,
             (l < 2 ? 4.5f : 5.9f) * (car      ? 1.f
                                      : st < 2 ? lerp(.92f, .70f, smooth(5, 14, fmodf(n.t, 22)))
                                      : st < 3 ? lerp(1.f, .76f, smooth(8, 14, fmodf(n.t, 24)))
                                               : 1.f),
             dt, l > 1.4f);  // nobody runs flat out for ever
        if (l < 5) {
          vec3 e = flat(h - n.p);
          n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-9 * dt));
        }
        if (d < 16 && n.sees && n.sayT < -5) say(n, car ? "Out of the car! Now!" : r.chance(.5f) ? "Freeze! Police!" : "Stop right there!");
        const float lim = car ? 1.1f : 1.25f;
        if (l < lim && fabsf(h.y - n.p.y) < 1.3f && n.stun <= 0) {
          const float h0 = n.hold;
          n.hold += dt * (hv < 1.5f ? 1.f : hv < 4.3f ? st < 2 ? .2f : hv > 3.2f ? .3f : .6f : -.8f);
          if (static int told = 0; h0 < .15f && n.hold >= .15f && told < 4) {
            told++;
            gDash.hint("Keep moving or you get cuffed", 1.6f);
          }
          if (n.hold > (car ? st < 2 ? 2.6f : st < 3 ? 2.f : 1.5f : st < 2 ? 1.4f : 1.15f) * grip) bust();
        } else
          n.hold = std::max(0.f, n.hold - dt * 2);
      }
    }
  }
  o.p = n.p;
  o.v = n.v;
  o.yaw = n.yaw;
  o.sp = n.sp;
  o.rag = n.rag >= 0 ? RAG_N + n.rag : n.out ? RAG_N : -1;
  o.say = n.say;
  o.sayT = std::max(0.f, n.sayT);
  o.react = n.react;
}

void Police::bust() {
  if (hero.busted || hero.dead) return;
  hero.busted = true;
  hero.deadT = 0;
  gEvents.push(EV_BUSTED, hero.p);
  snd.play(SX_DOOR, .8f, 0, 1.6f);
}
