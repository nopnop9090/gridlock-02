// GRIDLOCK '02 - vehicles as things to bump into, stand on and shoot at
#include "vehicles/car_solid.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/math.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"

// ---- vehicles as things to bump into, stand on and shoot at -----------------
// A body is a box with a lower bonnet and boot. All of this works for cars on their side or roof as well.
float bodyTop(int kind, float x) {  // height of the outside at x along the body, body frame
  const VehSpec &s = VEH[kind];
  float u = x / s.half.x, hi = s.cy + s.half.y, lo = s.cy + s.half.y * .27f;
  if (s.cls != VC_CAR) return s.cy + s.half.y * .3f;
  if (kind == VK_BUS) return hi;
  if (kind == VK_TRUCK) return u > .92f ? lo : hi;
  if (kind == VK_VAN) return lerp(hi, lo, smooth(.62f, .84f, u));
  if (kind == VK_LIMO) return lerp(lerp(hi, lo, smooth(.48f, .66f, u)), lo, smooth(-.62f, -.78f, u));
  float f = lerp(hi, lo, smooth(.14f, .44f, u));
  return kind == VK_SUV || kind == VK_COMPACT ? f : lerp(f, lo, smooth(-.46f, -.72f, u));
}

// Pushes a ball out of a body. Returns the depth, 0 when it does not touch; n is the way out in the world.
float carBall(const Vehicle &c, vec3 at, float r, vec3 &n) {
  const VehSpec &s = c.s();
  vec3 l = c.local(at), h = s.half;
  float top = bodyTop(c.kind, clampf(l.x, -h.x, h.x)), bot = s.cy - h.y, hz = s.cls == VC_CAR ? h.z : h.z * .6f;
  vec3 q{clampf(l.x, -h.x, h.x), clampf(l.y, bot, top), clampf(l.z, -hz, hz)}, d = l - q;
  float e = len(d);
  if (e >= r) return 0;
  if (e > 1e-4f) {
    n = c.dir(d / e);
    return r - e;
  }
  float px = h.x - fabsf(l.x), pz = hz - fabsf(l.z), py = top - l.y;
  if (py < pz && py < px) {
    n = c.up();
    return py + r;
  }
  if (pz < px) {
    n = c.right() * sgn(l.z);
    return pz + r;
  }
  n = c.fwd() * sgn(l.x);
  return px + r;
}

float carRay(const Vehicle &c, vec3 o, vec3 d, float best) {  // distance along a ray to a body, or best
  const VehSpec &s = c.s();
  vec3 a = c.local(o), v = qrot(qconj(c.q), d), h = s.half;
  bool car = s.cls == VC_CAR;
  float belt = bodyTop(c.kind, h.x), hi = s.cy + h.y, bot = s.cy - h.y;
  auto box = [&](vec3 lo, vec3 up) {
    float t0 = 0, t1 = best;
    const float A[] = {a.x, a.y, a.z}, V[] = {v.x, v.y, v.z}, L[] = {lo.x, lo.y, lo.z}, U[] = {up.x, up.y, up.z};
    for (int i = 0; i < 3; i++) {
      if (fabsf(V[i]) < 1e-6f) {
        if (A[i] < L[i] || A[i] > U[i]) return;
        continue;
      }
      float x = (L[i] - A[i]) / V[i], y = (U[i] - A[i]) / V[i];
      if (x > y) std::swap(x, y);
      t0 = std::max(t0, x);
      t1 = std::min(t1, y);
    }
    if (t0 <= t1) best = std::min(best, t0);
  };
  box({-h.x, bot, car ? -h.z : -h.z * .6f}, {h.x, car ? belt : hi, car ? h.z : h.z * .6f});
  if (car && hi - belt > .1f) {
    float f = h.x, b = -h.x;
    while (f > 0 && bodyTop(c.kind, f) < hi - .15f) f -= .08f;
    while (b < 0 && bodyTop(c.kind, b) < hi - .15f) b += .08f;
    box({b, belt - .05f, -h.z * .86f}, {f, hi, h.z * .86f});
  }
  return best;
}

float carsRay(vec3 o, vec3 d, float best, int *who, int skip) {
  for (auto &c : cars.v) {
    if (!c.on || c.id == skip) continue;
    vec3 e = c.p - o;
    float t = dot(e, d), R = c.s().half.x + 1.5f;
    if (t < -R || t > best + R || dot(e, e) - t * t > R * R) continue;
    float h = carRay(c, o, d, best);
    if (h < best) {
      best = h;
      if (who) *who = c.id;
    }
  }
  return best;
}

float carsGround(vec3 p, float yMax, int *who, int skip) {  // top of the highest body under a point and not above yMax, else far below
  float y = -1e9f;
  for (auto &c : cars.v)
    if (c.id != skip && carNear(c, p, .1f) && c.s().cls == VC_CAR) {
      float o = c.p.y + 6, t = carRay(c, {p.x, o, p.z}, {0, -1, 0}, 12), h;
      if (t >= 12) continue;
      if (c.up().y > .85f) {
        vec3 l = c.local({p.x, o - t, p.z});
        h = c.at({l.x, bodyTop(c.kind, l.x), l.z}).y;
      } else
        h = o - t;
      if (h <= yMax && h > y) {
        y = h;
        if (who) *who = c.id;
      }
    }
  return y;
}
