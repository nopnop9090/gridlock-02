// GRIDLOCK '02 - 34th Street: the Empire State, the store, the arena, the post office

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"

// ---- 34th Street: the store on Herald Square, the arena, the post office, the Empire State; and the bus terminal ----
const std::vector<Kit::WStage> &Kit::empireStages() {
  static const std::vector<WStage> s = {
      {61, 25, 0, 23.8f},         {51, 20.5f, 23.8f, 78.2f}, {44, 20.5f, 78.2f, 91.8f}, {36.5f, 20.5f, 91.8f, 112.2f}, {28.5f, 17.5f, 112.2f, 265.2f},
      {20, 20.5f, 112.2f, 278.8f}};
  return s;
}

// From the 72nd floor up, about the axis. glow: the shell of floodlight that is laid over it after dark, a little larger so it hides the stone.
void Kit::wCrown(MB &m, bool glow) {
  float g = glow ? .9f : 0;
  auto stone = [&](float e) { return glow ? S(0xf4e8cc, M_STONE, .8f, e, 1) : S(0xc6bca6, M_STONE, .85f, 0, 1); };
  auto metal = [&](float e) { return glow ? S(0xf8f0dc, M_METAL, .4f, e, .2f) : S(0xb8bcc0, M_METAL, .35f, 0, .8f); };
  auto tier = [&](float hx, float hz, float y0, float y1, float e) {
    m.st = stone(e);
    m.bbox({-hx - g, y0, -hz - g}, {hx + g, y1, hz + g}, 4);
    m.st = glow ? S(0xffd890, M_GLOW, .5f, .03f) : S(0x3a3e40, M_METAL, .4f, 0, .5f);
    for (int s = 0; s < 4; s++) {
      bool x = s & 1;
      float w = (x ? hz : hx) - 1.2f, o = (x ? hx : hz) + g + .04f, q = s & 2 ? -1.f : 1.f;
      int n = (int)(w * 2 / 2.4f);
      for (int i = 0; i < n; i++) {
        float c = -w + (i + .5f) * 2 * w / n;
        vec3 r = x ? vec3{0, 0, -q * .55f} : vec3{q * .55f, 0, 0}, p = x ? vec3{q * o, 0, c} : vec3{c, 0, q * o};
        m.quad(p - r + vec3{0, y0 + .8f, 0}, p + r + vec3{0, y0 + .8f, 0}, p + r + vec3{0, y1 - 1.6f, 0}, p - r + vec3{0, y1 - 1.6f, 0});
      }
    }
  };
  tier(25, 14.5f, 265.2f, 295.8f, .10f);
  tier(21, 17.5f, 278.8f, 303, .11f);
  tier(19, 11.5f, 295.8f, 317, .14f);
  tier(16, 14, 303, 317, .14f);
  m.st = metal(.12f);
  m.bbox({-20 - g, 317, -15 - g}, {20 + g, 318.6f, 15 + g});
  tier(9, 9, 318.6f, 329, .17f);  // the last of these carries the 86th floor deck
  m.st = metal(.16f);
  m.cyl({0, 329, 0}, {0, 366, 0}, 5.3f + g * .4f, 4.7f + g * .4f, 16, false);
  for (int i = 0; i < 4; i++) {
    float a = PI / 4 + i * PI / 2;
    vec3 d{cosf(a), 0, sinf(a)}, s{-d.z * .8f, 0, d.x * .8f};
    vec3 a0 = d * 9.4f + vec3{0, 329, 0}, a1 = d * 9 + vec3{0, 341, 0}, a2 = d * 6.4f + vec3{0, 353, 0}, b0 = d * 4 + vec3{0, 329, 0},
         b2 = d * 4 + vec3{0, 353, 0};
    for (float q : {-1.f, 1.f}) {
      m.quad(q > 0 ? b0 + s : a0 - s, q > 0 ? a0 + s : b0 - s, q > 0 ? a2 + s : b2 - s, q > 0 ? b2 + s : a2 - s);
    }
    m.quad(a0 + s, a0 - s, a1 - s, a1 + s);
    m.quad(a1 + s, a1 - s, a2 - s, a2 + s);
  }
  m.st = glow ? S(0xfff0c0, M_GLOW, .4f, .10f) : S(0x4a5458, M_WINDOW, .15f);
  for (int i = 0; i < 8; i++) {
    float a = TAU * (i + .5f) / 8;
    vec3 d{cosf(a), 0, sinf(a)}, s{-d.z * .7f, 0, d.x * .7f}, o = d * (5.35f + g * .4f);
    m.quad(o + s + vec3{0, 331, 0}, o - s + vec3{0, 331, 0}, d * (4.85f + g * .4f) - s + vec3{0, 362, 0}, d * (4.85f + g * .4f) + s + vec3{0, 362, 0});
  }
  m.st = metal(.2f);
  lathe(m, {0, 366, 0}, {0, 1, 0},
        {{5.6f + g * .4f, 0}, {5.6f + g * .4f, 2.2f}, {5.6f + g * .4f, 2.2f}, {4.6f, 3}, {4.6f, 6}, {4.6f, 6}, {3.7f, 7.4f}, {2.4f, 11}, {1.7f, 15}}, 16);
  if (glow) {
    m.st = S(0xff3020, M_GLOW, .4f, .5f);
    for (float y : {405.f, 443.4f}) m.ball({0, y, 0}, {.9f, .9f, .9f}, 8, 5);
    return;
  }
  m.st = S(0x9a9ea2, M_METAL, .45f, 0, .6f);
  m.cyl({0, 381, 0}, {0, 405, 0}, 1.35f, 1.1f, 10);
  m.cyl({0, 405, 0}, {0, 427, 0}, .75f, .55f, 8);
  m.cyl({0, 427, 0}, {0, 443, 0}, .28f, .1f, 6);
  for (float y : {386.f, 392.f, 399.f, 410.f, 418.f}) {
    float r = y < 404 ? 2.1f : 1.2f;
    m.cyl({0, y, 0}, {0, y + 1.2f, 0}, r, r, 10);
  }
}

