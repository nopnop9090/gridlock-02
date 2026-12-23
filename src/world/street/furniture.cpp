// GRIDLOCK '02 - lamps, hydrants, benches, trees, ramps, the subway entrance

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

void Kit::lamp(float x, float z, float yaw) {
  MB m = mb();
  m.X = mAt({x, CURB, z}, yaw);
  m.st = S(0x24302c, M_METAL, .5f, 0, .2f);
  m.cyl({0, 0, 0}, {0, .5f, 0}, .17f, .13f, 12);
  m.cyl({0, .5f, 0}, {0, 7.2f, 0}, .085f, .06f, 10);
  std::vector<vec3> a;
  for (int i = 0; i <= 8; i++) {
    float t = i / 8.f;
    a.push_back({t * 2.1f, 7.2f + sinf(t * PI * .5f) * .75f, 0});
  }
  m.tube(a, .04f, 8);
  m.box({2.3f, 7.9f, 0}, {.38f, .07f, .14f});
  m.st = S(0xffe2b0, M_GLOW, .5f, .55f);
  m.box({2.32f, 7.82f, 0}, {.28f, .02f, .1f});
  if (x != 0 || z != 0) emit.push_back({6, xform(m.X, {2.32f, 7.7f, 0})});
  solid(SOL_CYL, {x, 0, z}, {.12f, 0, .12f}, 0, 0, 7, 7, SF_METAL, true);
}

void Kit::hydrant(float x, float z, float yaw) {
  MB m = mb();
  m.X = mAt({x, CURB, z}, yaw);
  m.st = S(0xb8261c, M_METAL, .45f);
  m.cyl({0, 0, 0}, {0, .06f, 0}, .19f, .19f, 14);
  m.cyl({0, .06f, 0}, {0, .56f, 0}, .115f, .105f, 14);
  m.st = S(0xc9ccd0, M_METAL, .4f, 0, .8f);
  m.cyl({0, .56f, 0}, {0, .6f, 0}, .15f, .15f, 14);
  m.ball({0, .6f, 0}, {.125f, .12f, .125f}, 14, 8);
  m.cyl({0, .7f, 0}, {0, .78f, 0}, .035f, .03f, 6);
  m.st = S(0xb8261c, M_METAL, .45f);
  m.cyl({0, .42f, -.2f}, {0, .42f, .2f}, .055f, .055f, 10);
  m.cyl({0, .4f, 0}, {.2f, .4f, 0}, .08f, .08f, 12);
  solid(SOL_CYL, {x, 0, z}, {.17f, 0, .17f}, 0, 0, .86f, .86f, SF_METAL, true);
  if (yaw != 0) {
    emit.push_back({0, vec3{x, CURB + .4f, z} + yawDir(yaw) * .22f});
  }
}

void Kit::mailbox(float x, float z, float yaw) {
  MB m = mb();
  m.X = mAt({x, CURB, z}, yaw);
  m.st = S(0x1e3f7d, M_CARPAINT, .4f);
  m.roundBox({0, .68f, 0}, {.29f, .46f, .27f}, .03f);
  std::vector<Ring> r;
  for (int i = 0; i <= 1; i++) r.push_back({{i ? .29f : -.29f, 1.12f, 0}, {0, .24f, 0}, {0, 0, .27f}, rgb(0x1e3f7d), M_CARPAINT, .4f});
  m.loft(r.data(), 2, 20);
  for (float a : {-.22f, .22f})
    for (float b : {-.2f, .2f}) m.box({a, .11f, b}, {.03f, .11f, .03f});
  m.st = S(0x16305e, M_METAL, .5f);
  m.box({.3f, 1.16f, 0}, {.02f, .07f, .2f});
  sign(xform(m.X, {-.22f, .62f, .275f}), xdir(m.X, {.44f, 0, 0}), {0, .28f, 0}, tMail);
  sign(xform(m.X, {.22f, .62f, -.275f}), xdir(m.X, {-.44f, 0, 0}), {0, .28f, 0}, tMail);
  solid(SOL_BOX, {x, 0, z}, {.3f, 0, .28f}, yaw, 0, 1.4f, 1.4f, SF_METAL, true);
}

void Kit::newsbox(float x, float z, float yaw, int k) {
  MB m = mb();
  m.X = mAt({x, CURB, z}, yaw);
  unsigned c[] = {0xb92020, 0x1f5fae, 0xd8a01c, 0x2c7a3c};
  m.st = S(c[k & 3], M_CARPAINT, .4f);
  m.roundBox({0, .72f, 0}, {.22f, .36f, .22f}, .02f);
  m.box({0, .18f, 0}, {.05f, .18f, .05f});
  m.box({0, .02f, 0}, {.2f, .02f, .2f});
  sign(xform(m.X, {.225f, .42f, .19f}), xdir(m.X, {0, 0, -.38f}), {0, .6f, 0}, tNews[k & 3]);
  solid(SOL_BOX, {x, 0, z}, {.23f, 0, .23f}, yaw, 0, 1.22f, 1.22f, SF_METAL, true);
}

