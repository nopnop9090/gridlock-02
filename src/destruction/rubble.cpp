// GRIDLOCK '02 - what breaks off
#include "rubble.h"

#include <algorithm>
#include <cmath>

#include "../audio/synth.h"
#include "../core/keys.h"
#include "../game/snapshot.h"
#include "../physics/debris.h"
#include "../render/renderer.h"
#include "../render/renderer_frame.h"
#include "../render/view.h"
#include "../world/world.h"
#include "skin.h"

// ---- where things were --------------------------------------------------------
uint32_t Trace::push(uint32_t prev, float t, vec3 p, quat q) {
  if (ring.empty()) ring.resize(N);
  if (!top) top = 1;
  Mark &m = ring[top % N];
  m.t = t;
  m.p = p;
  const float k = q.w < 0 ? -32767.f : 32767.f;
  m.q[0] = (int16_t)(q.x * k), m.q[1] = (int16_t)(q.y * k), m.q[2] = (int16_t)(q.z * k), m.q[3] = (int16_t)(q.w * k);
  m.prev = prev;
  return top++;
}

bool Trace::sample(uint32_t last, float t, vec3 &p, quat &q) const {
  uint32_t b = last, a = 0;
  while (b && top - b < N && ring[b % N].t > t) a = b, b = ring[b % N].prev;
  if (!b || top - b >= N) return false;
  auto turn = [&](const Mark &m) { return qnorm({(float)m.q[0], (float)m.q[1], (float)m.q[2], (float)m.q[3]}); };
  const Mark &m = ring[b % N];
  p = m.p, q = turn(m);
  if (a) {
    const Mark &n = ring[a % N];
    const float k = sat((t - m.t) / std::max(1e-4f, n.t - m.t));
    quat o = turn(n);
    if (o.x * q.x + o.y * q.y + o.z * q.z + o.w * q.w < 0) o = {-o.x, -o.y, -o.z, -o.w};
    p = lerp(m.p, n.p, k);
    q = qnorm({lerp(q.x, o.x, k), lerp(q.y, o.y, k), lerp(q.z, o.z, k), lerp(q.w, o.w, k)});
  }
  return true;
}

Stuff stuffOf(int mat, float par) {
  switch (mat) {
    case M_BRICK:
      return STU_BRICK;
    case M_FACADE: {
      const int st = (int)(par * 8 + .5f);
      return st == 0 || st == 2 || st == 6 || st == 7 ? STU_BRICK : STU_STONE;
    }
    case M_SHOPWIN:
    case M_WINDOW:
    case M_PANE:
    case M_CURTAIN:
    case M_SCREEN:
      return STU_GLASS;
    case M_METAL:
    case M_CORRUGATE:
    case M_CARPAINT:
    case M_FENCE:
    case M_SIGN:
      return STU_METAL;
    case M_WOOD:
    case M_PLY:
      return STU_WOOD;
    case M_ASPHALT:
    case M_PAINT:
      return STU_TAR;
    case M_GRASS:
      return STU_EARTH;
    case M_CLOTH:
      return STU_CLOTH;
    default:
      return STU_STONE;
  }
}

