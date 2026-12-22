// GRIDLOCK '02 - the bus terminal

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"

// ---- the bus terminal: two wings joined over 41st Street, steel X-trusses, a ramp up to rooftop parking and a gap to jump between the roofs ----
void Kit::wTruss(const WWall &w, float x0, float x1, float y0, float y1, float bay, bool nr, float out) {
  MB m = wAt(w);
  m.st = S(0x6a4a34, M_METAL, .55f, 0, .15f);
  int n = std::max(1, (int)roundf((x1 - x0) / bay));
  float bw = (x1 - x0) / n;
  for (float y : {y0, y1}) m.bbox({x0 - .3f, y - .4f, out - .35f}, {x1 + .3f, y + .4f, out + .35f});
  for (int i = 0; i < n; i++) {
    float a = x0 + i * bw;
    wBeam(m, {a + .2f, y0, out}, {a + bw - .2f, y1, out}, .26f, .34f);
    wBeam(m, {a + bw - .2f, y0, out + .02f}, {a + .2f, y1, out + .02f}, .26f, .34f);
  }
  for (int i = 0; i <= n; i++) {
    float a = x0 + i * bw;
    m.bbox({a - .28f, y0, out - .3f}, {a + .28f, y1, out + .3f}, 12);
    if (nr)
      for (float y : {y0, y1}) m.bbox({a - .7f, y - .75f, out + .34f}, {a + .7f, y + .75f, out + .42f}, 16);
  }
  if (nr)
    for (int i = 0; i < n; i++) {
      float a = x0 + (i + .5f) * bw, y = (y0 + y1) * .5f;
      m.bbox({a - .6f, y - .6f, out + .34f}, {a + .6f, y + .6f, out + .44f}, 16);
    }
}

void Kit::wCoach(vec3 p, float yaw, unsigned stripe) {  // a motor coach laid up for the night, nose along +x
  MB m = mb();
  m.X = mAt(p, yaw);
  m.st = S(0xd8dadc, M_CARPAINT, .35f);
  m.bbox({-5.9f, .42f, -1.27f}, {5.9f, 3.05f, 1.27f}, 0);
  m.st = S(0xc8cacc, M_CARPAINT, .4f);
  m.bbox({-5.7f, 3.05f, -1.12f}, {5.6f, 3.28f, 1.12f});
  m.st = S(stripe, M_CARPAINT, .4f);
  for (float s : {-1.f, 1.f}) {
    m.bbox({-5.92f, .95f, s * 1.28f - .01f}, {5.92f, 1.32f, s * 1.28f + .01f});
    m.st = S(0x1a2024, M_CARPAINT, .1f);
    m.bbox({-5.3f, 1.55f, s * 1.285f - .01f}, {5.5f, 2.75f, s * 1.285f + .01f});
    m.st = S(0x9a9ea0, M_METAL, .4f, 0, .7f);
    for (int i = 0; i < 7; i++) m.bbox({-5.3f + i * 1.8f - .03f, 1.55f, s * 1.3f - .012f}, {-5.3f + i * 1.8f + .03f, 2.75f, s * 1.3f + .012f});
    m.st = S(stripe, M_CARPAINT, .4f);
  }
  m.st = S(0x1a2024, M_CARPAINT, .1f);
  m.bbox({5.88f, 1.35f, -1.15f}, {5.93f, 2.8f, 1.15f});
  m.bbox({-5.93f, 1.9f, -.9f}, {-5.88f, 2.7f, .9f});
  m.st = S(0x202224, M_RUBBER, .9f);
  for (float x : {-3.6f, -2.5f, 3.9f})
    for (float s : {-1.f, 1.f}) m.cyl({x, .5f, s * 1.0f}, {x, .5f, s * 1.29f}, .5f, .5f, 14);
  for (float s : {-.95f, .95f}) {
    m.st = S(0xfff4d8, M_GLOW, .3f, .02f);
    m.bbox({5.9f, .8f, s - .18f}, {5.94f, 1.02f, s + .18f});
    m.st = S(0xb01810, M_PLAIN, .4f);
    m.bbox({-5.94f, .9f, s - .14f}, {-5.9f, 1.3f, s + .14f});
  }
  decal(m, {5.95f, 2.82f, .9f}, {0, 0, -1.8f}, {0, .2f, 0}, twBus[2], .1f);
  solid(SOL_BOX, p, {5.9f, 0, 1.27f}, yaw, p.y, p.y + 3.28f, p.y + 3.28f, SF_METAL);
}

