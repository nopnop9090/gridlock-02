// GRIDLOCK '02 - replays: shots and camera moves
#include "replay/replay.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "map/layout.h"
#include "map/jersey.h"
#include "world/solids.h"
#include "world/world.h"
#include "people/skeleton.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/car_art.h"
#include "game/snapshot.h"
#include "vehicles/car_solid.h"
#include "skate/skater.h"
#include "replay/recorder.h"

vec3 Curve::at(double t) const {
  double x = (t - t0) / STEP;
  int i = (int)floor(x);
  float f = (float)(x - i), g = 1 - f;
  return (k(i - 1) * (g * g * g) + k(i) * (3 * f * f * f - 6 * f * f + 4) + k(i + 1) * (3 * g * g * g - 6 * g * g + 4) + k(i + 2) * (f * f * f)) / 6.f;
}

void Curve::soften(int r, int passes) {
  while (passes--) {
    std::vector<vec3> o = v;
    for (int i = 0; i < (int)v.size(); i++) {
      vec3 s;
      for (int j = -r; j <= r; j++) s += o[std::max(0, std::min(i + j, (int)o.size() - 1))];
      v[i] = s / (2.f * r + 1);
    }
  }
}

// ---- something worth seeing again -------------------------------------------
Body bodyAt(const Star &w, long i) {
  if (w.veh == -2) {
    vec3 c = w.at;
    if (w.sub > -2) {
      vec3 d = bodyAt({w.sub, w.at}, i).c - w.at;
      float L = len(d);
      if (L < 25) c += d * (std::min(L, 4.5f) / (L + .01f) * .6f);
    }
    return {c, w.dir, w.k, 1, -1};
  }
  const Snap &s = recd.head(i);
  int id = w.veh >= 0 ? w.veh : s.mode == PM_CAR || s.mode == PM_BIKE ? s.veh : -1;
  if (id >= 0 && recd.veh(i, id).kind >= 0) {
    const VehS &o = recd.veh(i, id), &p = recd.veh(i - 4, id), &n = recd.veh(i + 4, id);
    const VehSpec &q = VEH[o.kind];
    bool car = q.cls == VC_CAR;
    float h = car ? q.cy : .80f;
    vec3 v;
    if (p.gen == o.gen && n.gen == o.gen && p.kind >= 0 && n.kind >= 0) v = (n.p - p.p) * 15.f;
    vec3 m = o.p + qrot(o.q, {0, h, 0});
    m.y = std::max(m.y, waterY(m.x, m.z) + .35f);
    return {m, v, car ? .75f + q.half.x * .62f : q.cls == VC_MOTO ? 1.4f : 1.2f, h, id};
  }
  if (w.veh >= 0) return {w.at, {0, 0, 0}, 2.2f, .8f, -1};
  bool rides = s.mode == PM_BOARD && !(s.flags & SNF_BAIL);
  return {rides ? (s.sk.j[J_HEAD] + vec3{0, .1f, 0} + s.boardP) * .5f : s.sk.j[J_PELVIS] + vec3{0, .1f, 0}, s.flags & SNF_BAIL ? s.vel * .05f : s.vel, 1, .9f,
          -1};
}

void Motion::build(double a_, double b_, const Star &w) {
  who = w;
  a = a_;
  b = b_;
  body.t0 = dir.t0 = floor.t0 = size.t0 = a;
  body.v.clear();
  dir.v.clear();
  floor.v.clear();
  size.v.clear();
  vec3 l = w.veh == -2 ? norm(flat(w.dir)) : yawDir(recd.head((long)a).heading), d = l;
  float big = 1;
  bool found = false;
  for (double t = a; t <= b + Curve::STEP; t += Curve::STEP) {
    Body p = bodyAt(w, (long)std::min(t, b));
    vec3 f = flat(p.v);
    body.v.push_back(p.c);
    if (len(f) > .8f)
      d = f;
    else
      d = norm(d) * .05f;
    if (!found && len(f) > .8f) {
      found = true;
      l = norm(f);
    }
    dir.v.push_back(d);
    floor.v.push_back({0, W.ground(p.c.x, p.c.z, p.c.y).y, 0});
    size.v.push_back({p.k, p.rest, 0});
    big = std::max(big, p.k);
  }
  body.soften(big > 1.1f ? 1 : 2, big > 1.1f ? 1 : 2);
  dir.soften(6, 2);
  floor.soften(3, 2);
  size.soften(3, 1);
  calm = body;
  calm.soften(9, 3);
  for (auto &q : dir.v) {
    if (len(q) > .02f) l = norm(q);
    q = l;
  }
}

