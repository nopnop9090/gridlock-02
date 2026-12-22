// GRIDLOCK '02 - Central Park: trees, schist, the pond, the Saucer, the terrace

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "map/jersey.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"
#include "world/landmarks/east_parts.h"

// ---- trees ------------------------------------------------------------------
// Baked rather than instanced so that a thousand can stand at once: a tapering trunk, a few limbs and big cards of leaves. kind 0 spreading, 1 elm, 2 fir.
void Kit::East::bigTree(float x, float z, float h, unsigned leaf, int seed, int kind) {
  Rng r(seed);
  vec3 b = on(x, z);
  float R0 = kind == 1 ? h * .34f : kind == 2 ? h * .2f : h * .30f;
  vec3 c = b + vec3{0, h * (kind == 1 ? .72f : .64f), 0}, e{R0, h * (kind == 1 ? .25f : .33f), R0};
  if (!nr) {
    if (kind == 2) {
      m.st = S(leaf, M_LEAF, .9f, 0, 1);
      m.cyl(b + vec3{0, h * .1f, 0}, b + vec3{0, h, 0}, R0, .1f, 5, false);
      return;
    }
    m.st = S(0x51443a, M_WOOD, .95f, 0, 1);
    m.cyl(b, b + vec3{0, h * .5f, 0}, h * .03f, h * .02f, 3, false);
    m.crown(c, e, rgb(leaf), (float)seed);
    return;
  }
  m.st = S(kind == 2 ? 0x4a3424 : 0x51443a, M_WOOD, .95f, 0, 1);
  float rt = h * .027f;
  vec3 lean{r.r(-.05f, .05f) * h, 0, r.r(-.05f, .05f) * h}, t1 = b + vec3{0, h * .38f, 0} + lean;
  m.cyl(b - vec3{0, .3f, 0}, b + vec3{0, .5f, 0} + lean * .05f, rt * 1.7f, rt * 1.05f, 8, false);
  m.cyl(b + vec3{0, .5f, 0} + lean * .05f, t1, rt * 1.05f, rt * .8f, 8, false);
  if (kind == 2) {
    m.cyl(t1, b + vec3{0, h * .98f, 0}, rt * .8f, .02f, 5, false);
    for (int i = 0; i < 8; i++) {
      float t = i / 8.f, w = R0 * (1 - t) * r.r(.92f, 1.1f) + .25f;
      vec3 q = b + vec3{0, h * (.13f + .80f * t), 0};
      m.st = S(rgb(leaf) * r.r(.75f, 1.15f), M_LEAF, .9f, 0, 1);
      uint32_t v0 = (uint32_t)m.out->v.size();
      m.cyl(q, q + vec3{0, h * .20f, 0}, w, .10f, 9, false);
      m.cyl(q + vec3{0, h * .02f, 0}, q + vec3{0, h * .17f, 0}, w * .8f, .06f, 9, false);
      for (size_t v = v0; v < m.out->v.size(); v++) m.out->v[v].uv = m.out->v[v].uv * 1.7f;
    }
    leaves(b + vec3{0, h * .35f, 0}, {R0 * .85f, h * .22f, R0 * .85f}, 22, .5f, leaf, r);
  } else {
    int n = kind == 1 ? 6 : 5;
    for (int i = 0; i < n; i++) {
      float a = TAU * i / n + r.r(-.4f, .4f), q = r.r(.45f, .75f);
      vec3 t2 = lerp(t1, c, r.r(.2f, .5f)) + vec3{cosf(a) * R0 * q * .6f, 0, sinf(a) * R0 * q * .6f},
           t3 = c + vec3{cosf(a) * R0 * q, e.y * r.r(.0f, .5f), sinf(a) * R0 * q};
      m.cyl(t1 - vec3{0, h * .04f * (i & 1), 0}, t2, rt * .5f, rt * .32f, 5, false);
      m.cyl(t2, t3, rt * .32f, rt * .1f, 4, false);
    }
    leaves(c, e, 92, h * .066f, leaf, r);
    leaves(c + vec3{0, e.y * .1f, 0}, e * .70f, 34, h * .075f, leaf, r);
  }
  k.solid(SOL_CYL, b, {rt * 1.15f, 0, rt * 1.15f}, 0, b.y - .5f, b.y + h * .5f, b.y + h * .5f, SF_WOOD);
  if (kind != 2 && r.chance(.75f)) litter(x + r.r(-1.5f, 1.5f), z + r.r(-1.5f, 1.5f), R0 * .85f, leaf, r);
}

// Fallen leaves: small cutout cards lying on the slope, thickest near (x, z).
void Kit::East::litter(float x, float z, float s, unsigned c, Rng &r) {
  int n = (int)(s * 9);
  for (int i = 0; i < n; i++) {
    float a = r.r(0, TAU), q = s * 1.35f * r.f(), px = x + cosf(a) * q, pz = z + sinf(a) * q, e = r.r(.22f, .42f), t = r.r(0, TAU);
    if (built(px, pz) || !inPark(px, pz)) continue;
    vec3 nn = terrainN(px, pz), u = norm(cross(nn, vec3{cosf(t), 0, sinf(t)})) * e, w = cross(norm(u), nn) * e, p = on(px, pz, .03f + .004f * (i & 3));
    m.st = S(rgb(c) * r.r(.62f, .95f), M_LEAF, .9f, 0, .25f);
    vec2 o{(float)r.i(9), (float)r.i(9)};
    uint32_t v = m.vert(p - u - w, nn, o);
    m.vert(p + u - w, nn, {o.x + 1, o.y});
    m.vert(p + u + w, nn, {o.x + 1, o.y + 1});
    m.vert(p - u + w, nn, {o.x, o.y + 1});
    m.tri(v, v + 1, v + 2);
    m.tri(v, v + 2, v + 3);
  }
}

