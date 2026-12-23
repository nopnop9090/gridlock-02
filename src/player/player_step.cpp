// GRIDLOCK '02 - the player: knocked about, one tick, his picture
#include "player/player_step.h"

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/mesh.h"
#include "render/gpu_mesh.h"
#include "render/view.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "ui/canvas.h"
#include "map/jersey.h"
#include "world/solids.h"
#include "world/world.h"
#include "world/events.h"
#include "people/skeleton.h"
#include "people/skinning.h"
#include "people/skater_pose.h"
#include "people/gait.h"
#include "people/poses.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "render/fx.h"
#include "vehicles/car_solid.h"
#include "people/ragdoll.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "physics/bike.h"
#include "physics/bike_air.h"
#include "vehicles/riders.h"
#include "skate/skater.h"
#include "skate/skater_step.h"
#include "player/player.h"
#include "night/night.h"
#include "night/progress.h"
#include "weapons/blast.h"
#include "weapons/hold.h"
#include "weapons/models.h"

// ---- knocked about ----------------------------------------------------------
void Player::limp(const Input &in, float dt) {
  rag.slam = 0;
  rag.step(dt);
  rag.slam = std::min(rag.slam, 2 + 1.25f * fabsf(hero.v.y) + .4f * len(flat(hero.v)));
  if (rag.upT < 0) {
    hero.p = rag.p[J_PELVIS] - vec3{0, .13f, 0};
    hero.v = rag.vel();
    if (rag.slam > 9 && shake < .3f && !hero.dead) {
      hero.hurt((rag.slam - 9) * .035f);
      rag.slam = 0;
      shake = std::max(shake, .5f);
      snd.play(SX_BAIL, .7f);
    }
    vec3 up = rag.p[J_CHEST] - rag.p[J_PELVIS];
    if (len(flat(up)) > .1f) hero.yaw = lerpAng(hero.yaw, atan2f(up.z, up.x), 1 - expf(-3 * dt));
    if (hero.dead) return;
    bool hurry = false;
    for (int k = K_UP; k <= K_MANUAL; k++) hurry |= in.hit[k];
    float wy = waterY(hero.p.x, hero.p.z);
    if (rag.wet && rag.t > 1 && wy - W.ground(hero.p.x, hero.p.z, hero.p.y + .5f).y > 1.1f) {
      hero.p.y = wy - 1.3f;
      loc = moved(rag.raw(), hero.p, hero.yaw, {0, 0, 0}, 0);
      vy = 0;
      swim0();
      return;
    }
    if (rag.settled() || (hurry && rag.t > .9f && len(hero.v) < 1.2f)) {
      rag.rise();
      hero.yaw = rag.yaw;
      if (!roomAt(rag.foot)) rag.foot = freeNear(rag.foot, rag.foot.y + .8f);
    }
    return;
  }
  hero.v = {0, 0, 0};
  hero.p = damp(hero.p, rag.foot, 6, dt);
  hero.yaw = rag.yaw;
  bool go_ = len(wish(in)) > .1f;
  if (rag.standing() || (go_ && rag.upT > 1.02f)) {
    vec3 f = rag.foot;
    float y = rag.yaw;
    Skel k = moved(rag.skel(look), f, y, {0, 0, 0}, 0);
    toFoot(f, y);
    loc = k;
    blend(.2f);
    if (!roomAt(hero.p)) shift(freeNear(hero.p, hero.p.y + 1));
  }
}

const Player::Refuge &Player::refuge(vec3 p, bool law) {
  static const Refuge H[] = {{{-77.6f, .14f, -888}, -PI * .5f, "ST. CLEMENT'S HOSPITAL"},
                             {{1836.5f, .14f, 961}, -PI * .5f, "EAST RIVER HOSPITAL"},
                             {{977.6f, .14f, 345}, -PI * .5f, "MIDTOWN GENERAL"},
                             {{-1549, 40, -180}, 0, "PALISADE HOSPITAL"}},
                      P[] = {{{176, .14f, -541.4f}, 0, "18TH PRECINCT"},
                             {{176, .14f, 902.6f}, 0, "14TH PRECINCT"},
                             {{1408, .14f, -313.4f}, 0, "17TH PRECINCT"},
                             {{-1729, 40, -180}, 0, "PALISADE HEIGHTS POLICE"}};
  const Refuge *t = law ? P : H;
  int b = 0;
  for (int i = 1; i < 4; i++)
    if (len(t[i].p - p) < len(t[b].p - p)) b = i;
  return t[b];
}