// ---- shapes -------------------------------------------------------------------
namespace {
// A broken lump: a ball of eighty faces whose corners are pushed about, flat where it broke
void lump(MB &b, vec3 h, uint32_t seed, float rough) {
  static const float A = .525731f, B = .850651f;
  static const vec3 v[12] = {{-A, 0, B}, {A, 0, B}, {-A, 0, -B}, {A, 0, -B}, {0, B, A}, {0, B, -A}, {0, -B, A}, {0, -B, -A}, {B, A, 0}, {-B, A, 0}, {B, -A, 0}, {-B, -A, 0}};
  static const uint8_t f[20][3] = {{0, 4, 1}, {0, 9, 4}, {9, 5, 4}, {4, 5, 8}, {4, 8, 1}, {8, 10, 1}, {8, 3, 10}, {5, 3, 8}, {5, 2, 3}, {2, 7, 3},
                                   {7, 10, 3}, {7, 6, 10}, {7, 11, 6}, {11, 0, 6}, {0, 1, 6}, {6, 1, 10}, {9, 0, 11}, {9, 11, 2}, {9, 2, 5}, {7, 2, 11}};
  Rng r(seed);
  vec3 cut[7];
  float at[7];
  for (int i = 0; i < 7; i++) cut[i] = r.dir(), at[i] = r.r(.52f, .82f);
  auto shape = [&](vec3 q) {  // the ball, cut by seven planes, a little rough
    q = norm(q);
    float k = 1;
    for (int i = 0; i < 7; i++)
      if (const float c = dot(q, cut[i]); c > .05f) k = std::min(k, at[i] / c);
    const float n = sinf(q.x * 9.1f + seed) * sinf(q.y * 8.3f + seed * 1.7f) * sinf(q.z * 10.7f + seed * .6f);
    k *= 1 + rough * .55f * n;
    return vec3{clampf(q.x * 1.3f * k, -1, 1) * h.x, clampf(q.y * 1.3f * k, -1, 1) * h.y, clampf(q.z * 1.3f * k, -1, 1) * h.z};
  };
  const vec3 col = b.st.col;
  for (auto &t : f)
    for (int s = 0; s < 4; s++) {
      const vec3 a = v[t[0]], c = v[t[1]], e = v[t[2]], ac = norm(a + c), ce = norm(c + e), ea = norm(e + a);
      vec3 x = shape(s == 0 ? a : s == 1 ? ac : s == 2 ? ea : ac), y = shape(s == 0 ? ac : s == 1 ? c : s == 2 ? ce : ce), z = shape(s == 0 ? ea : s == 1 ? ce : s == 2 ? e : ea);
      vec3 n = norm(cross(y - x, z - x));
      if (dot(n, x + y + z) < 0) std::swap(y, z), n = -n;
      b.st.col = col * r.r(.80f, 1.08f);
      const vec3 g = fabsf(n.y) > .6f ? vec3{1, 0, 0} : vec3{0, 1, 0}, u = cross(n, g);
      auto uv = [&](vec3 p) { return vec2{dot(p, g) * 1.3f, dot(p, u) * 1.3f}; };
      const uint32_t i = b.vert(x, n, uv(x));
      b.vert(y, n, uv(y));
      b.vert(z, n, uv(z));
      b.tri(i, i + 1, i + 2);
    }
  b.st.col = col;
}
void shard(MB &b, const vec2 *q, int n, float th) {
  vec2 c;
  for (int i = 0; i < n; i++) c = c + q[i] * (1.f / n);
  for (float s : {1.f, -1.f}) {
    const uint32_t k = b.vert({c.x, th * s, c.y}, {0, s, 0}, {0, 0});
    for (int i = 0; i <= n; i++) b.vert({q[i % n].x, th * s, q[i % n].y}, {0, s, 0}, q[i % n]);
    for (int i = 0; i < n; i++) b.tri(k, k + 1 + i, k + 2 + i);
  }
}
}  // namespace

