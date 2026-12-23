// GRIDLOCK '02 - Grand Terminal, the raised drive and the gatehouse

#include <algorithm>
#include <cmath>
#include <utility>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"
#include "world/landmarks/east_parts.h"

// ---- Grand Terminal, the raised drive round it, and the slab tower at its back ----
// Straight wedge of roadway from height ya to yb along +z or -z, with parapets that slope with it.
void Kit::East::rampLeg(float x0, float x1, float z0, float z1, float ya, float yb, bool wallW, bool wallE) {
  m.st = S(0x3a3a3c, M_ASPHALT, .9f);
  m.quad({x0, ya, z0}, {x0, yb, z1}, {x1, yb, z1}, {x1, ya, z0});
  m.st = lime();
  m.quad({x0, 0, z1}, {x1, 0, z1}, {x1, yb, z1}, {x0, yb, z1});
  if (nr) {
    k.solid(SOL_WEDGE, {(x0 + x1) * .5f, 0, (z0 + z1) * .5f}, {(z1 - z0) * .5f, 0, (x1 - x0) * .5f}, PI / 2, 0, ya, yb, SF_ASPHALT);
    m.st = S(0xe8b52a, M_PAINT, .7f);
    float c = (x0 + x1) * .5f;
    for (float s : {-.12f, .12f})
      m.quad({c + s - .05f, ya + .012f, z0}, {c + s - .05f, yb + .012f, z1}, {c + s + .05f, yb + .012f, z1}, {c + s + .05f, ya + .012f, z0});
  }
  for (int e = 0; e < 2; e++) {
    if (!(e ? wallE : wallW)) continue;
    float a = e ? x1 - .3f : x0 - .1f, b = a + .4f;
    m.st = lime();
    vec3 v[8] = {{a, 0, z0}, {b, 0, z0}, {b, 0, z1}, {a, 0, z1}, {a, ya + 1, z0}, {b, ya + 1, z0}, {b, yb + 1, z1}, {a, yb + 1, z1}};
    m.quad(v[0], v[3], v[7], v[4]);
    m.quad(v[2], v[1], v[5], v[6]);
    m.quad(v[4], v[7], v[6], v[5]);
    m.quad(v[1], v[0], v[4], v[5]);
    if (nr) {
      k.solid(SOL_WEDGE, {(a + b) * .5f, 0, (z0 + z1) * .5f}, {(z1 - z0) * .5f, 0, .2f}, PI / 2, 0, ya + 1, yb + 1, SF_CONCRETE, true);
      k.rail({{a + .2f, ya + 1, z0}, {a + .2f, yb + 1, z1}}, SF_CONCRETE, "Viaduct Wall");
    }
  }
}

void Kit::East::deckBox(float x0, float x1, float z0, float z1, bool beams) {
  box({x0, DK - .9f, z0}, {x1, DK - .02f, z1}, S(0x9a9282, M_STONE, .8f, 0, 1), -1, false, 8);
  paving(x0, x1, z0, z1, DK, S(0x3a3a3c, M_ASPHALT, .9f));
  if (nr) k.solidBox({x0, DK - .9f, z0}, {x1, DK, z1}, SF_ASPHALT);
  if (beams && nr)
    for (float x = x0 + .8f; x < x1; x += 2.8f) box({x - .18f, DK - 1.5f, z0}, {x + .18f, DK - .9f, z1}, S(0x3f5a50, M_METAL, .6f, 0, .1f), -1, false, 8);
}

