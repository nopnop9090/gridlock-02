// GRIDLOCK '02 - heads, hair, hats, hands, shoes
#include "people/body_parts.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>

#include "core/math.h"
#include "render/mesh.h"
#include "people/skeleton.h"

// ---- rigid parts ------------------------------------------------------------
static vec3 slot(int c, float shade = 1) { return {c / 255.f, shade * (180 / 255.f), 0}; }

void stamp(MB &m, const Mesh &t, const mat4 &X, const Finish *pal) {
  auto &o = *m.out;
  uint32_t b = (uint32_t)o.v.size();
  o.v.resize(b + t.v.size());
  Vtx *d = &o.v[b];
  for (const Vtx &q : t.v) {
    const Finish &f = pal[q.c[0]];
    float s = q.c[1] / 180.f;
    *d++ = {xform(X, q.p), xdir(X, q.n), q.uv, {MB::b8(f.col.x * s), MB::b8(f.col.y * s), MB::b8(f.col.z * s), 255}, {f.mat, MB::b8(f.rough), 0, 0}};
  }
  size_t k = o.i.size();
  o.i.resize(k + t.i.size());
  for (uint32_t i : t.i) o.i[k++] = b + i;
}

static void sheet(Mesh &o, int nu, int nv, const std::function<vec3(float, float)> &P,
                  const std::function<vec3(float, float, vec3)> &C) {  // parametric surface over the unit square
  uint32_t b = (uint32_t)o.v.size();
  const float e = .012f;
  for (int j = 0; j <= nv; j++)
    for (int i = 0; i <= nu; i++) {
      float u = (float)i / nu, v = (float)j / nv;
      vec3 p = P(u, v), du = P(u + e, v) - P(u - e, v), dv = P(u, std::min(1.f, v + e)) - P(u, std::max(0.f, v - e)), n = cross(dv, du);
      if (len(n) < 1e-9f) n = p;
      vec3 c = C(u, v, p);
      Vtx x;
      x.p = p;
      x.n = norm(n);
      x.uv = {u * .8f, v * .5f};
      x.c[0] = MB::b8(c.x);
      x.c[1] = MB::b8(c.y);
      o.v.push_back(x);
    }
  for (int j = 0; j < nv; j++)
    for (int i = 0; i < nu; i++) {
      uint32_t k = b + j * (nu + 1) + i;
      for (uint32_t q : {k, k + nu + 1, k + nu + 2, k, k + nu + 2, k + 1}) o.i.push_back(q);
    }
}

float curve(const float (*t)[2], int n, float x) {  // smooth lookup in a table of (x, y)
  if (x <= t[0][0]) return t[0][1];
  for (int i = 1; i < n; i++)
    if (x <= t[i][0]) {
      float h = t[i][0] - t[i - 1][0], u = (x - t[i - 1][0]) / h;
      auto sl = [&](int k) { return k <= 0 || k >= n - 1 ? 0.f : (t[k + 1][1] - t[k - 1][1]) / (t[k + 1][0] - t[k - 1][0]); };
      float a = t[i - 1][1], b = t[i][1], ma = i == 1 ? (b - a) / h : sl(i - 1), mb = i == n - 1 ? (b - a) / h : sl(i), u2 = u * u, u3 = u2 * u;
      return a * (2 * u3 - 3 * u2 + 1) + ma * h * (u3 - 2 * u2 + u) + b * (3 * u2 - 2 * u3) + mb * h * (u3 - u2);
    }
  return t[n - 1][1];
}

