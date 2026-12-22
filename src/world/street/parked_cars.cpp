// GRIDLOCK '02 - simple cars that stand about

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "world/solids.h"
#include "world/kit.h"

// ---- vehicles ---------------------------------------------------------------
const Kit::CarSpec &Kit::carSpec(int kind) {
  static const CarSpec sedan{
      {{-2.64f, .80f}, {-2.60f, .90f}, {-2.45f, .965f}, {-1.7f, .985f}, {0, .97f}, {1.0f, .965f}, {1.9f, .905f}, {2.35f, .85f}, {2.55f, .79f}, {2.64f, .70f}},
      {{-2.64f, .86f}, {-2.5f, .92f}, {-1.8f, .965f}, {0, .975f}, {1.4f, .965f}, {2.2f, .93f}, {2.5f, .88f}, {2.64f, .80f}},
      .24f,
      1.56f,
      -1.42f,
      .33f,
      .41f,
      .95f,
      .81f,
      1.395f,
      .61f,
      1.02f,
      .27f,
      -1.66f,
      -1.02f,
      .30f,
      .045f};
  static const CarSpec van{{{-2.66f, 1.08f}, {-2.62f, 1.15f}, {1.72f, 1.16f}, {2.05f, 1.12f}, {2.42f, 1.05f}, {2.58f, .97f}, {2.66f, .84f}},
                           {{-2.66f, .95f}, {-2.5f, .985f}, {1.6f, .985f}, {2.2f, .96f}, {2.5f, .90f}, {2.66f, .82f}},
                           .30f,
                           1.78f,
                           -1.55f,
                           .36f,
                           .43f,
                           1.13f,
                           .95f,
                           2.02f,
                           .85f,
                           1.80f,
                           1.02f,
                           -2.63f,
                           -2.55f,
                           .12f,
                           .07f};
  static const CarSpec truck{{{.92f, 1.22f}, {2.6f, 1.22f}, {2.84f, 1.17f}, {2.95f, 1.05f}, {3.0f, .86f}},
                             {{.92f, .98f}, {2.3f, .98f}, {2.75f, .95f}, {2.95f, .90f}, {3.0f, .84f}},
                             .42f,
                             2.05f,
                             -2.05f,
                             .41f,
                             .48f,
                             1.20f,
                             .95f,
                             2.12f,
                             .86f,
                             2.78f,
                             2.36f,
                             .94f,
                             1.0f,
                             .10f,
                             .06f};
  return kind <= 2 ? sedan : kind == 3 ? van : truck;
}