void Kit::trash(float x, float z) {
  MB m = mb();
  m.X = mAt({x, CURB, z});
  m.st = S(0x1f5a34, M_METAL, .5f);
  for (int i = 0; i < 20; i++) {
    float a = TAU * i / 20;
    m.cyl({cosf(a) * .24f, .04f, sinf(a) * .24f}, {cosf(a) * .32f, .86f, sinf(a) * .32f}, .012f, .012f, 4, false);
  }
  for (float h : {.06f, .45f, .86f}) {
    float r = lerp(.24f, .32f, h / .86f);
    std::vector<vec3> p;
    for (int i = 0; i <= 20; i++) {
      float a = TAU * i / 20;
      p.push_back({cosf(a) * r, h, sinf(a) * r});
    }
    for (int i = 0; i < 20; i++) m.cyl(p[i], p[i + 1], .017f, .017f, 5, false);
  }
  m.st = S(0x20201f, M_CLOTH, .5f);
  m.cyl({0, .05f, 0}, {0, .78f, 0}, .2f, .29f, 12);
  Rng r((int)(x * 7 + z));
  for (int i = 0; i < 7; i++) {
    m.st = S(i & 1 ? 0xe8e2d2 : 0x9c6b3c, M_PLAIN);
    m.X = mAt({x + r.r(-.15f, .15f), CURB + .82f + r.r(0, .06f), z + r.r(-.15f, .15f)}, r.r(0, 6)) * mQuat(qaxis(r.dir(), 1));
    m.box({0, 0, 0}, {.07f, .05f, .05f});
  }
  solid(SOL_CYL, {x, 0, z}, {.32f, 0, .32f}, 0, 0, 1.0f, 1.0f, SF_METAL, true);
}

void Kit::payphone(float x, float z, float yaw) {
  MB m = mb();
  m.X = mAt({x, CURB, z}, yaw);
  m.st = S(0xaab0b4, M_METAL, .35f, 0, .85f);
  m.cyl({0, 0, 0}, {0, 1.1f, 0}, .06f, .06f, 10);
  m.box({-.2f, 1.55f, 0}, {.03f, .5f, .36f});
  for (float s : {-.36f, .36f}) m.box({.02f, 1.55f, s}, {.24f, .5f, .02f});
  m.box({.02f, 2.06f, 0}, {.26f, .03f, .38f});
  m.st = S(0x202226, M_METAL, .4f, 0, .3f);
  m.roundBox({-.08f, 1.5f, 0}, {.1f, .3f, .16f}, .02f);
  m.st = S(0x111111, M_RUBBER, .5f);
  m.cyl({.04f, 1.36f, -.11f}, {.04f, 1.62f, -.11f}, .028f, .028f, 8);
  for (float s : {-.385f, .385f}) sign(xform(m.X, {s < 0 ? .24f : -.2f, 1.72f, s}), xdir(m.X, {s < 0 ? -.44f : .44f, 0, 0}), {0, .2f, 0}, tPay, .12f);
  sign(xform(m.X, {-.235f, 1.18f, -.33f}), xdir(m.X, {0, 0, .66f}), {0, .25f, 0}, tPay, .10f);
  sign(xform(m.X, {-.235f, 1.46f, -.22f}), xdir(m.X, {0, 0, .44f}), {0, .55f, 0}, tPosters[3]);
  decal(m, {.025f, 1.70f, .14f}, {0, 0, -.28f}, {0, .09f, 0}, tPay, .1f);
  m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
  for (int i = 0; i < 12; i++) m.box({.022f, 1.60f - (i / 3) * .055f, .09f - (i % 3) * .05f}, {.006f, .018f, .017f});
  m.box({.022f, 1.30f, .04f}, {.006f, .04f, .06f});
  std::vector<vec3> cd;
  for (int i = 0; i <= 6; i++) {
    float t = i / 6.f;
    cd.push_back({.05f + .05f * sinf(t * PI), 1.36f - .22f * sinf(t * PI * .9f), lerp(-.11f, .08f, t)});
  }
  m.st = S(0x8a8e92, M_METAL, .3f, 0, .9f);
  for (int i = 0; i < 6; i++) m.cyl(cd[i], cd[i + 1], .008f, .008f, 5, false);
  for (float q : {1.36f, 1.62f}) {
    m.st = S(0x111111, M_RUBBER, .5f);
    m.cyl({.03f, q, -.11f}, {.075f, q, -.11f}, .034f, .034f, 10);
  }
  solid(SOL_BOX, {x, 0, z}, {.26f, 0, .38f}, yaw, 0, 2.2f, 2.2f, SF_METAL, true);
}

void Kit::bench(float x, float z, float yaw, const char *name) {
  float by = ground(x, z, 3).y;
  MB m = mb();
  m.X = mAt({x, by, z}, yaw);
  m.st = S(0x6b4a2a, M_WOOD, .7f);
  for (int i = 0; i < 4; i++) m.box({0, .45f, -.18f + i * .13f}, {.95f, .02f, .055f});
  for (int i = 0; i < 3; i++) m.box({0, .58f + i * .13f, .27f + i * .025f}, {.95f, .05f, .015f});
  m.st = S(0x23282a, M_METAL, .5f, 0, .3f);
  for (float s : {-.85f, 0.f, .85f}) {
    m.box({s, .22f, -.12f}, {.025f, .22f, .025f});
    m.box({s, .42f, .26f}, {.025f, .42f, .025f});
    m.box({s, .425f, .05f}, {.025f, .015f, .24f});
    if (s != 0) {
      m.box({s * 1.06f, .66f, .03f}, {.025f, .015f, .25f});
      m.box({s * 1.06f, .54f, -.19f}, {.02f, .12f, .02f});
    }
  }
  solid(SOL_BOX, {x, 0, z}, {.95f, 0, .25f}, yaw, 0, by + .47f, by + .47f, SF_WOOD, true);
  vec3 f = yawDir(yaw), r{-f.z, 0, f.x};
  vec3 c = vec3{x, by + .47f, z} - r * .24f;
  rail({c - f * .95f, c + f * .95f}, SF_WOOD, name);
}