// Skull and face: front, back and side profiles with the features pushed out of them. th = 0 is the nose, y runs chin to crown.
static vec3 headP(float th, float y, bool face) {
  static const float F[][2] = {{-.122f, .030f}, {-.116f, .060f}, {-.104f, .080f}, {-.085f, .082f}, {-.055f, .086f}, {-.02f, .087f},
                               {.015f, .085f},  {.04f, .092f},   {.07f, .091f},   {.10f, .076f},   {.122f, .045f},  {.134f, 0}},
                     B[][2] = {{-.122f, .005f}, {-.10f, .025f}, {-.07f, .054f}, {-.03f, .087f}, {.02f, .104f},
                               {.06f, .107f},   {.09f, .093f},  {.115f, .060f}, {.134f, 0}},
                     Wd[][2] = {{-.122f, .018f}, {-.112f, .036f}, {-.09f, .052f}, {-.06f, .061f}, {-.03f, .068f}, {0, .073f},
                                {.03f, .076f},   {.065f, .076f},  {.095f, .062f}, {.118f, .040f}, {.134f, 0}};
  float c = cosf(th), s = sinf(th), p = c > 0 ? .88f : 1.f;
  float x = powf(fabsf(c), p) * (c > 0 ? curve(F, 12, y) : -curve(B, 9, y)), z = sgn(s) * powf(fabsf(s), p) * curve(Wd, 11, y);
  if (!face || c < 0) return {x, y, z};
  auto g = [](float d, float w) { return expf(-d * d / (w * w)); };
  float az = fabsf(z);
  x -= .009f * g(y - .016f, .013f) * g(az - .031f, .016f);
  x += .004f * g(y - .038f, .010f) * g(az - .028f, .022f);
  z += sgn(z) * .004f * g(y + .012f, .018f) * g(az - .058f, .02f);
  x += .003f * g(y + .012f, .02f) * g(az - .04f, .016f);
  x += (.023f * smooth(.030f, -.022f, y) * smooth(-.043f, -.031f, y)) * g(z, y < -.012f ? .0135f : .0095f);
  x += .0055f * (g(y + .053f, .0055f) + g(y + .066f, .0065f)) * g(z, .021f);
  x -= .003f * g(y + .0592f, .0030f) * g(z, .024f);
  x += .006f * g(y + .102f, .014f) * g(z, .022f);
  return {x, y, z};
}

static float faceTh(float u) {
  float t = u * 2 - 1;
  return PI * t * (.52f + .48f * t * t);
}                                               // denser columns on the face

const Mesh &headMesh(int q, bool fem) {  // women: finer nose and jaw, thinner higher brows, lashes
  static Mesh M[2][3];
  Mesh &o = M[fem][q];
  if (!o.v.empty()) return o;
  int nu = q == 2 ? 44 : q ? 26 : 10, nv = q == 2 ? 34 : q ? 19 : 7;
  MB b(&o);
  auto Y = [](float v) { return lerp(-.122f, .134f, v < .75f ? v * .92f : .69f + (v - .75f) * 1.24f); };
  sheet(
      o, nu, nv,
      [&](float u, float v) {
        vec3 p = headP(faceTh(u), Y(v), q > 0);
        if (fem) {
          float y = p.y;
          if (p.x > 0) p.x -= .009f * expf(-p.z * p.z * 5500) * smooth(.025f, -.018f, y) * smooth(-.043f, -.031f, y);
          p.z *= 1 - .13f * smooth(-.015f, -.105f, y);
          p.x *= 1 - .06f * smooth(-.05f, -.11f, y);
          p.y = y < -.03f ? -.03f + (y + .03f) * .93f : y;
        }
        return p;
      },
      [&](float u, float, vec3 p) {
        float th = fabsf(faceTh(u)), az = fabsf(p.z), y = p.y;
        if (q && y > -.071f && y < -.0465f && az < .025f && p.x > .06f) return slot(C_LIP);
        if (th < 1.0f && y < -.042f && az < .034f) return slot(C_GOAT);
        if (th < 1.75f && y < lerp(-.036f, .012f, smooth(.5f, 1.5f, th))) return slot(C_BEARD);
        return slot(C_SKIN, 1 - .22f * expf(-(y - .02f) * (y - .02f) * 5000) * expf(-(az - .031f) * (az - .031f) * 4000) * (p.x > 0));
      });
  for (float s : {-1.f, 1.f}) {
    b.st = S(slot(C_SKIN, .96f));
    b.ball({-.008f, .002f, s * .077f}, {.018f, .030f, .009f}, q ? 10 : 6, q ? 7 : 4);
    if (!q) continue;
    b.st = S(slot(C_SKIN, .70f));
    b.ball({-.006f, .003f, s * .0835f}, {.010f, .018f, .004f}, 7, 5);
    b.st = S(slot(C_WHITE));
    b.ball({.0635f, .015f, s * .031f}, {.0135f, .0088f, .0150f}, 10, 8);
    b.st = S(slot(C_IRIS));
    b.ball({.0720f, .0145f, s * .0305f}, {.0062f, .0066f, .0062f}, 8, 6);
    b.st = S(slot(fem ? C_IRIS : C_SKIN, fem ? 1 : .80f));
    b.ball({.0638f, .0212f, s * .0312f}, {.0148f, fem ? .0048f : .0058f, .0162f}, 10, 6);
    b.st = S(slot(C_SKIN, .80f));
    b.ball({.0632f, .0075f, s * .0312f}, {.0138f, .0042f, .0155f}, 10, 6);
    Ring br[5];
    const float bx[] = {.0905f, .0915f, .0885f, .0810f, .0700f}, by[] = {.0355f, .0385f, .0405f, .0390f, .0340f}, bz[] = {.011f, .020f, .031f, .043f, .054f},
                br_[] = {.0030f, .0044f, .0042f, .0034f, .0012f};
    for (int i = 0; i < 5; i++) br[i] = {{bx[i], by[i] + .003f * fem, s * bz[i]}, {.0042f, 0, 0}, {0, br_[i] * (fem ? .55f : 1), 0}, slot(C_HAIR)};
    b.loft(br, 5, 6);
  }
  return o;
}

