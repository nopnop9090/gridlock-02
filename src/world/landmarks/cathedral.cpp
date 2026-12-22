// GRIDLOCK '02 - the cathedral and the museum

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

#include "core/math.h"
#include "render/mesh.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/kit.h"
#include "world/landmarks/east_parts.h"

// ---- the cathedral: twin spires on Fifth, nave, transept, lady chapel -------
// Square turret or pinnacle with a crocketed point.
void Kit::East::pinnacle(vec3 p, float w, float h, float tip) {
  m.st = marble();
  m.bbox(p - vec3{w, 0, w}, p + vec3{w, h, w}, 4);
  cone(rc(p.x - w, p.x + w, p.z - w, p.z + w), p.y + h, p + vec3{0, h + tip, 0}, marble(.95f));
  if (nr) {
    m.bbox(p + vec3{-w * 1.25f, h - .15f, -w * 1.25f}, p + vec3{w * 1.25f, h + .08f, w * 1.25f});
    m.box(p + vec3{0, h + tip, 0}, {w * .22f, w * .3f, w * .22f});
  }
}

void Kit::East::gothicWindow(MB &w, float cx, float y0, float hw, float spring, float rise) {
  Arch a{cx, hw, y0, spring, rise, true};
  pane(w, a, .06f, S({.40f, .40f, .44f}, M_SIGN, .25f, .02f, 1), &tLancet);
  if (nr) {
    archTrim(w, a, hw * .22f + .1f, .32f, marble(1.05f));
    w.st = marble();
    w.bbox({cx - hw * 1.3f, y0 - .3f, 0}, {cx + hw * 1.3f, y0, .42f}, 16);
    w.bbox({cx - .07f, y0, .06f}, {cx + .07f, spring + rise * .72f, .2f}, 16);
  }
}

void Kit::East::gable(MB &w, float x0, float x1, float y0, float h, float z, Finish f, bool cope) {
  w.st = f;
  uint32_t a = w.vert({x0, y0, z}, {0, 0, 1}, {x0, y0});
  w.vert({x1, y0, z}, {0, 0, 1}, {x1, y0});
  w.vert({(x0 + x1) * .5f, y0 + h, z}, {0, 0, 1}, {(x0 + x1) * .5f, y0 + h});
  w.tri(a, a + 1, a + 2);
  if (nr && cope)
    for (float s : {-1.f, 1.f}) {
      vec3 p{s < 0 ? x0 : x1, y0, z}, q{(x0 + x1) * .5f, y0 + h, z}, u = norm(vec3{-(q.y - p.y) * s * -1, fabsf(q.x - p.x), 0}) * .35f;
      w.st = marble(1.06f);
      w.quad(p + vec3{0, 0, .3f}, q + vec3{0, 0, .3f}, q + u + vec3{0, 0, .3f}, p + u + vec3{0, 0, .3f});
      w.quad(p + u + vec3{0, 0, .3f}, q + u + vec3{0, 0, .3f}, q + u - vec3{0, 0, .3f}, p + u - vec3{0, 0, .3f});
      w.quad(p + vec3{0, 0, .3f}, q + vec3{0, 0, .3f}, q, p);
    }
}

