// GRIDLOCK '02 - the layout of the old block

#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "map/layout.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"

// ---- the layout -------------------------------------------------------------
void Kit::line(float x0, float z0, float x1, float z1, float w, unsigned c, float y) {
  MB m = mb();
  m.st = S(c, M_PAINT, .7f);
  vec3 a{x0, y, z0}, b{x1, y, z1}, d = norm(b - a), n{-d.z * w * .5f, 0, d.x * w * .5f};
  m.quad(a + n, b + n, b - n, a - n);
}

void Kit::ground_() {
  MB m = mb();
  Finish sw = S(0xb4aca0, M_SIDEWALK, .9f), cb = S(0xa09a92, M_STONE, .8f, 0, 1);
  auto walk = [&](vec3 a, vec3 b, bool col = true) {
    m.st = sw;
    m.quad({a.x, CURB, b.z}, {b.x, CURB, b.z}, {b.x, CURB, a.z}, {a.x, CURB, a.z});
    m.st = cb;
    m.quad({a.x, 0, b.z}, {b.x, 0, b.z}, {b.x, CURB, b.z}, {a.x, CURB, b.z});
    m.quad({b.x, 0, a.z}, {a.x, 0, a.z}, {a.x, CURB, a.z}, {b.x, CURB, a.z});
    m.quad({b.x, 0, b.z}, {b.x, 0, a.z}, {b.x, CURB, a.z}, {b.x, CURB, b.z});
    m.quad({a.x, 0, a.z}, {a.x, 0, b.z}, {a.x, CURB, b.z}, {a.x, CURB, a.z});
    if (col) solidBox({a.x, 0, a.z}, {b.x, CURB, b.z}, SF_CONCRETE);
  };
  walk({-80, 0, -70}, {80, 0, -6});
  walk({-80, 0, 6}, {-52, 0, 70}, false);
  walk({-46.5f, 0, 6}, {-44, 0, 70}, false);
  walk({-52, 0, 6}, {-46.5f, 0, 7}, false);
  walk({-52, 0, 8.6f}, {-46.5f, 0, 70}, false);
  solidBox({-80, 0, 6}, {-44, CURB, 70}, SF_CONCRETE);
  walk({44, 0, 6}, {80, 0, 70});
  walk({-44, 0, 6}, {44, 0, 11});
  walk({-44, 0, 45}, {44, 0, 70});
  m.st = S(0x8a8078, M_PAVER, .85f);
  m.quad({-44, CURB, 45}, {0, CURB, 45}, {0, CURB, 11}, {-44, CURB, 11});
  m.st = S(0x3a3a3c, M_ASPHALT);
  m.quad({0, CURB, 45}, {44, CURB, 45}, {44, CURB, 11}, {0, CURB, 11});
  solidBox({-44, 0, 11}, {44, CURB, 46}, SF_CONCRETE);
  for (float x = -72; x < 72; x += 5) line(x, 0, x + 2.6f, 0, .13f, 0xe8b52a);
  for (float z : {-3.95f, 3.95f})
    for (float x = -70; x < 70; x += 6.2f) line(x, z - .5f, x, z + .5f, .09f, 0xe8e6de);
  float y = CURB + .004f;
  line(3, 13, 41, 13, .06f, 0xe8e6de, y);
  line(3, 36, 41, 36, .06f, 0xe8e6de, y);
  line(3, 13, 3, 36, .06f, 0xe8e6de, y);
  line(41, 13, 41, 36, .06f, 0xe8e6de, y);
  line(22, 13, 22, 36, .06f, 0xe8b52a, y);
  for (int i = 0; i < 28; i++) {
    float a = TAU * i / 28, b = TAU * (i + 1) / 28;
    line(22 + cosf(a) * 3.6f, 25 + sinf(a) * 3.6f, 22 + cosf(b) * 3.6f, 25 + sinf(b) * 3.6f, .07f, 0xe8b52a, y);
  }
}

