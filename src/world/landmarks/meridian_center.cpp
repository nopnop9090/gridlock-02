// GRIDLOCK '02 - Meridian Center and its rink

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"
#include "world/landmarks/east_parts.h"

// ---- Meridian Center: three blocks of limestone slabs round a sunken rink ----
void Kit::East::rock(const Block &b) {
  street(b);
  if (b.n == 49)
    rink();
  else if (b.n == 50)
    musicHall();
  else
    studios();
}

void Kit::East::rink() {
  const float T = C + 12 * .17f, Z0 = -216.5f, Z1 = -163.5f, zc = -190;
  Finish f = face(0xc2b69e, 3), st = lime(), pav = S(0xa8a296, M_STONE, .6f, 0, .9f), red = S(0x6a3a34, M_STONE, .35f, 0, 1);
  // the slab: 259 m of ribbed limestone stepping back at its east end
  Poly base = rc(632, 716, -213, -167);
  const float g = C + 6.8f;
  lobby(base[3], base[0], C, 6.8f, bronze(), 1);
  for (float z : {-166.97f, -213.03f}) {
    vec2 a{632, z}, b{637.7f, z};
    if (z > -190)
      wall(a, b, C, g, st);
    else
      wall(b, a, C, g, st);
  }
  shopRow({637.7f, -167}, {700, -167}, C, 6.8f, 0xb8ac94, 41);
  shopRow({700, -213}, {637.7f, -213}, C, 6.8f, 0xb8ac94, 57);
  wall({700, -167}, base[1], C, g, st);
  wall(base[2], {700, -213}, C, g, st);
  solidP(base, 0, g);
  wall(base[1], base[2], C, g, st);
  tower({{base, 42},
         {rc(636, 713, -208, -172), 118},
         {rc(640, 709, -205, -175), 190},
         {rc(640, 703, -204.6f, -175.4f), 225},
         {rc(640, 696, -204, -176), 259}},
        g, f, st, 11, 6.4f, .9f, .45f, 6.8f);
  plant(645, 690, -200, -180, 259, 5);
  for (float s : {-1.f, 1.f}) {
    MB w = s > 0 ? fr({652, -176}, {684, -176}, 249) : fr({684, -204}, {652, -204}, 249);
    decal(w, {0, 0, .9f}, {32, 0, 0}, {0, 8.5f, 0}, tMerid, .35f);
  }
  {  // east front over the plaza: three tall bays, a gilded relief, bronze doors
    MB w = fr({716, -167}, {716, -213}, T);
    w.st = st;
    for (int i = 0; i < 4; i++) w.bbox({14.6f + i * 5.6f - .8f, 0, 0}, {14.6f + i * 5.6f + .8f, 13, 1.1f}, 16);
    w.bbox({12, 11.4f, 0}, {34, 13.4f, 1.4f}, 16);
    for (int i = 0; i < 3; i++) {
      float x = 15.4f + i * 5.6f;
      decal(w, {x, 0, .05f}, {4, 0, 0}, {0, 5, 0}, tEntry);
      decal(w, {x, 5.4f, .12f}, {4, 0, 0}, {0, 5.4f, 0}, tRelief, .02f);
    }
    if (nr) {
      w.st = bronze();
      for (int i = 0; i < 3; i++) w.bbox({15.4f + i * 5.6f, 5, 0}, {19.4f + i * 5.6f, 5.4f, .3f}, 16);
    }
    decal(w, {15, 11.75f, 1.42f}, {16, 0, 0}, {0, 1.2f, 0}, tPlaque, .02f);
  }
  // the upper terrace, a ring of stone round the court
  for (auto &q : {vec4{716, 726, -212.6f, -167.4f}, vec4{746, 753, -212.6f, -167.4f}, vec4{726, 746, -212.6f, -208}, vec4{726, 746, -172, -167.4f}}) {
    paving(q.x, q.y, q.z, q.w, T, pav);
    if (nr) k.solidBox({q.x, 0, q.z}, {q.y, T, q.w}, SF_CONCRETE);
  }
  walls({{726, -208}, {746, -208}, {746, -172}, {726, -172}}, C, T, red);
  for (float z : {-212.6f, -167.4f})
    for (auto &q : {vec2{716, 718}, vec2{752, 753}}) box({q.x, C, z - .1f}, {q.y, T, z + .1f}, st, -1, false, 4);
  stairs({735, C, Z1}, -PI / 2, 34, 12, .17f, .325f, S(0xb4ac9c, M_STONE, .7f, 0, 1), 1, 3);
  stairs({735, C, Z0}, PI / 2, 34, 12, .17f, .325f, S(0xb4ac9c, M_STONE, .7f, 0, 1), 1, 3);
  stairs({742.4f, C, -181}, 0, 5, 12, .17f, .30f, granite(0x8a5a50), 1, 1);
  slope({739.5f, C, -199}, 0, 6.5f, 5, T - C, S(0x9a948a, M_STONE, .7f, 0, 1));
  if (nr) {
    for (float z : {-201.6f, -196.4f}) k.pipeRail({746.2f, T + .62f, z}, {739.6f, C + .62f, z}, .032f, steel(), "Rink Rail", 1.6f);
  }
  // low walls along the edge: seats for tourists, ledges for everyone else
  for (float z : {-207.9f, -172.1f}) ledge({727, T, z - .28f}, {745, T + .42f, z + .28f}, "Rink Ledge", 0x7a4a42);
  ledge({725.4f, T, -206}, {726, T + .42f, -199}, "Rink Ledge", 0x7a4a42);
  ledge({725.4f, T, -181}, {726, T + .42f, -174}, "Rink Ledge", 0x7a4a42);
  ledge({746, T, -195.8f}, {746.6f, T + .42f, -192}, "Rink Ledge", 0x7a4a42);
  {
    MB q = k.mb();
    decal(q, {741.6f, C + .02f, -174}, {0, 0, -32}, {-13.2f, 0, 0}, tRink);
    m.st = S(0xe8e8e4, M_PLAIN, .4f);
    m.quad({726.1f, C + .008f, -172.1f}, {742.2f, C + .008f, -172.1f}, {742.2f, C + .008f, -207.9f}, {726.1f, C + .008f, -207.9f});
  }
  // the golden fire-bringer on his rock over the water
  pool({726.4f, C, -197.5f}, {730, C + .42f, -182.5f}, "Fountain Ledge", 0x6a3a34);
  box({724.6f, C, -198}, {726.2f, T + 1.5f, -182}, red, SF_CONCRETE);
  {
    MB w = fr({726.2f, -182.4f}, {726.2f, -197.6f}, T - .3f);
    decal(w, {.8f, 0, .02f}, {13.6f, 0, 0}, {0, 1.3f, 0}, tPlaque);
  }
  for (int i = 0; i < 4; i++)
    box({726.6f + i * .15f, C, -192.6f + i * .55f}, {729.4f - i * .2f, C + .7f + i * .38f, -187.4f - i * .55f}, granite(0x7a746c),
        i == 3 ? SF_CONCRETE : -1);
  {
    vec3 p{728, C + .55f, -190};
    const float s = 2.5f;
    figure(p, PI / 2, s, gold(),
           {{-.05f, .98f, 0},
            {.36f, 1.20f, .02f},
            {.62f, 1.44f, .02f},
            {.92f, 1.02f, -.42f},
            {.62f, 1.05f, -.38f},
            {.70f, 1.98f, .30f},
            {.45f, 1.62f, .40f},
            {-.20f, .66f, -.18f},
            {-.62f, .70f, -.20f},
            {.18f, .62f, .16f},
            {-.16f, .42f, .16f}});
    m.st = gold();
    hoop(p + vec3{0, 1.25f * s, 0}, {0, 0, 1}, {0, 1, 0}, 1.28f * s, .06f * s, 40);
    m.ball(p + vec3{-.30f * s, 2.06f * s, .70f * s}, {.12f * s, .2f * s, .12f * s}, 8, 6);
    if (nr) k.emit.push_back({4, {728, C + .5f, -195.4f}}), k.emit.push_back({4, {728, C + .5f, -184.6f}});
  }
  for (int i = 0; i < 7; i++)
    for (float z : {-208.9f, -171.1f}) flag({727.6f + i * 2.8f, T, z}, 7.4f, tFlags[(i * 2 + (z > -190)) % 12], .5f);
  for (int i = 0; i < 6; i++) flag({747.4f, T, -205.5f + i * 6.2f + (i > 2 ? 3.4f : 0)}, 7.4f, tFlags[(i + 5) % 12], .5f);
  for (int i = 0; i < 3; i++) umbrella({744.6f, C, -193 + i * 3.2f}, i & 1 ? 0xf2c21a : 0xd8301f, 1.25f);
  for (int i = 0; i < 5; i++) umbrella({720.5f, T, -207 + i * 2.7f + (i > 1 ? 24 : 0)}, 0x2f6a4a, 1.25f);
  // the garden walk climbs from Fifth Avenue between two low houses, with stepped beds and pools down the middle
  slope({779, C, zc}, PI, 26, 14, T - C, pav, SF_CONCRETE, false);
  for (int i = 0; i < 6; i++) {
    float x1 = 777.2f - i * 4.1f, x0 = x1 - 3.5f, y = C + (779 - x0) / 26 * (T - C) + .38f;
    vec3 lo{x0, C, zc - 1.7f}, hi{x1, y, zc + 1.7f};
    if (i % 2)
      pool(lo, hi, "Garden Ledge", 0x8a857c);
    else
      bed(lo, hi, "Garden Ledge", 70 + i, .8f, .4f);
  }
  if (nr) {
    k.wire({{753.2f, T + 7, zc - 7}, {753.2f, T + 6.4f, zc}, {753.2f, T + 7, zc + 7}}, .01f);
    k.kicker(749.6f, -186, PI, 2.6f, 1.8f, 1.0f, T);
  }
  for (float s : {-1.f, 1.f}) {
    float z0 = s < 0 ? Z0 : zc + 7, z1 = s < 0 ? zc - 7 : Z1;
    Poly p = rc(753, 779, z0, z1);
    Finish w1 = face(0xc6baa2, 1);
    shopRow(p[1], p[2], C, 5.1f, 0xb8ac94, 23 + (int)s, s < 0 ? 2 : 1);
    if (s < 0)
      shopRow(p[2], p[3], C, 5.1f, 0xb8ac94, 61, 1);
    else
      shopRow(p[0], p[1], C, 5.1f, 0xb8ac94, 67, 2);
    wall(s < 0 ? p[0] : p[2], s < 0 ? p[1] : p[3], C, C + 5.1f, st);
    wall(p[3], p[0], C, C + 5.1f, st);
    solidP(p, 0, C + 5.1f);
    tower({{p, C + 5.1f + 17}, {rc(757, 775, z0 + 3, z1 - 3), C + 5.1f + 23.8f}}, C + 5.1f, w1, st, 31 + (int)s * 3, 0, 0, 0, 6.8f);
    cornice(p, C + 21, 1.3f, .5f, st);
    for (float z : {z0 + 1.2f, z1 - 1.8f}) box({754, C + 22.1f, z}, {778, C + 23.4f, z + .7f}, S(0x4a6a2c, M_LEAF, .9f, 0, 1), -1, false, 4);
    if (nr)
      for (int i = 0; i < 4; i++) shrub({755.4f + i * 7, C + 22.1f, (z0 + z1) * .5f + s * 7.6f}, 3.2f, 0x5a7a30, i);
    MB w = fr(p[1], p[2], C);
    float rc_ = len(p[2] - p[1]) * .5f;
    w.st = st;
    w.bbox({rc_ - 2.8f, 5.2f, 0}, {rc_ + 2.8f, 12, .28f}, 16);
    decal(w, {rc_ - 2.2f, 6, .3f}, {4.4f, 0, 0}, {0, 5.4f, 0}, tRelief);
    if (nr) {
      MB q = s < 0 ? fr(p[0], p[1], C) : fr(p[2], p[3], C);
      for (int i = 0; i < 4; i++) {
        float x = 1.6f + i * 6.2f, wx = s < 0 ? 753 + x + 2 : 779 - x - 2, y = (779 - wx) / 26 * (T - C) + 1.0f;
        q.st = S(0xffffff, M_SHOPWIN, .1f);
        q.quadUV({x, y, .06f}, {x + 4, y, .06f}, {x + 4, y + 2.1f, .06f}, {x, y + 2.1f, .06f},
                 {25.2f * (9 + i % 2 * 4) + 2, .5f, 25.2f * (9 + i % 2 * 4) + 6, 2.6f});
        q.st = bronze();
        q.bbox({x - .1f, y - .12f, 0}, {x + 4.1f, y, .22f}, 16);
        q.bbox({x - .1f, y + 2.1f, 0}, {x + 4.1f, y + 2.25f, .22f}, 16);
        for (float e : {x - .1f, x + 4}) q.bbox({e, y, 0}, {e + .1f, y + 2.1f, .18f}, 16);
      }
    }
  }
}