void Rubble::init() {
  auto make = [&](int k, auto &&fn) {
    Mesh m;
    MB o(&m);
    fn(o);
    vec3 h;
    for (auto &v : m.v) h = {std::max(h.x, fabsf(v.p.x)), std::max(h.y, fabsf(v.p.y)), std::max(h.z, fabsf(v.p.z))};
    size[k] = h;
    mesh[k].upload(m);
  };
  const vec3 clay{.68f, .36f, .26f};
  make(RB_BRICK, [&](MB &o) { o.st = S(clay, M_PLAIN, .95f), o.roundBox({0, 0, 0}, {.105f, .032f, .050f}, .006f), o.st = S(0x9a958a, M_PLAIN, .95f), o.box({.02f, .034f, 0}, {.06f, .004f, .038f}, 4); });
  make(RB_HALF, [&](MB &o) { o.st = S(clay, M_GRIP, .95f), lump(o, {.062f, .034f, .052f}, 5, .22f); });
  make(RB_CHIP, [&](MB &o) { o.st = S(vec3{.55f, .53f, .50f}, M_GRIP, .95f), lump(o, {.030f, .016f, .024f}, 8, .45f); });
  make(RB_LUMP_A, [&](MB &o) { o.st = S(vec3{.55f, .53f, .50f}, M_GRIP, .95f), lump(o, {.13f, .085f, .11f}, 21, .30f); });
  make(RB_LUMP_B, [&](MB &o) { o.st = S(vec3{.52f, .50f, .47f}, M_GRIP, .95f), lump(o, {.09f, .06f, .12f}, 37, .38f); });
  make(RB_REBAR, [&](MB &o) {
    o.st = S(vec3{.54f, .52f, .48f}, M_GRIP, .95f), lump(o, {.17f, .10f, .13f}, 51, .25f);
    o.st = S(0x6a3a22, M_METAL, .7f, 0, .2f);
    for (float z : {-.05f, .045f}) o.cyl({.05f, .01f, z}, {.30f, .03f + z, z * 1.4f}, .009f, .009f, 5), o.cyl({.30f, .03f + z, z * 1.4f}, {.40f, .10f + z, z * 1.8f}, .009f, .009f, 5);
  });
  make(RB_SLAB, [&](MB &o) { o.st = S(vec3{.57f, .55f, .52f}, M_GRIP, .95f), lump(o, {.26f, .045f, .19f}, 63, .24f); });
  make(RB_TAR, [&](MB &o) { o.st = S(vec3{.25f, .25f, .26f}, M_GRIP, .95f), lump(o, {.12f, .045f, .10f}, 77, .30f); });
  make(RB_CLOD, [&](MB &o) { o.st = S(vec3{.38f, .30f, .22f}, M_GRIP, 1), lump(o, {.07f, .05f, .06f}, 91, .40f); });
  const Finish gl = S(vec3{.50f, .62f, .62f}, M_METAL, .06f, 0, .25f);
  make(RB_SHARD_A, [&](MB &o) { const vec2 q[] = {{-.10f, -.03f}, {.09f, -.05f}, {.03f, .08f}}; o.st = gl, shard(o, q, 3, .003f); });
  make(RB_SHARD_B, [&](MB &o) { const vec2 q[] = {{-.16f, .0f}, {.02f, -.05f}, {.17f, .015f}, {-.02f, .04f}}; o.st = gl, shard(o, q, 4, .003f); });
  make(RB_SHARD_C, [&](MB &o) { const vec2 q[] = {{-.06f, -.05f}, {.05f, -.06f}, {.07f, .03f}, {-.01f, .07f}, {-.07f, .02f}}; o.st = gl, shard(o, q, 5, .003f); });
  auto splint = [](MB &o, float L, float w, uint32_t seed) {
    Rng r(seed);
    o.st = S(vec3{.80f, .66f, .47f}, M_WOOD, .9f);
    for (int i = 0; i < 3; i++) {
      const float z = (i - 1) * w, a = -L * r.r(.6f, 1), c = L * r.r(.5f, 1);
      o.cyl({a, r.r(-.004f, .004f), z}, {0, 0, z}, .001f, w * .8f, 4, false);
      o.cyl({0, 0, z}, {c, r.r(-.004f, .004f), z}, w * .8f, .001f, 4, false);
    }
  };
  make(RB_SPLINT_A, [&](MB &o) { splint(o, .13f, .008f, 3); });
  make(RB_SPLINT_B, [&](MB &o) { splint(o, .28f, .015f, 9); });
  make(RB_SCRAP, [&](MB &o) {
    o.st = S(vec3{.55f, .55f, .56f}, M_METAL, .5f, 0, .6f);
    o.quad({-.09f, -.01f, -.05f}, {.0f, .02f, -.06f}, {.01f, .025f, .05f}, {-.08f, .0f, .06f});
    o.quad({.0f, .02f, -.06f}, {.10f, -.02f, -.03f}, {.08f, -.01f, .05f}, {.01f, .025f, .05f});
  });
}

void Rubble::clear() {
  for (Bit &o : b) o.on = o.awake = false;
  awake = live = 0;
}

Rubble::Bit *Rubble::slot(float worth) {
  Bit *k = nullptr;
  float low = 1e9f;
  for (Bit &o : b) {
    if (!o.on) {
      k = &o;
      break;
    }
    const float q = (o.part ? 9.f : o.half.x + o.half.z) * (o.awake ? 2.f : 1.f) / (1 + .06f * len(o.p - hero.p)) / (1 + .004f * (gTime - o.born));
    if (q < low) low = q, k = &o;
  }
  if (k->on && low > worth * 3) return nullptr;
  *k = Bit();
  k->on = k->awake = true;
  k->born = gTime;
  return k;
}