unsigned Kit::East::autumn(Rng &r, float x, float z) {
  static const unsigned c[] = {0xd8a02a, 0xc8702a, 0xa83c26, 0xe0b63e, 0x8f8a2c, 0x64802e, 0xc05a24, 0x567a2c};
  float t = .5f + .5f * sinf(x * .021f + 1) * sinf(z * .026f);
  return c[(int)(t * 5.9f + r.r(0, 2.99f)) % 8];
}

void Kit::East::woods() {
  const Raster &ra = raster();
  const float g = 10.5f;
  for (int j = (int)floorf(cell.z / g); j <= (int)floorf(cell.w / g); j++)
    for (int i = (int)floorf(cell.x / g); i <= (int)floorf(cell.y / g); i++) {
      Rng r((unsigned)i * 73856093u ^ (unsigned)j * 19349663u);
      float x = (i + r.r(.1f, .9f)) * g, z = (j + r.r(.1f, .9f)) * g;
      if (!in(x, z) || !inPark(x, z) || x < PARK_X0 + 2.5f || x > PARK_X1 - 2.5f || z > PARK_Z1 - 2.5f || ra.at(x, z) & (PATH | ROAD | KEEP) || z < -1402)
        continue;
      if (len(vec2{x, z} - POND) < 49 || lawn(x, z) < 1) continue;
      bool rk = false;
      for (vec4 q : rocks()) rk |= len(vec2{x - q.x, z - q.y}) < q.z;
      if (rk) continue;
      float d = .5f + .5f * sinf(x * .033f + 2) * sinf(z * .039f + .5f);
      if (!r.chance(lerp(.42f, 1.f, d))) continue;
      int kind = r.chance(.07f) ? 2 : r.chance(.15f) ? 1 : 0;
      bigTree(x, z, kind == 2 ? r.r(9, 14) : r.r(9, 15), kind == 2 ? 0x34502c : autumn(r, x, z), r.i(1 << 20), kind);
    }
  for (int s : {-1, 1})
    for (int row = 0; row < 2; row++)
      for (int i = 0; i < 9; i++) {
        float x = 544 + s * (7.4f + row * 6.5f), z = -1066 - i * 8.6f - row * 4.3f;
        if (z < -1136 || !in(x, z) || (ra.at(x, z - 1) | ra.at(x, z + 1)) & PATH) continue;
        Rng r(i * 31 + row * 7 + s);
        bigTree(x, z, r.r(14, 16.5f), r.chance(.7f) ? 0xe0b030 : 0xc88a2a, 900 + i * 4 + row * 2 + s, 1);
        if (nr && !row && !((raster().at(544 + s * 6.6f, z + 5.2f) | raster().at(544 + s * 6.6f, z + 3.4f)) & PATH)) {
          float bx = x - s * 1.5f;
          k.prop(PR_BENCH, on(bx, z + 4.3f), s > 0 ? PI / 2 : -PI / 2);
        }
      }
  if (nr) {
    Rng r((unsigned)(cell.x * 7 + cell.z));
    for (int i = 0; i < 26; i++) {
      float x = r.r(cell.x, cell.y), z = r.r(cell.z, cell.w);
      if (!inPark(x, z) || ra.at(x, z) & (PATH | ROAD) || built(x, z) || lawn(x, z) < .8f) continue;
      litter(x, z, r.r(1.4f, 2.8f), autumn(r, x, z), r);
    }
  }
}

// ---- schist -----------------------------------------------------------------
void Kit::East::outcrop(vec4 q, int seed) {  // tilted slabs, each a little smaller than the one below; drawn exactly as they collide
  Rng r(seed);
  float lo = 1e9f;
  for (int i = 0; i < 8; i++) lo = std::min(lo, gy(q.x + cosf(i * .785f) * q.z, q.y + sinf(i * .785f) * q.z));
  float y = gy(q.x, q.y);
  vec2 c{q.x, q.y}, dr{r.r(-.16f, .16f) * q.z, r.r(-.16f, .16f) * q.z};
  float ph = r.r(0, 6);
  int n = q.w > 2 ? 4 : 3;
  Finish f = S(0x7a766e, M_ROCK, .9f);
  for (int l = 0; l < n; l++) {
    float R = q.z * (1 - .21f * l), t = y + q.w * (l + 1) / n - (l ? 0 : .1f);
    Poly p;
    for (int i = 0; i < 6; i++) {
      float a = ph - TAU * i / 6 + r.r(-.22f, .22f), e = R * r.r(.72f, 1.02f);
      p.push_back({c.x + cosf(a) * e * 1.2f, c.y + sinf(a) * e * .82f});
    }
    c = c + dr;
    Poly in;
    vec2 m0{0, 0};
    for (vec2 v : p) m0 = m0 + v * (1 / 6.f);
    for (vec2 v : p) in.push_back(mid(v, m0, .10f));
    m.st = f;
    for (int i = 0; i < 6; i++) {
      vec2 a = p[i], b = p[(i + 1) % 6], a2 = in[i], b2 = in[(i + 1) % 6];
      float y0 = l ? t - q.w / n - .4f : lo - 1;
      m.quad({a.x, y0, a.y}, {b.x, y0, b.y}, {b.x, t - .16f, b.y}, {a.x, t - .16f, a.y});
      m.quad({a.x, t - .16f, a.y}, {b.x, t - .16f, b.y}, {b2.x, t, b2.y}, {a2.x, t, a2.y});
    }
    lid(in, t, f);
    if (nr) k.solidPoly(p, lo - 1, t - .02f, SF_CONCRETE);
  }
}

