// GRIDLOCK '02 - the glass hall along the river

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"

// ---- the glass hall along the river: one building over four blocks, with 35th, 36th and 37th Street running underneath it ----
void Kit::wLattice(const WWall &w, float y0, float y1, float cell, bool nr) {  // the space frame behind the glass, drawn as light tubes on it
  MB m = wAt(w);
  Finish f = S(0xc4ccd0, M_METAL, .4f, 0, .7f);
  m.st = f;
  int n = std::max(1, (int)roundf(w.w / cell)), k = std::max(1, (int)roundf((y1 - y0) / cell));
  float bw = w.w / n, bh = (y1 - y0) / k, t = nr ? .07f : .14f;
  auto bar = [&](float xa, float ya, float xb, float yb) {
    vec3 d = norm(vec3{xb - xa, yb - ya, 0}), s{-d.y * t, d.x * t, 0};
    m.quad(vec3{xa, ya, .1f} - s, vec3{xb, yb, .1f} - s, vec3{xb, yb, .1f} + s, vec3{xa, ya, .1f} + s);
  };
  for (int j = 0; j <= k; j++) bar(0, y0 + j * bh, w.w, y0 + j * bh);
  if (nr)
    for (int i = 0; i <= n; i++) bar(i * bw, y0, i * bw, y1);
  int st = nr ? 1 : 3;
  for (int i = 0; i < n; i += st) {
    if (nr)
      for (int j = 0; j < k; j++) {
        bar(i * bw, y0 + j * bh, (i + 1) * bw, y0 + (j + 1) * bh);
        bar((i + 1) * bw, y0 + j * bh, i * bw, y0 + (j + 1) * bh);
      }
    else {
      float a = i * bw, c = std::min(w.w, (i + st) * bw);
      bar(a, y0, c, y1);
      bar(c, y0, a, y1);
    }
  }
  if (nr && w.w * (y1 - y0) < 1600) {
    m.st = S(0xe0e6e8, M_METAL, .3f, 0, .8f);
    for (int i = 0; i <= n; i++)
      for (int j = 0; j <= k; j++) m.box({i * bw, y0 + j * bh, .13f}, {.13f, .13f, .05f}, 16);
  }
}