// pane receives see-through glass; without it (moving traffic) the windows are opaque mirrors. tint overrides the paint.
void Kit::car(MB &m, int kind, MB *pane, unsigned tint) {  // 0 cab, 1 sedan, 2 police, 3 van, 4 box truck
  static const unsigned cols[] = {0xf0b010, 0x7a1f24, 0xe8eaec, 0x35567c, 0x2f6a9a};
  const CarSpec &s = carSpec(kind);
  bool sd = kind <= 2, tk = kind == 4;
  vec3 c = rgb(tint ? tint : cols[kind]);
  float x0 = s.top[0].x, x1 = s.top.back().x;
  Finish paint = S(c, M_CARPAINT, .32f), trim = S(0x17191b, M_PLAIN, .5f), chrome = S(0xc9ccd0, M_METAL, .22f, 0, .9f);
  auto topY = [&](float x) { return tab(s.top, x); };
  auto sideZ = [&](float x, float y) {
    float d = y - .56f;
    return tab(s.wid, x) - (d > 0 ? s.bulge : .8f) * d * d;
  };
  auto sill = [&](float x) {
    float y = s.y0;
    for (float w : {s.wf, s.wr}) {
      float d = fabsf(x - w);
      if (d < s.ra) y = std::max(y, s.r + sqrtf(s.ra * s.ra - d * d));
    }
    return y;
  };
  // lower body: one skin from sill to hood centre line, with the arches cut into its lower edge
  std::vector<float> xs;
  for (float x = x0; x < x1; x += .42f) xs.push_back(x);
  for (auto &p : s.top) xs.push_back(p.x);
  for (float w : {s.wf, s.wr})
    if (w > x0)
      for (int i = 0; i <= 10; i++) {
        float q = w - cosf(PI * i / 10) * s.ra * .9995f;
        xs.push_back(q);
        if (i % 10 == 0) xs.push_back(q + (i ? .006f : -.006f));
      }
  std::sort(xs.begin(), xs.end());
  xs.erase(std::unique(xs.begin(), xs.end(), [](float a, float b) { return b - a < .004f; }), xs.end());
  int nx = (int)xs.size();
  const int K = 10;
  auto skin = [&](float x, int k) {
    float yt = topY(x), ys = yt - .055f, yl = std::min(sill(x), ys - .01f);
    if (k <= 5) {
      static const float t[] = {0, .22f, .46f, .70f, .88f, 1};
      float y = lerp(yl, ys, t[k]);
      return vec3{x, y, sideZ(x, y)};
    }
    static const float zf[] = {.965f, .90f, .62f, .3f, 0}, yf[] = {.48f, .72f, .93f, .99f, 1};
    return vec3{x, lerp(ys, yt, yf[k - 6]), sideZ(x, ys) * zf[k - 6]};
  };
  m.st = paint;
  for (float q : {-1.f, 1.f}) {
    uint32_t b = (uint32_t)m.out->v.size();
    for (int i = 0; i < nx; i++)
      for (int k = 0; k <= K; k++) {
        vec3 p = skin(xs[i], k), du = skin(xs[std::min(i + 1, nx - 1)], std::max(k, 1)) - skin(xs[std::max(i - 1, 0)], std::max(k, 1)),
             hi = k < K ? skin(xs[i], k + 1) : skin(xs[i], K - 1) * vec3{1, 1, -1}, dv = hi - skin(xs[i], std::max(k - 1, 0));
        vec3 n = cross(du, dv);
        if (n.y * .3f + n.z < 0 && k < 6) n = -n;
        if (k >= 6 && n.y < 0) n = -n;
        p.z *= q;
        n.z *= q;
        m.vert(p, n, {p.x, p.y});
      }
    for (int i = 0; i + 1 < nx; i++)
      for (int k = 0; k < K; k++) {
        uint32_t a = b + i * (K + 1) + k;
        m.tri(a, a + K + 1, a + K + 2);
        m.tri(a, a + K + 2, a + 1);
      }
    for (int e = 0; e < 2; e++) {
      float x = e ? x1 : x0;
      uint32_t o = m.vert({x, .6f, 0}, {e ? 1.f : -1.f, 0, 0}, {0, 0});
      for (int k = 0; k <= K; k++) {
        vec3 p = skin(x, k);
        p.z *= q;
        m.vert(p, {e ? 1.f : -1.f, 0, 0}, {p.z, p.y});
      }
      for (int k = 0; k < K; k++) m.tri(o, o + k + 1, o + k + 2);
      m.tri(o, o + 1, m.vert({x, s.y0, 0}, {e ? 1.f : -1.f, 0, 0}, {0, 0}));
    }
  }
  // wheels in their wells
  auto wheel = [&](float x, bool dual) {
    for (float q : {-1.f, 1.f}) {
      float zo = std::min(sideZ(std::max(x, x0), .5f), .97f) - .035f;
      if (dual) zo = 1.04f;
      vec3 o{x, s.r, q * (zo - .20f)}, d{0, 0, q};
      if (!dual) {
        m.st = S(0x08090a, M_PLAIN, .9f);
        patch(m, 8, 1, [&](float u, float v) { return vec3{x - cosf(u * PI) * s.ra, s.r + sinf(u * PI) * s.ra, q * lerp(zo - .42f, zo + .01f, v)}; });
        m.box({x, .5f, q * (zo - .43f)}, {s.ra, .22f, .005f});
        m.st = paint;
        patch(m, 10, 2, [&](float u, float v) {
          float a = u * PI, r = s.ra - .012f + v * .045f;
          vec3 p{x - cosf(a) * r, s.r + sinf(a) * r, 0};
          p.z = q * (sideZ(p.x, p.y) + (v > .1f && v < .9f ? .014f : -.004f));
          return p;
        });
      }
      float R0 = s.r;
      m.st = S(0x141416, M_RUBBER, .85f);
      lathe(m, o, d,
            {{R0 * .62f, -.02f},
             {R0 * .93f, -.02f},
             {R0, .03f},
             {R0, .17f},
             {R0 * .95f, .205f},
             {R0 * .70f, .215f},
             {R0 * .64f, .20f},
             {R0 * .64f, .20f},
             {R0 * .63f, .165f}},
            20);
      m.st = S(kind == 0 || !sd ? 0x8f959a : 0xb4b9bd, M_METAL, .28f, 0, .85f);
      lathe(m, o, d, {{R0 * .645f, .195f}, {R0 * .60f, .205f}, {R0 * .52f, .16f}, {R0 * .40f, .175f}, {R0 * .24f, .20f}, {R0 * .22f, .22f}, {0, .23f}}, 16);
      m.st = S(0x202326, M_PLAIN, .8f);
      for (int i = 0; i < 8; i++) {
        float a = TAU * i / 8;
        vec3 p = o + vec3{cosf(a) * R0 * .50f, sinf(a) * R0 * .50f, q * .172f};
        m.box(p, {.018f, .018f, .006f});
      }
    }
  };
  wheel(s.wf, false);
  wheel(s.wr, tk);
  m.st = S(0x0c0d0e, M_PLAIN, .9f);
  m.box({(std::max(x0, -2.5f) + 2.4f) * .5f, .34f, 0}, {(2.4f - std::max(x0, -2.5f)) * .5f, .07f, .55f});
  // greenhouse: every pillar and window lies in one leaning side plane, so nothing stands proud
  auto P = [&](vec2 l, float v, float q, float in = 0) { return vec3{lerp(l.x, l.y, v), lerp(s.belt, s.roof, v), q * (lerp(s.zb, s.zr, v) - in)}; };
  MB &g = pane ? *pane : m;
  Finish gf = pane ? S(0x51625e, M_PANE, .08f, 0, .16f) : S(0x36444c, M_METAL, .10f, 0, .82f);
  auto strip = [&](MB &t, vec2 a, vec2 b, float v0, float v1, float in = 0) {
    for (float q : {-1.f, 1.f}) t.quad(P(a, v0, q, in), P(b, v0, q, in), P(b, v1, q, in), P(a, v1, q, in));
  };
  vec2 A{s.a0, s.a1}, A2{s.a0 - .10f, s.a1 - .06f}, C{s.c0, s.c1}, B0, B1, C0;
  if (sd) {
    B0 = {-.20f, -.21f};
    B1 = {-.30f, -.30f};
    C0 = {-1.12f, -.84f};
  } else {
    B0 = {s.a0 - 1.0f, s.a1 - .55f};
    B1 = C0 = C;
    if (tk) B0 = {1.22f, 1.22f};
  }
  const float v0 = -.07f, hd = sd ? .93f : .84f;
  m.st = paint;
  strip(m, A, A2, v0, 1);
  strip(m, A2, C, hd, 1);
  if (sd) strip(m, B0, B1, v0, hd);
  strip(m, C0, C, v0, hd);
  if (!sd) strip(m, B0, C, v0, hd);
  g.st = gf;
  strip(g, A2, B0, 0, hd, .012f);
  if (sd) strip(g, B1, C0, 0, hd, .012f);
  m.st = trim;
  strip(m, A2, sd ? C0 : B0, v0, .035f, -.004f);
  if (sd)
    for (vec2 b : {B0, B1}) strip(m, b, b + vec2{.012f, .012f}, .03f, hd, -.003f);
  auto screen = [&](float xa, float xb, float bow, float v, float u) {
    float z = lerp(s.zb, s.zr, v) * (u * 2 - 1);
    return vec3{lerp(xa, xb, v) + bow * (1 - (u * 2 - 1) * (u * 2 - 1)) * (1 - v * .4f), lerp(s.belt, s.roof, v), z};
  };
  for (int e = 0; e < 2; e++) {
    float a = e ? s.c0 : s.a0, b = e ? s.c1 : s.a1, bow = e ? (sd ? -.10f : -.03f) : .11f;
    bool solidRear = e && !sd;
    auto f = [&](float u, float v) { return screen(a, b, bow, lerp(-.08f, 1, v), u); };
    if (solidRear) {
      m.st = paint;
      patch(m, 6, 3, f);
      g.st = gf;
      if (!tk)
        for (float q : {-1.f, 1.f}) {
          m.st = trim;
          m.box({s.c0 - .02f, 1.62f, q * .42f}, {.02f, .24f, .30f});
          m.st = gf;
          if (!pane)
            m.box({s.c0 - .045f, 1.62f, q * .42f}, {.004f, .21f, .27f});
          else {
            m.st = S(0x1a2226, M_METAL, .1f, 0, .5f);
            m.box({s.c0 - .045f, 1.62f, q * .42f}, {.004f, .21f, .27f});
          }
        }
      continue;
    }
    g.st = gf;
    patch(g, 8, 2, f);
    m.st = trim;
    for (float q : {0.f, 1.f})
      patch(m, 1, 2, [&](float u, float v) {
        vec3 p = f(q ? 1 - u * .035f : u * .035f, v);
        p.x += e ? -.006f : .006f;
        return p;
      });
    patch(m, 8, 1, [&](float u, float v) {
      vec3 p = f(u, v * .10f);
      p.x += e ? -.006f : .006f;
      return p;
    });
  }
  m.st = paint;
  patch(m, 8, 6, [&](float u, float v) {
    float z = u * 2 - 1, x = v * 2 - 1, xa = s.c1 - .02f, xb = s.a1 + .02f, bow = .07f * (1 - z * z);
    return vec3{lerp(xa - (sd ? bow : 0), xb + bow, v), s.roof - .012f + s.crown * (1 - z * z * z * z) * (1 - .5f * x * x * x * x), z * (s.zr + .012f)};
  });
  // cabin fittings, seen through the glass
  {
    float f0 = s.belt - .02f, sx = sd ? -.12f : tk ? 1.42f : .72f, dx = s.a0 - .22f;
    m.st = S(0x15161a, M_PLAIN, .9f);
    m.box({(s.a0 + (sd ? s.c0 : B0.x - .1f)) * .5f, f0 + .035f, 0}, {(s.a0 - (sd ? s.c0 : B0.x - .1f)) * .5f - .02f, .012f, s.zb - .04f});
    Finish seat = S(kind == 0 ? 0x23252a : kind == 2 ? 0x1c2230 : 0x5a4a3c, M_CLOTH, .8f);
    m.st = seat;
    for (float q : {-.38f, .38f}) {
      m.roundBox({sx, f0 + .13f, q}, {.07f, .17f, .25f}, .05f);
      m.roundBox({sx - .02f, f0 + .34f, q}, {.045f, .06f, .12f}, .035f);
    }
    if (sd) {
      m.roundBox({-1.05f, f0 + .10f, 0}, {.09f, .15f, .60f}, .05f);
      m.st = S(0x2a2c30, M_PLAIN, .8f);
      m.box({-1.38f, f0 + .05f, 0}, {.22f, .01f, .62f});
    }
    m.st = S(0x1c1d21, M_PLAIN, .8f);
    m.roundBox({dx, f0 + .05f, 0}, {.16f, .06f, s.zb - .08f}, .04f);
    mat4 X = m.X;
    m.X = X * mTrans({dx - .24f, f0 + .10f, -.38f}) * mQuat(qaxis({0, 0, 1}, -.45f));
    for (int i = 0; i < 12; i++) {
      float a = TAU * i / 12, b = TAU * (i + 1) / 12;
      m.cyl({0, cosf(a) * .17f, sinf(a) * .17f}, {0, cosf(b) * .17f, sinf(b) * .17f}, .013f, .013f, 5, false);
    }
    m.box({0, 0, 0}, {.01f, .02f, .16f});
    m.X = X;
    m.box({s.a1 + .05f, s.roof - .10f, 0}, {.012f, .035f, .11f});
    if (kind == 0) {
      m.st = S(0x30343a, M_METAL, .5f);
      m.box({-.26f, f0 + .23f, 0}, {.008f, .22f, .62f});
    }
  }
  // panel gaps, handles, mirrors, rub strips
  auto gap = [&](float x, float ya, float yb) {
    m.st = S(0x0a0a0b, M_PLAIN, .8f);
    for (float q : {-1.f, 1.f})
      for (int i = 0; i < 4; i++) {
        float a = lerp(ya, yb, i / 4.f), b = lerp(ya, yb, (i + 1) / 4.f);
        m.quad({x - .006f, a, q * (sideZ(x, a) + .002f)}, {x + .006f, a, q * (sideZ(x, a) + .002f)}, {x + .006f, b, q * (sideZ(x, b) + .002f)},
               {x - .006f, b, q * (sideZ(x, b) + .002f)});
      }
  };
  auto onSide = [&](float xa, float xb, float y, float h, float t) {
    for (float q : {-1.f, 1.f}) {
      float a = sideZ(xa, y), b = sideZ(xb, y);
      m.box({(xa + xb) * .5f, y, q * ((a + b) * .5f)}, {(xb - xa) * .5f, h, t});
    }
  };
  if (sd) {
    for (float x : {.86f, -.25f}) gap(x, .28f, .92f);
    gap(-1.02f, .73f, .92f);
    m.st = chrome;
    for (float x : {-.14f, -.88f}) onSide(x, x + .15f, .82f, .014f, .012f);
    m.st = trim;
    onSide(s.wr + .43f, s.wf - .43f, .545f, .026f, .012f);
  } else {
    gap(s.a0 - .12f, .45f, 1.1f);
    gap(B0.x + .02f, tk ? .5f : .45f, 1.1f);
    m.st = trim;
    onSide(B0.x + .08f, B0.x + .24f, .98f, .018f, .014f);
    if (!tk) {
      gap(-.72f, .45f, 1.1f);
      m.st = trim;
      onSide(-2.5f, B0.x - .1f, 1.10f, .010f, .008f);
    }
  }
  for (float q : {-1.f, 1.f}) {
    m.st = sd ? paint : trim;
    float mx = s.a0 - (sd ? .22f : .10f), my = s.belt + (sd ? .07f : .22f), mz = s.zb + (sd ? .15f : .17f);
    m.roundBox({mx, my, q * mz}, {.05f, sd ? .055f : .13f, sd ? .10f : .08f}, .025f);
    m.st = trim;
    m.box({mx, my - (sd ? .05f : .10f), q * (mz - .10f)}, {.022f, .016f, .08f});
    m.st = chrome;
    m.box({mx - .052f, my, q * mz}, {.002f, sd ? .042f : .11f, sd ? .082f : .065f});
  }
  // nose and tail
  float nx1 = x1, ly = sd ? .665f : tk ? .72f : .80f, gy = sd ? .665f : tk ? .98f : .80f, by = sd ? .43f : tk ? .56f : .46f;
  m.st = sd ? paint : S(0x2a2c2f, M_PLAIN, .6f);
  m.roundBox({nx1 - .02f, by, 0}, {.12f, .12f, tab(s.wid, x1) + .10f}, .05f);
  m.st = trim;
  m.box({nx1 + .102f, by + .015f, 0}, {.006f, .025f, tab(s.wid, x1) + .02f});
  m.st = S(0x0d0e10, M_PLAIN, .7f);
  m.box({nx1 + .004f, gy, 0}, {.018f, .078f, .40f});
  m.st = chrome;
  for (float q : {-1.f, 1.f}) {
    m.box({nx1 + .01f, gy + q * .082f, 0}, {.026f, .010f, .42f});
    m.box({nx1 + .01f, gy, q * .41f}, {.026f, .088f, .012f});
  }
  for (int i = -4; i <= 4; i++) m.box({nx1 + .018f, gy, i * .085f}, {.012f, .075f, .007f});
  for (float q : {-1.f, 1.f}) {
    m.st = S(0xdfe6ea, M_METAL, .10f, 0, .75f);
    m.roundBox({nx1 - .055f, ly, q * .60f}, {.075f, .080f, .165f}, .03f);
    m.st = S(0xfff6e0, M_GLOW, .2f, 0);
    m.cyl({nx1 + .015f, ly, q * .60f}, {nx1 + .023f, ly, q * .60f}, .058f, .058f, 12);
    m.st = S(0xe07a18, M_CARPAINT, .25f);
    m.roundBox({nx1 - .13f, ly, q * (tab(s.wid, nx1 - .12f) - .055f)}, {.075f, .072f, .058f}, .025f);
  }
  if (!tk) {
    m.st = sd ? paint : S(0x2a2c2f, M_PLAIN, .6f);
    m.roundBox({x0 + .02f, sd ? .47f : .44f, 0}, {.12f, sd ? .125f : .09f, tab(s.wid, x0) + .07f}, .05f);
    m.st = trim;
    m.box({x0 - .102f, sd ? .49f : .46f, 0}, {.006f, .025f, .84f});
    for (float q : {-1.f, 1.f}) {
      m.st = S(0xa81418, M_CARPAINT, .25f);
      if (sd) {
        m.roundBox({x0 + .035f, .725f, q * .63f}, {.055f, .075f, .21f}, .025f);
        m.st = S(0xe8e4dc, M_CARPAINT, .3f);
        m.box({x0 - .022f, .69f, q * .52f}, {.004f, .025f, .06f});
        m.st = S(0xd86a18, M_CARPAINT, .3f);
        m.box({x0 - .022f, .69f, q * .74f}, {.004f, .025f, .07f});
      } else {
        m.roundBox({x0 + .01f, 1.02f, q * .86f}, {.045f, .17f, .07f}, .02f);
        m.st = S(0x9a9da0, M_METAL, .5f, 0, .5f);
        m.box({x0 - .01f, 1.05f, q * .06f}, {.03f, .10f, .02f});
      }
    }
    gapRear(m, x0, sd);
  }
  if (sd) {
    decal(m, {x0 - .012f, .635f, -.17f}, {0, 0, .34f}, {0, .17f, 0}, tPlate);
    m.st = trim;
    m.cyl({1.3f, topY(1.3f) - .01f, .78f}, {1.18f, topY(1.3f) + .62f, .78f}, .004f, .003f, 4, false);
    m.box({1.06f, .975f, 0}, {.05f, .006f, .68f});
    m.st = S(0x55585c, M_METAL, .5f, 0, .7f);
    m.cyl({x0 - .06f, .27f, -.5f}, {x0 + .3f, .27f, -.5f}, .035f, .035f, 8);
  } else if (!tk)
    decal(m, {x0 - .115f, .40f, -.17f}, {0, 0, .34f}, {0, .17f, 0}, tPlate);
  if (kind == 0) {
    m.st = trim;
    m.box({-.40f, s.roof + s.crown + .005f, 0}, {.12f, .012f, .34f});
    m.st = S(0xfbe9a0, M_GLOW, .4f, .015f);
    m.roundBox({-.40f, s.roof + s.crown + .10f, 0}, {.085f, .085f, .31f}, .03f);
    float rx = .087f;
    decal(m, {-.40f + rx, s.roof + s.crown + .025f, .29f}, {0, 0, -.58f}, {0, .15f, 0}, tTaxi, .06f);
    decal(m, {-.40f - rx, s.roof + s.crown + .025f, -.29f}, {0, 0, .58f}, {0, .15f, 0}, tTaxi, .06f);
    for (float q : {-1.f, 1.f}) {
      float z = q * (sideZ(.3f, .72f) + .012f);
      decal(m, {.40f - .37f * q, .61f, z}, {.74f * q, 0, 0}, {0, .23f, 0}, tCabDoor);
    }
  }
  if (kind == 2) {
    m.st = trim;
    m.box({-.35f, s.roof + s.crown + .012f, 0}, {.10f, .02f, .55f});
    for (float q : {-1.f, 1.f}) {
      m.st = S(q < 0 ? 0xc81a1a : 0x1a3ad0, M_GLOW, .3f, .05f);
      m.roundBox({-.35f, s.roof + s.crown + .085f, q * .30f}, {.12f, .058f, .27f}, .03f);
      m.st = S({1, 1, 1}, M_SIGN, .6f);
      patch(
          m, 12, 4,
          [&](float u, float v) {
            float x = .30f + q * (u - .5f) * 2.1f, y = .60f + .30f * v;
            return vec3{x, y, q * (sideZ(x, y) + .006f)};
          },
          tPoliceDoor);
      m.st = S(0x1c4494, M_CARPAINT, .3f);
      for (vec2 e : {vec2{-2.35f, -1.9f}, vec2{1.42f, 2.2f}})
        for (int i = 0; i < 4; i++) {
          float a = lerp(e.x, e.y, i / 4.f), b = lerp(e.x, e.y, (i + 1) / 4.f);
          m.quad({a, .80f, q * (sideZ(a, .80f) + .003f)}, {b, .80f, q * (sideZ(b, .80f) + .003f)}, {b, .85f, q * (sideZ(b, .85f) + .003f)},
                 {a, .85f, q * (sideZ(a, .85f) + .003f)});
        }
    }
    m.st = S(0xa0a4a8, M_METAL, .3f, 0, .9f);
    m.cyl({1.02f, 1.06f, -.70f}, {1.10f, 1.06f, -.70f}, .05f, .06f, 10);
  }
  if (kind == 3) {
    for (float q : {-1.f, 1.f}) {
      auto sp = [&](float x, float y) {
        float v = (y - s.belt) / (s.roof - s.belt);
        return vec3{x, y, q * (lerp(s.zb, s.zr, v) + .006f)};
      };
      vec3 a = sp(q > 0 ? -2.35f : .55f, 1.18f), b = sp(q > 0 ? -2.35f : .55f, 1.84f);
      decal(m, a, {2.9f * q, 0, 0}, b - a, tVan);
    }
    m.st = S(0x9a9da0, M_METAL, .4f, 0, .8f);
    for (float x : {-2.2f, -1.0f, .3f}) {
      m.cyl({x, 2.14f, -.72f}, {x, 2.14f, .72f}, .018f, .018f, 6);
      for (float q : {-.72f, .72f}) m.cyl({x, 2.03f, q}, {x, 2.14f, q}, .014f, .014f, 5, false);
    }
    for (float q : {-.25f, .15f}) m.cyl({-2.5f, 2.18f, q}, {.6f, 2.18f, q}, .022f, .022f, 6);
    for (int i = 0; i < 9; i++) m.cyl({-2.35f + i * .34f, 2.18f, -.25f}, {-2.35f + i * .34f, 2.18f, .15f}, .014f, .014f, 5, false);
  }
  if (tk) truckBody(m);
}

