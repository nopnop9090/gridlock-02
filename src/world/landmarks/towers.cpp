// GRIDLOCK '02 - the towers of the East Side and the chateau hotel

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/kit.h"
#include "world/landmarks/east_parts.h"

// ---- the steel-crowned tower, 319 m to the tip of its needle ----------------
void Kit::East::crown(const Block &b) {
  street(b);
  const float cx = 1363, cz = 340.5f;
  Finish br = face(0xc6c2b8, 1), st = S(0xcac6bc, M_STONE, .7f, 0, .5f), bk = S(0x18191c, M_STONE, .18f, 0, 1), sl = steel();
  Poly a = rc(1333, 1393, 315.5f, 365.5f);
  shopRow(a[1], a[2], C, 5.1f, 0x24262a, 31, 3);
  shopRow(a[2], a[3], C, 5.1f, 0x24262a, 37, 3);
  for (int i : {0, 3}) {
    float L = len(a[(i + 1) & 3] - a[i]), c = L * .5f;
    MB w = fr(a[i], a[(i + 1) & 3], C);
    vec2 p0 = a[i], d = norm(a[(i + 1) & 3] - a[i]);
    shopRow(p0, p0 + d * (c - 6), C, 5.1f, 0x24262a, 41 + i, 1);
    shopRow(p0 + d * (c + 6), a[(i + 1) & 3], C, 5.1f, 0x24262a, 47 + i, 2);
    // black granite portal three storeys tall with a nickel fan over the doors
    w.st = bk;
    w.quad({c - 6, 0, .06f}, {c + 6, 0, .06f}, {c + 6, 14, .06f}, {c - 6, 14, .06f});
    w.bbox({c - 6, 0, -.2f}, {c - 3.6f, 14.6f, .9f}, 16);
    w.bbox({c + 3.6f, 0, -.2f}, {c + 6, 14.6f, .9f}, 16);
    w.bbox({c - 6, 13, -.2f}, {c + 6, 15.4f, 1.0f}, 16);
    decal(w, {c - 3.6f, 3.4f, .1f}, {7.2f, 0, 0}, {0, 9.7f, 0}, tDeco, .04f);
    for (int j = 0; j < 3; j++) decal(w, {c - 3.5f + j * 2.35f, 0, .1f}, {2.3f, 0, 0}, {0, 3.3f, 0}, tEntry, .03f);
    if (nr) {
      w.st = sl;
      w.bbox({c - 3.8f, 3.25f, -.1f}, {c + 3.8f, 3.5f, 1.8f});
      w.st = lit(0xffe2b0, .3f);
      for (int j = 0; j < 5; j++) w.box({c - 3 + j * 1.5f, 3.23f, 1}, {.3f, .02f, .2f});
      w.st = sl;
      for (int j = -3; j <= 3; j++) w.bbox({c + j * 1.0f - .05f, 3.5f, .1f}, {c + j * 1.0f + .05f, 13 - fabsf(j * 1.0f), .3f}, 16);
    }
  }
  std::vector<Tier> t = {{a, 62}, {rc(1338, 1388, 319.5f, 361.5f), 96}, {rc(cx - 16, cx + 16, cz - 16, cz + 16), 205}};
  solidP(a, 0, C + 5.1f);
  tower(t, C + 5.1f, br, st, 5, 6.4f, 1.2f, .45f, 6.8f);
  for (auto &q : t) cornice(q.p, q.y1 - 1.6f, 1.6f, .6f, st, false);
  // brickwork motor-car frieze, its winged caps at the corners, and the eagles further up
  const Poly &s = t[2].p;
  for (int i = 0; i < 4; i++) {
    MB w = fr(s[i], s[(i + 1) & 3], 0);
    decal(w, {.4f, 121, .5f}, {31.2f, 0, 0}, {0, 3, 0}, tFrieze);
    if (nr) {
      w.st = S(0x55585c, M_STONE, .7f);
      for (float y : {120.4f, 124.2f, 196.f, 199.f}) w.bbox({0, y, 0}, {32, y + .5f, .6f}, 16);
    }
  }
  for (int i = 0; i < 4; i++) {
    vec3 c{s[i].x, 0, s[i].y}, d = norm(vec3{s[i].x - cx, 0, s[i].y - cz});
    MB w = k.mb();
    w.X = mAt(c + vec3{0, 126, 0}, atan2f(d.z, d.x));
    w.st = sl;
    if (nr) {
      lathe(w, {.6f, 0, 0}, {0, 1, 0}, {{1.3f, 0}, {1.3f, .4f}, {.7f, 1}, {1.0f, 2.2f}, {.5f, 3}, {.2f, 4.4f}, {0, 4.6f}}, 12);
      for (float e : {-1.f, 1.f})
        for (int j = 0; j < 4; j++)
          w.quad({.4f, 1 + j * .7f, e * .7f}, {-1.4f - j * .5f, 1.6f + j * .9f, e * (2.4f + j * .4f)},
                 {-1.4f - j * .5f, 2.3f + j * .9f, e * (2.4f + j * .4f)}, {.4f, 1.7f + j * .7f, e * .7f});
    }
    w.X = mAt(c + vec3{0, 203.4f, 0}, atan2f(d.z, d.x));
    w.st = sl;
    auto R = [&](float x, float y, float h, float z) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, z}, sl.col, sl.mat, sl.rough}; };
    Ring g[] = {R(-1, .2f, 1.5f, 1.3f),   R(1.6f, .5f, 1.2f, 1.0f), R(3.0f, 1.0f, .9f, .75f),
                R(4.0f, 1.2f, .75f, .6f), R(4.8f, .8f, .35f, .25f), R(5.1f, .25f, .08f, .06f)};
    w.loft(g, 6, nr ? 10 : 5);
  }
  // seven nested vaults, each with its fan of triangular windows
  const float W[] = {15.2f, 12.9f, 10.7f, 8.6f, 6.6f, 4.7f, 3.0f}, Y[] = {225, 238, 249.5f, 259.5f, 268, 275.5f, 282};
  float y0 = 205;
  int nt[] = {11, 11, 9, 9, 7, 5, 3};
  for (int i = 0; i < 7; i++) {
    float w = W[i], rise = w * 1.18f, sp = Y[i] - rise;
    int seg = nr ? 20 : 8;
    Poly q = rc(cx - w, cx + w, cz - w, cz + w);
    for (int f = 0; f < 4; f++) {
      MB g = fr(q[f], q[(f + 1) & 3], 0);
      g.st = sl;
      for (int j = 0; j < seg; j++) {
        vec2 u = arcAt((float)j / seg, w, rise, false), v = arcAt((j + 1.f) / seg, w, rise, false);
        g.st = sl;
        g.quad({w + u.x, y0, 0}, {w + v.x, y0, 0}, {w + v.x, sp + v.y, 0}, {w + u.x, sp + u.y, 0});
        auto n = [&](vec2 e) { return norm(vec3{e.x / (w * w), e.y / (rise * rise), 0}); };
        uint32_t id = g.vert({w + u.x, sp + u.y, 0}, n(u), {0, 0});
        g.vert({w + v.x, sp + v.y, 0}, n(v), {1, 0});
        g.vert({w + v.x, sp + v.y, -w}, n(v), {1, w});
        g.vert({w + u.x, sp + u.y, -w}, n(u), {0, w});
        g.tri(id, id + 1, id + 2);
        g.tri(id, id + 2, id + 3);
      }
      int N = nt[i];
      for (int j = 0; j < N; j++) {
        float s1 = (j + .5f) / N;
        vec2 e = arcAt(s1, w, rise, false), t2 = norm(arcAt(s1 + .01f, w, rise, false) - arcAt(s1 - .01f, w, rise, false));
        float hw = w * 1.15f / N, r0 = i == 6 ? .35f : .70f;
        vec3 o{w, sp, .07f}, A = o + vec3{e.x, e.y, 0} * .95f, B = o + vec3{e.x, e.y, 0} * r0;
        vec3 T{t2.x * hw, t2.y * hw, 0};
        g.st = S(rgb(0xfff0cc) * .34f, M_GLOW, .5f, .85f);
        uint32_t id = g.vert(A, {0, 0, 1}, {0, 0});
        g.vert(B - T, {0, 0, 1}, {0, 0});
        g.vert(B + T, {0, 0, 1}, {0, 0});
        g.tri(id, id + 1, id + 2);
        if (nr) {
          g.st = S(0x9aa0a8, M_METAL, .3f, 0, .7f);
          for (float e2 : {-1.f, 1.f}) {
            vec3 p0 = B + T * (e2 * 1.12f), p1 = A, sd = norm(vec3{-(p1.y - p0.y), p1.x - p0.x, 0}) * .16f;
            g.quad(p0 - sd + vec3{0, 0, .1f}, p0 + sd + vec3{0, 0, .1f}, p1 + sd + vec3{0, 0, .1f}, p1 - sd + vec3{0, 0, .1f});
          }
        }
      }
      if (nr) archTrim(g, {w, w - .3f, y0, sp, rise - .3f}, .45f, .3f, sl, false);
    }
    y0 = i < 6 ? Y[i + 1] - W[i + 1] * 1.18f - 6 : 0;
    y0 = std::max(y0, 205.f);
  }
  m.st = sl;
  m.cyl({cx, 279, cz}, {cx, 290, cz}, 2.1f, 1.0f, 8, false);
  m.cyl({cx, 290, cz}, {cx, 319, cz}, 1.0f, .05f, 8, false);
  plain(1395, 1439, 315.5f, 365.5f, 132, 0x9a8a74, 1, 0xc8bca2, 101, 5);
  plain(1441, 1483, 315.5f, 365.5f, 98, 0x7a4636, 7, 0xc8bca2, 103, 7);
}

