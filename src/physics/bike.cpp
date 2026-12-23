// GRIDLOCK '02 - two wheels: state, falling, taking off
#include "physics/bike.h"

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "core/keys.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/world.h"
#include "world/events.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "render/fx.h"
#include "vehicles/bike_build.h"
#include "audio/synth.h"
#include "physics/impulses.h"
#include "player/stunts.h"

// ---- two wheels -------------------------------------------------------------
// Turns the player's keys into controls. Call once per tick for the bike being ridden.
VehCtl bikeCtl(const Input &in, const Vehicle &c) {
  VehCtl k;
  bool w = in.down[K_UP], s = in.down[K_DOWN];
  float sp = c.speed();
  k.thr = w ? 1.f : 0;
  if (s) {
    if (sp > .8f || w)
      k.brk = c.s().cls == VC_BICYCLE && gBikes[c.id].man > 0 ? 0 : 1;
    else
      k.thr = -.6f;
  }
  k.steer = (in.down[K_RIGHT] ? 1.f : 0) - (in.down[K_LEFT] ? 1.f : 0);
  k.horn = in.down[K_HORN];
  k.lean = in.down[K_MANUAL] || in.down[K_X] ? 1.f : 0;
  if (c.s().cls == VC_BICYCLE)
    k.jump = in.down[K_OLLIE];
  else
    k.hand = in.down[K_OLLIE];
  gBikeIn.in = in;
  gBikeIn.id = c.id;
  return k;
}

WheelHit wheelProbe(vec3 hub, vec3 f, float R) {  // a wheel is round, so kerbs and stairs lift it before the axle gets there
  static const float A[] = {0, .45f, -.45f, .9f, -.9f, 1.25f, -1.25f};
  WheelHit o{-1e9f, {0, 1, 0}, -1, 0};
  for (float a : A) {
    vec3 p = hub + f * (R * sinf(a));
    Ground g = W.ground(p.x, p.z, hub.y + .04f);
    float l = g.y - (hub.y - R * cosf(a));
    if (l > o.lift) o = {l, g.n, g.id, g.surf};
  }
  return o;
}

void BikeSim::pose() {
  quat q = rot(b.ln + b.bank);
  b.blend = std::min(1.f, b.blend + dt * 4.5f);
  c.q = b.blend < 1 ? qlerp(b.q0, q, smooth(0, 1, b.blend)) : q;
}

// ---- the rider comes off ----------------------------------------------------
void BikeSim::thrown(float mag, const char *why, vec3 kick, vec3 spin) {
  if (c.driver >= 0) {
    gEvents.push(EV_BAIL, c.p + vec3{0, .8f, 0}, mag, c.id, c.driver);
    if (me) bikeBail(why);
    if (dot(b.fling, b.fling) == 0) b.fling = c.v;
  }
  c.driver = DR_NONE;
  c.in = VehCtl();
  b.mode = BM_TUMBLE;
  b.sleep = 0;
  b.man = 0;
  b.vert = false;
  b.rail = -1;
  c.v += kick;
  c.w = spin;
  for (float &e : b.ex) e = 0;
  b.pose = 0;
  b.crank = 0;
  c.health = std::max(.05f, c.health - mag * .012f);
  bikeSfx(c, mag > 7 ? SX_CRASH : SX_BAIL, sat(mag / 14) * .7f + .25f);
  if (mag > 9 && k == 0) c.broken |= 1u << VP_LAMP_L;
}

void BikeSim::fall(float mag, const char *why) {
  vec3 f = F(), r = Rt();
  float sd = b.ln != 0 ? sgn(b.ln) : 1;
  thrown(mag, why, {0, .8f, 0}, f * (sd * 3.2f) + r * (sgn(b.thV) * std::min(3.f, fabsf(b.thV))) + vec3{0, -b.yawV * .4f, 0});
}

