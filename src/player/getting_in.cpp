// GRIDLOCK '02 - the player: getting in and out, at the wheel

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <utility>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "map/jersey.h"
#include "world/world.h"
#include "world/events.h"
#include "people/skeleton.h"
#include "people/gait.h"
#include "people/looks.h"
#include "people/poses.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "render/fx.h"
#include "vehicles/car_solid.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "physics/bike.h"
#include "physics/bike_air.h"
#include "vehicles/riders.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "player/player.h"

// ---- getting in and out -----------------------------------------------------
vec3 Player::doorSpot(const Vehicle &c, float sd) const {
  vec3 p = c.at(doorLocal(c, sd));
  p.y = floorAt(p, c.p.y + .75f);
  return p;
}

int Player::canEnter() const {  // the vehicle F would take: close, right way up, not racing past
  int best = -1;
  float bd = 1e9f;
  for (auto &c : cars.v) {
    if (!carNear(c, hero.p, 4)) continue;
    if ((c.up().y < .35f && !twoWheels(c)) || c.wrecked || len(c.v) > 7.5f || (c.driver > 0 && c.kind == VK_BUS && len(c.v) > 5.5f)) continue;
    vec3 l = c.local(hero.p + vec3{0, .5f, 0}), h = c.s().half;
    float d = len(vec3{std::max(0.f, fabsf(l.x) - h.x), std::max(0.f, fabsf(l.y - c.s().cy) - h.y), std::max(0.f, fabsf(l.z) - h.z)});
    if (d > (c.driver > 0 ? 3.2f : 3.6f)) continue;
    vec3 to = c.at({clampf(l.x, -h.x, h.x), 0, clampf(l.z, -h.z, h.z)}) - hero.p;
    d -= 1.6f * dot(norm(flat(to) + norm(flat(c.p - hero.p)) * .3f),
                    norm(yawDir(hero.yaw) + flat(hero.look) * .5f));  // what he faces wins over what he brushes against
    if (d < bd) {
      bd = d;
      best = c.id;
    }
  }
  return best;
}

void Player::beginEnter(int i) {
  Vehicle &c = cars.v[i];
  float h = homeSide(c);
  vec3 a = doorSpot(c, h), b = doorSpot(c, -h);
  bool fa = roomAt(a, i), fb = roomAt(b, i);
  side = h;
  swapped = false;
  if (!fa && fb)
    side = -h;
  else if (fb && len(b - hero.p) + (twoWheels(c) ? 0 : 1) < len(a - hero.p))
    side = -h;
  target = i;
  stage = S_WALK;
  stT = 0;
  sitD = twoWheels(c) ? .40f : side == h ? .48f : .74f;  // from the other side he has to slide across
  mode(PM_ENTER);
  act = A_MOVE;
  aiming = false;
  aimW = 0;
  blend(.12f);
  if (!fa && !fb) {
    stage = S_IN;
    st0 = hero.p;
    sitD += .16f * len(flat(doorSpot(c, side) - hero.p));
    snd.play(SX_DOOR, .6f);
  }  // boxed in on both sides: climb in from where he is
  oldMode = c.mode;
  if (c.driver > 0) {
    c.mode = VM_SIM;
    c.in = VehCtl();
    c.in.brk = 1;
    c.in.hand = true;
  } else if (c.mode == VM_SIM) {
    c.in = VehCtl();
    c.in.hand = true;
  }
}

void Player::stopEnter() {
  if (target >= 0) {
    Vehicle &c = cars.v[target];
    c.door = 0;
    if (c.driver > 0 && oldMode == VM_RAIL && c.lane >= 0)
      c.mode = VM_RAIL;
    else if (c.driver < 0 && stage != S_OUT)
      c.mode = oldMode;
  }
  target = -1;
}

void Player::giveUp() {
  ignoreCar = target;
  ignoreT = .3f;
  stopEnter();
  mode(PM_FOOT);
  act = A_MOVE;
  ground = true;
  vy = 0;
  blend(.18f);
  float g = floorAt(hero.p, hero.p.y + .5f);
  if (g < hero.p.y - .3f)
    fall();
  else
    hero.p.y = g;
}