Rubble::Bit *Rubble::add(int kind, vec3 p, vec3 v, float s, vec3 col) {
  Bit *o = slot((size[kind].x + size[kind].z) * s);
  if (!o) return nullptr;
  o->m = &mesh[kind];
  o->s = s;
  o->half = size[kind] * s;
  o->col = col;
  o->p = o->p0 = p;
  o->v = v;
  o->w = r.dir() * r.r(3, 16);
  o->q = o->q0 = qnorm({r.r(-1, 1), r.r(-1, 1), r.r(-1, 1), r.r(-1, 1)});
  o->stuff = kind <= RB_HALF ? STU_BRICK : kind == RB_TAR ? STU_TAR : kind == RB_CLOD ? STU_EARTH : kind >= RB_SHARD_A && kind <= RB_SHARD_C ? STU_GLASS : kind == RB_SPLINT_A || kind == RB_SPLINT_B ? STU_WOOD : kind == RB_SCRAP ? STU_METAL : STU_STONE;
  o->last = track.push(0, gTime, p, o->q);
  return o;
}

Rubble::Bit *Rubble::part(const GpuMesh *m, vec3 p, quat q, vec3 half, vec3 v, vec3 w, int stuff) {
  Bit *o = slot(9);
  if (!o) return nullptr;
  o->m = m;
  o->part = true;
  o->half = half;
  o->col = {1, 1, 1};
  o->p = o->p0 = p;
  o->q = o->q0 = q;
  o->v = v;
  o->w = w;
  o->stuff = stuff;
  o->last = track.push(0, gTime, p, q);
  return o;
}

void Rubble::shower(int stuff, vec3 p, vec3 n, int count, float speed, float big, vec3 col) {
  static const int8_t mix[STU_N][6] = {{RB_BRICK, RB_HALF, RB_HALF, RB_BRICK, RB_LUMP_B, RB_CHIP},     {RB_LUMP_A, RB_CHIP, RB_LUMP_B, RB_CHIP, RB_REBAR, RB_SLAB},
                                      {RB_SHARD_A, RB_SHARD_B, RB_SHARD_C, RB_SHARD_A, RB_SHARD_C, RB_SHARD_B}, {RB_SCRAP, RB_SCRAP, RB_SCRAP, RB_SCRAP, RB_SCRAP, RB_SCRAP},
                                      {RB_SPLINT_A, RB_SPLINT_B, RB_SPLINT_A, RB_SPLINT_B, RB_SPLINT_A, RB_SPLINT_B}, {RB_TAR, RB_CLOD, RB_TAR, RB_CHIP, RB_TAR, RB_CLOD},
                                      {RB_CLOD, RB_CLOD, RB_CLOD, RB_CLOD, RB_CLOD, RB_CLOD},      {RB_CLOD, RB_CLOD, RB_CLOD, RB_CLOD, RB_CLOD, RB_CLOD},
                                      {RB_SPLINT_A, RB_SPLINT_A, RB_SPLINT_A, RB_SPLINT_A, RB_SPLINT_A, RB_SPLINT_A}};
  for (int i = 0; i < count; i++) {
    int k = mix[stuff][r.i(6)];
    if (big < .5f && (k == RB_REBAR || k == RB_SLAB || k == RB_LUMP_A)) k = RB_CHIP;
    if (big < .5f && k == RB_BRICK) k = RB_HALF;
    vec3 d = norm(n + r.dir() * .85f);
    if (dot(d, n) < .05f) d = norm(d + n * .4f);
    const vec3 t = r.dir() * (.12f + .35f * big);
    const float z = r.f(), s = (.55f + .75f * z * z) * clampf(.55f + big * .5f, .5f, 1.35f);
    vec3 c{1, 1, 1};
    if (stuff == STU_BRICK && k <= RB_HALF) c = lerp(vec3{1, 1, 1}, vec3{col.x / .68f, col.y / .36f, col.z / .26f}, .5f) * r.r(.75f, 1.15f);
    if (stuff == STU_STONE) c = lerp(vec3{1, 1, 1}, col * (1 / .6f), .25f) * r.r(.72f, 1.02f);
    if (stuff == STU_WOOD) c = lerp(vec3{1, 1, 1}, col * 1.4f, .3f) * r.r(.8f, 1.1f);
    if (stuff == STU_METAL) c = lerp(vec3{1, 1, 1}, col * 1.6f, .7f);
    if (stuff == STU_SAND) c = vec3{1.7f, 1.6f, 1.3f};
    add(k, p + (t - n * dot(t, n)) + n * (.05f + size[k].x * s * .6f), d * (speed * r.r(.35f, 1.1f)) + vec3{0, r.r(.2f, 1.4f), 0}, s, c);
  }
}

