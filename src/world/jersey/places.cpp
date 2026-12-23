// GRIDLOCK '02 - New Jersey: places with a name

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"
#include "world/river/bridge.h"

// ---- places with a name -----------------------------------------------------
void Kit::tollPlaza(const Rect &t, bool fine) {
  const float Y = NJ_Y, X = TOLL_X;
  if (!t.has(X, BR_Z)) return;
  MB m = mb();
  const Finish isl = S(0xb8b0a0, M_STONE, .85f, 0, 1);
  for (float o : {-17.1f, -11.5f, -6.1f, 0.f, 6.1f, 11.5f, 17.1f}) {
    float z = BR_Z + o;
    m.st = isl;
    m.bbox({X - 13, Y, z - .8f}, {X + 13, Y + .28f, z + .8f}, 4);
    if (fine) {
      solidBox({X - 13, Y - .2f, z - .8f}, {X + 13, Y + .28f, z + .8f}, SF_CONCRETE, true);
      for (float s : {-1.f, 1.f}) {
        rail({{X - 13, Y + .3f, z + s * .8f}, {X + 13, Y + .3f, z + s * .8f}}, SF_CONCRETE, "Toll Island");
        m.st = S(0xf2b01a, M_PLAIN, .5f);
        m.cyl({X + s * 12.3f, Y + .28f, z}, {X + s * 12.3f, Y + 1.25f, z}, .3f, .3f, 12);
        solid(SOL_CYL, {X + s * 12.3f, 0, z}, {.3f, 0, .3f}, 0, Y, Y + 1.25f, Y + 1.25f, SF_METAL, true);
      }
    }
    if (o == 0 || fabsf(o) > 17) {
      m.st = S(0x2c6a4a, M_METAL, .5f);
      m.cyl({X, Y, z}, {X, Y + 5.6f, z}, .22f, .22f, fine ? 10 : 5, false);
      if (fine) solid(SOL_CYL, {X, 0, z}, {.22f, 0, .22f}, 0, Y, Y + 5.6f, Y + 5.6f, SF_METAL, true);
      continue;
    }
    m.st = S(0x2c6a4a, M_METAL, .5f);
    m.bbox({X - 1.5f, Y + .28f, z - .62f}, {X + 1.5f, Y + 1.25f, z + .62f}, 4);
    m.st = S(0x24343a, M_METAL, .12f, 0, .85f);
    m.bbox({X - 1.42f, Y + 1.25f, z - .56f}, {X + 1.42f, Y + 2.3f, z + .56f}, 12);
    m.st = S(0x2c6a4a, M_METAL, .5f);
    m.bbox({X - 1.6f, Y + 2.3f, z - .7f}, {X + 1.6f, Y + 2.6f, z + .7f});
    m.cyl({X, Y + 2.6f, z}, {X, Y + 5.6f, z}, .16f, .16f, fine ? 8 : 4, false);
    if (fine) {
      solidBox({X - 1.5f, Y, z - .62f}, {X + 1.5f, Y + 2.6f, z + .62f}, SF_METAL);
      m.st = S(0xffd890, M_GLOW, .5f, .3f);
      m.box({X, Y + 2.24f, z}, {1.1f, .03f, .3f});
    }
  }
  m.st = S(0xe4e0d4, M_PLAIN, .6f);
  m.bbox({X - 6.5f, Y + 5.6f, BR_Z - 19.6f}, {X + 6.5f, Y + 6.7f, BR_Z + 19.6f});
  m.st = S(0x2c6a4a, M_PLAIN, .6f);
  m.bbox({X - 6.6f, Y + 5.55f, BR_Z - 19.7f}, {X + 6.6f, Y + 5.9f, BR_Z + 19.7f});
  if (fine) solidBox({X - 6.5f, Y + 5.6f, BR_Z - 19.6f}, {X + 6.5f, Y + 6.7f, BR_Z + 19.6f}, SF_METAL);
  for (int s = 0; s < 2; s++) {
    float x = X + (s ? -6.62f : 6.62f);
    sign({x, Y + 6.8f, BR_Z + (s ? -13.f : 13.f)}, {0, 0, s ? 26.f : -26.f}, {0, 1.6f, 0}, tRoad[2], .25f);
    m.st = S(0x2a2c30, M_METAL, .5f);
    m.box({X + (s ? -6.5f : 6.5f), Y + 7.6f, BR_Z}, {.08f, .84f, 13.1f});
  }
  if (!fine) return;
  for (float o : {-14.2f, -8.8f, -3.4f, 3.4f, 8.8f, 14.2f}) {
    bool w = o < 0;
    float x = X + (w ? 6.55f : -6.55f);
    sign({x + (w ? .02f : -.02f), Y + 4.75f, BR_Z + o + (w ? 1.3f : -1.3f)}, {0, 0, w ? -2.6f : 2.6f}, {0, .8f, 0}, tRoad[fabsf(o) < 5 ? 3 : 4], .4f);
    bool cash = fabsf(o) < 5;
    m.st = S(cash ? 0xff3018 : 0x18e060, M_GLOW, .5f, .8f);
    m.box({x, Y + 5.2f, BR_Z + o + (w ? -1.7f : 1.7f)}, {.05f, .16f, .16f});
    if (cash)
      prop(PR_TOLLARM, {X + (w ? -2.6f : 2.6f), Y + .28f, BR_Z + o + (w ? 1.95f : -1.95f)}, w ? PI : 0);
    else {
      vec3 q{X + (w ? -2.6f : 2.6f), Y + .28f, BR_Z + o + (w ? 1.95f : -1.95f)};
      m.st = S(0xf2b01a, M_METAL, .5f);
      m.box(q + vec3{0, .55f, 0}, {.16f, .55f, .16f});
      for (int i = 0; i < 8; i++) {
        m.st = S(i & 1 ? 0xf4f0e6 : 0xc81e1e, M_PLAIN, .5f);
        m.box(q + vec3{0, 1.2f + (i + .5f) * ARM_L / 8, 0}, {.03f, ARM_L / 16, .06f});
      }
    }
    m.st = S(0xfff0c8, M_GLOW, .5f, .25f);
    m.box({X, Y + 5.52f, BR_Z + o}, {3, .04f, .14f});
    for (int k = 0; k < 6; k++) {
      float q = X + (w ? 1 : -1) * (18.f + k * 1.3f);
      line(q, BR_Z + o - 1.6f, q, BR_Z + o + 1.6f, .28f, 0xe0dccf, Y + .012f);
    }
    line(X - 50, BR_Z + o + 2.7f, X - 15, BR_Z + o + 2.7f, .1f, 0xe0dccf, Y + .012f);
    line(X + 15, BR_Z + o + 2.7f, X + 50, BR_Z + o + 2.7f, .1f, 0xe0dccf, Y + .012f);
  }
  for (float s : {-1.f, 1.f})
    for (float q : {-1.f, 1.f}) line(X + s * 15, BR_Z + q * .3f, X + s * 60, BR_Z + q * .3f, .12f, 0xd8a81c, Y + .012f);
}

void Kit::tollArm() {
  MB m = mb();
  m.st = S(0xf2b01a, M_METAL, .5f);
  m.box({0, .55f, 0}, {.16f, .55f, .16f});
  for (int i = 0; i < 8; i++) {
    m.st = S(i & 1 ? 0xf4f0e6 : 0xc81e1e, M_PLAIN, .5f);
    float a = i * ARM_L / 8, b = (i + 1) * ARM_L / 8;
    m.box({0, .98f, -(a + b) * .5f}, {.03f, .06f, (b - a) * .5f});
  }
  solid(SOL_BOX, {0, 0, 0}, {.16f, 0, .16f}, 0, 0, 1.1f, 1.1f, SF_METAL, true);
  solid(SOL_BOX, {0, 0, -ARM_L * .5f}, {.05f, 0, ARM_L * .5f}, 0, .85f, 1.05f, 1.05f, SF_WOOD, true);
}