// ---- time -------------------------------------------------------------------
float Replay::rate(double q, const std::vector<Ramp> &r, float pace) {
  float v = 1;
  for (auto &w : r) v = std::min(v, lerp(1, w.s, smooth(-w.in, w.in * .45f, (float)(q - w.a)) * (1 - smooth(-w.out * .4f, w.out, (float)(q - w.b)))));
  return powf(v, pace);
}

float Replay::playLen(double a, double b, const std::vector<Ramp> &r, float pace) {
  float s = 0;
  for (double q = a; q < b; q += 3) s += (float)std::min(3.0, b - q) / (120 * rate(q, r, pace));
  return s;
}

// ---- planning a camera move -------------------------------------------------
// Cameras fixed to the outside or the inside of a vehicle. o: the vehicle, e: lens, a: a point it looks at, both in the world.
void Replay::mount(const Shot &s, const VehS &o, vec3 &e, vec3 &a) {
  const VehSpec &q = VEH[o.kind];
  vec3 h = q.half;
  float z = s.side;
  bool car = q.cls == VC_CAR;
  const auto &f = carArt.info[o.kind];
  if (s.type == SH_CABIN) {
    vec3 st = q.seat;
    if (s.v == 0)
      e = {st.x + .98f, st.y + .46f, .16f}, a = {st.x - .3f, st.y + .56f, st.z * .9f};
    else if (s.v == 1)
      e = {st.x + .30f, st.y + .60f, -st.z + .12f}, a = {st.x + .06f, st.y + .55f, st.z};
    else
      e = {st.x - .30f, st.y + .64f, .03f}, a = {st.x + 2, st.y + .36f, -.04f};
    e.y = std::min(e.y, f.roofY - .16f);
  } else if (!car) {
    if (s.type == SH_NOSE)
      e = {h.x + .55f, .42f, z * .55f}, a = {-.2f, .95f, 0};
    else
      e = {-h.x - .35f, .36f, z * .62f}, a = {.7f, .75f, 0};
  } else if (s.type == SH_NOSE) {
    if (s.v == 0)
      e = {h.x + .10f, .40f, z * h.z * .5f}, a = {h.x + 9, .55f, 0};
    else
      e = {h.x + 1.0f, .46f, z * (h.z + .75f)}, a = {-h.x * .4f, q.cy * .95f, z * h.z * .2f};
  } else {
    if (s.v == 0)
      e = {q.axF - 1.45f, .40f, z * (h.z + .50f)}, a = {q.axF + .6f, .48f, z * (h.z * .9f)};
    else if (s.v == 1)
      e = {q.axR + 1.55f, .42f, z * (h.z + .55f)}, a = {q.axR - .8f, .55f, z * (h.z * .85f)};
    else
      e = {-h.x - .9f, .55f, z * (h.z + .55f)}, a = {h.x * .8f, q.cy * .9f, z * h.z * .45f};
  }
  e = o.p + qrot(o.q, e);
  a = o.p + qrot(o.q, a);
}

vec3 Replay::eyeAt(const Shot &s, double q) const {
  if (!bolted(s.type)) return s.eye.at(q);
  vec3 e, a;
  Body b = bodyAt(cast[s.who].who, (long)q);
  if (b.veh < 0) return b.c;
  mount(s, recd.veh((long)q, b.veh), e, a);
  return e;
}

vec3 Replay::aimAt(const Shot &s, double q) const {
  if (!bolted(s.type)) return s.aim.at(q);
  vec3 e, a;
  Body b = bodyAt(cast[s.who].who, (long)q);
  if (b.veh < 0) return b.c;
  mount(s, recd.veh((long)q, b.veh), e, a);
  return a;
}