// ---- the silver tower on stilts with its sloping top, a court cut into its corner, the angular church, the market hall ----
void Kit::East::slant(const Block &b) {
  street(b);
  const float x0 = 1339, x1 = 1387, z0 = -518, z1 = -470, cx = 1363, cz = -494, U = 35, H = 231, T = C + 6 * .17f;
  Finish al = S(0xd0d4d8, M_METAL, .35f, 0, .5f), cw = curtain(0xc8ccd0, 2), gr = S(0xa89a92, M_STONE, .5f, 0, 1);
  Poly p = rc(x0, x1, z0, z1);
  wall(p[0], p[1], U, H, cw, 1);
  wall(p[2], p[3], U, H + 48, cw, 5);
  for (int i : {1, 3}) {
    wall(p[i], p[(i + 1) & 3], U, H, cw, 9 + i);
    float x = p[i].x, s = i == 1 ? 1 : -1;
    m.st = cw;
    uint32_t v = m.vert({x, H, z1}, {s, 0, 0}, {640, H});
    m.vert({x, H, z0}, {s, 0, 0}, {640 + 48, H});
    m.vert({x, H + 48, z0}, {s, 0, 0}, {640 + 48, H + 48});
    m.tri(v, v + 1, v + 2);
  }
  m.st = al;
  m.quad({x0, H, z1}, {x1, H, z1}, {x1, H + 48, z0}, {x0, H + 48, z0});
  if (nr) {
    for (int i = 1; i < 16; i++) {
      float x = x0 + i * 3;
      m.quad({x - .1f, H + .15f, z1}, {x + .1f, H + .15f, z1}, {x + .1f, H + 48.15f, z0}, {x - .1f, H + 48.15f, z0});
    }
    solidP(p, U, H);
    k.solid(SOL_WEDGE, {cx, 0, cz}, {24, 0, 24}, -PI / 2, U, H, H + 48, SF_METAL);
  }
  m.st = S(0x8a8e92, M_METAL, .5f, 0, .3f);
  m.quad({x0, U, z0}, {x1, U, z0}, {x1, U, z1}, {x0, U, z1});
  for (float y : {U, U + 5}) course(p, y - .3f, .9f, .25f, al);
  for (vec2 q : {vec2{cx, z1 + 2.5f}, vec2{cx, z0 - 2.5f}, vec2{x0 + 2.5f, cz}, vec2{x1 - 2.5f, cz}}) {
    bool ns = fabsf(q.x - cx) < 1;
    float zz = ns ? clampf(q.y, z0 + 2.5f, z1 - 2.5f) : q.y;
    box({q.x - (ns ? 3.6f : 2.5f), 0, zz - (ns ? 2.5f : 3.6f)}, {q.x + (ns ? 3.6f : 2.5f), U, zz + (ns ? 2.5f : 3.6f)}, al, SF_METAL, false, 12);
    if (nr)
      for (float y = 6; y < U; y += 3.9f) {
        m.st = S(0x9a9ea2, M_METAL, .4f, 0, .4f);
        m.bbox({q.x - (ns ? 3.64f : 2.54f), y, zz - (ns ? 2.54f : 3.64f)}, {q.x + (ns ? 3.64f : 2.54f), y + .08f, zz + (ns ? 2.54f : 3.64f)}, 12);
      }
  }
  Poly core = cham(cx - 9, cx + 9, cz - 8, cz + 8, 3);
  solidP(core, 0, U);
  for (int i = 0; i < 8; i++)
    if (nr && i % 2 == 0)
      lobby(core[i], core[(i + 1) & 7], T, 6, al, i, false);
    else
      wall(core[i], core[(i + 1) & 7], C, T + 6, S(0x3a3e40, M_METAL, .3f, 0, .5f));
  walls(core, T + 6, U, al);
  if (nr)
    for (float x = x0 + 4; x < x1; x += 8)
      for (float z = z0 + 4; z < z1; z += 8) {
        m.st = lit(0xfff0d8, .35f);
        m.box({x, U - .06f, z}, {1.1f, .05f, .25f});
      }
  // raised terrace round a court at pavement level: steps, hubbas, a cascade and long brick ledges
  auto deck = [&](float a, float c, float d, float e) {
    paving(a, c, d, e, T, S(0xa8786a, M_PAVER, .8f));
    if (nr) k.solidBox({a, 0, d}, {c, T, e}, SF_CONCRETE);
    for (int i = 0; i < 4; i++) {
      Poly q = rc(a, c, d, e);
      wall(q[i], q[(i + 1) & 3], C, T, gr);
    }
  };
  deck(1333, 1393, -520.5f, -489.6f);
  deck(1357.6f, 1393, -489.6f, -467.5f);
  paving(1333, 1357.6f, -489.6f, -467.5f, C + .012f, S(0xa8786a, M_PAVER, .8f));
  stairs({1355.2f, C, -480}, 0, 9, 6, .17f, .40f, gr, 1, 2);
  stairs({1346, C, -487.2f}, -PI / 2, 8, 6, .17f, .40f, gr, 1, 1);
  stairs({1375, C, -466.1f}, -PI / 2, 14, 6, .17f, .34f, gr, 0, 2);
  if (nr) {
    k.rail({{1357.6f, T, -474.8f}, {1357.6f, T, -467.5f}}, SF_CONCRETE, "Court Ledge");
    k.rail({{1333, T, -489.6f}, {1341.4f, T, -489.6f}}, SF_CONCRETE, "Court Ledge");
  }
  ledge({1336, C, -486.6f}, {1340, C + .46f, -485.6f}, "Court Ledge", 0x8a5a4a);
  ledge({1343, C, -471.5f}, {1352, C + .40f, -470.5f}, "Court Ledge", 0x8a5a4a);
  slope({1337.4f, C, -478}, 0, 3, 3.2f, .7f, S(0xb8a89c, M_STONE, .5f, 0, 1));
  slope({1343.4f, C, -478}, PI, 3, 3.2f, .7f, S(0xb8a89c, M_STONE, .5f, 0, 1));
  for (int i = 0; i < 5; i++) {
    float z = -484 - i * .5f;
    m.st = gr;
    box({1350.8f, C, z - .5f}, {1354.6f, C + .24f + i * .22f, z}, gr, SF_CONCRETE, true);
    m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
    m.quad({1351, C + .25f + i * .22f, z - .02f}, {1354.4f, C + .25f + i * .22f, z - .02f}, {1354.4f, C + .25f + i * .22f, z - .48f},
           {1351, C + .25f + i * .22f, z - .48f});
  }
  if (nr) {
    for (int i = 0; i < 4; i++) umbrella({1376 + i * 4.2f, T, -486.5f - 3 * (i & 1)}, i & 1 ? 0xe8e4d8 : 0x7a1420);
    for (float x : {1360.f, 1390.f}) lantern({x, T, -468.6f});
  }
  // the church: a granite rock split by a tall window
  {
    vec2 q[4] = {{1335, -502}, {1354, -502}, {1354, -519}, {1335, -519}};
    float h[4] = {13, 20, 27, 18};
    Finish f = S(0x8d8680, M_STONE, .8f, 0, 1);
    for (int i = 0; i < 4; i++) {
      vec2 a = q[i], c = q[(i + 1) & 3];
      m.st = f;
      m.quad({a.x, C, a.y}, {c.x, C, c.y}, {c.x, h[(i + 1) & 3], c.y}, {a.x, h[i], a.y});
    }
    m.st = S(0x77706a, M_STONE, .8f, 0, 1);
    m.quad({q[0].x, h[0], q[0].y}, {q[1].x, h[1], q[1].y}, {q[2].x, h[2], q[2].y}, {q[3].x, h[3], q[3].y});
    solidP(rc(1335, 1354, -519, -502), 0, 17);
    for (int i : {0, 3}) {
      MB w = fr(q[i], q[(i + 1) & 3], T);
      float L = len(q[(i + 1) & 3] - q[i]);
      w.st = curtain(0x3a4a50, 1);
      w.quadUV({L * .5f - .8f, 0, .05f}, {L * .5f + .8f, 0, .05f}, {L * .5f + .8f, 13.4f, .05f}, {L * .5f - .8f, 12.6f, .05f}, {0, 0, 1.6f, 13});
      w.st = al;
      if (nr)
        for (float e : {-.95f, .85f}) w.bbox({L * .5f + e, 0, 0}, {L * .5f + e + .1f, 13, .3f}, 16);
      decal(w, {L * .5f + 1.6f, .05f, .05f}, {2, 0, 0}, {0, 2.8f, 0}, tEntry);
    }
    if (nr) {
      m.st = steel();
      m.box({1337, 22, -516}, {.09f, 5, .09f});
      m.box({1337, 25, -516}, {.09f, .09f, 1.1f});
    }
  }
  // the market hall steps back like a staircase
  {
    Poly a = rc(1395, 1483, -520.5f, -467.5f);
    shopRow(a[0], a[1], C, 5.1f, 0x9aa0a4, 51, 2);
    shopRow(a[1], a[2], C, 5.1f, 0x9aa0a4, 57, 3);
    shopRow(a[2], a[3], C, 5.1f, 0x9aa0a4, 61, 1);
    wall(a[3], a[0], C, C + 5.1f, al);
    solidP(a, 0, C + 5.1f);
    tower({{a, 14}, {rc(1400, 1483, -515.5f, -472.5f), 20}, {rc(1405, 1483, -510.5f, -477.5f), 26}, {rc(1410, 1483, -505, -483), 32}}, C + 5.1f, cw, al,
          23);
    MB w = fr(a[0], a[1], 0);
    decal(w, {30, 6.2f, .3f}, {20, 0, 0}, {0, 3.5f, 0}, tMarket, .1f);
    MB e = fr(a[3], a[0], 0);
    decal(e, {14, 6.4f, .3f}, {24, 0, 0}, {0, 3.8f, 0}, tCiti, .1f);
    plant(1420, 1475, -503, -486, 32, 12);
  }
}