void Kit::East::terminal(const Block &b) {
  keep = {{1152, 1175, 226, 372}, {1290, 1313, 226, 372}, {1185, 1282, 297, 311}, {1150, 1163, 340, 372}};
  street(b);
  Finish st = S(0xc4b89e, M_STONE, .75f, 0, .9f), dk = S(0xa89c84, M_STONE, .8f, 0, 1), cu = verdigris(), wn = curtain(0x3a3226, 1);
  const float cx = 1233.5f, W0 = 1159, W1 = 1172, E0 = 1295, E1 = 1308;
  const bool south = b.n == 42;
  if (!south) {
    slabTower(st, dk);
    return;
  }
  // street level: shops under the roadway, the main doors in the middle of the 42nd Street side
  Poly p = rc(1161, 1306, 316, 362);
  solidP(p, 0, DK - .9f);
  lid(p, DK - .95f, roofing());
  shopRow(p[3], p[0], C, DK - .9f, 0xb8ac94, 17, 2);
  shopRow(p[1], p[2], C, DK - .9f, 0xb8ac94, 29, 1);
  shopRow(p[0], {cx - 14, 362}, C, DK - .9f, 0xb8ac94, 37, 1);
  shopRow({cx + 14, 362}, p[1], C, DK - .9f, 0xb8ac94, 43, 2);
  wall(p[2], p[3], C, DK - .9f, dk);
  {
    MB w = fr({cx - 14, 362}, {cx + 14, 362}, C);
    w.st = st;
    w.quad({0, 0, 0}, {28, 0, 0}, {28, 5.4f, 0}, {0, 5.4f, 0});
    for (int i = 0; i < 5; i++) {
      float x = 1.6f + i * 5;
      decal(w, {x, 0, .06f}, {3, 0, 0}, {0, 4, 0}, tEntry, .02f);
      if (nr) {
        w.st = bronze();
        w.bbox({x - .3f, 0, 0}, {x, 4.3f, .3f}, 16);
        w.bbox({x + 3, 0, 0}, {x + 3.3f, 4.3f, .3f}, 16);
        w.bbox({x - .3f, 4, 0}, {x + 3.3f, 4.4f, .5f}, 16);
      }
    }
    if (nr) {
      w.st = bronze();
      w.bbox({1, 4.45f, 0}, {27, 4.7f, 4.6f});
      w.st = lit(0xffdca0, .22f);
      for (int i = 0; i < 12; i++) w.box({2 + i * 2.2f, 4.43f, 3}, {.2f, .02f, .2f});
    }
    decal(w, {6, 4.72f, 4.62f}, {16, 0, 0}, {0, .72f, 0}, tTerm, .05f);
  }
  for (float z : {317.f, 340.f})
    for (float x : {1161.f, 1306.f})
      if (nr) k.prop(PR_TRASH, {x + (x < 1200 ? -1.4f : 1.4f), C, z});
  // the deck: up the west side, across the front, down the east side
  deckBox(W0, W1, 304, 316, true);
  deckBox(E0, E1, 304, 316, true);
  deckBox(W0, W1, 316, 353);
  deckBox(E0, E1, 316, 353);
  deckBox(W0, E1, 353, 364);
  for (float e : {-1.f, 1.f}) {
    float a = e < 0 ? 1169 : 1295, c = e < 0 ? 1172 : 1298;
    box({a, DK, 304}, {c, DK + C, 353}, S(0xb4aca0, M_STONE, .8f, 0, 1), SF_CONCRETE, true, 4);
  }
  box({1172, DK, 353}, {1295, DK + C, 355.6f}, S(0xb4aca0, M_STONE, .8f, 0, 1), SF_CONCRETE, true, 4);
  if (nr) {
    for (float x : {1163.4f, 1163.65f, 1303.4f, 1303.65f}) {
      m.st = S(0xe8b52a, M_PAINT, .7f);
      m.quad({x, DK + .012f, 352}, {x + .1f, DK + .012f, 352}, {x + .1f, DK + .012f, 304}, {x, DK + .012f, 304});
    }
    for (float z : {359.7f, 359.95f}) {
      m.st = S(0xe8b52a, M_PAINT, .7f);
      m.quad({1168, DK + .012f, z + .1f}, {1299, DK + .012f, z + .1f}, {1299, DK + .012f, z}, {1168, DK + .012f, z});
    }
  }
  Finish par = S(0xbcb096, M_STONE, .7f, 0, 1);
  balustrade({W0, DK, 304}, {W0, DK, 341.6f}, 1, par, true, "Viaduct Wall");
  balustrade({E1, DK, 364}, {E1, DK, 304}, 1, par, true, "Viaduct Wall");
  balustrade({1166, DK, 364}, {E1, DK, 364}, 1, par, true, "Viaduct Wall");
  balustrade({1172, DK, 316}, {1172, DK, 304}, 1, par);
  balustrade({1295, DK, 304}, {1295, DK, 316}, 1, par);
  if (nr)
    for (int i = 0; i < 15; i++)
      if (fabsf(1166 + i * 10 - cx) > 6) lantern({1166.6f + i * 10, DK + .9f, 364}, 2.8f);
  stub();
  // the terminal: three great arched windows between paired columns
  const float y0 = DK + C, H = 30;
  Poly t = rc(1172, 1295, 316, 353);
  solidP(t, DK, H);
  MB w = fr({1172, 353}, {1295, 353}, 0);
  auto lx = [&](float x) { return x - 1172; };
  for (int i = -1; i <= 1; i++) {
    Arch a{lx(cx + i * 20), 6, y0 + 1.4f, 18.4f, 6};
    arched(w, lx(cx + i * 20 - 10), lx(cx + i * 20 + 10), y0, 26, a, 1.6f, st, dk);
    pane(w, a, -1.6f, wn, nullptr, 64.f * (3 + i));
    if (nr) {
      archTrim(w, a, .7f, .35f, S(0xd0c4a8, M_STONE, .7f, 0, 1));
      w.st = S(0x3f5a50, M_METAL, .5f, 0, .2f);
      for (int j = 1; j < 6; j++) {
        float X = a.cx - 6 + j * 2, dx = X - a.cx;
        w.bbox({X - .12f, a.sill, -1.6f}, {X + .12f, 18.4f + sqrtf(36 - dx * dx), -1.3f}, 16);
      }
      for (float y : {11.f, 14.7f, 18.4f}) w.bbox({a.cx - 6, y - .14f, -1.6f}, {a.cx + 6, y + .14f, -1.25f}, 16);
      w.st = st;
      w.bbox({a.cx - .8f, 24.0f, 0}, {a.cx + .8f, 26, .9f}, 16);
      decal(w, {a.cx - 1.9f, y0, -1.5f}, {3.8f, 0, 0}, {0, 3.6f, 0}, tEntry, .02f);
    }
  }
  for (int i = 0; i < 4; i++) {
    float x = cx + (i - 1.5f) * 20;
    box({x - 3.1f, y0, 352.6f}, {x + 3.1f, y0 + 1.6f, 355.4f}, dk, SF_CONCRETE, true, 4);
    for (float e : {-1.55f, 1.55f}) column({x + e, y0 + 1.6f, 354.3f}, 17.6f, .92f, st, true);
    box({x - 3, 25.6f, 352.8f}, {x + 3, 27.8f, 355.5f}, st);
  }
  for (float e : {-1.f, 1.f}) {
    float a = e < 0 ? 0 : lx(cx + 30), c = e < 0 ? lx(cx - 30) : 123;
    w.st = st;
    w.quad({a, y0, 0}, {c, y0, 0}, {c, 26, 0}, {a, 26, 0});
    int n = 5;
    for (int i = 0; i < n; i++) {
      float x = lerp(a, c, (i + .5f) / n) + e * 1.2f;
      Arch g{x, 1.7f, y0 + 1.4f, 11.4f, 1.7f};
      pane(w, g, .05f, wn, nullptr, i * 20.f);
      archTrim(w, g, .4f, .3f, st);
      w.st = wn;
      w.quadUV({x - 1.5f, 17.2f, .05f}, {x + 1.5f, 17.2f, .05f}, {x + 1.5f, 23.6f, .05f}, {x - 1.5f, 23.6f, .05f}, {i * 20.f, 0, i * 20.f + 3.2f, 7.8f});
      if (nr) {
        w.st = st;
        w.bbox({x - 1.9f, 16.7f, 0}, {x + 1.9f, 17.2f, .5f}, 16);
        w.bbox({x - 2, 23.6f, 0}, {x + 2, 24.1f, .6f}, 16);
      }
    }
    if (nr)
      for (int i = 0; i <= n; i++) {
        float x = clampf(lerp(a, c, (float)i / n) + e * 1.2f, a + .6f, c - .6f);
        w.st = st;
        w.bbox({x - .55f, y0, 0}, {x + .55f, 26, .5f}, 16);
      }
  }
  w.st = st;
  w.quad({0, 26, 0}, {123, 26, 0}, {123, H, 0}, {0, H, 0});
  for (int i : {1, 3}) {
    MB g = fr(t[i], t[(i + 1) & 3], 0);
    for (int j = 0; j < 3; j++) {
      Arch a{6.6f + j * 11.9f, 3.2f, y0 + 1.6f, 16, 3.2f};
      arched(g, j * 12.33f, (j + 1) * 12.33f, y0, H, a, .9f, st, dk);
      pane(g, a, -.9f, wn, nullptr, 64.f * j);
      archTrim(g, a, .5f, .3f, st);
    }
  }
  wall(t[2], t[3], DK, H, face(0xc4b89e, 1), 3, 6.8f);
  cornice(t, 27.6f, 2.6f, 1.5f, st);
  {
    MB q = fr({cx - 13, 355.52f}, {cx + 13, 355.52f}, 0);
    q.st = st;
    q.bbox({-19, 25.7f, -2}, {45, 27.9f, -.05f});
    decal(q, {0, 25.75f, .02f}, {26, 0, 0}, {0, 2.1f, 0}, tTerm);
  }
  lid(t, H, roofing());
  balustrade({1173, H, 352.4f}, {cx - 9, H, 352.4f}, 1.2f, st, false);
  balustrade({cx + 9, H, 352.4f}, {1294, H, 352.4f}, 1.2f, st, false);
  hip(1194, 1273, 319, 348, H, H + 11, 13, cu);
  if (nr) {
    m.st = verdigris(.85f);
    for (float x = 1207; x < 1261; x += 2.2f) m.bbox({x - .05f, H + 11, 333.2f}, {x + .05f, H + 11.5f, 333.8f});
  }
  for (float e : {-1.f, 1.f}) hip(e < 0 ? 1174 : 1276, e < 0 ? 1192 : 1293, 320, 346, H, H + 6, 6, cu);
  {  // clock and the messenger with his two companions, facing down Park Avenue
    box({cx - 8.4f, H, 348.5f}, {cx + 8.4f, H + 2.2f, 354.6f}, st);
    box({cx - 3, H + 2.2f, 349}, {cx + 3, H + 5.4f, 353.2f}, st);
    MB q = fr({cx - 3, 353.25f}, {cx + 3, 353.25f}, H);
    q.st = gold();
    q.cyl({3, 4.4f, -.4f}, {3, 4.4f, .25f}, 2.15f, 2.15f, nr ? 28 : 10);
    decal(q, {1, 2.4f, .28f}, {4, 0, 0}, {0, 4, 0}, tClock, .06f);
    Finish g = S(0xb8ad94, M_STONE, .8f, 0, .1f);
    figure({cx, H + 6.4f, 351.6f}, PI / 2, 3.3f, g,
           {{0, .95f, 0},
            {.05f, 1.36f, 0},
            {.10f, 1.70f, 0},
            {.10f, 1.02f, -.44f},
            {-.02f, 1.18f, -.36f},
            {.34f, 1.82f, .62f},
            {.10f, 1.52f, .46f},
            {.12f, .52f, -.10f},
            {.02f, .06f, -.12f},
            {.04f, .50f, .13f},
            {-.14f, .08f, .16f}});
    figure({cx - 5, H + 2.2f, 351.6f}, PI / 2 + .5f, 3.1f, g, seated(), true);
    figure({cx + 5, H + 2.2f, 351.6f}, PI / 2 - .5f, 3.1f, g, seated(), true);
    for (float e : {-1.f, 1.f}) {
      m.st = g;
      for (int i = 0; i < (nr ? 5 : 1); i++) {
        vec3 a{cx + e * .5f, H + 10.2f, 350.6f}, c{cx + e * (3.6f - i * .5f), H + 13.2f - i * 1.0f, 350.4f};
        m.quad(a, a + vec3{0, -.8f, 0}, c + vec3{0, -1.2f, 0}, c);
      }
    }
  }
  {
    vec3 q{cx, y0, 356.6f};
    box(q + vec3{-1.1f, -C, -1.1f}, q + vec3{1.1f, 2.1f, 1.1f}, granite(0x6a6a66), SF_CONCRETE);
    figure(q + vec3{0, 2.1f, 0}, PI / 2, 1.65f, bronze(), standing());
  }
  if (nr) {
    flag({cx - 28, H, 352.6f}, 9, tFlags[0], .3f);
    flag({cx + 28, H, 352.6f}, 9, tFlags[7], .3f);
  }
  // the concourse carried over 43rd Street; this half reaches the middle of the road
  overpass(304, 316);
}