// Pushes the bike out of walls and other vehicles. Returns the speed it met them with, and the way out in n.
float BikeSim::walls(vec3 &n, bool &jam) {
  float worst = 0;
  int met = 0;
  over = -1;
  vec3 f = F() * cosf(b.th);
  const float rad = bmx ? .22f : .28f, step = b.mode == BM_AIR ? .40f : bmx ? .24f : .37f;
  n = {0, 0, 0};
  vec3 vel = c.v;
  if (b.mode == BM_AIR && (fabsf(cosf(b.th)) < .5f || b.vert)) f = f * .3f;
  for (float x : {s.axF + s.wheelR - rad, 0.f, s.axR - s.wheelR + rad}) {
    vec3 q = c.p + f * x, q0 = q, w;
    q.y = c.p.y + x * sinf(b.th);
    if (b.mode == BM_AIR)
      q.y = std::max(q.y, c.p.y - .3f);
    else if (x != 0)
      for (float y = c.p.y, u = .16f;; u += .16f) {
        u = std::min(u, fabsf(x));
        Ground gr = W.ground(c.p.x + f.x * sgn(x) * u, c.p.z + f.z * sgn(x) * u, y + step);
        y = std::max(y - .16f, gr.y);
        if (u >= fabsf(x)) {
          q.y = std::max(q.y, y);
          break;
        }
      }  // stairs are climbed one at a time
    vec3 q1 = q;
    int who = -1;
    if (b.mode != BM_QUARTER && W.collide(q, rad, step, 1.35f, w, -1, &who)) {
      float vn = -dot(vel, w);
      int pi = W.sol[who].prop;
      if (pi >= 0 && gives(W.props[pi].kind, vn, s.mass)) {
        topple(pi, q + w * -rad + vec3{0, .5f, 0}, w, vn, vel, c.driver);
        float m = PROPS[W.props[pi].kind].mass;
        lost += vn * m / (m + s.mass);
      } else {
        vec3 d = flat(q - q1);
        c.p += d;
        if (vn > worst) {
          worst = vn;
          over = -1;
        }
        n += w;
        met++;
      }
    }
    for (auto &o : cars.v) {
      if (!o.on || o.id == c.id || fabsf(o.p.x - q0.x) > 7 || fabsf(o.p.z - q0.z) > 7) continue;
      const VehSpec &e = o.s();
      vec3 l = o.local(c.p + f * x + vec3{0, .4f, 0});
      if (l.y > e.cy + e.half.y * (o.s().cls == VC_CAR ? .85f : 1.f) || l.y < -1) continue;
      float dx = e.half.x + rad - fabsf(l.x), dz = e.half.z + rad - fabsf(l.z);
      if (dx <= 0 || dz <= 0) continue;
      vec3 w2 = dx < dz ? o.dir({sgn(l.x), 0, 0}) : o.dir({0, 0, sgn(l.z)});
      c.p += flat(w2) * std::min(dx, dz);
      float vn = -dot(vel - o.v, w2);
      if (vn > 0) {
        if (vn > worst) {
          worst = vn;
          over = o.id;
        }
        if (vn > 3 && c.driver >= 0) gEvents.push(EV_CRASH, q0, vn, o.id, c.driver);
        if (vn > 4 && e.cls == VC_CAR) {
          if (o.mode == VM_RAIL) {
            o.lane = -1;
            o.in = VehCtl();
            o.in.brk = 1;
          }
          o.mode = VM_SIM;
          o.idle = 0;
          vec3 at = q0 + vec3{0, .6f, 0} - w2 * rad;
          cars.hurt(o.id, at, -w2, std::min(.36f, vn * .0155f * std::min(1.f, .35f + s.mass / 260)), c.driver);
          o.w.y += dot(cross(at - o.p, w2 * -vn), vec3{0, 1, 0}) * s.mass / (e.mass * e.half.x * e.half.x * .6f);
        }
        if (o.mode == VM_SIM) o.v -= w2 * (vn * std::min(.6f, s.mass / e.mass));
      }
      n += w2;
    }
  }
  jam = met > 1 && len(n) < .7f;
  if (len(n) > .01f) n = norm(flat(n));
  return worst;  // jam: pushed from both ends at once
}