static vec3 headOff(vec3 p, float t) { return p + norm(p - vec3{-.008f, std::min(p.y, .02f), 0}) * t; }

const Mesh &hairMesh(int type, bool hat, bool lo) {
  static Mesh M[10][2][2];
  Mesh &o = M[type][hat][lo];
  if (!o.v.empty()) return o;
  MB b(&o);
  static const float HL[][2] = {{0, .084f},      {.45f, .081f},  {.75f, .064f},  {.98f, .040f},   {1.18f, .012f},  {1.33f, -.014f},
                                {1.50f, -.012f}, {1.64f, .032f}, {1.90f, .030f}, {2.12f, -.012f}, {2.45f, -.056f}, {3.15f, -.072f}};
  int nu = lo ? 12 : 40, nv = lo ? 5 : 11;
  static const float TH[] = {.011f, .017f, .055f, .003f, .009f, .018f, .012f, .007f, .008f, .010f};
  float T = TH[type];
  float top = type == 8 ? .070f : .1335f;
  auto wave = [](float a, float k) { return sinf(a * k) * .6f + sinf(a * k * 1.73f + 2) * .4f; };
  sheet(
      o, nu, nv,
      [=](float u, float v) {
        float th = u * TAU - PI, a = fabsf(wrapPi(th));
        float y0 = curve(HL, 12, a);
        if (type == 8) y0 = std::min(y0, .062f);
        float y = lerp(y0, std::max(top, y0), 1 - powf(1 - v, 1.5f));
        float t = T * smooth(-.02f, .22f, v);
        if (hat)
          t = type == 2 ? .034f * smooth(.05f, -.01f, y) * smooth(-.02f, .22f, v) : std::min(t, .007f);
        else if (type == 2)
          t += .005f * wave(th * 3 + v * 9, 2.3f) * smooth(0, .3f, v);
        else if (type == 6)
          t += .022f * smooth(.25f, .7f, v) * powf(fabsf(sinf(th * 5.5f + v * 2)), 2);
        else if (type == 7)
          t += .004f * cosf(headP(th, y, false).z * 330);
        else if (type != 3)
          t += T * .22f * wave(th + v * .8f, 7) * smooth(.1f, .4f, v);
        if (type == 8) t = t * smooth(1, .75f, v) - .022f * smooth(1.30f, 1.02f, a);
        return headOff(headP(th, y, false), t - (v < .001f ? .006f : 0));
      },
      [=](float u, float v, vec3) {
        float s = type == 7 ? 1 : .88f + .16f * wave(u * TAU, 11) + .10f * v;
        return slot(type == 6 && v > .45f && fabsf(sinf((u * TAU - PI) * 5.5f + v * 2)) > .55f ? C_TIP : C_HAIR, s);
      });
  if (type == 1 || type == 5) {
    float bot = type == 1 ? -.245f : -.085f;
    sheet(
        o, lo ? 10 : 30, lo ? 4 : 10,
        [=](float u, float v) {
          float a = lerp(1.12f, TAU - 1.12f, u), y = lerp(hat ? .04f : .075f, bot, v), k = smooth(-.03f, -.10f, y), back = fabsf(wrapPi(a - PI));
          vec3 p = headOff(headP(a, std::max(y, -.045f), false), .013f + .004f * wave(a, 9));
          vec3 q{-.045f + cosf(a) * (type == 1 ? .080f + .03f * smooth(-.12f, -.24f, y) : .066f), y, sinf(a) * (type == 1 ? .092f : .086f)};
          p = lerp({p.x, y, p.z}, q, k);
          p.y += .03f * smooth(1.f, 1.9f, back) * v;
          p.x += .006f * wave(a + v, 6) * v;
          return p;
        },
        [=](float u, float v, vec3) { return slot(C_HAIR, .86f + .2f * wave(u * 5, 9) - .1f * v); });
  }
  if (type == 4) {
    Ring g[] = {
        {{-.098f, .050f, 0}, {0, .014f, 0}, {0, 0, .014f}, slot(C_TRIM)},           {{-.118f, .052f, 0}, {.006f, .020f, 0}, {0, 0, .022f}, slot(C_HAIR)},
        {{-.145f, .020f, 0}, {.020f, .010f, 0}, {0, 0, .026f}, slot(C_HAIR, 1.1f)}, {{-.150f, -.045f, 0}, {.021f, 0, 0}, {0, 0, .025f}, slot(C_HAIR)},
        {{-.140f, -.11f, 0}, {.014f, 0, 0}, {0, 0, .017f}, slot(C_HAIR, .9f)},      {{-.133f, -.15f, 0}, {.003f, 0, 0}, {0, 0, .004f}, slot(C_HAIR, .8f)}};
    b.loft(g, 6, lo ? 6 : 12);
  }
  if (type == 9) {
    b.st = S(slot(C_HAIR, 1.05f));
    b.ball({-.118f, .062f, 0}, {.034f, .036f, .038f}, lo ? 7 : 14, lo ? 5 : 9);
  }
  return o;
}

