// GRIDLOCK '02 - news-stands, stations, stalls: fixtures of the wider city

#include <cmath>
#include <cstdint>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "world/solids.h"
#include "world/kit.h"

// ---- fixtures of the wider city, built at the origin with y = 0 on the sidewalk ----
void Kit::signPost() {
  MB m = mb();
  m.st = S(0x5a625e, M_METAL, .55f, 0, .4f);
  m.box({0, 1.3f, 0}, {.022f, 1.3f, .03f}, 4);
  for (float s : {-1.f, 1.f}) {
    decal(m, {.026f * s, 1.95f, .155f * s}, {0, 0, -.31f * s}, {0, .45f, 0}, tNoPark);
  }
  solid(SOL_CYL, {0, 0, 0}, {.05f, 0, .05f}, 0, 0, 2.6f, 2.6f, SF_METAL, true);
}

// Three metres of sidewalk shed. The wall is at x = 0, the road beyond x = 4.
void Kit::shedBay() {
  MB m = mb();
  Finish pipe = S(0x9aa0a0, M_METAL, .5f, 0, .7f);
  m.st = pipe;
  for (float x : {.35f, 3.6f})
    for (float z : {-1.5f, 1.5f}) {
      m.cyl({x, 0, z}, {x, 2.95f, z}, .045f, .045f, 7, false);
      m.box({x, .03f, z}, {.12f, .03f, .12f}, 4);
      solid(SOL_CYL, {x, 0, z}, {.07f, 0, .07f}, 0, 0, 2.95f, 2.95f, SF_METAL, true);
    }
  m.cyl({3.6f, 1.9f, -1.5f}, {3.6f, 2.9f, 1.5f}, .022f, .022f, 5, false);
  m.cyl({3.6f, 2.9f, -1.5f}, {3.6f, 1.9f, 1.5f}, .022f, .022f, 5, false);
  for (float x : {.35f, 2.f, 3.6f}) m.box({x, 2.92f, 0}, {.05f, .07f, 1.5f}, 48);
  m.st = S(0x6a4c2e, M_WOOD, .9f);
  m.bbox({.1f, 3.0f, -1.5f}, {3.85f, 3.14f, 1.5f}, 48);
  solidBox({.1f, 3.0f, -1.5f}, {3.85f, 3.14f, 1.5f}, SF_WOOD);
  m.st = S(0x2f5a8a, M_PLY, .8f);
  m.bbox({3.8f, 3.14f, -1.5f}, {3.86f, 4.15f, 1.5f}, 4 | 48);
  decal(m, {3.87f, 3.3f, 1.35f}, {0, 0, -2.7f}, {0, .64f, 0}, tShed);
  m.st = S(0xffe2b0, M_GLOW, .5f, .4f);
  m.box({2, 2.82f, 0}, {.05f, .03f, .3f});
}

void Kit::newsstand() {  // kiosk facing +x with a wall of magazines under a raised shutter
  MB m = mb();
  m.st = S(0x24453a, M_METAL, .5f, 0, .2f);
  m.bbox({-.95f, 0, -1.9f}, {-.85f, 2.5f, 1.9f});
  for (float z : {-1.9f, 1.8f}) m.bbox({-.95f, 0, z}, {.75f, 2.5f, z + .1f});
  m.bbox({-1.05f, 2.5f, -2.0f}, {1.0f, 2.62f, 2.0f});
  m.st = S(0x1c342c, M_METAL, .5f);
  m.quad({.75f, 2.4f, 1.9f}, {.75f, 2.4f, -1.9f}, {1.65f, 2.75f, -1.9f}, {1.65f, 2.75f, 1.9f});
  m.st = S(0x5a4a38, M_WOOD, .8f);
  m.bbox({-.85f, 0, -1.8f}, {.6f, .85f, 1.8f}, 4);
  decal(m, {-.6f, .87f, 1.78f}, {0, 0, -3.56f}, {0, 1.6f, 0}, tMags, .045f);
  m.st = S(0x2a221c, M_WOOD, .8f);
  for (int j = 0; j < 5; j++) m.bbox({-.6f, .87f + j * .32f, -1.8f}, {-.56f, .89f + j * .32f, 1.8f}, 48);
  m.st = S(0x3a2a20, M_CLOTH, .9f);
  m.box({-.35f, 1.35f, .1f}, {.14f, .32f, .24f}, 4);
  m.st = S(0x8a5a40, M_SKIN, .7f);
  m.ball({-.33f, 1.84f, .1f}, {.115f, .14f, .105f}, 10, 8);
  m.st = S(0x1c2430, M_CLOTH, .9f);
  m.ball({-.35f, 1.92f, .1f}, {.125f, .085f, .115f}, 10, 6);
  Rng r(5);
  for (int i = 0; i < 6; i++) {
    float z = 1.5f - i * .6f;
    m.st = S(0xd8d4c8, M_PLAIN, .9f);
    m.bbox({.15f, .85f, z - .4f}, {.5f, .85f + r.r(.06f, .2f), z}, 4);
  }
  for (int i = 0; i < 2; i++) {
    vec4 u = tMags;
    float t = (u.w - u.y) * .2f;
    u.y += t * (2 + i);
    u.w = u.y + t;
    decal(m, {.612f, .12f + i * .36f, 1.7f}, {0, 0, -3.4f}, {0, .33f, 0}, u);
  }
  decal(m, {1.655f, 2.66f, 1.6f}, {0, 0, -3.2f}, {0, .3f, 0}, tNewsTop, .1f);
  for (float s : {-1.f, 1.f}) decal(m, {s > 0 ? -.8f : .6f, .4f, 1.905f * s}, {1.4f * s, 0, 0}, {0, 1.9f, 0}, tBus, .1f);
  m.st = S(0xffe2b0, M_GLOW, .5f, .3f);
  m.box({.3f, 2.46f, 0}, {.05f, .02f, 1.2f});
  solidBox({-.95f, 0, -1.9f}, {.65f, 2.6f, 1.9f}, SF_METAL);
}