void Kit::plaza() {
  const float T = CURB + 7 * .18f;
  Finish brick = S(0x8a3f2c, M_BRICK, .9f), stone = S(0x9d978e, M_STONE, .8f, 0, .6f), cap = S(0xb9b3a8, M_STONE, .55f, 0, 1);
  MB m = mb();
  // upper terrace with brick face
  auto deck = [&](float x0, float x1, float z0, float z1) {
    m.st = brick;
    m.quad({x0, 0, z0 + 0.f}, {x0, 0, z0}, {x0, T, z0}, {x0, T, z0});
    m.quad({x1, CURB, z0}, {x0, CURB, z0}, {x0, T, z0}, {x1, T, z0});
    m.st = S(0x7d7a74, M_PAVER, .85f);
    m.quad({x0, T, z1}, {x1, T, z1}, {x1, T, z0}, {x0, T, z0});
  };
  deck(-44, -6, 31, 45);
  m.st = brick;
  m.quad({-6, CURB, 45}, {-6, CURB, 31}, {-6, T, 31}, {-6, T, 45});
  solidBox({-44, 0, 31}, {-6, T, 46}, SF_CONCRETE);
  m.st = cap;
  for (auto e : {vec2{-44, -40.6f}, vec2{-31.4f, -27}, vec2{-10, -6}}) m.bbox({e.x, T - .1f, 30.92f}, {e.y, T + .012f, 31.35f});
  // seven stairs, hubba ledges, handrail
  for (int i = 0; i < 7; i++) {
    float z1 = 31 - i * .34f, h = T - (i + 1) * .18f;
    if (i < 6) {
      m.st = stone;
      m.bbox({-40, 0, z1 - .34f}, {-32, h, z1});
      m.st = S(0xc8a83a, M_PLAIN, .8f);
      m.bbox({-39.9f, h - .02f, z1 - .345f}, {-32.1f, h + .003f, z1 - .29f});
      solidBox({-40, 0, z1 - .34f}, {-32, h, z1}, SF_CONCRETE);
    }
  }
  for (float x : {-40.35f, -31.65f}) {
    float za = 28.4f, zb = 31.6f, ya = CURB + .42f, yb = T + .42f, hw = .3f;
    m.st = stone;
    for (float s : {-1.f, 1.f}) {
      vec3 a{x + s * hw, 0, za}, b{x + s * hw, 0, zb}, c{x + s * hw, yb, zb}, d{x + s * hw, ya, za};
      if (s < 0)
        m.quad(a, b, c, d);
      else
        m.quad(b, a, d, c);
    }
    m.quad({x + hw, 0, za}, {x - hw, 0, za}, {x - hw, ya, za}, {x + hw, ya, za});
    m.quad({x - hw, 0, zb}, {x + hw, 0, zb}, {x + hw, yb, zb}, {x - hw, yb, zb});
    m.st = cap;
    m.quad({x - hw - .03f, ya + .01f, za}, {x + hw + .03f, ya + .01f, za}, {x + hw + .03f, yb + .01f, zb}, {x - hw - .03f, yb + .01f, zb});
    solid(SOL_WEDGE, {x, 0, (za + zb) * .5f}, {(zb - za) * .5f, 0, hw}, PI / 2, 0, ya, yb, SF_CONCRETE, true);
    for (float s : {-1.f, 1.f}) rail({{x + s * hw, yb + .01f, zb}, {x + s * hw, ya + .01f, za}}, SF_CONCRETE, "Hubba Ledge");
  }
  pipeRail({-36, T + .72f, 32.1f}, {-36, T + .72f, 31.2f}, .035f, S(0xb4b8bc, M_METAL, .3f, 0, .9f), nullptr, 2);
  rails.pop_back();
  pipeRail({-36, T + .72f, 31.2f}, {-36, CURB + .68f, 28.3f}, .035f, S(0xb4b8bc, M_METAL, .3f, 0, .9f), nullptr, 1.5f);
  rails.pop_back();
  rail({{-36, T + .72f, 32.1f}, {-36, T + .72f, 31.2f}, {-36, CURB + .68f, 28.3f}}, SF_METAL, "Seven-Stair Handrail");
  // the brick banks
  {
    float x0 = -27, x1 = -10, z0 = 27.4f;
    m.st = brick;
    m.quad({x1, CURB, z0}, {x0, CURB, z0}, {x0, T, 31}, {x1, T, 31});
    m.st = cap;
    for (float x : {x0, x1}) m.bbox({x - .12f, 0, 30.7f}, {x + .12f, T + .02f, 31});
    for (float s : {x0, x1}) {
      uint32_t i = m.vert({s, 0, z0}, {s == x0 ? -1.f : 1.f, 0, 0}, {0, 0});
      m.st = brick;
      m.vert({s, 0, 31}, {s == x0 ? -1.f : 1.f, 0, 0}, {3.6f, 0});
      m.vert({s, T, 31}, {s == x0 ? -1.f : 1.f, 0, 0}, {3.6f, T});
      m.tri(i, i + 1, i + 2);
    }
    solid(SOL_WEDGE, {(x0 + x1) * .5f, 0, (z0 + 31) * .5f}, {(31 - z0) * .5f, 0, (x1 - x0) * .5f}, PI / 2, 0, CURB, T, SF_BRICK);
  }
  ledge({-30.9f, T, 31.4f}, {-27.4f, T + .4f, 32.0f}, stone, SF_CONCRETE, "Terrace Ledge", cap);
  ledge({-9.6f, T, 31.4f}, {-6.3f, T + .4f, 32.0f}, stone, SF_CONCRETE, "Terrace Ledge", cap);
  // access ramp at the east end with its rail
  {
    float x0 = -6, x1 = 5, z0 = 39, z1 = 43;
    m.st = S(0xa8a298, M_SIDEWALK, .9f);
    m.quad({x0, T, z1}, {x1, CURB, z1}, {x1, CURB, z0}, {x0, T, z0});
    m.st = brick;
    m.quad({x1, CURB, z0}, {x0, CURB, z0}, {x0, T, z0}, {x1, CURB, z0});
    solid(SOL_WEDGE, {(x0 + x1) * .5f, 0, (z0 + z1) * .5f}, {(x1 - x0) * .5f, 0, (z1 - z0) * .5f}, PI, 0, CURB, T, SF_CONCRETE);
    pipeRail({x0 + .2f, T + .6f, z0 + .12f}, {x1 - .3f, CURB + .62f, z0 + .12f}, .032f, S(0x2a6a9a, M_METAL, .4f), "Access Ramp Rail", 2.2f);
  }
  // fountain
  {
    vec3 c = fountain;
    float r0 = fountainR;
    const int N = 20;
    std::vector<vec3> ring;
    for (int i = 0; i < N; i++) {
      float a = TAU * i / N, b = TAU * (i + 1) / N, y = CURB + .46f;
      vec3 o0{c.x + cosf(a) * r0, 0, c.z + sinf(a) * r0}, o1{c.x + cosf(b) * r0, 0, c.z + sinf(b) * r0}, i0 = lerp(c, o0, 1 - .5f / r0),
                                                                                                         i1 = lerp(c, o1, 1 - .5f / r0);
      auto up = [](vec3 p, float y) { return vec3{p.x, y, p.z}; };
      m.st = stone;
      m.quad(up(o1, CURB), up(o0, CURB), up(o0, y - .07f), up(o1, y - .07f));
      m.quad(up(i0, CURB), up(i1, CURB), up(i1, y), up(i0, y));
      m.st = cap;
      vec3 e0 = lerp(c, o0, 1 + .04f / r0), e1 = lerp(c, o1, 1 + .04f / r0);
      m.quad(up(e1, y - .07f), up(e0, y - .07f), up(e0, y), up(e1, y));
      m.quad(up(e1, y), up(e0, y), up(i0, y), up(i1, y));
      vec3 md = (o0 + o1 + i0 + i1) * .25f;
      solid(SOL_BOX, md, {len(o1 - o0) * .5f, 0, .26f}, atan2f(o1.z - o0.z, o1.x - o0.x), 0, y, y, SF_CONCRETE, true);
      ring.push_back(up(o0, y));
    }
    rail(ring, SF_CONCRETE, "Fountain Ledge", true);
    m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
    m.cyl({c.x, fountainY - .01f, c.z}, {c.x, fountainY, c.z}, r0 - .48f, r0 - .48f, 40);
    m.st = stone;
    m.cyl({c.x, CURB, c.z}, {c.x, 1.05f, c.z}, .34f, .24f, 18);
    m.cyl({c.x, 1.05f, c.z}, {c.x, 1.3f, c.z}, .3f, 1.25f, 28, false);
    m.st = cap;
    m.cyl({c.x, 1.3f, c.z}, {c.x, 1.36f, c.z}, 1.28f, 1.28f, 28, false);
    m.st = S(0x2a6a70, M_WATER, .05f, 0, .6f);
    m.cyl({c.x, 1.31f, c.z}, {c.x, 1.33f, c.z}, 1.2f, 1.2f, 28);
    m.st = stone;
    m.cyl({c.x, 1.33f, c.z}, {c.x, 1.7f, c.z}, .16f, .1f, 14);
    solid(SOL_CYL, {c.x, 0, c.z}, {1.0f, 0, 1.0f}, 0, 0, 1.36f, 1.36f, SF_CONCRETE, true);
    emit.push_back({1, {c.x, 1.72f, c.z}});
  }
  planter({-43.4f, CURB, 12}, {-36.5f, CURB + .5f, 13.6f}, "Planter Ledge", 3);
  planter({-9.5f, CURB, 12}, {-2.8f, CURB + .5f, 13.6f}, "Planter Ledge", 4);
  ledge({-30, CURB, 11.9f}, {-23, CURB + .42f, 12.7f}, S(0x55504c, M_STONE, .5f, 0, 1), SF_CONCRETE, "Granite Ledge", S(0x6a6560, M_STONE, .35f, 0, 1));
  ledge({-42.6f, CURB, 17}, {-41.6f, CURB + .45f, 25}, S(0x55504c, M_STONE, .5f, 0, 1), SF_CONCRETE, "Granite Ledge", S(0x6a6560, M_STONE, .35f, 0, 1));
  slab({-34, CURB, 17}, {-27.5f, CURB + .20f, 19.8f}, S(0xa39c92, M_STONE, .7f, 0, 1), SF_CONCRETE);
  for (float z : {17.f, 19.8f}) rail({{-34, CURB + .2f, z}, {-27.5f, CURB + .2f, z}}, SF_CONCRETE, "Manual Pad");
  put(PR_BENCH, -39.6f, 14.7f, PI);
  put(PR_BENCH, -4.2f, 19.5f, -PI / 2);
  put(PR_BENCH, -29.3f, 37, PI / 2, 1.4f);
  put(PR_BENCH, -7.6f, 36.4f, -PI / 2, 1.4f);
  picnic(-37.6f, 42.6f, .06f);
  picnic(-28, 41.4f, -.1f);
  picnic(-12.6f, 42.1f, .05f);
  unsigned lf[] = {0xd99a1e, 0xc8761c, 0xb7a52a, 0xa8451c, 0x8a9a30};
  tree(-41.6f, 12.8f, 7.5f, lf[0], 1, false);
  tree(-38.2f, 12.8f, 6.8f, lf[1], 2, false);
  tree(-7.8f, 12.8f, 7.2f, lf[2], 3, false);
  tree(-4.4f, 12.8f, 6.5f, lf[0], 4, false);
  tree(-42, 42.8f, 8, lf[3], 5);
  tree(-33, 43, 8.5f, lf[0], 6);
  tree(-24, 42.8f, 7.8f, lf[1], 7);
  tree(-16, 43, 8.3f, lf[4], 8);
  tree(-9, 42.6f, 7.5f, lf[2], 9);
  put(PR_LAMP, -33, 12.2f, 0);
  put(PR_LAMP, -3.5f, 27, PI);
  put(PR_TRASH, -31.6f, 12.4f);
  put(PR_TRASH, -29.1f, 33.9f, 0, 1.4f);
  djSet(-9.6f, 22.66f, 1.21f);
  popTent(-9.6f, 22.66f, 1.21f);
  groundArt({-6.4f, CURB, 17.3f}, {4.2f, 0, 0}, {0, 0, -2.0f}, tChalk[0]);
  aFrame(-20.9f, 8.0f, .3f, tPosters[8]);
}