void Kit::picnic(float x, float z, float yaw) {
  float by = ground(x, z, 3).y;
  MB m = mb();
  m.X = mAt({x, by, z}, yaw);
  m.st = S(0x8a5c34, M_WOOD, .7f);
  for (int i = 0; i < 5; i++) m.box({0, .74f, -.3f + i * .15f}, {1.0f, .022f, .068f});
  for (float s : {-.72f, .72f})
    for (int i = 0; i < 2; i++) m.box({0, .44f, s + (i - .5f) * .15f}, {1.0f, .022f, .068f});
  m.st = S(0x5a3c22, M_WOOD, .8f);
  for (float s : {-.75f, .75f}) {
    m.box({s, .38f, 0}, {.03f, .05f, .78f});
    m.box({s, .68f, 0}, {.03f, .04f, .36f});
    for (float q : {-1.f, 1.f}) {
      mat4 X = m.X;
      m.X = m.X * mTrans({s, .36f, q * .36f}) * mQuat(qaxis({1, 0, 0}, -q * .42f));
      m.box({0, 0, 0}, {.035f, .39f, .05f});
      m.X = X;
    }
  }
  solid(SOL_BOX, {x, 0, z}, {1.0f, 0, .37f}, yaw, 0, by + .76f, by + .76f, SF_WOOD, true);
  for (float s : {-.72f, .72f})
    solid(SOL_BOX, vec3{x, 0, z} + vec3{-sinf(yaw) * s, 0, cosf(yaw) * s}, {1.0f, 0, .14f}, yaw, 0, by + .46f, by + .46f, SF_WOOD, true);
  vec3 f = yawDir(yaw), r{-f.z, 0, f.x}, c{x, by + .765f, z};
  rail({c - r * .36f - f, c - r * .36f + f}, SF_WOOD, "Picnic Table");
  rail({c + r * .36f - f, c + r * .36f + f}, SF_WOOD, "Picnic Table");
}

void Kit::tree(float x, float z, float h, unsigned leaf, int seed, bool pit, int leaves) {
  Rng r(seed);
  float by = ground(x, z, 3).y;
  MB m = mb();
  m.X = mAt({x, by, z}, r.r(0, 6));
  if (pit) {
    m.st = S(0x3b2c20, M_ROOF);
    m.box({0, .01f, 0}, {.6f, .012f, .6f});
    m.st = S(0x2a2e2c, M_METAL, .6f);
    for (int s = 0; s < 4; s++) {
      float a = s * PI / 2;
      m.cyl({cosf(a) * .6f - sinf(a) * .6f, .02f, sinf(a) * .6f + cosf(a) * .6f}, {cosf(a) * .6f + sinf(a) * .6f, .02f, sinf(a) * .6f - cosf(a) * .6f}, .02f,
            .02f, 5);
    }
  }
  m.st = S(0x4a3a2c, M_WOOD, .9f, 0, 1);
  vec3 p{0, 0, 0};
  float rad = .13f;
  std::vector<vec3> tips;
  vec3 d{0, 1, 0};
  for (int i = 0; i < 5; i++) {
    vec3 q = p + d * (h * .11f);
    m.cyl(p, q, rad, rad * .88f, 9, false);
    rad *= .88f;
    p = q;
    d = norm(d + vec3{r.r(-.12f, .12f), .3f, r.r(-.12f, .12f)});
  }
  for (int b = 0; b < 9; b++) {
    float a = TAU * b / 9 + r.r(-.3f, .3f);
    vec3 q = p - vec3{0, r.r(0, h * .12f), 0}, e = norm(vec3{cosf(a), r.r(.5f, 1.4f), sinf(a)});
    float R0 = rad * .55f;
    for (int i = 0; i < 3; i++) {
      vec3 n = q + e * (h * r.r(.08f, .12f));
      m.cyl(q, n, R0, R0 * .65f, 6, false);
      R0 *= .65f;
      q = n;
      e = norm(e + r.dir() * .45f + vec3{0, .15f, 0});
      tips.push_back(q);
    }
  }
  vec3 lc = rgb(leaf);
  vec3 ctr = p + vec3{0, h * .16f, 0};
  for (int i = 0; i < leaves; i++) {
    vec3 t = tips[r.i((int)tips.size())] + r.dir() * r.r(.05f, h * .13f);
    vec3 n = norm(norm(t - ctr) + r.dir() * .7f), u = norm(cross(n, r.dir())), w = cross(n, u);
    float s = r.r(.16f, .30f) * (leaves < 500 ? 1.2f : 1);
    float k = r.r(.7f, 1.15f);
    m.st = S(vec3{lc.x * k, lc.y * k * r.r(.9f, 1.1f), lc.z * k}, M_LEAF, .8f);
    vec2 o{(float)r.i(9), (float)r.i(9)};
    vec3 nn = norm(norm(t - ctr) * 1.3f + n * .4f);
    uint32_t a = m.vert(t - u * s - w * s, nn, {o.x, o.y});
    m.vert(t + u * s - w * s, nn, {o.x + 1, o.y});
    m.vert(t + u * s + w * s, nn, {o.x + 1, o.y + 1});
    m.vert(t - u * s + w * s, nn, {o.x, o.y + 1});
    m.tri(a, a + 1, a + 2);
    m.tri(a, a + 2, a + 3);
  }
  solid(SOL_CYL, {x, 0, z}, {.16f, 0, .16f}, 0, 0, by + 3, by + 3, SF_WOOD, true);
}