void Kit::foodCart() {  // coffee and doughnuts out of a steel box on wheels; the hatch is on -z
  MB m = mb();
  m.st = S(0xaab0b4, M_PLAIN, .28f, 0, .75f);
  m.bbox({-1.25f, .35f, -.7f}, {1.25f, 1.05f, .7f});
  m.bbox({-1.25f, 1.05f, .5f}, {1.25f, 2.15f, .7f});
  for (float x : {-1.25f, 1.05f}) m.bbox({x, 1.05f, -.7f}, {x + .2f, 2.15f, .5f});
  m.st = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
  m.bbox({-1.32f, 2.15f, -.76f}, {1.32f, 2.24f, .76f});
  m.quad({1.2f, 2.12f, -.72f}, {-1.2f, 2.12f, -.72f}, {-1.2f, 2.45f, -1.35f}, {1.2f, 2.45f, -1.35f});
  m.st = S(0x18181a, M_RUBBER, .8f);
  for (float x : {-.75f, .75f})
    for (float z : {-.66f, .6f}) m.cyl({x, .27f, z}, {x, .27f, z + .08f}, .27f, .27f, 24);
  for (float x : {-.75f, .75f}) {
    cartWheel(m, {x, .27f, -.66f}, -1);
    cartWheel(m, {x, .27f, .68f}, 1);
  }
  m.st = S(0xc8b48c, M_PLAIN, .6f, .05f);
  m.quad({1.05f, 1.06f, .49f}, {-1.05f, 1.06f, .49f}, {-1.05f, 2.14f, .49f}, {1.05f, 2.14f, .49f});
  static const unsigned dc[] = {0xc88a44, 0x6a3a1c, 0xf28ab0, 0xe0a050};
  for (int j = 0; j < 2; j++) {
    m.st = S(0xa8acae, M_METAL, .3f, 0, .8f);
    m.box({-.2f, 1.2f + j * .28f, -.45f + j * .12f}, {.75f, .01f, .16f});
    for (int i = 0; i < 9; i++)
      for (int k = 0; k < 2; k++) {
        m.st = S(dc[(i + j + k) % 4], M_PLAIN, .6f);
        m.cyl({-.85f + i * .165f, 1.215f + j * .28f, -.52f + j * .12f + k * .14f}, {-.85f + i * .165f, 1.25f + j * .28f, -.52f + j * .12f + k * .14f}, .06f,
              .055f, 7);
      }
  }
  m.st = S(0x9aa0a4, M_METAL, .25f, 0, .95f);
  m.cyl({.8f, 1.05f, -.3f}, {.8f, 1.6f, -.3f}, .14f, .14f, 12);
  decal(m, {1.2f, .42f, -.71f}, {-2.4f, 0, 0}, {0, .58f, 0}, tCoffee, .04f);
  decal(m, {-1.2f, 1.2f, .71f}, {2.4f, 0, 0}, {0, .58f, 0}, tCoffee, .04f);
  solid(SOL_BOX, {0, 0, 0}, {1.28f, 0, .72f}, 0, 0, 2.2f, 2.2f, SF_METAL, true);
  emit.push_back({3, {.8f, 1.7f, -.3f}});
}