void Kit::gasStation(const Rect &t, vec3 c, bool fine) {  // canopy, four pumps, a small shop; the forecourt opens to the south and east
  if (!t.has(c.x, c.z)) return;
  const float y = c.y;
  MB m = mb();
  m.st = S(0x55565a, M_ASPHALT, .95f);
  m.quad({c.x - 20, y + .025f, c.z + 17}, {c.x + 20, y + .025f, c.z + 17}, {c.x + 20, y + .025f, c.z - 17}, {c.x - 20, y + .025f, c.z - 17});
  blk({c.x - 11, y + 4.8f, c.z - 2}, {c.x + 11, y + 5.9f, c.z + 12}, S(0xf0ece2, M_PLAIN, .5f), fine, SF_METAL, 0);
  m.st = S(0xd8301f, M_PLAIN, .5f);
  m.bbox({c.x - 11.1f, y + 5.1f, c.z - 2.1f}, {c.x + 11.1f, y + 5.5f, c.z + 12.1f});
  for (int s = 0; s < 2; s++) sign({c.x + (s ? 5.f : -5.f), y + 5.0f, c.z + (s ? -2.12f : 12.12f)}, {s ? -10.f : 10.f, 0, 0}, {0, .95f, 0}, tTown[0], .5f);
  for (float x : {-6.5f, 6.5f})
    for (float z : {1.5f, 8.5f}) {
      vec3 q{c.x + x, y, c.z + z};
      m.st = S(0xe0dcd0, M_METAL, .5f);
      m.box({q.x, y + 2.4f, q.z}, {.16f, 2.4f, .16f}, 12);
      if (fine) {
        m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
        m.bbox({q.x - 2.2f, y, q.z - .55f}, {q.x + 2.2f, y + .16f, q.z + .55f}, 4);
        solidBox({q.x - 2.2f, y, q.z - .55f}, {q.x + 2.2f, y + .16f, q.z + .55f}, SF_CONCRETE, true);
        for (float s : {-1.2f, 1.2f}) {
          m.st = S(0xd8301f, M_CARPAINT, .4f);
          m.box({q.x + s, y + .85f, q.z}, {.42f, .7f, .26f});
          m.st = S(0xf0ece2, M_PLAIN, .5f);
          m.box({q.x + s, y + 1.72f, q.z}, {.46f, .18f, .3f});
          m.st = S(0x90ff90, M_GLOW, .5f, .4f);
          for (float e : {-.265f, .265f}) m.box({q.x + s, y + 1.25f, q.z + e}, {.2f, .08f, .01f});
          m.st = S(0x17181a, M_RUBBER, .8f);
          m.tube(sag({q.x + s + .3f, y + 1.3f, q.z + .28f}, {q.x + s - .3f, y + 1.0f, q.z + .3f}, .5f, 8), .025f, 5);
          solidBox({q.x + s - .42f, y, q.z - .26f}, {q.x + s + .42f, y + 1.9f, q.z + .26f}, SF_METAL, true);
        }
      }
    }
  blk({c.x - 9, y, c.z - 15}, {c.x + 9, y + 3.9f, c.z - 7}, S(0xe8e4d8, M_PLAIN, .6f), fine);
  m.st = S(0xd8301f, M_PLAIN, .5f);
  m.bbox({c.x - 9.1f, y + 3.1f, c.z - 15.1f}, {c.x + 9.1f, y + 3.9f, c.z - 6.9f}, 4);
  sign({c.x - 5, y + 3.15f, c.z - 6.86f}, {10, 0, 0}, {0, .68f, 0}, tTown[1], .5f);
  m.st = S(0xffffff, M_WINDOW, .1f);
  m.quadUV({c.x - 8, y + .5f, c.z - 6.97f}, {c.x + 5, y + .5f, c.z - 6.97f}, {c.x + 5, y + 2.8f, c.z - 6.97f}, {c.x - 8, y + 2.8f, c.z - 6.97f},
           {400, .4f, 413, 2.7f});
  poleSign({c.x + 17, y, c.z + 13}, 0, 4, 3, tTown[2], 5.2f, fine);
  if (fine) {
    MB q = facade({c.x + 6, y, c.z - 7}, {1, 0, 0}, {0, 0, 1});
    steelDoor(q, .5f, 0);
    m.st = S(0x9ad0ff, M_PLAIN, .4f);
    m.bbox({c.x - 11.5f, y, c.z - 9}, {c.x - 9.4f, y + 1.8f, c.z - 7.8f}, 4);
    solidBox({c.x - 11.5f, y, c.z - 9}, {c.x - 9.4f, y + 1.8f, c.z - 7.8f}, SF_METAL, true);
    prop(PR_PHONE, {c.x + 12, y, c.z - 9}, PI / 2);
    prop(PR_TRASH, {c.x + 3, y, c.z - 5.6f});
    prop(PR_DUMPSTER, {c.x - 15, y, c.z - 13});
    m.st = S(0xffe8c0, M_GLOW, .5f, .5f);
    for (float x : {-6.f, 0.f, 6.f})
      for (float z : {2.f, 8.f}) m.box({c.x + x, y + 4.78f, c.z + z}, {.6f, .03f, .3f});
  }
}

void Kit::motel(const Rect &t, vec3 c, bool fine) {  // two storeys of doors round a pool, and a sign that can be read from the bridge
  if (!t.has(c.x, c.z)) return;
  const float y = c.y, W2 = 28, D2 = 8;
  MB m = mb();
  m.st = S(0x48484a, M_ASPHALT, .95f);
  m.quad({c.x - 34, y + .025f, c.z + 32}, {c.x + 34, y + .025f, c.z + 32}, {c.x + 34, y + .025f, c.z - 12}, {c.x - 34, y + .025f, c.z - 12});
  blk({c.x - W2, y, c.z - D2}, {c.x + W2, y + 6.2f, c.z}, S(0xe8d8b8, M_PLAIN, .8f), fine);
  blk({c.x - W2 - 8, y, c.z - D2}, {c.x - W2, y + 6.2f, c.z + 24}, S(0xe8d8b8, M_PLAIN, .8f), fine);
  m.st = S(0x2f7a86, M_PLAIN, .6f);
  m.bbox({c.x - W2 - 8.6f, y + 6.2f, c.z - D2 - .6f}, {c.x + W2 + .6f, y + 6.6f, c.z + 1.9f});
  m.bbox({c.x - W2 - 8.6f, y + 6.2f, c.z + 1.9f}, {c.x - W2 + 1.9f, y + 6.6f, c.z + 24.6f});
  m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
  m.bbox({c.x - W2, y + 2.95f, c.z}, {c.x + W2, y + 3.15f, c.z + 1.6f});
  m.bbox({c.x - W2, y + 2.95f, c.z + 1.6f}, {c.x - W2 + 1.6f, y + 3.15f, c.z + 24});
  if (fine) {
    solidBox({c.x - W2, y + 2.95f, c.z}, {c.x + W2, y + 3.15f, c.z + 1.6f}, SF_CONCRETE, true);
    solidBox({c.x - W2, y + 2.95f, c.z + 1.6f}, {c.x - W2 + 1.6f, y + 3.15f, c.z + 24}, SF_CONCRETE, true);
    auto bal = [&](vec3 a, vec3 b) {
      m.st = S(0x2f7a86, M_METAL, .5f);
      strut(m, a + vec3{0, 1, 0}, b + vec3{0, 1, 0}, .06f, .06f);
      strut(m, a + vec3{0, .5f, 0}, b + vec3{0, .5f, 0}, .04f, .04f);
      float L = len(b - a);
      for (float s = 0; s <= L; s += 3.5f) {
        vec3 p = lerp(a, b, s / L);
        m.cyl(p - vec3{0, 3.1f, 0}, p + vec3{0, 3.1f, 0}, .05f, .05f, 6, false);
      }
      rail({a + vec3{0, 1.04f, 0}, b + vec3{0, 1.04f, 0}}, SF_METAL, "Motel Balcony");
      vec3 d = b - a;
      solid(SOL_BOX, (a + b) * .5f, {len(d) * .5f, 0, .05f}, atan2f(d.z, d.x), a.y, a.y + 1, a.y + 1, SF_METAL, true);
    };
    bal({c.x - W2 + 1.6f, y + 3.15f, c.z + 1.6f}, {c.x + W2 - 4, y + 3.15f, c.z + 1.6f});
    bal({c.x - W2 + 1.6f, y + 3.15f, c.z + 1.6f}, {c.x - W2 + 1.6f, y + 3.15f, c.z + 24});
    vec3 a{c.x + W2 + 3.2f, y, c.z + .8f}, b{c.x + W2 - 2.8f, y + 3.15f, c.z + .8f};
    for (int i = 0; i < 15; i++) {
      vec3 p = lerp(a, b, (i + .5f) / 15);
      m.st = S(0xb8b0a0, M_STONE, .8f);
      m.box(p, {.21f, .06f, .75f});
    }
    slope(a, b, .75f, .1f, .05f, SF_CONCRETE, true);
  }
  for (int f = 0; f < 2; f++) {
    for (int i = 0; i < 12; i++) {
      float x = c.x - W2 + 3 + i * 4.4f;
      MB q = facade({x, y + f * 3.15f, c.z}, {1, 0, 0}, {0, 0, 1});
      if (fine) {
        q.st = S(i % 3 ? 0xd86a3a : 0x2f7a86, M_PLAIN, .6f);
        q.bbox({0, 0, 0}, {.95f, 2.1f, .05f}, 16);
      }
      q.st = S(0xffffff, M_WINDOW, .1f);
      q.quadUV({1.3f, .7f, .03f}, {3.4f, .7f, .03f}, {3.4f, 2.1f, .03f}, {1.3f, 2.1f, .03f}, {i * 3.1f + f * 50, .9f, i * 3.1f + 2.1f + f * 50, 2.3f});
    }
    for (int i = 0; i < 5; i++) {
      MB q = facade({c.x - W2, y + f * 3.15f, c.z + 22 - i * 4.4f}, {0, 0, -1}, {1, 0, 0});
      if (fine) {
        q.st = S(i % 3 ? 0xd86a3a : 0x2f7a86, M_PLAIN, .6f);
        q.bbox({0, 0, 0}, {.95f, 2.1f, .05f}, 16);
      }
      q.st = S(0xffffff, M_WINDOW, .1f);
      q.quadUV({1.3f, .7f, .03f}, {3.4f, .7f, .03f}, {3.4f, 2.1f, .03f}, {1.3f, 2.1f, .03f}, {i * 3.1f + f * 50 + 90, .9f, i * 3.1f + 92.1f + f * 50, 2.3f});
    }
  }
  m.st = S(0x3aa0c8, M_WATER, .06f);
  m.quad({c.x + 2, y + .05f, c.z + 26}, {c.x + 14, y + .05f, c.z + 26}, {c.x + 14, y + .05f, c.z + 19}, {c.x + 2, y + .05f, c.z + 19});
  m.st = S(0xe4dcc8, M_PAVER, .9f);
  m.quad({c.x - 1, y + .035f, c.z + 29}, {c.x + 17, y + .035f, c.z + 29}, {c.x + 17, y + .035f, c.z + 16}, {c.x - 1, y + .035f, c.z + 16});
  poleSign({c.x + 26, y, c.z + 27}, .0f, 7.5f, 5.6f, tTown[3], 7.5f, fine);
  if (!fine) return;
  Rng r(88);
  for (float x = c.x - 24; x < c.x + 24; x += 3)
    if (r.chance(.4f)) tinCar({x, y + .025f, c.z + 6}, PI / 2, r.chance(.8f) ? 1 : 3, carTint(r), true);
  fence({c.x - 1, y, c.z + 16}, {c.x + 17, y, c.z + 16}, 1.2f);
  fence({c.x + 17, y, c.z + 16}, {c.x + 17, y, c.z + 29}, 1.2f);
  rail({{c.x - 1, y + 1.22f, c.z + 16}, {c.x + 17, y + 1.22f, c.z + 16}}, SF_METAL, "Pool Fence");
  for (int i = 0; i < 4; i++) {
    m.st = S(i & 1 ? 0xf2efe8 : 0x2f7a86, M_CLOTH, .7f);
    m.box({c.x + 3 + i * 3.2f, y + .35f, c.z + 28}, {.35f, .04f, .9f});
  }
}

