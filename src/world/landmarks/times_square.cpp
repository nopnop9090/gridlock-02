// GRIDLOCK '02 - Times Square

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/mesh.h"
#include "render/gpu_mesh.h"
#include "render/view.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "map/roads.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"

// ---- Times Square: ten blocks around the crossing of Broadway and 7th Avenue ----
const std::vector<Kit::WLot> &Kit::timesLots(int i, int n) {
  static const std::vector<WLot> a[10] = {{{392, 427, 0, 1, 31, 142, 4, 10, 0x9fb0b0, WL_SIGN},
                                           {364, 392, .45f, 1, 0, 21, 0, 0, 0, WL_THEATER_S},
                                           {340, 364, .45f, 1, 0, 19, 0, 0, 1, WL_THEATER_S},
                                           {314, 340, .45f, 1, 0, 22, 0, 0, 0, WL_THEATER_S},
                                           {298, 314, .45f, 1, 0, 34, 0, 1, 0xa89878, WL_OLD},
                                           {277, 298, 0, 1, 0, 62, 0, 0, 0x745044, WL_OLD},
                                           {350, 392, 0, .45f, 0, 48, 0, 7, 0x6a4a40, WL_OLD},
                                           {324, 350, 0, .45f, 0, 20, 0, 0, 1, WL_THEATER_N},
                                           {298, 324, 0, .45f, 0, 30, 0, 2, 0xc8c4b8, WL_OLD}},  // 42nd
                                          {{378, 427, 0, 1, 0, 118, 0, 1, 0xb8a888, WL_CLOCK},
                                           {348, 378, .5f, 1, 0, 20, 0, 0, 1, WL_THEATER_S},
                                           {318, 348, .5f, 1, 0, 22, 0, 0, 0, WL_THEATER_S},
                                           {292, 318, .5f, 1, 0, 58, 0, 0, 0x846454, WL_OLD},
                                           {346, 378, 0, .5f, 0, 21, 0, 0, 0, WL_THEATER_N},
                                           {314, 346, 0, .5f, 0, 19, 0, 0, 1, WL_THEATER_N},
                                           {292, 314, 0, .5f, 0, 26, 0, 7, 0x5a3a34, WL_OLD},
                                           {277, 292, 0, 1, 0, 40, 0, 0, 0x9a6a50, WL_OLD}},
                                          {{376, 427, 0, 1, 24, 176, 7, 13, 0x6a6e72, WL_FINS},
                                           {344, 370, .5f, 1, 0, 21, 0, 0, 0, WL_THEATER_S},
                                           {316, 344, .5f, 1, 0, 19, 0, 0, 1, WL_THEATER_S},
                                           {342, 370, 0, .5f, 0, 20, 0, 0, 1, WL_THEATER_N},
                                           {316, 342, 0, .5f, 0, 22, 0, 0, 0, WL_THEATER_N},
                                           {296, 316, 0, 1, 0, 86, 0, 3, 0xa89a80, WL_OLD},
                                           {277, 296, 0, 1, 0, 32, 0, 0, 0x7c5446, WL_OLD}},
                                          {{366, 427, 0, 1, 40, 152, 9, 4, 0xb4aca0, WL_HOTEL},
                                           {338, 366, .5f, 1, 0, 21, 0, 0, 1, WL_THEATER_S},
                                           {310, 338, .5f, 1, 0, 20, 0, 0, 0, WL_THEATER_S},
                                           {334, 366, 0, .5f, 0, 22, 0, 0, 0, WL_THEATER_N},
                                           {310, 334, 0, .5f, 0, 46, 0, 1, 0xa8967a, WL_OLD},
                                           {277, 310, 0, 1, 0, 72, 0, 0, 0x68483e, WL_OLD}},
                                          {{384, 427, 0, 1, 30, 168, 5, 15, 0x9ab4c0, WL_SIGN},
                                           {354, 384, .5f, 1, 0, 20, 0, 0, 0, WL_THEATER_S},
                                           {354, 384, 0, .5f, 0, 21, 0, 0, 1, WL_THEATER_N},
                                           {322, 354, 0, 1, 0, 78, 0, 2, 0xd0ccc0, WL_OLD},
                                           {296, 322, .5f, 1, 0, 19, 0, 0, 1, WL_THEATER_S},
                                           {296, 322, 0, .5f, 0, 28, 0, 0, 0x80594a, WL_OLD},
                                           {277, 296, 0, 1, 0, 44, 0, 7, 0x5e4038, WL_OLD}},
                                          {{440, 545, 0, 1, 34, 226, 8, 11, 0x8a7a60, WL_CORNER},
                                           {545, 572, .5f, 1, 0, 52, 0, 1, 0xb4a48a, WL_OLD},
                                           {545, 572, 0, .5f, 0, 21, 0, 0, 0, WL_THEATER_N},
                                           {572, 592, 0, 1, 0, 148, 0, 12, 0x9aa4a8, WL_OFFICE}},
                                          {{440, 530, 0, 1, 30, 196, 7, 15, 0x9ab4c0, WL_SIGN},
                                           {530, 560, .5f, 1, 0, 20, 0, 0, 0, WL_THEATER_S},
                                           {530, 560, 0, .5f, 0, 40, 0, 0, 0x765244, WL_OLD},
                                           {560, 590, 0, 1, 0, 128, 0, 3, 0xa8a090, WL_OFFICE}},
                                          {{440, 514, 0, 1, 27, 172, 6, 14, 0x7a9a88, WL_SIGN},
                                           {514, 546, .5f, 1, 0, 21, 0, 0, 1, WL_THEATER_S},
                                           {514, 546, 0, .5f, 0, 20, 0, 0, 0, WL_THEATER_N},
                                           {550, 589, 0, 1, 0, 168, 0, 5, 0xb0aca4, WL_OFFICE}},
                                          {{440, 506, 0, 1, 35, 182, 6, 10, 0x8aa4a4, WL_SIGN},
                                           {506, 536, .5f, 1, 0, 20, 0, 0, 0, WL_THEATER_S},
                                           {506, 536, 0, .5f, 0, 36, 0, 7, 0x6a463c, WL_OLD},
                                           {546, 588, 0, 1, 0, 198, 0, 13, 0x5a5e62, WL_OFFICE}},
                                          {{440, 500, 0, 1, 29, 150, 6, 12, 0xa8b0b4, WL_SIGN},
                                           {500, 530, .5f, 1, 0, 21, 0, 0, 1, WL_THEATER_S},
                                           {500, 530, 0, .5f, 0, 20, 0, 0, 0, WL_THEATER_N},
                                           {530, 548, 0, 1, 0, 56, 0, 0, 0x80584a, WL_OLD},
                                           {552, 590, 0, 1, 0, 184, 0, 3, 0xb4aa98, WL_OFFICE}}};
  return a[(i == A7 ? 5 : 0) + n - 42];
}