void Kit::roundPlanter() {
  MB m = mb();
  m.st = S(0x9a948a, M_STONE, .8f, 0, 1);
  lathe(m, {0, 0, 0}, {0, 1, 0}, {{.34f, 0}, {.5f, .5f}, {.54f, .5f}, {.54f, .6f}, {.44f, .6f}, {.42f, .54f}, {0, .54f}}, 14);
  Rng r(3);
  foliage(m, {0, .85f, 0}, {.42f, .34f, .42f}, 60, r, .15f, .25f);
  solid(SOL_CYL, {0, 0, 0}, {.52f, 0, .52f}, 0, 0, .6f, .6f, SF_CONCRETE, true);
}

void Kit::vent(vec3 p, float yaw) {
  MB m = mb();
  m.X = mAt(p, yaw);
  m.st = S(0x1a1b1c, M_METAL, .7f);
  m.quad({-1.5f, .006f, .55f}, {1.5f, .006f, .55f}, {1.5f, .006f, -.55f}, {-1.5f, .006f, -.55f});
  m.st = S(0x6a6e6e, M_METAL, .5f, 0, .5f);
  for (int i = 0; i <= 20; i++) m.bbox({-1.5f + i * .148f, .006f, -.55f}, {-1.46f + i * .148f, .016f, .55f}, 4 | 48);
  for (float z : {-.57f, 0.f, .55f}) m.bbox({-1.5f, .006f, z}, {1.5f, .018f, z + .03f}, 4);
}

// Subway stairs at a corner: steps go down along +x between green railings, shut by a folding gate. p is the middle, at the kerb side. The street next to it
// names the station.
void Kit::station(vec3 p, float yaw) {
  const vec4 name = tStation[clampi((int)roundf(47 - p.z / ST_P), ST_LO, ST_HI) - ST_LO];
  MB m = mb();
  m.X = mAt(p, yaw);
  const float L = 2.2f, w = .72f;
  Finish gr = S(0x1f5a3c, M_METAL, .42f);
  vec3 c{0, 0, .95f};
  m.X = m.X * mTrans(c);
  m.st = S(0x0c0d0e, M_PLAIN, .9f);
  m.quad({-L, .008f, w}, {L, .008f, w}, {L, .008f, -w}, {-L, .008f, -w});
  m.st = S(0x9a9488, M_STONE, .8f, 0, .4f);
  for (float z : {-w, w}) m.box({0, .12f, z}, {L + .08f, .12f, .08f}, 4);
  m.box({L, .12f, 0}, {.08f, .12f, w}, 4);
  for (int i = 0; i < 5; i++) {
    m.st = S(rgb(0x8a8a84) * (1 - i * .19f), M_SIDEWALK, .8f);
    m.bbox({-L + i * .3f, .009f, -w}, {-L + i * .3f + .27f, .012f, w}, 4);
  }
  m.st = gr;
  auto rails_ = [&](vec3 a, vec3 b) {
    vec3 d = b - a;
    float l = len(d);
    vec3 u = d / l;
    m.cyl(a + vec3{0, 1.02f, 0}, b + vec3{0, 1.02f, 0}, .035f, .035f, 7);
    m.cyl(a + vec3{0, .34f, 0}, b + vec3{0, .34f, 0}, .018f, .018f, 5, false);
    int n = (int)(l / .15f);
    for (int i = 0; i <= n; i++) {
      vec3 q = a + u * (l * i / n);
      m.box(q + vec3{0, .66f, 0}, {.01f, .34f, .01f}, 12);
    }
    vec3 A = xform(m.X, a + vec3{0, 1.05f, 0}), B = xform(m.X, b + vec3{0, 1.05f, 0});
    rail({A, B}, SF_METAL, "Subway Rail");
    vec3 k = xform(m.X, (a + b) * .5f);
    solid(SOL_BOX, k, {l * .5f, 0, .06f}, atan2f(B.z - A.z, B.x - A.x), 0, p.y + 1.05f, p.y + 1.05f, SF_METAL, true);
  };
  rails_({-L, 0, -w}, {L, 0, -w});
  rails_({-L, 0, w}, {L, 0, w});
  rails_({L, 0, -w}, {L, 0, w});
  rails_({-L, 0, -w}, {-L, 0, w});
  m.st = S(0x8a8e92, M_METAL, .5f, 0, .5f);
  for (int i = 0; i < 9; i++)
    for (float s : {-1.f, 1.f}) {
      float z = -w + (i + .5f) * w * 2 / 9;
      m.cyl({-L, .1f, z - s * .08f}, {-L, 1.0f, z + s * .08f}, .008f, .008f, 4, false);
    }
  vec3 k = xform(m.X, {0, 0, 0});
  solid(SOL_BOX, k, {L, 0, w}, yaw, 0, p.y + 1.02f, p.y + 1.02f, SF_METAL, true);
  for (float z : {-w, w}) {
    m.st = gr;
    m.cyl({-L, 0, z}, {-L, 2.4f, z}, .055f, .045f, 8);
    m.cyl({-L, 2.36f, z}, {-L, 2.42f, z}, .11f, .11f, 10);
    m.st = S(z < 0 ? 0x5cff9a : 0xff5a4a, M_GLOW, .4f, .10f);
    m.ball({-L, 2.58f, z}, {.18f, .18f, .18f}, 12, 8);
  }
  m.st = S(0x141414, M_METAL, .5f);
  m.bbox({-L - .03f, 1.75f, -w}, {-L + .03f, 2.1f, w});
  decal(m, {-L - .035f, 1.77f, -w}, {0, 0, 2 * w}, {0, .3f, 0}, name, .10f);
  decal(m, {-L + .035f, 1.77f, w}, {0, 0, -2 * w}, {0, .3f, 0}, name, .10f);
}