void Kit::park() {
  quarter(41.1f, 25, 0, 1.15f, 8.5f, 1.85f, .85f, "East Quarter Pipe");
  quarter(4.9f, 26, PI, 1.15f, 6, 1.6f, .7f, "West Quarter Pipe");
  MB m = mb();
  // funbox: ramp up, table with a ledge and a kinked rail, ramp down
  float by = CURB, h = .85f, z0 = 22.4f, z1 = 27.6f;
  m.st = S(0xb08a5a, M_PLY, .5f);
  m.quad({15.4f, by + .004f, z1}, {18.6f, by + h, z1}, {18.6f, by + h, z0}, {15.4f, by + .004f, z0});
  m.quad({18.6f, by + h, z1}, {25, by + h, z1}, {25, by + h, z0}, {18.6f, by + h, z0});
  m.quad({25, by + h, z1}, {28.4f, by + .004f, z1}, {28.4f, by + .004f, z0}, {25, by + h, z0});
  m.st = S(0x5c4028, M_WOOD, .8f);
  for (float z : {z0, z1}) {
    m.quad({15.4f, by, z}, {28.4f, by, z}, {25, by + h, z}, {18.6f, by + h, z});
  }
  solid(SOL_WEDGE, {17, 0, 25}, {1.6f, 0, 2.6f}, 0, 0, by, by + h, SF_WOOD);
  solidBox({18.6f, 0, z0}, {25, by + h, z1}, SF_WOOD, true);
  solid(SOL_WEDGE, {26.7f, 0, 25}, {1.7f, 0, 2.6f}, PI, 0, by, by + h, SF_WOOD);
  for (float z : {z0, z1})
    sign({z == z1 ? 19.f : 24.6f, by + .12f, z + (z == z1 ? .01f : -.01f)}, {z == z1 ? 5.6f : -5.6f, 0, 0}, {0, .62f, 0}, z == z1 ? tTags[2] : tTags[5]);
  ledge({18.9f, by + h, 26.9f}, {24.7f, by + h + .32f, 27.5f}, S(0x2b2f33, M_METAL, .5f, 0, .2f), SF_CONCRETE, "Funbox Ledge",
        S(0xb8bcc0, M_METAL, .3f, 0, .9f));
  {
    std::vector<vec3> k{{19.6f, by + h + .42f, 23.4f}, {24.8f, by + h + .42f, 23.4f}, {28.0f, by + .5f, 23.4f}};
    Finish rs = S(0xd8301f, M_METAL, .35f);
    pipeRail(k[0], k[1], .034f, rs, nullptr, 2.6f, true);
    rails.pop_back();
    pipeRail(k[1], k[2], .034f, rs, nullptr, 1.6f, true);
    rails.pop_back();
    rail(k, SF_METAL, "Kinked Rail");
  }
  pipeRail({16, by + .42f, 17}, {28, by + .42f, 17}, .034f, S(0xf2c21a, M_METAL, .35f), "Flat Bar", 3, true);
  slab({17, by, 31}, {25, by + .22f, 33.6f}, S(0xb08a5a, M_PLY, .5f), SF_WOOD);
  for (float z : {31.f, 33.6f}) {
    m.st = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
    m.bbox({17, by + .19f, z - .02f}, {25, by + .225f, z + .02f});
    rail({{17, by + .225f, z}, {25, by + .225f, z}}, SF_METAL, "Manual Pad");
  }
  kicker(32.4f, 17, PI, 1.2f, 1.1f, .55f, by);
  for (float z : {21.4f, 27.0f}) sign({2.34f, by + .18f, z}, {0, 0, 3.4f}, {0, 1.3f, 0}, z < 24 ? tTags[0] : tTags[7]);
  // hoop
  {
    m.X = mAt({40.6f, by, 38.4f}, PI / 2 + PI);
    m.st = S(0x3a4246, M_METAL, .5f);
    m.cyl({0, 0, 0}, {0, 3.2f, 0}, .07f, .07f, 10);
    m.cyl({0, 3.2f, 0}, {.9f, 3.4f, 0}, .05f, .05f, 8);
    m.st = S(0xeceae4, M_PLAIN, .5f);
    m.box({.95f, 3.5f, 0}, {.03f, .53f, .9f});
    m.st = S(0xd8481f, M_METAL, .5f);
    m.box({.985f, 3.3f, 0}, {.006f, .23f, .3f});
    for (int i = 0; i < 16; i++) {
      float a = TAU * i / 16, b = TAU * (i + 1) / 16;
      m.cyl({1.25f + cosf(a) * .23f, 3.05f, sinf(a) * .23f}, {1.25f + cosf(b) * .23f, 3.05f, sinf(b) * .23f}, .01f, .01f, 5, false);
      m.st = S(0xd8d8d0, M_CLOTH);
      m.cyl({1.25f + cosf(a) * .23f, 3.05f, sinf(a) * .23f}, {1.25f + cosf(b) * .14f, 2.65f, sinf(b) * .14f}, .005f, .005f, 4, false);
      m.st = S(0xd8481f, M_METAL, .5f);
    }
    m.X = mat4();
    solid(SOL_CYL, {40.6f, 0, 38.4f}, {.1f, 0, .1f}, 0, 0, 3, 3, SF_METAL, true);
  }
  fence({9, by, 38.6f}, {38, by, 38.6f}, 3.2f);
  fence({12, by, 11.6f}, {21, by, 11.6f}, 3.2f);
  fence({27, by, 11.6f}, {43.5f, by, 11.6f}, 3.2f);
  picnic(33, 43.7f, 0);
  put(PR_DUMPSTER, 26, 42.6f, PI);
  put(PR_DUMPSTER, 23, 42.6f, PI);
  put(PR_LAMP, 30, 11.2f, PI / 2);
  tree(12, 41.5f, 8, 0xc8761c, 21);
  tree(18, 41.8f, 7.6f, 0xd99a1e, 22);
  tree(37, 41.8f, 7.2f, 0xa8451c, 23);
}