void Kit::diner(const Rect &t, vec3 c, bool fine) {  // stainless steel railway-car diner with neon bands
  if (!t.has(c.x, c.z)) return;
  const float y = c.y;
  MB m = mb();
  const float L = 12, D = 5.2f;
  m.st = S(0xb0a898, M_STONE, .8f, 0, .5f);
  m.bbox({c.x - L, y, c.z - D}, {c.x + L, y + .55f, c.z + D}, 4);
  m.st = S(0xc8ccd0, M_METAL, .22f, 0, .95f);
  m.bbox({c.x - L, y + .55f, c.z - D}, {c.x + L, y + 1.45f, c.z + D}, 12);
  m.st = S(0xffffff, M_WINDOW, .1f);
  auto W4 = [&](vec3 o, vec3 r, vec3 n, float w, float u) {
    MB q = facade(o, r, n);
    q.st = S(0xffffff, M_WINDOW, .1f);
    q.quadUV({0, 1.45f, 0}, {w, 1.45f, 0}, {w, 2.75f, 0}, {0, 2.75f, 0}, {u, 1, u + w, 2.3f});
    if (fine) {
      q.st = S(0xc8ccd0, M_METAL, .22f, 0, .95f);
      for (float x = 0; x <= w; x += w / roundf(w / 1.9f)) q.bbox({x - .07f, 1.45f, 0}, {x + .07f, 2.75f, .05f}, 16);
    }
  };
  W4({c.x - L, y, c.z + D}, {1, 0, 0}, {0, 0, 1}, L * 2, 500);
  W4({c.x + L, y, c.z - D}, {-1, 0, 0}, {0, 0, -1}, L * 2, 540);
  W4({c.x + L, y, c.z + D}, {0, 0, -1}, {1, 0, 0}, D * 2, 580);
  W4({c.x - L, y, c.z - D}, {0, 0, 1}, {-1, 0, 0}, D * 2, 600);
  m.st = S(0xc8ccd0, M_METAL, .22f, 0, .95f);
  m.bbox({c.x - L - .3f, y + 2.75f, c.z - D - .3f}, {c.x + L + .3f, y + 3.6f, c.z + D + .3f});
  m.st = S(0xb01c2c, M_PLAIN, .4f);
  m.bbox({c.x - L - .34f, y + 2.95f, c.z - D - .34f}, {c.x + L + .34f, y + 3.1f, c.z + D + .34f}, 12);
  m.st = S(0xff5080, M_GLOW, .5f, .7f);
  for (float q : {2.8f, 3.5f}) m.bbox({c.x - L - .37f, y + q, c.z - D - .37f}, {c.x + L + .37f, y + q + .05f, c.z + D + .37f}, 12);
  m.st = S(0xc8ccd0, M_METAL, .3f, 0, .8f);
  m.bbox({c.x - L + 1, y + 3.6f, c.z - D + 1}, {c.x + L - 1, y + 4.0f, c.z + D - 1}, 4);
  sign({c.x - 8, y + 3.7f, c.z + D + .3f}, {16, 0, 0}, {0, 2.0f, 0}, tTown[4], .8f);
  sign({c.x + L + .3f, y + 3.7f, c.z + 4.5f}, {0, 0, -9}, {0, 1.15f, 0}, tTown[4], .8f);
  blk({c.x - L - 6, y, c.z - D - 6}, {c.x + L, y + 3.4f, c.z - D}, S(0xd8d0c0, M_CORRUGATE, .7f), fine);
  {
    MB q = facade({c.x + L, y, c.z - D - 6}, {-1, 0, 0}, {0, 0, -1});
    sign({c.x + L - 3, y + .5f, c.z - D - 6.02f}, {-9.8f, 0, 0}, {0, 2.8f, 0}, tTown[30], .02f);
    if (fine) {
      q.st = S(0xb01c2c, M_PLAIN, .5f);
      q.bbox({0, 3.0f, 0}, {30, 3.25f, .05f}, 16);
      steelDoor(q, 16, 0);
      meters(q, 19, 1);
      for (float x : {21.f, 24.5f}) {
        q.st = S(0x9aa0a2, M_METAL, .4f, 0, .8f);
        q.bbox({x, 1.7f, 0}, {x + 1.3f, 2.5f, .35f}, 16);
        q.st = S(0x24282a, M_METAL, .6f);
        q.bbox({x + .1f, 1.8f, .35f}, {x + 1.2f, 2.4f, .37f}, 16);
      }
      m.st = S(0x9aa0a2, M_METAL, .4f, 0, .8f);
      for (float x : {-9.f, -2.f, 5.f}) {
        m.cyl({c.x + x, y + 3.4f, c.z - D - 3}, {c.x + x, y + 4.3f, c.z - D - 3}, .4f, .4f, 14);
        m.cyl({c.x + x, y + 4.3f, c.z - D - 3}, {c.x + x, y + 4.55f, c.z - D - 3}, .62f, .3f, 14);
      }
    }
  }
  if (fine) {
    solidBox({c.x - L - .3f, y, c.z - D - .3f}, {c.x + L + .3f, y + 3.7f, c.z + D + .3f}, SF_METAL);
    m.st = S(0xb0a898, M_STONE, .8f, 0, .5f);
    for (int i = 0; i < 3; i++) m.bbox({c.x - 1.6f, y, c.z + D}, {c.x + 1.6f, y + .55f * (i + 1) / 3, c.z + D + .35f * (3 - i)}, 4);
    solid(SOL_WEDGE, {c.x, 0, c.z + D + .52f}, {.52f, 0, 1.6f}, -PI / 2, y, y, y + .55f, SF_CONCRETE, true);
    prop(PR_NEWSBOX, {c.x + 3, y, c.z + D + 1.4f}, PI / 2);
    prop(PR_DUMPSTER, {c.x - L - 8, y, c.z - D - 3});
    prop(PR_BENCH, {c.x - 5, y, c.z + D + 1.2f}, 0);
  }
}

void Kit::carWash(const Rect &t, vec3 c, bool fine) {  // a tunnel one can really drive through, along x
  if (!t.has(c.x, c.z)) return;
  const float y = c.y;
  MB m = mb();
  const float L = 15;
  for (float s : {-1.f, 1.f}) {
    float a = c.z + s * 2.7f, b = c.z + s * 5.2f;
    blk({c.x - L, y, std::min(a, b)}, {c.x + L, y + 4.4f, std::max(a, b)}, S(s > 0 ? 0xf2f2ee : 0xe4ecf0, M_PLAIN, .5f), fine);
  }
  blk({c.x - L, y + 3.6f, c.z - 2.7f}, {c.x + L, y + 4.4f, c.z + 2.7f}, S(0xf2f2ee, M_PLAIN, .5f), fine, SF_CONCRETE, 0);
  m.st = S(0x1f5fb0, M_PLAIN, .5f);
  m.bbox({c.x - L - .1f, y + 3.7f, c.z - 5.3f}, {c.x + L + .1f, y + 4.3f, c.z + 5.3f}, 4);
  panes({c.x - L, y, c.z + 5.2f}, {1, 0, 0}, {0, 0, 1}, L * 2, 8, 1, 2.8f, 1.7f, 1, 3, 610);
  board({c.x + L + .12f, y + 4.4f, c.z + 6}, {0, 0, -12}, {0, 2.2f, 0}, tTown[5], .4f);
  board({c.x - 6, y + 4.4f, c.z + 5.3f}, {12, 0, 0}, {0, 2.2f, 0}, tTown[5], .4f);
  for (float s : {-1.f, 1.f}) {
    m.st = S(0x2a2c30, M_METAL);
    m.box({c.x + s * 6, y + 5.4f, c.z + 5.2f}, {.05f, 1.1f, .05f});
  }
  if (!fine) return;
  for (float x : {-9.f, -4.f, 1.f, 6.f})
    for (float s : {-1.f, 1.f}) {
      m.st = S((int)x & 1 ? 0x2a6ad0 : 0xd03a3a, M_CLOTH, .9f);
      m.cyl({c.x + x, y + .3f, c.z + s * 2.2f}, {c.x + x, y + 2.8f, c.z + s * 2.2f}, .55f, .55f, 12);
    }
  m.st = S(0x2a6ad0, M_CLOTH, .9f);
  for (float x : {-13.5f, 12.f})
    for (float z = -2.5f; z < 2.6f; z += .32f) m.box({c.x + x, y + 2.5f, c.z + z}, {.02f, 1.1f, .14f});
  m.st = S(0x8a9092, M_METAL, .4f);
  m.box({c.x, y + .03f, c.z - 1.6f}, {L, .03f, .06f});
}