// DJ table, two decks and a mixer, speaker stacks at each end. Local +z faces the crowd.
void Kit::djSet(float x, float z, float yaw) {
  float by = ground(x, z, 1).y;
  MB m = mb();
  m.X = mAt({x, by, z}, yaw);
  m.st = S(0x2a2c30, M_METAL, .5f, 0, .3f);
  for (float a : {-1.05f, 1.05f})
    for (float b : {-.3f, .3f}) m.cyl({a, 0, b}, {a, .9f, b}, .022f, .022f, 6, false);
  m.st = S(0x8a6a48, M_PLY, .6f);
  m.box({0, .92f, 0}, {1.15f, .022f, .38f});
  m.st = S(0x14141c, M_CLOTH, .9f);
  patch(m, 30, 2, [](float u, float v) { return vec3{lerp(-1.17f, 1.17f, u), lerp(.02f, .945f, v), .39f + .018f * sinf(u * 60) * (1 - v)}; });
  decal(m, {-1.05f, .30f, .422f}, {2.1f, 0, 0}, {0, .58f, 0}, tDJ, .05f);
  for (float s : {-.62f, .62f}) {
    m.st = S(0x9a9ea2, M_METAL, .35f, 0, .8f);
    m.roundBox({s, .985f, 0}, {.225f, .042f, .175f}, .012f);
    m.st = S(0x2a2a2e, M_METAL, .4f, 0, .5f);
    m.cyl({s - .04f, 1.027f, 0}, {s - .04f, 1.040f, 0}, .152f, .150f, 24);
    m.st = S(0x0c0c0e, M_PLAIN, .22f);
    m.cyl({s - .04f, 1.040f, 0}, {s - .04f, 1.044f, 0}, .148f, .148f, 24);
    m.st = S(s < 0 ? 0xd8301f : 0xf5c518, M_PLAIN, .6f);
    m.cyl({s - .04f, 1.044f, 0}, {s - .04f, 1.046f, 0}, .05f, .05f, 14);
    m.st = S(0xd8dcde, M_METAL, .2f, 0, .9f);
    m.cyl({s + .17f, 1.03f, -.10f}, {s + .17f, 1.09f, -.10f}, .028f, .022f, 8);
    m.cyl({s + .17f, 1.08f, -.10f}, {s + .06f, 1.062f, .06f}, .006f, .005f, 5);
  }
  m.st = S(0x1a1b1f, M_METAL, .4f, 0, .3f);
  m.roundBox({0, .985f, 0}, {.15f, .045f, .175f}, .01f);
  m.st = S(0xe8e8e4, M_PLAIN, .4f);
  for (int i = 0; i < 3; i++) m.box({-.08f + i * .08f, 1.036f, .09f - i * .02f}, {.014f, .010f, .007f});
  for (int i = 0; i < 8; i++) {
    m.st = S(i & 1 ? 0xc8ccd0 : 0xd8301f, M_PLAIN, .4f);
    m.cyl({-.10f + (i % 4) * .066f, 1.03f, -.05f - (i / 4) * .06f}, {-.10f + (i % 4) * .066f, 1.05f, -.05f - (i / 4) * .06f}, .013f, .011f, 7);
  }
  m.st = S(0x60ff90, M_GLOW, .4f, .1f);
  for (int i = 0; i < 5; i++) m.box({.115f, 1.034f, -.02f + i * .02f}, {.008f, .002f, .006f});
  for (float s : {-1.f, 1.f}) {
    float sx = s * 1.68f;
    for (int k = 0; k < 2; k++) {
      float y = .43f + k * .84f;
      m.st = S(0x191a1d, M_PLAIN, .7f);
      m.roundBox({sx, y, 0}, {.33f, .41f, .27f}, .025f);
      auto cone = [&](float cy, float r) {
        m.st = S(0x2c2e33, M_PLAIN, .5f);
        lathe(m, {sx, cy, .268f}, {0, 0, 1},
              {{r * 1.12f, 0}, {r * 1.12f, .012f}, {r, .014f}, {r, .014f}, {r * .9f, .02f}, {r * .35f, -.05f}, {r * .32f, -.03f}, {0, -.012f}}, 20);
      };
      if (k == 0)
        cone(y, .24f);
      else {
        cone(y - .10f, .19f);
        m.st = S(0x0c0c0e, M_PLAIN, .6f);
        m.box({sx, y + .23f, .27f}, {.24f, .085f, .006f});
        m.st = S(0x9a9ea2, M_METAL, .3f, 0, .8f);
        m.box({sx, y + .23f, .277f}, {.03f, .05f, .004f});
      }
      m.st = S(0x8a8e92, M_METAL, .4f, 0, .8f);
      for (float a : {-.31f, .31f})
        for (float b : {-.39f, .39f}) m.box({sx + a, y + b, .262f}, {.03f, .03f, .012f});
    }
    solid(SOL_BOX, xform(m.X, {sx, 0, 0}), {.33f, 0, .27f}, yaw, 0, by + 1.68f, by + 1.68f, SF_WOOD, true);
  }
  crate(m, {-.55f, 0, -.72f}, .1f, 0xc21d1d, 1);
  crate(m, {.35f, 0, -.78f}, -.2f, 0x1f5fae, 1);
  crate(m, {.35f, .285f, -.78f}, -.1f, 0xf2c21a, 1);
  solid(SOL_BOX, {x, 0, z}, {1.17f, 0, .40f}, yaw, 0, by + .95f, by + .95f, SF_WOOD, true);
  wire({xform(m.X, {1.35f, .1f, -.2f}), xform(m.X, {1.1f, .02f, -.5f}), xform(m.X, {2.6f, .02f, -1.0f}), xform(m.X, {5.2f, .02f, -.6f})}, .012f);
  boombox(xform(m.X, {1.68f, 1.68f, 0}), yaw);
}