const Mesh &hatMesh(int type, int q) {
  static Mesh M[9][3];
  Mesh &o = M[type][q];
  if (!o.v.empty()) return o;
  MB b(&o);
  int nu = q == 2 ? 56 : q ? 28 : 12;
  auto rim = [](float th, float y, float t) {
    vec3 p = headP(th, std::min(y, .060f), false);
    return headOff({p.x, 0, p.z}, t) + vec3{0, y, 0};
  };
  // crown profile: rows of (height, offset from the skull, scale toward the crown, slot, shade)
  struct Row {
    float y, t, k;
    int c;
    float s;
  };
  auto crown = [&](const Row *r, int n, float tilt, float back, float rib) {
    sheet(
        o, nu, n - 1,
        [=](float u, float v) {
          float x = v * (n - 1);
          int i = std::min(n - 2, (int)x);
          float f = x - i;
          float th = u * TAU, y = lerp(r[i].y, r[i + 1].y, f), t = lerp(r[i].t, r[i + 1].t, f), k = lerp(r[i].k, r[i + 1].k, f);
          vec3 p = rim(th, y, t + rib * cosf(th * 28) * (k > .3f));
          return vec3{p.x * k - back * (1 - k), y + p.x * tilt * k, p.z * k};
        },
        [=](float, float v, vec3) {
          const Row &w = r[std::min(n - 1, (int)(v * (n - 1) + .5f))];
          return slot(w.c, w.s);
        });
  };
  if (type == 1) {
    static const Row r[] = {{.034f, .003f, 1, C_HAT, .5f},      {.030f, .011f, 1, C_HAT, .84f},     {.044f, .0155f, 1, C_HAT, .96f},
                            {.064f, .0155f, 1, C_HAT, 1},       {.076f, .011f, 1, C_HAT, .60f},     {.081f, .009f, 1, C_HAT, .9f},
                            {.102f, .012f, .98f, C_HAT, 1},     {.128f, .012f, .88f, C_HAT, 1.02f}, {.152f, .012f, .68f, C_HAT, 1.05f},
                            {.169f, .012f, .38f, C_HAT, 1.05f}, {.175f, .012f, 0, C_HAT, .9f}};
    crown(r, 11, .24f, .040f, q == 2 ? .0020f : 0);
  }
  if (type == 2) {
    static const Row r[] = {{.034f, .004f, 1, C_HAT, .5f},      {.034f, .009f, 1, C_HAT, .9f},      {.075f, .012f, 1, C_HAT, 1},
                            {.108f, .013f, .92f, C_HAT, 1.02f}, {.135f, .013f, .74f, C_HAT, 1.04f}, {.152f, .013f, .44f, C_HAT, 1.04f},
                            {.158f, .013f, 0, C_HAT, 1.04f}};
    crown(r, 7, .10f, 0, 0);
    b.st = S(slot(C_HAT2));
    b.ball({0, .158f, 0}, {.007f, .005f, .007f}, 6, 4);
    for (float d : {0.f, -.004f})
      sheet(
          o, q ? 14 : 6, q ? 4 : 2,
          [=](float u, float v) {
            float a = (u - .5f) * 2.0f;
            vec3 p = rim(a, .040f, .010f);
            float s = sinf(a);
            float out = .078f * v * sqrtf(std::max(0.f, 1 - s * s * .62f));
            return vec3{p.x + out, .052f + d - .030f * s * s * (.35f + v) - .012f * v * v, p.z * (1 + .04f * v)};
          },
          [=](float, float, vec3) { return slot(C_HAT2, d < 0 ? .55f : 1); });
  }
  if (type == 3) {
    static const Row r[] = {{.028f, .056f, 1, C_HAT, .80f},     {.030f, .058f, 1, C_HAT, .95f}, {.046f, .034f, 1, C_HAT, .92f},
                            {.058f, .013f, 1, C_HAT, .75f},     {.090f, .013f, .98f, C_HAT, 1}, {.132f, .012f, .88f, C_HAT, 1.02f},
                            {.146f, .012f, .70f, C_HAT, 1.05f}, {.148f, .012f, 0, C_HAT, 1.05f}};
    crown(r, 8, .04f, 0, 0);
  }
  if (type == 4) {
    static const Row r[] = {{.050f, .062f, 1, C_HAT, .7f},  {.053f, .066f, 1, C_HAT, 1},        {.046f, .036f, 1, C_HAT, .95f},
                            {.044f, .012f, 1, C_HAT2, .7f}, {.068f, .012f, 1, C_HAT2, 1},       {.072f, .013f, 1, C_HAT, .95f},
                            {.125f, .010f, .92f, C_HAT, 1}, {.160f, .006f, .76f, C_HAT, 1.03f}, {.150f, .002f, .30f, C_HAT, .85f},
                            {.146f, 0, 0, C_HAT, .8f}};
    crown(r, 10, .05f, 0, 0);
  }
  if (type == 6) {
    static const Row r[] = {{.034f, .003f, 1, C_HAT2, .7f},     {.032f, .011f, 1, C_HAT2, 1},      {.066f, .013f, 1, C_HAT2, 1.2f},
                            {.068f, .013f, 1, C_HAT, .9f},      {.094f, .027f, 1, C_HAT, 1},       {.112f, .040f, 1, C_HAT, 1.05f},
                            {.122f, .038f, .96f, C_HAT, 1.05f}, {.128f, .020f, .70f, C_HAT, 1.0f}, {.126f, .010f, 0, C_HAT, 1}};
    crown(r, 9, .16f, 0, 0);
    for (float d : {0.f, -.004f})
      sheet(
          o, q ? 14 : 6, q ? 4 : 2,
          [=](float u, float v) {
            float a = (u - .5f) * 1.9f;
            vec3 p = rim(a, .036f, .010f);
            float e = sinf(a), out = .058f * v * sqrtf(std::max(0.f, 1 - e * e * .75f));
            return vec3{p.x + out, .046f + d - .018f * e * e - .026f * v, p.z};
          },
          [=](float, float, vec3) { return slot(C_HAT2, d < 0 ? .6f : 1.6f); });
    if (q) {
      b.st = S(slot(C_TRIM));
      b.ball({.118f, .092f, 0}, {.006f, .017f, .014f}, 8, 6);
    }
  }
  if (type == 7) {
    static const Row r[] = {{.030f, .030f, 1, C_HAT, .7f},      {.032f, .038f, 1, C_HAT, .95f}, {.044f, .024f, 1, C_HAT, .92f},
                            {.070f, .024f, 1, C_HAT, 1},        {.105f, .024f, .95f, C_HAT, 1}, {.140f, .022f, .78f, C_HAT, 1.02f},
                            {.163f, .020f, .48f, C_HAT, 1.05f}, {.172f, .020f, 0, C_HAT, 1.05f}};
    crown(r, 8, .06f, 0, 0);
    if (q) {
      b.st = S(slot(C_HAT, 1.06f));
      for (float z : {-.022f, 0.f, .022f}) {
        Ring g[7];
        for (int i = 0; i < 7; i++) {
          float a = lerp(.55f, 2.6f, i / 6.f);
          g[i] = {{.122f * cosf(a), .064f + .112f * sinf(a), z}, {0, 0, .005f}, vec3{cosf(a), sinf(a), 0} * .005f, slot(C_HAT, 1.06f)};
        }
        b.loft(g, 7, 5);
      }
      sheet(
          o, 12, 2,
          [=](float u, float v) {
            float a = (u - .5f) * 1.7f;
            vec3 p = rim(a, .034f, .034f);
            return vec3{p.x + .030f * v * cosf(a), .036f - .008f * v, p.z};
          },
          [=](float, float, vec3) { return slot(C_HAT, .97f); });
    }
  }
  if (type == 8) {
    static const Row r[] = {{.030f, .004f, 1, C_HAT, .7f}, {.030f, .012f, 1, C_HAT, .95f}, {.085f, .014f, 1, C_HAT, .98f}, {.094f, .020f, 1, C_HAT, .85f},
                            {.135f, .040f, 1, C_HAT, 1},   {.175f, .042f, .98f, C_HAT, 1}, {.198f, .030f, .80f, C_HAT, 1}, {.205f, .010f, 0, C_HAT, .95f}};
    crown(r, 8, .05f, .006f, q ? .004f : 0);
  }
  if (type == 5)
    sheet(
        o, q ? 22 : 10, q ? 9 : 5,
        [=](float u, float v) {
          float f = (u - .5f) * 4.7f, x = lerp(.082f, -.150f, v),
                k = v < .3f ? lerp(.94f, 1.06f, sinf(v / .3f * PI / 2)) : 1.06f * sqrtf(std::max(0.f, 1 - powf((v - .3f) / .7f, 2.4f)));
          float low = smooth(.30f, .5f, fabsf(u - .5f));
          return vec3{x + .02f * cosf(f) - low * .035f * (1 - v), .005f + cosf(f) * .148f * k - low * .035f, sinf(f) * .108f * k * (1 - .1f * low)};
        },
        [=](float, float v, vec3) { return slot(C_HAT, v < .08f ? .8f : 1); });
  return o;
}

