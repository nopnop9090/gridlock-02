// GRIDLOCK '02 - block-party dressing and kerb clutter

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "world/solids.h"
#include "world/kit.h"

// ---- block-party dressing and kerb clutter ----------------------------------
std::vector<vec3> Kit::sag(vec3 a, vec3 b, float drop, int n) {
  std::vector<vec3> p;
  for (int i = 0; i <= n; i++) {
    float t = (float)i / n;
    p.push_back(lerp(a, b, t) - vec3{0, drop * 4 * t * (1 - t), 0});
  }
  return p;
}

void Kit::wire(const std::vector<vec3> &p, float r, unsigned c) {
  MB m = mb();
  m.st = S(c, M_PLAIN, .7f);
  for (size_t i = 0; i + 1 < p.size(); i++) m.cyl(p[i], p[i + 1], r, r, 4, false);
}

void Kit::stringLights(vec3 a, vec3 b, float drop) {
  int n = std::max(6, (int)(len(b - a) / .62f));
  auto p = sag(a, b, drop, n);
  wire(p, .010f);
  MB m = mb();
  static const unsigned c[] = {0xffc870, 0xffc870, 0xff6a5a, 0xffc870, 0x70c8ff, 0xffc870, 0x9aff8a};
  for (int i = 1; i < n; i++) {
    m.st = S(0x202020, M_PLAIN);
    m.box(p[i] - vec3{0, .03f, 0}, {.012f, .025f, .012f}, 12);
    m.st = S(c[i % 7], M_GLOW, .4f, .12f);
    m.ball(p[i] - vec3{0, .09f, 0}, {.036f, .046f, .036f}, 6, 4);
  }
}

void Kit::pennants(vec3 a, vec3 b, float drop, int seed) {
  int n = std::max(6, (int)(len(b - a) / .42f));
  auto p = sag(a, b, drop, n);
  wire(p, .008f, 0xe8e4d8);
  MB m = mb();
  Rng r(seed);
  static const unsigned c[] = {0xe5186f, 0xf7b32b, 0x1f8fb0, 0xf26430, 0x7a50e0, 0x3fae5a};
  vec3 d = norm(b - a), s = norm(cross(d, vec3{0, 1, 0}));
  for (int i = 0; i < n; i++) {
    m.st = S(c[(i + seed) % 6], M_CLOTH, .9f);
    vec3 q = lerp(p[i], p[i + 1], .08f), w = lerp(p[i], p[i + 1], .92f), t = (q + w) * .5f - vec3{0, .42f, 0} + s * r.r(-.12f, .12f),
         nn = norm(cross(w - q, t - q));
    uint32_t k = m.vert(q, nn, {0, 0});
    m.vert(w, nn, {1, 0});
    m.vert(t, nn, {.5f, 1});
    m.tri(k, k + 1, k + 2);
  }
}

// Vinyl banner hung between two cables, printed on both sides. a = lower left corner for a viewer facing it, r = width vector.
void Kit::banner(vec3 a, vec3 r, float h, vec4 uv) {
  MB m = mb();
  vec3 n = norm(cross(r, vec3{0, 1, 0}));
  for (float s : {1.f, -1.f}) {
    m.st = S({1, 1, 1}, M_SIGN, .6f, .02f);
    patch(
        m, 24, 2,
        [&](float u, float v) {
          float k = s > 0 ? u : 1 - u;
          return a + r * k + vec3{0, h * v, 0} + n * (.07f * sinf(k * 17) * (1 - v * .6f) + s * .006f);
        },
        uv);
  }
}

void Kit::sneakers(vec3 p, unsigned c, int seed) {
  MB m = mb();
  Rng rr(seed);
  m.st = S(0xe8e4d8, M_CLOTH);
  for (float s : {-1.f, 1.f}) {
    float drop = .38f + (s > 0 ? .10f : 0);
    vec3 q = p + vec3{0, -drop, s * .06f};
    m.st = S(0xe8e4d8, M_CLOTH);
    m.cyl(p, q, .006f, .006f, 4, false);
    m.X = mTrans(q) * mYaw(rr.r(0, 6)) * mQuat(qaxis({0, 0, 1}, -1.15f));
    m.st = S(c, M_CLOTH, .7f);
    Ring b[] = {{{-.04f, -.03f, 0}, {.05f, 0, 0}, {0, 0, .042f}, rgb(c)},
                {{-.03f, -.10f, 0}, {.06f, 0, 0}, {0, 0, .045f}, rgb(c)},
                {{.02f, -.15f, 0}, {.11f, 0, 0}, {0, 0, .048f}, rgb(c)},
                {{.025f, -.175f, 0}, {.12f, 0, 0}, {0, 0, .048f}, rgb(c)}};
    m.loft(b, 4, 10);
    m.st = S(0xf4f0e6, M_PLAIN, .5f);
    m.box({.025f, -.19f, 0}, {.13f, .016f, .05f});
    m.X = mat4();
  }
}