void Kit::empire(const Block &b, bool nr) {
  wStreet(b, nr);
  Poly in = wLine(b.pad[0]);
  Finish wall = wStyle(3, 0xc6bca6), stone = S(0xccc2ac, M_STONE, .85f, 0, 1);
  const float x = WE_X, z = WE_Z;
  int k = 0;
  for (auto &s : empireStages()) {
    Poly p = wRect(x - s.hx, x + s.hx, z - s.hz, z + s.hz);
    wMass(p, s.y0, s.y1, wall, 20 + k, nr, WM_PLAINTOP);
    if (nr) {
      for (auto &w : wWalls(p)) {
        wPiers(w, s.y0 ? s.y0 : 8, s.y1 - 1, 3.2f, .34f, .32f, stone);
        wBelt(w, s.y1 - 1.2f, 2.2f, .36f, stone);
      }
      if (k < 5)
        for (auto &w : wWalls(p)) {
          MB m = wAt(w);
          m.st = S(0xb0b6ba, M_METAL, .3f, 0, .9f);
          int n = (int)(w.w / 3.2f);
          for (int i = 0; i < n; i++) {
            float q = (i + .5f) * w.w / n;
            for (float d : {-.8f, .8f}) m.bbox({q + d - .05f, s.y0 ? s.y0 : 8, 0}, {q + d + .05f, s.y1 - 2, .12f}, 28);
          }
        }
    } else
      for (auto &w : wWalls(p)) wBelt(w, s.y1 - 1.2f, 2.2f, .36f, stone);
    k++;
  }
  {
    MB m = mb();
    m.X = mTrans({x, CURB, z});
    wCrown(m, false);
  }
  if (nr) solidBox({x - 25, 200, z - 14.5f}, {x + 25, CURB + 317, z + 14.5f}, SF_CONCRETE);
  // the base: tall granite entrance on Fifth, shops in chrome and black glass along the rest
  Poly base = wRect(x - 61, x + 61, z - 25, z + 25);
  for (auto &w : wWalls(base)) {
    bool fifth = w.n.x > .9f;
    MB m = wAt(w);
    m.st = S(0x2a2624, M_STONE, .35f, 0, 1);
    m.bbox({-.06f, 0, 0}, {w.w + .06f, .8f, .12f}, 16);
    if (fifth) {
      float c = w.w * .5f;
      wGlass(w, .4f, c - 9, 0, nr, 5, 0x4a4640, true);
      wGlass(w, c + 9, w.w - .4f, 5, nr, 5, 0x4a4640, true);
      m.st = stone;
      for (float q : {-8.2f, 8.2f}) m.bbox({c + q - .8f, 0, 0}, {c + q + .8f, 22, .7f}, 16);
      m.bbox({c - 9, 18, 0}, {c + 9, 23.6f, .55f}, 16);
      m.st = S(0x20262a, M_CURTAIN, .1f, 0, 1 / 8.f);
      m.quadUV({c - 7.4f, 0, .1f}, {c + 7.4f, 0, .1f}, {c + 7.4f, 18, .1f}, {c - 7.4f, 18, .1f}, {64, 0, 64 + 14.4f, 18});
      m.st = S(0xb8bcc0, M_METAL, .25f, 0, .95f);
      for (float q : {-4.4f, -1.5f, 1.5f, 4.4f}) m.bbox({c + q - .16f, 0, .1f}, {c + q + .16f, 18, .34f}, 16);
      wName(w, c, 19.2f, 2.6f, twName[7], .1f, .6f);
      m.st = S(0xffe0a8, M_GLOW, .4f, .12f);
      m.bbox({c - 6.5f, 3.6f, .12f}, {c + 6.5f, 3.9f, .5f}, 16);
      if (nr) wLamp(wPt(w, c, 4, 4), {1.7f, 1.3f, .8f}, 16);
    } else
      wGlass(w, .4f, w.w - .4f, (int)w.o.z & 7, nr, 5, 0x4a4640, true);
    wBelt(w, 5, .5f, .3f, stone);
    if (nr && !fifth && w.w > 60) {
      float c = w.w * .5f;
      m.st = S(0xb8bcc0, M_METAL, .25f, 0, .95f);
      m.bbox({c - 5, 4, 0}, {c + 5, 4.5f, 3.4f}, 16);
      m.st = S(0xffe8c0, M_GLOW, .4f, .10f);
      m.bbox({c - 4.6f, 3.94f, .3f}, {c + 4.6f, 3.99f, 3.1f});
      wLamp(wPt(w, c, 3.4f, 2), {1.4f, 1.1f, .7f}, 12);
    }
  }
  if (nr) {
    wFlag({779.9f, CURB, z - 12}, 14, 1);
    wFlag({779.9f, CURB, z + 12}, 14, 3);
    for (float q : {x - 40, x - 14, x + 14, x + 40})
      for (float s : {-1.f, 1.f}) wLamp({q, 30, z + s * 24}, {1.5f, 1.25f, .85f}, 34);
  }
  WLot l{0, 0, 0, 1, 0, 44, 0, 0, 0x745044, WL_OLD};
  oldBlock(wCut(in, 600, 643, 0, 2000), l, 71, -1, nr);
  l.h = 58;
  l.st = 1;
  l.col = 0xa89a80;
  oldBlock(wCut(in, 643.2f, 656.6f, 0, 2000), l, 72, 0, nr);
}