// Small rounded tree or bush of leaf cards for tubs, terraces and roof gardens.
void Kit::East::shrub(vec3 p, float h, unsigned c, int seed, int n) {
  if (!nr) {
    m.crown(p + vec3{0, h * .62f, 0}, {h * .38f, h * .40f, h * .38f}, rgb(c), seed);
    return;
  }
  Rng r(seed + 700);
  m.st = S(0x4a3a2c, M_WOOD, .9f, 0, 1);
  m.cyl(p, p + vec3{0, h * .5f, 0}, .07f, .05f, 6, false);
  leaves(p + vec3{0, h * .62f, 0}, {h * .36f, h * .38f, h * .36f}, n, h * .11f, c, r);
}

// Five-sided cards of leaves scattered through a shell, each with one picture of a branch.
void Kit::East::leaves(vec3 c, vec3 h, int n, float s0, unsigned col, Rng &r) {
  vec3 lc = rgb(col);
  for (int i = 0; i < n; i++) {
    vec3 d = r.dir(), t = c + d * h * r.r(.72f, 1), nn = norm(d + r.dir() * .7f), u = norm(cross(nn, r.dir())), w = cross(nn, u),
         ln = norm(d * 1.3f + nn * .4f);
    float s = s0 * r.r(.75f, 1.25f), q = r.r(.70f, 1.14f) * (.86f + .16f * d.y);
    m.st = S(vec3{lc.x * q, lc.y * q * r.r(.9f, 1.1f), lc.z * q}, M_LEAF, .8f);
    vec2 o{(float)r.i(9), (float)r.i(9)};
    uint32_t a = 0;
    for (int k = 0; k < 5; k++) {
      float x = cosf(TAU * k / 5) * 1.2f, y = sinf(TAU * k / 5) * 1.2f;
      uint32_t v = m.vert(t + u * (s * x) + w * (s * y), ln, {o.x + .5f + x * .41f, o.y + .5f + y * .41f});
      if (!k) a = v;
    }
    for (uint32_t k = 1; k < 4; k++) m.tri(a, a + k, a + k + 1);
  }
}