void Player::ending(float dt) {
  hero.deadT += dt;
  if (hero.dead && hero.mode != PM_RAGDOLL && hero.mode != PM_CAR) thrown(hero.v * .6f);
  if (hero.mode == PM_CAR) {
    cars.v[hero.veh].in = VehCtl();
    cars.v[hero.veh].in.brk = .6f;
  }
  fadeT = smooth(2.9f, 3.7f, hero.deadT);
  if (hero.deadT < 3.9f) return;
  bool law = hero.busted;
  const Refuge &q = refuge(hero.p, law);
  if (hero.veh >= 0) {
    Vehicle &c = cars.v[hero.veh];
    c.driver = DR_NONE;
    c.in = VehCtl();
    c.in.hand = true;
  }
  if (hero.mode == PM_ENTER) stopEnter();
  hero.dead = hero.busted = false;
  hero.deadT = 0;
  hero.hp = 1;
  hero.armor = 0;
  hero.heat = 0;
  hero.stamina = 1;
  hero.cash -= std::min(hero.cash / 2, std::max(100L, std::min(500L, hero.cash / 10)));
  arsenal.died(lostNight || night.on());
  lostNight = false;
  if (night.on()) {  // he wakes up in the morning, not as good as new
    night.died();
    progress.medkits /= 2;
    hero.hp = std::min(.5f, progress.cap());
  } else
    hero.hp = progress.cap();
  progress.use = -1;
  W.stream(q.p, {0, 0, 0}, true);
  vec3 p = freeNear(q.p, q.p.y + 1.2f);
  toFoot(p, q.yaw);
  board = true;
}

void Player::events() {
  for (auto &e : gEvents.last) {
    if (e.type == EV_BAIL && hero.veh >= 0 && e.who == hero.veh) {
      vec3 u = gBikes[hero.veh].fling * .95f;
      const int car = gBikes[hero.veh].over;
      thrown(u + vec3{0, (car < 0 ? 1.5f : 3.4f) + std::min(3.f, e.mag * .08f), 0},
             cross(vec3{0, 1, 0}, norm(flat(u) + yawDir(hero.yaw) * .01f)) * std::min(6.f, e.mag * .35f));
      rag.over = car;
    } else if (e.type == EV_CRASH && hero.veh >= 0 && e.who == hero.veh) {
      Vehicle &c = cars.v[hero.veh];
      const float jolt = e.mag * (c.s().mass > 4000 ? .55f : 1);
      shake = std::max(shake, sat(jolt / 16));
      if (jolt > 8) hero.hurt((jolt - 8) * .008f);
      if (hero.mode == PM_CAR && jolt > 27 && dot(c.local(e.p), vec3{1, 0, 0}) > 0) {
        c.broken |= 1u << VP_GLASS_F;
        sk = headFirst(seated(c, look), c.right());
        fx.shards(c.at({c.s().half.x * .3f, c.s().cy + c.s().half.y * .6f, 0}), c.fwd() * 6, 40);
        thrown(c.fwd() * (e.mag * .62f) + vec3{0, 3.6f, 0}, c.right() * -2.5f);
      }
    } else if (e.type == EV_PUNCH && e.who == PED_HERO && !hero.dead) {
      hero.hurt(e.mag * .02f);
      shake = std::max(shake, sat(e.mag * .12f));
      if (e.mag > 4 && hero.veh < 0) thrown(norm(flat(hero.p - e.p)) * (e.mag * .9f) + vec3{0, .8f, 0});
    } else if (e.type == EV_JACK && e.by > 0 && e.who == hero.veh && hero.mode == PM_CAR) {
      Vehicle &c = cars.v[hero.veh];
      float s = sgn(dot(e.p - c.p, c.right()));
      thrown(c.v + c.right() * (3.2f * s) + vec3{0, .9f, 0});
    } else if (e.type == EV_EXPLODE) {
      vec3 d = hero.p + vec3{0, .8f, 0} - e.p;
      float l = len(d);
      bool in_ = hero.veh >= 0 && e.who == hero.veh;
      if (in_) {
        hero.hurt(3);
        thrown(vec3{r.r(-2, 2), 6, r.r(-2, 2)}, r.dir() * 4);
      } else if (e.who != WHO_BLAST && l < 9 && hero.mode != PM_CAR) {
        float k = 1 - l / 9;
        hero.hurt(k * 1.1f);
        shake = std::max(shake, k);
        if (k > .2f) thrown(norm(d) * (4 + 9 * k) + vec3{0, 3 * k, 0}, r.dir() * 5);
      }
    }
  }
}