void Kit::East::launchRock() {  // a whaleback of bare rock beside the drive: run up it with enough speed and it throws you
  const vec3 c = on(506, -958);
  const float L = 7, w = 3.2f, h = 2.3f;
  float y0 = gy(499, -958) - .02f;
  Finish f = S(0x7a766e, M_ROCK, .9f);
  if (nr) k.solid(SOL_WEDGE, c, {L, 0, w}, 0, y0 - 1, y0, y0 + h, SF_CONCRETE);
  m.st = f;
  auto P = [&](float u, float v, float d) { return vec3{c.x + u, y0 + h * (u + L) / (2 * L) - d, c.z + v}; };
  m.quad(P(-L, w, 0), P(L, w, 0), P(L, -w, 0), P(-L, -w, 0));
  Rng r(4);
  vec3 pa[2], pb[2];
  const int n = 9;
  for (int s = 0; s < 2; s++) {
    float e = s ? w : -w;
    for (int i = 0; i <= n; i++) {
      float u = lerp(-L, L, (float)i / n), o = r.r(.5f, 1.4f) * (s ? 1 : -1);
      vec3 a = P(u, e, 0), b{c.x + u, gy(c.x + u, c.z + e + o) - .3f, c.z + e + o};
      if (i) m.quad(pa[s], a, b, pb[s]);
      pa[s] = a;
      pb[s] = b;
    }
  }
  m.quad(P(L, -w, 0), P(L, w, 0), pb[1], pb[0]);
}