// Plywood on pallets with angle-iron edges: a manual pad for the street.
void Kit::streetPad(float x0, float x1, float z0, float z1) {
  MB m = mb();
  m.st = S(0x8d6a40, M_WOOD, .8f);
  for (float x = x0 + .1f; x < x1 - .1f; x += .62f) m.bbox({x, 0, z0 + .06f}, {x + .10f, .09f, z1 - .06f});
  for (float z : {z0 + .06f, (z0 + z1) * .5f - .05f, z1 - .16f}) m.bbox({x0 + .06f, .02f, z}, {x1 - .06f, .08f, z + .10f});
  slab({x0, .09f, z0}, {x1, .15f, z1}, S(0xb08a5a, M_PLY, .5f), SF_WOOD, true);
  solidBox({x0, 0, z0}, {x1, .15f, z1}, SF_WOOD, true);
  for (float z : {z0, z1}) {
    m.st = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
    m.bbox({x0, .115f, z - .015f}, {x1, .154f, z + .015f});
    rail({{x0, .154f, z}, {x1, .154f, z}}, SF_METAL, "Pallet Pad");
  }
}

void Kit::puddles() {
  R.pud = {{fountain.x, fountain.z, .001f, 1},
           {10.5f, -2.6f, 3.7f, .62f},
           {24, -5.0f, 13, .055f},
           {-23, 3.6f, 1.9f, .5f},
           {-7, -3.4f, 1.5f, .6f},
           {45, 2.9f, 2.2f, .5f},
           {-47, 3.1f, 1.8f, .55f},
           {14.5f, 4.6f, 1.5f, .4f},
           {-13.2f, 22.8f, 1.2f, .8f},
           {33, 28.8f, 1.7f, .7f},
           {60, 2.2f, 1.6f, .6f}};
}