// Out of the seat over the wheel, the legs trailing. Launched sitting, his feet would swing down to the road and stand him up.
Skel Player::headFirst(Skel k, vec3 right) {
  const quat up = qaxis(right, -1.05f), back = qaxis(right, -2.5f);
  const Skel o = k;
  for (int i = 0; i < J_N; i++) {
    const int hip = i == J_KNL || i == J_ANL || i == J_TOEL || i == J_SOL ? J_HIPL : i == J_KNR || i == J_ANR || i == J_TOER || i == J_SOR ? J_HIPR : -1;
    k.j[i] = hip < 0 ? o.j[0] + qrot(up, o.j[i] - o.j[0]) : o.j[0] + qrot(up, o.j[hip] - o.j[0]) + qrot(back, o.j[i] - o.j[hip]);
  }
  return k;
}

Skel Player::seated(const Vehicle &c, const Look &look) const {
  VehS o;
  o.p = c.p;
  o.q = c.q;
  o.kind = (int16_t)c.kind;
  o.steer = c.steer;
  o.lean = c.lean;
  o.driver = 0;
  o.spinF = c.spin[0];
  o.spinR = c.spin[2];
  return riderSkel(o, look, 0);
}

PoseKey Player::mirrored(PoseKey k) {
  for (int i = 0; i < 4; i++) std::swap(k.v[KP_LX + i], k.v[KP_RX + i]);
  for (int i = 0; i < 3; i++) std::swap(k.v[KP_AX + i], k.v[KP_BX + i]);
  for (int i : {(int)KP_SIDE, (int)KP_HTW, (int)KP_STW}) k.v[i] = -k.v[i];
  return k;
}

vec3 Player::handle(const Vehicle &c, float open) const {
  const VehSpec &s = c.s();
  float a = open * 1.12f * side;
  vec3 hinge{s.door.x + .52f, s.cy + .10f, side * s.half.z}, h{-.92f, 0, .02f * side};
  return c.at(hinge + vec3{h.x * cosf(a) - h.z * sinf(a) * side, 0, h.z * cosf(a) - h.x * sinf(a)});
}

// Halfway in: bent under the roof with the inner leg already inside, or a leg over the saddle.
Skel Player::ducking(const Vehicle &c, float yaw) const {
  const VehSpec &s = c.s();
  bool two = twoWheels(c);
  float seat = s.seat.y;
  PoseKey k =
      two ? PoseKey{{0, 0, seat + .16f, .15f, .25f, .25f, 0, 0, 0, 0, .08f, 0, -.35f, seat * .55f, .30f, -.8f, .30f, -.18f, .05f, .30f, -.18f, .05f, -.3f}}
          : PoseKey{{0,   0,    std::max(.60f, seat + .10f), .25f, .62f, .30f, 0,    .2f,  -.02f, 0,     .10f,
                     0,   .42f, std::max(.05f, seat - .42f), .18f, .2f,  .20f, .05f, .10f, .34f,  -.10f, .16f,
                     -.2f}};
  if (side > 0) k = mirrored(k);
  vec3 l = doorLocal(c, side);
  l.z -= side * (two ? .16f : .26f);
  l.x += two ? 0 : .22f;
  vec3 p = c.at(l);
  p.y = floorAt(doorSpot(c, side), c.p.y + .75f);
  if (p.y < c.p.y - .5f) p.y = c.p.y;
  return sized(solveBody(poseBody(p, yaw, k, look)), p, look.scale);
}