void Kit::East::overpass(float z0, float z1) {  // building across the street, seen from below as a lit tunnel
  Finish st = S(0xc4b89e, M_STONE, .75f, 0, .9f);
  const float x0 = 1190, x1 = 1277, y0 = 6.2f, y1 = 26;
  for (float x : {x0, x1}) {
    MB w = x == x0 ? fr({x, z0}, {x, z1}, 0) : fr({x, z1}, {x, z0}, 0);
    w.st = st;
    w.quad({0, y0, 0}, {z1 - z0, y0, 0}, {z1 - z0, y1, 0}, {0, y1, 0});
    Arch a{6, 3.4f, 10, 17, 3.4f};
    pane(w, a, .06f, curtain(0x3a3226, 1));
    archTrim(w, a, .5f, .35f, st);
    w.st = S(0xa89c84, M_STONE, .8f, 0, 1);
    w.bbox({0, y0 - .5f, -.2f}, {z1 - z0, y0 + .5f, .35f});
    if (nr) decal(w, {4.6f, y0 - .42f, .38f}, {2.6f, 0, 0}, {0, .9f, 0}, tLow);
  }
  m.st = S(0x8a8272, M_STONE, .8f, 0, 1);
  m.quad({x0, y0, z0}, {x1, y0, z0}, {x1, y0, z1}, {x0, y0, z1});
  paving(x0, x1, z0, z1, y1, roofing());
  if (nr) k.solidBox({x0, y0, z0}, {x1, y1, z1}, SF_CONCRETE);
  float zk = z0 > 300 ? 310.8f : 297.2f;
  m.st = verdigris();
  float zr = z0 > 300 ? 316 : 292;
  m.quad({x0, y1, zr}, {x1, y1, zr}, {x1, y1 + 6, 304}, {x0, y1 + 6, 304});
  for (float x = x0 + 5; x < x1; x += 11) {
    box({x - .5f, 0, zk - .4f}, {x + .5f, y0, zk + .4f}, S(0xa89c84, M_STONE, .8f, 0, 1), SF_CONCRETE, false, 12);
    if (nr) {
      m.st = lit(0xffd9a0, .35f);
      m.bbox({x + 3.5f, y0 - .1f, z0 > 300 ? 306.f : 299.f}, {x + 7.5f, y0 - .02f, z0 > 300 ? 306.4f : 299.4f});
      m.st = S(0xa89c84, M_STONE, .8f, 0, 1);
      m.bbox({x - .35f, y0 - .55f, z0}, {x + .35f, y0, z1}, 8);
    }
  }
}