void Player::aboard(const Input &in) {  // while skating: watch for the keys that end it, and for traffic
  if (in.hit[K_ENTER] && sinceMode > .25f && (sk8.st == SK_GROUND || sk8.st == SK_BAIL)) {
    hero.p = sk8.pos;
    int i = canEnter();
    if (i >= 0) {
      if (sk8.st == SK_BAIL) {
        offBail();
        return;
      }
      leaveBoard();
      beginEnter(i);
      return;
    }
  }
  deckBuf = in.hit[K_BOARD] && sinceMode > .05f ? .9f : deckBuf - DT;
  if (deckBuf > 0 && sinceMode > .25f) {
    if (sk8.st == SK_GROUND) {
      leaveBoard();
      return;
    }
    if (sk8.st == SK_BAIL) {
      offBail();
      return;
    }
  }
  if (sk8.st == SK_BAIL || sk8.fade < .5f) return;
  for (auto &c : cars.v) {
    if (c.id == sk8.tow || !carNear(c, sk8.pos, .5f)) continue;
    for (float h : {.35f, 1.f}) {
      vec3 at = sk8.pos + vec3{0, h, 0}, n;
      float d = carBall(c, at, .26f, n);
      if (d <= 0) continue;
      vec3 f = flat(n);
      if (len(f) < .3f) f = flat(sk8.pos - c.p);
      f = norm(f);
      vec3 cv = carVel(c, at);
      if (sk8.st == SK_AIR) {
        vec3 l = c.local(sk8.pos);
        const float top = c.at({clampf(l.x, -c.s().half.x, c.s().half.x), bodyTop(c.kind, clampf(l.x + .3f, -c.s().half.x, c.s().half.x)), l.z}).y;
        if (c.up().y > .7f && ((n.y > .55f && sk8.vel.y < cv.y + .5f) || top - sk8.pos.y < .34f)) {
          sk8.pos.y = std::max(sk8.pos.y, std::min(top, sk8.pos.y + .34f));
          sk8.hop(c, cv);
          break;
        }
      }
      float close = dot(cv - sk8.vel, f), own = dot(cv, f);
      if (close > 4 && own > 2.6f) {
        hero.hurt(std::max(0.f, close - 5) * .03f);
        gEvents.push(EV_PED_HIT, at, close, -2, c.driver);
        snd.play(SX_CRASH, .4f, 0, 1.2f);
        thrown(f * (own * 1.05f) + vec3{0, 1.4f + own * .15f, 0}, cross(f, vec3{0, 1, 0}) * -(1 + own * .2f));
        return;
      }
      sk8.pos += f * std::min(d, .15f);
      float vn = dot(sk8.vel - cv, f);
      if (vn < -SLAM) {
        sk8.bail(c.s().cls == VC_CAR ? "Hit a car!" : "Hit a bike!");
        return;
      }
      if (vn < 0) sk8.vel -= f * (vn * 1.15f);
      if (sk8.st != SK_GROUND) continue;
      const float d1 = wrapPi(atan2f(sk8.vel.z, sk8.vel.x) - sk8.yaw), v1 = len(flat(sk8.vel));
      if (vn < -.3f && v1 > .5f && fabsf(d1) < 1.4f)
        sk8.yaw += d1 * .25f;
      else if (in.down[K_UP] && v1 < .8f) {
        float a = wrapPi(atan2f(f.z, f.x) - sk8.yaw);
        a -= sgn(a) * std::min(fabsf(a), .95f);
        sk8.yaw += clampf(a * 3, -3.2f, 3.2f) * DT;
      }
    }  // the body turns the board along its side, as a wall does
    if (sk8.st == SK_AIR) {
      vec3 l = c.local(sk8.pos);
      if (fabsf(l.x) < c.s().half.x && fabsf(l.z) < c.s().half.z && l.y > bodyTop(c.kind, l.x)) sk8.over = c.kind;
    }
  }
}

void Player::offBail() {
  Skel k = sk8.sk;
  vec3 v = (sk8.rp[0] - sk8.rq[0]) / DT;
  sk = k;
  for (int i = J_SOL; i < J_N; i++) sk.j[i] = sk.j[PARENT[i]];
  sk8.cb = Combo();
  rag.start(sk, v);
  rag.t = 1;
  mode(PM_RAGDOLL);
  board = true;
}