// ---- two slabs across Park Avenue: green glass over an open courtyard, and bronze behind a fountain plaza ----
void Kit::East::lever(const Block &b) {
  street(b);
  if (b.n == 53) {
    const float x0 = 1160, x1 = 1216, z0 = -520.5f, z1 = -467.5f, cx0 = 1171, cx1 = 1203, cz0 = -499, cz1 = -478;
    Finish st = steel(), gl = curtain(0x2f6a5c, 4);
    Poly o = rc(x0, x1, z0, z1), in = rc(cx0, cx1, cz0, cz1);
    walls(o, 4.2f, 9.2f, gl, 3, 0);
    for (int i = 0; i < 4; i++) wall(in[(i + 1) & 3], in[i], 4.2f, 9.2f, gl, 7 + i, 0);
    course(o, 4, .5f, .2f, st);
    course(o, 9, .7f, .2f, st);
    auto ring = [&](float y, Finish f) {
      paving(x0, x1, z0, cz0, y, f);
      paving(x0, x1, cz1, z1, y, f);
      paving(x0, cx0, cz0, cz1, y, f);
      paving(cx1, x1, cz0, cz1, y, f);
    };
    ring(4.2f, S(0xe8e4d8, M_PLAIN, .8f, .03f));
    ring(9.2f, S(0x6a7a4a, M_ROOF, .95f));
    if (nr) {
      for (vec4 q : {vec4{x0, x1, z0, cz0}, vec4{x0, x1, cz1, z1}, vec4{x0, cx0, cz0, cz1}, vec4{cx1, x1, cz0, cz1}})
        k.solidBox({q.x, 4.2f, q.z}, {q.y, 9.2f, q.w}, SF_CONCRETE);
      for (float x = x0 + 1; x < x1; x += 6.75f)
        for (float z = z0 + 1; z < z1; z += 6.4f) {
          if (x > cx0 && x < cx1 && z > cz0 && z < cz1) continue;
          if (x > 1181 && z < -500) continue;
          cyl({x, C, z}, 4.1f, .3f, .3f, 12, st, SF_METAL, false);
          if (x + 3 > cx0 && x + 3 < cx1 && z + 3 > cz0 && z + 3 < cz1) continue;
          m.st = lit(0xfff0d8, .3f);
          m.cyl({x + 3, 4.12f, z + 3}, {x + 3, 4.19f, z + 3}, .22f, .22f, 8);
        }
    }
    paving(x0, x1, z0, z1, C + .012f, S(0xc8c4b8, M_STONE, .5f, 0, 1));
    Poly lo = rc(1182, 1215, -519, -501.5f);
    for (int i = 0; i < 4; i++) lobby(lo[i], lo[(i + 1) & 3], C, 4.05f, st, i, false);
    solidP(lo, 0, 4.2f);
    Poly s = rc(1163, 1216, -519, -501.5f);
    tower({{s, 96}}, 9.2f, gl, S(0x3a5a50, M_METAL, .3f, 0, .6f), 11, 0);
    if (nr) {
      ribs(s, 9.2f, 92, 3.2f, .12f, .16f, st);
    }
    plant(1175, 1205, -516, -504, 96, 5);
    {
      MB w = fr(o[3], o[0], 0);
      decal(w, {17, 6.0f, .25f}, {14, 0, 0}, {0, 2.4f, 0}, tLyra, .1f);
    }
    bed({1176, C, -494}, {1189, C + .55f, -490.4f}, "Lyra Planter", 31, .5f, .5f, 0xb8b4ac);
    ledge({1176, C, -486}, {1186, C + .42f, -484.8f}, "Lyra Ledge", 0x2a2c30);
    ledge({1191, C, -486}, {1199, C + .55f, -484.8f}, "Lyra Ledge", 0x2a2c30);
    shrub({1182.5f, C + .5f, -492.2f}, 7.5f, 0xd8a02a, 5, 220);
    shrub({1196, C, -492}, 6, 0xc8552a, 6, 160);
    if (nr)
      for (float z : {-494.f, -491.f}) bench_(1200, z, PI / 2);
    {
      m.st = S(0xe8e6e0, M_STONE, .3f, 0, 0);
      hoop({1165.6f, C + 2, -472}, {1, 0, 0}, {0, 1, 0}, 1.4f, .5f, 26);
      box({1164.6f, C, -473}, {1166.6f, C + .3f, -471}, granite());
    }
    plain(1218, 1262, z0, z1, 110, 0x8a8a84, 4, 0xa8a298, 111, 5);
    plain(1264, 1307, z0, z1, 78, 0xb8aa8c, 1, 0xc8bca2, 113, 7);
  } else {
    const float T = C + .51f, x0 = 1190, x1 = 1216, z0 = -440, z1 = -396, H = 157;
    Finish br = S(0x4a3826, M_METAL, .35f, 0, .5f), pk = S(0xb8a8a0, M_STONE, .5f, 0, 1);
    Poly s = rc(x0, x1, z0, z1);
    lobby(s[3], s[0], T, 8, br, 3, false);
    lobby(s[0], s[1], T, 8, br, 4, false);
    lobby(s[2], s[3], T, 8, br, 5, false);
    wall(s[1], s[2], C, T + 8, br);
    solidP(s, 0, T + 8);
    prism(s, T + 8, H, curtain(0x4a3420, 1), 3);
    course(s, T + 7.6f, .8f, .25f, br);
    course(s, H - 7, 7.4f, .15f, br);
    if (nr) {
      ribs(s, T + 8, H - 6, 1.6f, .10f, .28f, br);
      for (int i : {0, 2, 3}) {
        float L = len(s[(i + 1) & 3] - s[i]);
        MB w = fr(s[i], s[(i + 1) & 3], T);
        w.st = br;
        int n = (int)(L / 8.6f);
        for (int j = 0; j <= n; j++) w.bbox({clampf(L * j / n, .5f, L - .5f) - .5f, 0, .05f}, {clampf(L * j / n, .5f, L - .5f) + .5f, 8, .7f}, 16);
      }
    }
    plant(x0 + 3, x1 - 3, z0 + 5, z1 - 5, H, 9);
    // pink granite plaza: three shallow steps, two pools with jets, long dark marble benches down the sides
    paving(1161.3f, x0, -443.5f, -392.5f, T, pk);
    if (nr) k.solidBox({1161.3f, 0, -443.5f}, {x0, T, -392.5f}, SF_CONCRETE);
    paving(x0, x1, z1, -392.5f, T, pk);
    paving(x0, x1, -443.5f, z0, T, pk);
    if (nr) {
      k.solidBox({x0, 0, z1}, {x1, T, -392.5f}, SF_CONCRETE);
      k.solidBox({x0, 0, -443.5f}, {x1, T, z0}, SF_CONCRETE);
    }
    walls(rc(1161.3f, x1, -443.5f, -392.5f), C, T, S(0x9a8a84, M_STONE, .6f, 0, 1));
    stairs({1160.2f, C, -418}, 0, 27, 3, .17f, .38f, pk, 0, 0);
    for (float e : {-1.f, 1.f}) {
      float a = e < 0 ? -440.5f : -405, c = a + 9.5f;
      pool({1166, T, a}, {1184, T + .30f, c}, "Plaza Pool", 0x6a625c, .6f);
      if (nr)
        for (int i = 0; i < 6; i++) jet({1171 + (i % 3) * 4.f, T + .22f, a + 3 + (i / 3) * 3.5f});
      box({1161.3f, T, e < 0 ? -443.5f : -393.5f}, {1188, T + .55f, e < 0 ? -442.5f : -392.5f}, S(0x2c4438, M_STONE, .2f, 0, 1), SF_CONCRETE, true, 4);
      if (nr)
        for (float z : {e < 0 ? -443.5f : -393.5f, e < 0 ? -442.5f : -392.5f})
          k.rail({{1161.3f, T + .55f, z}, {1188, T + .55f, z}}, SF_CONCRETE, "Green Marble");
      for (int i = 0; i < 3; i++) shrub({1192 + i * 8.f, T, e < 0 ? -441.8f : -394.2f}, 5.5f, i & 1 ? 0xd8a02a : 0xb8b43a, i + 60, 130);
    }
    if (nr) {
      ledge({1174, T, -423}, {1182, T + .45f, -422}, "Plaza Bench", 0x2c4438);
      ledge({1174, T, -414}, {1182, T + .45f, -413}, "Plaza Bench", 0x2c4438);
      flag({1163, T, -431.5f}, 10, tFlags[0], .4f);
      flag({1163, T, -404.5f}, 10, tFlags[5], .4f);
    }
    plain(1220, 1263, -444.5f, -391.5f, 88, 0x9a9488, 4, 0xa8a298, 121, 5);
    plain(1265, 1307, -444.5f, -391.5f, 124, 0x7a4a3a, 7, 0xc8bca2, 123, 7);
  }
}