void Kit::theatre(const Poly &p, float side, float H, int show, int seed, bool stone, bool nr) {
  WWall w = wFace(p, {0, side});
  float W = w.w, c = W * .5f;
  Finish wall = stone ? S(0xc4b294, M_STONE, .8f, 0, .25f) : S(0x7c4c3e, M_BRICK, .9f, 0, .5f),
         trim = stone ? S(0xd8caa8, M_STONE, .7f, 0, .6f) : S(0xcabc9c, M_STONE, .8f, 0, .6f), back = S(0x5e463c, M_BRICK, .9f, 0, .5f);
  vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
  for (vec2 q : p) {
    lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
    hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
  }
  float mid = side > 0 ? lerp(lo.y, hi.y, .45f) : lerp(lo.y, hi.y, .55f);
  wMass(side > 0 ? wCut(p, lo.x, hi.x, mid, hi.y) : wCut(p, lo.x, hi.x, lo.y, mid), 0, H, wall, seed, nr);
  wMass(side > 0 ? wCut(p, lo.x, hi.x, lo.y, mid) : wCut(p, lo.x, hi.x, mid, hi.y), 0, H + 9, back, seed, nr);  // the fly tower stands behind the house
  wBelt(w, H - 1.6f, .5f, .35f, trim);
  wBelt(w, H - .5f, .5f, .8f, trim);
  wBelt(w, 6.9f, .45f, .3f, trim);
  MB m = wAt(w);
  Finish glass = S(0xffffff, M_WINDOW, .1f);
  float bay = W / 5, aw = bay * .62f, ah = H - 11.2f;
  for (int i = 0; i < 3; i++) {
    float x = c + (i - 1) * bay;
    if (nr)
      wArch(m, x, 8.2f, aw, ah, glass, trim, .28f, seed * 3.1f + i * 6.2f);
    else {
      m.st = trim;
      m.quad({x - aw * .6f, 8.2f, .02f}, {x + aw * .6f, 8.2f, .02f}, {x + aw * .6f, 8.2f + ah, .02f}, {x - aw * .6f, 8.2f + ah, .02f});
      m.st = glass;
      m.quadUV({x - aw * .5f, 8.2f, .06f}, {x + aw * .5f, 8.2f, .06f}, {x + aw * .5f, 8 + ah, .06f}, {x - aw * .5f, 8 + ah, .06f},
               {seed * 3.1f, 8.2f, seed * 3.1f + aw, 8 + ah});
    }
  }
  if (nr) {
    m.st = trim;
    for (float x : {.45f, c - bay * 1.5f, c - bay * .5f, c + bay * .5f, c + bay * 1.5f, W - .45f}) {
      m.bbox({x - .42f, 7.3f, 0}, {x + .42f, 8.1f, .38f}, 16);
      m.bbox({x - .32f, 8.1f, 0}, {x + .32f, H - 2.4f, .26f}, 16);
      m.bbox({x - .45f, H - 2.4f, 0}, {x + .45f, H - 1.6f, .42f}, 16);
      m.ball({x, H - 2, .42f}, {.22f, .26f, .12f}, 8, 6);
    }
    int nd = (int)(W / .8f);
    for (int i = 0; i <= nd; i++) {
      float x = lerp(.3f, W - .3f, (float)i / nd);
      m.bbox({x - .13f, H - 1.05f, 0}, {x + .13f, H - .5f, .55f}, 16);
    }
    m.st = S(0xe8dcb8, M_STONE, .7f, 0, .8f);
    for (float x : {c - bay, c, c + bay}) {
      m.ball({x, 7.6f, .3f}, {.5f, .3f, .14f}, 10, 6);
    }
    for (float x : {W * .06f, W * .94f}) {
      m.st = S(0x2a2e30, M_METAL, .5f);
      m.bbox({x - .9f, 0, 0}, {x + .9f, 2.4f, .06f}, 16);
      m.st = S(0xffe0b0, M_GLOW, .5f, .12f);
      m.bbox({x - .16f, 2.75f, .05f}, {x + .16f, 3.05f, .25f}, 16);
    }
  }
  wMarquee(w, c, std::min(W * .62f, 17.f), show, nr);
  wBlade(w, (show & 1) ? W * .11f : W * .89f, 7.6f, H - 8.6f, 1.9f, twBlade[show % 7 == 4 ? 6 : show % 7], nr);
}

