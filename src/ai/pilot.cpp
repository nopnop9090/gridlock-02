// GRIDLOCK '02 - a computer driver
#include "ai/pilot.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/math.h"
#include "core/keys.h"
#include "render/view.h"
#include "map/roads.h"
#include "world/world.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "vehicles/bike_build.h"
#include "physics/hulls.h"
#include "physics/bike.h"
#include "ai/streets.h"
#include "police/people.h"

// ---- what the vehicle can do ------------------------------------------------
Pilot::Can Pilot::can(const Vehicle &c, bool rude) {
  const VehSpec &s = c.s();
  Can k;
  k.two = s.cls != VC_CAR;
  float wet = 1 - .24f * gEnv.wet;
  k.lat = k.two ? BG * BTUNE[bikeIdx(c.kind)].turn * tanf(BTUNE[bikeIdx(c.kind)].lean) * (rude ? .56f : .36f) * wet
                : CAR_G * s.grip * (rude ? .70f : .46f) * wet *
                      (s.mass > 4000 ? .72f
                       : s.cgY > .7f ? .86f
                                     : 1.f);
  k.brk = CAR_G * s.brake * (rude ? .62f : .38f) * wet;
  k.wb = s.axF - s.axR;
  k.half = s.half.x;
  k.wide = s.half.z;
  return k;
}

// Steering input that bends the way of the vehicle by k (1 / radius, positive to the right).
float Pilot::wheel(const Vehicle &c, float k) {
  const VehSpec &s = c.s();
  float v = std::max(1.f, fabsf(c.speed())), wb = s.axF - s.axR;
  if (s.cls != VC_CAR) {
    const BikeTune &t = BTUNE[bikeIdx(c.kind)];
    float gl = BG * t.turn, lock = tanf(t.steer), lim = std::min(t.lean, atanf(v * v * lock / (wb * gl)));
    return clampf(atanf(v * v * k / gl) / std::max(lim, .02f), -1, 1);
  }
  float lock = std::min(s.steer, atanf(wb * CAR_G * s.grip * 1.12f / std::max(v * v, 1.f)) + .055f);
  return clampf(atanf(wb * k) * (1 + v * v * .0011f) / lock, -1, 1);
}

// ---- finding the way --------------------------------------------------------
void Pilot::lay(std::vector<Knot> &k, const Can &q, float top, bool rude) {
  int n = (int)std::min(k.size(), (size_t)96);
  auto P = [&](int i) { return k[i].p + k[i].n * k[i].o; };
  if (rude)
    for (int it = 0; it < 46; it++)
      for (int i = 2; i + 2 < n; i++) {
        vec3 t = (P(i - 1) + P(i + 1)) * (4 / 6.f) - (P(i - 2) + P(i + 2)) * (1 / 6.f);
        float o = dot(t - k[i].p, k[i].n), o0 = k[i].o;
        k[i].o = clampf(o0 + (o - o0) * .9f, k[i].lo, k[i].hi);
      }
  path.clear();
  lo.clear();
  hi.clear();
  at = 0;
  frac = 0;
  float need = 0;
  for (size_t i = 0; i + 1 < k.size(); i++) {
    vec3 a = P((int)i), b = P((int)i + 1), e = b - a;
    float L = len(e);
    if (L < 1e-3f) continue;
    for (; need < L; need += H) {
      float t = need / L;
      path.push_back(a + e * t);
      lo.push_back(lerp(k[i].lo - k[i].o, k[i + 1].lo - k[i + 1].o, t));
      hi.push_back(lerp(k[i].hi - k[i].o, k[i + 1].hi - k[i + 1].o, t));
    }
    need -= L;
  }
  if (k.size() > 1) {
    path.push_back(P((int)k.size() - 1));
    lo.push_back(-1);
    hi.push_back(1);
  }
  const int m = (int)path.size();
  for (int it = 0; it < (rude ? 3 : 5); it++) {
    vec3 last = m ? path[0] : vec3();
    for (int i = 1; i + 1 < m; i++) {
      vec3 o = path[i];
      path[i] = (last + path[i] * 2.f + path[i + 1]) * .25f;
      last = o;
    }
  }
  lim.assign(m, top);
  for (int i = 1; i + 1 < m; i++) {
    vec3 a = flat(path[i] - path[i - 1]), b = flat(path[i + 1] - path[i]);
    float la = len(a), lb = len(b);
    if (la < .2f || lb < .2f) continue;
    float s = fabsf(cross(a, b).y) / (la * lb), c = dot(a, b) / (la * lb), an = atan2f(s, c), r = (la + lb) * .5f / std::max(an, 1e-4f),
          v = std::max(3.2f, sqrtf(q.lat * r));
    for (int j = std::max(0, i - 1); j <= std::min(m - 1, i + 1); j++) lim[j] = std::min(lim[j], v);
    float dy = (path[i + 1].y - path[i].y) / lb - (path[i].y - path[i - 1].y) / la;
    if (dy < -.05f) lim[i] = std::min(lim[i], sqrtf(9 * H / -dy));
  }  // the last: over a crest without leaving the road
  for (int i = m - 2; i >= 0; i--) lim[i] = std::min(lim[i], sqrtf(lim[i + 1] * lim[i + 1] + 2 * q.brk * H));
}