// ---- the pond: stone arch bridge between two rocky points, jetty, boats, birds ----
void Kit::East::bridge() {
  const vec3 o{676.5f, 0, -1031.5f}, d = yawDir(PI / 4), s{-d.z, 0, d.x};
  auto P = [&](float a, float e, float y) { return vec3{o.x, y, o.z} + d * a + s * e; };
  const float E = .30f, HL = 14.5f, W2 = 2.7f, RISE = 1.4f;
  auto deck = [&](float a) {
    float t = a / HL;
    return E + RISE * (1 - t * t);
  };
  Finish st = S(0x9a9184, M_STONE, .85f, 0, .7f), dk = S(0x77726a, M_ASPHALT, .9f), rk = S(0x7a766e, M_ROCK, .9f), gr = S(0x5a6a34, M_GRASS, .95f);
  for (float e : {-1.f, 1.f}) {
    float a0 = e < 0 ? -36 : 13.5f, a1 = e < 0 ? -13.5f : 33;
    float w0 = e < 0 ? 10 : 5, w1 = e < 0 ? 5 : 10;
    vec3 q[4] = {P(a0, w0, E), P(a1, w1, E), P(a1, -w1, E), P(a0, -w0, E)};
    m.st = gr;
    m.quad(q[0], q[1], q[2], q[3]);
    m.st = rk;
    for (int i = 0; i < 4; i++) {
      vec3 a = q[i], b = q[(i + 1) & 3], x{0, -2.2f, 0}, u = norm(cross(b - a, vec3{0, 1, 0})) * 1.1f;
      m.quad(a + x + u, b + x + u, b, a);
    }
    m.st = dk;
    float ae = e < 0 ? a0 - 2 : a1 + 1;
    m.quad(P(std::min(a0, ae), 1.7f, E + .02f), P(std::max(a1, ae), 1.7f, E + .02f), P(std::max(a1, ae), -1.7f, E + .02f),
           P(std::min(a0, ae), -1.7f, E + .02f));
    if (nr) {
      k.solidPoly({{q[0].x, q[0].z}, {q[1].x, q[1].z}, {q[2].x, q[2].z}, {q[3].x, q[3].z}}, -2, E, SF_GRASS);
      k.solid(SOL_BOX, P((a0 + a1) * .5f, 0, 0), {(a1 - a0) * .5f, 0, 1.7f}, PI / 4, -1, E + .01f, E + .01f, SF_CONCRETE);
      Rng r(e > 0 ? 3 : 8);
      for (int i = 0; i < 22; i++) {
        float t = r.f(), v = lerp(w0, w1, t) + r.r(-.1f, .9f);
        m.st = rk;
        m.roundBox(P(lerp(a0, a1, t), i & 1 ? v : -v, E - r.r(.3f, .9f)), {r.r(.5f, 1.4f), r.r(.4f, .8f), r.r(.5f, 1.2f)}, .25f);
      }
      for (int i = 0; i < 9; i++) {
        float a = r.r(a0 + 1, a1 - 2), v = (r.chance(.5f) ? 1 : -1) * r.r(3.4f, lerp(w0, w1, (a - a0) / (a1 - a0)) - .3f);
        if (i < 5) {
          m.st = rk;
          m.roundBox(P(a, v, E), {r.r(.4f, .9f), r.r(.3f, .7f), r.r(.4f, .9f)}, .25f);
        } else
          shrub(P(a, v, E), r.r(2.2f, 3.6f), i & 1 ? 0xb8862a : 0x6a7a2c, i + 40, 50);
      }
    }
  }
  const int n = nr ? 12 : 6;
  Arch ar{HL, 7.4f, -1.8f, -.75f, 2.0f};
  const int na = nr ? 14 : 6;
  for (int i = 0; i < n; i++) {
    float a = lerp(-HL, HL, (float)i / n), b = lerp(-HL, HL, (i + 1.f) / n), ya = deck(a), yb = deck(b);
    m.st = dk;
    m.quad(P(a, W2, ya), P(b, W2, yb), P(b, -W2, yb), P(a, -W2, ya));
    if (nr) {
      bool up = yb > ya;
      k.solid(SOL_WEDGE, P((a + b) * .5f, 0, 0), {(b - a) * .5f + .002f, 0, W2}, up ? PI / 4 : PI / 4 + PI, std::min(ya, yb) - 1, std::min(ya, yb),
              std::max(ya, yb), SF_CONCRETE);
    }
    for (float e : {-1.f, 1.f}) {
      float i0 = e * W2, i1 = e * (W2 + .42f), H = .95f;
      m.st = st;
      m.quad(P(a, i0, ya), P(b, i0, yb), P(b, i0, yb + H), P(a, i0, ya + H));
      m.st = S(0xb0a898, M_STONE, .7f, 0, 1);
      m.quad(P(a, i0 - e * .05f, ya + H), P(b, i0 - e * .05f, yb + H), P(b, i1 + e * .05f, yb + H), P(a, i1 + e * .05f, ya + H));
      if (nr) {
        bool up = yb > ya;
        k.solid(SOL_WEDGE, P((a + b) * .5f, (i0 + i1) * .5f, 0), {(b - a) * .5f, 0, .21f}, up ? PI / 4 : PI / 4 + PI, std::min(ya, yb) - .6f,
                std::min(ya, yb) + H, std::max(ya, yb) + H, SF_CONCRETE, true);
      }
    }
  }
  for (float e : {-1.f, 1.f}) {
    MB w = e > 0 ? k.facade(P(-HL, W2 + .42f, 0), d, s) : k.facade(P(HL, -W2 - .42f, 0), d * -1.f, s * -1.f);
    auto top = [&](float x) { return deck(x - HL) + .95f; };
    w.st = st;
    for (int i = 0; i < na; i++) {
      vec2 p = arcAt((float)i / na, ar.hw, ar.rise, false), q = arcAt((i + 1.f) / na, ar.hw, ar.rise, false);
      w.quad({ar.cx + p.x, ar.spring + p.y, 0}, {ar.cx + q.x, ar.spring + q.y, 0}, {ar.cx + q.x, top(ar.cx + q.x), 0}, {ar.cx + p.x, top(ar.cx + p.x), 0});
      if (e > 0) {
        w.st = S(0x7f776a, M_STONE, .9f, 0, .7f);
        float D = -2 * (W2 + .42f);
        w.quad({ar.cx + q.x, ar.spring + q.y, 0}, {ar.cx + p.x, ar.spring + p.y, 0}, {ar.cx + p.x, ar.spring + p.y, D}, {ar.cx + q.x, ar.spring + q.y, D});
        w.st = st;
      }
    }
    for (float x : {0.f, ar.cx + ar.hw}) {
      float x2 = x + ar.cx - ar.hw;
      w.quad({x, -1.8f, 0}, {x2, -1.8f, 0}, {x2, top(x2), 0}, {x, top(x), 0});
    }
    archTrim(w, ar, .55f, .10f, S(0xb0a898, M_STONE, .8f, 0, 1), false);
    if (nr) {
      std::vector<vec3> r;
      for (int i = 0; i <= n; i++) {
        float a = lerp(-HL, HL, (float)i / n);
        r.push_back(P(a, e * (W2 + .02f), deck(a) + .96f));
      }
      k.rail(r, SF_CONCRETE, "Pond Bridge");
    }
    for (float a : {-HL, HL})
      box(P(a, e * (W2 + .21f), 0) - vec3{.42f, 0, .42f}, P(a, e * (W2 + .21f), 0) + vec3{.42f, E + 1.35f, .42f}, st, SF_CONCRETE, true);
  }
}