void Player::entering(const Input &in, float dt) {
  if (target < 0 || !cars.v[target].on || len(cars.v[target].p - hero.p) > 14) {
    target = -1;
    giveUp();
    return;
  }
  Vehicle &c = cars.v[target];
  stT += dt;
  const bool two = twoWheels(c), occ = c.driver > 0;
  vec3 dl = doorLocal(c, side), sp = c.at(dl);
  sp.y = floorAt(sp, c.p.y + .75f);
  float face = atan2f(c.p.z - sp.z, c.p.x - sp.x);
  {
    vec3 in_ = c.right() * -side;
    face = atan2f(in_.z, in_.x);
  }
  bool cancel = in.hit[K_ENTER] || in.hit[K_UP] || in.hit[K_DOWN] || in.hit[K_LEFT] || in.hit[K_RIGHT] || in.hit[K_OLLIE];
  hero.v = c.v;
  if (stage != S_OUT && stage != S_IN && stage != S_WALK && len(c.v) > 4.5f) {
    giveUp();
    return;
  }
  if (stage == S_WALK) {
    if ((cancel && stT > .12f) || stT > 4.5f || len(flat(c.p - hero.p)) > 9) {
      giveUp();
      return;
    }
    if (occ) {
      c.in.brk = 1;
      c.in.hand = true;
    }
    // he does not fit through on that side: the other door, and if that is no better he climbs in from where he stands
    vec3 here = c.local(hero.p);
    if (stT <= dt * 1.5f || len(here - stallP) > .22f) {
      stallP = here;
      stallT = stT;
    } else if (stT - stallT > .45f) {
      if (!swapped && roomAt(doorSpot(c, -side), target)) {
        swapped = true;
        side = -side;
        stT = 0;
        return;
      }
      stage = S_IN;
      stT = 0;
      st0 = hero.p;
      hv = {0, 0, 0};
      sitD += .16f * len(flat(sp - hero.p));
      snd.play(SX_DOOR, .6f);
      return;
    }
    const vec3 h = c.s().half;
    vec3 l = c.local(hero.p + vec3{0, .2f, 0}), to = dl;
    float end = l.x + dl.x > (two ? 0 : -.2f) ? 1.f : -1.f;
    if (l.z * side < h.z * .7f && !two)
      to = fabsf(l.x) < h.x + .32f ? vec3{end * (h.x + .62f), 0, sgn(l.z) * std::max(fabsf(l.z), h.z + .3f)}
                                   : vec3{end * (h.x + .62f), 0, side * (h.z + .45f)};
    vec3 w = flat(c.at(to) - hero.p);
    float left = len(w), all = len(flat(sp - hero.p));
    if (left > .01f) w = w / left;
    hv = hv - flat(c.v);
    steerBody(w, std::min(4.6f, 1.2f + all * 5) + std::min(2.f, len(c.v)), dt, false);
    float gait = len(hv);
    hv += flat(c.v);
    ground = true;
    int t0 = target;
    target = -1;
    int keep = ignoreCar;
    ignoreCar = t0;
    ignoreT = all < 1.3f ? .1f : 0;
    walkOn(dt);
    if (hero.mode != PM_ENTER) {
      target = -1;
      return;
    }
    bool hit = meetCars();
    ignoreCar = keep;
    ignoreT = 0;
    if (hit) {
      stopEnterOf(t0);
      return;
    }
    target = t0;
    if (act == A_AIR) {
      act = A_MOVE;
      ground = true;
    }
    phase += gait * dt * TAU / strideOf(gait);
    if (all < .34f || (all < .8f && stT > 2.8f)) {
      st0 = hero.p;
      hv = {0, 0, 0};
      stT = 0;
      stage = two ? (occ ? S_PULL : S_IN) : c.locked && !occ ? S_SMASH : S_OPEN;
      if (stage == S_OPEN) snd.play(SX_DOOR, .8f);
      blend(.14f);
    }
    return;
  }
  if (stage == S_OUT) {
    leaving();
    return;
  }
  // from here on he is tied to the vehicle, whatever it does
  st0 += c.v * dt;
  vec3 at = st0;
  at.y = hero.p.y;
  float k = sat(stT / .16f + (stage == S_SMASH || stage == S_OPEN || (two && stage == S_PULL) ? 0 : 1));
  if (stage != S_IN) {
    hero.p = lerp(at, sp, k);
    hero.p.y = at.y + clampf(hero.p.y - at.y, -6 * dt, 6 * dt);
    hero.yaw = lerpAng(hero.yaw, face, 1 - expf(-16 * dt));
  }
  if (stage == S_SMASH) {
    if (stT > .2f && stT - dt <= .2f) {
      snd.play(SX_GLASS, .9f);
      int g = side < 0 ? VP_GLASS_L : VP_GLASS_RT;
      c.broken |= 1u << g;
      vec3 w = c.at({c.s().door.x, c.s().cy + c.s().half.y * .6f, side * c.s().half.z * .9f});
      fx.shards(w, {0, 1, 0}, 26);
      alarm = {target, c.gen, 14};
      gEvents.push(EV_CRASH, w, 2, target, 0);
    }
    if (stT > .42f) {
      stage = S_OPEN;
      stT = 0;
      st0 = hero.p;
      c.locked = false;
      snd.play(SX_DOOR, .8f);
      blend(.12f);
    }
  } else if (stage == S_OPEN) {
    if (cancel && stT < .2f) {
      giveUp();
      return;
    }
    c.door = -side * homeSide(c) * -smooth(.10f, .34f, stT);
    if (stT > .36f) {
      stT = 0;
      st0 = hero.p;
      stage = occ ? S_PULL : S_IN;
      blend(.10f);
    }
  } else if (stage == S_PULL) {
    float tj = two ? .16f : .30f;
    if (stT > tj && stT - dt <= tj) {
      jacked = true;
      Look who = crewOf(c);
      c.driver = DR_NONE;
      float sd = side;
      auto by = [&](float x) {
        vec3 q = c.at({dl.x - .75f, 0, x * (fabsf(dl.z) + .55f)});
        q.y = floorAt(q, c.p.y + .7f);
        return q;
      };
      if (!two && side != homeSide(c) && roomAt(by(-side), target)) sd = -side;
      vec3 q = by(sd);
      if (!roomAt(q, target)) q = sp;
      vec3 o = c.right() * sd - c.fwd() * .45f;  // pushed out of his own door when somebody climbs in at the other
      gEvents.push(EV_JACK, q, 0, target, 0);
      Skel seat = seated(c, who);
      life.eject(q, atan2f(o.z, o.x), who, &seat, c.v + o * (two ? 2.6f : 4.f) + vec3{0, .5f, 0}, target);
      emptyOut(c, -side);
      snd.play(SX_SHOUT, .7f, 0, who.fem ? 1.6f : 1);
    }
    if (stT > (two ? .36f : .62f)) {
      stage = S_IN;
      stT = 0;
      st0 = hero.p;
      blend(.10f);
    }
  } else if (stage == S_IN) {
    const float D = sitD;
    if (stT <= dt * 1.5f && c.mode == VM_PARKED) c.mode = VM_SIM;
    if (two && c.up().y < .9f) {
      vec3 f = norm(flat(c.fwd()));
      c.q = qlerp(c.q, qbasis(f, {0, 1, 0}), 1 - expf(-14 * dt));
      c.w = {0, 0, 0};
    }
    c.in = VehCtl();
    c.in.hand = true;
    hero.p = lerp(st0, c.p, smooth(0, D, stT));
    hero.yaw = lerpAng(hero.yaw, c.yaw(), 1 - expf(-12 * dt));
    if (stT > D) {
      takeWheel();
      if (!two) snd.play(SX_DOOR, .6f, 0, .9f);
    }
  }
}