void Kit::street() {
  for (float x : {-66.f, -44.f, -21.f, 3.f, 27.f, 49.f, 68.f}) put(PR_LAMP, x, -6.45f, PI / 2);
  for (float x : {-60.f, -40.f, -12.f, 16.f, 40.f, 62.f}) put(PR_LAMP, x, 6.45f, -PI / 2);
  hydrant(10, -6.7f, PI / 2);
  put(PR_HYDRANT, -55, 6.7f);
  put(PR_HYDRANT, 57, 6.7f);
  put(PR_MAILBOX, -6, -6.75f, PI / 2);
  put(PR_MAILBOX, 37, 6.8f, -PI / 2);
  for (int i = 0; i < 4; i++) put(newsKind(i), -9.3f + i * .55f, -6.75f, PI / 2);
  for (int i = 0; i < 3; i++) put(newsKind(i + 1), 46.2f + i * .55f, 6.8f, -PI / 2);
  for (vec2 p : {vec2{-37.3f, -6.8f}, vec2{21.6f, -6.8f}, vec2{60, -6.8f}, vec2{-19, 6.9f}, vec2{34.6f, 6.9f}, vec2{-1, 6.9f}}) put(PR_TRASH, p.x, p.y);
  put(PR_PHONE, -3.2f, -6.8f, PI / 2 + PI);
  put(PR_PHONE, 24, -6.9f, PI / 2 + PI);
  put(PR_PHONE, -30, 7, PI / 2);
  tree(-57, -7.2f, 7.5f, 0xb7a52a, 31);
  tree(-34.5f, -7.4f, 7, 0xd99a1e, 32);
  tree(14.5f, -7.3f, 7.6f, 0xc8761c, 33);
  tree(33, -7.3f, 6.8f, 0xd99a1e, 34);
  tree(56, -7.3f, 7.4f, 0x8a9a30, 35);
  tree(-66, 7.4f, 7, 0xc8761c, 36);
  tree(66, 7.4f, 7.2f, 0xb7a52a, 37);
  // the street line, west to east: quarter, pad, kicker over the table, bar, gap, kicker to barrier, box, pad, quarter
  quarter(-67.2f, .4f, PI, 1.15f, 2.6f, 1.5f, .6f, "West Barricade Quarter", 0);
  streetPad(-59.6f, -54.4f, -.6f, 1.4f);
  kicker(-48.3f, .8f, 0, 1.1f, 1.1f, .5f);
  picnic(-44, .8f, 0);
  pipeRail({-28, .36f, 1.2f}, {-19, .36f, 1.2f}, .034f, S(0x2f8fd0, M_METAL, .35f), "Street Bar", 3, true);
  kicker(-9, .3f, 0, 1.3f, 1.25f, .72f);
  kicker(-1.5f, .3f, PI, 1.3f, 1.25f, .72f);
  put(PR_CONE, -5.6f, .9f, 0, 0);
  put(PR_CONE, -5.2f, -.3f, 0, 0);
  put(PR_CONE, -4.9f, .3f, 0, 0);
  kicker(13.4f, 2.4f, 0, 1.1f, 1.0f, .5f);
  jersey(19, 2.4f, 0, 4, 0xb8b2a6, 0);
  jersey(23, 2.4f, 0, 4, 0xb8b2a6, 2);
  {
    float y = rails.back().p[0].y;
    rails.pop_back();
    rails.pop_back();
    rail({{17, y, 2.4f}, {25, y, 2.4f}}, SF_CONCRETE, "Jersey Barrier");
  }
  ledge({36, 0, .6f}, {43, .42f, 1.3f}, S(0x2f6a4a, M_PLY, .7f), SF_WOOD, "DIY Box", S(0xb8bcc0, M_METAL, .3f, 0, .9f));
  streetPad(50.4f, 56, -.6f, 1.4f);
  quarter(67.2f, .4f, 0, 1.15f, 2.6f, 1.5f, .6f, "East Barricade Quarter", 0);
  {
    MB m = mb();
    m.st = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
    m.bbox({-22, CURB - .07f, -6.02f}, {-12, CURB + .004f, -5.985f});
    rail({{-22, CURB + .004f, -6.0f}, {-12, CURB + .004f, -6.0f}}, SF_METAL, "Steel Curb");
  }
  manhole(-14, -1.2f, true);
  manhole(31, -.8f, false);
  manhole(46.5f, -1.9f, true);
  steamStack(62.4f, -4.0f);
  for (int i = 0; i < 5; i++) put(PR_CONE, 62.4f + cosf(i * 1.25f + .5f) * 1.15f, -4.0f + sinf(i * 1.25f + .5f) * 1.15f, 0, 0);
  for (float x : {-70.4f, 70.4f})
    for (int i = 0; i < 4; i++) put(PR_SAWHORSE, x, -4.3f + i * 2.9f, PI / 2 + (i % 2 ? .05f : -.04f), 0);
  jersey(66.2f, -4.3f, .22f, 3, 0xf07818, -1);
  roadSign(59.6f, -3.1f, PI);
  subway(-52, -46.5f, 7.0f, 8.6f);
  put(PR_SHELTER, 51.5f, 7.6f, 0);
  put(PR_HOTDOG, -13.5f, 7.6f, 0);
  scaffold(-29.5f, -15.5f, -11, -7.3f);
  {  // loading dock with a steel edge, and a sloped cellar hatch
    Finish c = S(0x8a857c, M_STONE, .85f, 0, 1);
    slab({40, 0, -11.5f}, {50, 1.0f, -9.6f}, c, SF_CONCRETE);
    MB m = mb();
    m.st = S(0xd6a21c, M_METAL, .5f, 0, .3f);
    m.bbox({40, .94f, -9.63f}, {50, 1.01f, -9.57f});
    rail({{40, 1.01f, -9.6f}, {50, 1.01f, -9.6f}}, SF_METAL, "Loading Dock");
    for (float x : {41.5f, 45.f, 48.5f}) {
      m.st = S(0x18181a, M_RUBBER, .9f);
      m.bbox({x - .15f, .4f, -9.6f}, {x + .15f, .85f, -9.5f});
    }
    kicker(51.8f, -10.55f, PI, 1.8f, .95f, .86f, CURB);
    m.st = S(0x4a5254, M_METAL, .5f, 0, .5f);
    m.quad({26.2f, CURB + .02f, -9.7f}, {28.8f, CURB + .02f, -9.7f}, {28.8f, CURB + .62f, -11.4f}, {26.2f, CURB + .62f, -11.4f});
    m.st = S(0x2a2e30, M_METAL, .6f);
    m.quad({27.485f, CURB + .024f, -9.7f}, {27.515f, CURB + .024f, -9.7f}, {27.515f, CURB + .624f, -11.4f}, {27.485f, CURB + .624f, -11.4f});
    m.st = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
    for (float q : {27.25f, 27.75f}) m.cyl({q, CURB + .24f, -10.22f}, {q, CURB + .31f, -10.42f}, .014f, .014f, 5);
    m.st = S(0x8a857c, M_STONE);
    m.bbox({26.05f, 0, -11.5f}, {26.2f, CURB + .66f, -9.7f});
    m.bbox({28.8f, 0, -11.5f}, {28.95f, CURB + .66f, -9.7f});
    solid(SOL_WEDGE, {27.5f, 0, -10.55f}, {.85f, 0, 1.3f}, -PI / 2, 0, CURB, CURB + .62f, SF_METAL, true);
  }
  // kerb clutter, kept out of the walking lanes
  for (float x : {-63.4f, -56.f, -53.6f, -45.6f, -42.2f, -35.9f, -29.4f, 23.2f, 30.1f, 38.2f, 52.9f, 59.1f}) put(PR_METER, x, -6.25f, PI / 2);
  for (float x : {-67.2f, -61.f, -50.8f, 45.6f, 54.2f, 60.4f}) put(PR_METER, x, 6.25f, -PI / 2);
  put(PR_GARBAGE, -47.4f, -6.85f, 4);
  put(PR_GARBAGE, 31.0f, -6.85f, 8);
  put(PR_GARBAGE, 52.4f, -6.95f, 12);
  put(PR_GARBAGE, 29.8f, 7.0f, 15);
  put(PR_GARBAGE, -62.6f, 7.1f, 19);
  put(PR_BIKERACK, 18.2f, -6.98f, 0);
  put(PR_BIKERACK, -25.6f, 7.0f, 0);
  put(PR_BIKERACK, 5.5f, 7.0f, 0);
  sidewalkSale(9.6f, 7.0f, 0);
  couch(25.4f, 7.05f, 0);
  fruitStand(-2.2f, -10.42f, 2.6f);
  {
    MB m = mb();
    crate(m, {.9f, CURB, -11.05f}, .1f, 0x1f5fae, 2);
    crate(m, {.92f, CURB + .285f, -11.03f}, -.15f, 0xd8301f);
    crate(m, {1.32f, CURB, -11.0f}, .4f, 0xf2c21a);
    crate(m, {-7.3f, CURB, 23.9f}, .5f, 0xf2c21a);
    solidBox({.7f, 0, -11.25f}, {1.55f, CURB + .29f, -10.8f}, SF_WOOD, true);
  }
  gumball(24.0f, -11.1f, 0xd8301f);
  gumball(24.4f, -11.1f, 0x1f5fae);
  aFrame(12.4f, -10.5f, .1f, tPosters[5]);
  aFrame(-9.4f, -10.5f, -.1f, tPosters[10]);
  // overhead: banners, bulbs, pennants, and somebody's old sneakers
  const float N = -11.35f, SL = 6.45f, LY = 7.12f;
  auto cross_ = [&](float x, float w, vec4 uv, float h) {
    vec3 a{x, 7.9f, N}, b{x, LY, SL};
    wire({a, b}, .011f);
    vec3 d = (b - a) / (b.z - a.z), q = a + d * (-w * .5f - 1.2f - a.z);
    banner(q - vec3{0, h, 0}, d * w, h, uv);
    wire({a - vec3{0, h + .5f, 0}, q - vec3{0, h, 0}}, .008f);
    wire({q + d * w - vec3{0, h, 0}, b - vec3{0, h + .3f, 0}}, .008f);
  };
  cross_(-12, 9.0f, tBanner, 1.31f);
  cross_(40, 7.6f, tBanner2, 1.37f);
  for (auto &q : {vec4{-24, -12, 0, 1}, vec4{0, -12, 0, 1}, vec4{0, 16, 0, 1}, vec4{26, 16, 0, 1}, vec4{26, 40, 0, 1}, vec4{-24, -40, 0, 1}})
    stringLights({q.x, 9.0f, N}, {q.y, LY, SL}, .55f);
  stringLights({-12, LY, SL}, {-3.5f, LY, 27}, .7f);
  stringLights({-3.5f, LY, 27}, {-33, LY, 12.2f}, 1.3f);
  stringLights({30, LY, 11.2f}, {43.9f, 7.6f, 24}, .6f);
  pennants({8, 8.6f, N}, {16, LY - .2f, SL}, .5f, 1);
  pennants({52, 8.6f, N}, {40, LY - .2f, SL}, .5f, 2);
  pennants({-33, LY, 12.2f}, {-43.9f, 7.8f, 28}, .6f, 3);
  pennants({-3.5f, LY - .2f, 27}, {-9.5f, 6.4f, 44.9f}, .6f, 4);
  pennants({-46, 8.8f, N}, {-40, LY - .2f, SL}, .5f, 5);
  laundry({-43.0f, 8.6f, 34.5f}, {-37, 8.5f, 43.9f}, 3);
  laundry({43.2f, 8.4f, 36}, {37.4f, 8.5f, 43.9f}, 8);
  {
    auto w = sag({33, 8.8f, N}, {40, LY, SL}, .4f, 16);
    wire(w, .010f);
    sneakers(w[7], 0xf4f0e6, 1);
    sneakers(w[8], 0xb3141b, 2);
    auto v = sag({-35, 9.0f, N}, {-40, LY, SL}, .4f, 16);
    wire(v, .010f);
    sneakers(v[8], 0x1f5fae, 3);
  }
  for (float x : {-44.f, -21.f, 3.f, 27.f, 49.f}) polePennant(x, -6.45f, 4.1f, 1, (int)fabsf(x));
  for (float x : {-40.f, -12.f, 16.f, 62.f}) polePennant(x, SL, 4.1f, -1, (int)(fabsf(x) / 4));
  groundArt({2.6f, 0, -3.0f}, {0, 0, 3.8f}, {1.85f, 0, 0}, tChalk[1]);
}