// Row of shops under one roof, facing +z, with an arcade in front.
void Kit::stripMall(const Rect &t, vec3 c, float w, bool fine) {
  if (!t.has(c.x, c.z)) return;
  const float y = c.y, D = 18;
  MB m = mb();
  blk({c.x - w * .5f, y, c.z - D}, {c.x + w * .5f, y + 5.4f, c.z}, S(0xc8b498, M_STONE, .9f, 0, .5f), fine);
  m.st = S(0x8a4a38, M_PLAIN, .7f);
  m.bbox({c.x - w * .5f - .3f, y + 3.6f, c.z}, {c.x + w * .5f + .3f, y + 5.9f, c.z + 3.4f});
  if (fine) solidBox({c.x - w * .5f - .3f, y + 3.6f, c.z}, {c.x + w * .5f + .3f, y + 5.9f, c.z + 3.4f}, SF_CONCRETE, true);
  int n = 7;
  float bw = w / n;
  for (int i = 0; i < n; i++) {
    float x = c.x - w * .5f + i * bw;
    MB q = facade({x, y, c.z}, {1, 0, 0}, {0, 0, 1});
    q.st = S(0xffffff, M_WINDOW, .1f);
    q.quadUV({.5f, .4f, .04f}, {bw - 2.2f, .4f, .04f}, {bw - 2.2f, 3.1f, .04f}, {.5f, 3.1f, .04f}, {i * 31.f + 700, .4f, i * 31.f + 700 + bw - 2.7f, 3.1f});
    sign({x + bw * .08f, y + 3.9f, c.z + 3.44f}, {bw * .84f, 0, 0}, {0, bw * .84f * .16f, 0}, tTown[8 + i], .45f);
    if (fine) {
      q.st = S(0x3a4a50, M_METAL, .4f);
      q.bbox({bw - 1.7f, 0, 0}, {bw - .6f, 2.5f, .06f}, 16);
      m.st = S(0xd8ccb4, M_STONE, .85f, 0, 1);
      m.bbox({x - .25f, y, c.z + 2.7f}, {x + .25f, y + 3.6f, c.z + 3.2f}, 12);
      solidBox({x - .25f, y, c.z + 2.7f}, {x + .25f, y + 3.6f, c.z + 3.2f}, SF_CONCRETE, true);
      if (i % 2)
        prop(PR_TRASH, {x + 1.2f, y, c.z + 2.2f});
      else
        prop(PR_BENCH, {x + bw * .4f, y, c.z + 1.0f}, 0);
      m.st = S(0x9a9f9f, M_METAL, .5f);
      m.box({x + bw * .5f, y + 5.9f, c.z - 8}, {1.1f, .55f, .9f});
    }
  }
  if (fine) {
    m.st = S(0xb8b0a0, M_SIDEWALK, .9f);
    m.bbox({c.x - w * .5f, y, c.z}, {c.x + w * .5f, y + .14f, c.z + 3.6f}, 4);
    solidBox({c.x - w * .5f, y, c.z}, {c.x + w * .5f, y + .14f, c.z + 3.6f}, SF_CONCRETE);
    rail({{c.x - w * .5f, y + .15f, c.z + 3.6f}, {c.x + w * .5f, y + .15f, c.z + 3.6f}}, SF_CONCRETE, "Mall Curb");
    for (int i = 0; i < 3; i++) prop(PR_DUMPSTER, {c.x - w * .3f + i * w * .3f, y, c.z - D - 1.6f});
  }
}

// Two- and three-storey brick shops shoulder to shoulder. o: left end of the front, r: along the front, n: toward the street.
void Kit::mainStreet(const Rect &t, vec3 o, vec3 r, vec3 n, float L, int seed, bool fine) {
  Rng g(seed);
  float s = 0;
  int k = 0;
  while (s < L - 5) {
    float w = std::min(L - s, g.r(8, 11.5f));
    int fl = 2 + g.i(2), sty = g.i(4);
    unsigned c = oneOf({0x8a4a38, 0xa8785a, 0x6a4a42, 0xb8a080}, sty);
    vec3 a = o + r * s, mid = a + r * (w * .5f) - n * 6;
    s += w;
    k++;
    if (!t.has(mid.x, mid.z)) {
      continue;
    }
    float h = 4.2f + (fl - 1) * 3.4f;
    vec3 p1 = a + r * (w - .02f), p2 = p1 - n * 15.f, p3 = a - n * 15.f;
    auto wallq = [&](vec3 u, vec3 v, Finish f) {
      MB m = mb();
      m.st = f;
      m.quad(u, v, v + vec3{0, h, 0}, u + vec3{0, h, 0});
    };
    Finish br = S(c, M_BRICK, .9f, 0, .6f);
    if (fine) {
      MB m = facade(a, r, n);
      m.st = br;
      m.quad({0, 4.2f, 0}, {w, 4.2f, 0}, {w, h, 0}, {0, h, 0});
      storefront(m, .2f, w - .4f, (seed + k * 5) % 21, 4.0f, 0xd8ccb0, g, g.chance(.15f));
    } else {
      wallq(a, p1, br);
      MB m = facade(a, r, n);
      decal(m, {.5f, 3.0f, .05f}, {w - 1, 0, 0}, {0, 1, 0}, tShop[shopArt((seed + k * 5) % 21)], .2f);
      m.st = S(0x24343a, M_METAL, .1f, 0, .8f);
      m.quad({.6f, .5f, .04f}, {w - .6f, .5f, .04f}, {w - .6f, 2.8f, .04f}, {.6f, 2.8f, .04f});
    }
    wallq(p1, p2, br);
    wallq(p2, p3, br);
    wallq(p3, a, br);
    panes(a + vec3{0, 4.2f, 0}, r, n, w, (int)(w / 2.6f), fl - 1, 1.15f, 1.8f, .85f, 3.4f, seed + k, fine ? 0xd8ccb0 : 0);
    panes(p2, r * -1.f, n * -1.f, w, 3, fl, 1.1f, 1.6f, 1, 3.4f, seed + k + 40);
    MB m = mb();
    m.st = S(0x55504a, M_ROOF, .95f);
    vec3 u{0, h, 0};
    m.quad(a + u, p1 + u, p2 + u, p3 + u);
    {
      MB q = facade(a, r, n);
      q.st = S(sty & 1 ? 0xc8bfa8 : c, M_STONE, .8f, 0, 1);
      q.bbox({0, h - .5f, -.2f}, {w, h + .55f, .3f});
    }
    if (fine) {
      vec3 lo{std::min({a.x, p1.x, p2.x, p3.x}), a.y - .3f, std::min({a.z, p1.z, p2.z, p3.z})},
          hi{std::max({a.x, p1.x, p2.x, p3.x}), a.y + h, std::max({a.z, p1.z, p2.z, p3.z})};
      solidBox(lo, hi, SF_BRICK);
      if (g.chance(.3f)) {
        vec3 q = mid + vec3{0, h, 0};
        waterTower(q, .8f);
      }
    }
  }
}