// Whoever else was on board does not stay for the ride: the fare of a cab, some of the people on a bus.
void Player::emptyOut(const Vehicle &c, float sd) {
  static const float X[] = {3.6f, 2.7f, -1.6f, -2.6f};
  const bool bus = c.kind == VK_BUS;
  for (int n = bus ? 4 : c.kind == VK_CAB && !(c.lights & VL_TAXI) ? 1 : 0; n-- > 0;) {
    vec3 q = c.at({bus ? X[n] : -.9f, 0, sd * (c.s().half.z + .55f + .3f * (n & 1))});
    q.y = floorAt(q, c.p.y + .7f);
    if (roomAt(q, c.id)) life.stepOut(q, c.yaw() + sd * PI / 2, randomLook(r), 1);
  }
}

// Which side is clear to step out on: 0 when neither.
float Player::exitSide(const Vehicle &c) const {
  float h = homeSide(c);
  for (float s : {h, -h}) {
    vec3 p = doorSpot(c, s);
    if (roomAt(p, c.id) && fabsf(p.y - c.p.y) < 1.4f && W.clear(c.at({c.s().seat.x, c.s().cy, 0}), p + vec3{0, .8f, 0})) return s;
  }
  return 0;
}

void Player::beginExit() {
  Vehicle &c = cars.v[hero.veh];
  const float v = len(c.v);
  if (v > (twoWheels(c) ? 4.5f : 6.5f)) {
    bailOut();
    return;
  }
  bool up = c.up().y > .5f;
  float s = up ? exitSide(c) : 0;
  int i = hero.veh;
  c.in = VehCtl();
  c.in.hand = true;
  c.in.brk = v > .5f ? 1 : 0;
  if (s == 0) {  // walls on both sides, or the car is on its roof: out through a window to the nearest free spot
    vec3 best;
    bool ok = false;
    const vec3 h = c.s().half;
    for (vec3 l : {vec3{-h.x - .55f, 0, 0}, vec3{h.x + .55f, 0, 0}, vec3{h.x * .5f, 0, h.z + .5f}, vec3{h.x * .5f, 0, -h.z - .5f},
                   vec3{-h.x * .7f, 0, h.z + .5f}, vec3{-h.x * .7f, 0, -h.z - .5f}}) {
      vec3 p = c.at(l);
      p.y = floorAt(p, c.p.y + 1);
      if (roomAt(p) && fabsf(p.y - c.p.y) < 2) {
        best = p;
        ok = true;
        break;
      }
    }
    if (!ok) {
      best = c.p;
      float t = carsGround(c.p, c.p.y + 5, nullptr);
      if (t > -1e8f && up) {
        best.y = t;
        ok = roomAt(best, i);
      }
      if (!ok) best = freeNear(c.p, c.p.y + 1.2f);
    }
    Skel k = sk;
    float y = c.yaw();
    c.driver = DR_NONE;
    toFoot(best, y);
    slide = flat(k.j[J_PELVIS] - hero.p);
    loc = moved(k, hero.p + slide, y, {0, 0, 0}, 0);
    blend(.45f);
    ignoreCar = i;
    ignoreT = .6f;
    gEvents.push(EV_EXIT, best, 0, i, 0);
    return;
  }
  side = s;
  target = i;
  stage = S_OUT;
  stT = 0;
  mode(PM_ENTER);
  hero.veh = -1;
  c.driver = DR_NONE;
  hero.yaw = c.yaw();
  if (!twoWheels(c)) snd.play(SX_DOOR, .7f);
  gEvents.push(EV_EXIT, c.p, 0, i, 0);
}