void Kit::East::musicHall() {
  const float Z0 = -292.5f, Z1 = -239.5f;
  Finish st = S(0xb6ac98, M_STONE, .8f, 0, .9f), f = face(0xc2b69e, 3), t = lime();
  Poly h = rc(629, 690, Z0, Z1);
  solidP(h, 0, 36);
  walls(h, C + 5.1f, 36, st);
  wall({690, Z1}, {690, Z0}, C, C + 5.1f, st);
  lid(h, 36, roofing());
  cornice(h, 34.4f, 1.8f, .6f, t);
  shopRow({690, Z0}, {629, Z0}, C, 5.1f, 0xb0a690, 87, 2);
  lobby({629, -264}, {629, Z1}, C, 5.1f, S(0xc8a050, M_METAL, .3f, 0, .8f), 2, false);
  shopRow({629, Z0}, {629, -264}, C, 5.1f, 0xb0a690, 81, 1);
  {
    MB w = fr({629, Z1}, {690, Z1}, C);
    w.st = S(0x2a2624, M_STONE, .4f, 0, 1);
    w.quad({0, 0, 0}, {61, 0, 0}, {61, 5.1f, 0}, {0, 5.1f, 0});
    for (int i = 0; i < 8; i++) {
      float x = 2 + i * 7.4f;
      if (i % 2) {
        decal(w, {x, 0, .06f}, {3.2f, 0, 0}, {0, 4.4f, 0}, tEntry);
      } else {
        decal(w, {x, 1.2f, .06f}, {5.6f, 0, 0}, {0, 1.6f, 0}, tBill, .05f);
        decal(w, {x, 3, .06f}, {5.6f, 0, 0}, {0, .6f, 0}, tMarq, .1f);
      }
    }
    w = fr({629, Z1}, {690, Z1}, 0);
    for (int i = 0; i < 3; i++) {
      float x = 21 + i * 13.f;
      for (int j = 0; j < (nr ? 3 : 1); j++) {
        static const unsigned c[] = {0x8a6a3a, 0x4a6a78, 0xc89a48};
        w.st = S(c[(i + j) % 3], M_METAL, .4f, 0, .5f);
        w.cyl({x, 21, .05f}, {x, 21, .4f + j * .2f}, 4.4f - j * 1.3f, 4.4f - j * 1.3f, nr ? 32 : 10);
      }
    }
    for (int i = 1; i < 5 && nr; i++) {
      w.st = t;
      w.bbox({1 + i * 13.f, 8, 0}, {2 + i * 13.f, 34, .5f}, 16);
    }
  }
  {
    MB w = fr({629, Z0}, {629, Z1}, 0);
    w.st = S(0xffffff, M_WINDOW, .1f);
    for (int i = 0; i < 5; i++) {
      float x = 14 + i * 5.2f;
      w.quadUV({x, 12, .05f}, {x + 3, 12, .05f}, {x + 3, 30, .05f}, {x, 30, .05f}, {x, 0, x + 3, 18});
    }
    if (nr)
      for (int i = 0; i < 6; i++) {
        w.st = t;
        w.bbox({12.0f + i * 5.2f, 9, 0}, {13.0f + i * 5.2f, 34, .6f}, 16);
      }
  }
  // the wrap-round marquee: bill boards, neon bands and a ceiling of bulbs
  struct Bx {
    vec3 a, b;
  };
  for (auto &q : {Bx{{625, 4.4f, -264}, {629.2f, 7.3f, Z1 + 3.6f}}, Bx{{629.2f, 4.4f, Z1 - .2f}, {657, 7.3f, Z1 + 3.6f}}}) {
    box(q.a, q.b, S(0x1a1a20, M_METAL, .4f, 0, .3f), SF_METAL, true);
    for (int j = 0; j < 3; j++) {
      m.st = lit(j == 1 ? 0x40b0ff : 0xff3a2a, .35f);
      float y = 7.35f + j * .3f, e = .1f + j * .45f;
      m.bbox({q.a.x + e, y, q.a.z + e}, {q.b.x - e, y + .14f, q.b.z - e}, 4);
    }
    m.st = lit(0xffd890, .25f);
    if (nr)
      for (float x = q.a.x + .5f; x < q.b.x; x += .75f)
        for (float z = q.a.z + .5f; z < q.b.z; z += .75f) m.box({x, 4.38f, z}, {.05f, .03f, .05f}, 8);
    else
      m.quad({q.a.x, 4.36f, q.a.z}, {q.b.x, 4.36f, q.a.z}, {q.b.x, 4.36f, q.b.z}, {q.a.x, 4.36f, q.b.z});
  }
  {
    MB w = fr({625, -264}, {625, Z1 + 3.6f}, 0);
    decal(w, {1, 4.7f, .05f}, {8.6f, 0, 0}, {0, 2.3f, 0}, tBill, .14f);
    decal(w, {10.4f, 4.7f, .05f}, {17, 0, 0}, {0, 2.2f, 0}, tMarq, .22f);
    w = fr({625, Z1 + 3.6f}, {657, Z1 + 3.6f}, 0);
    decal(w, {.8f, 4.7f, .05f}, {17, 0, 0}, {0, 2.2f, 0}, tMarq, .22f);
    decal(w, {19, 4.7f, .05f}, {8.6f, 0, 0}, {0, 2.3f, 0}, tBill, .14f);
    w = fr({629, -264}, {625, -264}, 0);
    decal(w, {.2f, 4.7f, .05f}, {3.6f, 0, 0}, {0, 2.3f, 0}, tBill, .14f);
  }
  for (int q = 0; q < 2; q++) {
    vec3 a = q ? vec3{633, 0, Z1} : vec3{629, 0, -243.4f}, d = q ? vec3{0, 0, 1} : vec3{-1, 0, 0}, s = q ? vec3{1, 0, 0} : vec3{0, 0, 1};
    const float y0 = 9.4f, H = 19.6f, W = 4;
    vec3 u{0, H, 0};
    m.st = S(0x7a1420, M_METAL, .5f);
    vec3 lo = a + d * .4f - s * .35f, hi = a + d * (.4f + W) + s * .35f;
    m.bbox({std::min(lo.x, hi.x), y0, std::min(lo.z, hi.z)}, {std::max(lo.x, hi.x), y0 + H, std::max(lo.z, hi.z)});
    for (float e : {-1.f, 1.f}) {
      vec3 r = d * (e > 0 ? -W : W), o = a + d * (e > 0 ? .4f + W : .4f) + s * (e * .37f) + vec3{0, y0, 0};
      decal(m, o, r, u, tHall, .3f);
      m.st = lit(0x40b0ff, .4f);
      for (float g : {.45f, .35f + W}) m.box(a + d * g + s * (e * .42f) + vec3{0, y0 + H * .5f, 0}, {.05f, H * .5f, .05f}, 12);
    }
  }
  tower({{rc(650, 690, -291, -262), 120}}, 36, f, t, 21, 6.4f, .8f, .4f, 35.8f);
  plant(654, 686, -288, -265, 120, 8);
  if (nr) {
    bench_(694, -262, 0);
    bench_(694, -252, 0);
    lantern({694, C, -257});
    lantern({694, C, -280});
  }
  // the office slab on Fifth with its forecourt and the giant holding up the heavens
  Poly s = rc(702, 754, -287, -245);
  solidP(s, 0, C + 6.8f);
  shopRow(s[0], s[1], C, 6.8f, 0xb8ac94, 33);
  shopRow(s[2], s[3], C, 6.8f, 0xb8ac94, 37);
  wall(s[3], s[0], C, C + 6.8f, t);
  lobby({754, -256}, {754, -276}, C, 11.9f, bronze(), 3, false);
  tower({{s, 62}, {rc(706, 750, -284, -248), 130}, {rc(712, 744, -281, -251), 156}}, C + 6.8f, f, t, 27, 6.4f, .8f, .4f, 6.8f);
  plant(716, 740, -278, -254, 156, 9);
  for (float e : {-1.f, 1.f}) {
    float z0 = e < 0 ? Z0 : -256, z1 = e < 0 ? -276 : Z1;
    plain(754, 779, z0, z1, 26, 0xc6baa2, 1, 0xb8ac94, 45 + (int)e, e < 0 ? 6 : 3);
  }
  for (int i = 0; i < 4; i++) box({757, C, -274.5f + i * 5.4f}, {758.4f, 13, -273.1f + i * 5.4f}, granite(0x6a6a64), SF_CONCRETE);
  box({754, 13, -276}, {759, 14.4f, -256}, t);
  {
    vec3 p{769, C, -266};
    box(p + vec3{-3, 0, -3}, p + vec3{3, .42f, 3}, granite(0x55524e), -1, false, 4);
    if (nr) {
      ledge(p + vec3{-3, 0, -3}, p + vec3{3, .42f, 3}, "Giant's Plinth", 0x55524e);
    }
    box(p + vec3{-1.3f, .42f, -1.3f}, p + vec3{1.3f, 3, 1.3f}, granite(0x55524e), SF_CONCRETE);
    const float s2 = 2.9f;
    p.y += 3;
    figure(p, 0, s2, bronze(),
           {{0, .82f, 0},
            {.06f, 1.24f, 0},
            {.20f, 1.48f, 0},
            {.02f, 1.62f, -.62f},
            {-.06f, 1.40f, -.44f},
            {.02f, 1.62f, .62f},
            {-.06f, 1.40f, .44f},
            {.36f, .62f, -.18f},
            {.10f, .05f, -.22f},
            {.42f, .74f, .2f},
            {.40f, .05f, .24f}});
    vec3 c = p + vec3{-.1f, 1.62f * s2 + 1.5f, 0};
    m.st = bronze();
    hoop(c, {1, 0, 0}, {0, 1, 0}, 2.9f, .10f);
    hoop(c, {0, 0, 1}, {0, 1, 0}, 2.9f, .10f);
    hoop(c, norm(vec3{1, .4f, 0}), {0, 0, 1}, 2.95f, .16f);
    hoop(c, norm(vec3{1, -.4f, 0}), {0, 0, 1}, 2.6f, .08f);
    m.cyl(c - vec3{1.4f, 2.7f, 0}, c + vec3{1.4f, 2.7f, 0}, .06f, .06f, 6);
  }
}