void Kit::popTent(float x, float z, float yaw) {  // party canopy
  float by = ground(x, z, .3f).y;
  MB m = mb();
  m.X = mAt({x, by, z}, yaw);
  const float a = 2.2f, b0 = -1.55f, b1 = 1.05f, h = 2.45f;
  m.st = S(0xd4d8da, M_METAL, .4f, 0, .7f);
  for (float s : {-a, a})
    for (float q : {b0, b1}) {
      m.cyl({s, 0, q}, {s, h, q}, .022f, .022f, 6, false);
      m.box({s, .01f, q}, {.06f, .01f, .06f});
      solid(SOL_CYL, xform(m.X, {s, 0, q}), {.04f, 0, .04f}, 0, 0, by + h, by + h, SF_METAL, true);
    }
  vec3 ap{0, h + .72f, (b0 + b1) * .5f}, c[] = {{-a, h, b0}, {a, h, b0}, {a, h, b1}, {-a, h, b1}};
  for (int i = 0; i < 4; i++) {
    m.st = S(i & 1 ? 0xf2efe4 : 0x1f8fb0, M_CLOTH, .9f);
    vec3 p = c[i], q = c[(i + 1) % 4], n = cross(q - p, ap - p);
    if (n.y < 0) n = -n;
    uint32_t k = m.vert(p, n, {0, 0});
    m.vert(q, n, {1, 0});
    m.vert(ap, n, {0, 1});
    m.tri(k, k + 1, k + 2);
    int nf = i & 1 ? 6 : 10;
    for (int j = 0; j < nf; j++) {
      vec3 u = lerp(p, q, (float)j / nf), v = lerp(p, q, (j + 1.f) / nf);
      m.st = S(j & 1 ? 0xf2efe4 : 0xe5186f, M_CLOTH, .9f);
      m.quad(u - vec3{0, .24f, 0}, v - vec3{0, .24f, 0}, v, u);
    }
  }
}