void Kit::convention(const Block &b, bool nr) {
  wStreet(b, nr);
  const float z0 = b.n == 37 ? CV_Z0 : stZ(b.n + 1), z1 = b.n == 34 ? CV_Z1 : stZ(b.n), L1 = 7.4f, H1 = 19.4f, H2 = 28;
  Finish gl = S(0x3a4448, M_CURTAIN, .1f, 0, 3 / 8.f), gl2 = S(0x4a5a60, M_CURTAIN, .1f, 0, 0), conc = S(0x7a7872, M_STONE, .85f, 0, 1);
  MB m = mb();
  Poly pad = wCut(b.pad[0], CV_X0, CV_X1, std::max(b.z0 + 4, CV_Z0), std::min(b.z1 - 4, CV_Z1));
  wMass(pad, 0, L1, conc, 0, nr, WM_PLAINTOP);
  for (auto &w : wWalls(pad)) {
    bool east = w.n.x > .9f, west = w.n.x < -.9f;
    if (east) {
      MB q = wAt(w);
      q.st = S(0x2a3438, M_CURTAIN, .1f, 0, 1 / 8.f);
      q.quadUV({1, .4f, .06f}, {w.w - 1, .4f, .06f}, {w.w - 1, L1 - .4f, .06f}, {1, L1 - .4f, .06f}, {64, .4f, 64 + w.w - 2, L1 - .4f});
      q.st = S(0xffe8c8, M_GLOW, .5f, .10f);
      q.quad({w.w * .5f - 9, .1f, .1f}, {w.w * .5f + 9, .1f, .1f}, {w.w * .5f + 9, 3.2f, .1f}, {w.w * .5f - 9, 3.2f, .1f});
      decal(q, {w.w * .5f - 9, 0, .14f}, {9, 0, 0}, {0, 3.2f, 0}, twDoor[0], .06f);
      decal(q, {w.w * .5f, 0, .14f}, {9, 0, 0}, {0, 3.2f, 0}, twDoor[0], .06f);
      wBoard(w, w.w * .5f - 10, 4, 20, 2.6f, twName[4], .12f, nr, 1.4f);
      if (w.w > 50)
        for (float s : {-1.f, 1.f}) wBoard(w, w.w * .5f + s * 19 - 5, 2, 10, 5, twPort, .07f, nr, .3f);
      if (nr) wLamp(wPt(w, w.w * .5f, 4, 4), {1.2f, 1.2f, 1.3f}, 18);
    } else if (nr) {
      MB q = wAt(w);
      int n = (int)(w.w / (west ? 8 : 9));
      for (int i = 0; i < n; i++) {
        float x = (i + .5f) * w.w / n;
        if (west && i % 3 == 1) {
          decal(q, {x - 2.4f, 2.6f, .06f}, {4.8f, 0, 0}, {0, 2.4f, 0}, twPort, .04f);
          continue;
        }
        rollGate(q, x - 2.1f, 1.1f, 4.2f, 4.2f, twGate, i + b.n);
        q.st = S(0x1a1a1a, M_RUBBER, .9f);
        for (float s : {-2.3f, 2.3f}) q.bbox({x + s - .15f, .7f, 0}, {x + s + .15f, 1.5f, .3f}, 16);
        q.st = S(0xf5c518, M_METAL, .5f);
        q.bbox({x - 2.2f, .95f, 0}, {x + 2.2f, 1.1f, .2f}, 16);
      }
    }
  }
  // the main hall spans the streets
  Poly hall = wRect(CV_X0, CV_X1, z0, z1), up = wCut(wRect(CV_X0 + 12, CV_X1 - 12, CV_Z0 + 12, CV_Z1 - 12), -1e4f, 1e4f, z0, z1);
  auto shell = [&](const Poly &p, float y0, float y1, Finish f, float za, float zb) {
    for (auto &w : wWalls(p)) {
      bool ns = fabsf(w.n.z) > .9f;
      if (ns && fabsf(w.o.z - za) > .1f && fabsf(w.o.z - zb) > .1f) continue;
      MB q = wAt(w);
      q.st = f;
      float u = ns ? w.o.x * w.r.x : w.o.z * w.r.z;
      q.quadUV({0, y0, 0}, {w.w, y0, 0}, {w.w, y1, 0}, {0, y1, 0}, {u + 2048, y0, u + 2048 + w.w, y1});
      wLattice(w, y0, y1, 3, nr);
    }
    padPoly(p, CURB + y1, S(0x565c5e, M_ROOF, .8f), Finish(), 0);
    if (nr) solidPoly(p, CURB + y0, CURB + y1, SF_CONCRETE);
  };
  shell(hall, L1, H1, gl, CV_Z0, CV_Z1);
  shell(up, H1, H2, gl, CV_Z0 + 12, CV_Z1 - 12);
  m.st = S(0x6a6e70, M_PLAIN, .8f, .012f);
  m.quad({CV_X0, CURB + L1, z0}, {CV_X1, CURB + L1, z0}, {CV_X1, CURB + L1, z1}, {CV_X0, CURB + L1, z1});
  if (nr)
    for (float x = CV_X0 + 20; x < CV_X1 - 10; x += 24)
      for (int i = 0; i < 3; i++) {
        vec2 q{x + i * 7, lerp(z0 + 14, z1 - 14, (i + .5f) / 3)};
        if (!wHas(up, q) || (b.n >= 35 && b.n <= 36 && q.x > -350)) continue;
        m.st = S(0x9aa0a2, M_METAL, .5f, 0, .4f);
        m.bbox({q.x - 2, CURB + H2, q.y - 1.4f}, {q.x + 2, CURB + H2 + 1.8f, q.y + 1.4f}, 4);
      }
  for (int n = b.n; n <= b.n + 1; n++) {
    if (n < 35 || n > 37) continue;
    float z = stZ(n), s = n == b.n ? -1.f : 1.f;
    for (float x = CV_X0 + 8; x < CV_X1; x += 14) {
      m.st = S(0xf4fff4, M_GLOW, .5f, .3f);
      m.bbox({x, CURB + L1 - .16f, z + s * 2.6f - .16f}, {x + 5, CURB + L1 - .06f, z + s * 2.6f + .16f});
      if (nr && ((int)x / 14) % 2 == 0) wLamp({x + 2, L1 - 1, z + s * 3}, {1.1f, 1.2f, 1.1f}, 16);
      if (!nr) continue;
      vec3 c{x + 2, CURB, z + s * 7.6f};
      m.st = S(0x9a9a94, M_STONE, .8f, 0, 1);
      m.cyl(c, c + vec3{0, L1, 0}, .42f, .42f, 12, false);
      solid(SOL_CYL, c, {.45f, 0, .45f}, 0, 0, CURB + L1, CURB + L1, SF_CONCRETE);
    }
  }
  if (b.n == 36) {  // the crystal: a cube of glass with cut corners over the lobby
    Poly c = wRect(-347, -286, 806, 867);
    shell(c, H2, 40, gl2, 806, 867);
    if (nr) solidPoly(c, CURB + H1, CURB + 44, SF_CONCRETE);
    auto ws = wWalls(c, CURB + 40);
    auto wt = wWalls(wIn(c, 8), CURB + 48);
    for (size_t i = 0; i < 4; i++) {
      vec3 a = ws[i].o, d = a + ws[i].r * ws[i].w, e = wt[i].o, f = e + wt[i].r * wt[i].w;
      m.st = gl2;
      m.quad(a, d, f, e);
      m.st = S(0xc4ccd0, M_METAL, .4f, 0, .7f);
      vec3 n = norm(cross(d - a, e - a)) * .12f;
      int N = nr ? 20 : 7;
      auto tube = [&](vec3 p, vec3 q) {
        vec3 t = norm(q - p), s = cross(n, t) * (nr ? .6f : 1.2f);
        m.quad(p + n - s, p + n + s, q + n + s, q + n - s);
        m.quad(q + n - s, q + n + s, p + n + s, p + n - s);
      };
      for (int k = 0; k < N; k++) {
        float u = (float)k / N, v = (k + 1.f) / N;
        tube(lerp(a, d, u), lerp(e, f, v));
        tube(lerp(a, d, v), lerp(e, f, u));
      }
      tube(a, d);
      tube(e, f);
      tube(a, e);
      if (nr) tube(lerp(a, e, .5f), lerp(d, f, .5f));
    }
    padPoly(wIn(c, 8), CURB + 48, gl2, Finish(), 0);
    m.st = S(0xffe8c0, M_GLOW, .5f, .035f);
    for (auto &w : wWalls(wIn(c, .4f))) {
      MB q = wAt(w);
      q.quad({3, H2 + .2f, .52f}, {w.w - 3, H2 + .2f, .52f}, {w.w - 3, H2 + 1, .52f}, {3, H2 + 1, .52f});
    }
  }
  if (nr)
    for (float z = b.z0 + 8; z < std::min(b.z1, CV_Z1) - 6; z += 16) {
      wFlag({CV_X1 + 1, CURB, z}, 9, (int)z);
      if (z + 10 < std::min(b.z1, CV_Z1) - 5)
        ledge({CV_X1 + .3f, CURB, z + 3}, {CV_X1 + 1.2f, CURB + .45f, z + 11}, S(0x55504c, M_STONE, .5f, 0, 1), SF_CONCRETE, "Center Ledge",
              S(0x6a6560, M_STONE, .35f, 0, 1));
    }
  if (b.n != 34 || !nr) {
    if (b.n == 34) {
      wSlope({-287, CURB, 961}, {-350, CURB + 6.2f, 961}, 4.6f, S(0x7c6c5c, M_GRIP, .95f), S(0x64584c, M_GRIP, .95f), SF_DIRT, false);
      wSlope({-406, CURB, 961}, {-364.5f, CURB + 3.1f, 961}, 6, S(0x7c6c5c, M_GRIP, .95f), S(0x64584c, M_GRIP, .95f), SF_DIRT, false);
    }
    return;
  }
  // the lot on 34th Street: they are digging the annex. A truck ramp of packed dirt, a hole's worth of equipment, a second ramp down
  padPoly(wRect(-424, -276, 943, 973), CURB + .01f, S(0x86786a, M_GRIP, .95f), Finish(), 0);
  Finish dirt = S(0x7c6c5c, M_GRIP, .95f), side = S(0x665a4e, M_GRIP, .95f), ply = S(0xb8905c, M_PLY, .55f), steel = S(0x5a5e60, M_METAL, .5f, 0, .5f);
  wSlope({-287, CURB, 961}, {-344, CURB + 5.4f, 961}, 4.6f, dirt, side, SF_DIRT, true);
  wSlope({-344, CURB + 5.4f, 961}, {-350, CURB + 6.4f, 961}, 4.6f, ply, S(0x7c5c38, M_WOOD, .8f), SF_WOOD, true);
  wSlope({-406, CURB, 961}, {-364.5f, CURB + 3.1f, 961}, 6, dirt, side, SF_DIRT, true);
  m.st = steel;
  for (float s : {-1.f, 1.f})
    for (float x = -300; x > -350; x -= 7) {
      float y = CURB + 5.4f * (-287 - x) / 57;
      m.bbox({x - .08f, 0, 961 + s * 4.75f - .08f}, {x + .08f, y + .5f, 961 + s * 4.75f + .08f});
    }
  m.st = S(0x5a4c40, M_GRIP, 1);
  for (int i = 0; i < 14; i++) {
    float x0 = -424 + (i * 37) % 118, z = 946.5f + (i * 29) % 25, dz = (i * 13) % 7 - 3.f;
    if (z + dz < 945 || z + dz > 971.5f) dz = 0;
    for (float s : {-.8f, .8f})
      patch(m, 8, 1, [&](float u, float v) { return vec3{x0 + u * 30, CURB + .02f + .001f * i, z + s + smooth(0, 1, u) * dz + (.5f - v) * .34f}; });
  }
  static const unsigned cc[] = {0x8a3a24, 0x2a5a8a, 0x3a6a4a};
  for (int i = 0; i < 3; i++) {
    float z = 953.5f + i * 5;
    m.st = S(cc[i], M_CORRUGATE, .6f);
    m.bbox({-363.5f, CURB, z}, {-351.5f, CURB + 2.6f, z + 2.44f}, 4);
    solidBox({-363.5f, 0, z}, {-351.5f, CURB + 2.6f, z + 2.44f}, SF_METAL);
    m.st = S(cc[(i + 1) % 3], M_METAL, .6f);
    for (float x : {-363.5f, -351.5f}) m.bbox({x - .06f, CURB, z - .05f}, {x + .06f, CURB + 2.65f, z + 2.5f});
  }
  for (int i = 0; i < 6; i++) {
    m.st = S(0x9a9a92, M_STONE, .85f, 0, 1);
    float z = 946 + (i % 3) * 1.3f, y = CURB + .62f + (i / 3) * 1.1f;
    m.cyl({-318, y, z + (i / 3) * .65f}, {-310, y, z + (i / 3) * .65f}, .62f, .62f, 14);
  }
  solidBox({-318, 0, 945.4f}, {-310, CURB + 2.3f, 949.4f}, SF_CONCRETE, true);
  for (int i = 0; i < 4; i++) {
    m.st = S(0x7a4a30, M_METAL, .7f, 0, .3f);
    float y = CURB + .3f + (i / 2) * .42f;
    m.bbox({-338, y - .18f, 946 + (i % 2) * .7f}, {-324, y - .14f, 946.4f + (i % 2) * .7f});
    m.bbox({-338, y + .14f, 946 + (i % 2) * .7f}, {-324, y + .18f, 946.4f + (i % 2) * .7f});
    m.bbox({-338, y - .14f, 946.17f + (i % 2) * .7f}, {-324, y + .14f, 946.23f + (i % 2) * .7f});
  }
  solidBox({-338, 0, 945.9f}, {-324, CURB + .92f, 947.2f}, SF_METAL, true);
  rail({{-338, CURB + .93f, 947.2f}, {-324, CURB + .93f, 947.2f}}, SF_METAL, "Girder Stack");
  for (float x : {-420.f, -408.f, -396.f, -384.f, -372.f, -360.f, -348.f, -336.f, -324.f, -312.f, -300.f})
    jersey(x, 974.2f, 0, 5, 0xc8c2b4, ((int)x / 12) & 3);
  for (float s : {-1.f, 1.f}) {
    sign({-283.5f, CURB + 1.4f, 961 + s * 7 + 1.2f}, {0, 0, -2.4f}, {0, 1.17f, 0}, twWork[s > 0 ? 0 : 1], .03f, {1, 1, 1}, true);
    m.st = steel;
    for (float z : {-1.f, 1.f}) m.cyl({-283.4f, CURB, 961 + s * 7 + z}, {-283.4f, CURB + 2.6f, 961 + s * 7 + z}, .04f, .04f, 6);
    for (int i = 0; i < 4; i++) prop(PR_CONE, {-284.f - i * 3, CURB, 961 + s * 5.6f}, 0);
  }
  dumpster(-292, 948, 0, 0x2a5a3a, 1);
  wLamp({-306, 9, 967}, {3, 2.6f, 1.8f}, 30);
  wLamp({-366, 9.5f, 967}, {3, 2.6f, 1.8f}, 30);
  for (float x : {-306.f, -366.f}) {
    m.st = S(0xf2c21a, M_METAL, .5f);
    m.cyl({x, CURB, 971}, {x, CURB + 8, 971}, .09f, .07f, 8);
    m.st = S(0xfff4d0, M_GLOW, .5f, .5f);
    m.box({x, CURB + 8, 970.7f}, {.9f, .32f, .1f});
    solid(SOL_CYL, {x, 0, 971}, {.15f, 0, .15f}, 0, 0, 8, 8, SF_METAL, true);
  }
}

bool Kit::west(const Block &b, bool nr) {
  switch (b.special) {
    case BK_TIMES:
      timesBlock(b, nr);
      return true;
    case BK_EMPIRE:
      empire(b, nr);
      return true;
    case BK_HERALD:
      herald(b, nr);
      return true;
    case BK_GARDEN:
      arena(b, nr);
      return true;
    case BK_POST:
      postOffice(b, nr);
      return true;
    case BK_PORTAUTH:
      busTerminal(b, nr);
      return true;
    case BK_BRYANT:
      bryant(b, nr);
      return true;
    case BK_JAVITS:
      convention(b, nr);
      return true;
    default:
      return false;
  }
}