void Player::step(const Input &in, float dt) {
  clock += dt;
  sinceMode += dt;
  shake = damp(shake, 0, 5, dt);
  ignoreT = std::max(0.f, ignoreT - dt);
  visY = damp(visY, 0, 15, dt);
  dip = damp(dip, 0, 7, dt);
  slide = damp(slide, {0, 0, 0}, 9, dt);
  fadeT = std::max(0.f, fadeT - dt * 1.4f);
  lookBack = in.down[K_V];
  if (closing >= 0 && (closeT -= dt) < 0) {
    Vehicle &c = cars.v[closing];
    if (hero.veh == closing || target == closing || !c.on || fabsf(c.door) < .01f)
      closing = -1;
    else {
      c.door = sgn(c.door) * std::max(0.f, fabsf(c.door) - dt * 4);
      if (fabsf(c.door) < .02f) {
        c.door = 0;
        snd.play(SX_DOOR, .35f);
      }
    }
  }
  if (alarm.t > 0 && alarm.id >= 0) {
    Vehicle &c = cars.v[alarm.id];
    alarm.t -= dt;
    bool on = fmodf(alarm.t, .8f) < .4f && alarm.t > 0 && c.driver < 0;
    if (c.gen == alarm.gen && c.driver < 0)
      c.lights = on ? VL_LEFT | VL_RIGHT | VL_HORN : 0;
    else
      alarm.id = -1;
  }
  events();
  static const Input none;
  const bool over = hero.dead || hero.busted;
  const Input &k = over ? none : in;
  if (over) {
    ending(dt);
  }
  if (hero.mode == PM_BOARD) {
    nearVeh = -1;
    aboard(k);
    if (hero.mode == PM_BOARD) return;
  }
  if (hero.mode == PM_FOOT)
    onFoot(k, dt);
  else if (hero.mode == PM_SWIM)
    swimming(k, dt);
  else if (hero.mode == PM_ENTER)
    entering(k, dt);
  else if (hero.riding())
    driving(k, dt);
  else if (hero.mode == PM_RAGDOLL)
    limp(k, dt);
  if (hero.mode != PM_BOARD) pose(dt);
}