void Kit::meter(float x, float z, float yaw) {
  MB m = mb();
  m.X = mAt({x, CURB, z}, yaw);
  m.st = S(0x8d9396, M_METAL, .45f, 0, .7f);
  m.cyl({0, 0, 0}, {0, 1.12f, 0}, .032f, .032f, 8, false);
  m.cyl({0, 0, 0}, {0, .03f, 0}, .07f, .06f, 10);
  m.st = S(0x6a7074, M_METAL, .4f, 0, .6f);
  m.roundBox({0, 1.22f, 0}, {.065f, .10f, .085f}, .02f);
  m.st = S(0x9aa4a8, M_METAL, .3f, 0, .8f);
  m.cyl({-.055f, 1.32f, 0}, {.055f, 1.32f, 0}, .086f, .086f, 14);
  for (float s : {-1.f, 1.f}) decal(m, {.058f * s, 1.29f, .05f * s}, {0, 0, -.10f * s}, {0, .09f, 0}, tMeter);
  solid(SOL_CYL, {x, 0, z}, {.045f, 0, .045f}, 0, 0, CURB + 1.4f, CURB + 1.4f, SF_METAL, true);
}

void Kit::garbage(float x, float z, int n, int seed, float r0) {  // black bags heaped at the kerb, plus a broken-down box
  MB m = mb();
  Rng r(seed);
  float by = ground(x, z, 1).y;
  for (int i = 0; i < n; i++) {
    float a = r.r(0, TAU), d = i < n * 2 / 3 ? r.r(.1f, r0) : r.r(0, .2f), s = r.r(.20f, .30f), y = by + (i < n * 2 / 3 ? 0 : .30f);
    vec3 c{x + cosf(a) * d * 1.3f, y, z + sinf(a) * d * .55f};
    vec3 col = rgb(r.chance(.75f) ? 0x17181b : r.chance(.5f) ? 0xd8d8d2 : 0x2c4a7a);
    m.X = mAt(c, r.r(0, 6));
    m.st = S(col, M_PLAIN, .28f);
    float ph = r.r(0, 6);
    patch(m, 12, 7, [&](float u, float v) {
      float t = u * TAU, h = v < .82f ? sinf(v / .82f * PI * .86f + .12f) : lerp(.30f, .10f, (v - .82f) / .10f) + (v > .93f ? .12f : 0.f),
            w = 1 + .10f * sinf(t * 3 + ph) + .07f * sinf(t * 7 + ph + v * 5);
      return vec3{cosf(t) * h * s * w, s * 1.75f * powf(v, .85f), sinf(t) * h * s * w};
    });
    m.X = mat4();
  }
  if (r.chance(.8f)) {
    m.X = mAt({x + r0 * 1.5f, by, z}, r.r(-.4f, .4f)) * mQuat(qaxis({0, 0, 1}, .28f));
    m.st = S(0xa87c4c, M_PLAIN, .9f);
    m.box({0, .32f, 0}, {.03f, .32f, .30f});
    m.st = S(0xc8a878, M_PLAIN, .9f);
    m.box({.032f, .32f, 0}, {.002f, .32f, .025f});
    m.X = mat4();
  }
  solid(SOL_BOX, {x, 0, z}, {r0 * 1.35f + .12f, 0, r0 * .55f + .18f}, 0, 0, by + .42f, by + .42f, SF_CONCRETE, true);
}

void Kit::crate(MB &m, vec3 p, float yaw, unsigned c, int fill) {  // milk crate; fill 1 records, 2 fruit
  mat4 X = m.X;
  m.X = X * mAt(p, yaw);
  m.st = S(c, M_PLAIN, .5f);
  const float h = .14f, w = .165f;
  for (float s : {-1.f, 1.f}) {
    m.box({0, h, s * w}, {w, .02f, .007f});
    m.box({s * w, h, 0}, {.007f, .02f, w});
    for (float y : {.025f, h * 2 - .02f}) {
      m.box({0, y, s * w}, {w, .022f, .008f});
      m.box({s * w, y, 0}, {.008f, .022f, w});
    }
    for (int i = -2; i <= 2; i++) {
      m.box({i * w * .49f, h, s * w}, {.012f, h, .007f}, 12);
      m.box({s * w, h, i * w * .49f}, {.007f, h, .012f}, 12);
    }
  }
  m.box({0, .012f, 0}, {w, .010f, w});
  Rng r((int)(p.x * 31 + p.z * 17 + p.y * 7) + 9);
  static const unsigned rc[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0xf4f0e4, 0x1a7a3c, 0x222228, 0xe5186f};
  if (fill == 1)
    for (int i = 0; i < 9; i++) {
      m.st = S(rc[r.i(7)], M_PLAIN, .6f);
      m.box({-.13f + i * .032f, .19f, 0}, {.008f, .155f, .15f});
    }
  if (fill == 2) {
    static const unsigned fc[] = {0xe8861c, 0xc21d1d, 0x7ab040, 0xf2c230};
    unsigned q = fc[r.i(4)];
    for (int i = 0; i < 9; i++) {
      m.st = S(rgb(q) * r.r(.85f, 1.1f), M_PLAIN, .45f);
      m.ball({-.10f + (i % 3) * .10f, .25f + r.r(0, .03f), -.10f + (i / 3) * .10f}, {.055f, .052f, .055f}, 8, 5);
    }
  }
  m.X = X;
}