void Rubble::push(vec3 c, float radius, float power) {
  for (Bit &o : b) {
    if (!o.on) continue;
    const vec3 e = o.p - c;
    const float l = len(e);
    if (l > radius) continue;
    const float k = (1 - l / radius) * (6 + 9 * power) / (1 + (o.part ? (o.half.x * o.half.y * o.half.z) * 14 : 0));
    o.v += (e / std::max(l, .2f) + vec3{0, .7f, 0}) * k;
    o.w += r.dir() * (k * 1.6f);
    if (!o.awake) o.last = track.push(o.last, gTime, o.p, o.q);
    o.awake = true;
    o.still = 0;
  }
}

void Rubble::sweep(vec3 lo, vec3 hi, vec3 v) {
  for (Bit &o : b) {
    if (!o.on || o.p.x < lo.x || o.p.x > hi.x || o.p.z < lo.z || o.p.z > hi.z || o.p.y < lo.y - .2f || o.p.y > hi.y || dot(o.v, norm(v)) > len(v) * .7f) continue;
    if (!o.awake) o.last = track.push(o.last, gTime, o.p, o.q);
    o.v = v * r.r(.6f, 1.05f) + vec3{0, r.r(.5f, 2.5f), 0} + r.dir() * (len(v) * .22f);
    o.w = r.dir() * (4 + len(v));
    o.awake = true;
    o.still = 0;
  }
}

void Rubble::vanish(vec3 eye, vec3 fwd, bool all) {
  for (Bit &o : b)
    if (o.on && o.gone > 1e8f) {
      const vec3 e = o.p - eye;
      if (all || dot(e, fwd) < -2 || sqlen(e) > 70 * 70) o.gone = gTime;
    }
}