void Kit::church(const Rect &t, vec3 c, bool fine) {  // brown stone, a square tower with a green spire on the street side
  if (!t.has(c.x, c.z)) return;
  const float y = c.y;
  MB m = mb();
  const Finish br = S(0x7a5a46, M_STONE, .95f, 0, .6f), tr = S(0xb8a88c, M_STONE, .85f, 0, 1);
  blk({c.x - 26, y, c.z - 9}, {c.x + 8, y + 9, c.z + 9}, br, fine);
  roof2(m, c.x - 26, c.x + 8, c.z - 9, c.z + 9, y + 9, 9, true, .5f, S(0x3c4a4a, M_ROOF, .9f));
  m.st = br;
  m.quad({c.x + 8, y + 9, c.z + 9}, {c.x + 8, y + 9, c.z - 9}, {c.x + 8, y + 18, c.z}, {c.x + 8, y + 18, c.z});
  m.quad({c.x - 26, y + 9, c.z - 9}, {c.x - 26, y + 9, c.z + 9}, {c.x - 26, y + 18, c.z}, {c.x - 26, y + 18, c.z});
  blk({c.x + 4, y, c.z + 9}, {c.x + 11, y + 23, c.z + 16}, br, fine);
  m.st = tr;
  m.bbox({c.x + 3.7f, y + 22.4f, c.z + 8.7f}, {c.x + 11.3f, y + 23.2f, c.z + 16.3f});
  m.st = S(0x4f8a72, M_ROOF, .8f);
  lathe(m, {c.x + 7.5f, y + 23.2f, c.z + 12.5f}, {0, 1, 0}, {{4.6f, 0}, {.08f, 17}}, 8);
  m.st = S(0xd8b04a, M_METAL, .3f, 0, .9f);
  m.box({c.x + 7.5f, y + 41.2f, c.z + 12.5f}, {.07f, 1.2f, .07f});
  m.box({c.x + 7.5f, y + 41.6f, c.z + 12.5f}, {.07f, .07f, .55f});
  m.st = S(0x1c2226, M_PLAIN, .9f);
  for (float s : {-1.f, 1.f}) {
    m.box({c.x + 7.5f + s * 3.52f, y + 19, c.z + 12.5f}, {.02f, 2, 1});
    m.box({c.x + 7.5f, y + 19, c.z + 12.5f + s * 3.52f}, {1, 2, .02f});
  }
  for (int s = 0; s < 2; s++) {
    MB q = facade({s ? c.x + 6 : c.x - 25, y, c.z + (s ? -9.02f : 9.02f)}, {s ? -1.f : 1.f, 0, 0}, {0, 0, s ? -1.f : 1.f});
    for (int i = 0; i < 6; i++) {
      float x = 1.5f + i * 5;
      if (!s && i > 4) continue;
      q.st = tr;
      if (fine) q.bbox({x - .2f, 1.8f, 0}, {x + 1.9f, 7.2f, .06f}, 16);
      static const unsigned gc[] = {0x8a2a3a, 0x2a4a8a, 0x3a7a4a, 0xc89a2a};
      for (int j = 0; j < 4; j++) {
        q.st = S(gc[(i + j) & 3], M_GLOW, .3f, .06f);
        q.quad({x, 2 + j * 1.25f, .08f}, {x + 1.7f, 2 + j * 1.25f, .08f}, {x + 1.7f, 3.2f + j * 1.25f, .08f}, {x, 3.2f + j * 1.25f, .08f});
      }
    }
  }
  m.st = S(0x7a3a8a, M_GLOW, .3f, .1f);
  {
    MB q = facade({c.x + 8.05f, y + 10.5f, c.z}, {0, 0, -1}, {1, 0, 0});
    q.st = tr;
    q.cyl({0, 1.5f, 0}, {0, 1.5f, .1f}, 2.7f, 2.7f, fine ? 24 : 10);
    q.st = S(0x3a4aa0, M_GLOW, .3f, .08f);
    q.cyl({0, 1.5f, .1f}, {0, 1.5f, .14f}, 2.3f, 2.3f, fine ? 24 : 10);
  }
  if (!fine) return;
  for (float s : {-1.f, 1.f}) solid(SOL_WEDGE, {c.x - 9, 0, c.z + s * 4.5f}, {4.5f, 0, 17}, s > 0 ? -PI / 2 : PI / 2, y + 9, y + 9, y + 18, SF_WOOD);
  m.st = S(0x4a2c1c, M_WOOD, .7f);
  m.box({c.x + 8.05f, y + 2.2f, c.z}, {.08f, 1.7f, 1.4f});
  for (int i = 0; i < 5; i++) {
    m.st = tr;
    m.bbox({c.x + 8, y, c.z - 4}, {c.x + 8 + .36f * (5 - i), y + .16f * (i + 1), c.z + 4}, 4);
  }
  solid(SOL_WEDGE, {c.x + 8.9f, 0, c.z}, {.9f, 0, 4}, PI, y, y, y + .8f, SF_CONCRETE, true);
  for (float s : {-4.f, 4.f}) {
    ledge({c.x + 8, y, c.z + s - .25f}, {c.x + 10.2f, y + .95f, c.z + s + .25f}, br, SF_CONCRETE, "Church Steps", tr, false);
  }
  poleSign({c.x + 15, y, c.z - 7}, PI / 2, 2.8f, 1.5f, tTown[16], .9f, true);
}

void Kit::townTower(vec3 c, bool fine) {  // municipal water tower with the town's name
  MB m = mb();
  m.st = S(0xa8bcc0, M_PLAIN, .55f);
  const float h = 27, R0 = 8.2f;
  int s = fine ? 28 : 12;
  lathe(m, {c.x, c.y + h, c.z}, {0, 1, 0},
        {{.8f, -5.5f}, {4, -4.6f}, {7, -2.2f}, {R0, 0}, {R0, 0}, {R0, 8}, {R0, 8}, {6.5f, 10.4f}, {3.4f, 12}, {.1f, 12.7f}}, s);
  m.cyl({c.x, c.y, c.z}, {c.x, c.y + h - 5, c.z}, .85f, .85f, fine ? 12 : 5, false);
  m.st = S(0x8fa4a8, M_METAL, .5f);
  for (int i = 0; i < 6; i++) {
    float a = TAU * i / 6;
    vec3 d{cosf(a), 0, sinf(a)};
    vec3 b = c + d * 9.6f, u = c + d * (R0 - .2f) + vec3{0, h, 0};
    m.cyl(b, u, .42f, .36f, fine ? 8 : 4, false);
    if (fine) solid(SOL_CYL, b, {.45f, 0, .45f}, 0, c.y, c.y + h, c.y + h, SF_METAL, true);
    float a2 = TAU * (i + 1) / 6;
    vec3 d2{cosf(a2), 0, sinf(a2)};
    for (float k : {.33f, .66f}) {
      vec3 p = lerp(b, u, k), q = lerp(c + d2 * 9.6f, c + d2 * (R0 - .2f) + vec3{0, h, 0}, k);
      m.cyl(p, q, .12f, .12f, 5, false);
      if (fine) {
        vec3 q0 = lerp(c + d2 * 9.6f, c + d2 * (R0 - .2f) + vec3{0, h, 0}, k - .33f);
        m.cyl(p, q0, .04f, .04f, 4, false);
      }
    }
  }
  m.cyl({c.x, c.y + h - .1f, c.z}, {c.x, c.y + h + .1f, c.z}, R0 + 1, R0 + 1, s);
  for (int f = 0; f < 2; f++) {
    const int N = fine ? 14 : 6;
    float a0 = f ? PI : 0;
    m.st = S(0xffffff, M_SIGN, .7f);
    for (int i = 0; i < N; i++) {
      float u0 = (float)i / N, u1 = (i + 1.f) / N, w = 2.5f, a = a0 + w * .5f - w * u0, b = a0 + w * .5f - w * u1;
      vec4 uv = tTown[17];
      float R1 = R0 + .05f;
      m.quadUV({c.x + cosf(a) * R1, c.y + h + 1.6f, c.z + sinf(a) * R1}, {c.x + cosf(b) * R1, c.y + h + 1.6f, c.z + sinf(b) * R1},
               {c.x + cosf(b) * R1, c.y + h + 6.4f, c.z + sinf(b) * R1}, {c.x + cosf(a) * R1, c.y + h + 6.4f, c.z + sinf(a) * R1},
               {lerp(uv.x, uv.z, u0), uv.y, lerp(uv.x, uv.z, u1), uv.w});
    }
  }
  m.st = S(0xff3020, M_GLOW, .5f, .8f);
  m.ball({c.x, c.y + h + 13.1f, c.z}, {.3f, .3f, .3f}, 8, 6);
  if (fine) solid(SOL_CYL, c, {.85f, 0, .85f}, 0, c.y, c.y + h, c.y + h, SF_METAL);
}

void Kit::fireHouse(const Rect &t, vec3 c, bool fine) {
  if (!t.has(c.x, c.z)) return;
  const float y = c.y;
  MB m = mb();
  blk({c.x - 14, y, c.z - 16}, {c.x + 14, y + 8, c.z}, S(0x94382c, M_BRICK, .9f, 0, .6f), fine, SF_BRICK);
  m.st = S(0xd8ccb0, M_STONE, .8f, 0, 1);
  m.bbox({c.x - 14.3f, y + 7.6f, c.z - 16.3f}, {c.x + 14.3f, y + 8.6f, c.z + .3f});
  m.bbox({c.x - 14.1f, y + 4.6f, c.z}, {c.x + 14.1f, y + 4.9f, c.z + .15f});
  docks({c.x - 13, y, c.z}, {1, 0, 0}, {0, 0, 1}, 18, 3, 4.6f, 4.2f);
  panes({c.x - 13, y, c.z}, {1, 0, 0}, {0, 0, 1}, 26, 9, 1, 1.3f, 1.8f, 5.4f, 3, 640);
  sign({c.x - 8, y + 7.65f, c.z + .32f}, {16, 0, 0}, {0, .9f, 0}, tTown[18]);
  m.st = S(0xb0a898, M_SIDEWALK, .95f);
  m.quad({c.x - 14, y + .07f, c.z + 14}, {c.x + 14, y + .07f, c.z + 14}, {c.x + 14, y + .07f, c.z}, {c.x - 14, y + .07f, c.z});
  if (fine) {
    m.st = S(0xd8d8d2, M_METAL);
    m.cyl({c.x + 12, y, c.z + 5}, {c.x + 12, y + 11, c.z + 5}, .08f, .05f, 8, false);
    decal(m, {c.x + 12.05f, y + 10.8f, c.z + 5}, {0, -1.9f, 0}, {3.4f, 0, 0}, tStars);
    prop(PR_HYDRANT, {c.x - 13, y, c.z + 13});
  }
}