void Kit::gapRear(MB &m, float x0, bool sd) {
  m.st = S(0x0a0a0b, M_PLAIN, .8f);
  if (sd) {
    m.box({x0 - .001f, .615f, 0}, {.004f, .006f, .70f});
  } else {
    m.box({x0 - .002f, .85f, 0}, {.004f, .30f, .006f});
    m.box({x0 + .025f, 1.6f, 0}, {.012f, .44f, .007f});
  }
}

void Kit::truckBody(MB &m) {  // cargo box, roll door, rails, step bumper and lamps
  const float a = -3.62f, b = .80f, lo = .92f, hi = 3.12f, w = 1.10f;
  m.st = S(0xe6e3da, M_PLAIN, .5f);
  m.box({(a + b) * .5f, (lo + hi) * .5f, 0}, {(b - a) * .5f, (hi - lo) * .5f, w});
  m.st = S(0xa9adb0, M_METAL, .35f, 0, .85f);
  for (float q : {-1.f, 1.f}) {
    for (float y : {lo + .05f, hi - .05f}) m.box({(a + b) * .5f, y, q * (w + .008f)}, {(b - a) * .5f + .01f, .055f, .012f});
    for (float x : {a, b}) m.box({x, (lo + hi) * .5f, q * w}, {.03f, (hi - lo) * .5f + .01f, .03f});
    for (int i = 1; i < 6; i++) m.box({lerp(a, b, i / 6.f), (lo + hi) * .5f, q * (w + .003f)}, {.006f, (hi - lo) * .5f, .004f});
  }
  m.st = S(0xc4c6c4, M_CORRUGATE, .5f);
  m.box({a - .012f, (lo + hi) * .5f + .02f, 0}, {.01f, (hi - lo) * .5f - .10f, w - .10f});
  m.st = S(0x6a6e72, M_METAL, .4f, 0, .8f);
  m.box({a - .035f, lo + .22f, 0}, {.02f, .035f, .13f});
  m.st = S(0x232629, M_METAL, .7f);
  for (float q : {-.38f, .38f}) m.box({-.5f, .72f, q}, {2.9f, .09f, .045f});
  m.box({a + .10f, .50f, 0}, {.05f, .05f, 1.0f});
  for (float q : {-.6f, .6f}) m.box({a + .10f, .68f, q}, {.035f, .18f, .035f});
  m.st = S(0x1a1a1c, M_RUBBER, .9f);
  for (float q : {-.84f, .84f}) m.box({-2.62f, .52f, q}, {.008f, .28f, .20f});
  m.st = S(0x9a9ea2, M_METAL, .3f, 0, .9f);
  m.cyl({-.75f, .62f, .78f}, {.15f, .62f, .78f}, .20f, .20f, 14);
  m.st = S(0x3a3e42, M_METAL, .6f);
  m.box({-.35f, .62f, -.80f}, {.38f, .19f, .16f});
  for (float q : {-1.f, 1.f}) {
    m.st = S(0xa81418, M_CARPAINT, .25f);
    m.box({a - .02f, lo - .10f, q * .85f}, {.03f, .06f, .13f});
    m.st = S(0xe07a18, M_CARPAINT, .25f);
    for (float x : {a + .1f, b - .1f}) m.box({x, hi - .05f, q * (w + .022f)}, {.05f, .018f, .006f});
    m.box({2.36f, 2.21f, q * .55f}, {.05f, .025f, .03f});
    vec3 o{(a + b) * .5f - 1.75f * q, lo + .55f, q * (w + .012f)};
    decal(m, o, {3.5f * q, 0, 0}, {0, 1.45f, 0}, tTruck);
    decal(m, {o.x + .2f * q, lo + .12f, q * (w + .016f)}, {1.5f * q, 0, 0}, {0, .62f, 0}, tTags[q > 0 ? 0 : 4]);
    decal(m, {o.x + 2.1f * q, lo + .16f, q * (w + .017f)}, {1.3f * q, 0, 0}, {0, .54f, 0}, tTags[q > 0 ? 6 : 3]);
  }
  decal(m, {a - .024f, lo + .5f, -.75f}, {0, 0, 1.5f}, {0, .62f, 0}, tTags[1]);
  decal(m, {a - .024f, lo + 1.25f, -.95f}, {0, 0, 1.25f}, {0, .52f, 0}, tTags[5]);
}