void Kit::East::patrick(const Block &b) {
  street(b);
  const float T = C + 8 * .17f, zc = -266;
  Finish st = marble(), slate = S(0x5c6866, M_ROOF, .8f);
  // platform and the broad flight up from Fifth
  paving(808.4f, 934, -287, -245, T, S(0xa8a49a, M_STONE, .7f, 0, 1));
  if (nr) k.solidBox({808.4f, 0, -287}, {934, T, -245}, SF_CONCRETE);
  walls(rc(808.4f, 934, -287, -245), C, T, marble(.85f));
  stairs({805, C, zc}, 0, 42, 8, .17f, .425f, S(0xaaa69c, M_STONE, .7f, 0, 1), 1, 4);
  if (nr)
    for (float z : {-287.f, -245.f}) k.rail({{809, T, z}, {934, T, z}}, SF_CONCRETE, "Church Ledge");
  // west front
  MB w = fr({816, -286}, {816, -246}, T);
  Arch door{20, 2.7f, 0, 5.2f, 4.6f, true};
  arched(w, 10.5f, 29.5f, 0, 14, door, 1.8f, st, marble(.8f));
  pane(w, door, -1.8f, S({1, 1, 1}, M_SIGN, .5f, 0, 1), &tDoor);
  if (nr)
    for (int i = 0; i < 3; i++) archTrim(w, {20, 2.7f + i * .42f, 0, 5.2f, 4.6f + i * .42f, true}, .40f, .55f - i * .16f, marble(1 - i * .05f));
  gable(w, 15.4f, 24.6f, 11.3f, 6.4f, .6f, marble(1.04f));
  w.st = st;
  w.quad({10.5f, 14, 0}, {29.5f, 14, 0}, {29.5f, 30, 0}, {10.5f, 30, 0});
  gable(w, 10.5f, 29.5f, 30, 11, 0, st);
  decal(w, {15.2f, 17.6f, .12f}, {9.6f, 0, 0}, {0, 9.6f, 0}, tRose, .02f, {.42f, .42f, .46f});
  {
    m.st = marble(1.05f);
    hoop({815.9f, T + 22.4f, zc}, {0, 0, 1}, {0, 1, 0}, 4.9f, .32f, 30);
  }
  if (nr)
    for (int i = 0; i < 9; i++) gothicWindow(w, 12.4f + i * 1.9f, 28.4f, .5f, 30.2f, .9f);
  for (float s : {-1.f, 1.f}) {
    float z0 = s < 0 ? -286 : -256.5f, z1 = z0 + 10.5f, c = (z0 + z1) * .5f, x1 = 826.5f, cx = 821.25f;
    Poly p = rc(816, x1, z0, z1);
    solidP(p, T - .1f, 50);
    MB f = fr({816, z0}, {816, z1}, T);
    Arch d{5.25f, 1.9f, 0, 4.2f, 3.4f, true};
    arched(f, 0, 10.5f, 0, 13, d, 1.4f, st, marble(.8f));
    pane(f, d, -1.4f, S({1, 1, 1}, M_SIGN, .5f, 0, 1), &tDoor);
    if (nr)
      for (int i = 0; i < 2; i++) archTrim(f, {5.25f, 1.9f + i * .38f, 0, 4.2f, 3.4f + i * .38f, true}, .36f, .45f - i * .15f, marble());
    gable(f, 1.8f, 8.7f, 8.2f, 5, .5f, marble(1.04f));
    for (int i = 0; i < 4; i++) wall(p[i], p[(i + 1) & 3], i == 3 ? T + 13 : T, 50, st);
    for (int i = 0; i < 4; i++) {
      if (i == 1) continue;
      MB g = fr(p[i], p[(i + 1) & 3], T);
      if (i == 3 || (i == 0) == (s > 0)) gothicWindow(g, 5.25f, 17, 2.1f, 25, 4);
      gothicWindow(g, 3.2f, 33.5f, 1.15f, 40, 2.4f);
      gothicWindow(g, 7.3f, 33.5f, 1.15f, 40, 2.4f);
      if (nr) {
        gable(g, 2.2f, 8.3f, 28.6f, 3.8f, .4f, marble());
        gable(g, .8f, 9.7f, 42, 5.6f, .3f, marble());
      }
    }
    for (float y : {14.f, 31.f, 49.2f}) cornice(p, T + y - 1.5f, .9f, .45f, marble(1.05f), y > 40);
    if (nr)
      for (float a : {816.f, x1})
        for (float e : {z0, z1}) {
          m.st = st;
          m.bbox({a - .85f, T, e - .85f}, {a + .85f, T + 30, e + .85f});
          m.bbox({a - .6f, T + 30, e - .6f}, {a + .6f, 50, e + .6f});
        }
    for (float a : {816.8f, x1 - .8f})
      for (float e : {z0 + .8f, z1 - .8f}) pinnacle({a, 50, e}, .8f, 3.4f, 6.5f);
    Poly o = ngon(cx, c, 4.5f, 8, PI / 8);
    walls(o, 50, 59, st);
    if (nr)
      for (int i = 0; i < 8; i++) {
        MB g = fr(o[i], o[(i + 1) & 7], 50);
        gothicWindow(g, 1.72f, 1.6f, .75f, 5.4f, 1.6f);
        gable(g, .3f, 3.1f, 7, 4, .25f, marble());
      }
    course(o, 58.6f, .8f, .35f, marble(1.05f));
    Poly q = ngon(cx, c, 4.1f, 8, PI / 8);
    vec3 top{cx, 100, c};
    cone(q, 59.4f, top, marble(.98f));
    if (nr) {
      m.st = marble(1.05f);
      for (int i = 0; i < 8; i++)
        for (int j = 1; j < 17; j++) {
          vec3 e = lerp(vec3{q[i].x, 59.4f, q[i].y}, top, j / 17.5f);
          m.box(e, {.18f, .24f, .18f});
        }
    } else
      m.st = marble();
    m.box({cx, 100.6f, c}, {.14f, 1.5f, .14f});
    m.box({cx, 101.2f, c}, {.14f, .14f, .7f});
  }
  // nave, aisles, buttresses
  const float xa = 826.5f, xb = 928;
  walls(rc(xa, xb, -275, -257), T + 12, 27, st);
  m.st = slate;
  m.quad({xa, 27, -256.4f}, {xb, 27, -256.4f}, {xb, 37, zc}, {xa, 37, zc});
  m.quad({xb, 27, -275.6f}, {xa, 27, -275.6f}, {xa, 37, zc}, {xb, 37, zc});
  if (nr) {
    m.st = S(0x8fa89a, M_METAL, .5f, 0, .2f);
    for (float x = xa + 2; x < xb; x += 1.6f) m.bbox({x, 37, zc - .06f}, {x + .5f, 37.9f, zc + .06f});
  }
  for (float s : {-1.f, 1.f}) {
    float zo = zc + s * 17, zi = zc + s * 9;
    vec2 a{xa, zo}, e{xb, zo};
    if (s < 0) std::swap(a, e);
    wall(a, e, T, 14, st);
    m.st = slate;
    vec3 v[4] = {{xa, 14, zo + s * .5f}, {xb, 14, zo + s * .5f}, {xb, 18.5f, zi}, {xa, 18.5f, zi}};
    m.quad(v[0], v[1], v[2], v[3]);
    if (nr) k.solidBox({xa, 0, std::min(zo, zi)}, {xb, 15, std::max(zo, zi)}, SF_CONCRETE);
    MB g = fr(a, e, T), h = fr({a.x, zi}, {e.x, zi}, 0);
    for (int i = 0; i < 14; i++) {
      float x = 3.6f + i * 7.25f, X = s < 0 ? xb - x : xa + x;
      if (X > 878 && X < 898) continue;
      gothicWindow(g, x, 3.6f, 1.6f, 8.4f, 2.7f);
      gothicWindow(h, x, 19.6f, 1.5f, 23, 2.4f);
      if (nr) {
        float bx = x + 3.62f;
        if (s < 0 ? xb - bx > 898 || xb - bx < 878 : xa + bx < 878 || xa + bx > 898) {
          g.st = st;
          g.bbox({bx - .6f, 0, 0}, {bx + .6f, 7.5f, 1.7f}, 16);
          g.bbox({bx - .55f, 7.5f, 0}, {bx + .55f, 13.4f, 1.1f}, 16);
          vec3 pp = xform(g.X, {bx, 13.4f, .55f});
          pinnacle(pp, .5f, 1.6f, 3.4f);
          h.st = st;
          h.bbox({bx - .45f, 17, 0}, {bx + .45f, 27.6f, .55f}, 16);
          vec3 q2 = xform(h.X, {bx, 27.6f, .1f});
          pinnacle(q2, .4f, 1.2f, 2.6f);
          if (nr) k.solidBox({pp.x - .6f, 0, s < 0 ? zo - 1.7f : zo}, {pp.x + .6f, T + 7, s < 0 ? zo : zo + 1.7f}, SF_CONCRETE, true);
        }
      }
    }
  }
  if (nr) k.solidBox({xa, 0, -275}, {xb, 30, -257}, SF_CONCRETE);
  // transept
  Poly tr = rc(880, 896, -291, -241);
  walls(tr, C, 27, st);
  solidP(tr, 0, 28);
  m.st = slate;
  m.quad({896.4f, 27, -241}, {896.4f, 27, -291}, {888, 37, -291}, {888, 37, -241});
  m.quad({879.6f, 27, -291}, {879.6f, 27, -241}, {888, 37, -241}, {888, 37, -291});
  for (int i : {0, 2}) {
    MB g = fr(tr[i], tr[i + 1], T);
    gable(g, 0, 16, 27 - T, 10, .02f, st);
    gothicWindow(g, 8, 9, 2.6f, 18, 4.6f);
    gothicWindow(g, 3, 9, 1.1f, 15, 2.2f);
    gothicWindow(g, 13, 9, 1.1f, 15, 2.2f);
    Arch d{8, 1.6f, 0, 3.6f, 2.6f, true};
    pane(g, d, .08f, S({1, 1, 1}, M_SIGN, .5f, 0, 1), &tDoor);
    archTrim(g, d, .6f, .6f, marble());
    for (float x : {.6f, 15.4f}) {
      vec3 q = xform(g.X, {x, 0, 0});
      pinnacle(q, .9f, 29, 7);
    }
  }
  pinnacle({888, 35, zc}, 1.1f, 7, 12);
  // apse and lady chapel
  Poly ap = {{928, -257}, {934.5f, -259.6f}, {937, -266}, {934.5f, -272.4f}, {928, -275}};
  Poly ao = {{926, -249}, {936, -253}, {941, -266}, {936, -279}, {926, -283}};
  walls(ao, C, 14, st);
  solidP(ao, 0, 16);
  walls(ap, 14, 27, st);
  cone(ap, 27, {928, 37, zc}, slate);
  m.st = slate;
  for (int i = 0; i < 4; i++) m.quad({ao[i].x, 14, ao[i].y}, {ao[i + 1].x, 14, ao[i + 1].y}, {ap[i + 1].x, 18.5f, ap[i + 1].y}, {ap[i].x, 18.5f, ap[i].y});
  for (int i = 0; i < 4; i++) {
    MB g = fr(ao[i], ao[i + 1], C), h = fr(ap[i], ap[i + 1], 14);
    gothicWindow(g, len(ao[i + 1] - ao[i]) * .5f, 5, 1.7f, 9, 2.6f);
    gothicWindow(h, len(ap[i + 1] - ap[i]) * .5f, 6, 1.3f, 9.4f, 2.4f);
  }
  Poly lc = rc(938, 950, -271, -261);
  walls(lc, C, 13, st);
  solidP(lc, 0, 14);
  m.st = slate;
  m.quad({938, 13, -260.6f}, {950, 13, -260.6f}, {950, 19, zc}, {938, 19, zc});
  m.quad({950, 13, -271.4f}, {938, 13, -271.4f}, {938, 19, zc}, {950, 19, zc});
  {
    MB g = fr({950, -261}, {950, -271}, C);
    gable(g, 0, 10, 12.86f, 6, .02f, st);
    gothicWindow(g, 5, 4, 1.9f, 9, 3.2f);
    for (float x : {.4f, 9.6f}) pinnacle(xform(g.X, {x, 0, 0}), .55f, 14, 4);
  }
  // rectories at the Madison corners, lawns and iron railings
  for (float s : {-1.f, 1.f}) {
    float z0 = s < 0 ? -292.5f : -253, z1 = s < 0 ? -279.5f : -239.5f;
    Poly p = rc(941, 955, z0, z1);
    solidP(p, 0, 14);
    walls(p, C, 14, face(0xb8b2a4, 1), 3 + (int)s, 0);
    cornice(p, 13.2f, .9f, .5f, marble());
    hip(941, 955, z0, z1, 14, 18.5f, 2.6f, slate);
    if (nr) {
      MB g = fr(p[1], p[2], C);
      decal(g, {5.6f, .5f, .06f}, {1.6f, 0, 0}, {0, 2.6f, 0}, tEntry);
      g.st = st;
      g.bbox({5.1f, 0, 0}, {7.7f, .34f, 1.2f}, 16);
      g.bbox({5.0f, 3.2f, 0}, {7.8f, 3.5f, .9f}, 16);
    }
    float zl = zc + s * 21, zr = zc + s * 26.3f;
    m.st = S(0x5a6a34, M_GRASS, .95f);
    paving(812, 878, std::min(zl, zr), std::max(zl, zr), C + .03f, m.st);
    paving(899, 938, std::min(zl, zr), std::max(zl, zr), C + .03f, m.st);
    railings({808, C, zr}, {879, C, zr}, 1.25f, iron());
    railings({898, C, zr}, {940, C, zr}, 1.25f, iron());
    for (int i = 0; i < 7; i++) shrub({816 + i * 9.f, C, zc + s * 23.6f}, 3.4f, i & 1 ? 0x7a6a2c : 0x4a6a2c, i + 40, 70);
  }
  if (nr) {
    flag({809.6f, T, -283}, 9, tFlags[3], .3f);
    flag({809.6f, T, -249}, 9, tFlags[0], .3f);
    for (float z : {-280.f, -252.f}) lantern({811, T, z});
  }
}