void Pilot::plan(const Vehicle &c, vec3 goal, float top, bool rude) {
  const Can q = can(c, rude);
  std::vector<Knot> k;
  vec3 f = flat(c.fwd());
  f = len(f) > .1f ? norm(f) : vec3{1, 0, 0};
  const float edge = q.wide + .75f;
  to = goal;
  from = c.p;
  if (rude) {
    static std::vector<int> leg;
    float s0 = 0, s1 = 0;
    bool wrong = false;
    if (streets.find(c.p, c.speed() > -2 ? f : -f, goal, leg, s0, s1, q.half > 3 ? 40.f : 4.5f)) {
      auto push = [&](vec3 p, vec3 d, const Streets::Way &w) {
        Knot z;
        z.p = p;
        z.n = {-d.z, 0, d.x};
        bool both = w.law[0] && w.law[1];
        float r = std::max(.3f, w.hw - edge);
        z.hi = r;
        z.lo = both ? (w.split ? std::min(r - .3f, edge) : -r * .45f) : -r;
        if (w.split && k.empty() && dot(c.p - p, z.n) < 0) wrong = true;
        if (w.split && wrong) {
          z.hi = -z.lo;
          z.lo = -r;
        }
        z.o = both ? clampf(w.hw * (wrong ? -.45f : .45f), z.lo, z.hi) : 0;
        k.push_back(z);
      };
      for (size_t i = 0; i < leg.size(); i++) {
        const Streets::Way &w = streets.way[leg[i] >> 1];
        float a = i ? 0 : s0, b = i + 1 == leg.size() ? s1 : w.len, r0 = 0, r1 = 0;
        vec3 d, e;
        bool bendIn = false, bendOut = false;
        auto turnAt = [&](int l0, int l1, float &r) {
          vec3 u, v;
          streets.at(l0, streets.way[l0 >> 1].len, &u);
          streets.at(l1, 0, &v);
          if (dot(flat(u), flat(v)) > .82f) return false;
          r = std::max(streets.way[l0 >> 1].hw, streets.way[l1 >> 1].hw) + 1;
          return true;
        };
        if (i) {
          wrong = false;
          bendIn = turnAt(leg[i - 1], leg[i], r0);
        }
        if (i + 1 < leg.size()) bendOut = turnAt(leg[i], leg[i + 1], r1);
        if (bendIn) a = std::min(b, std::max(a, r0));
        if (bendOut) b = std::max(a, std::min(b, w.len - r1));
        int n = std::max(1, (int)ceilf((b - a) / 6));
        for (int j = i && !bendIn ? 1 : 0; j <= n; j++) {
          vec3 p = streets.at(leg[i], a + (b - a) * j / n, &d);
          push(p, d, w);
        }
        if (bendOut) {
          streets.at(leg[i], w.len, &d);
          vec3 p = streets.at(leg[i + 1], 0, &e), n = vec3{-d.z, 0, d.x} + vec3{-e.z, 0, e.x};
          if (len(n) < .5f) n = {-d.z, 0, d.x};
          Knot z;
          z.p = p;
          z.n = norm(flat(n));
          const Streets::Way &w1 = streets.way[leg[i + 1] >> 1];
          bool right = cross(flat(d), flat(e)).y < 0;
          float in = sqrtf(w.hw * w.hw + w1.hw * w1.hw) - edge * 1.5f;
          z.lo = right ? -4 : -in;
          z.hi = right ? in : 4;
          z.o = right ? in * .5f : -in * .5f;
          if ((w.split || w1.split) && !right) z.lo = -.5f, z.o = 1;
          if (dot(flat(d), flat(e)) < -.5f) z.p += d * 5.f, z.lo = -1, z.hi = 1, z.o = 0;
          k.push_back(z);
        }
      }
    }
  } else {
    auto r = gMap.route(c.p, goal, f);
    vec3 last = c.p, d = f;
    for (size_t i = 0; i < r.size(); i++) {
      vec3 e = r[i] - last;
      float l = len(e);
      if (l < 1.5f || (i + 1 < r.size() && l < 60 && dot(flat(e), d) < l * -.05f)) continue;
      vec3 u = norm(flat(e));
      int n = std::max(1, (int)(l / 6));
      for (int j = 1; j <= n; j++) k.push_back({last + e * ((float)j / n), {-u.z, 0, u.x}, -1.2f, 1.2f, 0});
      last = r[i];
      d = u;
    }
  }
  // it starts from where the car is and the way it points, and ends at the goal when that lies beside the road
  size_t cut = 0;
  while (cut + 1 < k.size() && cut < 5 && (dot(flat(k[cut].p - c.p), f) < (c.speed() > 4 ? 7 : 3)) && dot(flat(k[cut + 1].p - k[cut].p), f) > 0) cut++;
  k.erase(k.begin(), k.begin() + (long)cut);
  std::vector<Knot> z;
  vec3 r{-f.z, 0, f.x};
  z.push_back({c.p, r, 0, 0, 0});
  if (c.speed() > 3) z.push_back({c.p + f * 4.f, r, 0, 0, 0});
  if (!k.empty()) {
    float o = clampf(dot(c.p - k[0].p, k[0].n), k[0].lo, k[0].hi);
    const size_t m = 3 + (size_t)(fabsf(c.speed()) * .22f);
    if (rude)
      for (size_t i = 0; i < std::min(k.size(), m); i++) k[i].o = clampf(lerp(o, k[i].o, (float)i / m), k[i].lo, k[i].hi);
  }
  z.insert(z.end(), k.begin(), k.end());
  if (z.size() < 3 || len(flat(z.back().p - goal)) > 6) {
    vec3 e = norm(flat(goal - z.back().p));
    vec3 p = z.back().p;
    float l = len(flat(goal - p));
    int n = std::max(1, (int)(l / 6));
    for (int j = 1; j <= n; j++) z.push_back({lerp(p, goal, (float)j / n), {-e.z, 0, e.x}, -1.5f, 1.5f, 0});
  }
  lay(z, q, top, rude);
  again = 1.6f;
  shape = (int)path.size();
}