void Kit::planter(vec3 lo, vec3 hi, const char *name, int seed) {
  ledge(lo, hi, S(0x9a938a, M_STONE, .8f, 0, .1f), SF_CONCRETE, name, S(0xb5afa4, M_STONE, .6f, 0, .4f), false);
  MB m = mb();
  m.st = S(0x3b2c20, M_ROOF);
  m.bbox({lo.x + .22f, hi.y - .02f, lo.z + .22f}, {hi.x - .22f, hi.y + .012f, hi.z - .22f});
  Rng r(seed);
  for (int i = 0; i < 460; i++) {
    vec3 p{r.r(lo.x + .3f, hi.x - .3f), hi.y + r.r(.03f, .30f), r.r(lo.z + .3f, hi.z - .3f)};
    vec3 n = norm(r.dir() + vec3{0, .8f, 0}), u = norm(cross(n, r.dir())), w = cross(n, u);
    float s = r.r(.055f, .11f);
    m.st = S(r.chance(.12f) ? rgb(0xd8566a) : rgb(0x4c6e2c) * r.r(.7f, 1.3f), M_LEAF);
    m.quadUV(p - u * s - w * s, p + u * s - w * s, p + u * s + w * s, p - u * s + w * s, {0, 0, 1, 1});
  }
}

void Kit::cone(float x, float z) {
  float y = ground(x, z, 2).y;
  MB m = mb();
  m.X = mAt({x, y, z});
  m.st = S(0xf06a14, M_PLAIN, .5f);
  m.box({0, .015f, 0}, {.17f, .015f, .17f});
  m.cyl({0, .03f, 0}, {0, .3f, 0}, .12f, .068f, 14, false);
  m.cyl({0, .44f, 0}, {0, .66f, 0}, .042f, .02f, 14);
  m.st = S(0xf2f0ea, M_PLAIN, .4f);
  m.cyl({0, .3f, 0}, {0, .44f, 0}, .068f, .042f, 14, false);
}

void Kit::sawhorse(float x, float z, float yaw) {
  MB m = mb();
  m.X = mAt({x, 0, z}, yaw);
  m.st = S(0x2456a8, M_WOOD, .7f);
  m.box({0, .83f, 0}, {1.3f, .1f, .03f});
  for (float s : {-1.f, 1.f})
    for (float q : {-1.f, 1.f}) {
      mat4 X = m.X;
      m.X = X * mTrans({s, .42f, q * .16f}) * mQuat(qaxis({1, 0, 0}, -q * .36f));
      m.box({0, 0, 0}, {.045f, .44f, .025f});
      m.X = X;
    }
  for (float s : {-1.f, 1.f}) sign(xform(m.X, {-1.25f * s, .74f, .034f * s}), xdir(m.X, {2.5f * s, 0, 0}), {0, .18f, 0}, tPolice);
  solid(SOL_BOX, {x, 0, z}, {1.3f, 0, .12f}, yaw, 0, .93f, .93f, SF_WOOD, true);
  vec3 f = yawDir(yaw), c{x, .93f, z};
  rail({c - f * 1.3f, c + f * 1.3f}, SF_WOOD, "Police Barricade");
}

void Kit::jersey(float x, float z, float yaw, float L, unsigned col, int tag) {
  MB m = mb();
  m.X = mAt({x, 0, z}, yaw);
  m.st = S(col, M_STONE, .85f, 0, 1);
  float h = L * .5f;
  vec2 pr[] = {{.3f, 0}, {.3f, .08f}, {.12f, .33f}, {.08f, .8f}};
  for (int s = -1; s <= 1; s += 2)
    for (int i = 0; i < 3; i++) {
      vec3 a{-h * s, pr[i].y, pr[i].x * s}, b{h * s, pr[i].y, pr[i].x * s}, c{h * s, pr[i + 1].y, pr[i + 1].x * s}, d{-h * s, pr[i + 1].y, pr[i + 1].x * s};
      m.quad(a, b, c, d);
    }
  m.quad({-h, .8f, .08f}, {h, .8f, .08f}, {h, .8f, -.08f}, {-h, .8f, -.08f});
  for (int s = -1; s <= 1; s += 2)
    for (int i = 0; i < 3; i++)
      m.quad({h * s, pr[i].y, pr[i].x * s}, {h * s, pr[i].y, -pr[i].x * s}, {h * s, pr[i + 1].y, -pr[i + 1].x * s}, {h * s, pr[i + 1].y, pr[i + 1].x * s});
  if (tag >= 0)
    for (float s : {-1.f, 1.f})
      sign(xform(m.X, {-.8f * s, .34f, .123f * s}), xdir(m.X, {1.6f * s, 0, 0}), xdir(m.X, {0, .44f, -.037f * s}), tTags[(tag + (s > 0)) & 7]);
  solid(SOL_BOX, {x, 0, z}, {h, 0, .14f}, yaw, 0, .8f, .8f, SF_CONCRETE, true);
  vec3 f = yawDir(yaw), c{x, .8f, z};
  rail({c - f * h, c + f * h}, SF_CONCRETE, "Jersey Barrier");
}