// ---- the museum: white marble and glass on 53rd, a sculpture garden behind, a sliver of a tower ----
void Kit::East::moma(const Block &b) {
  street(b);
  const float Z0 = -520.5f, Z1 = -467.5f;
  plain(629, 664, Z0, Z1, 124, 0x35353a, 5, 0x24242a, 71, 9);
  if (nr) ribs(rc(629, 664, Z0, Z1), C + 5.1f, 124, 1.6f, .5f, .4f, S(0x2a2a30, M_STONE, .4f, 0, 1));
  Poly p = rc(670, 742, -491, Z1);
  solidP(p, 0, 30);
  Finish wh = S(0xd8d6d0, M_STONE, .5f, 0, 1);
  lobby(p[0], p[1], C, 5.4f, S(0xb8bcc0, M_METAL, .3f, 0, .8f), 4, false);
  wall(p[1], p[2], C, 30, wh);
  wall(p[3], p[0], C, 30, wh);
  wall({706, Z1}, {742, Z1}, C + 5.4f, 30, wh);
  wall({670, Z1}, {706, Z1}, C + 5.4f, 30, curtain(0x4a5254, 2), 3, 7.8f);
  lid(p, 30, roofing());
  wall({742, -491}, {670, -491}, C, 30, curtain(0x4a5254, 0), 5, 0);
  {
    MB w = fr({670, Z1}, {742, Z1}, 0);
    decal(w, {30, 5.6f, .35f}, {16, 0, 0}, {0, 1.86f, 0}, tMuseum, .1f);
    w.st = S(0xffffff, M_WINDOW, .1f);
    for (int i = 0; i < 4; i++)
      w.quadUV({39, 10.4f + i * 4.6f, .04f}, {70, 10.4f + i * 4.6f, .04f}, {70, 12.4f + i * 4.6f, .04f}, {39, 12.4f + i * 4.6f, .04f},
               {i * 40.f, .8f, i * 40.f + 31, 2.8f});
    for (int i = 0; i < 3; i++) {
      decal(w, {41 + i * 4.8f, 8.6f, .62f}, {4, 0, 0}, {0, 12.6f, 0}, tBan[i], .03f);
      if (nr) {
        w.st = steel();
        w.bbox({40.8f + i * 4.8f, 21.2f, 0}, {45.2f + i * 4.8f, 21.35f, .7f});
        w.bbox({40.8f + i * 4.8f, 8.4f, 0}, {45.2f + i * 4.8f, 8.55f, .7f});
      }
    }
    // the kidney-shaped canopy
    if (nr) {
      m.st = S(0xe8e6e0, M_PLAIN, .4f);
      Poly c;
      for (int i = 0; i < 22; i++) {
        float a = -TAU * i / 22, r = 1 + .16f * cosf(3 * a);
        c.push_back({688 + cosf(a) * 6 * r, Z1 + 2.2f + sinf(a) * 2.7f * r});
      }
      for (int i = 0; i < 22; i++) {
        vec2 a = c[i], e = c[(i + 1) % 22];
        m.quad({a.x, 3.5f, a.y}, {e.x, 3.5f, e.y}, {e.x, 3.75f, e.y}, {a.x, 3.75f, a.y});
      }
      k.padPoly(c, 3.75f, m.st, Finish(), 0);
      k.padPoly(c, 3.5f, S(0xf4f0e4, M_PLAIN, .5f, .02f), Finish(), 0);
      for (float x : {684.f, 692.f}) cyl({x, C, Z1 + 3.4f}, 3.4f, .1f, .1f, 10, steel(), SF_METAL);
    }
  }
  tower({{rc(672, 700, -510, -491), 176}}, C, curtain(0x5a5f64, 5), S(0x4a4e54, M_METAL, .4f, 0, .4f), 7, 0);
  if (nr)
    for (int i = 1; i < 11; i++) course(rc(672, 700, -510, -491), i * 15.6f, .5f, .12f, S(0x8a5a5a, M_METAL, .4f, 0, .4f));
  plant(674, 698, -508, -493, 176, 3);
  // the garden: marble floor, long pools, a raised terrace, big quiet objects
  Finish fl = S(0xc4c2bc, M_STONE, .5f, 0, 1);
  paving(700, 744, Z0, -491, C + .015f, fl);
  box({700, C, Z0}, {715, 4.2f, Z0 + .5f}, S(0x8a8a88, M_STONE, .8f, 0, 1), SF_CONCRETE);
  box({724, C, Z0}, {744, 4.2f, Z0 + .5f}, S(0x8a8a88, M_STONE, .8f, 0, 1), SF_CONCRETE);
  railings({715, C, Z0 + .2f}, {717.2f, C, Z0 + .2f}, 3, iron());
  railings({721.8f, C, Z0 + .2f}, {724, C, Z0 + .2f}, 3, iron());
  box({743.5f, C, Z0}, {744, 4.2f, -491}, S(0x8a8a88, M_STONE, .8f, 0, 1), SF_CONCRETE);
  pool({704, C, -506}, {719, C + .34f, -502}, "Garden Pool", 0x9a9890, .4f);
  pool({722, C, -514}, {732, C + .34f, -510}, "Garden Pool", 0x9a9890, .4f);
  paving(734, 743.5f, -518, -493, C + .68f, fl);
  if (nr) k.solidBox({734, 0, -518}, {743.5f, C + .68f, -493}, SF_CONCRETE);
  box({734, C, -518}, {734.2f, C + .68f, -493}, granite(0x9a9890), -1, false, 4);
  stairs({732.7f, C, -500}, 0, 8, 4, .17f, .325f, S(0xb8b6b0, M_STONE, .6f, 0, 1), 1, 1);
  if (nr) {
    k.rail({{734, C + .68f, -518}, {734, C + .68f, -504.6f}}, SF_CONCRETE, "Museum Ledge");
  }
  ledge({706, C, -497.4f}, {716, C + .45f, -496.6f}, "Museum Ledge", 0x9a9890);
  ledge({722, C, -497.4f}, {730, C + .36f, -496.4f}, "Museum Ledge", 0x9a9890);
  stabile({711, C, -513}, 4.6f, 0xd8301f);
  {
    m.st = S(0x5a3424, M_METAL, .7f);
    vec3 q{727, C + .24f, -512};
    box({725.4f, C, -513.6f}, {728.6f, C + .5f, -510.4f}, granite(0x55524e));
    m.st = S(0x6a3a26, M_METAL, .75f);
    m.cyl(q + vec3{0, .3f, 0}, q + vec3{0, 2, 0}, 1.7f, .02f, 4);
    m.cyl(q + vec3{0, 1.9f, 0}, q + vec3{0, 6.8f, 0}, .06f, .72f, 4);
  }
  {
    m.st = bronze();
    box({738.2f, C + .68f, -512.8f}, {739.8f, C + 1.0f, -511.2f}, granite());
    m.st = bronze();
    hoop({739, C + 2.8f, -512}, {.7f, 0, .7f}, {0, 1, 0}, 1.5f, .36f, 32);
    figure({739.4f, C + 1.1f, -497}, PI, 1.5f, bronze(), seated());
    box({738.4f, C + .68f, -498}, {739.9f, C + 1.7f, -496}, granite());
  }
  for (vec2 q : {vec2{703, -494}, vec2{720, -494}, vec2{729, -505}, vec2{707, -517}, vec2{741.8f, -504}})
    shrub({q.x, C, q.y}, 5.2f, q.x > 725 ? 0xd8a02a : 0xc8b43a, (int)q.x, 120);
  for (int i = 0; i < 4; i++) bench_(709 + i * 6.f, -492.2f, 0);
  // the little gothic church on the corner of Fifth and its tower
  Finish st = S(0xb0a68e, M_STONE, .85f, 0, .4f);
  Poly n = rc(748, 779, -489, -479);
  walls(n, C, 19, st);
  solidP(n, 0, 20);
  m.st = S(0x4a4e4c, M_ROOF, .8f);
  m.quad({748, 19, -478.6f}, {779, 19, -478.6f}, {779, 27, -484}, {748, 27, -484});
  m.quad({779, 19, -489.4f}, {748, 19, -489.4f}, {748, 27, -484}, {779, 27, -484});
  {
    MB w = fr({779, -479}, {779, -489}, C);
    gable(w, 0, 10, 18.86f, 8, .02f, st);
    gothicWindow(w, 5, 7.5f, 2.6f, 13.5f, 4);
    Arch d{5, 1.5f, 0, 3.4f, 2.2f, true};
    pane(w, d, .08f, S({1, 1, 1}, M_SIGN, .5f, 0, 1), &tDoor);
    archTrim(w, d, .5f, .5f, st);
  }
  Poly t = rc(767.5f, 779, -479, Z1);
  walls(t, C, 42, st);
  solidP(t, 0, 42);
  lid(t, 42, roofing());
  for (int i : {0, 1, 3}) {
    MB w = fr(t[i], t[(i + 1) & 3], C);
    gothicWindow(w, 5.75f, 9, 1.5f, 15, 2.6f);
    gothicWindow(w, 3.4f, 28, 1.1f, 35, 2.2f);
    gothicWindow(w, 8.1f, 28, 1.1f, 35, 2.2f);
  }
  cornice(t, 25, .8f, .4f, st);
  cornice(t, 40.6f, 1, .5f, st);
  for (int i = 0; i < 4; i++) {
    m.st = st;
    m.bbox({t[i].x - .9f, C, t[i].y - .9f}, {t[i].x + .9f, 45, t[i].y + .9f}, 4);
    cone(rc(t[i].x - .9f, t[i].x + .9f, t[i].y - .9f, t[i].y + .9f), 45, {t[i].x, 48.5f, t[i].y}, st);
  }
  Poly ai = rc(748, 767.5f, -479, Z1);
  walls(ai, C, 11, st);
  solidP(ai, 0, 11);
  lid(ai, 11, roofing());
  {
    MB w = fr({748, Z1}, {767.5f, Z1}, C);
    for (int i = 0; i < 4; i++) gothicWindow(w, 2.6f + i * 4.8f, 3, 1.2f, 6.4f, 2);
  }
  plain(746, 779, Z0, -492, 68, 0xb8a88a, 1, 0xc8bca2, 73, 6);
}