// The viaduct was never finished on this side: a skewed stub of roadway ends in mid-air over 42nd Street, and somebody has left a ramp on it.
void Kit::East::stub() {
  const float yaw = 1.905f;
  vec3 d = yawDir(yaw), s{-d.z, 0, d.x}, o{1164.6f, DK, 337};
  const float L0 = 6.3f, L1 = 34, hw = 3.7f;
  auto P = [&](float a, float e, float y) { return o + d * a + s * e + vec3{0, y, 0}; };
  Finish st = S(0x9a9282, M_STONE, .8f, 0, 1);
  m.st = S(0x3a3a3c, M_ASPHALT, .9f);
  m.quad(P(L0, hw, .006f), P(L1, hw, .006f), P(L1, -hw, .006f), P(L0, -hw, .006f));
  m.st = st;
  m.quad(P(L0, -hw, -.9f), P(L1, -hw, -.9f), P(L1, hw, -.9f), P(L0, hw, -.9f));
  for (float e : {-hw, hw}) m.quad(P(L0, e, -.9f), P(L1, e, -.9f), P(L1, e, 0), P(L0, e, 0));
  m.quad(P(L1, hw, -.9f), P(L1, -hw, -.9f), P(L1, -hw, 0), P(L1, hw, 0));
  cyl({1156.4f, C, 361.5f}, DK - 1, .7f, .7f, 14, st, SF_CONCRETE);
  if (!nr) {
    wheelRamp(P(L1 - 2.6f, 0, 0), yaw, 5.2f, 5, 1.05f);
    return;
  }
  k.solid(SOL_BOX, P((L0 + L1) * .5f, 0, 0), {(L1 - L0) * .5f, 0, hw}, yaw, DK - .9f, DK, DK, SF_ASPHALT);
  vec3 r = P(L1 - 2.6f, 0, 0);
  k.kicker(r.x, r.z, yaw, 2.6f, 2.5f, 1.05f, DK);
  for (float e : {-hw + .15f, hw - .15f}) {
    vec3 a = P(e < 0 ? 24 : 26, e, 0), c = P(L1, e, 0);
    m.st = st;
    vec3 u{0, .8f, 0}, z = s * .15f;
    m.quad(a - z, c - z, c - z + u, a - z + u);
    m.quad(c + z, a + z, a + z + u, c + z + u);
    m.quad(a + z + u, a - z + u, c - z + u, c + z + u);
    m.quad(c + z, c - z, c - z + u, c + z + u);
    k.solid(SOL_BOX, (a + c) * .5f, {len(c - a) * .5f, 0, .15f}, yaw, DK - .9f, DK + .8f, DK + .8f, SF_CONCRETE, true);
  }
  Rng q(9);
  m.st = S(0x6a3a22, M_METAL, .8f);
  for (int i = 0; i < 15; i++) {
    vec3 a = P(L1 - .1f, -hw + .4f + i * .5f, -.25f - .3f * (i & 1));
    m.cyl(a, a + d * q.r(.4f, 1.3f) + vec3{0, q.r(-.35f, .1f), 0} + s * q.r(-.15f, .15f), .018f, .018f, 4, false);
  }
  for (int i = 0; i < 5; i++) {
    vec3 a = P(L1 - .2f, -hw + .3f + i * 1.8f, -.5f);
    m.st = st;
    m.roundBox(a, {q.r(.2f, .5f), q.r(.2f, .4f), q.r(.3f, .7f)}, .08f);
  }
  // barricades across most of it: somebody has already pushed one aside, which leaves room for a car
  for (float e : {-2.9f, -1.0f}) k.prop(PR_SAWHORSE, P(13.4f, e, 0), yaw + PI / 2);
  k.prop(PR_SAWHORSE, P(16.8f, 3.3f, 0), yaw + .12f);
  for (float e : {-3.3f, -1.6f, 3.45f}) k.prop(PR_CONE, P(12, e, 0));
  {
    MB w = fr({P(12.6f, -3.1f, 0).x, P(12.6f, -3.1f, 0).z}, {P(12.6f, -.1f, 0).x, P(12.6f, -.1f, 0).z}, DK);
    decal(w, {2.9f, 1, -.05f}, {-2.9f, 0, 0}, {0, .88f, 0}, tClosed);
    w.st = iron();
    for (float x : {.2f, 2.6f}) w.bbox({x, 0, -.04f}, {x + .06f, 1.9f, .02f});
    decal(w, {0, 1, .03f}, {2.9f, 0, 0}, {0, .88f, 0}, tClosed);
  }
}