void Kit::kicker(float x, float z, float yaw, float L, float w, float h, float by) {  // plywood launch ramp on cinder blocks, rises along +x
  MB m = mb();
  m.X = mAt({x, by, z}, yaw);
  m.st = S(0xc49a62, M_PLY, .55f);
  m.quad({-L, .005f, w}, {L, h, w}, {L, h, -w}, {-L, .005f, -w});
  m.st = S(0x8d6a40, M_WOOD, .8f);
  for (float s : {-1.f, 1.f}) {
    vec3 a{-L, 0, w * s}, b{L, 0, w * s}, c{L, h, w * s};
    uint32_t i = m.vert(a, {0, 0, s}, {0, 0});
    m.vert(b, {0, 0, s}, {2 * L, 0});
    m.vert(c, {0, 0, s}, {2 * L, h});
    m.tri(i, i + 1, i + 2);
  }
  m.quad({L, 0, w}, {L, 0, -w}, {L, h, -w}, {L, h, w});
  m.st = S(0xb8bcc0, M_METAL, .35f, 0, .9f);
  m.quad({-L - .12f, .003f, w}, {-L + .25f, .012f + h * .25f / (2 * L), w}, {-L + .25f, .012f + h * .25f / (2 * L), -w}, {-L - .12f, .003f, -w});
  solid(SOL_WEDGE, {x, 0, z}, {L, 0, w}, yaw, by, by, by + h, SF_WOOD, true);
}

void Kit::quarter(float x, float z, float yaw, float L, float w, float h, float deck, const char *name,
                  float by) {  // x,z = centre of the transition; rises along +x
  int si = solid(SOL_QUARTER, {x, 0, z}, {L, 0, w}, yaw, by, by, by + h, SF_WOOD);
  const Solid s = sol[si];
  MB m = mb();
  m.X = mAt({x, 0, z}, yaw);
  const int N = 18;
  std::vector<vec2> pr;
  float amax = asinf(2 * L / s.R);
  for (int i = 0; i <= N; i++) {
    float a = amax * i / N;
    pr.push_back({-L + s.R * sinf(a), by + s.R - s.R * cosf(a)});
  }
  m.st = S(0xb08a5a, M_PLY, .5f);
  float run = 0;
  for (int i = 0; i < N; i++) {
    float a0 = amax * i / N, a1 = amax * (i + 1) / N, r2 = run + len(pr[i + 1] - pr[i]);
    vec3 n0{-sinf(a0), cosf(a0), 0}, n1{-sinf(a1), cosf(a1), 0};
    uint32_t k = m.vert({pr[i].x, pr[i].y + .004f, w}, n0, {run, w});
    m.vert({pr[i + 1].x, pr[i + 1].y + .004f, w}, n1, {r2, w});
    m.vert({pr[i + 1].x, pr[i + 1].y + .004f, -w}, n1, {r2, -w});
    m.vert({pr[i].x, pr[i].y + .004f, -w}, n0, {run, -w});
    m.tri(k, k + 1, k + 2);
    m.tri(k, k + 2, k + 3);
    run = r2;
  }
  m.st = S(0x7c5c38, M_WOOD, .8f);
  for (float q : {-1.f, 1.f})
    for (int i = 0; i < N; i++) m.quad({pr[i].x, by, w * q}, {pr[i + 1].x, by, w * q}, {pr[i + 1].x, pr[i + 1].y, w * q}, {pr[i].x, pr[i].y, w * q});
  float x0 = L, x1 = L + 2 * deck;
  m.st = S(0xa27e50, M_WOOD, .7f);
  m.quad({x0, by + h, w}, {x1, by + h, w}, {x1, by + h, -w}, {x0, by + h, -w});
  m.st = S(0x6a4c2e, M_WOOD, .8f);
  m.quad({x1, by, w}, {x1, by, -w}, {x1, by + h, -w}, {x1, by + h, w});
  for (float q : {-1.f, 1.f}) m.quad({x0, by, w * q}, {x1, by, w * q}, {x1, by + h, w * q}, {x0, by + h, w * q});
  solid(SOL_BOX, vec3{x, 0, z} + yawDir(yaw) * (L + deck), {deck, 0, w}, yaw, by, by + h, by + h, SF_WOOD);
  m.st = S(0xc8ccd0, M_METAL, .28f, 0, .95f);
  m.cyl({L, by + h - .01f, -w}, {L, by + h - .01f, w}, .032f, .032f, 10);
  vec3 f = yawDir(yaw), r{-f.z, 0, f.x}, c = vec3{x, by + h + .02f, z} + f * L;
  rail({c - r * w, c + r * w}, SF_METAL, name);
}

void Kit::fence(vec3 a, vec3 b, float h) {
  MB m = mb();
  vec3 d = b - a;
  float L = len(d);
  d = norm(d);
  m.st = S(0x9aa0a2, M_METAL, .4f, 0, .8f);
  int n = std::max(1, (int)(L / 3));
  for (int i = 0; i <= n; i++) {
    vec3 p = lerp(a, b, (float)i / n);
    m.cyl(p, p + vec3{0, h, 0}, .035f, .035f, 8);
  }
  m.cyl(a + vec3{0, h, 0}, b + vec3{0, h, 0}, .025f, .025f, 6, false);
  m.cyl(a + vec3{0, .05f, 0}, b + vec3{0, .05f, 0}, .015f, .015f, 5, false);
  m.st = S(0xa8aeb0, M_FENCE);
  m.quadUV(a, b, b + vec3{0, h, 0}, a + vec3{0, h, 0}, {0, 0, L, h});
  float yaw = atan2f(d.z, d.x);
  solid(SOL_BOX, (a + b) * .5f, {L * .5f, 0, .05f}, yaw, 0, a.y + h, a.y + h, SF_METAL, true);
}