void Kit::bikeRack(float x, float z, float yaw, int bikes) {
  MB m = mb();
  m.X = mAt({x, CURB, z}, yaw);
  static const unsigned fc[] = {0xd8301f, 0x2f8fd0, 0x3a3e42};
  for (int i = 0; i < 3; i++) {
    float q = (i - 1) * .75f;
    m.st = S(0x9aa0a4, M_METAL, .35f, 0, .85f);
    std::vector<vec3> a;
    for (int k = 0; k <= 8; k++) {
      float t = PI * k / 8;
      a.push_back({q, .62f + sinf(t) * .24f, -cosf(t) * .24f});
    }
    a.insert(a.begin(), {q, 0, -.24f});
    a.push_back({q, 0, .24f});
    m.tube(a, .024f, 7);
    if (i >= bikes) continue;
    // a locked ten-speed leaning on the hoop
    mat4 X = m.X;
    m.X = X * mTrans({q + .10f, 0, 0}) * mYaw(PI / 2) * mQuat(qaxis({1, 0, 0}, .13f));
    m.st = S(0x18181a, M_RUBBER, .8f);
    for (float w : {-.50f, .52f}) {
      vec3 o{w, .33f, 0};
      for (int k = 0; k < 18; k++) {
        float s = TAU * k / 18, t = TAU * (k + 1) / 18;
        m.st = S(0x18181a, M_RUBBER, .8f);
        m.cyl(o + vec3{cosf(s) * .32f, sinf(s) * .32f, 0}, o + vec3{cosf(t) * .32f, sinf(t) * .32f, 0}, .014f, .014f, 5, false);
        m.st = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
        if (k % 2 == 0) m.cyl(o, o + vec3{cosf(s) * .30f, sinf(s) * .30f, 0}, .0025f, .0025f, 3, false);
      }
      m.cyl(o - vec3{0, 0, .05f}, o + vec3{0, 0, .05f}, .02f, .02f, 6);
    }
    m.st = S(fc[i], M_CARPAINT, .3f);
    vec3 bb{-.06f, .29f, 0}, st{-.17f, .80f, 0}, hd{.35f, .78f, 0}, rw{-.50f, .33f, 0}, fw{.52f, .33f, 0};
    m.cyl(bb, st, .015f, .015f, 6);
    m.cyl(st - vec3{0, .05f, 0}, hd, .015f, .015f, 6);
    m.cyl(bb, hd - vec3{0, .08f, 0}, .017f, .017f, 6);
    m.cyl(bb, rw, .010f, .010f, 5);
    m.cyl(st - vec3{0, .05f, 0}, rw, .009f, .009f, 5);
    m.cyl(hd + vec3{.0f, .06f, 0}, fw, .012f, .011f, 5);
    m.st = S(0x18181a, M_RUBBER, .7f);
    m.roundBox(st + vec3{-.02f, .06f, 0}, {.12f, .022f, .05f}, .018f);
    vec3 hb = hd + vec3{.03f, .10f, 0};
    m.cyl(hb - vec3{0, 0, .20f}, hb + vec3{0, 0, .20f}, .012f, .012f, 6);
    for (float s : {-.20f, .20f}) m.tube({hb + vec3{0, 0, s}, hb + vec3{.10f, -.02f, s}, hb + vec3{.09f, -.13f, s}, hb + vec3{0, -.15f, s}}, .012f, 5);
    m.st = S(0x8a9094, M_METAL, .3f, 0, .9f);
    m.cyl(bb - vec3{0, 0, .035f}, bb + vec3{0, 0, .012f}, .09f, .09f, 14);
    m.cyl(bb + vec3{-.12f, -.12f, .06f}, bb + vec3{.12f, .12f, -.06f}, .010f, .010f, 4);
    m.st = S(0xf2c21a, M_RUBBER, .6f);
    std::vector<vec3> lk;
    for (int k = 0; k <= 9; k++) {
      float t = TAU * k / 9;
      lk.push_back({-.02f + cosf(t) * .11f, .62f + sinf(t) * .11f, -.05f + sinf(t * 2) * .03f});
    }
    m.tube(lk, .011f, 5);
    m.X = X;
  }
  solid(SOL_BOX, {x, 0, z}, {.85f, 0, bikes ? .55f : .28f}, yaw, 0, CURB + .88f, CURB + .88f, SF_METAL, true);
}