// A mid-block or avenue building without signs: windows, cornice, shops on the avenue side and a plain base with doors on the street.
void Kit::oldBlock(const Poly &p, const WLot &l, int seed, float ave, bool nr) {
  wMass(p, 0, l.h, wStyle(l.st, l.col), seed, nr, WM_CORNICE | (l.h > 50 ? WM_PIERS : 0), 0xb8a888, {ave, 0, 0});
  wRoof(p, l.h, seed, nr, l.h < 64);
  Rng r(seed);
  bool shops = false;
  for (auto &w : wWalls(p)) {
    bool av = fabsf(w.n.x) > .9f;
    if (av && w.n.x * ave > 0 && ave != 0) {
      wShops(w, 0, w.w, seed, nr);
      wBelt(w, 4.3f, .4f, .3f, S(0xa89a80, M_STONE, .8f, 0, 1));
      shops = true;
    }
    if (av) continue;
    MB m = wAt(w);
    m.st = S(0x9a8c74, M_STONE, .8f, 0, .7f);
    m.quad({0, 0, .05f}, {w.w, 0, .05f}, {w.w, 4.1f, .05f}, {0, 4.1f, .05f});
    if (nr) {
      m.bbox({-.06f, 4.1f, 0}, {w.w + .06f, 4.5f, .26f}, 16);
      int n = std::max(2, (int)(w.w / 6));
      for (int i = 0; i < n; i++) {
        float x = (i + .5f) * w.w / n;
        int k = r.i(4);
        if (k == 0)
          rollGate(m, x - 1.7f, 0, 3.4f, 3.3f, twGate, r.i(8));
        else if (k == 1) {
          m.st = S(0x5a3a1c, M_WOOD, .6f);
          m.bbox({x - .75f, 0, .05f}, {x + .75f, 2.5f, .1f}, 16);
          m.st = S(0x2a5a3a, M_CLOTH, .9f);
          m.quad({x - 1.2f, 2.7f, 2.4f}, {x + 1.2f, 2.7f, 2.4f}, {x + 1.2f, 3.5f, .06f}, {x - 1.2f, 3.5f, .06f});
          m.quad({x - 1.2f, 2.4f, 2.4f}, {x + 1.2f, 2.4f, 2.4f}, {x + 1.2f, 2.7f, 2.4f}, {x - 1.2f, 2.7f, 2.4f});
        } else if (k == 2)
          steelDoor(m, x - .5f, 0);
        else
          barWindow(m, x - 1.1f, 1.1f, 2.2f, 1.9f, seed + i);
      }
    }
  }
  if (l.h < 90 && seed & 1) {
    WWall w = wFace(p, {ave * 1.2f, seed & 2 ? 1.f : -1.f});
    float W = std::min(w.w - 2, 16.f), H = W * .5f;
    w.o += w.n * -2.4f;
    if (W > 9) {
      MB m = wAt(w);
      m.st = S(0x3a3632, M_METAL, .6f, 0, .1f);
      int n = nr ? 5 : 2;
      for (int i = 0; i < n; i++) {
        float x = (w.w - W) * .5f + W * i / (n - 1);
        m.bbox({x - .12f, l.h, -.12f}, {x + .12f, l.h + 2.4f + H, .1f}, 8);
        if (nr) wBeam(m, {x, l.h, -4}, {x, l.h + H * .8f, 0}, .08f, .08f);
      }
      wBoard(w, (w.w - W) * .5f, l.h + 2.4f, W, H, twWide[seed & 15], .09f, nr, .5f, seed % 5 == 1 ? seed : -1);
    }
  }
  if (!shops && nr)
    for (auto &w : wWalls(p))
      if (fabsf(w.n.z) > .9f && w.w > 12 && r.chance(.5f)) wBlade(w, w.w * .8f, 6, std::min(13.f, l.h - 10), 1.7f, twBlade[4 + (seed & 1)], nr, 0x202024);
}

// Granite ledges, planters and a bar on the paving in front of a slab.
void Kit::wPlaza(float x0, float x1, float z0, float z1, int seed) {
  padPoly(wRect(x0, x1, z0, z1), CURB + .012f, S(0x8a8680, M_PAVER, .85f), Finish(), 0);
  Finish gr = S(0x55504c, M_STONE, .5f, 0, 1), cap = S(0x6a6560, M_STONE, .35f, 0, 1);
  float L = z1 - z0;
  Rng r(seed);
  bool wide = x1 - x0 > 9;
  for (int i = 0; i < 3; i++) {
    float z = z0 + L * (.12f + i * .3f);
    if (i == 1) {
      ledge({x0 + 2, CURB, z}, {x0 + 3.2f, CURB + .45f, z + 9}, gr, SF_CONCRETE, "Plaza Ledge", cap, false);
      if (wide) {
        slab({x1 - 5.5f, CURB, z + 1}, {x1 - 2.5f, CURB + .2f, z + 8}, S(0xa39c92, M_STONE, .7f, 0, 1), SF_CONCRETE);
        for (float x : {x1 - 5.5f, x1 - 2.5f}) rail({{x, CURB + .2f, z + 1}, {x, CURB + .2f, z + 8}}, SF_CONCRETE, "Manual Pad");
      }
    } else {
      planter({x0 + 1.6f, CURB, z}, {x0 + 3.6f, CURB + .55f, z + 7}, "Planter Ledge", seed + i);
      tree(x0 + 2.6f, z + 2, 6, 0xc8941e, seed + i, false);
      if (wide) pipeRail({x1 - 3, CURB + .42f, z + .5f}, {x1 - 3, CURB + .42f, z + 6.5f}, .034f, S(0xb8bcc0, M_METAL, .3f, 0, .9f), "Plaza Bar", 3);
    }
  }
  bench(x0 + 1.2f, z0 + L * .36f, -PI / 2);
}