void Rubble::step(float dt) {
  now = gTime;
  tick++;
  awake = live = 0;
  for (Bit &o : b) {
    if (!o.on) continue;
    if (o.gone + 36 < gTime || (gTime - o.born > 30 && sqlen(flat(o.p - hero.p)) > 260 * 260)) {
      o.on = false;
      continue;
    }
    live++;
    o.p0 = o.p;
    o.q0 = o.q;
    if (!o.awake || o.gone < gTime) continue;
    awake++;
    o.v.y -= 9.81f * dt;
    if (o.stuff == STU_WOOD && !o.part) o.v *= 1 - .5f * dt;
    o.p += o.v * dt;
    float lw = len(o.w);
    if (lw > 26) o.w *= 26 / lw, lw = 26;
    if (lw > 1e-4f) o.q = qnorm(qmul(qaxis(o.w / lw, lw * dt), o.q));
    const vec3 X = qrot(o.q, {1, 0, 0}), Y = qrot(o.q, {0, 1, 0}), Z = qrot(o.q, {0, 0, 1});
    const float h = fabsf(X.y) * o.half.x + fabsf(Y.y) * o.half.y + fabsf(Z.y) * o.half.z, small = std::min(o.half.x, std::min(o.half.y, o.half.z)), R = clampf(small, .04f, .5f);
    vec3 n, c{o.p.x, o.p.y - R * .5f, o.p.z};
    if (W.collide(c, R, .12f, R * .5f, n)) {
      o.p.x = c.x, o.p.z = c.z;
      const float vn = dot(o.v, n);
      if (vn < 0) {
        o.v -= n * (vn * 1.3f);
        o.w += cross(n, o.v) * .8f;
      }
    }
    const float g = W.ground(o.p.x, o.p.z, o.p.y + .35f).y;
    if (o.p.y - h < g) {
      const float hit = -o.v.y;
      o.p.y = std::max(o.p.y, g + h - std::min(.02f, h * .3f));
      if (hit > 0) o.v.y = hit > .8f ? hit * (o.part ? .22f : .30f) : 0;
      const float f = expf(-(o.part ? 5.f : 6.5f) * dt * (1 + std::min(hit, 3.f)));
      o.v.x *= f, o.v.z *= f;
      // it tips over onto the side that is nearest to lying flat, thin things onto their back
      vec3 up = Y;
      float best = fabsf(Y.y) / (o.half.y + .02f);
      if (const float k = fabsf(X.y) / (o.half.x + .02f); k > best) best = k, up = X;
      if (const float k = fabsf(Z.y) / (o.half.z + .02f); k > best) up = Z;
      if (up.y < 0) up = -up;
      const vec3 ax = cross(up, vec3{0, 1, 0});
      o.w = o.w * expf(-9 * dt) + ax * (62 * dt * (.25f / (.25f + std::max(o.half.x, o.half.z))) * 1.6f);
      if (hit > 1.6f) {
        o.w += r.dir() * std::min(5.f, hit);
        if (gTime > quiet[o.stuff] && (o.part || o.half.x > .05f || o.stuff == STU_GLASS)) {
          static const int snd_[STU_N] = {SX_DROP, SX_DROP, SX_GLASS, SX_CLANK, SX_STEP_WOOD, SX_DROP, SX_STEP_SOFT, SX_STEP_SOFT, SX_STEP_SOFT};
          noiseAt(snd_[o.stuff], o.p, sat(hit / 9) * (o.stuff == STU_GLASS ? .22f : o.part ? .5f : .3f), r.r(.8f, 1.2f) * (o.part ? .75f : 1.f));
          quiet[o.stuff] = gTime + .07f;
        }
      }
      if (len(o.v) < .28f && len(ax) < .10f) {
        o.still += dt;
        if (o.still > .22f) {
          const float a = len(ax);
          if (a > 1e-4f) o.q = qnorm(qmul(qaxis(ax / a, asinf(std::min(1.f, a))), o.q));
          const float face = fabsf(up.x - Y.x) + fabsf(up.y - Y.y) < 1e-3f || fabsf(up.x + Y.x) + fabsf(up.y + Y.y) < 1e-3f ? o.half.y : fabsf(dot(up, X)) > .9f ? o.half.x : o.half.z;
          o.p.y = g + face * .96f;
          o.awake = false;
          o.v = o.w = {0, 0, 0};
          o.last = track.push(o.last, gTime, o.p, o.q);
        }
      } else
        o.still = 0;
    } else if (o.p.y < g - 40)
      o.on = false;
    if (o.awake && (tick & 3) == 0) o.last = track.push(o.last, gTime, o.p, o.q);
  }
}

void Rubble::draw(const Snap &s, const View &v) {
  const bool past = s.t < now - 2.5f / 120;
  const float k = past ? 0 : sat((s.t - (now - 1 / 120.f)) * 120);
  const vec3 fwd = norm(v.at - v.eye);
  for (const Bit &o : b) {
    if (!o.on || s.t < o.born || s.t >= o.gone) continue;
    vec3 p = o.p;
    quat q = o.q;
    if (past) {
      if (!track.sample(o.last, s.t, p, q)) continue;
    } else if (o.awake) {
      p = lerp(o.p0, o.p, k);
    }
    const vec3 e = p - v.eye;
    const float l = len(e), big = std::max(o.half.x, o.half.z);
    if (big < l * .0016f || dot(e, fwd) < -big - 1.5f) continue;
    mat4 X = mTrans(p) * mQuat(q);
    if (o.s != 1)
      for (int c = 0; c < 12; c++)
        if (c % 4 != 3) X.m[c] *= o.s;
    R.inst(o.m, X, {o.col.x, o.col.y, o.col.z, o.part ? 0.f : 2.f});
  }
}