// ---- the picture of him -----------------------------------------------------
BodyIn Player::standing(float dt) {  // everything he does on his own two feet, in the world
  const vec3 b = base(), F = yawDir(hero.yaw), U{0, 1, 0};
  Move m;
  m.phase = phase;
  m.speed = len(hv);
  m.lean = lean;
  m.acc = acc;
  m.crouch = std::max(sneaking ? .8f : 0, dip);
  if (aiming && m.speed > .1f) m.dir = wrapPi(atan2f(hv.z, hv.x) - hero.yaw);
  const float grip = hero.weapon ? 1.f : 0;
  arm.dir = arm.up = {0, 0, 0};
  auto armed = [&](BodyIn &o) {  // both hands where the weapon wants them
    HoldIn h;
    h.w = held();
    h.aim = isAimed(h.w) ? aimW : 0;
    h.dir = aimDir;
    h.F = F;
    h.kick = kick;
    h.work = arm.work;
    h.reload = arm.reload;
    h.busy = quick ? 0 : busy;
    h.phase = phase;
    h.speed = m.speed;
    h.clock = clock;
    h.cock = cock;
    h.toss = tossT;
    holdWeapon(o, h, arm.dir, arm.up);
  };
  if (act == A_CLIMB || act == A_VAULT || act == A_FENCE) {
    float sc;
    const float u = climbT(sc);
    PoseKey k = act == A_VAULT ? mirrored(keyAt(CL_VAULT, u)) : keyAt(CL_CLIMB, u);
    if (act == A_FENCE) {
      PoseKey a = keyAt(CL_CLIMB, u * 1.25f), v = keyAt(CL_VAULT, lerp(.25f, 1, smooth(.5f, 1, u)));
      k = mixKey(a, v, smooth(.50f, .62f, u));
    }
    const float beat = hero.p.y * 5.5f;
    if (sc < 1) {
      k = keyAt(CL_CLIMB, .2f);
      k.v[KP_LY] = .16f + .20f * sinf(beat);
      k.v[KP_RY] = .16f - .20f * sinf(beat);
      k.v[KP_LX] = k.v[KP_RX] = .22f;
    }
    BodyIn o = poseBody(b, hero.yaw, k, look);
    vec3 e = lg.car >= 0 ? cars.v[lg.car].at(lg.edge) : lg.edge, rt = cross(F, U);
    float w = act == A_VAULT ? smooth(.05f, .2f, u) * smooth(.75f, .55f, u)
                             : smooth(.02f, .14f, u) * smooth(act == A_FENCE ? .72f : .84f, act == A_FENCE ? .6f : .7f, u);
    if (sc < 1) {
      w = 1;
      for (int q = 0; q < 2; q++)
        reachTo(o, q, vec3{e.x, b.y + 1.66f + (q ? .20f : -.20f) * sinf(beat), e.z} + rt * (q ? .20f : -.20f) - F * .02f,
                -F * .4f + rt * (q ? .6f : -.6f) - U * .4f, 1);
    } else
      for (int q = 0; q < 2; q++)
        if (act != A_VAULT || q == 1)
          reachTo(o, q, e + rt * (q ? .20f : -.20f) + F * .05f + U * .035f, -F * .4f + rt * (q ? .6f : -.6f) - U * .4f, w, F * .02f - U * .07f);
    return o;
  }
  if (act == A_ROLL) return poseBody(b, hero.yaw, keyAt(CL_ROLL, actT), look);
  if (act == A_LAND) {
    PoseKey k = keyAt(CL_LAND, actT / actD * CL_LAND.len());
    return poseBody(b, hero.yaw, k, look, grip);
  }
  if (act == A_HIT && clip) {
    BodyIn o = poseBody(b, hero.yaw, keyAt(*clip, actT), look, 1);
    if (clip == &CL_BAT && !blade) {
      vec3 rt = cross(F, U);
      float a = lerp(-2.6f, 2.2f, smooth(.10f, .34f, actT));
      a = lerp(a, 1.2f, smooth(.36f, .6f, actT));
      vec3 t = norm(F * (sinf(a + 1.2f) * .9f) - rt * cosf(a + 1.2f) + U * lerp(.75f, .15f, smooth(.1f, .22f, actT)));
      reachTo(o, 0, o.haR + (o.haL - o.haR) * .12f, -U - rt, 1);
      gripAlong(o, 1, t);
      gripAlong(o, 0, t);
    }
    if (clip == &CL_BAT && blade) swingWeapon(o, hero.weapon, combo, actT / actD, F, arm.dir, arm.up);
    if (clip == &CL_KICK && twoHands(hero.weapon)) armed(o);
    return o;
  }
  if (act == A_AIR) {
    static const PoseKey rise = {{0,     0,    .93f, .08f, .10f, 0,     .1f,  -.1f, .20f,  .20f, .09f, -.5f,
                                  -.12f, .05f, .10f, -.9f, .24f, -.16f, .14f, .10f, -.26f, .18f, .05f}},
                         drop = {
                             {0, 0, .94f, -.02f, .14f, 0, 0, 0, .16f, .10f, .13f, .1f, -.06f, .16f, .14f, -.3f, .16f, .08f, .34f, .14f, .06f, .36f, -.35f}};
    PoseKey k = mixKey(rise, drop, smooth(2.5f, -2.5f, vy));
    float fl = smooth(-6, -11, vy);
    for (int q = 0; q < 2; q++) {
      float a = clock * 9 + q * PI;
      k.v[(q ? KP_BX : KP_AX)] += .22f * fl * cosf(a);
      k.v[(q ? KP_BY : KP_AY)] += .22f * fl * sinf(a);
      k.v[q ? KP_RX : KP_LX] += .14f * fl * sinf(a);
    }
    BodyIn o = poseBody(b, hero.yaw, k, look, grip);
    if (held() > WP_BAT) armed(o);
    return o;
  }
  if (progress.use >= 0 && act == A_MOVE && len(hv) < 1.2f) return poseBody(b, hero.yaw, keyAt(CL_WATCH, .45f + .55f * sinf(progress.use * 2.1f)), look, grip);
  if (idleClip >= 0 && act == A_MOVE && !twoHands(hero.weapon)) return poseBody(b, hero.yaw, keyAt(idler(), actT), look, grip);
  BodyIn o = moveBody(b, hero.yaw, m, look, clock);
  float gl = 0, gr = 0;
  if (ground && plat < 0) {
    auto at = [&](vec3 q) { return clampf(W.ground(q.x, q.z, hero.p.y + .36f).y - hero.p.y, -.30f, .36f); };
    gl = at(o.anL);
    gr = at(o.anR);
  }
  footL = damp(footL, gl, 20, dt);
  footR = damp(footR, gr, 20, dt);
  o.anL.y += footL;
  o.toeL.y += footL;
  o.anR.y += footR;
  o.toeR.y += footR;
  o.pelvis.y += std::min(0.f, std::min(footL, footR)) * .85f;
  o.haL.y += std::min(0.f, std::min(footL, footR)) * .85f;
  o.haR.y += std::min(0.f, std::min(footL, footR)) * .85f;  // each foot finds its own stair or slope
  if (slope.y < .72f && ground) {
    o.pelvis += U * -.16f;
    o.spine = norm(o.spine - flat(slope) * .35f);
    for (int q = 0; q < 2; q++) (q ? o.haR : o.haL) += U * .28f + cross(F, U) * (q ? .24f : -.24f);
  }
  const bool bare = len(o.pmR) < .1f;
  if (held() > WP_FISTS && bare) armed(o);
  if (aimW > .02f && !isAimed(held())) {  // fists or a club up
    PoseKey g = keyAt(CL_JAB, 0);
    BodyIn e = poseBody(b, hero.yaw, g, look, 1);
    if (!twoHands(hero.weapon)) {
      o.haL = lerp(o.haL, e.haL, aimW);
      o.haR = lerp(o.haR, e.haR, aimW);
      o.pmL = e.pmL;
      o.pmR = e.pmR;
    }
    o.look = norm(aimDir);
  }
  if (hero.busted) {
    BodyIn e = poseBody(b, hero.yaw, keyAt(CL_HANDSUP, .5f), look);
    float w = smooth(0, .4f, hero.deadT);
    o.haL = lerp(o.haL, e.haL, w);
    o.haR = lerp(o.haR, e.haR, w);
    o.elbL = e.elbL;
    o.elbR = e.elbR;
  }
  return o;
}