void Kit::timesLot(const Block &b, const Poly &in, const WLot &l, int seed, float ave, float sq, bool nr) {
  float D = b.z1 - b.z0 - 2 * WALK_ST, za = b.z0 + WALK_ST;
  Poly p = wCut(in, l.x0, l.x1, za + D * l.f0, za + D * l.f1);
  if (p.size() < 3) return;
  if (l.k == WL_THEATER_N || l.k == WL_THEATER_S) {
    theatre(p, l.k == WL_THEATER_S ? 1 : -1, l.h, seed, seed, l.col, nr);
    return;
  }
  if (l.k == WL_OLD) {
    oldBlock(p, l, seed, l.x0 < 300 || l.x1 > 600 ? ave : 0, nr);
    return;
  }
  if (l.k == WL_OFFICE) {  // avenue slab on a plaza
    Finish f = wStyle(l.st, l.col);
    wMass(p, 5.6f, l.h, f, seed, nr, WM_PIERS);
    Poly q = wIn(p, 2.2f);
    for (auto &w : wWalls(q)) {
      wGlass(w, 0, w.w, seed & 7, nr, 5.6f, 0x3a3e42, true);
    }
    if (nr) {
      solidPoly(q, 0, CURB + 5.7f, SF_CONCRETE);
      padPoly(p, CURB + 5.6f, S(0xd8d4c8, M_PLAIN, .8f, .04f), Finish(), 0);
      MB m = mb();
      for (auto &w : wWalls(p)) {
        int n = std::max(2, (int)(w.w / 6.4f));
        for (int i = 0; i < n; i++) {
          vec3 c = wPt(w, w.w * i / n + .4f, 0, -.4f);
          m.st = S(0x8a8c8e, M_METAL, .35f, 0, .6f);
          m.bbox({c.x - .35f, CURB, c.z - .35f}, {c.x + .35f, CURB + 5.6f, c.z + .35f});
          solidBox({c.x - .35f, 0, c.z - .35f}, {c.x + .35f, CURB + 5.6f, c.z + .35f}, SF_METAL);
        }
      }
      if (l.x1 < 600) wPlaza(l.x1 + .3f, 602.8f, za + 1, za + D - 1, seed);
    }
    wRoof(p, l.h, seed, nr);
    return;
  }
  // everything below looks onto the square: a podium wrapped in signs with a tower behind it
  Finish body = wStyle(l.st, l.col), base = l.st >= 10 ? S(0x4a4e52, M_STONE, .6f, 0, 1) : body;
  WWall f = wFace(p, {sq, 0}), nw = wFace(p, {0, -1}), sw = wFace(p, {0, 1});
  bool e = sq > 0;
  float gx = std::min(26.f, nw.w * .5f), top = l.ph;
  auto corner = [&](float y0, float y1, float len, int s) {
    wSigns(nw, e ? 0 : nw.w - len, e ? len : nw.w, y0, y1, s + 1, nr);
    wSigns(sw, e ? sw.w - len : 0, e ? sw.w : len, y0, y1, s + 2, nr);
  };                      // signs carry on around both corners
  if (l.k == WL_CLOCK) {  // the old theatre tower: a stepped pyramid with four clocks and a glass globe
    Finish st = S(0xb8a888, M_FACADE, .9f, 0, 1 / 8.f);
    vec2 c{402.5f, (b.z0 + b.z1) * .5f};
    wMass(p, 0, 44, st, seed, nr, WM_CORNICE | WM_PIERS, 0xb0a894, f.n);
    float hw[] = {21, 17.5f, 14, 10.5f, 7.5f, 5}, y[] = {44, 60, 72, 82, 91, 99, 106};
    for (int i = 0; i < 6; i++)
      wMass(wRect(c.x - hw[i], c.x + hw[i], c.y - hw[i], c.y + hw[i]), y[i], y[i + 1], st, seed + i, nr, WM_NOSOLID | (i < 5 ? WM_CORNICE : 0));
    MB m = mb();
    for (vec2 d : {vec2{1, 0}, vec2{-1, 0}, vec2{0, 1}, vec2{0, -1}}) {
      vec3 n{d.x, 0, d.y}, r = cross(vec3{0, 1, 0}, n), o = vec3{c.x, CURB + 91.6f, c.y} + n * 7.8f;
      decal(m, o - r * 3.3f, r * 6.6f, {0, 6.6f, 0}, twClock, .12f);
    }
    m.st = S(0xb09a60, M_METAL, .4f, 0, .7f);
    m.cyl({c.x, CURB + 106, c.y}, {c.x, CURB + 110, c.y}, 3.4f, 1.2f, 12);
    m.st = S(0xf5d8a0, M_GLOW, .3f, .14f);
    m.ball({c.x, CURB + 113, c.y}, {3, 3, 3}, 16, 10);
    m.st = S(0xb09a60, M_METAL, .4f, 0, .7f);
    if (nr)
      for (int i = 0; i < 6; i++) {
        std::vector<vec3> g;
        for (int k = 0; k <= 12; k++) {
          float a = PI * k / 12 - PI / 2, t = PI * i / 6;
          g.push_back({c.x + cosf(a) * cosf(t) * 3.05f, CURB + 113 + sinf(a) * 3.05f, c.y + cosf(a) * sinf(t) * 3.05f});
        }
        for (int k = 0; k < 12; k++)
          for (float s : {-1.f, 1.f})
            m.cyl({c.x + (g[k].x - c.x) * s, g[k].y, c.y + (g[k].z - c.y) * s}, {c.x + (g[k + 1].x - c.x) * s, g[k + 1].y, c.y + (g[k + 1].z - c.y) * s},
                  .07f, .07f, 4, false);
      }
    m.cyl({c.x, CURB + 116, c.y}, {c.x, CURB + 122, c.y}, .12f, .05f, 6);
    wShops(f, 0, f.w, seed, nr);
    wMarquee(f, f.w * .5f, 16, 14, nr);
    wSigns(f, 0, f.w, 7.5f, 30, seed, nr, 18);
    corner(7.5f, 26, 17, seed);
    for (const WWall *w : {&nw, &sw}) wGlass(*w, 0, w->w, seed & 7, nr);
    return;
  }
  wMass(p, 0, top, base, seed, nr, 0, 0xb0a894, seed & 1 ? f.n : vec3{0, 0, 0});
  Poly q = wIn(p, l.in);
  wMass(q, top, l.h, body, seed + 1, nr, WM_PIERS);
  wRoof(q, l.h, seed, nr);
  if (nr)
    for (auto &w : wWalls(p))
      if (fabsf(w.n.z) > .9f) wPiers(w, 4.3f, top, 6, .3f, .18f, S(0x3a3e42, M_METAL, .5f, 0, .5f));
  for (WWall w : {nw, sw}) {
    wGlass(w, 0, w.w, seed & 7, nr);
    w.o += w.n * .06f;
    bool l0 = e == (w.n.z < 0);
    wSkin(w, 5, top - 1, wStyle(5, 0x8a8c8e), seed + 3, l0 ? gx : 0, l0 ? w.w : w.w - gx);
  }
  if (seed & 1)
    wShops(f, 0, f.w, seed, nr);
  else
    wGlass(f, .3f, f.w - .3f, seed & 7, nr);
  if (l.k == WL_HOTEL) {  // one screen across the whole front, glass lifts running up the slab
    wBoard(f, 2, 7, f.w - 4, 17, twWide[0], .1f, nr, 1.2f, 3);
    wSigns(f, 1, f.w - 1, 25, top + 3, seed, nr, 18);
    corner(7, top, 22, seed);
    WWall t = wFace(q, {sq, 0});
    MB m = wAt(t);
    m.st = S(0x3a5a6a, M_CURTAIN, .1f, 0, 0);
    m.bbox({t.w * .5f - 4, top, 0}, {t.w * .5f + 4, l.h + 6, 2.4f}, 20);
    m.st = S(0xffe8c0, M_GLOW, .4f, .18f);
    for (int i = 0; i < 4; i++) m.bbox({t.w * .5f - 3.4f + i * 1.8f, top + 14 + i * 23.f, 2.4f}, {t.w * .5f - 2 + i * 1.8f, top + 17 + i * 23.f, 2.6f}, 16);
    wName(t, t.w * .5f, l.h - 12, 7, twName[7], .1f, 2.7f);
    wMarquee(f, f.w * .5f, 18, 3, nr);
    return;
  }
  if (l.k == WL_FINS) {
    MB m = mb();
    m.st = S(0xb8b4a8, M_STONE, .7f, 0, 1);
    for (auto &w : wWalls(q)) {
      MB g = wAt(w);
      g.st = m.st;
      for (float x : {0.f, w.w}) {
        float s = x > 0 ? -1.f : 1.f;
        g.bbox({std::min(x, x + s * 2.2f), top, 0}, {std::max(x, x + s * 2.2f), l.h, .7f}, 16);
        uint32_t v = g.vert({x, l.h, .7f}, {0, 0, 1}, {0, 0});
        g.vert({x + s * 7, l.h, .7f}, {0, 0, 1}, {7, 0});
        g.vert({x, l.h + 17, .7f}, {0, 0, 1}, {0, 17});
        if (s > 0)
          g.tri(v, v + 1, v + 2);
        else
          g.tri(v + 1, v, v + 2);
      }
    }
  }                        // four crown fins
  if (l.k == WL_CORNER) {  // the round video drum at Broadway and 43rd
    vec2 c{p[0].x, p[0].y};
    for (vec2 v : p)
      if (v.y < c.y + .1f && v.x < c.x) c = v;
    vec3 o{c.x + 5.5f, CURB, c.y + 4.5f};
    float R0 = 7.2f;
    if (nr) solid(SOL_CYL, o, {R0, 0, R0}, 0, 0, CURB + top + 6, CURB + top + 6, SF_CONCRETE);
    MB m = mb();
    m.st = S(0x2a2e32, M_METAL, .5f, 0, .3f);
    m.cyl({o.x, CURB, o.z}, {o.x, CURB + top + 6, o.z}, R0, R0, 28);
    m.st = wVideo(7, .34f);
    float a0 = PI * .62f, a1 = PI * 1.78f;
    patch(m, 26, 1, [&](float u, float v) {
      float a = lerp(a0, a1, u);
      return vec3{o.x + cosf(a) * (R0 + .15f), CURB + lerp(8, top + 5, v), o.z + sinf(a) * (R0 + .15f)};
    });
    m.st = S(0x40c0ff, M_GLOW, .4f, .15f);
    for (float y : {7.6f, top + 5.2f})
      patch(m, 26, 1, [&](float u, float v) {
        float a = lerp(a0, a1, u);
        return vec3{o.x + cosf(a) * (R0 + .2f), CURB + y + v * .3f, o.z + sinf(a) * (R0 + .2f)};
      });
    if (nr) wLamp(o + vec3{-11, 9, -9}, {.5f, .9f, 1.6f}, 26);
    wSigns(f, 6, f.w - 8, 7, top + 4, seed, nr);
    wSigns(sw, 0, 40, 6.5f, top, seed + 2, nr);
    wSigns(nw, nw.w - 40, nw.w - 13, 6.5f, top, seed + 1, nr);
    m.st = S(0xb0b4b8, M_METAL, .4f, 0, .7f);
    vec2 g{0, 0};
    for (vec2 v : q) g = g + v * (1.f / q.size());
    m.cyl({g.x, CURB + l.h, g.y}, {g.x, CURB + l.h + 62, g.y}, 1.1f, .2f, 8);
    for (int i = 0; i < 4; i++) m.cyl({g.x, CURB + l.h + 12 + i * 11.f, g.y}, {g.x, CURB + l.h + 13 + i * 11.f, g.y}, 1.7f - i * .3f, 1.7f - i * .3f, 8);
    m.st = S(0xff3020, M_GLOW, .4f, .3f);
    m.ball({g.x, CURB + l.h + 62.4f, g.y}, {.5f, .5f, .5f}, 8, 6);
    return;
  }
  int fk = 0;
  for (auto &w : wWalls(p))
    if (w.n.x * sq > .5f) {
      wSigns(w, 0, w.w, 6.6f, top + 5, seed + 40 * fk, nr, 16);
      if (w.w > 4 && w.w != f.w) wGlass(w, 0, w.w, (seed + (fk ? 2 : 4)) & 7, nr);
      fk++;
    }
  corner(6.6f, top, gx, seed);
  {
    static const unsigned nc[] = {0x30c0ff, 0xff3a90, 0xffb030, 0x60ff90};
    for (auto &w : wWalls(p))
      if (w.n.x * sq > .5f) {
        MB m = wAt(w);
        m.st = S(nc[(b.n + b.i) & 3], M_GLOW, .4f, .12f);
        for (float y : {4.55f, top + 5.4f}) m.bbox({0, y, 1.36f}, {w.w, y + .16f, 1.5f}, 16);
      }
  }
  if (nr)
    for (int i = 0; i < 4; i++) {
      static const vec3 lc[] = {{2.7f, 2.0f, 1.7f}, {1.2f, 1.8f, 3.0f}, {2.8f, 1.2f, 1.9f}, {2.7f, 2.3f, 1.2f}};
      wLamp(wPt(f, f.w * (.12f + .25f * i), 9.5f, 13), lc[(i + b.n) & 3], 34);
    }
  if (b.i == A7 && b.n == 44)
    for (auto &w : wWalls(p)) {
      MB z = wAt(w);
      z.st = S(0x0a0806, M_METAL, .5f, 0, .1f);
      z.bbox({-.5f, 4.7f, 0}, {w.w + .5f, 6.6f, .5f}, 16);
    }  // carries the second headline band
  if (b.n == (b.i == A8 ? 46 : 43)) wBoard(f, f.w * .5f - 9, 4.8f, 18, 2.3f, twName[8], .16f, nr, 1.9f);
  if (b.i == A7 && b.n == 45) {  // a giant paper cup of noodles steaming over the avenue
    vec3 c = wPt(f, f.w * .5f, top + 6.2f, -1.5f);
    MB m = mb();
    m.st = S(0x3a3e42, M_METAL, .5f);
    m.bbox({c.x - 4, CURB + top, c.z - 4}, {c.x + 4, c.y, c.z + 4}, 4);
    m.st = S(0xffffff, M_SIGN, .5f, .07f, 0);
    vec4 u = twCup;
    patch(
        m, 28, 1,
        [&](float a, float v) {
          float t = -a * TAU, R1 = lerp(3.3f, 4.5f, v);
          return vec3{c.x + cosf(t) * R1, c.y + v * 9, c.z + sinf(t) * R1};
        },
        u);
    m.st = S(0xf4e8d0, M_PLAIN, .6f, .03f);
    m.cyl({c.x, c.y + 8.9f, c.z}, {c.x, c.y + 9.3f, c.z}, 4.7f, 4.7f, 28);
    m.st = S(0xe0a850, M_PLAIN, .6f, .05f);
    m.cyl({c.x, c.y + 9.3f, c.z}, {c.x, c.y + 9.4f, c.z}, 4.1f, 4.1f, 24);
    if (nr)
      for (float x : {-1.6f, 1.6f}) emit.push_back({2, {c.x + x, c.y + 9.5f, c.z}});
  }
}