void Kit::East::rowboat(vec3 p, float yaw, unsigned c) {
  MB w = k.mb();
  w.X = mAt(p, yaw);
  Finish f = S(c, M_CARPAINT, .5f);
  w.st = f;
  const float X[] = {-1.7f, -1.1f, 0, 1.0f, 1.9f}, B[] = {.45f, .62f, .68f, .52f, .04f}, T[] = {.40f, .34f, .32f, .38f, .52f};
  for (int i = 0; i < 4; i++)
    for (float e : {-1.f, 1.f}) {
      vec3 a{X[i], T[i], e * B[i]}, b{X[i + 1], T[i + 1], e * B[i + 1]}, a2{X[i], -.1f, e * B[i] * .55f}, b2{X[i + 1], -.1f, e * B[i + 1] * .55f};
      w.quad(a2, b2, b, a);
    }
  w.quad({X[0], -.1f, -.25f}, {X[0], -.1f, .25f}, {X[0], .4f, .45f}, {X[0], .4f, -.45f});
  w.st = S(0x8a6a44, M_WOOD, .8f);
  w.bbox({-1.7f, -.02f, -.4f}, {1.4f, .02f, .4f});
  for (float x : {-1.2f, 0.f, .9f}) w.bbox({x - .13f, .22f, -.58f}, {x + .13f, .26f, .58f});
  if (nr)
    for (float e : {-1.f, 1.f}) w.cyl({-.6f, .36f, e * .3f}, {1.2f, .42f, e * .45f}, .025f, .03f, 5, false);
}

void Kit::East::bird(vec3 p, float yaw, bool swan, unsigned c) {
  MB w = k.mb();
  w.X = mAt(p, yaw);
  float s = swan ? 1 : .55f;
  w.st = S(swan ? c : 0x6a5a44, M_PLAIN, .9f);
  w.ball(vec3{0, .10f, 0} * s, vec3{.42f, .22f, .24f} * s, 8, 5);
  w.ball(vec3{-.36f, .2f, 0} * s, vec3{.2f, .1f, .12f} * s, 6, 4);
  if (swan) {
    w.cyl({.32f, .15f, 0}, {.46f, .55f, 0}, .07f, .05f, 6, false);
    w.cyl({.46f, .55f, 0}, {.38f, .80f, 0}, .05f, .045f, 6, false);
    w.ball({.44f, .84f, 0}, {.12f, .07f, .07f}, 6, 4);
    w.st = S(0xe8842a, M_PLAIN, .6f);
    w.cyl({.54f, .83f, 0}, {.68f, .79f, 0}, .035f, .01f, 5);
  } else {
    w.st = S(0x1f5a3a, M_PLAIN, .5f);
    w.ball({.24f, .22f, 0}, {.09f, .08f, .07f}, 6, 4);
    w.st = S(0xd8b02a, M_PLAIN, .6f);
    w.box({.35f, .20f, 0}, {.05f, .015f, .03f});
  }
}

void Kit::East::shore() {  // boat hire on the west bank, reeds and stones round the edge
  Finish wd = S(0x8a6a48, M_WOOD, .85f);
  box({606, .20f, -1011.6f}, {620, .32f, -1009.4f}, wd, SF_WOOD);
  box({619, .20f, -1018.5f}, {621.6f, .32f, -1002.5f}, wd, SF_WOOD);
  if (nr) {
    for (vec2 q : {vec2{612, -1011.6f}, vec2{612, -1009.4f}, vec2{619.2f, -1018}, vec2{621.4f, -1018}, vec2{619.2f, -1003}, vec2{621.4f, -1003},
                   vec2{621.4f, -1010.5f}})
      cyl({q.x, -1.8f, q.y}, 2.7f, .11f, .10f, 8, wd, SF_WOOD);
    k.rail({{621.6f, .33f, -1018.5f}, {621.6f, .33f, -1002.5f}}, SF_WOOD, "Boat Jetty");
  }
  static const unsigned bc[] = {0x2a6a4a, 0xb8342a, 0x2a5a8a, 0xe0d8c0, 0x2a6a4a, 0xc88a2a};
  for (int i = 0; i < 6; i++)
    rowboat({i < 3 ? 623.6f : 617.2f - (i & 1) * .6f, POND_Y, i < 3 ? -1016 + i * 5.2f : -1019 + (i - 3) * 4.4f + (i > 4 ? 6.4f : 0)},
            i < 3 ? .2f * i : PI + .3f, bc[i]);
  rowboat({648, POND_Y, -988}, .9f, 0xb8342a);
  rowboat({668, POND_Y, -1000}, 2.6f, 0x2a5a8a);
  {
    float y = gy(592, -1006) + .1f;
    box({588, y - 1, -1009}, {594, y + 2.9f, -1003}, S(0x4a6a50, M_WOOD, .9f), SF_WOOD);
    hip(587, 595, -1010, -1002, y + 2.9f, y + 4.9f, 3.2f, S(0x5a4a40, M_ROOF));
    MB w = fr({594, -1003}, {594, -1009}, y);
    decal(w, {.3f, 2.05f, .05f}, {5.4f, 0, 0}, {0, .82f, 0}, tBoat, .04f);
    w.st = dark();
    w.quad({1.2f, .95f, .04f}, {4.8f, .95f, .04f}, {4.8f, 1.95f, .04f}, {1.2f, 1.95f, .04f});
    w.st = wd;
    w.bbox({1, .85f, 0}, {5, .95f, .5f});
  }
  if (!nr) return;
  Rng r(77);
  for (int i = 0; i < 70; i++) {
    float a = r.r(0, TAU), q = r.r(41.6f, 44.5f);
    vec3 p{POND.x + cosf(a) * q, 0, POND.y + sinf(a) * q};
    if ((a > 2.8f && a < 3.6f) || (a > 4.9f && a < 6.1f)) continue;
    p.y = gy(p.x, p.z);
    if (i % 4 == 0) {
      m.st = S(0x6f6b64, M_ROCK, .9f);
      m.roundBox(p, {r.r(.3f, .8f), r.r(.2f, .5f), r.r(.3f, .8f)}, .18f);
      continue;
    }
    for (int j = 0; j < 7; j++) {
      vec3 b = p + vec3{r.r(-.6f, .6f), -.1f, r.r(-.6f, .6f)}, t = b + vec3{r.r(-.2f, .2f), r.r(.9f, 1.7f), r.r(-.2f, .2f)}, s = yawDir(r.r(0, 6)) * .035f;
      m.st = S(rgb(0x8a7a3a) * r.r(.7f, 1.2f), M_PLAIN, .9f);
      m.quad(b - s, b + s, t + s * .3f, t - s * .3f);
    }
  }
  for (int i = 0; i < 9; i++) {
    float a = r.r(0, TAU), q = r.r(8, 30);
    bird({POND.x - 8 + cosf(a) * q, POND_Y, POND.y + 6 + sinf(a) * q * .8f}, r.r(0, 6), i < 3);
  }
}