// A concrete skate park behind the fire house: a spine and two quarter pipes, a pyramid with a ledge and rails, a wall to ride and a gap between two decks.
void Kit::skatePark(const Rect &t, vec3 c, bool fine) {
  if (!t.has(c.x, c.z)) return;
  const float y = c.y + .02f;
  MB m = mb();
  const Finish con = S(0xb4b0a6, M_SIDEWALK, .7f), smoothC = S(0xc2beb2, M_STONE, .6f), iron = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
  m.st = con;
  m.quad({c.x - 20, y, c.z + 15}, {c.x + 20, y, c.z + 15}, {c.x + 20, y, c.z - 15}, {c.x - 20, y, c.z - 15});
  if (!fine) {
    m.st = S(0xb08a5a, M_PLY, .5f);
    for (float s : {-1.f, 1.f}) m.bbox({c.x + s * 18.6f - 1.4f, y, c.z - 11}, {c.x + s * 18.6f + 1.4f, y + 1.9f, c.z + 6});
    return;
  }
  quarter(c.x + 16.6f, c.z - 2.5f, 0, 1.25f, 8.5f, 2.05f, 1.0f, "Firehouse Quarter", y);
  quarter(c.x - 16.6f, c.z - 2.5f, PI, 1.25f, 8.5f, 1.85f, 1.0f, "Tower Quarter", y);
  quarter(c.x - 1.3f, c.z - 9.5f, 0, 1.2f, 3.6f, 1.55f, .05f, "Palisade Spine", y);
  quarter(c.x + 1.3f, c.z - 9.5f, PI, 1.2f, 3.6f, 1.55f, .05f, "Palisade Spine", y);
  const float h = .95f, bx = 2.6f, cz = c.z + 1.6f;
  m.st = smoothC;
  for (int i = 0; i < 4; i++) {
    vec3 f = yawDir(i * PI / 2), r{-f.z, 0, f.x};
    vec3 o{c.x, y, cz};
    m.quad(o + f * (bx + 3) + r * -bx + vec3{0, .004f, 0}, o + f * bx + r * -bx + vec3{0, h, 0}, o + f * bx + r * bx + vec3{0, h, 0},
           o + f * (bx + 3) + r * bx + vec3{0, .004f, 0});
    m.quad(o + f * (bx + 3) + r * bx + vec3{0, .004f, 0}, o + f * bx + r * bx + vec3{0, h, 0}, o + r * (bx + 3) + f * bx + vec3{0, .004f, 0},
           o + r * (bx + 3) + f * bx + vec3{0, .004f, 0});
    solid(SOL_WEDGE, o + f * (bx + 1.5f), {1.5f, 0, bx}, i * PI / 2 + PI, y - .1f, y, y + h, SF_CONCRETE);
  }
  m.quad({c.x - bx, y + h, cz + bx}, {c.x + bx, y + h, cz + bx}, {c.x + bx, y + h, cz - bx}, {c.x - bx, y + h, cz - bx});
  solidBox({c.x - bx, y - .1f, cz - bx}, {c.x + bx, y + h, cz + bx}, SF_CONCRETE);
  ledge({c.x - bx, y + h, cz - bx + .15f}, {c.x + bx, y + h + .38f, cz - bx + .7f}, S(0x8a3a2c, M_BRICK, .8f, 0, .3f), SF_CONCRETE, "Pyramid Ledge", iron);
  std::vector<vec3> k{{c.x - bx - 2.6f, y + .62f, cz + 1.7f},
                      {c.x - bx + .2f, y + h + .45f, cz + 1.7f},
                      {c.x + bx - .2f, y + h + .45f, cz + 1.7f},
                      {c.x + bx + 2.6f, y + .62f, cz + 1.7f}};
  for (int i = 0; i < 3; i++) {
    pipeRail(k[i], k[i + 1], .036f, S(0xf2c21a, M_METAL, .35f), nullptr, 1.8f);
    rails.pop_back();
  }
  rail(k, SF_METAL, "Double Kink");
  for (float s : {-1.f, 1.f}) {
    float x = c.x + s * 9;
    slab({x - 2.2f, y, c.z + 9.5f}, {x + 2.2f, y + .3f, c.z + 12.5f}, smoothC, SF_CONCRETE);
    m.st = iron;
    for (float z : {c.z + 9.5f, c.z + 12.5f}) {
      m.bbox({x - 2.2f, y + .25f, z - .02f}, {x + 2.2f, y + .305f, z + .02f});
      rail({{x - 2.2f, y + .305f, z}, {x + 2.2f, y + .305f, z}}, SF_METAL, "Two Decks");
    }
  }
  kicker(c.x + 9.8f, c.z - 12.6f, PI, 1.2f, 1.2f, .6f, y);
  pipeRail({c.x + 6, y + .4f, c.z - 6}, {c.x + 12.5f, y + .4f, c.z - 6}, .034f, S(0xd8301f, M_METAL, .35f), "Firehouse Flat Bar", 3, true);
  m.st = S(0x9a968c, M_STONE, .8f, 0, 1);
  m.quad({c.x - 14, y, c.z - 13.6f}, {c.x - 5, y, c.z - 13.6f}, {c.x - 5, y + 2.4f, c.z - 14.7f}, {c.x - 14, y + 2.4f, c.z - 14.7f});
  m.bbox({c.x - 14, y, c.z - 15}, {c.x - 5, y + 2.4f, c.z - 14.7f});
  solid(SOL_WEDGE, {c.x - 9.5f, 0, c.z - 14.15f}, {.55f, 0, 4.5f}, -PI / 2, y - .1f, y, y + 2.4f, SF_CONCRETE);
  rail({{c.x - 14, y + 2.42f, c.z - 14.75f}, {c.x - 5, y + 2.42f, c.z - 14.75f}}, SF_CONCRETE, "Wallride Lip");
  const vec3 up = norm(vec3{0, 2.4f, -1.1f});
  for (int i = 0; i < 2; i++) decal(m, vec3{c.x - 13.2f + i * 4.2f, y + .25f, c.z - 13.68f}, {3.6f, 0, 0}, up * 1.5f, tTags[i * 3 + 2]);
  groundArt({c.x + 8, 0, c.z + 3}, {3.2f, 0, 0}, {0, 0, -3.2f}, tTags[4], y + .012f);
  fence({c.x - 20, y, c.z - 15.2f}, {c.x + 20, y, c.z - 15.2f}, 3);
  fence({c.x + 20, y, c.z - 15}, {c.x + 20, y, c.z + 15}, 3);
  couch(c.x - 12, c.z + 13.6f, PI);
  picnic(c.x + 1, c.z + 13.4f, 0);
  for (float s : {-1.f, 1.f}) prop(PR_LAMP, {c.x + s * 18, y - CURB, c.z + 14.6f}, -PI / 2);
  prop(PR_TRASH, {c.x - 4, y, c.z + 14}, 0);
}