BodyIn Player::swimmer() const {  // crawl when he is going somewhere, treading water when he is not
  const vec3 b = base();
  float v = sat(len(flat(hv)) / 1.2f), a = phase;
  if (act == A_CLIMB || act == A_FENCE) return BodyIn();
  PoseKey k = {};
  float s = sinf(a), c = cosf(a), tread = clock * 4;
  float *q = k.v;
  q[KP_X] = -.10f * v;
  q[KP_Y] = lerp(.88f, 1.26f, v);
  q[KP_TILT] = lerp(.12f, 1.38f, v);
  q[KP_BEND] = lerp(.05f, -.14f, v);
  q[KP_HTW] = .16f * s * v;
  q[KP_STW] = -.42f * c * v;
  q[KP_SIDE] = 0;
  float kl = sinf(a * 3) * .13f, wl = .5f + .5f * sinf(tread);
  q[KP_LX] = lerp(.08f - .16f * wl, -.86f, v);
  q[KP_LY] = lerp(.10f + .16f * wl, 1.10f + kl, v);
  q[KP_LZ] = lerp(.16f + .12f * wl, .09f, v);
  q[KP_LP] = lerp(-.4f, -2.7f, v);
  q[KP_RX] = lerp(.08f - .16f * (1 - wl), -.86f, v);
  q[KP_RY] = lerp(.26f - .16f * wl, 1.10f - kl, v);
  q[KP_RZ] = lerp(.28f - .12f * wl, .10f, v);
  q[KP_RP] = q[KP_LP];
  q[KP_LOOK] = lerp(.05f, -.25f, v);
  auto arm = [&](int o, float t) {
    float up = sinf(t), fw = cosf(t);
    q[o] = lerp(.26f + .06f * sinf(tread * 1.3f + o), up > 0 ? -.10f - .22f * up : .16f - .30f * up, v);
    q[o + 1] = lerp(-.16f, .12f + .42f * fw, v);
    q[o + 2] = lerp(.30f + .10f * cosf(tread * 1.3f), .10f + .12f * std::max(0.f, up), v);
  };
  arm(KP_AX, a);
  arm(KP_BX, a + PI);
  return poseBody(b, hero.yaw, k, look);
}

void Player::pose(float dt) {
  const bool busy =
      hero.mode != PM_FOOT || act == A_CLIMB || act == A_FENCE || act == A_ROLL || act == A_HIT || twoHands(hero.weapon) || cock > 0 || tossT >= 0 || hero.busted || aimW > .2f;
  stowT = busy && !(hero.mode == PM_ENTER && stage == S_WALK) ? .8f : stowT - dt;
  stow = damp(stow, stowT > 0 ? 1 : 0, 11, dt);
  if (hero.mode == PM_RAGDOLL) {
    sk = rag.skel(look);
    slide = {0, 0, 0};
    loc = moved(sk, base(), hero.yaw, {0, 0, 0}, 0);
    return;
  }
  if (hero.riding()) {
    sk = seated(cars.v[hero.veh], look);
    slide = {0, 0, 0};
    loc = moved(sk, base(), hero.yaw, {0, 0, 0}, 0);
    stow = 1;
    return;
  }
  Skel t;
  if (hero.mode == PM_ENTER && target >= 0 && stage != S_WALK)
    t = doorway(cars.v[target]);
  else if (hero.mode == PM_SWIM && act != A_CLIMB && act != A_FENCE)
    t = sized(solveBody(swimmer()), base(), look.scale);
  else {
    BodyIn b = standing(dt);
    if (board && stow < .99f) hold(b);
    t = sized(solveBody(b), base(), look.scale);
  }
  Skel l = moved(t, base(), hero.yaw, {0, 0, 0}, 0);
  if (mixT < mixD) {
    mixT += dt;
    l = blendSkel(from, l, smooth(0, 1, mixT / mixD));
  }
  loc = l;
  sk = world(l);
}