// ---- the chateau hotel on its fountain square -------------------------------
void Kit::East::hotel(const Block &b) {
  street(b);
  const float x0 = 690, x1 = 738, z0 = -897.5f, z1 = -847.5f, H = 61.2f;
  Finish wh = face(0xd2cab6, 1), st = S(0xc8c0aa, M_STONE, .75f, 0, .8f), gr = verdigris(.95f);
  Poly p = rc(x0, x1, z0, z1);
  solidP(p, 0, H);
  walls(p, 11.9f, H, wh, 3, 10.2f);
  for (int i = 0; i < 4; i++) {
    MB w = fr(p[i], p[(i + 1) & 3], C);
    float L = len(p[(i + 1) & 3] - p[i]);
    int n = 8;
    for (int j = 0; j < n; j++) {
      float a = L * j / n, c = L * (j + 1) / n, mid = (a + c) * .5f;
      bool door = (i == 1 && (j == 3 || j == 4));
      if (!nr) {
        w.st = st;
        if (!j) w.quad({0, 0, 0}, {L, 0, 0}, {L, 11.8f, 0}, {0, 11.8f, 0});
        w.st = curtain(0x4a4030, 1);
        w.quad({mid - 1.7f, door ? 0 : 1.1f, .04f}, {mid + 1.7f, door ? 0 : 1.1f, .04f}, {mid + 1.7f, 5.8f, .04f}, {mid - 1.7f, 5.8f, .04f});
        continue;
      }
      Arch g{mid, 1.8f, door ? 0 : 1.1f, 4.4f, 1.8f};
      arched(w, a, c, 0, 7.4f, g, .7f, st, st);
      if (door)
        pane(w, g, -.7f, S({1, 1, 1}, M_SIGN, .5f, .02f), &tEntry);
      else
        pane(w, g, -.7f, curtain(0x4a4030, 1), nullptr, j * 20.f);
      archTrim(w, g, .35f, .2f, st);
      if (nr) {
        w.st = st;
        for (int q = 0; q < 5; q++) w.bbox({a, .9f + q * 1.3f, 0}, {a + 1.0f, 1.9f + q * 1.3f, .12f}, 16);
      }
      w.st = st;
      w.quad({a, 7.4f, 0}, {c, 7.4f, 0}, {c, 11.8f, 0}, {a, 11.8f, 0});
      w.st = curtain(0x4a4030, 1);
      w.quadUV({mid - 1.3f, 8.1f, .05f}, {mid + 1.3f, 8.1f, .05f}, {mid + 1.3f, 10.9f, .05f}, {mid - 1.3f, 10.9f, .05f},
               {j * 9.f, 0, j * 9.f + 3.2f, 3.9f});
      if (nr) {
        w.st = st;
        w.bbox({mid - 1.7f, 7.5f, 0}, {mid + 1.7f, 7.8f, .7f}, 16);
        w.st = iron();
        for (int q = 0; q < 9; q++) w.box({mid - 1.6f + q * .4f, 8.2f, .62f}, {.02f, .4f, .02f});
        w.bbox({mid - 1.7f, 8.56f, .58f}, {mid + 1.7f, 8.62f, .66f});
      }
    }
  }
  cornice(p, 7.4f, .7f, .5f, st, false);
  cornice(p, 11.2f, 1.1f, .8f, st);
  course(p, 46, .7f, .4f, st);
  cornice(p, H - 2, 2.2f, 1.5f, st);
  // chateau roof: steep copper slopes, gables, dormers in two rows, chimneys, corner turrets under pointed caps
  hip(x0 + .5f, x1 - .5f, z0 + .5f, z1 - .5f, H, H + 15, 7, gr);
  if (nr) {
    m.st = S(0x5a8a78, M_METAL, .6f, 0, .2f);
    for (float x = x0 + 8; x < x1 - 7.5f; x += 1.1f)
      for (float z : {z0 + 7.5f, z1 - 7.5f}) m.box({x, H + 15.4f, z}, {.05f, .45f, .05f});
  }
  for (int i = 0; i < 4; i++) {
    MB w = fr(p[i], p[(i + 1) & 3], H);
    float L = len(p[(i + 1) & 3] - p[i]);
    gable(w, L * .5f - 8, L * .5f + 8, 0, 14, -.2f, st);
    w.st = curtain(0x4a4030, 1);
    w.quadUV({L * .5f - 3, 1, -.1f}, {L * .5f + 3, 1, -.1f}, {L * .5f + 3, 5.6f, -.1f}, {L * .5f - 3, 5.6f, -.1f}, {0, 0, 6.4f, 7.8f});
    w.st = gr;
    w.quad({L * .5f - 8, 0, -.2f}, {L * .5f, 14, -.2f}, {L * .5f, 14, -7}, {L * .5f - 8, 0, -7});
    w.quad({L * .5f, 14, -.2f}, {L * .5f + 8, 0, -.2f}, {L * .5f + 8, 0, -7}, {L * .5f, 14, -7});
    if (nr)
      for (int r2 = 0; r2 < 2; r2++)
        for (int j = 0; j < 8; j++) {
          float x = lerp(6.f, L - 6, j / 7.f);
          if (fabsf(x - L * .5f) < 9.2f - r2 * 3) continue;
          float y = 1.2f + r2 * 6, zz = -.5f - y * .467f;
          w.st = st;
          w.bbox({x - .9f, y, zz - 1.4f}, {x + .9f, y + 2.6f, zz + .5f}, 16);
          w.st = dark();
          w.quad({x - .55f, y + .4f, zz + .53f}, {x + .55f, y + .4f, zz + .53f}, {x + .55f, y + 2.2f, zz + .53f}, {x - .55f, y + 2.2f, zz + .53f});
          gable(w, x - 1.1f, x + 1.1f, y + 2.6f, 1.3f, zz + .55f, gr, false);
          w.st = gr;
          w.quad({x - 1.1f, y + 2.6f, zz + .55f}, {x, y + 3.9f, zz + .55f}, {x, y + 3.9f, zz - 2}, {x - 1.1f, y + 2.6f, zz - 2});
          w.quad({x, y + 3.9f, zz + .55f}, {x + 1.1f, y + 2.6f, zz + .55f}, {x + 1.1f, y + 2.6f, zz - 2}, {x, y + 3.9f, zz - 2});
        }
  }
  for (vec2 q : {vec2{x1 - 1.5f, z0 + 1.5f}, vec2{x1 - 1.5f, z1 - 1.5f}, vec2{x0 + 1.5f, z0 + 1.5f}, vec2{x0 + 1.5f, z1 - 1.5f}}) {
    Poly t = ngon(q.x, q.y, 4.6f, nr ? 14 : 8);
    walls(t, 11.9f, H + 5, wh, 3, 10.2f);
    m.st = st;
    m.cyl({q.x, 8, q.y}, {q.x, 11.9f, q.y}, 1.6f, 4.6f, nr ? 14 : 8);
    cornice(t, H + 3.6f, 1.6f, .7f, st, false);
    cone(ngon(q.x, q.y, 5.1f, nr ? 14 : 8), H + 5, {q.x, H + 19, q.y}, gr);
    m.st = gold();
    m.box({q.x, H + 19.8f, q.y}, {.1f, 1, .1f});
  }
  for (vec2 q : {vec2{702, -886}, vec2{726, -886}, vec2{702, -859}, vec2{726, -859}})
    box({q.x - 1, H + 8, q.y - 1.8f}, {q.x + 1, H + 19, q.y + 1.8f}, S(0xa87a5a, M_BRICK, .9f));
  {
    MB w = fr(p[1], p[2], C);
    w.st = S(0x7a1420, M_CLOTH, .85f);
    w.quad({19, 5.2f, 0}, {31, 5.2f, 0}, {31, 4.2f, 4.2f}, {19, 4.2f, 4.2f});
    decal(w, {19, 3.2f, 4.22f}, {12, 0, 0}, {0, 1.0f, 0}, tAwn, .05f);
    if (nr) {
      w.st = gold();
      for (float x : {19.2f, 25.f, 30.8f}) w.cyl({x, 0, 4.1f}, {x, 3.3f, 4.1f}, .06f, .06f, 8, false);
      w.st = S(0x8a1420, M_CLOTH, .9f);
      w.quad({22.6f, .02f, .1f}, {22.6f, .02f, 4.4f}, {27.4f, .02f, 4.4f}, {27.4f, .02f, .1f});
    }
    decal(w, {16, 12.6f, .3f}, {18, 0, 0}, {0, 2.5f, 0}, tHotel, .08f);
    if (nr)
      for (int i = 0; i < 4; i++) {
        vec3 q = xform(w.X, {13 + i * 8.f, 12.4f, .4f});
        flag(q, 5, tFlags[i * 3], .15f, 2.4f);
      }
  }
  // fountain square: five bowls stepping down from a bronze girl with a basket
  const vec3 f{760.5f, C, -872};
  Finish pv = S(0xb0a89c, M_STONE, .6f, 0, 1);
  paving(743, 779, z0, z1, C + .012f, pv);
  m.st = pv;
  auto bowl = [&](float y, float r, float h, float foot) {
    m.st = S(0xb8ae98, M_STONE, .7f, 0, .7f);
    lathe(m, f, {0, 1, 0},
          {{foot, y},
           {foot * 1.05f, y + h * .4f},
           {r * .7f, y + h * .75f},
           {r, y + h * .9f},
           {r, y + h * .9f},
           {r, y + h},
           {r, y + h},
           {r - .28f, y + h},
           {r - .28f, y + h},
           {r - .3f, y + h - .16f}},
          nr ? 40 : 14);
    m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
    m.cyl(f + vec3{0, y + h - .14f, 0}, f + vec3{0, y + h - .12f, 0}, r - .29f, r - .29f, nr ? 40 : 14);
    if (nr) {
      m.st = S(0xbfd8e0, M_WATER, .05f, .02f, .2f);
      for (int i = 0; i < 26; i++) {
        float a = TAU * i / 26;
        vec3 q = f + vec3{cosf(a) * (r - .02f), y + h - .04f, sinf(a) * (r - .02f)}, o{cosf(a) * .12f, 0, sinf(a) * .12f};
        m.cyl(q, q + o * 1.6f + vec3{0, -h - .25f, 0}, .012f, .025f, 4, false);
      }
    }
  };
  bowl(0, 8.2f, .55f, 7.9f);
  bowl(.5f, 5.6f, .8f, 3.6f);
  bowl(1.3f, 3.9f, .9f, 2.0f);
  bowl(2.2f, 2.6f, .9f, 1.2f);
  bowl(3.1f, 1.6f, .8f, .7f);
  if (nr) {
    k.solid(SOL_CYL, f, {8.2f, 0, 8.2f}, 0, 0, C + .55f, C + .55f, SF_CONCRETE, true);
    k.solid(SOL_CYL, f, {5.6f, 0, 5.6f}, 0, 0, C + 1.3f, C + 1.3f, SF_CONCRETE);
    k.solid(SOL_CYL, f, {2.6f, 0, 2.6f}, 0, 0, C + 4, C + 4, SF_CONCRETE);
    std::vector<vec3> r;
    for (int i = 0; i <= 28; i++) {
      float a = TAU * i / 28;
      r.push_back(f + vec3{cosf(a) * 8.15f, .56f, sinf(a) * 8.15f});
    }
    k.rail(r, SF_CONCRETE, "Fountain Rim");
    for (int i = 0; i < 4; i++) {
      float a = TAU * i / 4 + .7f;
      jet(f + vec3{cosf(a) * 4.6f, 1.2f, sinf(a) * 4.6f});
    }
    jet(f + vec3{0, 3.9f, 0});
  }
  cyl(f + vec3{0, 3.8f, 0}, .5f, .6f, .5f, 12, bronze());
  figure(f + vec3{0, 4.3f, 0}, 0, 1.25f, bronze(),
         {{0, .95f, 0},
          {.05f, 1.33f, .02f},
          {.12f, 1.63f, .06f},
          {.46f, 1.02f, -.20f},
          {.18f, 1.08f, -.34f},
          {.46f, 1.02f, .20f},
          {.18f, 1.10f, .34f},
          {.08f, .52f, -.10f},
          {0, .05f, -.12f},
          {.14f, .56f, .12f},
          {-.12f, .14f, .14f}},
         true);
  m.st = bronze();
  m.cyl(f + vec3{.58f, 5.48f, 0}, f + vec3{.58f, 5.76f, 0}, .2f, .34f, 10);
  for (float e : {-1.f, 1.f}) stairs({760.5f, C, -872 + e * 12.2f}, -e * PI / 2, 14, 3, .15f, .45f, pv, 0, 0);
  for (float e : {-1.f, 1.f}) {
    bed({745, C, -872 + e * 20 - 1.4f}, {755, C + .5f, -872 + e * 20 + 1.4f}, "Square Planter", 7 + (int)e, .6f, .4f);
    bed({766, C, -872 + e * 20 - 1.4f}, {776, C + .5f, -872 + e * 20 + 1.4f}, "Square Planter", 9 + (int)e, .6f, .4f);
    shrub({750, C + .4f, -872 + e * 20}, 6, 0xd8a02a, 71, 150);
    shrub({771, C + .4f, -872 + e * 20}, 6, 0xc8b43a, 72, 150);
    for (float x : {746.f, 760.5f, 775.f}) lantern({x, C, -872 + e * 15.4f});
    if (nr)
      for (float x : {749.f, 772.f}) bench_(x, -872 + e * 15.4f, e > 0 ? PI : 0);
  }
  if (nr)
    for (int i = 0; i < 3; i++) carriage({700 + i * 11.f, 0, -904.2f}, PI, i);
  plain(629, 657, z0, z1, 112, 0xb8a888, 1, 0xc8bca2, 131, 13);
  plain(659, 688, z0, z1, 84, 0xa89880, 2, 0xc8bca2, 133, 5);
}