void Kit::city() {
  const vec3 E{1, 0, 0}, S_{0, 0, 1};
  struct B {
    float w;
    BStyle b;
    std::vector<int> s;
  };
  std::vector<B> north = {
      {14, {0x8a4632, 0xb8a88c, M_BRICK, 4, 3.4f, 0, true, true}, {18, 9}},   {12, {0x5a3a30, 0xc8bca4, M_BRICK, 5, 3.0f, 0, true, false}, {-1, 4}},
      {16, {0xb9ae98, 0xd4cab4, M_STONE, 5, 3.2f, 2, false, true}, {13, 6}},  {15, {0x3f5a58, 0x7a9a94, M_PLAIN, 4, 3.0f, 1, false, false}, {3, 11}},
      {13, {0x9c5238, 0xcabfa4, M_BRICK, 5, 3.25f, 0, true, true}, {1, 15}},  {14, {0xc7a27a, 0xe0d2b4, M_BRICK, 4, 3.5f, 0, true, false}, {0, 2}},
      {14, {0x74382c, 0xb0a08a, M_BRICK, 6, 3.5f, 0, true, true}, {5, 16}},   {13, {0xcfc8b8, 0xe8e2d2, M_PLAIN, 4, 3.2f, 1, false, false}, {7, 12}},
      {14, {0x6a4438, 0x8c7c6a, M_BRICK, 4, 4.6f, 3, false, true}, {}},       {13, {0x935040, 0xc4b69c, M_BRICK, 5, 3.2f, 0, true, false}, {8, 14}},
      {12, {0xa89a84, 0xcabea6, M_STONE, 6, 3.0f, 2, false, false}, {19, 10}}};
  float x = -75;
  int sd = 11;
  for (auto &b : north) {
    building({x, CURB, -11.5f}, E, S_, b.w, b.b, b.s, sd++);
    x += b.w;
  }
  std::vector<B> rear = {{15, {0x7c4030, 0xb0a08a, M_BRICK, 2, 3.7f, 0, true, false}, {}},  {14, {0xb09a7c, 0xd0c4a8, M_BRICK, 3, 3.4f, 0, false, true}, {}},
                         {15, {0x5c3830, 0x9a8a76, M_BRICK, 2, 4.6f, 3, false, false}, {}}, {14, {0x94543c, 0xc4b69c, M_BRICK, 3, 3.4f, 0, true, true}, {}},
                         {16, {0x8a8276, 0xb4ac9c, M_STONE, 2, 3.2f, 2, false, false}, {}}, {14, {0x6e3a2e, 0xb0a08a, M_BRICK, 3, 3.4f, 0, true, false}, {}}};
  x = 44;
  for (auto &b : rear) {
    building({x, CURB, 45}, -E, -S_, b.w, b.b, b.s, sd++, 14);
    x -= b.w;
  }
  building({-44, CURB, 11}, -E, -S_, 16, {0x8a4a36, 0xc4b69c, M_BRICK, 3, 3.2f, 0, false, true}, {20, 21}, sd++, 34, 1);
  building({-60, CURB, 11}, -E, -S_, 15, {0xb4a68c, 0xd8ccb0, M_STONE, 4, 3.0f, 2, false, false}, {22, 17}, sd++, 34);
  building({75, CURB, 11}, -E, -S_, 15, {0x6a3c30, 0xb8a88c, M_BRICK, 3, 3.7f, 0, true, true}, {2, 9}, sd++, 34);
  building({60, CURB, 11}, -E, -S_, 16, {0x9c8a70, 0xc8bca4, M_BRICK, 3, 3.2f, 0, false, false}, {11, 3}, sd++, 34, 2);
  flanks();
  backs();
  {
    MB m = facade({0, CURB, -11.5f}, E, S_);
    struct Bs {
      float x;
      int k;
      unsigned e;
    };
    for (Bs b : {Bs{-17.5f, 0, 0xd8301f}, Bs{-5.4f, 5, 0xf28a30}, Bs{8.6f, 1, 0x1a7a3c}, Bs{22.6f, 3, 0x60c0ff}, Bs{49.5f, 6, 0xf5c518},
                 Bs{62.6f, 2, 0xff4060}, Bs{63.5f, 7, 0xd8301f}})
      bladeSign(m, b.x, 5.0f + (b.k == 3 ? 3.3f : 0), .92f, 3.25f, tBlade[b.k], b.e);
    decal(m, {.3f, 7.75f, 1.13f}, {2.6f, 0, 0}, {0, 1.36f, 0}, tFlag);
    MB s = facade({-44, CURB, 11}, -E, -S_);
    bladeSign(s, 7.9f, 5.0f, .92f, 3.25f, tBlade[4], 0xff3030);
  }
  billboard({-22, 11.04f, 48}, 13.5f, 6.4f, PI, 1, 3.2f);
  billboard({7.5f, 11.04f, 48}, 12.5f, 6.0f, PI, 0, 3.2f);
  billboard({29.5f, 17.64f, -14.3f}, 11, 5.3f, 0, 5, 3.f);
  billboard({-55, 20.94f, -14.3f}, 10.5f, 5.1f, 0, 3, 3.f);
}