Skel Player::doorway(const Vehicle &c) const {  // reaching for the handle, pulling the driver out, sliding in, climbing out
  const bool two = twoWheels(c);
  Move m;
  BodyIn b = moveBody(hero.p, hero.yaw, m, look, clock);
  vec3 U{0, 1, 0}, F = yawDir(hero.yaw), rt = cross(F, U);
  const int h = side < 0 ? 0 : 1;
  if (stage == S_SMASH) {
    PoseKey k = keyAt(CL_HOOK, stT * .75f);
    if (side > 0) k = mirrored(k);
    return sized(solveBody(poseBody(hero.p, hero.yaw, k, look, 1)), hero.p, look.scale);
  }
  if (stage == S_OPEN) {
    b.spine = norm(b.spine + F * .12f);
    reachTo(b, h, handle(c, fabsf(c.door)), -U + rt * (h ? .6f : -.6f), smooth(0, .10f, stT));
    return sized(solveBody(b), hero.p, look.scale);
  }
  if (stage == S_PULL) {
    float w = smooth(0, .22f, stT), out = smooth(.26f, .5f, stT);
    b.spine = norm(b.spine + F * (.55f * w * (1 - out)) - F * (.25f * out));
    b.pelvis -= U * (.10f * w) + F * (.10f * out);
    b.shR = norm(b.shR + F * (.5f * out));
    vec3 s = c.at(c.s().seat + vec3{.05f, .35f, side * .12f}), e = c.at(doorLocal(c, side) + vec3{-.7f, 1.0f, side * .4f});
    for (int q = 0; q < 2; q++) reachTo(b, q, lerp(s, e, out) + rt * (q ? .1f : -.1f), -U + rt * (q ? .5f : -.5f), w * smooth(.62f, .5f, stT));
    return sized(solveBody(b), hero.p, look.scale);
  }
  Skel a = sized(solveBody(b), hero.p, look.scale), d = ducking(c, c.yaw()), s = seated(c, look);
  if (stage == S_OUT) {
    float D = two ? .36f : .60f, u = sat((stT - (two ? 0 : .10f)) / (D - (two ? 0 : .10f)));
    return u < .5f ? blendSkel(s, d, smooth(0, .5f, u)) : blendSkel(d, a, smooth(.5f, 1, u));
  }
  vec3 q = st0;
  a = moved(a, hero.p, hero.yaw, q, hero.yaw);
  float u = sat(stT / sitD);
  return u < .42f ? blendSkel(a, d, smooth(0, .42f, u)) : blendSkel(d, s, smooth(.42f, 1, u));
}

void Player::hold(BodyIn &b) const {
  float w = 1 - stow;
  vec3 F = yawDir(hero.yaw), rt = cross(F, vec3{0, 1, 0}), sh = shoulderAt(b, 0);
  reachTo(b, 0, sh - vec3{0, .50f, 0} - rt * .055f + F * .03f, -F - rt * .3f, w, rt * .085f);
}  // the board rides under the left arm

bool Player::carried(vec3 &p, quat &q) const {
  if (hero.riding())
    put = true;
  else if (hero.mode != PM_RAGDOLL)
    put = false;
  if (!board || put || hero.mode == PM_BOARD || (hero.mode == PM_ENTER && (stage == S_IN || (stage == S_OUT && stT < .35f)))) return false;
  const vec3 *j = sk.j;
  vec3 up = norm(j[J_CHEST] - j[J_PELVIS]), rt = norm(j[J_SHR] - j[J_SHL]), f = norm(cross(up, rt));
  vec3 a = norm(f + up * .12f), lie = cross(norm(j[J_ELL] - j[J_HAL]), a), n = norm(projPlane((dot(lie, rt) < 0 ? lie : -lie) - rt * .30f - up * .03f, a)),
       p0 = j[J_HAL] + vec3{0, .105f, 0} + n * .058f + f * .02f - n * DECK_Y;  // flat against the outside of the forearm
  quat q0 = qbasis(a, n);
  a = norm(up + rt * .35f);
  n = norm(projPlane(-f, a));
  vec3 p1 = j[J_CHEST] - f * .155f - up * (hero.mode == PM_SWIM ? .20f : .05f);
  float w = smooth(0, 1, stow);
  p = lerp(p0, p1, w) - (rt + f * .5f) * (.20f * sinf(PI * w));
  q = qlerp(q0, qbasis(a, n), w);
  return true;
}