// ---- watching the road ------------------------------------------------------
// The line it means to follow, s metres ahead: along the path, or straight at the goal.
vec3 Pilot::line(const Vehicle &c, float s, vec3 &n) const {
  if (direct || path.size() < 2) {
    vec3 d = flat(fork - c.p);
    d = len(d) > .3f ? norm(d) : flat(c.fwd());
    n = {-d.z, 0, d.x};
    return c.p + d * s + vec3{0, (fork.y - c.p.y) * sat(s / std::max(1.f, len(flat(fork - c.p)))), 0};
  }
  float u = (float)at + frac + s / H;
  size_t i = std::min((size_t)u, path.size() - 2);
  vec3 e = path[i + 1] - path[i], d = norm(flat(e));
  n = {-d.z, 0, d.x};
  return path[i] + e * std::min(u - (float)i, 1.f + 30.f * (i + 2 == path.size()));
}

// Is a wall, post or tree on the way when it moves over to o within D metres and stays there until far?
float Pilot::walls(const Vehicle &c, const Can &q, float o, float e0, float D, float far) const {
  float b = 99, s0 = 0;
  vec3 n0, a = line(c, 0, n0) + n0 * e0;
  for (float s1 : {D, far}) {
    if (s1 - s0 < 1) break;
    vec3 n, p = line(c, s1, n) + n * o, d = p - a;
    float L = len(d);
    if (L < 1) break;
    d = d / L;
    const int m = q.wide > .6f ? 2 : 1;
    for (int i = -m; i <= m; i++) {
      vec3 g = a + n * (i * q.wide * 1.02f / m) + vec3{0, .42f, 0};
      float t = W.ray(g, d, L, true);
      if (t < L) b = std::min(b, s0 + t);
    }
    if (b < 98) break;
    a = p;
    s0 = s1;
  }
  return b;
}