void Kit::East::slabTower(Finish st, Finish dk) {
  // the ramps climb from 44th Street on both sides and leave over 43rd
  struct Leg {
    float z0, z1, a, b;
  };
  for (Leg g : {Leg{239, 249, C, .80f}, Leg{249, 288, .80f, 5.75f}, Leg{288, 298, 5.75f, DK}}) {
    rampLeg(1159, 1168, g.z0, g.z1, g.a, g.b, true, true);
    rampLeg(1299, 1308, g.z0, g.z1, g.a, g.b, true, true);
  }
  for (float x : {1159.f, 1295.f}) deckBox(x, x + 13, 298, 304, true);
  Finish par = S(0xbcb096, M_STONE, .7f, 0, 1);
  balustrade({1159, DK, 298}, {1159, DK, 304}, 1, par, true, "Viaduct Wall");
  balustrade({1308, DK, 304}, {1308, DK, 298}, 1, par, true, "Viaduct Wall");
  balustrade({1172, DK, 304}, {1172, DK, 298}, 1, par);
  balustrade({1295, DK, 298}, {1295, DK, 304}, 1, par);
  balustrade({1172, DK, 298}, {1168, DK, 298}, 1, par);
  balustrade({1299, DK, 298}, {1295, DK, 298}, 1, par);
  // tower base, arcaded, with the concourse coming in from the south
  Poly p = rc(1176, 1291, 245, 292);
  solidP(p, 0, 26);
  lobby(p[2], p[3], C, 6.8f, S(0xb8bcc0, M_METAL, .3f, 0, .8f), 6);
  wall(p[0], p[1], C, 6.9f, dk);
  for (int i : {1, 3}) wall(p[i], p[(i + 1) & 3], C, 6.9f, st);
  walls(p, 6.9f, 26, face(0xa8a090, 4), 9, 6.8f);
  lid(p, 26, roofing());
  parapet(p, 26, 1.2f, st);
  if (nr)
    for (int i = 0; i < 18; i++) {
      float x = 1178 + i * 6.6f;
      box({x - .5f, C, 243.6f}, {x + .5f, 7.6f, 245}, st, SF_CONCRETE, true);
    }
  const float x0 = 1188, x1 = 1279, z0 = 250, z1 = 286;
  auto oct = [&](float i) {
    return Poly{{x0 + 25, z1 - i}, {x1 - 25, z1 - i}, {x1 - i, z1 - 11}, {x1 - i, z0 + 11},
                {x1 - 25, z0 + i}, {x0 + 25, z0 + i}, {x0 + i, z0 + 11}, {x0 + i, z1 - 11}};
  };
  Poly o = oct(0), in = oct(1.6f);
  Finish f = face(0xb0aa9c, 4), t = S(0xb4aea0, M_STONE, .7f, 0, 1);
  float ys[] = {26, 108, 115, 196, 203, 233};
  for (int i = 0; i < 5; i++) {
    if (i % 2) {
      walls(in, ys[i], ys[i + 1], S(0x2a2a2a, M_CORRUGATE, .7f));
      if (nr) ribs(o, ys[i], ys[i + 1], 3.2f, .7f, 0, t);
    } else {
      walls(o, ys[i], ys[i + 1], f, i * 3 + 2, ys[i] - 26 + 6.8f);
      if (nr) ribs(o, ys[i], ys[i + 1], 3.2f, .5f, .35f, t);
    }
  }
  walls(o, 233, 246, t);
  solidP(o, 26, 246);
  lid(o, 246, roofing());
  for (float y : {107.4f, 114.8f, 195.4f, 202.8f, 232.6f, 245.f}) course(o, y, 1.1f, .5f, t);
  for (int i : {0, 4}) {
    MB w = fr(o[i], o[i + 1], 234);
    float L = len(o[i + 1] - o[i]);
    decal(w, {(L - 40) * .5f, 3.4f, .3f}, {40, 0, 0}, {0, 5.2f, 0}, tTrans, .25f);
  }
  plant(1200, 1262, 256, 280, 246, 7);
  {
    m.st = S(0x55585a, M_PLAIN, .8f);
    m.cyl({1266, 246, 268}, {1266, 247.2f, 268}, 8, 8, nr ? 28 : 8);
    if (nr) {
      m.st = S(0xf2c21a, M_PLAIN, .6f);
      hoop({1266, 247.25f, 268}, {1, 0, 0}, {0, 0, 1}, 6.6f, .12f, 32);
      for (float x : {-1.6f, 1.6f}) m.box({1266 + x, 247.24f, 268}, {.3f, .03f, 2.4f});
      m.box({1266, 247.24f, 268}, {1.4f, .03f, .3f});
    }
  }
  if (nr) {
    bed({1173.4f, C, 249}, {1175.4f, C + .5f, 262}, "Planter Ledge", 3, .2f);
    bed({1292, C, 249}, {1294, C + .5f, 262}, "Planter Ledge", 4, .2f);
    flag({1180, C, 241}, 9, tFlags[5], .2f);
    flag({1287, C, 241}, 9, tFlags[9], .2f);
  }
  overpass(292, 304);
}