vec3 Replay::ideal(const Shot &s, double q) const {
  const Motion &mo = cast[s.who];
  float u = clampf((float)((q - s.a) / (s.b - s.a)), -.15f, 1.15f), k = mo.k(q);
  bool car = k > 1.6f;
  vec3 p = mo.body.at(q), d = s.type == SH_ORBIT ? s.dir : mo.dirAt(q), r = rightOf(d) * s.side, g{p.x, 0, p.z};
  float fl = mo.floor.at(q).y, air = std::max(0.f, p.y - fl - mo.size.at(q).y);
  switch (s.type) {
    case SH_FOLLOW:
      return g - d * ((lerp(2.3f, 1.85f, u) + s.w * .5f) * k) + r * (lerp(.45f, .8f, s.w) * k) +
             vec3{0, fl + (car ? .62f : .38f) + air * .6f + (s.w > 1.5f ? 1.3f * k : 0), 0};
    case SH_LEAD:
      return g + d * (lerp(2.6f, 2.f, u) * k) + r * (lerp(.75f, 1.3f, s.w) * k) + vec3{0, fl + (car ? .50f : .34f) + air * .55f, 0};
    case SH_DOLLY:
      return g + r * (lerp(2.5f, 3.3f, s.w) * k * (car ? .82f : 1)) + d * (lerp(s.a0, s.a1, u) * k) + vec3{0, fl + (car ? .62f : .48f) + air * .6f, 0};
    case SH_ORBIT: {
      float a = lerp(s.a0, s.a1, u), R = lerp(2.95f, 2.5f, u) * k * (car ? .80f : 1);
      return g + (d * cosf(a) + r * sinf(a)) * R + vec3{0, std::max(fl + .32f, p.y - lerp(.75f, .05f, u) + (car ? s.w * 1.1f : 0)), 0};
    }
    case SH_CRANE:
      return s.fix + s.dir * (u * 1.1f * k) + vec3{0, lerp(0, 2.5f, smooth(-.1f, 1.1f, u)) * std::min(k, 1.9f), 0};
    case SH_HELI: {
      float a = lerp(s.a0, s.a1, u);
      vec3 c = mo.calm.at(q), rr = rightOf(s.dir) * s.side;
      return c + (s.dir * cosf(a) + rr * sinf(a)) * s.w + vec3{0, s.fix.y, 0};
    }
    case SH_TOP: {
      vec3 c = mo.calm.at(q);
      return c - s.dir * (s.w * .12f) + vec3{0, s.w * lerp(1.f, .8f, u), 0};
    }
    default:
      return s.fix;
  }
}

void Replay::bake(Shot &s) const {
  if (bolted(s.type)) return;
  const Motion &mo = cast[s.who];
  const int S = Curve::STEP;
  s.eye.t0 = s.aim.t0 = s.a - 3 * S;
  s.eye.v.clear();
  s.aim.v.clear();
  float lead = s.type == SH_DOLLY ? .30f : s.type == SH_LONG ? .12f : 0;
  for (double q = s.a - 3 * S; q <= s.b + 4 * S; q += S) {
    s.eye.v.push_back(ideal(s, q));
    s.aim.v.push_back(mo.body.at(q) + mo.dirAt(q) * (lead * mo.k(q)));
  }
  if (s.type == SH_KERB || s.type == SH_LONG) return;
  s.eye.soften(1, 2);
  int n = (int)s.eye.v.size();
  Curve up;
  up.v.resize(n);  // keep the lens above whatever it glides over
  for (int i = 0; i < n; i++) {
    vec3 e = s.eye.v[i];
    up.v[i].y = std::max(0.f, std::max(W.ground(e.x, e.z, std::max(e.y, mo.body.at(s.eye.t0 + i * S).y) + .45f).y + .26f, waterY(e.x, e.z) + .45f) - e.y);
  }
  Curve hi = up;
  for (int i = 0; i < n; i++)
    for (int j = -2; j <= 2; j++) hi.v[i].y = std::max(hi.v[i].y, up.k(i + j).y);
  hi.soften(2, 1);
  for (int i = 0; i < n; i++) s.eye.v[i].y += hi.v[i].y;
}