void Player::leaving() {
  Vehicle &c = cars.v[target];
  const bool two = twoWheels(c);
  const float D = two ? .36f : .60f;
  vec3 sp = doorSpot(c, side);
  if (!two) c.door = side * homeSide(c) * smooth(0, .16f, stT);
  hero.p = lerp(c.p, sp, smooth(.12f, D, stT));
  hero.p.y = lerp(c.p.y, sp.y, smooth(.1f, D, stT));
  vec3 o = c.right() * side;
  hero.yaw = lerpAng(c.yaw(), atan2f(o.z, o.x), .35f * smooth(.2f, D, stT));
  hero.v = c.v;
  c.in.brk = len(c.v) > .5f ? 1 : 0;
  if (stT < D) return;
  int i = target;
  target = -1;
  closeT = two ? 0 : .3f;
  closing = i;
  float y = hero.yaw;
  Skel k = loc;
  toFoot(sp, y);
  loc = k;
  blend(.22f);
  ignoreCar = i;
  ignoreT = .35f;
  hv = flat(c.v);
  if (!roomAt(hero.p, i)) {
    vec3 q = hero.p, n;
    if (!W.collide(q, .29f, .42f, 1.6f, n) || len(q - hero.p) > .3f || !roomAt(q, i)) q = freeNear(hero.p, hero.p.y + .8f);
    shift(q);
  }
}