// The two long party walls that frame the plaza and the park, facing west (x = 44) and east (x = -44).
void Kit::flanks() {
  MB m = facade({44, CURB, 11}, {0, 0, 1}, {-1, 0, 0});
  partyWall(m, 34, 0xb09a80, {"wb        wbw ", "wwbwpw        ", "wbwwbw        "}, 71);
  const float bk = .215f, cs = .075f;
  decal(m, {77 * bk, 98 * cs, .012f}, {79 * bk, 0, 0}, {0, 94 * cs, 0}, tGhost[0], .03f);
  decal(m, {26 * bk, 25 * cs, .012f}, {79 * bk, 0, 0}, {0, 69 * cs, 0}, tGraf, .055f);
  fireEscape(m, 2.75f, 6.6f, 7.6f, 2, 3.3f, 3);
  floods(m, 6.4f, 21.8f, 7.18f, 5);
  downpipe(m, .5f, 0, 15.1f);
  downpipe(m, 23.6f, 0, 15.1f);
  vine(m, 28.6f, 0, 5.6f, 7.4f, 460, 5);
  steelDoor(m, 24.4f, 0);
  barWindow(m, 1.3f, 1.3f, 1.5f, 1.2f, 3);
  decal(m, {3.1f, .5f, .012f}, {2.3f, 0, 0}, {0, .96f, 0}, tTags[3]);
  decal(m, {25.9f, .9f, .014f}, {2.6f, 0, 0}, {0, 1.1f, 0}, tTags[1]);
  MB w = facade({-44, CURB, 45}, {0, 0, -1}, {1, 0, 0});
  partyWall(w, 34, 0x96543f, {"w bw          ", "wbwwb         ", "bwwbw         "}, 83);
  decal(w, {77 * bk, 98 * cs, .012f}, {79 * bk, 0, 0}, {0, 94 * cs, 0}, tGhost[1], 0, {.86f, .86f, .86f});
  decal(w, {15.05f, 16 * cs, .012f}, {81 * bk, 0, 0}, {0, 67 * cs, 0}, tMural, 0, {.80f, .80f, .80f});
  fireEscape(w, 5.3f, 6.4f, 7.6f, 2, 3.3f, 9);
  downpipe(w, 14.3f, 0, 15.1f);
  downpipe(w, 33.5f, 0, 15.1f);
  vine(w, 9.6f, 1.26f, 4.4f, 6.4f, 420, 7);
  steelDoor(w, 3.4f, 1.26f);
  barWindow(w, 6.1f, 2.5f, 1.5f, 1.2f, 9);
  decal(w, {.5f, 1.7f, .012f}, {2.5f, 0, 0}, {0, 1.05f, 0}, tTags[6]);
  meters(w, 8.1f, 2.0f);
  // painted trunk-maker's sign on the tall tenement, above its neighbour's roof
  MB g = facade({9, CURB, -27.5f}, {0, 0, 1}, {-1, 0, 0});
  vec4 uv = tGhost[2];
  uv.x = lerp(uv.x, uv.z, 5 / 79.f);
  decal(g, {0, 236 * cs, .012f}, {74 * bk, 0, 0}, {0, 88 * cs, 0}, uv, .02f);
}