void Kit::roadSign(float x, float z, float yaw) {
  MB m = mb();
  m.X = mAt({x, 0, z}, yaw);
  m.st = S(0x9aa0a2, M_METAL, .5f, 0, .7f);
  for (float s : {-.4f, .4f}) {
    m.cyl({-.45f, .02f, s}, {.45f, .02f, -s}, .018f, .018f, 6);
  }
  m.cyl({0, .02f, 0}, {0, .75f, 0}, .025f, .025f, 6);
  for (float s : {-1.f, 1.f}) decal(m, {.03f * s, .55f, .52f * s}, {0, 0, -1.04f * s}, {0, 1.04f, 0}, tWork);
  m.st = S(0xf06a14, M_CLOTH);
  for (float q : {-.3f, .3f}) m.box({0, 1.72f, q}, {.004f, .13f, .16f});
  m.st = S(0x9aa0a2, M_METAL, .5f, 0, .7f);
  for (float q : {-.18f, .18f}) m.cyl({0, 1.45f, q * .5f}, {0, 1.86f, q}, .012f, .012f, 5);
  solid(SOL_BOX, {x, 0, z}, {.10f, 0, .45f}, yaw, 0, 1.6f, 1.6f, SF_METAL, true);
}

void Kit::sidewalkSale(float x, float z, float yaw) {  // folding table of bootleg CDs and sunglasses. Front = local +z
  MB m = mb();
  m.X = mAt({x, CURB, z}, yaw);
  m.st = S(0x3a3c40, M_METAL, .5f, 0, .4f);
  for (float a : {-.8f, .8f}) {
    m.cyl({a, 0, -.28f}, {a, .76f, .28f}, .014f, .014f, 5, false);
    m.cyl({a, 0, .28f}, {a, .76f, -.28f}, .014f, .014f, 5, false);
  }
  m.st = S(0x7a2a5a, M_CLOTH, .9f);
  m.box({0, .775f, 0}, {.95f, .012f, .36f});
  patch(m, 16, 1, [](float u, float v) { return vec3{lerp(-.95f, .95f, u), lerp(.44f, .775f, v), .362f + .015f * sinf(u * 40) * (1 - v)}; });
  decal(m, {-.42f, .46f, .385f}, {.84f, 0, 0}, {0, .29f, 0}, tCD);
  Rng r(5);
  static const unsigned c[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0xf4f0e4, 0x1a7a3c, 0x222228, 0xe5186f};
  for (int i = 0; i < 10; i++)
    for (int j = 0; j < 4; j++) {
      m.st = S(c[r.i(7)], M_PLAIN, .25f);
      mat4 X = m.X;
      m.X = X * mTrans({-.84f + i * .135f, .80f, -.24f + j * .15f}) * mQuat(qaxis({1, 0, 0}, .35f));
      m.box({0, 0, 0}, {.058f, .005f, .062f});
      m.X = X;
    }
  for (int i = 0; i < 5; i++)
    for (int j = 0; j < 3; j++) {
      vec3 p{.56f + j * .13f, .80f, -.24f + i * .11f};
      m.st = S(0x0c0c10, M_CARPAINT, .3f);
      for (float s : {-.026f, .026f}) m.cyl(p + vec3{s, 0, 0}, p + vec3{s, .006f, .008f}, .023f, .023f, 8);
    }
  solid(SOL_BOX, {x, 0, z}, {.96f, 0, .37f}, yaw, 0, CURB + .79f, CURB + .79f, SF_WOOD, true);
}