// Does the line from e to p touch a vehicle? A car counts as a low body with a cabin on top. pad widens it.
bool Replay::boxed(const VehS &o, vec3 e, vec3 p, float pad) {
  vec3 m = o.p - (e + p) * .5f;
  const VehSpec &q = VEH[o.kind];
  float R = q.half.x + pad + len(p - e) * .5f;
  if (dot(m, m) > R * R + 4) return false;
  quat c = qconj(o.q);
  const vec3 A = qrot(c, e - o.p) - vec3{0, q.cy, 0}, d = qrot(c, p - e);
  bool tall = q.cls != VC_CAR || o.kind == VK_BUS || o.kind == VK_TRUCK || o.kind == VK_VAN;
  float deck = tall ? 0 : clampf(std::max(bodyTop(o.kind, q.half.x * .78f), bodyTop(o.kind, -q.half.x * .85f)) - q.cy, -q.half.y * .5f, q.half.y);
  for (int k = 0; k < (tall ? 1 : 2); k++) {
    vec3 a = A, h = q.half;
    if (!tall && !k) {
      float t = (h.y + deck) * .5f;
      a.y += h.y - t;
      h.y = t;
    }
    if (k) h.x *= .52f, a.x += .25f;
    float t0 = 0, t1 = 1;
    for (int i = 0; i < 3 && t0 < t1; i++) {
      float x = (&a.x)[i], v = (&d.x)[i], w = (&h.x)[i] + pad;
      if (fabsf(v) < 1e-5f) {
        if (fabsf(x) > w) t1 = -1;
        continue;
      }
      float l = (-w - x) / v, r = (w - x) / v;
      if (l > r) std::swap(l, r);
      t0 = std::max(t0, l);
      t1 = std::min(t1, r);
    }
    if (t0 < t1) return true;
  }
  return false;
}

bool Replay::screened(vec3 e, vec3 p, long i, int self) {  // people, cars, tree tops, cones and steam have no solid the ray test would find
  vec3 d = p - e;
  float L2 = dot(flat(d), flat(d)) + 1e-4f;
  auto near = [&](vec3 c, float r, float lo, float hi) {
    float k = sat(dot(flat(c - e), flat(d)) / L2);
    vec3 q = e + d * k;
    return len(flat(q - c)) < r && q.y > lo && q.y < hi;
  };
  const bool brolly = recd.extra(i).rain > .15f;
  for (int k = 0; k < NPC_ALL; k++)
    if (const NpcS &n = recd.npc(i, k); n.id >= 0)
      if (near(n.p, brolly ? .55f : .36f, n.p.y, n.p.y + (brolly ? 2.2f : 1.85f)) || len(flat(n.p - e)) < .75f) return true;
  for (int k = 0; k < VEH_MAX; k++)
    if (const VehS &o = recd.veh(i, k); o.kind >= 0 && k != self && boxed(o, e, p, -.10f)) return true;
  for (int ti : W.list(e, 14))
    if (const Solid &t = W.sol[ti]; t.t == SOL_CYL && t.surf == SF_WOOD && t.yb > 2.5f && near({t.cx, 0, t.cz}, 2.1f, t.yb + .1f, t.yb + 4)) return true;
  static const vec2 CONES[] = {{-5.6f, .9f}, {-5.2f, -.3f}, {-4.9f, .3f}};
  for (auto &c : CONES)
    if (near({c.x, 0, c.y}, .2f, -.1f, .75f)) return true;
  for (auto &m : W.emit)
    if ((m.kind == 0 || m.kind == 2) && (near(m.p, .5f, 0, 3) || len(flat(m.p - e)) < 2.2f)) return true;
  return false;
}

bool Replay::stuck(vec3 e, long i, int self) {  // inside something, under the ground or the water, among the ropes of the bridge
  vec3 c = e - vec3{0, .15f, 0}, no;
  if (W.collide(c, .2f, 0, .3f, no) || W.ground(e.x, e.z, e.y + .1f).y > e.y - .12f || waterY(e.x, e.z) > e.y - .2f) return true;
  if (e.x < BR_X1 && e.x > BR_X2 && fabsf(fabsf(e.z - BR_Z) - 14.4f) < 2.4f && e.y > 20) return true;
  for (int k = 0; k < VEH_MAX; k++)
    if (const VehS &o = recd.veh(i, k); o.kind >= 0 && k != self && dot(o.p - e, o.p - e) < 60 && boxed(o, e, e + vec3{0, .01f, 0}, .35f)) return true;
  return false;
}