// Red steel plates bolted into an arching beast.
void Kit::East::stabile(vec3 p, float h, unsigned c) {
  m.st = S(c, M_CARPAINT, .5f);
  auto plate = [&](vec3 a, vec3 b, vec3 d) {
    vec3 n = norm(cross(b - a, d - a)) * .05f;
    uint32_t i = m.vert(p + a * h + n, n, {0, 0});
    m.vert(p + b * h + n, n, {1, 0});
    m.vert(p + d * h + n, n, {0, 1});
    m.tri(i, i + 1, i + 2);
  };
  plate({-.55f, 0, .1f}, {-.35f, 0, .12f}, {.05f, 1, 0});
  plate({.5f, 0, -.35f}, {.66f, 0, -.3f}, {0, .95f, .02f});
  plate({.4f, 0, .5f}, {.6f, 0, .42f}, {0, .92f, 0});
  plate({-.35f, 0, -.5f}, {-.15f, 0, -.55f}, {.03f, .9f, 0});
  plate({-.42f, .3f, .11f}, {.5f, .3f, .3f}, {.03f, .98f, .02f});
  plate({-.2f, .35f, -.42f}, {.5f, .32f, -.25f}, {0, .9f, 0});
  if (nr)
    for (vec2 q : {vec2{-.45f, .1f}, vec2{.58f, -.32f}, vec2{.5f, .46f}, vec2{-.25f, -.52f}})
      k.solid(SOL_CYL, p + vec3{q.x * h, 0, q.y * h}, {.3f, 0, .3f}, 0, p.y, p.y + 2.2f, p.y + 2.2f, SF_METAL, true);
}