// ---- the Saucer: an old skating rink poured into a bowl ---------------------
void Kit::East::saucer() {
  const float cx = 532, cz = -1005, y0 = .95f, D = 2, H = 1.6f, DK2 = 1.25f, R = (D * D + H * H) / (2 * H), am = asinf(D / R);
  const Poly in = cham(cx - 12, cx + 12, cz - 7, cz + 7, 4.2f);
  Finish con = S(0xb0aca4, M_STONE, .6f, 0, 1), dk = S(0x9a968e, M_STONE, .75f, 0, 1);
  auto off = [&](float s) {
    Poly p;
    int n = (int)in.size();
    for (int i = 0; i < n; i++) {
      vec2 a = in[(i + n - 1) % n], b = in[i], c = in[(i + 1) % n], d1 = norm(b - a), d2 = norm(c - b), n1{-d1.y, d1.x}, n2{-d2.y, d2.x}, h = norm(n1 + n2);
      p.push_back(b + h * (s / dot(h, n1)));
    }
    return p;
  };
  const int N = nr ? 10 : 4;
  lid(in, y0 + .006f, con);
  std::vector<Poly> ring;
  std::vector<float> hy, ny;
  for (int i = 0; i <= N; i++) {
    float a = am * i / N;
    ring.push_back(off(R * sinf(a)));
    hy.push_back(y0 + R - R * cosf(a));
    ny.push_back(a);
  }
  const Poly lip = ring.back(), out = off(D + 2 * DK2), foot = off(D + 2 * DK2 + 3.6f);
  int n = (int)in.size();
  for (int e = 0; e < n; e++) {
    int f = (e + 1) % n;
    vec2 dir = norm(in[f] - in[e]), nn{-dir.y, dir.x};
    vec3 o{nn.x, 0, nn.y};
    for (int i = 0; i < N; i++) {
      auto nm = [&](int q) { return vec3{-o.x * sinf(ny[q]), cosf(ny[q]), -o.z * sinf(ny[q])}; };
      vec2 a = ring[i][e], b = ring[i][f], c = ring[i + 1][f], d = ring[i + 1][e];
      m.st = con;
      uint32_t v = m.vert({a.x, hy[i], a.y}, nm(i), {dot(a, dir), hy[i] * 1.2f});
      m.vert({b.x, hy[i], b.y}, nm(i), {dot(b, dir), hy[i] * 1.2f});
      m.vert({c.x, hy[i + 1], c.y}, nm(i + 1), {dot(c, dir), hy[i + 1] * 1.2f});
      m.vert({d.x, hy[i + 1], d.y}, nm(i + 1), {dot(d, dir), hy[i + 1] * 1.2f});
      m.tri(v, v + 1, v + 2);
      m.tri(v, v + 2, v + 3);
    }
    float yt = y0 + H;
    auto q3 = [](vec2 p, float y) { return vec3{p.x, y, p.y}; };
    m.st = dk;
    m.quad(q3(lip[e], yt), q3(lip[f], yt), q3(out[f], yt), q3(out[e], yt));
    m.st = S(0x5a6a34, M_GRASS, .95f);
    m.quad(q3(out[e], yt), q3(out[f], yt), q3(foot[f], gy(foot[f].x, foot[f].y) - .25f), q3(foot[e], gy(foot[e].x, foot[e].y) - .25f));
    if (nr) {
      m.st = S(0xc8ccd0, M_METAL, .28f, 0, .95f);
      m.cyl(q3(lip[e], yt), q3(lip[f], yt), .035f, .035f, 8, false);
      m.st = S(0x3a6a8a, M_PAINT, .7f);
      vec2 l2 = mid(lip[e], in[e], .10f), l3 = mid(lip[f], in[f], .10f);
      m.quad(q3(l2, yt - .30f), q3(l3, yt - .30f), q3(mid(lip[f], in[f], .03f), yt - .10f), q3(mid(lip[e], in[e], .03f), yt - .10f));
    }
    if (!nr) continue;
    vec2 c = (in[e] + in[f]) * .5f;
    float hw = len(in[f] - in[e]) * .5f, yaw = atan2f(nn.y, nn.x), tn = tanf(PI / 8);
    vec3 o0{c.x, 0, c.y};
    k.solid(SOL_QUARTER, o0 + o * (D * .5f), {D * .5f, 0, hw + tn * D}, yaw, y0 - 1.5f, y0, yt, SF_CONCRETE);
    k.solid(SOL_BOX, o0 + o * (D + DK2), {DK2, 0, hw + tn * (D + 2 * DK2)}, yaw, y0 - 1.5f, yt, yt, SF_CONCRETE);
    k.rail({q3(lip[e], yt + .035f), q3(lip[f], yt + .035f)}, SF_METAL, "Saucer Coping");
    float gl = std::min(gy(foot[e].x, foot[e].y), gy(foot[f].x, foot[f].y)) - .25f;
    k.solid(SOL_WEDGE, o0 + o * (D + 2 * DK2 + 1.8f), {1.8f, 0, hw + tn * (D + 2 * DK2)}, yaw + PI, -1.5f, gl, yt, SF_GRASS);
  }
  solidP(in, -1, y0);
  float yt = y0 + H;
  if (nr) {
    ledge({cx - 3, y0, cz - .6f}, {cx + 3, y0 + .34f, cz + .6f}, "Saucer Island", 0x6a6a70);
    k.pipeRail({cx - 9.5f, y0 + .5f, cz + 2.6f}, {cx - 5, y0 + .5f, cz + 2.6f}, .035f, S(0xd8a02a, M_METAL, .4f), "Saucer Rail", 2.2f);
    m.st = S(0xf0c040, M_PAINT, .7f);
    hoop({cx + 7.5f, y0 + .01f, cz}, {1, 0, 0}, {0, 0, 1}, 1.6f, .05f, 24);
  }
  // ramped paths up to the rim at both ends
  for (float e : {-1.f, 1.f}) {
    float x = cx + e * (12 + D + 2 * DK2), L = 9, yb = gy(x + e * L, cz) - .02f;
    slope({x + e * L, yb, cz}, e < 0 ? 0 : PI, L, 3.2f, yt - yb, S(0x8a857c, M_STONE, .8f, 0, 1));
    for (float z : {-4.6f, 4.6f}) lantern({x - e * .6f, yt, cz + z});
    if (nr)
      for (float z : {-3.f, 3.f}) k.prop(PR_BENCH, {x - e * .5f, yt, cz + z}, e < 0 ? -PI / 2 : PI / 2);
  }
}