void Pilot::look(const Vehicle &c, const Can &q, bool rude, float v) {
  static Block bk[400];
  static vec3 bp[32], bn[32];
  int n = 0, m = 0;
  vec3 f = c.fwd();
  const float far = clampf(v * (!rude ? 2.2f : q.two ? 2.1f : 1.6f) + 7, 10, 66), S = std::max(1.8f, far / 30), s0 = q.half * .6f;
  for (float s = s0; s < far && m < 32; s += S) {
    bp[m] = line(c, s, bn[m]);
    m++;
  }
  auto see = [&](vec3 p, vec3 w, float r, bool man) {
    const float R = r + q.wide + (man ? .35f : q.two ? .55f : .28f);
    for (int i = 0; i < m && n < 400; i++) {
      vec3 d = p + w * ((s0 + i * S) / std::max(v, 5.f)) - bp[i];
      if (fabsf(d.y) > 3) continue;
      float lon = d.x * bn[i].z - d.z * bn[i].x, k = R * R - lon * lon;
      const float x = dot(w, bn[i]) * (man ? .1f : q.two ? .3f : .17f);
      if (k > 0) bk[n++] = {s0 + i * S, dot(d, bn[i]) + x, sqrtf(k) + fabsf(x), w.x * bn[i].z - w.z * bn[i].x, man};
    }
  };  // x: better to pass behind something that is crossing
  for (auto &o : cars.v) {
    if (!o.on || o.id == c.id || o.id == prey) continue;
    vec3 d = o.p - c.p;
    if (fabsf(d.x) > far + 6 || fabsf(d.z) > far + 6 || fabsf(d.y) > 5 || dot(d, f) < -4) continue;
    const vec3 h = o.s().half;
    int e = h.x > 3 ? 4 : h.z < .5f ? 1 : 2;
    vec3 u = o.fwd();
    for (int i = 0; i < e; i++) see(o.p + u * (e > 1 ? (h.x - h.z * .8f) * (2.f * i / (e - 1) - 1) : 0.f), o.v, h.z, false);
  }
  for (int i = 0;; i++) {
    vec3 p, w;
    float r = pilotRisk(i, p, w);
    if (r < 0) break;
    if (r == 0 || fabsf(p.x - c.p.x) > far || fabsf(p.z - c.p.z) > far || dot(p - c.p, f) < 0) continue;
    see(p, w, r, true);
  }
  // The distance to the first thing in the way when it moves over to o (99 when free), and in w how fast that is going the same way.
  const float turnIn = clampf(v * .9f, 7, 26);
  auto sweep = [&](float o, float e0, float &w, bool &man) {
    float s = 99;
    w = 0;
    man = false;
    for (int i = 0; i < n; i++)
      if (bk[i].s < s && fabsf(bk[i].lat - lerp(e0, o, smooth(0, turnIn, bk[i].s))) < bk[i].half) {
        s = bk[i].s;
        w = bk[i].w;
        man = bk[i].man;
      }
    return s;
  };
  vec3 n0, p0 = line(c, 0, n0);
  float e0 = clampf(dot(c.p - p0, n0), -6, 6), w = 0, bw = 0, L = -2.4f, R = 2.4f;
  if (!direct && at < lo.size()) {
    size_t i = std::min(lo.size() - 1, at + (size_t)(clampf(v * .6f, 4, 16) / H));
    L = lo[i];
    R = hi[i];
  }
  bool man = false, bm = false;
  float ease = 99, best = 1e9f, bo = 0, bs = 99, D = clampf(v * .55f, 5, 16);
  static const float C[] = {0, 1.3f, -1.3f, 2.6f, -2.6f, 4, -4, 5.5f, -5.5f, .65f, -.65f, 1.9f, -1.9f, 3.3f, -3.3f};
  const int nc = q.two ? 15 : 9;
  auto price = [&](float o) {
    float s = sweep(o, e0, w, man), g = walls(c, q, o, e0, D, std::max(D, far * .8f));
    bool wl = g < s;
    if (wl) {
      s = g;
      w = 0;
      man = false;
    }
    float out = std::max(0.f, std::max(o - R, L - o)), k = fabsf(o) * .25f + fabsf(o - off) * .35f + out * (rude ? 1.3f : 6.f);
    if (s < 98) k += (man && rude ? 5 : 16) * (1 - s / (far + 6)) + std::max(0.f, v - std::max(0.f, w)) * .5f;
    if (k < best) {
      best = k;
      bo = o;
      bs = s;
      bw = w;
      bm = man;
      shut = wl;
    }
    return s;
  };
  if (price(off) > 98 && fabsf(off) < .2f) {
    swerve = 0;
    hold = 99;
    shut = false;
  } else {
    for (int i = 0; i < nc; i++) price(C[i]);
    swerve = bo;
    const float over = fabsf(bo - off);
    if (over > 1 && v > 9) ease = std::max(8.f, v - over * (q.two ? 2.2f : 1.2f));
  }
  // what cannot be passed is followed, stopped for, or shoved aside when the driver has no manners and it is barely moving
  hold = 99;
  if (bs < 98) {
    float a = std::max(0.f, bw), gap = std::max(0.f, bs - q.half * .7f - (rude ? .8f : 2.4f));
    hold = sqrtf(a * a + 2 * q.brk * .8f * gap);
    if (rude && !bm && !q.two) hold = std::max(hold, 4.5f);
    if (rude && bm) hold = std::max(hold, 6.f);
  }
  hold = std::min(hold, ease);
  if (q.two && rude)
    for (int i = 0; i < n; i++)
      if (bk[i].s < v * .9f + 4 && !bk[i].man) {
        float gap = fabsf(bk[i].lat - lerp(e0, bo, smooth(0, turnIn, bk[i].s))) - bk[i].half;
        if (gap < .9f) hold = std::min(hold, std::max(4.5f, bk[i].w + 3.5f) + std::max(0.f, gap) * 7);
      }  // a rider squeezes past, he does not fly past
  stop = 1e9f;
  if (!rude) {
    float s;
    int l = gMap.nearest(c.p, &s, norm(flat(f)), true, 9);
    if (l >= 0 && !gMap.lane[l].link) {
      const Lane &q2 = gMap.lane[l];
      Signal g = gMap.light(q2.n1, q2.phase, gTime);
      float left = q2.len - s - q.half - .6f;
      if (g != SG_GREEN && left > (g == SG_YELLOW ? v * v / (2 * q.brk) : -1.5f)) stop = std::max(0.f, left);
      if (gMap.lane[l].spd * 1.15f < hold) hold = gMap.lane[l].spd * 1.15f;
    }
  }
}