// ---- drawing, from the snapshot only ----------------------------------------
void Player::drawItem(const Skel &k, int item, vec3 aim, const ArmS *a) {  // whatever anyone holds in the right fist: Weapon in the low bits, ITEM_FLASH for the
                                                                           // muzzle flash. aim: where a gun points, else along the forearm. Police use it too
  const int w = item & ITEM_WEAPON;
  if (w <= 0 || w >= WP_N) return;
  static const ArmS still;
  const ArmS &s = a ? *a : still;
  mat4 X;
  if (a && len(a->dir) > .1f) {
    if (!weaponFrame(k, w, a->dir, a->up, X)) return;
  } else {
    if (!weaponFrame(k, w, {0, 0, 0}, {0, 1, 0}, X)) return;
    if (!isMelee(w) && len(aim) > .1f) {
      const vec3 h = k.j[J_HAR], x0{X.m[0], X.m[1], X.m[2]};
      vec3 pm = k.j[J_PMR] - h;
      pm = len(pm) < .05f ? vec3{0, 0, 0} : norm(pm);
      const vec3 x = norm(lerp(x0, norm(aim), sat(len(aim)))), z = norm(projPlane({0, 1, 0}, x));
      X = frame(x, cross(z, x), z, h + norm(x0) * .066f + pm * .025f);
    }
  }
  armory.draw(w, X, s);
  if (item & ITEM_FLASH) {
    const float big = clampf(.7f + WEAPON[w].recoil * .22f, .8f, 1.8f);
    R.light(xform(X, WEAPON[w].muzzle), (w == WP_ARC ? vec3{.5f, .9f, 2.2f} : vec3{1, .72f, .35f}) * (4.f * big), 3.6f * big);
  }
}

// In zombie time a lamp is clipped to his jacket. Nobody has to switch it on: it goes where he looks, or where he aims, and shudders when it comes near.
void Player::torch(const Snap &s, const View &v) {
  const float on = smooth(.35f, .8f, gEnv.dark);
  if (on <= 0 || s.mode == PM_SWIM || s.mode == PM_CAR || s.mode == PM_ENTER) return;
  const vec3 f = yawDir(s.heading), chest = s.sk.j[J_CHEST];
  vec3 d = norm(f + vec3{0, -.10f, 0});
  if (v.live && s.mode != PM_RAGDOLL) {
    const vec3 look = norm(v.at - v.eye);
    const float k = smooth(-.35f, .35f, dot(norm(flat(look)), f));  // not backwards through himself
    d = norm(lerp(d, look + vec3{0, .03f, 0}, k));
  }
  if (const float a = len(s.aim); a > .05f) d = norm(lerp(d, norm(s.aim), sat(a * 1.5f)));
  if (s.mode == PM_RAGDOLL) d = norm(s.sk.j[J_HEAD] - s.sk.j[J_PELVIS] + f * .5f);
  const float shy = gEnv.dread > .6f && sinf(s.t * 41) + sinf(s.t * 67.3f) + sinf(s.t * 11.7f) > 2.35f - 1.1f * (gEnv.dread - .6f) ? .35f : 1.f;
  const vec3 p = chest + d * .30f + vec3{0, .12f, 0};
  R.light(p, vec3{8.6f, 8.1f, 6.9f} * (on * shy), 44, d, .80f);
  R.light(p + d * .5f, vec3{.30f, .29f, .25f} * (on * shy), 7);  // what spills beside it
  fx.shine(p, vec3{.9f, .85f, .7f} * (on * shy * .35f * std::max(0.f, dot(d, norm(v.eye - p)))), .5f, .02f);
}

void Player::draw(MB &b, const Snap &s, const View &v) {
  if (s.flags & SNF_HIDE) return;
  bool hide = false;
  if (hide || len(v.eye - s.sk.j[J_HEAD]) < .42f) return;
  drawPerson(b, s.sk, look, 0);
  drawItem(s.sk, s.item, s.aim, &s.arm);
  torch(s, v);
  if (s.mode != PM_CAR && s.mode != PM_BIKE && s.mode != PM_SWIM) fx.feet(s.sk, len(s.pos - v.eye));
}

void Player::write(Snap &s) const {
  s.mode = hero.mode;
  s.veh = hero.veh;
  s.shake = shake;
  if (hero.mode == PM_BOARD) {
    s.flags |= SNF_BOARD;
    return;
  }
  s.sk = sk;
  s.pos = hero.mode == PM_FOOT ? base() : hero.p;
  s.vel = hero.v;
  s.up = {0, 1, 0};
  s.heading = hero.yaw;
  s.flags = hero.mode == PM_FOOT && ground ? SNF_GROUND : 0;
  if (hero.mode == PM_RAGDOLL && rag.upT < 0) s.flags |= SNF_BAIL;
  s.item = hero.mode == PM_FOOT && act != A_CLIMB && act != A_VAULT && act != A_FENCE ? held() | (flashT > 0 ? ITEM_FLASH : 0) : 0;
  s.aim = hero.mode == PM_FOOT && gunOut() ? aimDir * aimW : vec3{0, 0, 0};
  s.arm = arm;
  s.boardP = hero.p;
  if (carried(s.boardP, s.boardQ)) s.flags |= SNF_BOARD;
  if (hero.mode == PM_CAR && hero.veh >= 0) s.sk = seated(cars.v[hero.veh], look);
  if (hero.mode == PM_BIKE) {
    const Vehicle &c = cars.v[hero.veh];
    s.sk = riderSkel(bikeSnap(c), look, 0);
    s.flags |= bikeFlags(c);
  }
}