// ---- the mall's end: a stone terrace, two flights of steps, the angel's fountain below ----
void Kit::East::terrace() {
  const float X0 = 524, X1 = 564, T = 4.7f, A = 2.5f, B = 1.45f;
  Finish st = S(0xb09a78, M_STONE, .8f, 0, .8f), pv = S(0xa06a50, M_PAVER, .8f), tr = S(0xb8a684, M_STONE, .7f, 0, 1), as = S(0x4a494c, M_ASPHALT, .9f);
  auto slab = [&](float x0, float x1, float z0, float z1, float y, Finish f) {
    paving(x0, x1, z0, z1, y, f);
    walls(rc(x0, x1, z0, z1), std::min(y, 0.f) - 1.4f, y - .002f, st);
    if (nr) k.solidBox({x0, -2, z0}, {x1, y, z1}, SF_CONCRETE);
  };
  slab(X0, X1, -1172, -1150, T, pv);
  slab(528, 560, -1192, -1172, A, pv);
  slab(528, 560, -1240, -1192, B, pv);
  paving(X0, X1, -1165.1f, -1156.9f, T + .01f, as);
  decal(m, {536, T + .012f, -1151.5f}, {16, 0, 0}, {0, 0, -5}, tTile);
  slope({544, 4.36f, -1132}, -PI / 2, 18, 11, T - 4.36f, S(0x8d857a, M_PAVER, .8f));
  slope({502, 1.3f, -1161}, 0, 22, 8.2f, T - 1.3f, as, SF_ASPHALT);
  slope({586, 2.26f, -1161}, PI, 22, 8.2f, T - 2.26f, as, SF_ASPHALT);
  for (float e : {-1.f, 1.f}) {
    float x = e < 0 ? X0 : X1;
    for (auto z : {vec2{-1150, -1156.7f}, vec2{-1165.3f, -1172}}) balustrade({x, T, z.x}, {x, T, z.y}, 1, tr, true, "Terrace Balustrade");
    balustrade({544 + e * 6, T, -1150}, {x, T, -1150}, 1, tr);
    balustrade({544 + e * 14.6f, T, -1172}, {x, T, -1172}, 1, tr, true, "Terrace Balustrade");
    for (float z : {-1156.4f, -1165.6f}) {
      box({x - .5f, T, z - .5f}, {x + .5f, T + 1.5f, z + .5f}, tr, SF_CONCRETE);
      m.st = tr;
      if (nr) m.ball({x, T + 1.85f, z}, {.38f, .38f, .38f}, 14, 9);
    }
    float px = 544 + e * 14.6f;
    box({px - .55f, A, -1172.4f}, {px + .55f, T + 1.7f, -1171.2f}, tr, SF_CONCRETE);
    decal(m, {px - .5f, T - 1.6f, -1172.42f}, {1, 0, 0}, {0, 1.6f, 0}, tTile);
    x = 544 + e * 16;
    for (auto z : {vec2{-1172, -1192}, vec2{-1192, -1240}}) {
      float y = z.x > -1180 ? A : B;
      balustrade({x, y, z.x - (y == A ? 0 : 1)}, {x, y, z.y}, .95f, tr, true, "Terrace Balustrade");
    }
  }
  stairs({544, A, -1176.81f}, PI / 2, 28, 13, (T - A) / 13, .37f, S(0xb4a68c, M_STONE, .7f, 0, 1), 1, 2);
  stairs({544, B, -1194.52f}, PI / 2, 24, 6, .175f, .42f, S(0xb4a68c, M_STONE, .7f, 0, 1), 1, 2);
  for (float e : {-1.f, 1.f}) {
    ledge({544 + e * 14 - .5f, A, -1188}, {544 + e * 14 + .5f, A + .45f, -1181}, "Terrace Bench", 0xa89878);
    ledge({544 + e * 14 - .5f, B, -1230}, {544 + e * 14 + .5f, B + .45f, -1222}, "Terrace Bench", 0xa89878);
    for (float z : {-1190.8f, -1238.5f}) lantern({544 + e * 15, z < -1200 ? B : A, z});
  }
  balustrade({535.4f, B, -1240}, {552.6f, B, -1240}, .95f, tr, true, "Terrace Balustrade");
  for (float x : {532.f, 556.f}) {
    float yb = gy(x, -1253) - .02f;
    slope({x, yb, -1253}, PI / 2, 13, 6, B - yb, S(0x8d857a, M_PAVER, .8f));
  }
  const vec3 f{544, B, -1217};
  auto bowl = [&](float y, float r, float h, float ft) {
    m.st = tr;
    lathe(m, f, {0, 1, 0},
          {{ft, y},
           {ft * 1.05f, y + h * .4f},
           {r * .75f, y + h * .7f},
           {r, y + h * .88f},
           {r, y + h * .88f},
           {r, y + h},
           {r, y + h},
           {r - .4f, y + h},
           {r - .4f, y + h},
           {r - .4f, y + h - .16f}},
          nr ? 44 : 14);
    m.st = S(0x2a5a5c, M_WATER, .05f, 0, .3f);
    m.cyl(f + vec3{0, y + h - .14f, 0}, f + vec3{0, y + h - .12f, 0}, r - .4f, r - .4f, nr ? 44 : 14);
  };
  bowl(0, 7.4f, .6f, 7.2f);
  bowl(.4f, 3.2f, 1.7f, 1.1f);
  bowl(2.0f, 1.7f, 1.1f, .6f);
  cyl(f + vec3{0, 3, 0}, .9f, .7f, .5f, 14, bronze());
  figure(f + vec3{0, 3.9f, 0}, -PI / 2, 1.5f, bronze(),
         {{0, .95f, 0},
          {.04f, 1.35f, 0},
          {.10f, 1.66f, .04f},
          {.40f, .86f, -.24f},
          {.12f, 1.05f, -.36f},
          {.46f, 1.10f, .28f},
          {.16f, 1.10f, .36f},
          {.10f, .52f, -.10f},
          {0, .05f, -.12f},
          {.02f, .50f, .13f},
          {-.20f, .10f, .14f}},
         true);
  for (float e : {-1.f, 1.f}) {
    m.st = bronze();
    for (int i = 0; i < 5; i++) {
      vec3 a = f + vec3{e * .2f, 5.9f, .2f}, t = f + vec3{e * (1.9f - i * .22f), 6.9f - i * .42f, .5f};
      m.quad(a, a + vec3{0, -.3f, 0}, t + vec3{0, -.5f, 0}, t);
    }
  }
  if (nr) {
    k.solid(SOL_CYL, f, {7.4f, 0, 7.4f}, 0, 0, B + .6f, B + .6f, SF_CONCRETE, true);
    k.solid(SOL_CYL, f, {3.2f, 0, 3.2f}, 0, 0, B + 2.1f, B + 2.1f, SF_CONCRETE);
    k.solid(SOL_CYL, f, {.8f, 0, .8f}, 0, 0, B + 5.6f, B + 5.6f, SF_CONCRETE);
    std::vector<vec3> r;
    for (int i = 0; i <= 30; i++) {
      float a = TAU * i / 30;
      r.push_back(f + vec3{cosf(a) * 7.35f, .61f, sinf(a) * 7.35f});
    }
    k.rail(r, SF_CONCRETE, "Angel Fountain");
    for (int i = 0; i < 6; i++) jet(f + vec3{cosf(TAU * i / 6) * 5, .5f, sinf(TAU * i / 6) * 5});
  }
}