// Left hand, wrist at the origin: x along the fingers, y off the back of the hand, z on the thumb side. Mirrored for the right.
const Mesh &handMesh(int grip, int q) {
  static Mesh M[2][3];
  Mesh &o = M[grip][q];
  if (!o.v.empty()) return o;
  MB b(&o);
  auto R = [](vec3 c, vec3 d, float w, float t, float s = 1) {
    vec3 n = norm(vec3{-d.y, d.x, 0});
    return Ring{c, {0, 0, w}, n * t, slot(C_SKIN, s)};
  };
  if (!q) {
    float a = grip ? 1.5f : .4f;
    Ring g[] = {R({-.015f, 0, 0}, {1, 0, 0}, .024f, .017f), R({.05f, 0, 0}, {1, 0, 0}, .040f, .016f), R({.09f, -.004f, 0}, {1, -a * .5f, 0}, .039f, .013f),
                R(vec3{.09f, -.004f, 0} + vec3{cosf(a), -sinf(a), 0} * .06f, {cosf(a), -sinf(a), 0}, .030f, .010f)};
    b.loft(g, 4, 7);
    return o;
  }
  Ring p[] = {R({-.018f, 0, 0}, {1, 0, 0}, .023f, .018f), R({.008f, 0, 0}, {1, 0, 0}, .026f, .017f), R({.038f, 0, .001f}, {1, 0, 0}, .037f, .0165f),
              R({.068f, .001f, 0}, {1, 0, 0}, .041f, .015f), R({.088f, 0, 0}, {1, 0, 0}, .0395f, .0115f, .94f)};
  b.loft(p, 5, 12, true, .8f);
  for (int i = 0; i < 4; i++) {
    static const float Ln[] = {.069f, .077f, .072f, .057f};
    float z = .0295f - .0197f * i, r = i == 3 ? .0083f : .0095f, A = 0;
    vec3 c{.079f, 0, z};
    Ring g[6];
    for (int k = 0; k < 6; k++) {
      float s0 = grip ? (k == 1 ? 1.0f : k == 3 ? 1.25f : k == 4 ? .5f : 0) : (k == 1 ? .22f + .06f * i : k == 3 ? .36f : k == 4 ? .2f : 0);
      A += s0;
      vec3 d{cosf(A), -sinf(A), (1.5f - i) * (grip ? -.02f : .05f)};
      g[k] = R(c, d, r * (k == 5 ? .5f : k == 4 ? .9f : 1), r * (k == 5 ? .5f : k == 4 ? .88f : 1.02f), k == 2 ? .94f : 1);
      c += d * (Ln[i] * (k == 0 ? .10f : k == 4 ? .14f : .25f));
    }
    b.loft(g, 6, 7);
  }
  {
    vec3 c{.012f, -.004f, .020f}, d = grip ? norm(vec3{.62f, -.62f, .48f}) : norm(vec3{.72f, -.30f, .62f});
    Ring g[5];
    for (int k = 0; k < 5; k++) {
      if (k == 2) d = grip ? norm(vec3{.72f, -.66f, -.25f}) : norm(vec3{.93f, -.25f, .26f});
      float r = k == 4 ? .005f : k == 0 ? .0135f : .0112f;
      vec3 n = norm(cross(d, vec3{0, 1, 0}));
      g[k] = {c, n * r, cross(n, d) * r * .95f, slot(C_SKIN)};
      c += d * (k == 3 ? .010f : .022f);
    }
    b.loft(g, 5, 7);
  }
  return o;
}