void Kit::parked(float x, float z, float yaw, int kind, unsigned tint) {  // collision follows the hood, screens, roof and trunk
  MB m = mb(), g(&glass);
  m.X = g.X = mAt({x, 0, z}, yaw);
  car(m, kind, &g, tint);
  const CarSpec &s = carSpec(kind);
  vec3 f = yawDir(yaw), c{x, 0, z};
  bool sd = kind <= 2;
  auto bx = [&](float a, float b, float hz, float h, bool thin) {
    solid(SOL_BOX, c + f * ((a + b) * .5f), {(b - a) * .5f, 0, hz}, yaw, 0, h, h, SF_METAL, thin);
  };
  auto ramp = [&](float lo, float hi, float hz, float ya, float yb) {
    solid(SOL_WEDGE, c + f * ((lo + hi) * .5f), {fabsf(hi - lo) * .5f, 0, hz}, hi > lo ? yaw : yaw + PI, 0, ya, yb, SF_METAL, true);
  };
  float rf = s.roof + s.crown - .01f;
  if (sd) {
    bx(-2.72f, 1.0f, .93f, .975f, true);
    ramp(2.72f, 1.0f, .90f, .74f, .965f);
    bx(s.c1, s.a1, s.zr, rf, true);
    ramp(s.a0 + .1f, s.a1, .72f, s.belt, rf);
    ramp(s.c0 - .1f, s.c1, .72f, s.belt, rf);
  } else if (kind == 3) {
    bx(s.c0 - .06f, s.a1, .97f, rf, false);
    ramp(s.a0 + .1f, s.a1, .90f, s.belt, rf);
    ramp(2.76f, s.a0, .93f, .94f, 1.14f);
  } else {
    bx(-3.65f, .85f, 1.12f, 3.12f, false);
    bx(.85f, s.a1, .95f, rf, false);
    ramp(s.a0 + .1f, s.a1, .92f, 1.2f, rf);
    bx(2.3f, 3.08f, .94f, 1.17f, true);
  }
}