// The narrow tower between 7th Avenue and Broadway, its outline on the ground.
Poly Kit::tickerPoly() {
  for (auto &b : gMap.block)
    if (b.i == A7 && b.n == 42) return wCut(wLine(b.pad[0]), 458.5f, 520, 326, 380);
  return {};
}

void Kit::tickerTower(bool nr) {
  const float H = 108;
  Poly p = tickerPoly();
  Finish wall = S(0xcac8c0, M_STONE, .6f, 0, 1);
  wMass(p, 0, H, wall, 3, nr, WM_PLAINTOP);
  WWall n = wFace(p, {0, -1}), e = wFace(p, {1, 0}), s = wFace(p, {0, 1}), w = wFace(p, {-1, 0});
  MB m = wAt(n);
  float W = n.w;
  Finish rib = S(0x9aa0a4, M_METAL, .4f, 0, .7f);
  for (auto &q : wWalls(p)) {
    wGlass(q, .3f, q.w - .3f, (int)(q.w) & 7, nr, 5.6f, 0x9a9ea0);
    MB z = wAt(q);
    z.st = S(0x0a0806, M_METAL, .5f, 0, .1f);
    z.bbox({-.5f, 9.6f, 0}, {q.w + .5f, 12.2f, .5f}, 16);
    z.st = S(0xffc060, M_GLOW, .4f, .10f);
    for (float y : {9.45f, 12.2f}) z.bbox({-.55f, y, 0}, {q.w + .55f, y + .15f, .56f}, 16);
    if (!nr) {
      float L = 1.7f * 2040 / 44, t = std::min(1.f, q.w / L);
      vec4 u = twTick[0];
      u.z = lerp(u.x, u.z, t);
      decal(z, {0, 10, .52f}, {q.w, 0, 0}, {0, 1.7f, 0}, u, .3f);
    }
  }  // the running headlines: drawn live over the band when close (westLive), a still strip from afar
  float y = 14;
  int ch[] = {0, 5, 9, 12};
  float hh[] = {15, 13, 12.5f, 11.5f};
  for (int i = 0; i < 4; i++) {
    wBoard(n, .6f, y, W - 1.2f, hh[i], twWide[0], 0, nr, 1.f, ch[i]);
    y += hh[i] + .6f;
    if (i < 3) {
      wBoard(n, .6f, y, W - 1.2f, i == 1 ? 9 : 7, twWide[i == 0 ? 0 : i == 1 ? 6 : 10], .09f, nr, .8f);
      y += (i == 1 ? 9 : 7) + .6f;
    }
  }  // the stack on the prow
  for (const WWall *q : {&e, &w}) {
    wSigns(*q, 1, q->w - 1, 14, 58, 41 + (q == &w), nr, 14);
    wBoard(*q, q->w * .25f, 62, q->w * .5f, q->w * .5f, twTall[4 + (q == &w)], .08f, nr);
  }
  wSigns(s, 1, s.w - 1, 14, 50, 44, nr);
  if (nr)
    for (auto &q : wWalls(p)) wPiers(q, 12.4f, H, 5.5f, .22f, .25f, rib);
  for (auto &q : wWalls(p)) wBelt(q, H - 1, 2, .5f, S(0xe0dcd0, M_STONE, .6f, 0, 1));
  // roof: the year in lights, the pole and the ball waiting for midnight
  decal(m, {W * .5f - 9, H + 1.2f, -.6f}, {18, 0, 0}, {0, 7.2f, 0}, twYear, .22f);
  vec2 c{0, 0};
  for (vec2 v : p) c = c + v * (1.f / p.size());
  float zc = c.y - 8, Y = CURB + H;
  MB r = mb();
  r.st = S(0x6a6e70, M_METAL, .5f, 0, .5f);
  r.bbox({c.x - 6, Y, zc - 5}, {c.x + 6, Y + 5, zc + 6}, 4);
  r.st = S(0xd8dade, M_METAL, .3f, 0, .8f);
  r.cyl({c.x, Y + 5, zc}, {c.x, Y + 32, zc}, .34f, .16f, 10);
  if (nr)
    for (int i = 0; i < 4; i++) {
      float a = PI / 4 + i * PI / 2;
      vec3 o{c.x + cosf(a) * 4.6f, Y + 5, zc + sinf(a) * 4.6f};
      r.cyl(o, {c.x, Y + 22, zc}, .05f, .05f, 5, false);
    }
  r.st = S(0xfff4dc, M_GLOW, .25f, .22f);
  vec3 bc{c.x, Y + 28.5f, zc};
  r.ball(bc, {1.7f, 1.7f, 1.7f}, 14, 9);
  if (nr) {
    r.st = S(0xc8d8f0, M_METAL, .08f, .10f, 1);
    Rng g(9);
    for (int i = 0; i < 90; i++) {
      vec3 d = g.dir(), u = norm(cross(d, vec3{.2f, 1, .1f})), v = cross(d, u);
      vec3 o = bc + d * 1.78f;
      r.quad(o - u * .22f, o - v * .22f, o + u * .22f, o + v * .22f);
    }
  }
  if (nr) {
    for (float x : {-9.f, 0.f, 9.f}) wLamp(wPt(n, W * .5f + x, 8, 9), {1.5f, 1.3f, 1.35f}, 30);
    wLamp(wPt(e, e.w * .4f, 9, 8), {1.3f, .9f, .6f}, 28);
    wLamp(wPt(w, w.w * .5f, 9, 8), {.8f, 1, 1.5f}, 28);
  }
}

