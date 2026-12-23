// GRIDLOCK '02 - wheels
#include "vehicles/wheels.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "vehicles/car_skin.h"

// ---- wheels -----------------------------------------------------------------
// Centred on the hub, outer face towards +z. lod 0 near, 1 middle, 2 near but spinning too fast to see the spokes.
void buildWheel(Mesh &o, float R_, float W, int st, int lod) {
  static const float ra[WS_N] = {.60f, .60f, .64f, .66f, .60f, .60f, .70f, .62f, .56f, .60f, .60f};
  const float rr = R_ * ra[st], h = W * .5f;
  Pen k(&o);
  k.hy = 0;
  MB &m = k.m;
  const bool mid = lod == 1;
  const Finish alloy = S(0xb6bbc0, M_METAL, .26f, 0, .88f), chr = S(0xd2d6da, M_METAL, .12f, 0, .97f), dk = S(0x0b0c0d, M_PLAIN, .95f);
  m.st = S(0x18181a, M_RUBBER, .9f);
  static const vec2 full[] = {{0, -.86f},     {.35f, -1.02f}, {.86f, -.98f}, {.975f, -.86f}, {1, -.66f},    {1, -.36f}, {.955f, -.33f},
                              {.955f, -.27f}, {1, -.24f},     {1, .24f},     {.955f, .27f},  {.955f, .33f}, {1, .36f},  {1, .66f},
                              {.975f, .86f},  {.86f, .98f},   {.35f, 1.02f}, {.06f, .95f},   {0, .86f}},
                    few[] = {{0, -.86f}, {.9f, -.95f}, {1, -.6f}, {1, .6f}, {.9f, .95f}, {.3f, 1}, {0, .86f}};
  const vec2 *pr = mid ? few : full;
  int np = mid ? 7 : 19, seg = mid ? 14 : 44;
  std::vector<vec2> pv(pr, pr + np);
  auto tyre = [&](float a, float j) {
    int i = std::max(0, std::min(np - 2, (int)j));
    float f = j - i;
    vec2 p = pv[i] + (pv[i + 1] - pv[i]) * f;
    float r = lerp(rr, R_, p.x);
    if (!mid && fabsf(p.y) > .5f && fabsf(p.y) < .9f && p.x > .9f) r -= ((int)(a / TAU * seg + .5f) & 1) ? R_ * .018f : 0;
    return vec3{cosf(a) * r, sinf(a) * r, p.y * h};
  };
  Cuts V;
  for (int i = 0; i < np; i++) V.push_back((float)i);
  k.grid(lin(0, TAU, seg), V, tyre);
  if (st == WS_LIMO) {
    m.st = S(0xe6e4dc, M_PLAIN, .8f);
    k.turn({0, 0, 0}, {0, 0, 1}, {{lerp(rr, R_, .62f), h * 1.012f}, {lerp(rr, R_, .28f), h * 1.03f}}, seg);
  }
  if (st == WS_MUSCLE && !mid) {
    m.st = S(0xd8d6ce, M_PLAIN, .8f);
    for (int e = 0; e < 2; e++)
      for (int i = 0; i < 7; i++) {
        float a = e * PI + .7f + i * .15f, r = lerp(rr, R_, .55f);
        mat4 X = m.X;
        m.X = mTrans({cosf(a) * r, sinf(a) * r, h * 1.025f}) * mQuat(qaxis({0, 0, 1}, a));
        m.box({0, 0, 0}, {.013f, i % 3 == 1 ? .005f : .008f, .001f});
        if (i % 2) m.box({.009f, .003f, 0}, {.004f, .011f, .001f});
        m.X = X;
      }
  }
  auto turn = [&](Tab p, int s_) { k.turn({0, 0, 0}, {0, 0, 1}, p, s_); };
  Finish face = st == WS_POLICE                    ? S(0x1a1b1d, M_METAL, .5f, 0, .2f)
                : st == WS_TRUCK                   ? S(0xd8d8d2, M_PLAIN, .5f)
                : st == WS_LIMO || st == WS_MUSCLE ? chr
                                                   : alloy;
  if (mid) {
    bool sp = st == WS_FIVE || st == WS_EXOTIC || st == WS_SIX || st == WS_MUSCLE || st == WS_MULTI;
    m.st = face;
    turn({{rr, h * .86f}, {rr * .88f, h * .62f}, {rr * .30f, h * .62f}, {.0005f, h * .70f}}, 14);
    if (sp) {
      m.st = dk;
      int c = st == WS_SIX ? 6 : 5;
      for (int i = 0; i < c; i++) {
        float a = TAU * i / c, w = .42f;
        vec3 a0{cosf(a - w) * rr * .84f, sinf(a - w) * rr * .84f, h * .66f}, a1{cosf(a + w) * rr * .84f, sinf(a + w) * rr * .84f, h * .66f},
            b{cosf(a) * rr * .36f, sinf(a) * rr * .36f, h * .66f};
        vec3 nz{0, 0, 1};
        uint32_t v = m.vert(a0, nz, {0, 0});
        m.vert(a1, nz, {0, 0});
        m.vert(b, nz, {0, 0});
        m.tri(v, v + 1, v + 2);
      }
    }
    return;
  }
  m.st = face;
  turn({{rr, h * .86f}, {rr + .004f, h * .92f}, {rr - .004f, h * .93f}, {rr - .014f, h * .84f}, {rr - .02f, h * .3f}, {rr - .02f, -h * .5f}}, 32);
  m.st = dk;
  turn({{rr - .02f, -h * .15f}, {.001f, -h * .15f}}, 16);
  auto spoke = [&](float a, float r0, float r1, float w0, float w1, float z0, float z1, float th, float bend = 0) {
    k.grid({0, .35f, .7f, 1}, {-1, -.62f, .62f, 1}, [&](float t, float c) {
      float r = lerp(r0, r1, t), w = lerp(w0, w1, t) * c, z = lerp(z0, z1, t * t) - (fabsf(c) > .63f ? th * (fabsf(c) - .62f) / .38f : 0);
      float b = a + bend * t;
      vec3 e{cosf(b), sinf(b), 0}, f{-sinf(b), cosf(b), 0};
      return e * r + f * w + vec3{0, 0, z};
    });
  };
  auto lugs = [&](int c, float r, float z, float s_) {
    m.st = chr;
    for (int i = 0; i < c; i++) {
      float a = TAU * (i + .5f) / c;
      vec3 p{cosf(a) * r, sinf(a) * r, z};
      m.cyl(p, p + vec3{0, 0, .014f}, s_, s_ * .8f, 6);
    }
  };
  auto hub = [&](float r, float z, Finish f) {
    m.st = f;
    turn({{r, z - .05f}, {r, z - .004f}, {r * .92f, z}, {r * .5f, z + .004f}, {.001f, z + .005f}}, 16);
  };
  auto rotor = [&] {
    m.st = S(0x8a8c8e, M_METAL, .35f, 0, .8f);
    turn({{rr * .80f, h * .02f}, {rr * .80f, h * .10f}, {rr * .35f, h * .10f}}, 24);
  };
  if (lod == 2) {
    m.st = S(face.col * .55f, face.mat, .5f, 0, face.param * .7f);
    turn({{rr - .016f, h * .55f}, {rr * .8f, h * .50f}, {rr * .34f, h * .52f}}, 24);
    hub(rr * .34f, h * .60f, face);
    return;
  }
  switch (st) {
    case WS_COVER:
      m.st = alloy;
      turn({{rr - .008f, h * .84f},
            {rr * .90f, h * .90f},
            {rr * .80f, h * .80f},
            {rr * .46f, h * .86f},
            {rr * .40f, h * .98f},
            {rr * .30f, h * 1.02f},
            {.001f, h * 1.04f}},
           32);
      m.st = S(0x2a2c2f, M_PLAIN, .7f);
      for (int i = 0; i < 16; i++) {
        float a = TAU * i / 16;
        mat4 X = m.X;
        m.X = mQuat(qaxis({0, 0, 1}, a));
        m.quad({rr * .52f, -.010f, h * .862f}, {rr * .74f, -.015f, h * .828f}, {rr * .74f, .015f, h * .828f}, {rr * .52f, .010f, h * .862f});
        m.X = X;
      }
      break;
    case WS_AERO:
      m.st = S(0x9ea4a9, M_METAL, .34f, 0, .7f);
      turn({{rr - .008f, h * .84f}, {rr * .92f, h * .92f}, {rr * .5f, h * .98f}, {.001f, h * 1.04f}}, 32);
      m.st = S(0x222427, M_PLAIN, .7f);
      for (int i = 0; i < 8; i++) {
        mat4 X = m.X;
        m.X = mQuat(qaxis({0, 0, 1}, TAU * i / 8));
        m.quad({rr * .42f, -.018f, h * .995f}, {rr * .86f, .012f, h * .942f}, {rr * .84f, .046f, h * .945f}, {rr * .44f, .004f, h * .995f});
        m.X = X;
      }
      break;
    case WS_POLICE:
    case WS_TRUCK:
    case WS_BUS: {
      bool big = st != WS_POLICE;
      float zc = big ? h * .20f : h * .62f;
      m.st = st == WS_BUS ? S(0xb8bcc0, M_METAL, .34f, 0, .8f) : face;
      turn({{rr - .018f, h * .55f}, {rr * .84f, big ? h * .10f : h * .42f}, {rr * .66f, zc}, {rr * .30f, zc}, {rr * .28f, zc + .01f}}, 32);
      m.st = dk;
      int c = big ? 8 : 10;
      for (int i = 0; i < c; i++) {
        float a = TAU * i / c, r = rr * .75f;
        vec3 p{cosf(a) * r, sinf(a) * r, (big ? h * .10f : h * .42f) * .5f + zc * .5f + .003f};
        m.cyl(p, p + vec3{0, 0, .003f}, rr * .075f, rr * .075f, 8);
      }
      if (big) {
        lugs(8, rr * .47f, zc, .013f);
        hub(rr * .26f, zc + .09f, S(st == WS_BUS ? 0x9aa0a4 : 0x5a3a2a, M_METAL, .4f, 0, .6f));
      } else {
        m.st = chr;
        turn({{rr * .46f, zc}, {rr * .42f, zc + .022f}, {rr * .25f, zc + .035f}, {.001f, zc + .038f}}, 20);
      }
      break;
    }
    case WS_FIVE:
    case WS_SIX:
      rotor();
      m.st = face;
      for (int i = 0; i < (st == WS_SIX ? 6 : 5); i++)
        spoke(TAU * i / (st == WS_SIX ? 6 : 5), rr * .18f, rr - .012f, rr * (st == WS_SIX ? .15f : .17f), rr * (st == WS_SIX ? .17f : .20f), h * .78f, h * .82f,
              .035f);
      lugs(5, rr * .30f, h * .76f, .011f);
      hub(rr * .20f, h * .84f, S(0x6d7276, M_METAL, .4f, 0, .7f));
      break;
    case WS_MULTI:
    case WS_LIMO:
      rotor();
      m.st = face;
      for (int i = 0; i < 14; i++) spoke(TAU * i / 14, rr * .22f, rr - .012f, rr * .05f, rr * .07f, h * .74f, h * .82f, .03f);
      hub(rr * .27f, h * .84f, face);
      break;
    case WS_MUSCLE:
      rotor();
      m.st = S(0x55595d, M_METAL, .4f, 0, .6f);
      for (int i = 0; i < 5; i++) spoke(TAU * i / 5, rr * .16f, rr * .86f, rr * .12f, rr * .21f, h * .56f, h * .38f, .04f);
      lugs(5, rr * .27f, h * .54f, .012f);
      hub(rr * .17f, h * .70f, chr);
      break;
    case WS_EXOTIC:
      rotor();
      m.st = S(0x9a9ea3, M_METAL, .22f, 0, .92f);
      for (int i = 0; i < 10; i++)
        spoke(TAU * (i / 2) / 5 + (i & 1 ? .17f : -.17f), rr * .20f, rr - .010f, rr * .055f, rr * .065f, h * .52f, h * .84f, .03f, i & 1 ? .06f : -.06f);
      lugs(5, rr * .24f, h * .52f, .010f);
      hub(rr * .15f, h * .60f, S(0x1c1d20, M_METAL, .3f, 0, .5f));
      break;
    default:
      break;
  }
}