// Controls for this tick to get c to goal, by road while it is far and straight at it when it is near and in sight. top: m/s. rude: ignores lights and lanes,
// cuts corners, and may ram.
VehCtl Pilot::drive(const Vehicle &c, vec3 goal, vec3 goalV, float top, bool rude, float dt) {
  if (gen != c.gen) {
    int w = way, p = prey;
    float s = side;
    bool wr = warp;
    reset();
    way = w;
    prey = p;
    side = s;
    warp = wr;
    gen = c.gen;
  }
  rude |= jams > 1;
  VehCtl k;
  const Can q = can(c, rude);  // even a patient man goes round what blocks the road for good
  const VehSpec &s = c.s();
  vec3 f = flat(c.fwd());
  f = len(f) > .1f ? norm(f) : vec3{1, 0, 0};
  const float v = c.speed(), a = fabsf(v);
  top = std::min(top, s.vmax * .97f);
  // where exactly to be, seen from the thing it hunts
  const float gv = len(flat(goalV));
  vec3 F = gv > 3 ? norm(flat(goalV)) : prey >= 0 ? norm(flat(cars.v[prey].fwd())) : norm(flat(goal - c.p) + vec3{1e-3f, 0, 0}), Rt{-F.z, 0, F.x}, g = goal;
  float d = len(flat(goal - c.p)), along = dot(goal - c.p, F), want = top;
  if (way == RAM)
    g += flat(goalV) * clampf(d / std::max(9.f, a), 0, .9f);
  else if (way == BESIDE)
    g += Rt * (side * (q.wide + 1.35f));
  else if (way == AHEAD)
    g += F * (q.half * 2 + 5.f) + Rt * (along > -4 ? side * (q.wide + 1.5f) : 0);
  else if (way == BEHIND)
    g -= F * (q.half * 2 + 3.f + gv * .2f);
  // once in a while: is the way still right, is the goal in plain sight?
  again -= dt;
  wall = shut && a < 7 ? wall + dt : 0;
  if ((think -= dt) <= 0) {
    think = .033f + .01f * (c.id & 3) / 3;
    vec3 e = g - c.p;
    float l = len(flat(e));
    direct = false;
    if (l < (way == GO ? 26 : 75) && fabsf(e.y) < std::max(2.5f, l * .16f)) {
      vec3 u = norm(e), r{-u.z, 0, u.x};
      direct = true;
      for (float o : {-1.f, 1.f})
        if (l > 4) direct &= W.ray(c.p + r * (o * q.wide * .8f) + vec3{0, .7f, 0}, u, l - 2.5f, false) >= l - 2.6f;
    }
    fork = g;
    if (way > RAM && gv > 3 && direct)
      fork += F * std::max(6.f, a * .55f);
    else if (l < 9 && way != GO && gv > 3)
      fork += F * 6.f;
    static float busy = -1;
    static int left = 0;
    if (busy != gTime) {
      busy = gTime;
      left = 2;
    }
    float moved = len(flat(goal - to));
    bool lost = path.size() < 2 || (at + 2 >= path.size() && l > 12) || (len(flat(path[std::min(at, path.size() - 1)] - c.p)) > 11 && a > 1);
    if (!direct && left > 0 && ((again < 0 && (fabsf(swerve) < .5f || wall > 1.2f) && (moved > 10 || at * H > 170)) || (lost && again < 1.3f))) {
      left--;
      plan(c, goal, top, rude);
    }
    look(c, q, rude, a);
  }
  off = damp(off, swerve, 5, dt);
  if (!path.empty()) {
    auto far = [&](size_t i) { return len(flat(path[i] - c.p)); };
    while (at + 2 < path.size() && far(at + 1) < far(at) + .01f) at++;
    vec3 e = flat(path[std::min(at + 1, path.size() - 1)] - path[at]);
    frac = clampf(dot(flat(c.p - path[at]), e) / std::max(.1f, dot(e, e)), -.5f, 1.2f);
    if (at > 0 && frac < 0) {
      at--;
      frac = clampf(frac + 1, 0, 1);
    }
  }
  // the wheel: bend towards a point on the line, further ahead the faster it goes
  vec3 n, p = line(c, 3.4f + a * (q.two ? .42f : .30f) + q.half * .4f, n) + n * off;
  vec3 l = c.local(p);
  if (q.two) {
    vec3 r{-f.z, 0, f.x}, e = p - c.p;
    l = {dot(e, f), 0, dot(e, r)};
  }
  float l2 = l.x * l.x + l.z * l.z, bend = 2 * l.z / std::max(l2, 4.f);
  bool behind = l.x < 0 && l2 > 6;
  if (behind) bend = sgn(l.z) * .5f;
  k.steer = wheel(c, bend);
  // the pedals
  if (way == GO) {
    want = std::min(want, direct || at + 6 > path.size() ? sqrtf(2 * q.brk * .55f * std::max(0.f, d - 2.f)) + (d > 3 ? .8f : 0) : 99);
  } else if (way == RAM)
    want = d < 30 ? std::max(gv + 9, 12.f) : top;
  else {
    float gap = dot(g - c.p, F), vF = dot(goalV, F);
    want = clampf(vF + clampf(gap * .75f, -9, 11), gv < 3 ? 2 : 0, top);
    if (way == AHEAD && along < -5 && along > -22) want = std::max(0.f, vF - 6);
  }
  want = std::min(want, top);
  if (!direct && !path.empty())
    want = std::min(want, lim[std::min(path.size() - 1, at + (size_t)std::max(0.f, frac + a * .13f / H))]);
  else
    want = std::min(want, sqrtf(q.lat / std::max(1e-3f, fabsf(bend))));
  if (stop < 1e8f) want = std::min(want, sqrtf(2 * q.brk * .8f * stop));
  if (behind) want = std::min(want, 5.f);
  want = std::min(want, hold);
  vt = want;
  arrived = way == GO && d < 4;
  float e = want - v;
  if (e > 0)
    k.thr = clampf(.25f + e * .5f, 0, 1);
  else if (e < -.7f)
    k.brk = clampf(-e * .22f, .08f, 1);
  if (want < .3f && a < 1.2f) {
    k.thr = 0;
    k.brk = 1;
  }
  if (!q.two && rude && behind && v > 7) {
    k.hand = true;
    k.brk = 0;
  }
  // getting out of a jam: back off with the wheel the other way, then look for another road, and in the end turn up somewhere else
  if (back > 0) {
    back -= dt;
    k = VehCtl();
    k.steer = l.z > 0 ? -1.f : 1.f;
    if (v > 1)
      k.brk = 1;
    else
      k.thr = q.two ? -1.f : -.75f;
    if (v < -1 || back < .5f) {
      vec3 r = -f;
      if (W.ray(c.p + vec3{0, .6f, 0} + r * q.half, r, 1.6f, true) < 1.6f) back = std::min(back, .1f);
    }
    return k;
  }
  if (a < 1.1f && (want > 1.5f || (hold < 1.5f && stop > 1e8f && way == GO)))
    stuck += want > 1.5f || shut || (q.two && rude) ? dt : dt * .3f;
  else
    stuck = std::max(0.f, stuck - dt * 2);
  if ((gone += a * dt) > 40) {
    gone = 0;
    jams = 0;
  }
  if (stuck > (rude ? .9f : 2.2f)) {
    stuck = 0;
    gone = 0;
    back = (.9f + .35f * std::min(jams, 4)) * (q.two ? 2.4f : 1.f);
    jams++;
    again = 0;
    swerve = off = 0;
    path.clear();
    if (jams > 4 && warp) rescue(c);
  }
  return k;
}

// Hopelessly wedged and nobody looking: the car turns up on the road nearby.
bool Pilot::rescue(const Vehicle &c) {
  if (!unseen(c.p)) return false;
  Vehicle &m = cars.v[c.id];
  std::vector<int> ln;
  gMap.around(c.p, 70, ln);
  for (int tries = 0; tries < 12 && !ln.empty(); tries++) {
    int l = ln[(size_t)(jams * 7 + tries * 13) % ln.size()];
    const Lane &q = gMap.lane[l];
    vec3 d, p = gMap.at(l, q.len * (.2f + .05f * tries), &d);
    if (fabsf(p.y - c.p.y) > 3 || !unseen(p) || !tileReady(p) || cars.nearest(p, 5, [&](const Vehicle &o) { return o.id != c.id; }) >= 0) continue;
    m.p = p + vec3{0, .05f, 0};
    m.q = qbasis(d, {0, 1, 0});
    m.v = m.w = {0, 0, 0};
    jams = 0;
    path.clear();
    again = 0;
    return true;
  }
  return false;
}