float Replay::judge(const Shot &s) const {  // how well the subject reads through the whole take, 0 to 1
  const Motion &mo = cast[s.who];
  const Star &who = mo.who;
  int n = std::min(20, 4 + (int)((s.b - s.a) / 8));
  float sum = 0, all = 0, bad = 0;
  vec3 pd, pe, pb;
  bool rig = bolted(s.type);
  if (rig) {  // fixed to the vehicle, so only its surroundings can spoil it
    for (int i = 0; i < n; i++) {
      double q = s.a + (s.b - s.a) * i / (n - 1);
      Body b = bodyAt(who, (long)q);
      if (b.veh < 0) return 0;
      const VehS &o = recd.veh((long)q, b.veh);
      vec3 e = eyeAt(s, q), f = norm(aimAt(s, q) - e);
      float k = .90f;
      if (s.type == SH_CABIN && (VEH[o.kind].cls != VC_CAR || o.kind == VK_BUS || o.kind == VK_TRUCK)) return 0;
      if (s.type != SH_CABIN && stuck(e, (long)q, b.veh)) k = -1.5f;
      if (qrot(o.q, {0, 1, 0}).y < .75f) k *= .5f;
      if (len(b.v) < 7 && s.type != SH_CABIN) k *= .6f;
      if (i) {
        float T = std::max(.01f, playLen(q - (s.b - s.a) / (n - 1), q, s.ramp, s.pace));
        if (acosf(clampf(dot(f, pd), -1, 1)) / T > 2.2f) k *= .5f;
      }
      pd = f;
      sum += k;
    }
    return std::max(0.f, sum / n);
  }
  for (double q = s.a; q <= s.b; q += Curve::STEP) {
    vec3 e = s.eye.at(q);
    float k = mo.k(q);
    if (stuck(e, (long)q, bodyAt(who, (long)q).veh) || len(e - mo.body.at(q)) < 1.25f * k) bad += 2.5f;
  }
  for (int i = 0; i < n; i++) {
    double q = s.a + (s.b - s.a) * i / (n - 1);
    long ti = (long)q;
    vec3 e = s.eye.at(q), a = s.aim.at(q), f = norm(a - e), bd = mo.body.at(q);
    Body b = bodyAt(who, ti);
    int own = b.veh;
    if (own < 0 && who.veh == -1)
      for (int j = 0; j < VEH_MAX; j++)
        if (const VehS &o = recd.veh(ti, j); o.kind >= 0 && dot(o.p - b.c, o.p - b.c) < 40 && boxed(o, b.c, b.c + vec3{0, .01f, 0}, -.05f)) own = j;
    float k = stuck(e, ti, b.veh) ? 0 : 1, fov = lens(s, q, e), off = .22f;
    struct {
      vec3 p;
      float w;
    } mark[3];
    if (b.veh >= 0) {
      const VehS &o = recd.veh(ti, b.veh);
      vec3 h = VEH[o.kind].half;
      mark[0] = {b.c + qrot(o.q, {0, h.y * .8f, 0}), .4f};
      mark[1] = {b.c + qrot(o.q, {h.x * .8f, 0, 0}), .3f};
      mark[2] = {b.c - qrot(o.q, {h.x * .8f, 0, 0}), .3f};
      off = std::max(.3f, h.z);
    } else if (who.veh == -2) {
      vec3 c = bd + norm(flat(e - bd)) * 1.3f;
      c.y = std::max(c.y - .3f, mo.floor.at(q).y + .5f);
      mark[0] = {c, .5f}, mark[1] = {c + vec3{0, .30f * who.k, 0}, .25f}, mark[2] = {c + rightOf(f) * (.5f * who.k), .25f};
    } else {
      const Snap &p = recd.head(ti);
      mark[0] = {p.sk.j[J_CHEST], .45f};
      mark[1] = {p.sk.j[J_HEAD], .25f};
      mark[2] = {p.mode == PM_BOARD ? p.boardP + vec3{0, .1f, 0} : p.sk.j[J_KNL], .30f};
    }
    for (auto &m : mark) {
      vec3 d = m.p - e;
      float L = len(d);
      d = d / L;
      if (L < .8f || dot(d, f) < cosf(fov * .40f) || W.ray(e, d, L - off, true) < L - off - .01f) k -= m.w;
    }
    auto hides = [&](vec3 p) {
      return screened(e, p, ti, own) || (own >= 0 && b.veh < 0 && boxed(recd.veh(ti, own), e, p + norm(e - p) * .6f, -.10f));
    };  // the car he lies on may hide him too, seen from its far side
    if (k > 0 && hides(mark[0].p))
      k *= .15f;
    else if (k > 0 && who.veh == -1 && b.veh < 0)
      for (int j : {1, 2})
        if (hides(mark[j].p)) k -= mark[j].w * .7f;
    if (k > 0)
      for (int j = 0; j < VEH_MAX; j++)
        if (const VehS &o = recd.veh(ti, j); o.kind >= 0 && j != own) {
          vec3 d = o.p + vec3{0, VEH[o.kind].cy, 0} - e;
          float L = len(d);
          if (L < 3 + VEH[o.kind].half.x * .5f && dot(d, f) > L * .55f && len(d) < len(bd - e) * .8f) {
            k *= .5f;
            break;
          }
        }
    if (i) {
      float T = std::max(.01f, playLen(q - (s.b - s.a) / (n - 1), q, s.ramp, s.pace)), w = acosf(clampf(dot(f, pd), -1, 1)) / T,
            m = std::min(len(e - pe), len((e - bd) - (pe - pb))) / T;
      if (s.type == SH_KERB && b.k > 1.6f) {
        if (w > 5) k *= .6f;
      } else if (w > 1.7f)
        k *= .7f;
      if (m > 11) k *= m > 15 ? 0 : .5f;
    }
    pd = f;
    pe = e;
    pb = bd;
    const double hs = (s.b - s.a) / (n - 1) * .5;
    float w = std::max(.01f, playLen(std::max(s.a, q - hs), std::min(s.b, q + hs), s.ramp, s.pace));
    sum += std::max(0.f, k) * w;
    all += w;
  }                                           // whip pans and racing cameras cost points too
  return std::max(0.f, sum / all - bad / n);  // weighed by the time each part is on the screen: a slow stretch behind a car is a long one
}