void Kit::timesIsland(const Poly &pad, int n, bool nr) {
  if (fabsf(polyArea(pad)) < 100) return;
  Poly in = wIn(pad, 1.3f);
  padPoly(in, CURB + .012f, S(0x86807a, M_PAVER, .85f), Finish(), 0);
  MB m = mb();
  Finish gr = S(0x55504c, M_STONE, .5f, 0, 1), cap = S(0x6a6560, M_STONE, .35f, 0, 1), pipe = S(0xe8eaec, M_METAL, .35f, 0, .3f);
  if (n == 43) {  // the half-price ticket booth: a white cabin inside a frame of pipes hung with banners
    float x0 = 453, x1 = 466, z0 = 262, z1 = 271, T = CURB + 8.4f;
    m.st = S(0xe4e2dc, M_CARPAINT, .4f);
    m.bbox({x0 + 1.5f, CURB, z0 + 2}, {x1 - 1.5f, CURB + 3.1f, z1 - 2}, 4);
    m.st = S(0x26282c, M_METAL, .5f);
    m.bbox({x0 + 1.2f, CURB + 3.1f, z0 + 1.6f}, {x1 - 1.2f, CURB + 3.3f, z1 - 1.6f});
    vec4 tk = twName[6], a4 = twWide[5];
    for (float s : {-1.f, 1.f}) {
      float z = s > 0 ? z1 : z0;
      vec3 r{s, 0, 0};
      decal(m, {s > 0 ? x0 : x1, T - 2.6f, z + s * .12f}, r * (x1 - x0), {0, 2.4f, 0}, tk, .10f);
      decal(m, {(x0 + x1) * .5f - s * 6, T - 5, z + s * .1f}, r * 3.8f, {0, 1.9f, 0}, a4, .05f);
      decal(m, {(x0 + x1) * .5f + s * 2.2f, T - 5, z + s * .1f}, r * 3.8f, {0, 1.9f, 0}, twWide[10], .05f);
    }
    for (float s : {-1.f, 1.f}) {
      float x = s > 0 ? x1 : x0;
      decal(m, {x + s * .1f, T - 6.4f, s > 0 ? z1 - 2.6f : z0 + 2.6f}, {0, 0, -s * 3.8f}, {0, 6.2f, 0}, twTall[s > 0 ? 4 : 6], .06f);
    }
    if (!nr) return;
    m.st = pipe;
    for (float x = x0; x <= x1 + .1f; x += (x1 - x0) / 4)
      for (float z : {z0, z1}) m.cyl({x, CURB, z}, {x, T, z}, .07f, .07f, 7, false);
    for (float y : {CURB + 3.6f, T - 2.7f, T}) {
      for (float z : {z0, z1}) m.cyl({x0, y, z}, {x1, y, z}, .06f, .06f, 6, false);
      for (float x : {x0, x1}) m.cyl({x, y, z0}, {x, y, z1}, .06f, .06f, 6, false);
    }
    for (int i = 0; i < 4; i++)
      for (float z : {z0, z1}) {
        float a = lerp(x0, x1, i / 4.f), b = lerp(x0, x1, (i + 1) / 4.f);
        m.cyl({a, CURB + (i & 1 ? 3.6f : .1f), z}, {b, CURB + (i & 1 ? .1f : 3.6f), z}, .045f, .045f, 5, false);
      }
    for (float x = x0; x <= x1 + .1f; x += (x1 - x0) / 4) m.cyl({x, T, z0}, {x, T, z1}, .05f, .05f, 5, false);
    solidBox({x0 + 1.4f, 0, z0 + 1.9f}, {x1 - 1.4f, CURB + 3.3f, z1 - 1.9f}, SF_METAL);
    for (float x : {x0, x1})
      for (float z : {z0, z1}) solid(SOL_CYL, {x, 0, z}, {.12f, 0, .12f}, 0, 0, T, T, SF_METAL, true);
    for (int i = 0; i < 6; i++) {
      float x = x0 + 2.3f + i * 1.7f;
      m.st = S(0xffe8b8, M_GLOW, .4f, .07f);
      m.bbox({x, CURB + 1.15f, z0 + 1.96f}, {x + 1.1f, CURB + 2.1f, z0 + 1.99f});
      m.st = S(0xb0b4b8, M_METAL, .3f, 0, .9f);
      m.bbox({x - .1f, CURB + 1.02f, z0 + 1.6f}, {x + 1.2f, CURB + 1.08f, z0 + 2.02f});
      m.st = S(0xd8101c, M_PLAIN, .5f);
      m.bbox({x - .05f, CURB + 2.2f, z0 + 1.93f}, {x + 1.15f, CURB + 2.6f, z0 + 2});
    }
    for (int i = 0; i < 3; i++)
      pipeRail({454.5f, CURB + .85f, 252.6f + i * 2.4f}, {463.5f, CURB + .85f, 252.6f + i * 2.4f}, .035f, S(0xc8ccd0, M_METAL, .25f, 0, .95f),
               "Ticket Line Rail", 2.2f);
    for (vec3 q : {vec3{459, 6, 259}, vec3{459, 5, 274}}) wLamp(q, {1.6f, 1.25f, 1}, 15);
    ledge({452, CURB, 238}, {453.1f, CURB + .45f, 249}, gr, SF_CONCRETE, "Square Ledge", cap);
    ledge({457, CURB, 239.5f}, {464, CURB + .4f, 240.7f}, gr, SF_CONCRETE, "Square Ledge", cap, false);
    wSteps({462, CURB, 276.4f}, PI / 2, 3, .16f, .42f, 7, S(0xa49a8c, M_STONE, .7f, 0, 1));
    slab({455, CURB, 277.66f}, {469, CURB + .48f, 288}, S(0x9a9288, M_STONE, .7f, 0, 1), SF_CONCRETE);
    for (float x : {455.f, 469.f}) rail({{x, CURB + .485f, 277.7f}, {x, CURB + .485f, 288}}, SF_CONCRETE, "Square Stage");
    rail({{455, CURB + .485f, 288}, {469, CURB + .485f, 288}}, SF_CONCRETE, "Square Stage");
    ledge({459, CURB + .48f, 281}, {465, CURB + .9f, 282}, gr, SF_CONCRETE, "Stage Ledge", cap);
    planter({452, CURB, 278}, {453.6f, CURB + .5f, 287}, "Planter Ledge", 8);
    wFlag({462, CURB + .9f, 285.6f}, 13, 2);
    slab({461, CURB + .48f, 284.6f}, {463, CURB + .95f, 286.6f}, gr, SF_CONCRETE);
    bench(456.5f, 291.5f, 0);
    bench(466, 291.5f, 0);
    prop(PR_HOTDOG, {473.5f, CURB, 293}, PI / 2);
    prop(PR_NEWSBOX, {451, CURB, 293}, PI);
    prop(PR_PHONE, {451, CURB, 274}, PI);
  } else if (n == 44) {  // the Showman in bronze, ledges round his feet
    vec3 c{457, CURB, 207};
    Finish bz = S(0x7a6844, M_METAL, .5f, .012f, .35f);
    m.st = gr;
    m.bbox({c.x - 2.4f, CURB, c.z - 2.4f}, {c.x + 2.4f, CURB + .45f, c.z + 2.4f}, 4);
    m.st = S(0x8a7a70, M_STONE, .5f, 0, 1);
    m.bbox({c.x - 1.1f, CURB + .45f, c.z - 1.1f}, {c.x + 1.1f, CURB + 3, c.z + 1.1f}, 4);
    m.bbox({c.x - 1.3f, CURB + 3, c.z - 1.3f}, {c.x + 1.3f, CURB + 3.25f, c.z + 1.3f});
    if (!nr) return;
    wFigure(m, {c.x, CURB + 3.25f, c.z}, -PI / 2, 3.2f, bz, 1);
    m.cyl({c.x, CURB + 6.4f, c.z}, {c.x, CURB + 6.46f, c.z}, .36f, .36f, 14);
    m.cyl({c.x, CURB + 6.4f, c.z}, {c.x, CURB + 6.9f, c.z}, .22f, .24f, 12);
    m.st = S(0xe8d8a8, M_METAL, .4f, 0, .8f);
    m.bbox({c.x - .7f, CURB + 1.4f, c.z - 1.13f}, {c.x + .7f, CURB + 2.1f, c.z - 1.1f});
    solidBox({c.x - 2.4f, 0, c.z - 2.4f}, {c.x + 2.4f, CURB + .45f, c.z + 2.4f}, SF_CONCRETE);
    solidBox({c.x - 1.2f, 0, c.z - 1.2f}, {c.x + 1.2f, CURB + 3.2f, c.z + 1.2f}, SF_CONCRETE);
    std::vector<vec3> r;
    for (vec2 q : {vec2{-1, -1}, vec2{1, -1}, vec2{1, 1}, vec2{-1, 1}}) r.push_back({c.x + q.x * 2.4f, CURB + .455f, c.z + q.y * 2.4f});
    rail(r, SF_CONCRETE, "Showman Ledge", true);
    subway(451, 456.4f, 181, 183.2f);
    ledge({451.5f, CURB, 190}, {452.5f, CURB + .45f, 200}, gr, SF_CONCRETE, "Island Ledge", cap);
    pipeRail({456.5f, CURB + .4f, 192}, {456.5f, CURB + .4f, 199}, .034f, S(0xf2c21a, M_METAL, .35f), "Island Bar", 3, true);
    bench(456, 216, 0);
    bench(460, 188, PI / 2);
    prop(PR_NEWSBOX, {450, CURB, 219}, PI);
    wLamp({457, 5.6f, 201.5f}, {2.6f, 2.1f, 1.5f}, 13);
  }
}