void Kit::busShelter(float x, float z, float yaw) {
  MB m = mb();
  m.X = mAt({x, CURB, z}, yaw);
  m.st = S(0x2a2e30, M_METAL, .4f, 0, .5f);
  for (float a : {-2.f, 2.f})
    for (float b : {-.6f, .6f}) m.box({a, 1.2f, b}, {.04f, 1.2f, .04f});
  m.roundBox({0, 2.46f, 0}, {2.2f, .07f, .85f}, .03f);
  m.box({0, .5f, .35f}, {1.3f, .03f, .18f});
  for (float a : {-1.f, 1.f}) m.box({a, .25f, .35f}, {.03f, .25f, .03f});
  m.box({2, 1.35f, 0}, {.06f, .95f, .62f});
  vec4 uv = tBus;
  sign(xform(m.X, {2.065f, .45f, .55f}), xdir(m.X, {0, 0, -1.1f}), {0, 1.75f, 0}, uv, .18f);
  sign(xform(m.X, {1.935f, .45f, -.55f}), xdir(m.X, {0, 0, 1.1f}), {0, 1.75f, 0}, uv, .18f);
  MB g(&glass);
  g.X = m.X;
  g.st = S(0x8fb0a8, M_PANE, .1f);
  g.quad({-2, .3f, .6f}, {2, .3f, .6f}, {2, 2.35f, .6f}, {-2, 2.35f, .6f});
  g.quad({-2, .3f, -.6f}, {-2, .3f, .6f}, {-2, 2.35f, .6f}, {-2, 2.35f, -.6f});
  vec3 f = yawDir(yaw), r{-f.z, 0, f.x}, c{x, 0, z};
  solid(SOL_BOX, c + r * .5f, {2.05f, 0, .12f}, yaw, 0, 2.6f, 2.6f, SF_METAL, true);
  solid(SOL_BOX, c + f * 2.f, {.08f, 0, .62f}, yaw, 0, 2.6f, 2.6f, SF_METAL, true);
}

void Kit::cartWheel(MB &m, vec3 h, float q) {  // pressed steel disc with holes and a red hub cap, on the outer face of a tyre; q is the side
  vec3 d{0, 0, q * .006f};
  m.st = S(0xd0d4d6, M_METAL, .35f, 0, .5f);
  m.cyl(h, h + d, .185f, .18f, 24);
  m.st = S(0x18181a, M_RUBBER, .8f);
  for (int i = 0; i < 6; i++) {
    float a = TAU * i / 6;
    vec3 o{cosf(a) * .115f, sinf(a) * .115f, 0};
    m.cyl(h + o, h + o + d * 1.4f, .036f, .036f, 10);
  }
  m.st = S(0xc21d1d, M_PLAIN, .35f);
  m.cyl(h, h + d * 5, .052f, .04f, 12);
}

void Kit::hotdog(float x, float z, float yaw) {
  MB m = mb();
  m.X = mAt({x, CURB, z}, yaw);
  m.st = S(0xaab0b4, M_PLAIN, .28f, 0, .75f);
  m.roundBox({0, .75f, 0}, {.85f, .38f, .42f}, .03f);
  m.box({0, 1.16f, 0}, {.9f, .03f, .47f});
  m.box({-.3f, 1.26f, .1f}, {.3f, .08f, .2f});
  m.st = S(0x18181a, M_RUBBER, .8f);
  for (float s : {-.45f, .45f})
    for (float q : {-.44f, .44f}) m.cyl({s, .26f, q - .035f}, {s, .26f, q + .035f}, .26f, .26f, 24);
  for (float s : {-.45f, .45f})
    for (float q : {-1.f, 1.f}) cartWheel(m, {s, .26f, q * .474f}, q);
  for (float s : {-1.f, 1.f}) sign(xform(m.X, {-.75f * s, .5f, .425f * s}), xdir(m.X, {1.5f * s, 0, 0}), {0, .46f, 0}, tHot);
  sign(xform(m.X, {.86f, .5f, .3f}), xdir(m.X, {0, 0, -.6f}), {0, .6f, 0}, tMenu);
  m.st = S(0xb0b4b8, M_METAL, .3f, 0, .9f);
  m.cyl({.4f, 1.15f, 0}, {.4f, 2.7f, 0}, .022f, .022f, 8);
  for (int i = 0; i < 12; i++) {
    float a = TAU * i / 12, b = TAU * (i + 1) / 12;
    m.st = S(i & 1 ? 0xf5c518 : 0x2456a8, M_CLOTH);
    vec3 t{.4f, 2.75f, 0}, p{.4f + cosf(a) * 1.15f, 2.3f, sinf(a) * 1.15f}, q{.4f + cosf(b) * 1.15f, 2.3f, sinf(b) * 1.15f};
    vec3 n = norm(cross(q - t, p - t));
    uint32_t k = m.vert(t, n, {0, 0});
    m.vert(p, n, {1, 0});
    m.vert(q, n, {0, 1});
    m.tri(k, k + 1, k + 2);
    vec3 dn{0, -.14f, 0};
    m.quad(p + dn, q + dn, q, p);
  }
  for (int i = 0; i < 6; i++) {
    m.st = S(i & 1 ? 0xc21d1d : 0xe8c020, M_PLAIN, .3f);
    m.cyl({.35f + i * .08f, 1.19f, -.25f}, {.35f + i * .08f, 1.37f, -.25f}, .028f, .018f, 8);
  }
  solid(SOL_BOX, {x, 0, z}, {.9f, 0, .48f}, yaw, 0, 1.3f, 1.3f, SF_METAL, true);
  emit.push_back({3, xform(m.X, {-.3f, 1.35f, .1f})});
}