// A glancing blow is steered along, and he holds on through a harder one of those; a square one stops the bike or throws the rider.
bool BikeSim::bump(vec3 &vel) {
  kickCones(c.p, c.v, c.driver);
  vec3 n;
  bool jam = false;
  lost = 0;
  float hit = walls(n, jam);
  if (lost > 0) {
    float v = len(vel);
    vel *= std::max(0.f, 1 - lost * 1.2f / std::max(v, 1.f));
    c.health = std::max(.05f, c.health - lost * .006f);
    if (lost > t.wall * .6f && c.driver >= 0) {
      c.v = vel;
      thrown(lost, "Slammed!", {0, 2.4f, 0}, Rt() * -3.f);
      return true;
    }
  }
  if (jam) vel *= expf(-14 * dt);
  if (len(n) < .5f) return false;
  float vn = dot(vel, n);
  if (vn < 0) vel -= n * (vn * 1.12f);
  if (hit <= 1.2f) return false;
  bikeSfx(c, hit > 4 ? SX_CRASH : SX_THUD, sat(hit / 12) * .8f + .1f);
  if (hit > 2.5f) {
    fx.sparks(c.p + n * -.4f + vec3{0, .5f, 0}, vel, (int)hit);
    if (c.driver >= 0) gEvents.push(EV_CRASH, c.p, hit, c.id, c.driver);
    c.health = std::max(.05f, c.health - hit * .006f);
  }
  if (hit > t.wall * (1 + .55f * sat(1 - hit / (len(b.lastV) * .6f + .1f))) && c.driver >= 0) {
    c.v = vel;
    b.fling = b.lastV * .72f + n * .6f;
    b.over = over;
    vec3 up{0, 2.2f + hit * .10f, 0};
    thrown(hit, "Slammed!", up, cross(vec3{0, 1, 0}, n) * -(hit * .35f) + vec3{0, sgn(cross(n, vel).y) * 2, 0});
    return true;
  }
  float a = atan2f(vel.z, vel.x), d = wrapPi(a - b.yaw);
  if (len(flat(vel)) > 1.5f && fabsf(d) < 1.2f) b.yaw += d * .5f;
  return false;
}

// ---- taking off -------------------------------------------------------------
void BikeSim::toAir(bool pop) {
  b.mode = BM_AIR;
  b.airT = 0;
  b.vert = false;
  b.popped = pop;
  b.th0 = b.th;
  b.turn = 0;
  b.wOld = down(K_UP);
  b.sOld = down(K_DOWN);
  b.man = 0;
  b.barN = b.whipN = 0;
  b.yawV *= pop ? .3f : .15f;
  b.off = 0;
  b.rev = 0;
  b.ex[BX_BACK] *= .5f;
  if (me && (pop || c.v.y > 1.6f)) bikeCue(0);
  predict();
}

void BikeSim::hop(float ch) {
  float up = 2.9f + 2.4f * ch;
  c.v = F() * b.s + Rt() * b.vl + vec3{0, std::max(b.vy, 0.f) * .55f + up, 0};
  b.thV = 1.7f;
  toAir(true);
  b.crouch = 0;
  bikeSfx(c, SX_POP, .4f + .3f * ch, .8f);
}

void BikeSim::predict() {  // where and when the wheels come down
  vec3 p = c.p, v = c.v;
  const float h = .05f;
  b.tl = 3;
  b.slope = 0;
  b.railNear = false;
  RailAt ra;
  for (int i = 0; i < 60; i++) {
    vec3 q = p + v * h;
    if (me && bmx && v.y < 1 && i < 16 && !b.railNear) b.railNear = findRail(p, .9f, -.3f, .35f, ra);
    v.y -= BG * h;
    Ground gr = W.ground(q.x, q.z, std::max(p.y, q.y) + .3f);
    if (q.y <= gr.y && v.y < 0) {
      b.tl = i * h;
      vec3 f = F();
      b.slope = clampf(atan2f(-dot(gr.n, f), gr.n.y), -.8f, .8f);
      return;
    }
    p = q;
  }
}