void Kit::timesBlock(const Block &b, bool nr) {
  wStreet(b, nr);
  bool west = b.i == A8;
  float ave = west ? -1 : 1, sq = -ave;
  int k = 0;
  for (auto &pad : b.pad) {
    vec2 c{0, 0};
    for (vec2 v : pad) c = c + v * (1.f / pad.size());
    if (!west && c.x < bwayX(c.y)) {
      if (b.n == 42)
        tickerTower(nr);
      else
        timesIsland(pad, b.n, nr);
      continue;
    }
    Poly in = wLine(pad);
    if (in.size() < 3 || fabsf(polyArea(in)) < 200) continue;
    for (auto &l : timesLots(b.i, b.n)) timesLot(b, in, l, b.n * 9 + b.i * 5 + k++, ave, sq, nr);
  }
  if (nr && !west && b.n == 42) {
    planter({460, CURB, 318}, {468, CURB + .5f, 319.6f}, "Planter Ledge", 5);
    ledge({471, CURB, 318.2f}, {479, CURB + .45f, 319.4f}, S(0x55504c, M_STONE, .5f, 0, 1), SF_CONCRETE, "Tower Ledge", S(0x6a6560, M_STONE, .35f, 0, 1));
  }
  if (nr)
    for (float x : {b.x0 + 30, b.x0 + 104}) manhole(x, b.z1 + 2.6f, (b.n & 1) != 0);
}