void Kit::couch(float x, float z, float yaw) {  // free to a good home; seat front edge grinds
  float by = ground(x, z, 1).y;
  MB m = mb();
  m.X = mAt({x, by, z}, yaw);
  Finish f = S(0x8a5a3a, M_CLOTH, .95f), d = S(0x6a4028, M_CLOTH, .95f);
  m.st = d;
  m.roundBox({0, .22f, 0}, {.98f, .16f, .40f}, .04f);
  m.st = f;
  for (float s : {-.46f, .46f}) {
    m.roundBox({s, .44f, -.05f}, {.45f, .09f, .36f}, .05f);
    m.roundBox({s, .68f, .30f}, {.45f, .24f, .10f}, .06f);
  }
  for (float s : {-1.f, 1.f}) m.roundBox({s * 1.02f, .38f, 0}, {.12f, .28f, .42f}, .06f);
  m.st = d;
  m.roundBox({0, .52f, .42f}, {1.02f, .36f, .05f}, .03f);
  m.st = S(0x2a1c12, M_WOOD);
  for (float a : {-.9f, .9f})
    for (float b : {-.33f, .33f}) m.box({a, .03f, b}, {.03f, .04f, .03f});
  decal(m, {.30f, .56f, .175f}, {-.52f, 0, 0}, {0, .40f, .02f}, tHydro);
  vec3 fw = yawDir(yaw), rt{-fw.z, 0, fw.x}, c{x, 0, z};
  solid(SOL_BOX, c - rt * .06f, {.92f, 0, .36f}, yaw, 0, by + .52f, by + .52f, SF_WOOD, true);
  solid(SOL_BOX, c + rt * .38f, {1.1f, 0, .11f}, yaw, 0, by + .89f, by + .89f, SF_WOOD, true);
  for (float s : {-1.02f, 1.02f}) solid(SOL_BOX, c + fw * s, {.12f, 0, .42f}, yaw, 0, by + .66f, by + .66f, SF_WOOD, true);
}

void Kit::aFrame(float x, float z, float yaw, vec4 uv) {
  MB m = mb();
  m.X = mAt({x, CURB, z}, yaw);
  for (float s : {-1.f, 1.f}) {
    m.st = S(0x5a3c22, M_WOOD, .7f);
    vec3 a{s * .26f, .02f, -.32f * s}, r{0, 0, .64f * s}, u{-s * .22f, .92f, 0};
    m.quad(a, a + r, a + r + u, a + u);
    decal(m, a + r + vec3{s * .006f, .05f, -.03f * s}, {0, 0, -.58f * s}, u * .9f, uv);
  }
  solid(SOL_BOX, {x, 0, z}, {.26f, 0, .32f}, yaw, 0, CURB + .94f, CURB + .94f, SF_WOOD, true);
}

void Kit::fruitStand(float x, float z, float w) {  // tiered produce boxes against the deli front (north side, faces +z)
  MB m = mb();
  m.X = mAt({x, CURB, z});
  m.st = S(0x1a7a3c, M_WOOD, .7f);
  for (int j = 0; j < 3; j++) m.box({0, .22f + j * .17f, -.30f - j * .24f}, {w * .5f, .22f + j * .17f, .13f});
  Rng r(6);
  static const unsigned fc[] = {0xe8861c, 0xc21d1d, 0x7ab040, 0xf2c230, 0x6a2a4a, 0xf0a08a, 0x3f7a2a};
  int n = (int)(w / .44f);
  for (int j = 0; j < 3; j++)
    for (int i = 0; i < n; i++) {
      float cx = -w * .5f + (i + .5f) * w / n, y = .44f + j * .34f, zz = -.30f - j * .24f;
      m.st = S(0xb8905c, M_WOOD, .8f);
      for (float s : {-1.f, 1.f}) {
        m.box({cx, y + .05f, zz + s * .115f}, {w / n * .47f, .05f, .008f});
        m.box({cx + s * w / n * .46f, y + .05f, zz}, {.008f, .05f, .115f});
      }
      vec3 c = rgb(fc[(i * 3 + j * 2) % 7]);
      for (int k = 0; k < 10; k++) {
        m.st = S(c * r.r(.82f, 1.12f), M_PLAIN, .45f);
        m.ball({cx + ((k % 5) - 2) * .078f, y + .07f + r.r(0, .035f), zz + (k / 5 ? .05f : -.05f)}, {.046f, .044f, .046f}, 7, 4);
      }
    }
  decal(m, {-w * .3f, .12f, -.165f}, {w * .6f, 0, 0}, {0, .24f, 0}, tFresh);
  solidBox({x - w * .5f, 0, z - .9f}, {x + w * .5f, CURB + .55f, z - .16f}, SF_WOOD, true);
}