void Kit::busTerminal(const Block &b, bool nr) {
  wStreet(b, nr);
  const float R1 = 13.4f, RN = 12.2f, L2 = 6.7f, zN0 = 394.5f, zN1 = 449.5f, zS0 = 462.5f, zS1 = 520.5f, x0 = 101, x1 = 251;
  MB m = mb();
  Finish conc = S(0x8e8a82, M_STONE, .85f, 0, 1), deck = S(0x7a7874, M_ASPHALT, .9f), louv = S(0x4a4640, M_CORRUGATE, .6f),
         side = S(0x7a756c, M_STONE, .85f, 0, .8f);
  auto parapet = [&](vec3 a, vec3 c) {
    vec3 d = norm(c - a), s = vec3{-d.z, 0, d.x} * .15f;
    m.st = conc;
    vec3 u{0, .95f, 0};
    m.quad(a + s, c + s, c + s + u, a + s + u);
    m.quad(c - s, a - s, a - s + u, c - s + u);
    m.quad(a + s + u, c + s + u, c - s + u, a - s + u);
    m.quad(a - s, a + s, a + s + u, a - s + u);
    m.quad(c + s, c - s, c - s + u, c + s + u);
    if (nr) {
      float L = len(flat(c - a));
      solid(SOL_BOX, (a + c) * .5f, {L * .5f, 0, .15f}, atan2f(d.z, d.x), std::min(a.y, c.y) - .3f, std::max(a.y, c.y) + .95f, std::max(a.y, c.y) + .95f,
            SF_CONCRETE, true);
      if (fabsf(a.y - c.y) < .1f) rail({a + u, c + u}, SF_CONCRETE, "Roof Parapet");
    }
  };
  auto stalls = [&](float xa, float xb, float z, float d, float y) {
    if (nr)
      for (float x = xa; x <= xb; x += 2.7f) line(x, z, x, z + d, .1f, 0xe8e4d8, y + .02f);
  };
  auto post = [&](float x, float z, float y) {
    if (!nr) return;
    m.st = S(0x5a5e60, M_METAL, .5f, 0, .4f);
    m.cyl({x, y, z}, {x, y + 6, z}, .09f, .06f, 8);
    m.st = S(0xffe0a8, M_GLOW, .5f, .3f);
    m.bbox({x - .7f, y + 5.95f, z - .16f}, {x + .7f, y + 6.05f, z + .16f});
    solid(SOL_CYL, {x, 0, z}, {.12f, 0, .12f}, 0, y, y + 6, y + 6, SF_METAL, true);
    wLamp({x, y + 5.4f, z}, {1.5f, 1.2f, .8f}, 18);
  };
  if (b.n == 41) {  // north wing: concourse below, buses in the middle, parking on top
    Poly lo = wRect(x0, x1, zN0, 444.5f), up = wRect(x0, x1, zN0, zN1);
    wMass(up, L2 - .4f, RN, louv, 0, nr, WM_PLAINTOP | WM_NOSOLID);
    m.st = side;
    m.quad({x0, CURB + L2 - .4f, 444.5f}, {x1, CURB + L2 - .4f, 444.5f}, {x1, CURB + L2 - .4f, zN1}, {x0, CURB + L2 - .4f, zN1});
    padPoly(up, CURB + RN + .01f, deck, Finish(), 0);
    if (nr) {
      solidPoly(lo, 0, CURB + RN, SF_ASPHALT);
      solidBox({x0, CURB + L2 - .4f, 444}, {x1, CURB + RN, zN1}, SF_ASPHALT);
    }
    for (auto &w : wWalls(lo)) {
      MB q = wAt(w);
      q.st = side;
      q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, L2, 0}, {0, L2, 0});
      bool south = w.n.z > .5f;
      if (!south) wGlass(w, 1, w.w - 1, 2, nr, 4.4f);
      if (south && nr) {
        for (int i = 0; i < 12; i++) {
          float a = 5 + i * 12.f;
          if (i % 3 == 1)
            rollGate(q, a, 0, 7, 4.6f, twGate, i);
          else {
            q.st = S(0x0c0d0e, M_PLAIN, .9f);
            q.quad({a, 0, .04f}, {a + 7, 0, .04f}, {a + 7, 4.6f, .04f}, {a, 4.6f, .04f});
            q.st = S(0xf5c518, M_METAL, .5f);
            for (float e : {a - .15f, a + 7}) q.bbox({e, 0, 0}, {e + .15f, 4.7f, .2f}, 16);
            q.bbox({a - .15f, 4.6f, 0}, {a + 7.15f, 4.8f, .2f}, 16);
            float c = a + 3.5f;
            q.st = S(0xd4d6d8, M_CARPAINT, .35f);
            q.bbox({c - 1.27f, .4f, 0}, {c + 1.27f, 3.3f, .5f}, 16);
            q.st = S(0x161c20, M_CARPAINT, .1f);
            q.bbox({c - 1.15f, 1.3f, .5f}, {c + 1.15f, 2.72f, .53f}, 16);
            q.st = S(i & 1 ? 0x1f4fae : 0xb0301c, M_CARPAINT, .4f);
            q.bbox({c - 1.27f, .9f, .5f}, {c + 1.27f, 1.18f, .52f}, 16);
            decal(q, {c - .9f, 2.84f, .52f}, {1.8f, 0, 0}, {0, .36f, 0},
                  {twBus[2].x, lerp(twBus[2].y, twBus[2].w, .08f + (i % 5) * .175f), twBus[2].z, lerp(twBus[2].y, twBus[2].w, .24f + (i % 5) * .175f)}, .2f);
            q.st = S(0xfff0d0, M_GLOW, .4f, .3f);
            for (float e : {-.9f, .9f}) q.bbox({c + e - .17f, .62f, .5f}, {c + e + .17f, .82f, .53f}, 16);
          }
          decal(q, {a + 8.2f, 2.4f, .06f}, {2.4f, 0, 0}, {0, 1.17f, 0}, twBus[i % 3], .07f);
        }
      }
    }
    for (auto &w : wWalls(up)) {
      if (w.n.z > .5f)
        wTruss(w, .5f, w.w - .5f, L2 + .2f, RN + .2f, 9.6f, nr, .35f);
      else {
        wTruss(w, .5f, w.w - .5f, L2 + .2f, RN + 6.8f, 9.6f, nr);
      }
    }
    WWall n = wFace(up, {0, -1}), e = wFace(up, {1, 0});
    wBoard(e, e.w * .5f - 15, L2 - 1.6f, 30, 3.8f, twName[2], .16f, nr, 1.7f);
    wBoard(n, n.w - 46, L2 - 1.6f, 30, 3.8f, twName[2], .16f, nr, 1.7f);
    wBoard(n, 18, 8.4f, 18, 9, twWide[1], .08f, nr, 1.8f);
    wBoard(n, 60, 8.4f, 18, 9, twWide[0], .08f, nr, 1.8f, 10);
    wBoard(e, 4, 8.4f, 15, 7.5f, twWide[7], .08f, nr, 1.8f);
    Poly pent = wRect(108, 150, zN0 + 3, zN0 + 17);
    wMass(pent, RN, RN + 7, S(0x7a6a58, M_BRICK, .9f, 0, .5f), 61, nr);
    wName(wFace(pent, {0, 1}), 21, RN + 4.4f, 2, twName[2], .1f);
    parapet({x0, CURB + RN, zN1}, {172, CURB + RN, zN1});
    parapet({196, CURB + RN, zN1}, {204, CURB + RN, zN1});
    parapet({218, CURB + RN, zN1}, {x1, CURB + RN, zN1});
    parapet({x0, CURB + RN, zN0}, {x0, CURB + RN, zN1});
    parapet({x1, CURB + RN, zN0}, {x1, CURB + RN, zN1});
    parapet({x0, CURB + RN, zN0}, {x1, CURB + RN, zN0});
    stalls(156, 200, zN0 + 1.5f, 5, CURB + RN);
    stalls(216, 248, zN0 + 1.5f, 5, CURB + RN);
    stalls(110, 160, 432, 5, CURB + RN);
    post(160, 420, CURB + RN);
    post(238, 420, CURB + RN);
    post(200, 404, CURB + RN);
    post(120, 440, CURB + RN);
    wSlope({211, CURB + RN, zN1 - .1f}, {211, CURB + R1, zS0 + .1f}, 7, deck, side, SF_ASPHALT, nr, .7f);
    for (float s : {-7.f, 7.f}) parapet({211 + s, CURB + RN, zN1}, {211 + s, CURB + R1, zS0});
    m.st = S(0x6a4a34, M_METAL, .55f, 0, .15f);
    for (float s : {-7.3f, 7.3f})
      for (int i = 0; i < 2; i++) wBeam(m, {211 + s, CURB + RN - (i ? .4f : 5), zN1}, {211 + s, CURB + R1 - (i ? 5.6f : .6f), zS0}, .22f, .3f);
    if (nr) {
      for (float x : {125.f, 151.f, 176.f}) parapet({x, CURB + RN, 414}, {x, CURB + RN, 424});
      ledge({222, CURB + RN, 432}, {232, CURB + RN + .45f, 433.2f}, conc, SF_CONCRETE, "Roof Ledge", conc, false);
      wLamp({x1 + 6, 6, 420}, {1.1f, 1.2f, 1.7f}, 24);
      wLamp({210, 6, zN0 - 4}, {1.2f, 1.2f, 1.6f}, 22);
      for (float x : {120.f, 160.f, 200.f, 240.f}) wLamp({x, 5.6f, 453}, {1.1f, 1.2f, .9f}, 16);
      m.st = S(0xf4fff0, M_GLOW, .5f, .25f);
      for (float x = 106; x < 250; x += 12) m.bbox({x, CURB + L2 - .55f, 446.6f}, {x + 3, CURB + L2 - .45f, 446.9f});
      prop(PR_CONE, {184, CURB + RN, 440}, 0);
      prop(PR_SHELTER, {120, CURB, 446.6f}, PI);
      prop(PR_SHELTER, {166, CURB, 446.6f}, PI);
    }
    return;
  }
  // south wing: ramps at the west end, the hall at the east
  const float xh = 172;
  Poly lo = wRect(xh, x1, 467.5f, zS1), up = wRect(xh, x1, zS0, zS1), arm = wRect(x0, xh, zS0, 485);
  padPoly(up, CURB + R1 + .01f, deck, Finish(), 0);
  padPoly(arm, CURB + R1 + .01f, deck, Finish(), 0);
  Poly hall = wRect(197, x1, 467.5f, zS1);
  for (auto &w : wWalls(hall)) {
    MB q = wAt(w);
    q.st = side;
    q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, L2, 0}, {0, L2, 0});
    q.st = louv;
    q.quad({0, L2, 0}, {w.w, L2, 0}, {w.w, R1, 0}, {0, R1, 0});
    if (w.n.x > .5f || w.n.z > .5f) wGlass(w, 1, w.w - 1, 5, nr, 4.4f);
  }
  m.st = side;
  m.quad({x0, CURB + R1 - .9f, zS0}, {x1, CURB + R1 - .9f, zS0}, {x1, CURB + R1 - .9f, 467.5f}, {x0, CURB + R1 - .9f, 467.5f});
  m.quad({x0, CURB + R1 - .9f, 467.5f}, {197, CURB + R1 - .9f, 467.5f}, {197, CURB + R1 - .9f, 485}, {x0, CURB + R1 - .9f, 485});
  m.quad({xh, CURB + R1 - .9f, 485}, {197, CURB + R1 - .9f, 485}, {197, CURB + R1 - .9f, zS1}, {xh, CURB + R1 - .9f, zS1});
  if (nr) {
    solidPoly(hall, 0, CURB + R1, SF_ASPHALT);
    solidBox({x0, CURB + R1 - .9f, zS0}, {x1, CURB + R1, 485}, SF_ASPHALT);
    solidBox({xh, CURB + R1 - .9f, 485}, {x1, CURB + R1, zS1}, SF_ASPHALT);
  }
  for (auto &w : wWalls(wRect(x0, x1, zS0, zS1))) {
    bool west = w.n.x < -.5f, south = w.n.z > .5f;
    if (west)
      wTruss(w, .5f, w.w - 36, L2 + .2f, R1 + .2f, 9.6f, nr, .5f);
    else if (south) {
      wTruss(w, .5f, 71, 7.4f, R1 + .2f, 9.6f, nr, .5f);
      wTruss(w, 71, w.w - .5f, L2 + .2f, R1 + 6.8f, 9.6f, nr);
    } else if (w.n.x > .5f)
      wTruss(w, .5f, w.w - .5f, L2 + .2f, R1 + 6.8f, 9.6f, nr);
    else
      wTruss(w, .5f, w.w - .5f, L2 + .8f, R1 + .2f, 9.6f, nr, .35f);
    if (w.n.x > .5f) {
      wBoard(w, w.w * .5f - 15, L2 - 1.6f, 30, 3.8f, twName[2], .16f, nr, 1.7f);
      wBoard(w, w.w * .5f - 12, 10.5f, 24, 9.5f, twWide[0], .1f, nr, 1.8f, 13);
    }
  }
  // way up: east along the south side, round on the middle level, back west, round again and onto the roof
  const float za = 511.7f, zb = 495.4f, hw = 7.6f;
  Finish rd = S(0x74726e, M_ASPHALT, .9f);
  wSlope({x0 + .3f, CURB, za}, {x0 + 67, CURB + L2, za}, hw, rd, side, SF_ASPHALT, nr);
  m.st = side;
  m.bbox({x0 + 67, 0, 485}, {197, CURB + L2, zS1}, 6);
  padPoly(wRect(x0 + 67, 197, 485, zS1), CURB + L2 + .01f, rd, Finish(), 0);
  if (nr) solidBox({x0 + 67, 0, 485}, {197, CURB + L2, zS1}, SF_ASPHALT);
  wSlope({xh, CURB + L2, zb}, {119, CURB + R1, zb}, hw, rd, side, SF_ASPHALT, nr);
  padPoly(wRect(x0, 119, 484.9f, 503.4f), CURB + R1 + .01f, deck, Finish(), 0);
  m.st = side;
  m.quad({119, 0, 503.4f}, {x0, 0, 503.4f}, {x0, CURB + R1, 503.4f}, {119, CURB + R1, 503.4f});
  m.quad({x0, 0, 485}, {x0, 0, 503.4f}, {x0, CURB + R1, 503.4f}, {x0, CURB + R1, 485});
  m.quad({x0, 0, 467.5f}, {x0, 0, 485}, {x0, CURB + R1, 485}, {x0, CURB + R1, 467.5f});
  m.quad({197, 0, 467.5f}, {x0, 0, 467.5f}, {x0, CURB + R1, 467.5f}, {197, CURB + R1, 467.5f});
  m.quad({x0, 0, 485}, {xh, 0, 485}, {xh, CURB + R1, 485}, {x0, CURB + R1, 485});
  if (nr) {
    solidBox({x0, 0, 484.9f}, {119, CURB + R1, 503.6f}, SF_ASPHALT);
    solidBox({x0, 0, 467.5f}, {197, CURB + R1, 485}, SF_ASPHALT);
  }
  parapet({x0 + 1, CURB + .1f, zS1 - .4f}, {x0 + 67, CURB + L2, zS1 - .4f});
  parapet({x0 + 67, CURB + L2, zS1 - .4f}, {197, CURB + L2, zS1 - .4f});
  parapet({x0, CURB + R1, 503.4f}, {119, CURB + R1, 503.4f});
  parapet({x0, CURB + R1, zS0}, {x0, CURB + R1, 503.4f});
  parapet({119, CURB + R1, 503.4f}, {166, CURB + L2 + .8f, 503.4f});
  parapet({xh, CURB + R1, 485.2f}, {121, CURB + R1, 485.2f});
  parapet({xh, CURB + R1, 485.2f}, {xh, CURB + R1, zS1});
  parapet({xh, CURB + R1, zS1 - .4f}, {x1, CURB + R1, zS1 - .4f});
  parapet({x1, CURB + R1, zS0}, {x1, CURB + R1, zS1});
  parapet({x0, CURB + R1, zS0}, {178, CURB + R1, zS0});
  parapet({190, CURB + R1, zS0}, {204, CURB + R1, zS0});
  parapet({218, CURB + R1, zS0}, {x1, CURB + R1, zS0});
  Poly pent = wRect(222, 246, 496, 512);
  wMass(pent, R1, R1 + 6, S(0x7a6a58, M_BRICK, .9f, 0, .5f), 62, nr);
  wBoard(wFace(pent, {0, -1}), 1, R1 + .8f, 12, 5, twWide[4], .08f, nr, .3f);
  stalls(196, 220, 514.8f, 5, CURB + R1);
  stalls(222, 248, 470, 5, CURB + R1);
  stalls(104, 166, 464.5f, 5, CURB + R1);
  // the gap: a plywood and scaffold kicker on the edge of the roof, pointing across 41st Street at the other wing
  Finish ply = S(0xb8905c, M_PLY, .55f), wd = S(0x7c5c38, M_WOOD, .8f);
  wSlope({184, CURB + R1, 471.6f}, {184, CURB + R1 + 1.15f, zS0 - .4f}, 3.2f, ply, wd, SF_WOOD, nr, 0);
  if (!nr) return;
  m.st = S(0xf0641a, M_METAL, .5f);
  for (float s : {-1.f, 1.f}) {
    for (float z : {463.f, 467.f}) m.cyl({184 + s * 3.4f, CURB + R1, z}, {184 + s * 3.4f, CURB + R1 + 2.4f, z}, .04f, .04f, 6);
    m.cyl({184 + s * 3.4f, CURB + R1 + 2.3f, 463}, {184 + s * 3.4f, CURB + R1 + 2.3f, 467}, .04f, .04f, 6);
  }
  for (float s : {-1.f, 1.f}) sign({184 + s * 5.4f - 1, CURB + R1 + 1.1f, 463.4f}, {2, 0, 0}, {0, .97f, 0}, twWork[s > 0 ? 0 : 1], .03f, {1, 1, 1}, true);
  for (int i = 0; i < 5; i++)
    for (float s : {-1.f, 1.f}) prop(PR_CONE, {184 + s * (4.2f - i * .1f), CURB + R1, 474 + i * 3.f}, 0);
  m.st = S(0x5a5e60, M_METAL, .5f, 0, .4f);
  for (float z : {484.f, zb + 7.9f, zS1 - 1.2f})
    for (float x = 124; x < xh; x += 12) {
      if (z > 484.5f && z < 504) continue;
      m.bbox({x - .25f, CURB + L2, z - .25f}, {x + .25f, CURB + R1 - .9f, z + .25f});
    }
  sign({x0 - .1f, CURB + 4.6f, za - 4}, {0, 0, 8}, {0, 1.6f, 0}, twWork[3], .1f, {1, 1, 1}, true);
  sign({x0 - .1f, CURB + 6.4f, za - 2}, {0, 0, 4}, {0, 1.5f, 0}, twWork[2], .05f, {1, 1, 1}, true);
  m.st = S(0x6a4a34, M_METAL, .55f, 0, .15f);
  m.bbox({x0 - .06f, CURB + 4.3f, za - hw - .3f}, {x0 + .3f, CURB + 8.2f, za + hw + .3f});
  for (float s : {-1.f, 1.f}) {
    m.bbox({x0 - .2f, CURB, za + s * (hw + .1f) - .25f}, {x0 + .3f, CURB + 8, za + s * (hw + .1f) + .25f});
    solidBox({x0 - .2f, 0, za + s * (hw + .25f) - .25f}, {x0 + .3f, CURB + 8, za + s * (hw + .25f) + .25f}, SF_METAL);
  }
  solidBox({x0 - .1f, CURB + 4.3f, za - hw}, {x0 + .3f, CURB + 8.2f, za + hw}, SF_METAL);
  post(210, 480, CURB + R1);
  post(180, 508, CURB + R1);
  post(140, 473, CURB + R1);
  post(110, 494, CURB + R1);
  for (vec3 q : {vec3{186, L2 + 5, 500}, vec3{130, 6, 512}, vec3{x1 + 6, 6, 492}, vec3{84, 6.5f, 507}, vec3{100, 6, 511.7f}})
    wLamp(q, {1.8f, 1.7f, 1.4f}, 22);
  m.st = S(0xf4fff0, M_GLOW, .5f, .25f);
  for (float z = 488; z < 518; z += 6) m.bbox({180, CURB + R1 - 1.02f, z}, {190, CURB + R1 - .92f, z + .3f});
  ledge({226, CURB + R1, 488}, {238, CURB + R1 + .45f, 489.2f}, conc, SF_CONCRETE, "Roof Ledge", conc, false);
  pipeRail({200, CURB + R1 + .42f, 488}, {212, CURB + R1 + .42f, 488}, .036f, S(0xf2c21a, M_METAL, .35f), "Roof Bar", 3, true);
  for (int i = 0; i < 4; i++)
    if (i != 2) wCoach({205.f + i * 4.4f, CURB + R1, 510.6f}, i == 3 ? PI / 2 : -PI / 2, i & 1 ? 0x1f4fae : 0xb0301c);
  prop(PR_GARBAGE, {x1 - 2, CURB + R1, 466}, 1);
}