// What moves or changes with the hour, drawn each frame on the main thread: the headline bands, and the floodlit top of the Empire State after dark.
void Kit::westLive(MB &b, vec3 eye) {
  static const Poly tower = tickerPoly(), bank = [] {
    for (auto &q : gMap.block)
      if (q.i == A7 && q.n == 44)
        for (auto &p : q.pad)
          if (fabsf(polyArea(p)) > 3000) return wCut(wLine(p), 440, 514, q.z0, q.z1);
    return Poly{};
  }();
  auto band = [&](const Poly &p, float y, float h, float out, vec4 uv, float speed) {
    float L = h * 2040 / 44, s = fmodf(gTime * speed, L);
    for (auto &w : wWalls(p)) {
      MB m = b;
      m.X = mat4();
      vec3 o = w.o + w.n * out + vec3{0, y, 0};
      for (float x = 0; x < w.w - .01f;) {
        float u = fmodf(s + x, L), n = std::min(w.w - x, L - u);
        decal(m, o + w.r * x, w.r * n, {0, h, 0}, {lerp(uv.x, uv.z, u / L), uv.y, lerp(uv.x, uv.z, (u + n) / L), uv.w}, .34f);
        x += n;
      }
      s = fmodf(s + w.w, L);
    }
  };
  if (len(eye - vec3{470, 0, 345}) < 420) band(tower, 10, 1.7f, .54f, twTick[0], 3.2f);
  if (len(eye - vec3{490, 0, 190}) < 320) {
    band(bank, 4.9f, 1.5f, .54f, twTick[1], 2.6f);
  }
  if (gEnv.lamps() && wGlowMesh.n) R.inst(&wGlowMesh, mTrans({WE_X, CURB, WE_Z}));
}
