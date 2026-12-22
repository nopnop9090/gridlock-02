// GRIDLOCK '02 - noises, wreckage and broken parts
#include "physics/debris.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/world.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/car_art.h"
#include "game/snapshot.h"
#include "render/fx.h"
#include "audio/synth.h"
#include "physics/hulls.h"

// ---- noises, wreckage and broken parts --------------------------------------
// Where a part of a car is, body frame: middle and half size. Used when it comes off.
void partBox(int kind, int part, vec3 &c, vec3 &h) {
  const VehSpec &s = VEH[kind];
  vec3 b = s.half;
  float lo = s.cy - b.y;
  const Hull &hl = gHull[kind];
  auto top = [&](float x) {
    float u = clampf((x / b.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f);
    int i = (int)u;
    return lo + 2 * b.y * lerp(hl.top[i], hl.top[i + 1], u - i);
  };
  switch (part) {
    case VP_BUMP_F:
      c = {b.x - .08f, lo + .30f, 0};
      h = {.10f, .13f, b.z * .97f};
      break;
    case VP_BUMP_R:
      c = {-b.x + .08f, lo + .32f, 0};
      h = {.10f, .13f, b.z * .97f};
      break;
    case VP_HOOD:
      c = {b.x * .70f, top(b.x * .7f), 0};
      h = {b.x * .24f, .035f, b.z * .84f};
      break;
    case VP_TRUNK:
      c = {-b.x * .82f, top(-b.x * .82f), 0};
      h = {b.x * .15f, .035f, b.z * .82f};
      break;
    case VP_DOOR_FL:
    case VP_DOOR_FR:
    case VP_DOOR_RL:
    case VP_DOOR_RR: {
      bool r = part == VP_DOOR_FR || part == VP_DOOR_RR, back = part >= VP_DOOR_RL;
      c = {s.door.x + (back ? -1.05f : .12f), lerp(lo, top(s.door.x), .55f), r ? b.z - .03f : -b.z + .03f};
      h = {.52f, b.y * .82f, .05f};
      break;
    }
    case VP_WHEEL_FL:
    case VP_WHEEL_FR:
    case VP_WHEEL_RL:
    case VP_WHEEL_RR:
      c = wheelHub(kind, part - VP_WHEEL_FL, SUSP_REST, nullptr);
      h = {s.wheelR, s.wheelR, s.wheelW * .5f};
      break;
    case VP_LAMP_L:
    case VP_LAMP_R:
      c = {b.x - .05f, lerp(lo, top(b.x), .72f), part == VP_LAMP_R ? b.z * .74f : -b.z * .74f};
      h = {.06f, .08f, .16f};
      break;
    case VP_GLASS_F:
      c = {s.seat.x + .75f, top(0) - .28f, 0};
      h = {.25f, .22f, b.z * .7f};
      break;
    case VP_GLASS_R:
      c = {s.seat.x - 1.6f, top(0) - .28f, 0};
      h = {.25f, .2f, b.z * .7f};
      break;
    default:
      c = {s.seat.x - .2f, top(0) - .25f, part == VP_GLASS_RT ? b.z * .86f : -b.z * .86f};
      h = {.8f, .2f, .04f};
      break;
  }
}

bool hasPart(int kind, int part) {
  if (part == VP_DOOR_RL || part == VP_DOOR_RR)
    return kind != VK_COMPACT && kind != VK_SPORT && kind != VK_MUSCLE && kind != VK_BUS && kind != VK_TRUCK && kind != VK_VAN;
  if (kind == VK_BUS) return part != VP_HOOD && part != VP_TRUNK && part != VP_DOOR_FL && part != VP_DOOR_FR;
  if (part == VP_TRUNK || part == VP_HOOD) return kind != VK_TRUCK && !(kind == VK_VAN && part == VP_TRUNK);
  return true;
}

void Debris::add(int mesh, vec3 origin, quat q, vec3 off, vec3 h, float m, vec3 v, vec3 w, vec3 col, int dent) {
  int k = -1;
  float worst = -1;
  for (int i = 0; i < DEB_N; i++) {
    if (!b[i].on) {
      k = i;
      break;
    }
    float q0 = b[i].t + len(b[i].c - hero.p) * .5f;
    if (q0 > worst) {
      worst = q0;
      k = i;
    }
  }
  Bit n;
  n.on = true;
  n.mesh = mesh;
  n.dent = dent;
  n.dentAt = gDents.puts;
  n.col = col;
  n.q = q;
  n.off = off;
  n.h = h;
  n.c = origin + qrot(q, off);
  n.v = v;
  n.w = w;
  n.m = m;
  b[k] = n;
}

void Debris::prop(int id, vec3 v, vec3 hitAt) {  // a fixture leaves the ground at speed v, struck at hitAt
  const Prop q = W.props[id];
  const PropDef &d = PROPS[q.kind];
  vec3 h{d.r, d.h * .5f, d.r}, off{0, d.h * .5f, 0};
  if (q.kind == PR_BENCH || q.kind == PR_SAWHORSE || q.kind == PR_HOTDOG || q.kind == PR_BIKERACK) h.z = d.r * .45f;
  if (q.kind == PR_SHED) {
    h = {1.9f, 1.75f, 1.5f};
    off.x = 1.95f;
  }
  if (q.kind == PR_TOLLARM) {
    h = {.1f, .5f, 1.6f};
    off.z = -1.6f;
  }
  const quat face = qaxis({0, 1, 0}, -q.yaw);
  vec3 c = q.p + qrot(face, off), arm = hitAt - c;
  vec3 ax = cross(arm, v);
  float k = d.h > 2.5f ? .55f : 1.f;
  add(q.kind, q.p, face, off, h, d.mass, v * k, ax * (1.4f / (h.y * h.y + .15f)) * (d.h > 2.5f ? .8f : .35f) + r.dir() * (d.h > 2.5f ? .2f : 2.f), {1, 1, 1},
      -1);
}

void Debris::step(float dt) {
  for (Bit &o : b) {
    if (!o.on) continue;
    o.t += dt;
    if (o.t > 240 || len(o.c - hero.p) > 190) {
      o.on = false;
      continue;
    }
    if (o.dent >= 0 && gDents.puts - o.dentAt > DentPool::N * 2 / 5) {
      const Dent k = gDents.d[o.dent];
      o.dent = gDents.put(k.d);
      o.dentAt = gDents.puts;
    }
    if (o.still) continue;
    o.v.y -= CAR_G * dt;
    o.v *= 1 - .12f * dt;
    o.w *= 1 - .5f * dt;
    if (o.mesh >= 100 && o.t < 3 && o.h.z > 3 * o.h.y && o.h.z > 1.5f * o.h.x) {
      const vec3 L = qrot(o.q, {0, 0, 1}), T = cross(L, vec3{0, 1, 0});
      o.w -= T * ((L.y * 34 + dot(o.w, T) * 7) * dt / std::max(.05f, dot(T, T)));
    }
    float lw = len(o.w);
    if (lw > 24) o.w *= 24 / lw;  // a bumper tumbles about its length and turns flat, it does not go end over end
    o.c += o.v * dt;
    lw = len(o.w);
    if (lw > 1e-4f) o.q = qnorm(qmul(qaxis(o.w / lw, lw * dt), o.q));
    float I = (o.h.x * o.h.x + o.h.y * o.h.y + o.h.z * o.h.z) * .36f, lift = 0;
    int down = 0;
    vec3 n;
    vec3 c0 = o.c;
    c0.y -= std::min(o.h.x, std::min(o.h.y, o.h.z));
    if (W.collide(c0, .12f, .25f, .3f, n)) {
      o.c += vec3{c0.x - o.c.x, 0, c0.z - o.c.z};
      float vn = dot(o.v, n);
      if (vn < 0) {
        o.v -= n * (vn * 1.35f);
        if (vn < -4) noiseAt(SX_THUD, o.c, .3f, 1.3f);
      }
    }
    float gy = W.ground(o.c.x, o.c.z, o.c.y + .4f).y;
    float R = len(o.h);
    if (o.c.y - R > gy + .3f) continue;
    for (int k = 0; k < 8; k++) {
      vec3 a = qrot(o.q, {k & 1 ? o.h.x : -o.h.x, k & 2 ? o.h.y : -o.h.y, k & 4 ? o.h.z : -o.h.z}), p = o.c + a;
      float g = R > .9f ? W.ground(p.x, p.z, p.y + .5f).y : gy;
      if (p.y >= g) continue;
      down++;
      lift = std::max(lift, g - p.y);
      vec3 v = o.v + cross(o.w, a);
      if (v.y >= 0) continue;
      vec3 ra = cross(a, vec3{0, 1, 0});
      float kn = 1 / (1 + dot(ra, ra) / I), j = -v.y * (v.y < -1.2f ? 1.32f : 1) * kn;
      o.v.y += j;
      o.w += ra * (j / I);
      if (v.y < -2.2f && o.m > 6) noiseAt(o.mesh >= 100 ? SX_CLANK : SX_THUD, p, sat(-v.y / 14) * .5f, o.mesh >= 100 ? .8f : 1.2f);
      vec3 t = flat(o.v + cross(o.w, a));
      float tl = len(t);
      if (tl > .02f) {
        t = t / tl;
        vec3 rt = cross(a, t);
        float kt = 1 / (1 + dot(rt, rt) / I), f = std::min(tl * kt, .5f * j + .25f * CAR_G * dt);
        o.v -= t * f;
        o.w -= rt * (f / I);
        if (tl > 5 && o.mesh >= 100 && r.chance(.12f)) fx.sparks(p, t * tl, 2);
      }
    }
    o.c.y += lift * .6f;
    if (down && len(o.v) < .35f && len(o.w) < .6f) {
      o.rest += dt;
      o.v *= .9f;
      o.w *= .85f;
      if (o.rest > .5f) o.still = true;
    } else
      o.rest = 0;
  }
}

// A moving car kicks what lies in its way.
void Debris::kick(const Shell &s) {
  float sp = len(s.c->v);
  if (sp < 1) return;
  for (Bit &o : b) {
    if (!o.on || o.t < .25f || o.m > 90 || o.c.x < s.lo.x - .3f || o.c.x > s.hi.x + .3f || o.c.z < s.lo.z - .3f || o.c.z > s.hi.z + .3f ||
        o.c.y > s.hi.y + .3f || o.c.y < s.lo.y - .4f)
      continue;
    vec3 n;
    float d;
    if (!s.inside(s.local(o.c), s.turnIn(o.v - s.vel(o.c)), std::min(.3f, std::min(o.h.x, o.h.z)), n, d, true)) continue;
    n = s.X * n.x + s.Z * n.z;
    vec3 rv = o.v - s.vel(o.c);
    float vn = dot(rv, n);
    if (vn < 0) {
      o.v += n * (-vn * 1.25f) + vec3{0, std::min(3.f, -vn * .22f), 0};
      o.w += r.dir() * std::min(9.f, -vn);
      if (vn < -3) noiseAt(SX_THUD, o.c, sat(-vn / 16) * .6f, 1.25f);
    }
    o.c += n * std::min(d, .3f);
    o.still = false;
    o.rest = 0;
  }
}

void Debris::write(Snap &s) const {
  for (int i = 0; i < DEB_N; i++) {
    const Bit &o = b[i];
    DebS &d = s.deb[i];
    d.mesh = o.on ? (int16_t)o.mesh : (int16_t)-1;
    if (!o.on) continue;
    d.q = o.q;
    d.p = o.c - qrot(o.q, o.off);
    d.dent = (int16_t)o.dent;
    d.col = o.col;
  }
}

static const char PART_KG[VP_N] = {9, 9, 16, 14, 22, 22, 20, 20, 0, 0, 0, 0, 24, 24, 24, 24, 0, 0};

// Takes a part off a vehicle: metal flies away as debris, glass and lamps burst. kick: extra speed, world frame.
void tearOff(Vehicle &c, int part, vec3 kick) {
  if (c.broken >> part & 1 || !hasPart(c.kind, part)) return;
  c.broken |= 1u << part;
  c.loose &= ~(1u << part);
  vec3 m, h;
  partBox(c.kind, part, m, h);
  vec3 at = c.at(m + latticeAt(c.s(), c.d, m)), v = c.v + cross(c.w, at - c.cg());
  if (part >= VP_GLASS_F && part <= VP_GLASS_RT) {
    for (int i = 0; i < 3; i++) fx.shards(c.at(m + latticeAt(c.s(), c.d, m) + vec3{0, 0, h.z * (i - 1) * .6f}), v + kick * .5f, 16);
    if (c.sndT[2] <= 0) {
      noiseAt(SX_GLASS, at, .8f, debris.r.r(.92f, 1.1f));
      c.sndT[2] = .12f;
    }
    return;
  }
  if (part == VP_LAMP_L || part == VP_LAMP_R) {
    fx.shards(at, v + kick * .4f, 14);
    if (c.sndT[2] <= 0) {
      noiseAt(SX_GLASS, at, .35f, 1.35f);
      c.sndT[2] = .12f;
    }
    return;
  }
  if (const vec3 z = carArt.size[c.kind][part]; z.x > 0)
    m = carArt.mid[c.kind][part],
    h = {std::max(z.x, .03f), std::max(z.y, .03f), std::max(z.z, .03f)};  // the real shape: a bumper wraps round the corners and lies flat
  debris.add(100 + c.kind * VP_N + part, c.p, c.q, m, h, PART_KG[part], v + kick, c.w + debris.r.dir() * (2 + len(kick)), c.col, c.dent);
}