void Kit::dumpster(float x, float z, float yaw, unsigned c, int tag) {  // low two-yard container, both long rims can be ground
  const float by = ground(x, z, 2).y, H = 1.0f;
  MB m = mb();
  m.X = mAt({x, by, z}, yaw);
  m.st = S(c, M_METAL, .6f);
  for (float s : {-1.f, 1.f}) {
    m.quad({-1.f * s, .13f, .72f * s}, {1.f * s, .13f, .72f * s}, {1.05f * s, H - .06f, .8f * s}, {-1.05f * s, H - .06f, .8f * s});
    for (float q : {-.7f, 0.f, .7f}) m.box({q, .54f, .765f * s}, {.04f, .40f, .035f});
    sign(xform(m.X, {-.62f * s, .2f, .815f * s}), xdir(m.X, {1.24f * s, 0, 0}), {0, .52f, 0}, tTags[(tag + (s > 0 ? 0 : 2)) & 7]);
    m.box({1.08f * s, .72f, 0}, {.05f, .05f, .5f});
  }
  m.box({0, .53f, 0}, {1.02f, .40f, .72f});
  m.st = S(0x8a9094, M_METAL, .4f, 0, .6f);
  for (float s : {-1.f, 1.f}) m.box({0, H - .03f, .8f * s}, {1.08f, .03f, .035f});
  m.st = S(0x1c1e1e, M_PLAIN, .6f);
  for (float s : {-.53f, .53f}) m.box({s, H - .035f, 0}, {.51f, .03f, .765f});
  m.st = S(0x18181a, M_RUBBER, .7f);
  for (float a : {-.8f, .8f})
    for (float b : {-.55f, .55f}) m.cyl({a, .08f, b - .04f}, {a, .08f, b + .04f}, .08f, .08f, 8);
  solid(SOL_BOX, {x, 0, z}, {1.05f, 0, .8f}, yaw, 0, by + H, by + H, SF_METAL, true);
  vec3 f = yawDir(yaw), r{-f.z, 0, f.x}, k{x, by + H + .005f, z};
  for (float s : {-.8f, .8f}) rail({k + r * s - f * 1.05f, k + r * s + f * 1.05f}, SF_METAL, "Dumpster");
}

void Kit::manhole(float x, float z, bool steam) {
  MB m = mb();
  m.st = S(0x3a3634, M_METAL, .55f, 0, .6f);
  m.cyl({x, .001f, z}, {x, .008f, z}, .42f, .42f, 24);
  m.st = S(0x24211f, M_METAL, .7f, 0, .4f);
  for (int i = -3; i <= 3; i++)
    for (int j = -3; j <= 3; j++)
      if (i * i + j * j < 11) m.box({x + i * .1f, .009f, z + j * .1f}, {.03f, .004f, .03f});
  if (steam) emit.push_back({2, {x, .02f, z}});
}

void Kit::steamStack(float x, float z) {
  MB m = mb();
  m.X = mAt({x, 0, z});
  for (int i = 0; i < 7; i++) {
    m.st = S(i & 1 ? 0xf2efe8 : 0xf06a14, M_PLAIN, .5f);
    float a = i * .42f, b = a + .42f;
    m.cyl({0, a, 0}, {0, b, 0}, .27f, .27f, 18, i == 6);
  }
  m.st = S(0xf06a14, M_PLAIN);
  m.cyl({0, 0, 0}, {0, .06f, 0}, .5f, .42f, 18);
  solid(SOL_CYL, {x, 0, z}, {.3f, 0, .3f}, 0, 0, 3, 3, SF_METAL, true);
  emit.push_back({2, {x, 2.95f, z}});
}