// ---- the department store that fills a whole block, and the little square in front of it ----
void Kit::herald(const Block &b, bool nr) {
  wStreet(b, nr);
  Poly p = wLine(b.pad[0]);
  float xm = 512;
  Finish brick = wStyle(7, 0x8c6450), lime = wStyle(1, 0xc4bcaa);
  Poly corner = wCut(p, 588, 640, b.z1 - 20, b.z1), front = wCut(p, xm, 640, 0, 2000), back = wCut(p, 400, xm, 0, 2000);
  Poly f1 = wCut(front, 0, 587.6f, 0, 2000), f2 = wCut(front, 587.6f, 640, 0, b.z1 - 20.4f);
  wMass(f1, 0, 51, brick, 31, nr, WM_CORNICE | WM_PIERS, 0xd0c0a0);
  wMass(f2, 0, 51, brick, 32, nr, WM_CORNICE | WM_PIERS, 0xd0c0a0);
  wMass(back, 0, 71.4f, lime, 33, nr, WM_CORNICE | WM_PIERS, 0xd0c0a0);
  wMass(wIn(back, 7), 71.4f, 92, lime, 34, nr, WM_CORNICE, 0xd0c0a0);
  wRoof(wIn(back, 9), 92, 35, nr);
  wRoof(f1, 51, 36, nr, true);
  // the hold-out: a five-storey corner nobody would sell, wrapped in a picture of a shopping bag
  wMass(corner, nr ? 4.3f : 0, 19, S(0x745044, M_BRICK, .9f, 0, .5f), 37, nr, WM_NOSOLID);
  if (nr) solidPoly(corner, 0, CURB + 19, SF_CONCRETE);  // the shops below bring their own fronts and rooms
  for (auto &w : wWalls(corner))
    if (w.n.x > .5f || w.n.z > .5f) {
      wShops(w, 0, w.w, w.n.x > .5f ? 15 : 2, nr, w.n.x > .5f ? 1 : 2);
      wBoard(w, .5f, 5, w.w - 1, 15.5f, twBag, .06f, nr, .4f);
    }
  Finish stone = S(0xc4b490, M_STONE, .8f, 0, .8f);
  int k = 0;
  for (Poly *q : {&f1, &f2, &back})
    for (auto &w : wWalls(*q)) {
      bool inner = fabsf(w.n.x) > .9f && fabsf(w.o.x - xm) < 1;
      if (inner || (fabsf(w.o.x - 587.6f) < .6f && fabsf(w.n.x) > .9f && w.o.z > b.z1 - 21 - w.w)) continue;
      if (w.n.z > .5f && w.o.z < b.z1 - 12) continue;
      MB m = wAt(w);
      m.st = stone;
      m.quad({0, 0, .05f}, {w.w, 0, .05f}, {w.w, 8.4f, .05f}, {0, 8.4f, .05f});
      wBelt(w, 8.4f, .8f, .5f, stone);
      wBelt(w, 15.3f, .4f, .3f, stone);
      int n = std::max(1, (int)roundf(w.w / 7.6f));
      for (int i = 0; i < n; i++) {  // show windows under awnings
        float a = w.w * i / n + .7f, c = w.w * (i + 1) / n - .7f;
        decal(m, {a, .7f, .08f}, {c - a, 0, 0}, {0, 3.1f, 0}, twWin[(i + k) & 3], .09f);
        m.st = S(0x7a1218, M_CLOTH, .9f);
        m.quad({a - .2f, 3.9f, 1.7f}, {c + .2f, 3.9f, 1.7f}, {c + .2f, 5.1f, .06f}, {a - .2f, 5.1f, .06f});
        m.quad({a - .2f, 3.6f, 1.7f}, {c + .2f, 3.6f, 1.7f}, {c + .2f, 3.9f, 1.7f}, {a - .2f, 3.9f, 1.7f});
        if (!nr) continue;
        m.st = S(0x2a2420, M_STONE, .4f, 0, 1);
        m.bbox({a - .7f, 0, 0}, {c + .7f, .6f, .2f}, 16);
        m.st = S(0xb08a40, M_METAL, .3f, 0, .85f);
        for (float q : {a, (a + c) * .5f, c}) m.bbox({q - .05f, .6f, 0}, {q + .05f, 3.85f, .16f}, 16);
        m.bbox({a, 3.8f, 0}, {c, 3.95f, .16f}, 16);
        m.st = stone;
        m.bbox({a - .7f, .6f, 0}, {a - .1f, 8.4f, .3f}, 16);
        m.st = S(0xffffff, M_WINDOW, .1f);
        m.quadUV({a + .3f, 5.6f, .09f}, {c - .3f, 5.6f, .09f}, {c - .3f, 7.8f, .09f}, {a + .3f, 7.8f, .09f},
                 {(float)k * 9 + i * 6.2f, 5.6f, (float)k * 9 + i * 6.2f + c - a, 7.8f});
      }
      k++;
    }
  // grand entrance and the signs
  WWall e = wFace(f2, {1, 0});
  {
    MB m = wAt(e);
    float c = e.w * .5f;
    m.st = stone;
    m.bbox({c - 7, 0, 0}, {c + 7, 17, .7f}, 16);
    m.st = S(0xffe0a8, M_GLOW, .5f, .05f);
    m.quad({c - 4.8f, .1f, .74f}, {c + 4.8f, .1f, .74f}, {c + 4.8f, 5.5f, .74f}, {c - 4.8f, 5.5f, .74f});
    decal(m, {c - 4.6f, 0, .78f}, {9.2f, 0, 0}, {0, 4, 0}, twDoor[0], .08f);
    wBoard(e, c - 11, 5.8f, 22, 2.8f, twName[0], .14f, nr, 1.1f);
    if (nr) {
      for (float s : {-1.f, 1.f}) {
        wColumn(m, {c + s * 5.6f, 0, 1.4f}, .55f, 9, S(0xd4c6a4, M_STONE, .7f, 0, .6f));
        solid(SOL_CYL, wPt(e, c + s * 5.6f, 0, 1.4f), {.6f, 0, .6f}, 0, 0, 9, 9, SF_CONCRETE);
      }
      m.st = stone;
      m.bbox({c - 7, 9, 0}, {c + 7, 10.4f, 2.2f}, 16);
      decal(m, {c - 2, 11.4f, .74f}, {4, 0, 0}, {0, 4, 0}, twClock, .06f);
      wLamp(wPt(e, c, 5, 4), {1.8f, 1.4f, .9f}, 18);
    }
    for (int i = 0; i < 6; i++) {
      float x = e.w * (.06f + i * .176f);
      MB q = wAt(e);
      if (nr) {
        q.st = S(0xd8b050, M_METAL, .3f, 0, .8f);
        q.cyl({x, 27.6f, 0}, {x, 27.6f, 3.1f}, .06f, .05f, 6);
        q.ball({x, 27.6f, 3.15f}, {.12f, .12f, .12f}, 7, 5);
      }
      for (float s : {-1.f, 1.f}) decal(q, {x + s * .01f, 17.2f, s < 0 ? .35f : 2.95f}, {0, 0, s < 0 ? 2.6f : -2.6f}, {0, 10.2f, 0}, twFlag);
    }
  }
  WWall s = wFace(f1, {0, 1}), n = wFace(f1, {0, -1});
  wBoard(s, s.w * .5f - 26, 54, 52, 6.6f, twName[0], .16f, nr, .5f);
  wBoard(e, e.w * .5f - 15, 53.5f, 30, 3.9f, twName[5], .16f, nr, .5f);
  wBoard(n, n.w * .5f - 20, 54, 40, 5.1f, twName[5], .14f, nr, .5f);
  {
    MB m = wAt(s);
    decal(m, {s.w * .5f - 34, 46.3f, .3f}, {68, 0, 0}, {0, 2, 0}, twCarve[2]);
  }
  WWall bw = wFace(wIn(back, 7), {1, 0});
  wName(bw, bw.w * .5f, 80, 4.6f, twName[0], .15f);
  if (!nr) return;
  for (float q : {.2f, .5f, .8f}) {
    wLamp(wPt(s, s.w * q, 4, 3), {1.3f, 1, .65f}, 15);
    wLamp(wPt(n, n.w * q, 4, 3), {1.3f, 1, .65f}, 15);
  }
  manhole(530, 984, true);
  // the square: a wedge of paving between Broadway and the avenue with the bell ringers' clock
  MB m = mb();
  Finish gr = S(0x6a5c54, M_STONE, .5f, 0, 1), cap = S(0x82746a, M_STONE, .35f, 0, 1), bz = S(0x4a5a48, M_METAL, .5f, 0, .5f);
  vec3 c{603.4f, CURB, 858};
  m.st = gr;
  m.bbox({c.x - 1.6f, CURB, c.z - 1.6f}, {c.x + 1.6f, CURB + .5f, c.z + 1.6f}, 4);
  m.bbox({c.x - 1.1f, CURB + .5f, c.z - .9f}, {c.x + 1.1f, CURB + 4.6f, c.z + .9f}, 4);
  m.st = cap;
  m.bbox({c.x - 1.3f, CURB + 4.6f, c.z - 1.1f}, {c.x + 1.3f, CURB + 5, c.z + 1.1f});
  for (float q : {-1.f, 1.f}) decal(m, {c.x - q * .85f, CURB + 2.5f, c.z + q * .92f}, {q * 1.7f, 0, 0}, {0, 1.7f, 0}, twClock, .06f);
  m.st = bz;
  lathe(m, {c.x, CURB + 5.2f, c.z}, {0, 1, 0}, {{.62f, 0}, {.55f, .15f}, {.42f, .6f}, {.3f, .95f}, {.05f, 1.05f}}, 14);
  wFigure(m, {c.x - .95f, CURB + 5, c.z}, 0, 1.7f, bz, 1);
  wFigure(m, {c.x + .95f, CURB + 5, c.z}, PI, 1.7f, bz, 1);
  m.X = mat4();
  m.st = gr;
  m.bbox({c.x - .35f, CURB + 6.4f, c.z - .35f}, {c.x + .35f, CURB + 6.7f, c.z + .35f});
  wFigure(m, {c.x, CURB + 6.7f, c.z}, PI / 2, 2.4f, bz);
  solidBox({c.x - 1.6f, 0, c.z - 1.6f}, {c.x + 1.6f, CURB + .5f, c.z + 1.6f}, SF_CONCRETE);
  solidBox({c.x - 1.2f, 0, c.z - 1}, {c.x + 1.2f, CURB + 5, c.z + 1}, SF_CONCRETE);
  std::vector<vec3> r;
  for (vec2 q : {vec2{-1, -1}, vec2{1, -1}, vec2{1, 1}, vec2{-1, 1}}) r.push_back({c.x + q.x * 1.6f, CURB + .505f, c.z + q.y * 1.6f});
  rail(r, SF_CONCRETE, "Clock Ledge", true);
  ledge({602.6f, CURB, 866}, {603.6f, CURB + .45f, 876}, gr, SF_CONCRETE, "Herald Ledge", cap);
  bench(605.6f, 870, PI / 2);
  prop(PR_TREE_A, {602.6f, CURB, 847});
  prop(PR_TREE_B, {604.6f, CURB, 880});
  wLamp({603, 5, 860}, {1.1f, .95f, .7f}, 12);
}