// Horse and open carriage waiting for a fare.
void Kit::East::carriage(vec3 p, float yaw, int seed) {
  static const unsigned hc[] = {0x4a3020, 0xb8b0a4, 0x241a14}, cc[] = {0xf0ece0, 0x6a1420, 0x1a3a2a};
  horse(p + yawDir(yaw) * 2.4f, yaw, 1.05f, S(hc[seed % 3], M_PLAIN, .7f));
  MB w = k.mb();
  w.X = mAt(p, yaw);
  w.st = S(cc[seed % 3], M_CARPAINT, .35f);
  w.bbox({-2.0f, .62f, -.62f}, {-.2f, .72f, .62f});
  for (float z : {-.62f, .58f}) w.bbox({-1.9f, .72f, z}, {-.3f, 1.12f, z + .04f});
  w.bbox({-2.0f, .72f, -.62f}, {-1.9f, 1.55f, .62f});
  w.st = S(0x7a1420, M_CLOTH, .8f);
  w.bbox({-1.9f, .95f, -.55f}, {-1.35f, 1.1f, .55f});
  w.bbox({.1f, 1.25f, -.5f}, {.5f, 1.38f, .5f});
  w.st = dark();
  w.bbox({0, .7f, -.4f}, {.5f, 1.25f, .4f});
  patch(w, nr ? 8 : 2, 1, [](float u, float v) {
    float a = PI * .5f + u * 1.9f;
    return vec3{-1.55f + cosf(a) * .85f, 1.15f + sinf(a) * .85f, lerp(-.62f, .62f, v)};
  });
  for (float z : {-.62f, .62f})
    patch(w, nr ? 8 : 2, 1, [z](float u, float v) {
      float a = PI * .5f + u * 1.9f;
      return vec3{-1.55f + cosf(a) * .85f * v, 1.15f + sinf(a) * .85f * v, z};
    });
  for (float x : {-1.55f, .15f})
    for (float z : {-.78f, .78f}) {
      float r = x < 0 ? .58f : .42f;
      w.st = S(0xc8a050, M_PLAIN, .6f);
      int n = nr ? 20 : 8;
      for (int i = 0; i < n; i++) {
        float a = TAU * i / n, c = TAU * (i + 1) / n;
        w.quad({x + cosf(a) * r, r + sinf(a) * r, z}, {x + cosf(c) * r, r + sinf(c) * r, z}, {x + cosf(c) * r * .88f, r + sinf(c) * r * .88f, z},
               {x + cosf(a) * r * .88f, r + sinf(a) * r * .88f, z});
      }
      if (nr)
        for (int i = 0; i < 6; i++) {
          float a = PI * i / 6;
          w.cyl({x - cosf(a) * r * .9f, r - sinf(a) * r * .9f, z}, {x + cosf(a) * r * .9f, r + sinf(a) * r * .9f, z}, .016f, .016f, 4, false);
        }
    }
  w.st = dark();
  for (float z : {-.42f, .42f}) w.cyl({.4f, .75f, z}, {2.9f, 1.15f, z}, .03f, .03f, 5, false);
  if (nr) {
    vec3 c = p + yawDir(yaw) * .8f;
    k.solid(SOL_BOX, c, {2.9f, 0, .7f}, yaw, 0, 1.5f, 1.5f, SF_WOOD);
  }
}