void Kit::East::bench_(float x, float z, float yaw) {
  if (nr) {
    float y = k.ground(x, z, 30).y;
    k.prop(PR_BENCH, {x, y, z}, yaw);
  }
}

void Kit::East::studios() {
  const float Z0 = -140.5f, Z1 = -87.5f;
  plain(629, 667, Z0, Z1, 78, 0xb8aa8c, 1, 0xc8bca2, 51, 13, 58, 4);
  plain(741, 779, Z0, Z1, 102, 0xc2b69e, 3, 0xc6bba2, 57, 7, 62, 5);
  Finish f = face(0xc2b69e, 3), t = lime();
  Poly p = rc(692, 735, -117, Z1);
  solidP(p, 0, C + 6.8f);
  shopRow(p[0], p[1], C, 6.8f, 0xb8ac94, 95);
  for (int i = 1; i < 4; i++) wall(p[i], p[(i + 1) & 3], C, C + 6.8f, t);
  tower({{p, 74}, {rc(696, 731, -114, -90.5f), 139}}, C + 6.8f, f, t, 63, 6.4f, .8f, .4f, 6.8f);
  plant(700, 728, -111, -93, 139, 4);
  // breakfast television behind plate glass, facing the plaza
  Poly q = rc(694, 734, Z0, -117);
  walls(q, C, 9.4f, curtain(0x30363a, 2));
  solidP(q, 0, 10);
  box({693.6f, 9.2f, Z0 - .4f}, {734.4f, 10.4f, -117}, S(0x2a3038, M_METAL, .4f, 0, .4f));
  {
    MB w = fr({734, Z0}, {694, Z0}, 0);
    decal(w, {11, 9.3f, .45f}, {18, 0, 0}, {0, 2.9f, 0}, tStudio, .2f);
    w.st = S({1, 1, 1}, M_SCREEN, .3f, .25f, 3 / 16.f);
    w.quadUV({26, 2.4f, .2f}, {38, 2.4f, .2f}, {38, 8.6f, .2f}, {26, 8.6f, .2f}, {0, 0, 1, 1});
    w.st = iron();
    if (nr) w.bbox({25.8f, 2.2f, 0}, {38.2f, 8.8f, .16f}, 16);
  }
  // the pocket plaza beside it: granite blocks to grind, a dry fountain wall, planters
  paving(667, 692, Z0, Z1, C + .012f, S(0x9a968e, M_PAVER, .8f));
  ledge({671, C, -132}, {672, C + .45f, -118}, "Studio Ledge");
  ledge({676, C, -108}, {688, C + .38f, -107}, "Studio Ledge");
  ledge({676, C, -101}, {688, C + .55f, -100.2f}, "Studio Ledge", 0x7a4a42);
  if (nr) {
    k.slab({677, C, -128}, {686, C + .2f, -124}, S(0xa39c92, M_STONE, .7f, 0, 1), SF_CONCRETE);
    for (float z : {-128.f, -124.f}) k.rail({{677, C + .2f, z}, {686, C + .2f, z}}, SF_CONCRETE, "Manual Pad");
    k.pipeRail({681, C + .42f, -118}, {681, C + .42f, -112}, .034f, steel(), "Flat Bar", 3);
  }
  bed({669, C, -99}, {673, C + .5f, -91}, "Planter Ledge", 5);
  bed({669, C, -112}, {673, C + .5f, -104}, "Planter Ledge", 6);
  for (float z : {-95.f, -108.f, -136.f}) {
    if (nr) k.prop(PR_TREE_B, {z < -130 ? 688.f : 671.f, z < -130 ? C : C + .5f, z}, z);
  }
  for (int i = 0; i < 5; i++) flag({690.4f, C, -139 + i * 4.4f}, 7.4f, tFlags[i * 2 + 1], .5f);
  bench_(690, -98, -PI / 2);
}