// ---- the round arena behind its office slab ---------------------------------
void Kit::wOvalSolid(float x, float z, float a, float b, float y0, float y1) {
  const int N = 10;
  for (int i = 0; i < N; i++) {
    float t0 = PI * i / N, t1 = PI * (i + 1) / N, xa = x - cosf(t0) * a, xb = x - cosf(t1) * a, za = std::max(.4f, sinf(t0) * b),
          zb = std::max(.4f, sinf(t1) * b);
    solidPoly({{xa, z - za}, {xb, z - zb}, {xb, z + zb}, {xa, z + za}}, y0, y1, SF_CONCRETE);
  }
}

void Kit::arena(const Block &b, bool nr) {
  wStreet(b, nr);
  const float x = 327, z = 1027.5f, A = 44, B = 27.5f, H = 27;
  int seg = nr ? 64 : 32;
  Finish pan = S(0xc6b08c, M_STONE, .85f, 0, .7f), rib = S(0xd2be9c, M_STONE, .8f, 0, .4f);
  MB m = mb();
  auto ring = [&](float a, float bb, float y0, float y1, Finish f, float a2 = -1, float b2 = -1) {
    m.st = f;
    if (a2 < 0) {
      a2 = a;
      b2 = bb;
    }
    patch(m, seg, 1,
          [&](float u, float v) {
            float t = -u * TAU;
            return vec3{x + cosf(t) * lerp(a, a2, v), CURB + lerp(y0, y1, v), z + sinf(t) * lerp(bb, b2, v)};
          },
          {0, y0, (A + B) * PI, y1});
  };
  ring(A - 4, B - 4, 0, 6.5f, S(0x3a2a1c, M_CURTAIN, .1f, 0, 1 / 8.f));
  ring(A, B, 6.5f, 8.2f, S(0x5a5048, M_STONE, .6f, 0, 1), A + .5f, B + .5f);
  ring(A + .5f, B + .5f, 8.2f, 22.5f, pan);
  ring(A + .9f, B + .9f, 22.5f, 24.3f, S(0x4a3a2c, M_METAL, .5f, 0, .3f));
  ring(A + .5f, B + .5f, 24.3f, H, pan);
  m.st = S(0x8a8478, M_ROOF, .9f);
  patch(m, seg, 2, [&](float u, float v) {
    float t = -u * TAU, r = 1 - v;
    return vec3{x + cosf(t) * (A + .5f) * r, CURB + H - 3.4f * (1 - r * r), z + sinf(t) * (B + .5f) * r};
  });
  m.st = S(0x8a7a64, M_STONE, .8f, 0, 1);
  patch(m, seg, 1, [&](float u, float v) {
    float t = u * TAU, r = lerp(1, .905f, v);
    return vec3{x + cosf(t) * A * r, CURB + 6.5f, z + sinf(t) * B * (r - .05f * v)};
  });
  if (nr) {
    wOvalSolid(x, z, A - 4, B - 4, 0, CURB + 6.5f);
    wOvalSolid(x, z, A, B, CURB + 6.5f, CURB + H);
    m.st = rib;
    for (int i = 0; i < 56; i++) {
      float t = TAU * i / 56;
      vec3 d = norm(vec3{cosf(t) / A, 0, sinf(t) / B}), s{-d.z * .3f, 0, d.x * .3f}, o{x + cosf(t) * (A + .45f), CURB, z + sinf(t) * (B + .45f)};
      vec3 y0{0, 8.2f, 0}, y1{0, H + .4f, 0}, q = o + d * .55f;
      m.quad(q + s + y0, q - s + y0, q - s + y1, q + s + y1);
      m.quad(o + s + y0, q + s + y0, q + s + y1, o + s + y1);
      m.quad(q - s + y0, o - s + y0, o - s + y1, q - s + y1);
      m.quad(q + s + y1, q - s + y1, o - s + y1, o + s + y1);
    }
    for (int i = 0; i < 28; i++) {
      float t = TAU * (i + .5f) / 28;
      vec3 c{x + cosf(t) * (A - 1.4f), CURB, z + sinf(t) * (B - 1.4f)};
      m.st = S(0xa89a80, M_STONE, .8f, 0, .5f);
      m.cyl(c, c + vec3{0, 6.5f, 0}, .42f, .42f, 10, false);
      solid(SOL_CYL, c, {.45f, 0, .45f}, 0, 0, CURB + 6.5f, CURB + 6.5f, SF_CONCRETE);
      if (i % 2 == 0) {
        m.st = S(0xffe8c0, M_GLOW, .5f, .12f);
        vec3 l{x + cosf(t + .11f) * (A - 2.6f), CURB + 6.42f, z + sinf(t + .11f) * (B - 2.6f)};
        m.box(l, {.5f, .04f, .5f});
      }
    }
  }
  // screens on the drum toward both avenues, the marquee and the slab
  auto screen = [&](float t, float w, float y, float h, int ch, vec4 *uv) {
    vec3 n = norm(vec3{cosf(t) / A, 0, sinf(t) / B}), o{x + cosf(t) * (A + 1.2f), CURB, z + sinf(t) * (B + 1.2f)}, r = cross(vec3{0, 1, 0}, n);
    wBoard(wSide({o.x - r.x * w * .5f, o.z - r.z * w * .5f}, {o.x + r.x * w * .5f, o.z + r.z * w * .5f}), 0, y, w, h, uv ? *uv : twWide[0], .16f, nr, .9f,
           uv ? -1 : ch);
  };
  screen(0, 20, 13, 9, 4, nullptr);
  screen(PI, 20, 12, 9.5f, 8, nullptr);
  vec4 g = twName[1];
  screen(0, 22, 9.4f, 2.9f, 0, &g);
  screen(PI, 22, 8.6f, 2.9f, 0, &g);
  screen(PI * .5f, 26, 12, 3.4f, 0, &g);
  screen(-PI * .5f, 26, 12, 3.4f, 0, &g);
  vec4 t10 = twTall[10];
  screen(PI * .36f, 6.5f, 9, 13, 0, &t10);
  screen(-PI * .64f, 6.5f, 9, 13, 0, &t10);
  screen(PI * .64f, 6.5f, 9, 13, 0, &t10);
  screen(-PI * .36f, 6.5f, 9, 13, 0, &t10);
  Poly slab_ = wRect(400, 426, b.z0 + WALK_ST, b.z1 - WALK_ST);
  wMass(slab_, 6.8f, 126, wStyle(11, 0x5a4a3a), 51, nr, WM_PIERS);
  wMass(wRect(400, 426, b.z0 + 5.5f, b.z1 - 5.5f), 126, 131, S(0x3a342c, M_METAL, .5f), 52, nr, WM_PLAINTOP);
  Poly lob = wIn(slab_, 3);
  for (auto &w : wWalls(lob)) wGlass(w, 0, w.w, 5, nr, 6.8f, 0x4a4038, true);
  if (nr) {
    solidPoly(lob, 0, CURB + 7, SF_CONCRETE);
    for (auto &w : wWalls(slab_))
      for (int i = 0; i < 6; i++) {
        vec3 c = wPt(w, w.w * i / 6 + .5f, 0, -.5f);
        m.st = S(0xc8b898, M_STONE, .6f, 0, 1);
        m.bbox({c.x - .5f, CURB, c.z - .5f}, {c.x + .5f, CURB + 6.8f, c.z + .5f});
        solidBox({c.x - .5f, 0, c.z - .5f}, {c.x + .5f, CURB + 6.8f, c.z + .5f}, SF_CONCRETE);
      }
  }
  m.st = S(0xd8d0c0, M_PLAIN, .8f, .05f);
  m.quad({400, CURB + 6.79f, b.z0 + 5.5f}, {426, CURB + 6.79f, b.z0 + 5.5f}, {426, CURB + 6.79f, b.z1 - 5.5f}, {400, CURB + 6.79f, b.z1 - 5.5f});
  WWall av = wFace(slab_, {1, 0});
  wBoard(av, av.w * .5f - 13, 7.4f, 26, 3.4f, twName[1], .16f, nr, 2.2f);
  wBoard(av, av.w * .5f - 10, 11.4f, 20, 11, twWide[0], .2f, nr, 1.6f, 6);
  if (!nr) return;
  // the plaza between them: a terrace with stairs, ledges and bars, and a covered way at first-floor height
  const float T = CURB + .96f;
  Finish gt = S(0x9a9288, M_STONE, .7f, 0, 1), dk = S(0x55504c, M_STONE, .5f, 0, 1), dc = S(0x6a6560, M_STONE, .35f, 0, 1),
         ch = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
  padPoly(wRect(368, 399.5f, b.z0 + 6, b.z1 - 6), CURB + .012f, S(0x8a8478, M_PAVER, .85f), Finish(), 0);
  slab({376, 0, 1016}, {394, T, 1039}, gt, SF_CONCRETE);
  padPoly(wRect(376, 394, 1016, 1039), T + .008f, S(0x86807a, M_PAVER, .85f), Finish(), 0);
  wSteps({385, CURB, 1041.1f}, -PI / 2, 6, .16f, .35f, 5, gt);
  wSteps({385, CURB, 1013.9f}, PI / 2, 6, .16f, .35f, 5, gt);
  for (float s : {-1.f, 1.f}) {
    float zf = 1027.5f + s * 13.9f, zh = 1027.5f + s * 11.3f;
    for (float q : {379.6f, 390.4f}) wHubba({q, CURB, zf}, {q, T, zh}, .3f, .42f, dk);
    rail({{385, T + .8f, zh - s * .3f}, {385, T + .8f, 1027.5f + s * 11.5f}, {385, CURB + .78f, zf}}, SF_METAL, "Garden Handrail");
    m.st = ch;
    m.cyl({385, T + .77f, zh - s * .3f}, {385, T + .77f, 1027.5f + s * 11.5f}, .035f, .035f, 8);
    m.cyl({385, T + .77f, 1027.5f + s * 11.5f}, {385, CURB + .75f, zf}, .035f, .035f, 8);
    m.cyl({385, T, zh - s * .2f}, {385, T + .77f, zh - s * .2f}, .03f, .03f, 6, false);
    m.cyl({385, CURB, zf - s * .1f}, {385, CURB + .75f, zf - s * .1f}, .03f, .03f, 6, false);
  }
  wSlope({370.5f, CURB, 1027.5f}, {376, T, 1027.5f}, 5, S(0x9a9288, M_SIDEWALK, .9f), gt, SF_CONCRETE, nr);
  ledge({378, T, 1021}, {379, T + .42f, 1034}, dk, SF_CONCRETE, "Garden Ledge", dc);
  ledge({391, T, 1021}, {392, T + .42f, 1034}, dk, SF_CONCRETE, "Garden Ledge", dc);
  pipeRail({385, T + .4f, 1022}, {385, T + .4f, 1033}, .036f, S(0xd8301f, M_METAL, .35f), "Garden Bar", 3, true);
  planter({372, CURB, 1044}, {382, CURB + .5f, 1046}, "Planter Ledge", 11);
  planter({388, CURB, 1009}, {398, CURB + .5f, 1011}, "Planter Ledge", 12);
  m.st = S(0x5a5048, M_METAL, .5f, 0, .3f);
  m.bbox({370.4f, CURB + 6.9f, 1022.5f}, {400, CURB + 7.4f, 1032.5f});
  m.st = S(0x9ab0b4, M_CURTAIN, .1f, 0, 2 / 8.f);
  m.bbox({370.4f, CURB + 7.4f, 1023}, {400, CURB + 10.6f, 1032}, 7);
  solidBox({370, CURB + 6.9f, 1022.5f}, {400, CURB + 10.7f, 1032.5f}, SF_CONCRETE);
  m.st = S(0xffe8c0, M_GLOW, .5f, .12f);
  for (float q = 373; q < 399; q += 4) m.bbox({q, CURB + 6.84f, 1027}, {q + 2, CURB + 6.89f, 1028});
  wLamp({385, 6, 1027}, {1.7f, 1.4f, 1}, 22);
  wLamp({433, 8, 1027}, {1.2f, 1.2f, 1.6f}, 24);
  wLamp({276, 8, 1027}, {1.2f, 1.1f, 1.5f}, 24);
  wLamp({385, 5, 1010}, {1.1f, 1, .8f}, 14);
  wLamp({385, 5, 1045}, {1.1f, 1, .8f}, 14);
}