// Zoom. Long lenses and fixed cameras keep the subject at a steady size.
float Replay::lens(const Shot &s, double q, vec3 e) const {
  const Motion &mo = cast[s.who];
  float u = sat((float)((q - s.a) / (s.b - s.a))), L = len(mo.body.at(q) - e);
  if (s.type == SH_LONG) return clampf(2 * atanf(s.tall * lerp(1.08f, .9f, u) * .5f / lerp(L, len(mo.body.at(s.b) - e), .35f)), .12f, .9f);
  if (s.type == SH_HELI || s.type == SH_TOP) return clampf(2 * atanf(s.tall * lerp(1.1f, .88f, u) * .5f / L), .14f, 1.1f);
  if (s.type == SH_KERB) return clampf(2 * atanf(s.tall * .5f / L), mo.k(q) > 1.6f ? .42f : mo.k(q) > 1.1f ? .36f : .6f, 1.3f);
  if (s.type == SH_CRANE) return std::min(s.fov * lerp(1, .93f, u), std::max(.2f, 2 * atanf(2.6f * mo.k(q) / L)));
  return s.fov * lerp(1, .93f, u);  // whoever races away from a fixed camera is followed with the zoom
}

// Shoot [a, b] with the best move from `types`, listed by preference. `key` is the moment that matters most; time runs by `ramp`.
void Replay::add(int who, std::vector<ShotT> types, double a, double b, double key, const std::vector<Ramp> &ramp, float pace, bool flash) {
  if (b - a < 14) return;
  const Motion &mo = cast[who];
  Shot best{};
  float top = -9;
  Rng rn((uint32_t)(rec.t0 * 7 + (long)shots.size() * 131 + variant * 977));
  const bool place = mo.who.veh == -2;
  const float K = mo.k(key);
  const bool car = K > 1.6f;
  vec3 kd = mo.dirAt(std::min(b, key + (car ? -6 : 40))), kp = mo.body.at(key);
  float kf = mo.floor.at(key).y;
  const Snap &ks = recd.head((long)((a + b) * .5));
  vec3 face = cross({0, 1, 0}, ks.sk.j[J_SHR] - ks.sk.j[J_SHL]);
  bool vert = !car && !place && len(flat(mo.body.at(a) - mo.body.at(b))) < 1.6f;
  vec3 pe;
  float pk = 1;
  if (!shots.empty()) {
    const Shot &q = shots.back();
    pe = eyeAt(q, q.b) - cast[q.who].body.at(q.b);
    pk = cast[q.who].k(q.b);
  }
  float type[12] = {};
  for (int i = 0; i < 12; i++)
    for (float w : worn[i]) type[i] += w;
  auto test = [&](Shot &s, float bias) {
    bake(s);
    float q = judge(s);
    vec3 o = eyeAt(s, a) - mo.body.at(a), d = mo.dirAt(a);
    q += bias + rn.f() * (film ? .09f : .03f) + (car || place ? 0 : .05f * s.side * sgn(dot(face, rightOf(mo.dirAt((a + b) * .5)))));
    for (size_t i = 0; i < shots.size(); i++)
      if (shots[i].type == s.type) q -= i + 1 == shots.size() ? .16f : .06f;
    if (!shots.empty() && !(bolted(s.type) && s.type == SH_CABIN)) {
      float x0 = dot(norm(flat(pe)), rightOf(d)), x1 = dot(norm(flat(o)), rightOf(d));
      if (x0 * x1 < 0 && fabsf(x0) > .3f && fabsf(x1) > .3f) q -= .30f;
      if (dot(norm(pe), norm(o)) > .87f && fabsf(len(pe) - len(o)) < 1.6f * pk) q -= flash ? .38f : .22f;
    }
    q -= .20f * std::max(0.f, dot(norm(flat(eyeAt(s, (a + b) * .5) - mo.body.at((a + b) * .5))),
                                  norm(flat(R.sun))));  // hold the line of action, never cut to nearly the same angle, avoid flat frontal sun
    q -= std::min(.45f, worn[s.type][s.v] * .20f + type[s.type] * .13f);
    if (q > top) {
      top = q;
      best = std::move(s);
    }
  };
  for (int round = 0; round < 2 && (round == 0 || top < .62f); round++) {
    if (round)
      types = car || place ? std::vector<ShotT>{SH_HELI, SH_CRANE, SH_DOLLY, SH_FOLLOW, SH_KERB, SH_LONG}
                           : std::vector<ShotT>{SH_FOLLOW, SH_DOLLY, SH_CRANE, SH_HELI, SH_TOP, SH_LEAD, SH_KERB};
    for (size_t k = 0; k < types.size(); k++)
      for (float side : {1.f, -1.f})
        for (int v = 0; v < (types[k] == SH_LONG ? 9 : types[k] == SH_KERB && car ? 5 : 3); v++) {
          Shot s{};
          s.type = types[k];
          s.who = who;
          s.a = a;
          s.b = b;
          s.side = side;
          s.pace = pace;
          s.ramp = ramp;
          s.flash = flash;
          s.v = v;
          s.w = v * .5f;
          s.dir = kd;
          vec3 r = rightOf(kd) * side;
          float bias = (film ? -.045f : -.06f) * k - .01f * v;
          auto on = [&](vec3 q, float h) { return vec3{q.x, W.ground(q.x, q.z, kf + 1.5f).y + h, q.z}; };
          switch (s.type) {
            case SH_FOLLOW:
              s.fov = car ? 1.15f : 1.42f;
              s.dof = .10f;
              s.shake = 1;
              if (round && v == 2) s.w = 2;
              break;
            case SH_LEAD:
              s.fov = car ? 1.05f : 1.36f;
              s.dof = car ? .3f : .14f;
              s.shake = .9f;
              break;
            case SH_DOLLY:
              s.fov = car ? .92f : 1.02f;
              s.dof = .6f;
              s.shake = .5f;
              s.a0 = v == 1 ? .8f : -.7f;
              s.a1 = -s.a0;
              break;
            case SH_ORBIT: {
              static const float A[3][3][2] = {
                  {{2.3f, 1.0f}, {.7f, 1.9f}, {1.9f, .55f}}, {{1.45f, 2.6f}, {2.75f, 1.6f}, {2.2f, 3.0f}}, {{.45f, 1.75f}, {2.5f, 1.1f}, {1.6f, 2.9f}}};
              const auto &q = A[car || place ? 2 : vert];
              s.a0 = q[v][0];
              s.a1 = q[v][1];
              if (vert) s.dir = mo.dirAt(a);
              s.fov = car || place ? 1.05f : .98f;
              s.dof = .85f;
              s.shake = .4f;
            } break;
            case SH_KERB: {
              static const float X[3][2] = {{1.5f, 1.5f}, {.7f, 1.9f}, {2.4f, 1.3f}},
                                 Y[5][2] = {{1.5f, .95f}, {.4f, 1.15f}, {2.6f, .80f}, {-.5f, 1.3f}, {3.4f, 1.6f}};
              const float *q = car || place ? Y[v] : X[v];
              s.fix = on(kp + kd * (q[0] * K) + r * (q[1] * K), car ? .34f : .30f);
              s.fov = 1.22f;
              s.tall = car ? 3.1f * K : 4.4f;
              s.dof = .25f;
              s.shake = car ? .6f : .3f;
            } break;
            case SH_CRANE:
              s.fix = on(kp - kd * ((v == 1 ? -1.6f : .9f) * K) + r * ((v == 2 ? 3.8f : 3.f) * K * (car ? .85f : 1)), car ? 1.3f : .9f);
              s.fov = .92f;
              s.dof = .3f;
              s.shake = .25f;
              break;
            case SH_LONG: {
              float ph = v % 3 == 0 ? .42f : v % 3 == 1 ? .75f : .2f, L = (v < 3 ? 8.5f : v < 6 ? 6.2f : 11.f) * (car || place ? K * 1.35f : K);
              s.fix = on(kp + kd * (cosf(ph) * L + 1.2f * K) + r * sinf(ph) * L, v < 3 ? .8f : .5f);
              if (car) s.fix.y += v < 3 ? .5f : .3f;
              s.fov = .5f;
              s.tall = (wide ? 4.3f : 3.1f) * (car || place ? K * .82f : K);
              s.dof = 1;
              s.shake = .22f;
            } break;
            case SH_HELI: {
              static const float A[3][4] = {{2.5f, 3.4f, 17, 19}, {.6f, 1.5f, 24, 14}, {2.0f, 2.9f, 12, 27}};
              s.a0 = A[v][0];
              s.a1 = A[v][1];
              s.w = A[v][2] * (K < 1.6f ? .8f : 1);
              s.fix.y = A[v][3] * (K < 1.6f ? .8f : 1);
              s.fov = .4f;
              s.tall = (car || place ? 4.2f : 5.2f) * K;
              s.dof = 0;
              s.shake = .35f;
            } break;
            case SH_TOP:
              s.w = (v == 0 ? 11.f : v == 1 ? 16.f : 8.f) * std::max(1.f, K * .55f);
              s.fov = .6f;
              s.tall = 3.4f * K;
              s.shake = .2f;
              break;
            case SH_NOSE:
              if (v == 2) continue;
              s.fov = v ? 1.05f : 1.30f;
              s.shake = 1.1f;
              s.dof = v ? .2f : 0;
              break;
            case SH_WHEEL:
              s.fov = v == 2 ? 1.1f : 1.18f;
              s.dof = .25f;
              s.shake = 1.1f;
              break;
            case SH_CABIN:
              s.side = 1;
              if (side < 0) continue;
              s.fov = v == 2 ? 1.15f : 1.05f;
              s.dof = v == 2 ? .1f : .35f;
              s.shake = .9f;
              break;
          }
          test(s, bias);
        }
  }
  if (!bolted(best.type) && !place) {
    auto seen = [&](double q) {
      vec3 e = best.eye.at(q), d = mo.body.at(q) - e;
      float L = len(d);
      return W.ray(e, d / L, L - .3f, true) >= L - .31f;
    };
    while (best.b - best.a > 60 && best.a < key - 12 && !seen(best.a)) best.a += 6;
    while (best.b - best.a > 60 && best.b > key + 12 && !seen(best.b)) best.b -= 6;
  }  // no take opens or ends on a wall
  if (!shots.empty() && !flash && film && fabs(shots.back().b - a) < 2 && rn.f() < .45f) best.whip = true;
  shots.push_back(std::move(best));
}