// ---- the gatehouse: an ornate tower sitting astride Park Avenue, traffic running through its base ----
// Each side of the avenue is its own tile and builds its own half of the base; the western one also carries the tower.
void Kit::East::gate(const Block &b) {
  street(b);
  const bool west = b.i == AMAD;
  const float cx = 1144, z0 = 90, z1 = 138, H = 62;
  Finish st = S(0xc2b28e, M_STONE, .75f, 0, .9f), dk = S(0xa89a78, M_STONE, .8f, 0, 1), f = face(0xc2b28e, 1);
  auto X = [&](float u) { return west ? cx - u : cx + u; };
  for (float z : {z1, z0}) {  // both street fronts: a carriage arch, a footway arch, then shops
    bool so = z == z1;
    float a = std::min(X(0), X(48)), e = std::max(X(0), X(48));
    MB w = so ? fr({a, z}, {e, z}, 0) : fr({e, z}, {a, z}, 0);
    auto lx = [&](float u) {
      float x = X(u);
      return so ? x - a : e - x;
    };
    auto rng = [&](float u, float v) {
      float p = lx(u), q = lx(v);
      return vec2{std::min(p, q), std::max(p, q)};
    };
    vec2 r1 = rng(0, 11.4f), r2 = rng(11.4f, 16), r3 = rng(16, 48);
    arched(w, r1.x, r1.y, 0, 11, {lx(5.9f), 4.7f, 0, 5.4f, 3.6f}, 24, st, dk);
    arched(w, r2.x, r2.y, 0, 11, {lx(13.8f), 1.6f, 0, 4.2f, 1.6f}, 24, st, dk);
    archTrim(w, {lx(5.9f), 4.7f, 0, 5.4f, 3.6f}, .7f, .4f, st);
    archTrim(w, {lx(13.8f), 1.6f, 0, 4.2f, 1.6f}, .4f, .3f, st);
    vec3 s0 = xform(w.X, {r3.x, 0, 0}), s1 = xform(w.X, {r3.y, 0, 0});
    shopRow({s0.x, z}, {s1.x, z}, C, 6.8f, 0xb8a884, so ? 19 : 23);
    w.st = st;
    w.quad({r3.x, 6.8f, 0}, {r3.y, 6.8f, 0}, {r3.y, 11, 0}, {r3.x, 11, 0});
    wall({so ? a : e, z}, {so ? e : a, z}, 11, H, f, 5, 10.2f);
    if (nr) {
      for (int i = 0; i < 5; i++) {
        float x = lx(17 + i * 7.6f);
        w.st = st;
        w.bbox({x - .6f, 7, 0}, {x + .6f, H - 4, .5f}, 16);
      }
      w.st = gold();
      w.box({lx(5.9f), 10, .3f}, {1.2f, .8f, .4f});
    }
  }
  {
    vec2 o0{X(48), west ? z0 : z1}, o1{X(48), west ? z1 : z0};
    wall(o0, o1, C, H, f, 9, 0);
  }
  Poly base = rc(std::min(X(0), X(48)), std::max(X(0), X(48)), z0, z1);
  lid(base, H, roofing());
  if (nr) {
    auto bx = [&](float u, float v, float y0, float y1) { k.solidBox({std::min(X(u), X(v)), y0, z0}, {std::max(X(u), X(v)), y1, z1}, SF_CONCRETE); };
    bx(0, 1.2f, 0, H);
    bx(10.6f, 12.2f, 0, H);
    bx(15.4f, 48, 0, H);
    bx(1.2f, 10.6f, 8.6f, H);
    bx(12.2f, 15.4f, 5.6f, H);
    for (float z = z0 + 5; z < z1; z += 7.6f) {
      m.st = lit(0xffd9a0, .4f);
      vec3 q{X(5.9f), 8.86f, z};
      m.box(q, {.5f, .05f, .5f});
    }
  }
  for (float z : {z0, z1}) {
    bool so = z == z1;
    vec2 a{std::min(X(0), X(48)), z}, e{std::max(X(0), X(48)), z};
    if (!so) std::swap(a, e);
    MB w = fr(a, e, 0);
    w.st = st;
    w.bbox({0, 10.6f, 0}, {48, 11.4f, .6f}, 16 | 3);
    w.bbox({-.3f, H - 2.6f, 0}, {48.3f, H - .4f, 1.3f}, 16);
    w.bbox({0, H - .4f, -.3f}, {48, H + 1.2f, .2f}, 16);
    if (nr)
      for (int i = 0; i < 48; i++) w.bbox({i + .25f, H - 3.1f, 0}, {i + .75f, H - 2.6f, .8f}, 16);
  }
  if (west) {
    Poly t = rc(cx - 25, cx + 25, 95, 133);
    prism(t, H, 150, f, 13, H - 11 + 10.2f);
    if (nr) {
      ribs(t, H, 146, 6.4f, 1, .5f, st);
      parapet(t, 150, 1.6f, st);
    }
    cornice(t, 144, 4, 1.6f, st);
    for (vec2 q : t) {
      m.st = st;
      m.bbox({q.x - 2.4f, 138, q.y - 2.4f}, {q.x + 2.4f, 155, q.y + 2.4f}, 4);
      cone(rc(q.x - 2.4f, q.x + 2.4f, q.y - 2.4f, q.y + 2.4f), 155, {q.x, 161, q.y}, verdigris());
    }
    hip(cx - 22, cx + 22, 98, 130, 151, 172, 17, verdigris(.92f), 11.5f);
    if (nr)
      for (int r2 = 0; r2 < 3; r2++)
        for (int i = 0; i < 5 - r2; i++)
          for (float e : {-1.f, 1.f}) {
            float u = (r2 + .45f) / 3.4f, y = 151 + u * 21, z = 114 + e * (16 - 11.5f * u), x = cx + (i - (4 - r2) * .5f) * 7;
            m.st = gold();
            m.bbox({x - .8f, y, z - .9f}, {x + .8f, y + 1.9f, z + .9f});
            m.st = dark();
            m.bbox({x - .5f, y + .3f, z - .95f}, {x + .5f, y + 1.5f, z + .95f});
          }
    Poly l = ngon(cx, 114, 4.4f, 8, PI / 8);
    prism(l, 172, 174, st, 0, -1, false);
    for (int i = 0; i < 8; i++) column({cx + cosf(TAU * i / 8 + .39f) * 3.8f, 174, 114 + sinf(TAU * i / 8 + .39f) * 3.8f}, 6, .42f, gold());
    m.st = lit(0xffc860, .3f);
    m.cyl({cx, 174, 114}, {cx, 180, 114}, 2.2f, 2.2f, nr ? 12 : 6);
    prism(ngon(cx, 114, 4.7f, 8, PI / 8), 180, 181.2f, gold(), 0, -1, false);
    m.st = gold();
    m.ball({cx, 181.2f, 114}, {3.7f, 4.4f, 3.7f}, nr ? 16 : 8, nr ? 9 : 5);
    m.cyl({cx, 185, 114}, {cx, 194, 114}, .5f, .04f, 8);
    for (float e : {-1.f, 1.f}) {
      MB w = e > 0 ? fr({cx - 6, z1}, {cx + 6, z1}, 11) : fr({cx + 6, z0}, {cx - 6, z0}, 11);
      w.st = st;
      w.bbox({0, .6f, 0}, {12, 1.6f, 1.8f}, 16);
      w.st = gold();
      w.cyl({6, 4.6f, 0}, {6, 4.6f, .8f}, 2.6f, 2.6f, nr ? 28 : 10);
      decal(w, {3.7f, 2.3f, .84f}, {4.6f, 0, 0}, {0, 4.6f, 0}, tClock, .06f);
      for (float x : {2.2f, 9.8f}) figure(xform(w.X, {x, 1.6f, 1}), e > 0 ? PI / 2 : -PI / 2, 2.4f, S(0xb8a884, M_STONE, .8f), seated(), true);
    }
    plain(981, 1015, 87.5f, 140.5f, 88, 0xb0a48c, 2, 0xc8bca2, 81, 13);
    plain(1017, 1054, 87.5f, 140.5f, 118, 0x8a5a44, 7, 0xc8bca2, 85, 5, 70, 5);
    plain(1056, 1094, 87.5f, 140.5f, 76, 0xb8aa8c, 1, 0xc8bca2, 89, 5);
  } else {
    plain(1194, 1230, 87.5f, 140.5f, 84, 0xb8aa8c, 1, 0xc8bca2, 91, 5);
    plain(1232, 1268, 87.5f, 140.5f, 132, 0x9a9488, 4, 0xa8a298, 93, 5);
    plain(1270, 1307, 87.5f, 140.5f, 66, 0x7a4636, 7, 0xc8bca2, 97, 7);
  }
}