void Kit::floods(MB &m, float a, float b, float y, int n) {
  for (int i = 0; i < n; i++) {
    float x = lerp(a, b, (float)i / (n - 1));
    m.st = S(0x24282a, M_METAL, .5f);
    m.cyl({x, y, 0}, {x, y + .12f, .85f}, .018f, .018f, 5, false);
    m.cyl({x, y + .10f, .86f}, {x, y + .24f, .78f}, .15f, .06f, 10);
    m.st = S(0xffe2b0, M_GLOW, .5f, .5f);
    m.cyl({x, y + .09f, .865f}, {x, y + .10f, .86f}, .12f, .12f, 10);
  }
}

// Ground floors behind the terrace and the park: service doors, gates, barred windows, pipes, paint.
void Kit::backs() {
  const vec3 r{-1, 0, 0}, n{0, 0, -1};
  const float T = 1.26f;
  auto at = [&](float x) { return facade({x, CURB, 45}, r, n); };
  auto tag = [&](MB &m, float x, float y, float w, int k) { decal(m, {x, y, .013f}, {w, 0, 0}, {0, w * .417f, 0}, tTags[k & 7]); };
  auto post = [&](MB &m, float x, float y, int k, int c) {
    for (int i = 0; i < c; i++) decal(m, {x + i * .60f, y + (i * 7 % 3) * .03f, .012f}, {.57f, 0, 0}, {0, .79f, 0}, tPosters[(k + i) % 12]);
  };
  {
    MB m = at(44);
    rollGate(m, 1.0f, 0, 3.4f, 2.9f, tDock);
    steelDoor(m, 5.6f, 0);
    barWindow(m, 7.9f, 1.4f, 1.6f, 1.2f, 1);
    tag(m, 10.4f, .5f, 3.3f, 3);
    downpipe(m, 14.7f, 0, 11);
    meters(m, 7.9f, 2.95f);
  }
  {
    MB m = at(29);
    steelDoor(m, .7f, 0);
    barWindow(m, 3.0f, 1.5f, 1.6f, 1.1f, 2);
    tag(m, 5.3f, 1.55f, 3.6f, 5);
    rollGate(m, 9.8f, 0, 3.3f, 2.8f, tGate, 2);
  }
  {
    MB m = at(15);
    rollGate(m, .9f, 0, 3.7f, 3.1f, tDock);
    post(m, 5.2f, 1.1f, 6, 4);
    steelDoor(m, 8.0f, 0);
    tag(m, 9.7f, .9f, 3.6f, 0);
    downpipe(m, 14.7f, 0, 11);
  }
  {
    MB m = at(0);
    vine(m, .3f, .3f, 5.0f, 6.5f, 420, 21);
    steelDoor(m, 7.2f, T);
    barWindow(m, 9.0f, T + 1.2f, 1.6f, 1.1f, 4);
    tag(m, 11.0f, T + .5f, 2.7f, 1);
  }
  {
    MB m = at(-14);
    steelDoor(m, .8f, T);
    post(m, 2.5f, T + .9f, 3, 5);
    tag(m, 6.0f, T + .5f, 3.4f, 4);
    rollGate(m, 9.8f, T, 3.2f, 2.5f, tGate, 5);
    tag(m, 13.2f, T + 1.1f, 2.5f, 2);
  }
  {
    MB m = at(-30);
    downpipe(m, .3f, 0, 14);
    barWindow(m, 1.2f, T + 1.2f, 1.7f, 1.1f, 7);
    tag(m, 3.3f, T + .4f, 3.5f, 7);
    steelDoor(m, 7.4f, T);
    meters(m, 9.2f, T + 1.0f);
    post(m, 10.9f, T + .8f, 0, 4);
  }
  // warehouse behind the loading dock
  MB m = facade({36, CURB, -11.5f}, {1, 0, 0}, {0, 0, 1});
  steelDoor(m, .7f, 0);
  post(m, 2.2f, 1.1f, 0, 3);
  post(m, 2.2f, 1.95f, 5, 3);
  rollGate(m, 5.0f, .86f, 3.5f, 2.45f, tDock);
  rollGate(m, 9.4f, .86f, 3.5f, 2.45f, tGate, 1);
  decal(m, {7.1f, 3.72f, .02f}, {3.6f, 0, 0}, {0, .5f, 0}, tCrown);
  floods(m, 5.4f, 12.6f, 4.05f, 3);
  downpipe(m, 13.7f, 0, 17);
}