// Ball field with a backstop, a court with hoops, and a concrete drainage bowl skaters have claimed.
void Kit::ballPark(const Rect &t, Rect b, bool fine) {
  const float y = NJ_Y + CURB;
  grass(std::max(b.x0 + 3.4f, t.x0), std::min(b.x1 - 3.4f, t.x1), std::max(b.z0 + 3.4f, t.z0), std::min(b.z1 - 3.4f, t.z1), y + .03f, 0x5f8a34);
  MB m = mb();
  vec3 h{b.x0 + 14, y, b.z0 + 14};
  if (t.has(h.x + 20, h.z + 20)) {
    m.st = S(0xa8784a, M_ROOF, .95f);
    const int N = fine ? 20 : 8;
    for (int i = 0; i < N; i++) {
      float a = PI / 2 * i / N, c = PI / 2 * (i + 1) / N;
      m.quad(h + vec3{0, .05f, 0}, h + vec3{cosf(a) * 34, .05f, sinf(a) * 34}, h + vec3{cosf(c) * 34, .05f, sinf(c) * 34}, h + vec3{0, .05f, 0});
    }
    m.st = S(0x5f8a34, M_GRASS, .95f);
    m.quad(h + vec3{3, .06f, 3}, h + vec3{3, .06f, 25}, h + vec3{25, .06f, 25}, h + vec3{25, .06f, 3});
    if (fine) {
      m.st = S(0xf0ece2, M_PAINT, .8f);
      for (vec2 q : {vec2{0, 0}, vec2{27, 0}, vec2{27, 27}, vec2{0, 27}}) m.box(h + vec3{q.x, .07f, q.y}, {.25f, .03f, .25f});
      line(h.x, h.z, h.x + 60, h.z, .1f, 0xf0ece2, y + .07f);
      line(h.x, h.z, h.x, h.z + 60, .1f, 0xf0ece2, y + .07f);
      fence(h + vec3{-6, 0, 5}, h + vec3{-6, 0, -6}, 5);
      fence(h + vec3{-6, 0, -6}, h + vec3{5, 0, -6}, 5);
      for (int i = 0; i < 2; i++) {
        vec3 q = h + (i ? vec3{-4, 0, 16} : vec3{16, 0, -4});
        bench(q.x, q.z, i ? PI / 2 : 0, "Dugout Bench");
      }
    }
  }
  vec3 c{b.x1 - 26, y, b.z1 - 22};
  if (t.has(c.x, c.z)) {
    m.st = S(0x4a6a5a, M_ASPHALT, .9f);
    m.quad({c.x - 14, y + .045f, c.z + 8}, {c.x + 14, y + .045f, c.z + 8}, {c.x + 14, y + .045f, c.z - 8}, {c.x - 14, y + .045f, c.z - 8});
    if (fine) {
      for (float z : {-7.5f, 7.5f}) line(c.x - 13.5f, c.z + z, c.x + 13.5f, c.z + z, .08f, 0xf0ece2, y + .055f);
      for (float s : {-1.f, 1.f}) {
        line(c.x + s * 13.5f, c.z - 7.5f, c.x + s * 13.5f, c.z + 7.5f, .08f, 0xf0ece2, y + .055f);
        vec3 q{c.x + s * 13.2f, y, c.z};
        m.st = S(0x5a6266, M_METAL, .5f);
        m.cyl(q, q + vec3{0, 3.2f, 0}, .09f, .08f, 8, false);
        m.st = S(0xf0ece2, M_PLAIN, .6f);
        m.box(q + vec3{-s * .5f, 3.4f, 0}, {.03f, .5f, .85f});
        m.st = S(0xe8641c, M_METAL, .5f);
        for (int k = 0; k < 10; k++) {
          float a = TAU * k / 10, e = TAU * (k + 1) / 10;
          vec3 o = q + vec3{-s * .95f, 3.05f, 0};
          m.cyl(o + vec3{cosf(a) * .23f, 0, sinf(a) * .23f}, o + vec3{cosf(e) * .23f, 0, sinf(e) * .23f}, .014f, .014f, 5, false);
        }
        solid(SOL_CYL, q, {.09f, 0, .09f}, 0, y, y + 3.2f, y + 3.2f, SF_METAL, true);
      }
    }
  }
  // a street course beside the court: banks, a ledge, a flat bar and quarter pipes
  vec3 k{b.x0 + 44, y, b.z1 - 24};
  if (!t.has(k.x, k.z)) return;
  m.st = S(0xb0aa9e, M_SIDEWALK, .85f);
  m.quad({k.x - 34, y + .045f, k.z + 12}, {k.x + 34, y + .045f, k.z + 12}, {k.x + 34, y + .045f, k.z - 12}, {k.x - 34, y + .045f, k.z - 12});
  if (!fine) return;
  quarter(k.x - 29, k.z, PI, 2.1f, 9, 2.1f, 1.2f, "Heights Quarter", y + .045f);
  quarter(k.x + 29, k.z, 0, 2.1f, 9, 2.1f, 1.2f, "Heights Quarter", y + .045f);
  ledge({k.x - 12, y, k.z - 6}, {k.x - 4, y + .5f, k.z - 5}, S(0xa8a296, M_STONE, .8f, 0, .3f), SF_CONCRETE, "Heights Ledge",
        S(0x8c9296, M_METAL, .3f, 0, .9f));
  pipeRail({k.x + 4, y + .55f, k.z + 5}, {k.x + 12, y + .55f, k.z + 5}, .035f, S(0xd8481f, M_METAL, .3f, 0, .7f), "Heights Rail", 2.4f);
  kicker(k.x - 2.6f, k.z + 1, 0, 1.6f, 2.4f, .75f, y + .045f);
  m.st = S(0xb0aa9e, M_STONE, .8f);
  m.bbox({k.x - 1, y, k.z - 1.4f}, {k.x + 3, y + .795f, k.z + 3.4f}, 4);
  solidBox({k.x - 1, y, k.z - 1.4f}, {k.x + 3, y + .795f, k.z + 3.4f}, SF_CONCRETE);
  kicker(k.x + 4.6f, k.z + 1, PI, 1.6f, 2.4f, .75f, y + .045f);
}

void Kit::bodyShop(const Rect &t, Rect b, bool fine) {  // repair garages, a used car lot under bunting, junked cars behind
  const float y = NJ_Y + CURB;
  MB m = mb();
  if (t.has(b.x0 + 40, b.z0 + 24)) {
    blk({b.x0 + 8, y, b.z0 + 10}, {b.x0 + 62, y + 6.4f, b.z0 + 32}, S(0xb8a888, M_STONE, .95f, 0, .5f), fine);
    m.st = S(0x2a4a86, M_PLAIN, .6f);
    m.bbox({b.x0 + 7.9f, y + 5, b.z0 + 9.9f}, {b.x0 + 62.1f, y + 6.6f, b.z0 + 32.1f}, 4);
    docks({b.x0 + 9, y, b.z0 + 32}, {1, 0, 0}, {0, 0, 1}, 52, 7, 5, 4.2f, fine ? 3 : -1);
    sign({b.x0 + 16, y + 5.1f, b.z0 + 32.14f}, {34, 0, 0}, {0, 1.4f, 0}, tTown[19], .2f);
  }
  carPark(t, {b.x0 + 4, b.x0 + 80, b.z0 + 34, b.z1 - 4}, y, .3f, 19, fine, {b.z0 + 46, b.z0 + 60});
  carPark(t, {b.x1 - 78, b.x1 - 4, b.z0 + 4, b.z1 - 4}, y, .92f, 20, fine, {b.z0 + 60, b.z0 + 74, b.z0 + 88, b.z0 + 102});
  vec3 o{b.x1 - 40, y, b.z0 + 24};
  if (t.has(o.x, o.z)) {
    blk({o.x - 12, y, o.z - 8}, {o.x + 12, y + 3.8f, o.z + 4}, S(0xf0ece2, M_PLAIN, .6f), fine);
    m.st = S(0xd8301f, M_PLAIN, .5f);
    m.bbox({o.x - 12.5f, y + 3.4f, o.z - 8.5f}, {o.x + 12.5f, y + 4.0f, o.z + 5.5f});
    panes({o.x - 12, y, o.z + 4}, {1, 0, 0}, {0, 0, 1}, 24, 6, 1, 3.4f, 2.2f, .5f, 3, 680);
    board({o.x - 9, y + 4, o.z + 5.4f}, {18, 0, 0}, {0, 2.6f, 0}, tTown[20], .4f);
    if (fine)
      for (int i = 0; i < 4; i++) {
        pennants({b.x1 - 74, y + 5.5f, b.z0 + 53 + i * 14.f}, {b.x1 - 8, y + 5.5f, b.z0 + 53 + i * 14.f}, 1.4f, 60 + i);
        m.st = S(0xd8d8d2, M_METAL);
        for (float x : {b.x1 - 74, b.x1 - 8}) m.cyl({x, y, b.z0 + 53 + i * 14.f}, {x, y + 5.6f, b.z0 + 53 + i * 14.f}, .06f, .05f, 6, false);
      }
  }
}

// A flyover the highway department never finished: up, a broken edge, a gap, and a stump to land on.
void Kit::overpass(const Rect &t, bool fine) {
  const float X = -1806, Y = NJ_Y, HW = 5;
  Way w({{X, Y + CURB, -508}, {X, Y + 3, -540}, {X, Y + 9, -588}, {X, Y + 11.2f, -606}, {X, Y + 13, -622}}),
      w2({{X, Y + 9.6f, -652}, {X, Y + 9, -664}, {X, Y + 4, -700}, {X, Y + CURB, -730}});
  const Finish c = S(0xb4ac9c, M_STONE, .9f, 0, 1), cp = S(0xc4bdae, M_STONE, .85f, 0, 1);
  int part = 0;
  for (const Way *q : {&w, &w2}) {
    part++;
    for (size_t i = 0; i + 1 < q->p.size(); i++) {
      vec3 a = q->p[i], b = q->p[i + 1], m_ = (a + b) * .5f;
      if (!t.has(m_.x, m_.z)) continue;
      MB m = mb();
      ribbon(*q, i, i + 1, -HW, HW, .01f, S(0x9a968c, M_SIDEWALK, .95f));
      m.st = c;
      bool fill = std::max(a.y, b.y) < Y + 9.2f;
      float d0 = fill ? a.y - Y : 1.1f, d1 = fill ? b.y - Y : 1.1f;
      for (float s : {-1.f, 1.f}) {
        vec3 u = a + vec3{s * HW, 0, 0}, v = b + vec3{s * HW, 0, 0};
        m.quad(u - vec3{0, d0, 0}, v - vec3{0, d1, 0}, v, u);
        wall(*q, i, i + 1, s * (HW - .15f), .3f, 0, .8f, c, cp);
        if (fine) {
          vec3 e{s * (HW - .15f), 0, 0};
          slope(a + e, b + e, .15f, 0, .8f, SF_CONCRETE, true);
          rail({a + e + vec3{0, .82f, 0}, b + e + vec3{0, .82f, 0}}, SF_CONCRETE, "Dead End Flyover");
        }
      }
      m.quad(a - vec3{HW, d0, 0}, a - vec3{-HW, d0, 0}, b - vec3{-HW, d1, 0}, b - vec3{HW, d1, 0});
      for (int e = 0; e < 2; e++) {
        vec3 z = e ? b : a;
        float d = e ? d1 : d0;
        m.quad(z - vec3{HW, d, 0}, z - vec3{-HW, d, 0}, z + vec3{HW, 0, 0}, z - vec3{HW, 0, 0});
      }
      if (fine) slope(a, b, HW, fill ? std::min(a.y, b.y) - Y + .5f : 1.1f, 0, SF_CONCRETE);
    }
    vec3 e = part == 1 ? q->p.back() : q->p[0];
    float s = part == 1 ? -1.f : 1.f;
    if (t.has(e.x, e.z)) {
      MB m = mb();
      for (float x : {-3.2f, 3.2f}) {
        blk({e.x + x - .7f, Y, e.z - s * 4.7f - .7f}, {e.x + x + .7f, e.y - 1.1f, e.z - s * 4.7f + .7f}, c, fine);
      }
      m.st = c;
      m.bbox({e.x - HW, e.y - 1.9f, e.z - s * 4.7f - .9f}, {e.x + HW, e.y - 1.1f, e.z - s * 4.7f + .9f});
      if (fine) {
        Rng r(12);
        m.st = S(0x6a3a24, M_METAL, .8f);
        for (int i = 0; i < 16; i++) {
          vec3 p{e.x + r.r(-HW + .3f, HW - .3f), e.y - r.r(.15f, .9f), e.z};
          m.cyl(p, p + vec3{r.r(-.2f, .2f), r.r(-.5f, .2f), s * r.r(.5f, 1.6f)}, .022f, .018f, 5, false);
        }
        if (part == 1)
          for (float x : {-3.f, 0.f, 3.f}) prop(PR_SAWHORSE, {e.x + x, Y + 3.1f, -541}, PI / 2);
      }
    }
  }
}