void Kit::gumball(float x, float z, unsigned c) {
  MB m = mb();
  m.X = mAt({x, CURB, z});
  m.st = S(0x2a2c30, M_METAL, .5f, 0, .4f);
  m.cyl({0, 0, 0}, {0, .04f, 0}, .15f, .13f, 12);
  m.cyl({0, .04f, 0}, {0, .72f, 0}, .025f, .025f, 7, false);
  m.st = S(c, M_CARPAINT, .3f);
  m.roundBox({0, .82f, 0}, {.10f, .11f, .10f}, .02f);
  m.cyl({0, 1.20f, 0}, {0, 1.26f, 0}, .10f, .06f, 14);
  Rng r((int)(x * 9));
  static const unsigned g[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0xf4f0e4, 0x3fae5a, 0xe5186f};
  for (int i = 0; i < 34; i++) {
    m.st = S(g[r.i(6)], M_CARPAINT, .3f);
    vec3 d = r.dir();
    m.ball(vec3{0, 1.05f, 0} + vec3{d.x * .115f, d.y * .11f, d.z * .115f}, {.03f, .03f, .03f}, 6, 4);
  }
  MB gl(&glass);
  gl.X = m.X;
  gl.st = S(0xb0c4c4, M_PANE, .05f);
  gl.ball({0, 1.06f, 0}, {.155f, .15f, .155f}, 14, 9);
  m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
  m.cyl({0, .82f, .10f}, {0, .82f, .125f}, .035f, .035f, 10);
  solid(SOL_CYL, {x, 0, z}, {.13f, 0, .13f}, 0, 0, CURB + 1.26f, CURB + 1.26f, SF_METAL, true);
}

void Kit::polePennant(float x, float z, float y, float side, int k) {  // festival banner on a lamp post, facing up and down the street
  MB m = mb();
  m.st = S(0x24302c, M_METAL, .5f, 0, .2f);
  for (float q : {y, y + 1.62f}) m.cyl({x, q, z}, {x, q, z + side * .78f}, .018f, .018f, 6);
  for (float s : {-1.f, 1.f}) {
    float a = side > 0 ? .12f : -.72f;
    decal(m, {x + s * .012f, y + .02f, z + (s > 0 ? a + .60f : a)}, {0, 0, s > 0 ? -.60f : .60f}, {0, 1.58f, 0}, tPole[k & 1], 0, {.78f, .78f, .78f});
  }
}

// Clothes line: shirts, trousers and a sheet pegged along a sagging cord.
void Kit::laundry(vec3 a, vec3 b, int seed) {
  Rng r(seed);
  auto p = sag(a, b, .35f, 24);
  wire(p, .008f, 0xd8d4c8);
  MB m = mb();
  vec3 d = norm(flat(b - a)), n = norm(cross(d, vec3{0, 1, 0}));
  static const unsigned c[] = {0xe8e4d8, 0x3a5a9a, 0xb83a3a, 0xe0b84a, 0x5a8a6a, 0xe5a0b0, 0x2c2e36, 0x6ab0d0};
  float s = 1, L = len(b - a);
  while (s < L - 1.4f) {
    int k = r.i(3);
    float w = k == 0 ? 1.1f : .62f, h = k == 0 ? 1.0f : k == 1 ? .72f : .95f;
    float t0 = s / L, t1 = (s + w) / L;
    auto top = [&](float u) {
      float t = lerp(t0, t1, u);
      return lerp(a, b, t) - vec3{0, .35f * 4 * t * (1 - t), 0};
    };
    m.st = S(c[r.i(8)], M_CLOTH, .9f);
    float ph = r.r(0, 6), sw = r.r(.04f, .16f);
    auto piece = [&](float u0, float u1, float v0, float v1) {
      patch(m, 4, 3, [&](float u, float v) {
        float U = lerp(u0, u1, u), V = lerp(v0, v1, v);
        return top(U) - vec3{0, V * h, 0} + n * (V * (sw + .05f * sinf(U * 7 + ph)));
      });
    };
    if (k == 0)
      piece(0, 1, 0, 1);
    else if (k == 1) {
      piece(.2f, .8f, 0, 1);
      piece(0, .2f, .02f, .42f);
      piece(.8f, 1, .02f, .42f);
    } else {
      piece(.15f, .85f, 0, .32f);
      piece(.15f, .47f, .32f, 1);
      piece(.53f, .85f, .32f, 1);
    }
    s += w + r.r(.15f, .5f);
  }
}