void Player::bailOut() {  // out of a moving car: hits the road at the speed it was doing
  int i = hero.veh;
  Vehicle &c = cars.v[i];
  float s = exitSide(c), v = len(c.v);
  sk = seated(c, look);
  vec3 out = s != 0 ? c.right() * s : c.up();
  const bool two = twoWheels(c);
  if (s == 0) {
    vec3 d = c.at({c.s().seat.x, c.s().cy + c.s().half.y + .45f, 0}) - sk.j[J_PELVIS];
    for (auto &q : sk.j) q += d;
  }
  if (!two) {
    c.door = s * homeSide(c);
    snd.play(SX_DOOR, .8f);
    closing = i;
    closeT = .4f;
  }
  hero.hurt(std::max(0.f, v - 9) * .007f);
  gEvents.push(EV_EXIT, c.p, v, i, 0);
  thrown(c.v * .94f + out * (two ? 1.8f : 3.1f) + vec3{0, .8f, 0}, cross(vec3{0, 1, 0}, norm(flat(c.v))) * std::min(7.f, v * .45f) + vec3{0, r.r(-2, 2), 0},
         i);
}

// ---- at the wheel -----------------------------------------------------------
void Player::driving(const Input &in, float dt) {
  Vehicle &c = cars.v[hero.veh];
  if (!c.on) {
    toFoot(freeNear(hero.p, hero.p.y + 1), hero.yaw);
    return;
  }
  if (in.hit[K_ENTER] && sinceMode > .3f) {
    exit();
    return;
  }
  wire = std::max(0.f, wire - dt);
  if (c.door != 0) c.door = sgn(c.door) * std::max(0.f, fabsf(c.door) - dt * 3.6f);
  const bool two = c.s().cls != VC_CAR, air = !(c.contact[0] || c.contact[1] || c.contact[2] || c.contact[3]);
  VehCtl k;
  float v = c.speed(), go_ = axis(in, K_UP, K_DOWN);
  if (wire <= 0 && !hero.dead) {
    if (go_ > 0) {
      if (v < -1.5f)
        k.brk = 1;
      else
        k.thr = 1;
    } else if (go_ < 0) {
      if (v > 1.2f)
        k.brk = 1;
      else
        k.thr = -1;
    }
  } else
    k.hand = true;
  k.steer = axis(in, K_RIGHT, K_LEFT);
  k.hand |= in.down[K_OLLIE];
  k.jump = in.down[K_OLLIE];
  k.horn = in.down[K_HORN] && c.kind != VK_POLICE;
  if (in.hit[K_HORN] && c.kind == VK_POLICE) c.siren = !c.siren;
  if (k.horn && in.hit[K_HORN]) gEvents.push(EV_HORN, c.p, 1, c.id, 0);
  k.lean = two ? (in.down[K_MANUAL] || in.down[K_X] ? 1.f : air ? -go_ : 0) : 0;
  if (in.hit[K_RESET] && len(c.v) < 3 && c.up().y < .7f) {
    vec3 f = flat(c.fwd());
    if (len(f) < .1f) f = {1, 0, 0};
    c.q = qbasis(norm(f), {0, 1, 0});
    c.p.y = floorAt(c.p, c.p.y + 1.5f) + .35f;
    c.v = c.w = {0, 0, 0};
  }
  c.in = two ? bikeCtl(in, c) : k;
  hero.p = two ? bikePos(c) : c.p;
  hero.v = c.v;
  hero.yaw = two ? bikeHeading(c) : c.yaw();
  if (two && waterY(c.p.x, c.p.z) > c.p.y + .4f)
    thrown(c.v * .6f);
  else if (waterY(c.p.x, c.p.z) > c.p.y + c.s().cy + c.s().half.y * .9f) {
    vec3 p = c.p;
    p.y = waterY(p.x, p.z) - 1.3f;
    c.driver = DR_NONE;
    c.in = VehCtl();
    int i = hero.veh;
    hero.veh = -1;
    hero.p = p;
    vy = 0;
    swim0();
    ignoreCar = i;
    ignoreT = 3;
  }
}