// ---- the post office: twenty columns' worth of granite over a full-width flight of steps, and a truck run straight through the mail hall ----
void Kit::postOffice(const Block &b, bool nr) {
  wStreet(b, nr);
  const float x0 = 101, xb = 229, z0 = b.z0 + 5.5f, z1 = b.z1 - 5.5f, zc = 1027.5f, F = 3.4f, H = 23, xs = 239.2f, gap = 4.9f, ceil = 9.4f;
  Finish gr = S(0xc8bca4, M_STONE, .85f, 0, .9f), lt = S(0xd6ccb6, M_STONE, .8f, 0, .7f), wall = S(0xc0b49c, M_STONE, .85f, 0, .6f);
  MB m = mb();
  Poly full = wRect(x0, xb, z0, z1);
  for (auto &w : wWalls(full)) {
    bool east = w.n.x > .9f, west = w.n.x < -.9f;
    MB q = wAt(w);
    q.st = wall;
    float c = w.w * .5f, g = gap + .1f, y0 = east ? F : 0;
    if (east || west) {
      q.quad({0, 0, 0}, {c - g, 0, 0}, {c - g, H, 0}, {0, H, 0});
      q.quad({c + g, 0, 0}, {w.w, 0, 0}, {w.w, H, 0}, {c + g, H, 0});
      q.quad({c - g, y0 + (east ? 6 : 5.2f), 0}, {c + g, y0 + (east ? 6 : 5.2f), 0}, {c + g, H, 0}, {c - g, H, 0});
    } else
      q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, H, 0}, {0, H, 0});
    wBelt(w, H - 3.6f, .5f, .4f, lt);
    wBelt(w, H - 1, 1, 1, lt);
    if (west) {
      q.st = gr;
      q.bbox({-.3f, 0, 0}, {c - g, 1.2f, .3f}, 16);
      q.bbox({c + g, 0, 0}, {w.w + .3f, 1.2f, .3f}, 16);
    } else
      wBelt(w, 0, 1.2f, .3f, gr);
    if (nr && !east) {
      int nd = (int)(w.w / 1.1f);
      q.st = lt;
      for (int i = 0; i <= nd; i++) {
        float a = lerp(.4f, w.w - .4f, (float)i / nd);
        q.bbox({a - .2f, H - 1.6f, 0}, {a + .2f, H - 1, .8f}, 24);
      }
    }
    if (east) continue;
    int n = west ? 9 : 22;
    float bw = w.w / n;
    for (int i = 0; i < n; i++) {
      float a = (i + .5f) * bw;
      if (west && fabsf(a - c) < g + 1.4f) continue;
      Finish glass = S(0xffffff, M_WINDOW, .1f);
      if (nr) {
        wArch(q, a, 7.6f, bw * .5f, 9.8f, glass, lt, .3f, i * 9.3f, 2);
        q.st = lt;
        q.bbox({a - bw * .5f - .45f, 1.2f, 0}, {a - bw * .5f + .45f, H - 3.6f, .36f}, 16);
        q.bbox({a - bw * .5f - .6f, H - 4.6f, 0}, {a - bw * .5f + .6f, H - 3.6f, .5f}, 16);
        if (west)
          rollGate(q, a - 1.9f, 0, 3.8f, 4.2f, twGate, i);
        else
          barWindow(q, a - 1.1f, 2.2f, 2.2f, 2.6f, i);
      } else {
        q.st = lt;
        q.quad({a - bw * .33f, 7.4f, .02f}, {a + bw * .33f, 7.4f, .02f}, {a + bw * .33f, 17.6f, .02f}, {a - bw * .33f, 17.6f, .02f});
        q.st = glass;
        q.quadUV({a - bw * .25f, 7.6f, .06f}, {a + bw * .25f, 7.6f, .06f}, {a + bw * .25f, 17, .06f}, {a - bw * .25f, 17, .06f},
                 {i * 9.3f, 7.6f, i * 9.3f + bw * .5f, 17});
      }
    }
  }
  padPoly(full, CURB + H, S(0x6a655c, M_ROOF, .9f), Finish(), 0);
  wMass(wRect(120, 205, z0 + 9, z1 - 9), H, H + 7, wStyle(1, 0xb8ac94), 5, nr);
  if (nr) {
    wBalustrade({x0, CURB + H, z0 - .2f}, {xb, CURB + H, z0 - .2f}, lt, 1.1f, false);
    wBalustrade({x0, CURB + H, z1 + .2f}, {xb, CURB + H, z1 + .2f}, lt, 1.1f, false);
  }
  // portico: pavilions at the ends, five pairs of columns, a wide middle bay
  m.st = gr;
  m.quad({xb, CURB + F, z1}, {xs, CURB + F, z1}, {xs, CURB + F, z0}, {xb, CURB + F, z0});
  m.quad({xb, 0, z1}, {xs, 0, z1}, {xs, CURB + F, z1}, {xb, CURB + F, z1});
  m.quad({xs, 0, z0}, {xb, 0, z0}, {xb, CURB + F, z0}, {xs, CURB + F, z0});
  for (float s : {-1.f, 1.f}) {
    float a = s < 0 ? z0 : z1 - 6, c = a + 6;
    Poly pv = wRect(xb, xs - .6f, a, c);
    for (auto &w : wWalls(pv)) {
      MB q = wAt(w);
      q.st = wall;
      q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, H, 0}, {0, H, 0});
      wBelt(w, H - 1, 1, 1, lt);
      wBelt(w, H - 3.6f, .5f, .4f, lt);
      if (nr && w.n.x > .9f) {
        wArch(q, w.w * .5f, F + 1, 2.4f, 8.5f, S(0x4a443a, M_STONE, .8f, 0, 1), lt, .35f, 0, 0);
        wFigure(q, {w.w * .5f, F + 1, .45f}, -PI / 2, 3.4f, S(0xd8d0bc, M_RUBBER, .8f));
      }
    }
    if (nr) solidBox({xb, 0, a}, {xs - .6f, CURB + H, c}, SF_CONCRETE);
  }
  m.st = lt;
  m.bbox({xb, CURB + 17.4f, z0 + 6}, {xs - .7f, CURB + H - .02f, z1 - 6}, 1);
  {
    WWall w = wSide({xs - .7f, z1 - 6}, {xs - .7f, z0 + 6});
    wBelt(w, H - 1, 1, 1, lt);
    wBelt(w, 17.4f, .4f, .25f, lt);
    MB q = wAt(w);
    decal(q, {.6f, 18.8f, .06f}, {w.w - 1.2f, 0, 0}, {0, 1.25f, 0}, twCarve[0]);
    if (nr) {
      int nd = (int)(w.w / 1.1f);
      q.st = lt;
      for (int i = 0; i <= nd; i++) {
        float a = w.w * i / nd;
        q.bbox({a - .2f, H - 1.6f, 0}, {a + .2f, H - 1, .8f}, 24);
      }
      wBalustrade({xs - 1, CURB + H, z0}, {xs - 1, CURB + H, z1}, lt, 1.1f, false);
    }
    wName(w, w.w * .5f, 20.4f, 1.3f, twName[3], .02f, .1f);
  }
  for (int i = 0; i < 5; i++)
    for (float s : {-1.f, 1.f}) {
      vec3 c{xs - 2, CURB + F, zc + s * (gap + 1 + i * 3.35f)};
      if (c.z < z0 + 6.4f || c.z > z1 - 6.4f) continue;
      if (nr) {
        wColumn(m, c, .74f, 14, lt, 16);
        solid(SOL_CYL, c, {.8f, 0, .8f}, 0, 0, CURB + 17.4f, CURB + 17.4f, SF_CONCRETE);
      } else {
        m.st = lt;
        m.cyl(c, c + vec3{0, 14, 0}, .8f, .72f, 8, false);
      }
    }
  if (nr) {
    MB q = wAt(wSide({xb, z1}, {xb, z0}));
    for (int i = 0; i < 4; i++)
      for (float s : {-1.f, 1.f}) {
        float a = (z1 - z0) * .5f + s * (gap + 2.8f + i * 3.35f);
        if (fabsf(a - 25) > 18) continue;
        wArch(q, a, F, 1.9f, 6.4f, S(0xffffff, M_WINDOW, .1f), lt, .2f, i * 12.4f, 1);
        m.st = S(0xffe0a8, M_GLOW, .5f, .16f);
        vec3 l{xb + 4.5f, CURB + 14.5f, zc + s * (gap + 2.8f + i * 3.35f)};
        m.ball(l, {.32f, .42f, .32f}, 10, 7);
        m.st = S(0x6a5a3a, M_METAL, .4f, 0, .7f);
        m.cyl(l, l + vec3{0, 2.9f, 0}, .03f, .03f, 5, false);
      }
  }
  // two flights with a landing between, cheek walls and bronze rails
  const int N = 10;
  const float rs = .17f, tr = .36f, land = 2.6f, xf = xs + 2 * N * tr + land;
  if (nr) {
    float w2 = (z1 - z0) * .5f;
    solidBox({xb, 0, z0}, {xs, CURB + F, z1}, SF_CONCRETE);
    solidBox({xs + N * tr, 0, z0}, {xs + N * tr + land, CURB + N * rs, z1}, SF_CONCRETE);
    m.st = gr;
    m.quad({xs + N * tr, CURB + N * rs, z1}, {xs + N * tr + land, CURB + N * rs, z1}, {xs + N * tr + land, CURB + N * rs, z0},
           {xs + N * tr, CURB + N * rs, z0});
    wSteps({xf, CURB, zc}, PI, N, rs, tr, w2 - .8f, gr);
    wSteps({xs + N * tr, CURB + N * rs, zc}, PI, N, rs, tr, w2 - .8f, gr);
    for (float s : {-1.f, 1.f}) {
      float zq = zc + s * (w2 - .4f);
      wHubba({xf, CURB, zq}, {xs + N * tr + land, CURB + N * rs, zq}, .4f, .5f, lt);
      wHubba({xs + N * tr, CURB + N * rs, zq}, {xs, CURB + F, zq}, .4f, .5f, lt);
      ledge({xs + N * tr, CURB + N * rs, zq - .4f}, {xs + N * tr + land, CURB + N * rs + .5f, zq + .4f}, lt, SF_CONCRETE, "Post Office Ledge", lt, false);
      float zr = zc + s * 12.5f;
      for (int f = 0; f < 2; f++) {
        vec3 a = f ? vec3{xs + N * tr, CURB + N * rs + .82f, zr} : vec3{xf, CURB + .82f, zr}, d{a.x - N * tr, a.y + N * rs, zr}, e{d.x - .5f, d.y, zr};
        m.st = S(0x8a6a34, M_METAL, .35f, 0, .8f);
        m.cyl(a - vec3{0, .035f, 0}, d - vec3{0, .035f, 0}, .036f, .036f, 8);
        m.cyl(d - vec3{0, .035f, 0}, e - vec3{0, .035f, 0}, .036f, .036f, 8);
        for (vec3 p : {a, lerp(a, d, .5f), d}) m.cyl({p.x, p.y - .95f, p.z}, {p.x, p.y - .04f, p.z}, .028f, .028f, 6, false);
        rail({e, d, a}, SF_METAL, "Post Office Handrail");
      }
    }
  } else {
    m.st = gr;
    float hy = N * rs, xa = xs + N * tr, xc = xa + land;
    m.quad({xf, CURB, z1}, {xf, CURB, z0}, {xc, CURB + hy, z0}, {xc, CURB + hy, z1});
    m.quad({xc, CURB + hy, z1}, {xc, CURB + hy, z0}, {xa, CURB + hy, z0}, {xa, CURB + hy, z1});
    m.quad({xa, CURB + hy, z1}, {xa, CURB + hy, z0}, {xs, CURB + F, z0}, {xs, CURB + F, z1});
    return;
  }
  // the mail run: in from 9th Avenue at street level, up a ramp through the sorting hall and out between the columns
  for (float s : {-1.f, 1.f}) {
    float a = s < 0 ? z0 : zc + gap, c = s < 0 ? zc - gap : z1;
    solidBox({x0, 0, a}, {xb, CURB + H, c}, SF_CONCRETE);
  }
  solidBox({x0, CURB + ceil, zc - gap}, {xb, CURB + H, zc + gap}, SF_CONCRETE);
  const float r0 = 150, r1 = 192;
  m.st = S(0x8a8680, M_SIDEWALK, .9f);
  m.quad({x0, CURB + .006f, zc + gap}, {r0, CURB + .006f, zc + gap}, {r0, CURB + .006f, zc - gap}, {x0, CURB + .006f, zc - gap});
  wSlope({r0, CURB, zc}, {r1, CURB + F, zc}, gap, S(0x7a766e, M_ASPHALT, .9f), gr, SF_ASPHALT, true);
  m.st = S(0x9a948a, M_SIDEWALK, .9f);
  m.quad({r1, CURB + F, zc + gap}, {xb, CURB + F, zc + gap}, {xb, CURB + F, zc - gap}, {r1, CURB + F, zc - gap});
  solidBox({r1, 0, zc - gap}, {xb, CURB + F, zc + gap}, SF_CONCRETE);
  for (float s : {-1.f, 1.f}) {
    float zq = zc + s * gap;
    WWall w = s < 0 ? wSide({x0, zq}, {xb, zq}) : wSide({xb, zq}, {x0, zq});
    MB q = wAt(w);
    q.st = S(0xa8b0a4, M_BRICK, .7f, 0, .5f);
    q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, ceil, 0}, {0, ceil, 0});
    Rng r(s > 0 ? 5 : 6);
    for (float x = 4; x < w.w - 4; x += 8) {
      float wx = s < 0 ? x0 + x : xb - x, fy = wx < r0 ? 0 : wx > r1 ? F : F * (wx - r0) / (r1 - r0);
      q.st = S(0x6a706a, M_METAL, .5f, 0, .3f);
      q.bbox({x - .2f, 0, 0}, {x + .2f, ceil, .3f}, 16);
      if (wx > r0 - 6 && wx < r1 + 4) continue;
      float hx = 2.9f;
      for (int j = 0; j < 4; j++) {
        q.st = S(0x7a8286, M_METAL, .5f, 0, .5f);
        q.bbox({x + .7f, fy + .3f + j * .65f, 0}, {x + .7f + hx * 1.9f, fy + .35f + j * .65f, .32f}, 16);
        for (int c = 0; c < 9; c++)
          if (r.chance(.8f)) {
            static const unsigned mc[] = {0xc8a468, 0xe8e4d8, 0xa87c44, 0x6a86a8, 0xd8c8a0};
            float e = x + .8f + c * .6f, h = r.r(.2f, .5f);
            q.st = S(mc[r.i(5)], M_PLAIN, .8f);
            q.bbox({e, fy + .35f + j * .65f, .04f}, {e + r.r(.3f, .52f), fy + .35f + j * .65f + h, .28f}, 20);
          }
      }
    }
    if (s > 0) {
      q.st = S(0x3a3e40, M_METAL, .5f, 0, .5f);
      q.cyl({3, 7.4f, .8f}, {w.w - 3, 7.4f, .8f}, .16f, .16f, 8, false);
      q.cyl({3, 7, .5f}, {w.w - 3, 7, .5f}, .09f, .09f, 6, false);
    }
  }
  m.st = S(0x8a8c88, M_PLAIN, .8f, .02f);
  m.quad({x0, CURB + ceil, zc - gap}, {xb, CURB + ceil, zc - gap}, {xb, CURB + ceil, zc + gap}, {x0, CURB + ceil, zc + gap});
  for (float x = x0 + 6; x < xb; x += 9) {
    m.st = S(0xf4fff0, M_GLOW, .5f, .26f);
    m.bbox({x, CURB + ceil - .5f, zc - .14f}, {x + 3, CURB + ceil - .42f, zc + .14f});
    m.st = S(0x5a5e60, M_METAL, .5f);
    m.bbox({x - .1f, CURB + ceil - .42f, zc - .3f}, {x + 3.1f, CURB + ceil - .3f, zc + .3f});
  }
  for (float x = x0 + 10; x < xb; x += 22) wLamp({x, CURB + ceil - 1.2f, zc}, {1.1f, 1.2f, 1}, 15);
  WWall w = wFace(full, {-1, 0});
  wBoard(w, w.w * .5f - 6, 5.6f, 12, 1.55f, twName[9], .06f, nr, .3f);
  wBoard(w, w.w * .5f - gap - 4.4f, 5.4f, 3, 1.5f, twWork[2], .05f, nr, .2f);
  {
    MB q = wAt(w);
    for (float s : {-1.f, 1.f}) {
      q.st = S(0xf5c518, M_METAL, .5f);
      q.cyl({w.w * .5f + s * (gap - .3f), 0, .4f}, {w.w * .5f + s * (gap - .3f), 1.1f, .4f}, .13f, .13f, 10);
    }
  }
  for (float s : {-1.f, 1.f}) solid(SOL_CYL, {x0 - .4f, 0, zc + s * (gap - .3f)}, {.15f, 0, .15f}, 0, 0, 1.2f, 1.2f, SF_METAL, true);
  wLamp({x0 - 4, 6, zc}, {1.3f, 1, .6f}, 14);
  for (float s : {-15.f, 0.f, 15.f}) wLamp({xb + 6, CURB + 13, zc + s}, {1.6f, 1.25f, .8f}, 20);
  prop(PR_MAILBOX, {253, CURB, z0 + 4}, 0);
  prop(PR_MAILBOX, {253, CURB, z0 + 5}, 0);
  prop(PR_MAILBOX, {253, CURB, z1 - 4}, 0);
  wFlag({252.4f, CURB, z0 + 1}, 15, 4);
  wFlag({252.4f, CURB, z1 - 1}, 15, 5);
}