// The mud round the flyover: spoil heaps, pipes, a cabin and a digger nobody has started since the money ran out.
void Kit::site(const Rect &t, bool fine) {
  const float y = NJ_Y + CURB;
  float a = std::max(t.x0, -1830.f), b = std::min(t.x1, -1784.f);
  MB m = mb();
  for (vec2 z : {vec2{-744, -607}, vec2{-593, -490}}) {
    float c = std::max(t.z0, z.x), d = std::min(t.z1, z.y);
    if (b > a && d > c) {
      m.st = S(0x8a6c48, M_ROOF, .95f);
      m.quad({a, y + .07f, d}, {b, y + .07f, d}, {b, y + .07f, c}, {a, y + .07f, c});
    }
  }
  Rng r(66);
  for (int i = 0; i < 7; i++) {
    vec3 p{i & 1 ? r.r(-1828, -1818) : r.r(-1795, -1788), y, -725 + i * 34.f};
    float h = r.r(1.4f, 3), w = h * 1.7f;
    if (fabsf(p.z + 600) < 10 || !t.has(p.x, p.z)) continue;
    m.st = S(rgb(0x94744c) * r.r(.8f, 1.1f), M_ROOF, .95f);
    lathe(m, p, {0, 1, 0}, {{w, 0}, {w * .72f, h * .45f}, {w * .3f, h * .9f}, {.05f, h}}, fine ? 14 : 6);
    if (fine)
      for (float s : {0.f, PI}) solid(SOL_WEDGE, p - yawDir(s) * (w * .42f), {w * .42f, 0, w * .5f}, s, y, y, y + h * .85f, SF_DIRT);
  }
  if (!fine) return;
  if (t.has(-1796, -668)) {
    m.st = S(0x9a968c, M_STONE, .9f);
    for (int i = 0; i < 6; i++) {
      float z = -668 + (i % 3) * 1.75f + (i / 3) * .87f, h = .85f + (i / 3) * 1.5f;
      lathe(m, {-1799, y + h, z}, {1, 0, 0}, {{.62f, 0}, {.85f, 0}, {.85f, 0}, {.85f, 5}, {.85f, 5}, {.62f, 5}, {.62f, 5}, {.62f, 0}}, 16);
    }
    solidBox({-1799, y, -668.9f}, {-1794, y + 1.7f, -663.6f}, SF_CONCRETE);
    digger({-1822, y, -655}, 1.1f);
  }
  if (t.has(-1822, -520)) {
    blk({-1828, y, -526}, {-1822, y + 2.7f, -514}, S(0x3a6a9a, M_CORRUGATE, .7f), true, SF_METAL);
    panes({-1822, y, -514}, {0, 0, -1}, {1, 0, 0}, 12, 3, 1, 1.4f, 1, 1.1f, 3, 90);
  }
  for (float z = -738; z < -495; z += 16)
    if (t.has(-1783, z) && fabsf(z + 600) > 12) fence({-1783, y, z}, {-1783, y, z + 14.5f}, 2);
}

// Terrace on the cliff edge with the whole of Midtown in front of it.
void Kit::lookout(const Rect &t, bool fine) {
  const vec3 c{-1392, NJ_Y + CURB, -560};
  if (!t.has(c.x, c.z)) return;
  MB m = mb();
  m.st = S(0xb8a890, M_PAVER, .9f);
  m.quad({c.x - 19, c.y + .045f, c.z + 26}, {c.x + 5.9f, c.y + .045f, c.z + 26}, {c.x + 5.9f, c.y + .045f, c.z - 26}, {c.x - 19, c.y + .045f, c.z - 26});
  const Finish st = S(0x9a8e7a, M_STONE, .9f, 0, .7f), cp = S(0xc4b8a0, M_STONE, .8f, 0, 1);
  m.st = st;
  m.cyl({c.x - 9, c.y, c.z}, {c.x - 9, c.y + .55f, c.z}, 3.2f, 3.2f, fine ? 28 : 10);
  m.st = cp;
  m.bbox({c.x - 10.4f, c.y + .55f, c.z - 1.4f}, {c.x - 7.6f, c.y + 1.5f, c.z + 1.4f}, 4);
  lathe(m, {c.x - 9, c.y + 1.5f, c.z}, {0, 1, 0}, {{1.3f, 0}, {.9f, 9.5f}, {.9f, 9.5f}, {.03f, 11}}, 4);
  m.st = S(0x6a5a34, M_METAL, .4f, 0, .7f);
  m.bbox({c.x - 7.6f, c.y + .7f, c.z - .9f}, {c.x - 7.54f, c.y + 1.35f, c.z + .9f});
  m.st = S(0xd8d8d2, M_METAL, .5f);
  for (float s : {-1.f, 1.f}) {
    vec3 q{c.x - 4, c.y, c.z + s * 14};
    m.cyl(q, q + vec3{0, 13, 0}, .1f, .06f, 8, false);
    decal(m, q + vec3{0, 12.8f, .05f}, {0, -2.4f, 0}, {4.4f, 0, 0}, tStars);
  }
  if (!fine) return;
  solid(SOL_CYL, {c.x - 9, 0, c.z}, {3.2f, 0, 3.2f}, 0, c.y - .2f, c.y + .55f, c.y + .55f, SF_CONCRETE);
  solid(SOL_CYL, {c.x - 9, 0, c.z}, {.9f, 0, .9f}, 0, c.y, c.y + 4.6f, c.y + 4.6f, SF_CONCRETE);
  {
    std::vector<vec3> rg;
    for (int i = 0; i < 28; i++) {
      float a = TAU * i / 28;
      rg.push_back({c.x - 9 + cosf(a) * 3.2f, c.y + .57f, c.z + sinf(a) * 3.2f});
    }
    rail(rg, SF_CONCRETE, "Monument Ring", true);
  }
  for (int i = 0; i < 6; i++) {
    float z = c.z - 20 + i * 8;
    vec3 p{c.x + 3.4f, c.y, z};
    if (i == 4) {
      prop(PR_BENCH, {c.x - 1.6f, c.y, z + 4}, PI / 2);
      continue;
    }
    m.st = S(0x3a6a8a, M_METAL, .4f, 0, .5f);
    m.cyl(p, p + vec3{0, 1.15f, 0}, .11f, .08f, 10, false);
    m.X = mAt(p + vec3{0, 1.4f, 0}, 0);
    m.ball({0, 0, 0}, {.32f, .2f, .22f}, 14, 10);
    for (float s : {-.09f, .09f}) m.cyl({.2f, .03f, s}, {.38f, .04f, s}, .06f, .07f, 10);
    m.X = mat4();
    solid(SOL_CYL, p, {.2f, 0, .2f}, 0, p.y, p.y + 1.6f, p.y + 1.6f, SF_METAL, true);
    prop(PR_BENCH, {c.x - 1.6f, c.y, z + 4}, PI / 2);
  }
  Rng fr(5);
  for (float s : {-1.f, 1.f}) {
    ledge({c.x - 16, c.y, c.z + s * 22 - .6f}, {c.x - 4, c.y + .6f, c.z + s * 22 + .6f}, st, SF_CONCRETE, "Lookout Planter", cp, false);
    foliage(m, {c.x - 10, c.y + .85f, c.z + s * 22}, {5.6f, .3f, .45f}, 90, fr, .22f, .2f);
  }
  prop(PR_HOTDOG, {c.x - 15, c.y, c.z + 13}, PI);
  poleSign({c.x - 17.5f, c.y, c.z - 13}, PI, 3.6f, 1.8f, tTown[21], 1.2f, true);
}

void Kit::greenGantry(const Rect &t, bool fine) {
  const float X = -1772, Y = NJ_Y;
  if (!t.has(X, BR_Z)) return;
  if (fine)
    gantry(X, Y, BR_Z - 9.5f, BR_Z + 9.5f, {{{BR_Z - 4.4f, 7.6f}, tGreen[9]}}, {{{BR_Z + 4.4f, 7.6f}, tGreen[0]}});
  else {
    MB m = mb();
    m.st = S(0x8f999c, M_METAL, .5f, 0, .4f);
    m.bbox({X - .5f, Y + 6, BR_Z - 9.5f}, {X + .5f, Y + 7.5f, BR_Z + 9.5f});
    for (float z : {-9.5f, 9.5f}) m.bbox({X - .4f, Y, BR_Z + z - .15f}, {X + .4f, Y + 7, BR_Z + z + .15f});
    m.st = S(0x0c5a3a, M_PLAIN, .6f);
    m.bbox({X + .6f, Y + 5.4f, BR_Z - 8.2f}, {X + .7f, Y + 8.1f, BR_Z - .6f});
  }
}