void Kit::subway(float x0, float x1, float z0, float z1) {  // stair opening runs along x, entered from the west end
  MB m = mb();
  float y = CURB;
  m.st = S(0x6a6a66, M_STONE, .8f, 0, .1f);
  m.quad({x0, -3, z0}, {x1, -3, z0}, {x1, y, z0}, {x0, y, z0});
  m.quad({x1, -3, z1}, {x0, -3, z1}, {x0, y, z1}, {x1, y, z1});
  m.quad({x1, -3, z0}, {x1, -3, z1}, {x1, y, z1}, {x1, y, z0});
  m.st = S(0x8a8a84, M_SIDEWALK, .8f);
  int n = 16;
  for (int i = 0; i < n; i++) {
    float xa = lerp(x0, x1, (float)i / n), h = y - (i + 1) * .19f;
    m.bbox({xa, h - .3f, z0}, {xa + (x1 - x0) / n + .02f, h, z1}, 4);
  }
  Finish gr = S(0x1f5a3c, M_METAL, .42f);
  m.st = gr;
  auto side = [&](vec3 a, vec3 b, const char *nm) {
    vec3 d = norm(b - a);
    float L = len(b - a);
    m.st = S(0x9a9488, M_STONE, .8f, 0, .4f);
    mat4 X = mTrans((a + b) * .5f) * mQuat(qbasis(d, {0, 1, 0}));
    m.X = X;
    m.box({0, .1f, 0}, {L * .5f + .08f, .1f, .09f});
    m.st = gr;
    m.box({0, .98f, 0}, {L * .5f + .06f, .035f, .045f});
    m.box({0, .32f, 0}, {L * .5f, .02f, .02f});
    int k = (int)(L / .14f);
    for (int i = 0; i <= k; i++) m.box({-L * .5f + L * i / k, .62f, 0}, {.009f, .34f, .009f});
    for (int i = 0; i <= 3; i++) m.box({-L * .5f + L * i / 3, .55f, 0}, {.035f, .5f, .035f});
    m.X = mat4();
    vec3 u{0, 1.015f, 0};
    solid(SOL_BOX, (a + b) * .5f, {L * .5f, 0, .07f}, atan2f(d.z, d.x), 0, a.y + 1.01f, a.y + 1.01f, SF_METAL, true);
    rail({a + u, b + u}, SF_METAL, nm);
  };
  side({x0, y, z0}, {x1, y, z0}, "Subway Rail");
  side({x0, y, z1}, {x1, y, z1}, "Subway Rail");
  side({x1, y, z0}, {x1, y, z1}, "Subway Rail");
  solid(SOL_BOX, {(x0 + x1) * .5f, 0, (z0 + z1) * .5f}, {(x1 - x0) * .5f, 0, (z1 - z0) * .5f}, 0, 0, y + .96f, y + .96f, SF_WOOD, true);
  for (int i = 0; i < 4; i++) {
    float a = lerp(x0 + .06f, x1 - .06f, i * .25f), b = lerp(x0 + .06f, x1 - .06f, (i + 1) * .25f) - .015f;
    m.st = S(rgb(i % 2 ? 0xb8905c : 0xa88250), M_PLY, .6f);
    m.bbox({a, y + .925f, z0 + .05f}, {b, y + .945f + (i % 2) * .015f, z1 - .05f});
  }
  m.st = S(0x7a5a38, M_WOOD, .9f);
  for (float x = x0 + .3f; x < x1; x += 1.2f) m.bbox({x, y + .84f, z0 + .05f}, {x + .09f, y + .925f, z1 - .05f});  // boarded over while the station is closed
  for (float z : {z0, z1}) {
    m.st = gr;
    m.cyl({x0, y, z}, {x0, y + 2.6f, z}, .06f, .05f, 10);
    m.st = S(0x5cff9a, M_GLOW, .4f, .10f);
    m.ball({x0, y + 2.78f, z}, {.2f, .2f, .2f}, 18, 12);
    m.st = gr;
    m.cyl({x0, y + 2.56f, z}, {x0, y + 2.62f, z}, .12f, .12f, 12);
  }
  {
    float zc = (z0 + z1) * .5f;
    m.st = S(0xd8dcd4, M_CARPAINT, .3f);
    m.bbox({x1 - .06f, -2.9f, z0}, {x1 - .02f, -.9f, z1});
    m.st = S(0x1f5a3c, M_CARPAINT, .3f);
    m.bbox({x1 - .07f, -1.25f, z0}, {x1 - .05f, -1.1f, z1});
    m.st = S(0x0a0a0c, M_PLAIN);
    m.bbox({x1 - .08f, -2.9f, zc - .5f}, {x1 - .05f, -1.35f, zc + .5f});
    m.st = S(0xfff0c8, M_GLOW, .5f, .2f);
    m.box({x1 - .35f, -.75f, zc}, {.05f, .03f, .3f});
  }
  {
    auto ch = sag({x0, y + .92f, z0}, {x0, y + .92f, z1}, .10f, 10);
    m.st = S(0xb8bcc0, M_METAL, .35f, 0, .8f);
    for (int i = 0; i < 10; i++) m.cyl(ch[i], ch[i + 1], .014f, .014f, 5, false);
    decal(m, {x0 - .02f, y + .30f, z0 + .42f}, {0, 0, z1 - z0 - .84f}, {0, .52f, 0}, tShuttle);
    m.st = S(0x8a8e92, M_METAL, .5f);
    m.bbox({x0 - .015f, y + .28f, z0 + .40f}, {x0 + .01f, y + .84f, z1 - .40f});
    solidBox({x0 - .05f, 0, z0}, {x0 + .05f, y + .95f, z1}, SF_METAL, true);
  }
  m.st = S(0x141414, M_METAL, .5f);
  m.bbox({x0 - .03f, y + 1.95f, z0}, {x0 + .03f, y + 2.35f, z1});
  sign({x0 - .035f, y + 1.97f, z0}, {0, 0, z1 - z0}, {0, .36f, 0}, tMetro, .10f);
  sign({x0 + .035f, y + 1.97f, z1}, {0, 0, z0 - z1}, {0, .36f, 0}, tMetro, .10f);
}

void Kit::boombox(vec3 p, float yaw) {
  MB m = mb();
  m.X = mAt(p, yaw);
  m.st = S(0x24262a, M_METAL, .4f, 0, .3f);
  m.roundBox({0, .17f, 0}, {.36f, .16f, .1f}, .02f);
  for (float s : {-.22f, .22f}) {
    m.st = S(0x9aa0a6, M_METAL, .3f, 0, .9f);
    m.cyl({s, .15f, .1f}, {s, .15f, .115f}, .115f, .115f, 18);
    m.st = S(0x101012, M_CLOTH);
    m.cyl({s, .15f, .112f}, {s, .15f, .12f}, .095f, .095f, 18);
  }
  m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
  m.box({0, .13f, .1f}, {.08f, .06f, .012f});
  m.box({0, .28f, .1f}, {.3f, .02f, .01f});
  std::vector<vec3> h{{-.3f, .33f, 0}, {-.3f, .43f, 0}, {.3f, .43f, 0}, {.3f, .33f, 0}};
  m.tube(h, .014f, 6);
  m.cyl({.3f, .33f, -.05f}, {.55f, .85f, -.05f}, .005f, .004f, 5);
}