// Shoes: ankle at the origin, toe along +x, sole at y = -ANKLE.
const Mesh &shoeMesh(int type, int q) {
  static Mesh M[3][3];
  Mesh &o = M[type][q];
  if (!o.v.empty()) return o;
  bool dr = type == 1;
  int nu = q == 2 ? 26 : q ? 16 : 8, nv = q == 2 ? 22 : q ? 12 : 6;
  static const float TP[][2] = {{-.078f, -.030f}, {-.070f, .004f}, {-.05f, .020f},  {-.02f, .024f},  {.015f, .016f}, {.05f, -.010f},
                                {.09f, -.028f},   {.13f, -.034f},  {.165f, -.038f}, {.187f, -.050f}, {.198f, -.066f}},
                     WD[][2] = {{-.078f, .020f}, {-.068f, .034f}, {-.04f, .040f}, {.0f, .042f},  {.05f, .046f},
                                {.10f, .051f},   {.14f, .050f},   {.17f, .041f},  {.19f, .024f}, {.198f, .008f}};
  auto P = [=](float u, float v) {
    float x = lerp(-.078f, .198f, v), a = u * TAU, tp = curve(TP, 11, x), w = curve(WD, 10, x), c = cosf(a), s = sinf(a);
    if (dr) {
      w *= .84f;
      tp -= .012f * smooth(.02f, .1f, x);
      x *= 1.05f;
    }
    if (type == 2) tp += .035f * smooth(.04f, .0f, x);
    float y = lerp(-.070f, tp, .5f + .5f * sgn(s) * powf(fabsf(s), s > 0 ? .75f : .5f));
    if (x < 0) x *= 1 - (type ? .46f : .12f) * smooth(-.05f, .015f, y);
    return vec3{x, y, sgn(c) * powf(fabsf(c), .72f) * w};
  };
  sheet(o, nu, nv, P, [=](float u, float, vec3 p) {
    float s = sinf(u * TAU);
    if (type == 0) {
      if (s > .55f && p.x > .02f && p.x < .105f) return slot(C_LACE, .92f);
      float k = p.x - p.y * .9f;
      if (fabsf(s) < .55f && ((k > .055f && k < .080f) || (k > .098f && k < .118f))) return slot(C_TRIM);
      if (p.x > .135f) return slot(C_SHOE, 1.12f);
    }
    return slot(C_SHOE, p.x < -.04f ? .9f : 1);
  });
  float g = dr ? .0f : .005f, h0 = -ANKLE, h1 = dr ? -.068f : -.052f;
  sheet(
      o, nu, dr ? 3 : 4,
      [=](float u, float v) {
        float a = u * TAU, c = cosf(a), s = sinf(a), x = .060f + sgn(c) * powf(fabsf(c), .92f) * (c > 0 ? .145f + g : .142f + g),
              w = (curve(WD, 10, clampf(x, -.066f, .180f)) * (dr ? .84f : 1.f) + g) * powf(fabsf(s), .62f);
        if (dr) x *= 1.05f;
        float k = v < .2f ? v * 5 : v > .8f ? 1 - (v - .8f) * 5 * .5f : 1;
        k = lerp(v < .5f ? 0.f : .8f, 1.f, k);
        return vec3{lerp(.06f, x, k), v < .2f ? h0 : v > .8f ? h1 : lerp(h0, h1, (v - .2f) / .6f), sgn(s) * w * k};
      },
      [=](float, float v, vec3) {
        return slot(C_SOLE, v < .2f ? .5f : v > .45f && v < .6f && !dr ? .8f : 1);
      });
  MB b(&o);
  if (type == 0 && q) {
    b.st = S(slot(C_SHOE, 1.1f));
    b.ball({.012f, .022f, 0}, {.022f, .026f, .030f}, 10, 7);
    if (q == 2)
      for (int i = 0; i < 4; i++) {
        float x = .036f + .018f * i;
        b.st = S(slot(C_WHITE));
        b.X = mTrans({x, curve(TP, 11, x) + .001f, 0}) * mQuat(qaxis({0, 0, 1}, -.42f));
        b.roundBox({0, 0, 0}, {.0042f, .0032f, .021f}, .002f);
        b.X = mat4();
      }
  }
  return o;
}
