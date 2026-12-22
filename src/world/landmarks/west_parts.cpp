// GRIDLOCK '02 - signs, masonry and streets for the landmarks of the west side

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"

// ---- the west side: Times Square and its theatres, Herald Square, the arena, the post office, the bus terminal, the Empire State, Bryant Park and the ----
bool Kit::wHas(const Poly &p, vec2 q) {
  float s = polyArea(p) > 0 ? 1.f : -1.f;
  for (size_t k = 0; k < p.size(); k++) {
    vec2 a = p[k], e = p[(k + 1) % p.size()] - a;
    if ((e.x * (q.y - a.y) - e.y * (q.x - a.x)) * s < 0) return false;
  }
  return p.size() > 2;
}

Kit::WWall Kit::wSide(vec2 a, vec2 b, float y) {
  vec3 e{b.x - a.x, 0, b.y - a.y};
  float L = len(e);
  vec3 r = norm(e);
  return {{a.x, y, a.y}, r, cross(r, vec3{0, 1, 0}), L};
}  // from left foot to right foot

std::vector<Kit::WWall> Kit::wWalls(const Poly &p, float y) {
  std::vector<WWall> o;
  bool f = polyArea(p) > 0;
  for (size_t i = 0; i < p.size(); i++) {
    vec2 a = p[i], c = p[(i + 1) % p.size()];
    if (f) std::swap(a, c);
    if (len(c - a) > .3f) o.push_back(wSide(a, c, y));
  }
  return o;
}

Kit::WWall Kit::wFace(const Poly &p, vec2 n) {
  WWall b{};
  float bd = -2;
  for (auto &w : wWalls(p)) {
    float d = w.n.x * n.x + w.n.z * n.y;
    if (d > bd) {
      bd = d;
      b = w;
    }
  }
  return b;
}  // the wall that looks most in direction n

// One wall of windows as a single quad, its bays fitted to the width.
void Kit::wSkin(const WWall &w, float y0, float y1, Finish f, int seed, float x0, float x1) {
  if (x1 < 0) x1 = w.w;
  bool win = f.mat == M_FACADE || f.mat == M_CURTAIN;
  float b = f.mat == M_CURTAIN ? 1.6f : 3.2f, u = win ? (seed % 89 + 1) * 64.f : 0, L = win ? std::max(1.f, roundf((x1 - x0) / b)) * b : x1 - x0;
  MB m = wAt(w);
  m.st = f;
  m.quadUV({x0, y0, 0}, {x1, y0, 0}, {x1, y1, 0}, {x0, y1, 0}, {u, y0, u + L, y1});
}

void Kit::wPiers(const WWall &w, float y0, float y1, float bay, float half, float d, Finish f, float x0, float x1) {
  if (x1 < 0) x1 = w.w;
  int n = std::max(1, (int)roundf((x1 - x0) / bay));
  MB m = wAt(w);
  m.st = f;
  for (int i = 0; i <= n; i++) {
    float x = clampf(lerp(x0, x1, (float)i / n), x0 + half, x1 - half);
    m.bbox({x - half, y0, -.02f}, {x + half, y1, d}, 20);
  }
}

void Kit::wBelt(const WWall &w, float y, float h, float d, Finish f) {
  MB m = wAt(w);
  m.st = f;
  m.bbox({-d, y, -.02f}, {w.w + d, y + h, d}, 16);
}

// A block of building over a convex outline, y measured from the pavement. On the side that faces "shops" the wall starts above them: they have rooms of
// their own.
void Kit::wMass(const Poly &p, float y0, float y1, Finish f, int seed, bool nr, int k, unsigned trim, vec3 shops) {
  if (p.size() < 3) return;
  bool brick = f.mat == M_FACADE && (f.param < .06f || f.param > .8f);
  auto ws = wWalls(p);
  auto foot = [&](const WWall &w) { return nr && dot(w.n, shops) > .99f ? 4.3f : y0; };
  for (auto &w : ws) wSkin(w, foot(w), y1, f, seed);
  padPoly(p, CURB + y1, S(0x5e5850, M_ROOF, .9f), Finish(), 0);
  Finish t = S(trim, M_STONE, .8f, 0, 1);
  if (k & WM_CORNICE)
    for (auto &w : ws) {
      wBelt(w, y1 - .9f, .9f, .55f, t);
      if (nr) wBelt(w, y1 - 1.7f, .35f, .2f, t);
    }
  if (!nr) return;
  if (!(k & WM_NOSOLID)) solidPoly(p, y0 < .5f ? 0 : CURB + y0, CURB + y1, SF_CONCRETE);
  if (!(k & WM_PLAINTOP))
    for (auto &w : ws) {
      MB m = wAt(w);
      m.st = f.mat == M_CURTAIN ? S(0x3a3e42, M_METAL, .5f, 0, .4f) : S(f.col * .92f, brick ? M_BRICK : M_STONE, .9f, 0, .7f);
      m.bbox({0, y1, -.3f}, {w.w, y1 + .95f, .02f}, 4);
      m.st = t;
      m.bbox({-.05f, y1 + .95f, -.36f}, {w.w + .05f, y1 + 1.1f, .08f});
    }
  if (k & WM_PIERS)
    for (auto &w : ws)
      wPiers(w, foot(w), y1 - (k & WM_CORNICE ? 1.7f : 0), f.mat == M_CURTAIN ? 6.4f : 6.4f, f.mat == M_CURTAIN ? .09f : .42f,
             f.mat == M_CURTAIN ? .22f : .28f,
             f.mat == M_CURTAIN ? S(0x8a9094, M_METAL, .35f, 0, .8f)
             : brick            ? S(f.col, M_BRICK, .9f, 0, .5f)
                                : S(f.col * 1.03f, M_STONE, .85f, 0, .5f));
}

// Rooftop plant: a bulkhead both versions show, and the small stuff up close.
void Kit::wRoof(const Poly &p, float y, int seed, bool nr, bool tank) {
  Rng r(seed * 13 + 5);
  vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f}, c{0, 0};
  for (vec2 q : p) {
    lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
    hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
    c = c + q * (1.f / p.size());
  }
  float W = hi.x - lo.x, D = hi.y - lo.y, h = r.r(3.5f, 6);
  MB m = mb();
  m.st = S(0x7a7468, M_BRICK, .9f, 0, .5f);
  Poly q = wCut(p, c.x - W * .2f, c.x + W * .18f, c.y - D * .22f, c.y + D * .16f);
  if (q.size() > 2) wMass(q, y, y + h, S(0x7a7468, M_BRICK, .9f), seed, nr, WM_PLAINTOP);
  if (!nr) return;
  for (int i = 0; i < 7; i++) {
    vec2 a{r.r(lo.x + 2, hi.x - 2), r.r(lo.y + 2, hi.y - 2)};
    float s = r.r(.7f, 1.5f), g = r.r(1, 2.2f);
    if (!wHas(wIn(p, 2.2f), a) || wHas(wIn(q, -2), a)) continue;
    m.st = S(0x9a9ea0, M_METAL, .5f, 0, .4f);
    m.bbox({a.x - s, CURB + y, a.y - s * .7f}, {a.x + s, CURB + y + g, a.y + s * .7f}, 4);
    m.st = S(0x4a4e50, M_CORRUGATE, .6f);
    m.bbox({a.x - s * .8f, CURB + y + g, a.y - s * .5f}, {a.x + s * .8f, CURB + y + g + .12f, a.y + s * .5f}, 4);
  }
  if (tank) waterTower({lerp(lo.x, hi.x, .74f), CURB + y, lerp(lo.y, hi.y, .3f)}, 1.15f);
}

// ---- signs ------------------------------------------------------------------
void Kit::wBoard(const WWall &w, float x, float y, float W, float H, vec4 uv, float em, bool nr, float out,
                 int video) {  // a framed board standing off the wall; video >= 0 shows that channel instead of a picture
  MB m = wAt(w);
  float b = std::min(.28f, W * .03f);
  if (nr) {
    m.st = S(0x202226, M_METAL, .5f, 0, .2f);
    m.bbox({x, y, -.02f}, {x + W, y + H, out}, 16);
    m.st = S(video >= 0 ? 0x34383c : 0x5a5e60, M_METAL, .4f, 0, .5f);
    for (float q : {y, y + H - b}) m.bbox({x, q, out}, {x + W, q + b, out + .09f}, 16);
    for (float q : {x, x + W - b}) m.bbox({q, y + b, out}, {q + b, y + H - b, out + .09f}, 16);
  }
  if (video >= 0) {
    m.st = wVideo(video);
    m.quadUV({x + b, y + b, out + .03f}, {x + W - b, y + b, out + .03f}, {x + W - b, y + H - b, out + .03f}, {x + b, y + H - b, out + .03f}, {0, 0, 1, 1});
    return;
  }
  decal(m, {x + b, y + b, out + .03f}, {W - 2 * b, 0, 0}, {0, H - 2 * b, 0}, uv, em);
  if (nr && W > 6) {
    m.st = S(0x3a3e40, M_METAL, .5f);
    int n = (int)(W / 3);
    for (int i = 0; i < n; i++) {
      float c = x + (i + .5f) * W / n;
      m.bbox({c - .03f, y - .25f, out}, {c + .03f, y - .19f, out + 1.1f});
      m.st = S(0xfff0d0, M_GLOW, .5f, .16f);
      m.bbox({c - .26f, y - .18f, out + .95f}, {c + .26f, y - .06f, out + 1.15f});
      m.st = S(0x3a3e40, M_METAL, .5f);
    }
  }  // flood lamps on arms
}

// Fills part of a wall with a patchwork of video and printed boards. Stepping through the pictures keeps neighbours different.
void Kit::wSigns(const WWall &w, float x0, float x1, float y0, float y1, int seed, bool nr, float maxW) {
  Rng r(seed * 31 + 7);
  int a = r.i(16), t2 = r.i(12), c = r.i(16);
  auto wide = [&] {
    a = (a + 5) & 15;
    return twWide[a];
  };
  float x = x0;
  while (x1 - x > 5) {
    float W = std::min(x1 - x, r.r(8, maxW));
    if (x1 - x - W < 5) W = x1 - x;
    float y = y0;
    while (y1 - y > 3.2f) {
      float R = y1 - y, H;
      int t = r.i(10), v = -1;
      vec4 uv = twWide[0];
      if (t < 4 && R > W * 1.9f && W < 12) {
        H = W * 2;
        uv = twTall[t2 = (t2 + 5) % 12];
        if (H > R) H = R;
      } else if (t < 7 && R > W * .5f) {
        H = W * .5f;
        uv = wide();
      } else {
        v = c = (c + 7) & 15;
        H = std::min(R, W * r.r(.55f, .85f));
        if (R - H < 3.2f) H = R;
      }
      wBoard(w, x + .2f, y + .2f, W - .4f, H - .4f, uv, .075f, nr, r.r(.35f, 1.3f), v);
      y += H;
    }
    x += W;
  }
}

// Letters on a dark raceway, for names over doors and along roofs.
void Kit::wName(const WWall &w, float cx, float y, float h, vec4 uv, float em, float z) {
  float W = h * fabsf((uv.z - uv.x) / (uv.w - uv.y));
  MB m = wAt(w);
  decal(m, {cx - W * .5f, y, z}, {W, 0, 0}, {0, h, 0}, uv, em);
}

void Kit::wBlade(const WWall &w, float x, float y, float h, float d, vec4 uv, bool nr,
                 unsigned edge) {  // sign standing out over the sidewalk, read from both sides
  MB m = wAt(w);
  m.st = S(edge, M_METAL, .5f, 0, .1f);
  m.bbox({x - .18f, y, .5f}, {x + .18f, y + h, .5f + d});
  decal(m, {x - .19f, y + .12f, .56f}, {0, 0, d - .12f}, {0, h - .24f, 0}, uv, .12f);
  decal(m, {x + .19f, y + .12f, .44f + d}, {0, 0, .12f - d}, {0, h - .24f, 0}, uv, .12f);
  if (!nr) return;
  m.st = S(0x2a2c2e, M_METAL, .5f);
  for (float q : {y + h * .12f, y + h * .5f, y + h * .88f}) m.bbox({x - .05f, q, 0}, {x + .05f, q + .1f, .5f});
  m.st = S(0xffd890, M_GLOW, .5f, .10f);
  int n = (int)(h / .42f);
  for (int i = 0; i <= n; i++) {
    float q = y + h * i / n;
    for (float z : {.5f, .5f + d}) m.box({x, q, z}, {.05f, .05f, .05f});
  }
}

// A row of bulbs as small quads facing out of the wall frame.
void Kit::wBulbs(MB &m, vec3 a, vec3 b, vec3 up, float step, float s) {
  vec3 d = b - a;
  float L = len(d);
  d = d / L;
  int n = std::max(1, (int)(L / step));
  for (int i = 0; i <= n; i++) {
    vec3 c = a + d * (L * i / n);
    m.quad(c - d * s - up * s, c + d * s - up * s, c + d * s + up * s, c - d * s + up * s);
  }
}

// Theatre canopy with the title on three sides, doors and poster cases under it.
void Kit::wMarquee(const WWall &w, float cx, float W, int show, bool nr, float D) {
  const float y0 = 4.0f, y1 = 6.1f;
  float a = cx - W * .5f, b = cx + W * .5f;
  MB m = wAt(w);
  m.st = S(0x7a1c1c, M_CARPAINT, .4f);
  m.bbox({a, y0, 0}, {b, y1, D}, 16);
  vec4 t = twShow[show % 16];
  decal(m, {a + .15f, y0 + .15f, D + .02f}, {W - .3f, 0, 0}, {0, y1 - y0 - .3f, 0}, t, .20f);
  vec4 s = t;
  s.z = lerp(t.x, t.z, .5f);
  float k = lerp(t.x, t.z, .16f);
  s.x = k;
  s.z = lerp(t.x, t.z, .84f);
  decal(m, {a - .02f, y0 + .15f, .2f}, {0, 0, D - .3f}, {0, y1 - y0 - .3f, 0}, s, .20f);
  decal(m, {b + .02f, y0 + .15f, D - .1f}, {0, 0, .3f - D}, {0, y1 - y0 - .3f, 0}, s, .20f);
  if (!nr) {
    decal(m, {a, 0, .03f}, {W, 0, 0}, {0, 3, 0}, twDoor[show & 1], .06f);
    return;
  }
  m.st = S(0xc89a3a, M_METAL, .3f, 0, .8f);
  for (float q : {y0 - .06f, y1}) m.bbox({a - .08f, q, -.02f}, {b + .08f, q + .12f, D + .08f}, 16);
  m.st = S(0xffe0a0, M_GLOW, .5f, .22f);
  vec3 up{0, 1, 0};
  for (float q : {y0 + .10f, y1 - .10f}) {
    wBulbs(m, {a + .1f, q, D + .035f}, {b - .1f, q, D + .035f}, up, .42f);
    wBulbs(m, {a - .035f, q, .2f}, {a - .035f, q, D - .1f}, up, .42f);
    wBulbs(m, {b + .035f, q, D - .1f}, {b + .035f, q, .2f}, up, .42f);
  }
  m.st = S(0xffd890, M_GLOW, .5f, .12f);
  for (float z = .5f; z < D; z += .8f) wBulbs(m, {a + .3f, y0 - .075f, z}, {b - .3f, y0 - .075f, z}, {0, 0, 1}, .8f, .09f);  // the bulbs under the canopy
  m.st = S(0x3a3e42, M_METAL, .5f);
  for (float q : {a + .6f, b - .6f}) m.cyl({q, y1, D - .5f}, {q, y1 + 3, .02f}, .04f, .04f, 6, false);
  int nd = std::max(1, (int)(W * .62f / 3.6f));
  float dw = W * .62f / nd;
  for (int i = 0; i < nd; i++) decal(m, {cx - W * .31f + i * dw, 0, .03f}, {dw - .1f, 0, 0}, {0, 2.75f, 0}, twDoor[show & 1], .07f);
  for (float s2 : {-1.f, 1.f})
    for (int i = 0; i < 2; i++) {
      float x = cx + s2 * (W * .34f + .75f + i * 1.5f) - .6f;
      m.st = S(0xb8862a, M_METAL, .3f, 0, .8f);
      m.bbox({x - .07f, .72f, 0}, {x + 1.27f, 3.26f, .10f}, 16);
      decal(m, {x, .79f, .115f}, {1.2f, 0, 0}, {0, 2.4f, 0}, twTall[(show + i * 5 + (s2 > 0 ? 3 : 0)) % 12], .05f);
    }
  vec3 c = wPt(w, cx, y0 - .8f, D * .6f);
  wLamp(c, {1.5f, 1.15f, .7f}, W * .9f);
  solid(SOL_BOX, wPt(w, cx, 0, D * .5f), {W * .5f, 0, D * .5f}, atan2f(w.r.z, w.r.x), CURB + y0 - .06f, CURB + y1 + .1f, CURB + y1 + .1f, SF_METAL, true);
}

// Ground floor of glass with shops behind it; kinds pick the room and the name above.
void Kit::wGlass(const WWall &w, float x0, float x1, int kind, bool nr, float h, unsigned trim, bool posh) {
  MB m = wAt(w);
  m.st = S(trim, M_METAL, .5f, 0, .3f);
  int n = std::max(1, (int)roundf((x1 - x0) / 9));
  for (int i = 0; i < n; i++) {
    float a = lerp(x0, x1, (float)i / n), b = lerp(x0, x1, (i + 1.f) / n), g = std::min(b - a, 22.f);
    int k = kind + i * 3;
    float u = (k * 5 % 56) * 25.2f + 3;
    m.st = S(0xffffff, M_SHOPWIN, .1f);
    m.quadUV({a + .2f, .35f, .02f}, {b - .2f, .35f, .02f}, {b - .2f, 2.95f, .02f}, {a + .2f, 2.95f, .02f}, {u, .35f, u + g - .4f, 2.95f});
    if (posh) {
      m.st = S(trim, M_METAL, .4f, 0, .5f);
      m.quad({a, 2.95f, .15f}, {b, 2.95f, .15f}, {b, h, .15f}, {a, h, .15f});
      float W = std::min(b - a - .8f, 6.4f), c = (a + b) * .5f;
      decal(m, {c - W * .5f, 3.02f + (h - 3 - W * .115f) * .5f, .17f}, {W, 0, 0}, {0, W * .115f, 0}, twPosh[k & 7], .10f);
    } else {
      m.st = S({.85f, .85f, .85f}, M_SIGN, .5f, .09f, 1);
      m.quadUV({a + .3f, 3.1f, .16f}, {b - .3f, 3.1f, .16f}, {b - .3f, h - .1f, .16f}, {a + .3f, h - .1f, .16f}, tShop[k % (int)tShop.size()]);
    }
    if (!nr) continue;
    m.st = S(trim, M_METAL, .45f, 0, .4f);
    m.bbox({a, 0, -.02f}, {b, .35f, .10f}, 16);
    m.bbox({a, 2.95f, -.02f}, {b, h, .14f}, 16);
    m.bbox({a - .2f, 0, -.02f}, {a + .2f, h, .22f}, 16);
    int q = std::max(2, (int)((b - a) / 1.9f));
    for (int j = 1; j < q; j++) {
      float x = lerp(a, b, (float)j / q);
      m.bbox({x - .035f, .35f, 0}, {x + .035f, 2.95f, .08f}, 16);
    }
    m.st = S(0xd8dcde, M_METAL, .25f, 0, .9f);
    m.bbox({a + (b - a) * .5f + .08f, .95f, .1f}, {a + (b - a) * .5f + .12f, 1.6f, .15f});
  }
}

// Detailed storefronts from the skate block's builder, about ten metres each.
void Kit::wShops(const WWall &w, float x0, float x1, int seed, bool nr, int open) {
  const float h = 4.3f;
  if (!nr) {
    wGlass(w, x0, x1, seed, false, h);
    return;
  }
  MB m = wAt(w);
  Rng r(seed * 7 + 3);
  int n = std::max(1, (int)roundf((x1 - x0) / 9.5f));
  for (int i = 0; i < n; i++) {
    float sw = (x1 - x0) / n;
    storefront(m, x0 + i * sw, sw, (seed * 5 + i * 7) % (int)shops().size(), h, 0x5a5650, r, r.chance(.08f), (i ? 0 : open & 1) | (i < n - 1 ? 0 : open & 2));
  }
}

// ---- masonry ----------------------------------------------------------------
// Round-headed window or doorway laid on a wall: glass, raised surround with a keystone, bars.
void Kit::wArch(MB &m, float cx, float y, float w, float h, Finish glass, Finish trim, float d, float uSeed, int bars) {
  const int N = 8;
  float r = w * .5f, ys = y + h - r;
  m.st = glass;
  uint32_t c = m.vert({cx, ys, .03f}, {0, 0, 1}, {uSeed + r, ys});
  for (int i = 0; i <= N; i++) {
    float a = PI * i / N;
    m.vert({cx + cosf(a) * r, ys + sinf(a) * r, .03f}, {0, 0, 1}, {uSeed + r + cosf(a) * r, ys + sinf(a) * r});
  }
  for (int i = 0; i < N; i++) m.tri(c, c + 1 + i, c + 2 + i);
  m.quadUV({cx - r, y, .03f}, {cx + r, y, .03f}, {cx + r, ys, .03f}, {cx - r, ys, .03f}, {uSeed, y, uSeed + w, ys});
  m.st = trim;
  float t = std::min(.5f, w * .13f);
  for (float s : {-1.f, 1.f}) m.bbox({cx + (s < 0 ? -r - t : r), y, 0}, {cx + (s < 0 ? -r : r + t), ys, d}, 16);
  for (int i = 0; i < N; i++) {
    float a = PI * i / N, b = PI * (i + 1) / N;
    vec3 p{cx + cosf(a) * r, ys + sinf(a) * r, 0}, q{cx + cosf(b) * r, ys + sinf(b) * r, 0}, P{cx + cosf(a) * (r + t), ys + sinf(a) * (r + t), 0},
        Q{cx + cosf(b) * (r + t), ys + sinf(b) * (r + t), 0}, z{0, 0, d};
    m.quad(p + z, P + z, Q + z, q + z);
    m.quad(P, Q, Q + z, P + z);
    m.quad(q, p, p + z, q + z);
  }
  m.bbox({cx - t * .7f, ys + r - .1f, 0}, {cx + t * .7f, ys + r + t * 1.5f, d * 1.5f}, 16);
  if (bars) {
    m.st = S(0x3a3a34, M_METAL, .5f, 0, .5f);
    for (int i = 1; i <= bars; i++) {
      float x = cx - r + w * i / (bars + 1), dx = fabsf(x - cx);
      m.bbox({x - .06f, y, .03f}, {x + .06f, ys + sqrtf(std::max(0.f, r * r - dx * dx)), .10f}, 16);
    }
    for (float q : {ys, y + (ys - y) * .5f}) m.bbox({cx - r, q - .06f, .03f}, {cx + r, q + .06f, .10f}, 16);
  }
}

void Kit::wColumn(MB &m, vec3 p, float r, float h, Finish f, int seg) {  // base mouldings, tapered shaft, leafy capital, abacus
  m.st = f;
  m.bbox({p.x - r * 1.45f, p.y, p.z - r * 1.45f}, {p.x + r * 1.45f, p.y + r * .5f, p.z + r * 1.45f}, 4);
  lathe(m, p, {0, 1, 0},
        {{r * 1.35f, r * .5f},
         {r * 1.4f, r * .7f},
         {r * 1.2f, r * .9f},
         {r, r * 1.15f},
         {r * .98f, h * .4f},
         {r * .84f, h - r * 2.5f},
         {r * .95f, h - r * 2.4f},
         {r * .95f, h - r * 1.6f},
         {r * 1.4f, h - r * .45f}},
        seg);
  for (int i = 0; i < 8; i++) {
    float a = TAU * (i + .5f) / 8;
    vec3 d{cosf(a), 0, sinf(a)}, s{-d.z, 0, d.x}, q = p + d * (r * .95f) + vec3{0, h - r * 2.35f, 0};
    m.quad(q - s * (r * .28f), q + s * (r * .28f), q + s * (r * .2f) + d * (r * .42f) + vec3{0, r * 1.45f, 0},
           q - s * (r * .2f) + d * (r * .42f) + vec3{0, r * 1.45f, 0});
  }
  m.bbox({p.x - r * 1.4f, p.y + h - r * .45f, p.z - r * 1.4f}, {p.x + r * 1.4f, p.y + h, p.z + r * 1.4f});
}

void Kit::wBalustrade(vec3 a, vec3 b, Finish f, float h, bool rl,
                      const char *nm) {  // piers, turned balusters and a broad rail that can be ground
  vec3 d = b - a;
  float L = len(d);
  d = d / L;
  MB m = mb();
  float yaw = atan2f(d.z, d.x);
  m.X = mAt(a, yaw);
  m.st = f;
  int n = std::max(1, (int)roundf(L / 4.2f));
  m.bbox({0, 0, -.2f}, {L, .16f, .2f});
  m.bbox({-.05f, h - .16f, -.23f}, {L + .05f, h, .23f});
  for (int i = 0; i <= n; i++) {
    float x = clampf(L * i / n, .3f, L - .3f);
    m.bbox({x - .3f, 0, -.25f}, {x + .3f, h + .02f, .25f}, 4);
  }
  int k = (int)(L / .42f);
  for (int i = 0; i < k; i++) {
    float x = (i + .5f) * L / k;
    m.cyl({x, .16f, 0}, {x, h * .5f, 0}, .06f, .10f, 6, false);
    m.cyl({x, h * .5f, 0}, {x, h - .16f, 0}, .10f, .05f, 6, false);
  }
  solid(SOL_BOX, (a + b) * .5f, {L * .5f, 0, .22f}, yaw, a.y - .1f, a.y + h, a.y + h, SF_CONCRETE, true);
  if (rl) rail({a + vec3{0, h + .01f, 0}, b + vec3{0, h + .01f, 0}}, SF_CONCRETE, nm);
}

void Kit::wFigure(MB &m, vec3 p, float yaw, float h, Finish f, int pose) {  // draped stone or bronze figure, front along +x
  mat4 X = m.X;
  m.X = X * mAt(p, yaw);
  m.st = f;
  float s = h / 1.8f;
  auto q = [&](float x, float y, float z) { return vec3{x * s, y * s, z * s}; };
  Ring r[] = {{q(0, 0, 0), q(.24f, 0, 0), q(0, 0, .28f), f.col, f.mat, f.rough},     {q(.02f, .5f, 0), q(.17f, 0, 0), q(0, 0, .22f), f.col, f.mat, f.rough},
              {q(0, .95f, 0), q(.15f, 0, 0), q(0, 0, .20f), f.col, f.mat, f.rough},  {q(.02f, 1.3f, 0), q(.15f, 0, 0), q(0, 0, .23f), f.col, f.mat, f.rough},
              {q(0, 1.47f, 0), q(.10f, 0, 0), q(0, 0, .19f), f.col, f.mat, f.rough}, {q(0, 1.54f, 0), q(.06f, 0, 0), q(0, 0, .06f), f.col, f.mat, f.rough}};
  m.loft(r, 6, 10);
  m.ball(q(.02f, 1.66f, 0), q(.10f, .13f, .09f), 9, 7);
  auto arm = [&](vec3 a, vec3 b, vec3 c) {
    m.cyl(a, b, .055f * s, .05f * s, 6, false);
    m.cyl(b, c, .05f * s, .035f * s, 6);
  };
  if (pose == 0) {
    arm(q(0, 1.42f, .2f), q(.05f, 1.12f, .28f), q(.2f, .95f, .22f));
    arm(q(0, 1.42f, -.2f), q(.05f, 1.12f, -.28f), q(.22f, 1.05f, -.12f));
  } else {
    arm(q(0, 1.42f, .2f), q(.12f, 1.62f, .36f), q(.2f, 1.95f, .36f));
    arm(q(0, 1.42f, -.2f), q(-.02f, 1.12f, -.32f), q(.1f, 1.02f, -.16f));
  }
  m.X = X;
}

// A flight of steps up the local +x axis from p (foot, middle): n risers over half width hw. Solid all the way down.
void Kit::wSteps(vec3 p, float yaw, int n, float rise, float tread, float hw, Finish f, bool nose) {
  vec3 d = yawDir(yaw);
  MB m = mb();
  m.X = mAt(p, yaw);
  for (int i = 0; i < n; i++) {
    float x = i * tread, y = (i + 1) * rise;
    m.st = f;
    m.bbox({x, 0, -hw}, {x + tread, y, hw}, 6);
    if (nose) {
      m.st = S(f.col * .72f, M_STONE, .8f, 0, 1);
      m.bbox({x - .015f, y - .045f, -hw}, {x + .02f, y + .003f, hw}, 6);
    }
    solid(SOL_BOX, p + d * (x + tread * .5f), {tread * .5f, 0, hw}, yaw, 0, p.y + y, p.y + y, SF_CONCRETE);
  }
}

// Sloped cheek block beside a flight, ground as a hubba; from the foot a (top height ya) to the head b (yb).
void Kit::wHubba(vec3 a, vec3 b, float hw, float lift, Finish f, const char *nm) {
  vec3 d = flat(b - a);
  float L = len(d);
  d = d / L;
  vec3 s{-d.z, 0, d.x};
  MB m = mb();
  m.st = f;
  vec3 A = a + vec3{0, lift, 0}, B = b + vec3{0, lift, 0}, a0{a.x, 0, a.z}, b0{b.x, 0, b.z};
  for (float q : {-1.f, 1.f}) {
    vec3 o = s * (q * hw);
    if (q > 0)
      m.quad(a0 + o, b0 + o, B + o, A + o);
    else
      m.quad(b0 + o, a0 + o, A + o, B + o);
  }
  vec3 o = s * hw;
  m.quad(a0 - o, a0 + o, A + o, A - o);
  m.quad(b0 + o, b0 - o, B - o, B + o);
  m.st = S(f.col * 1.08f, M_STONE, .5f, 0, 1);
  m.quad(A + s * (hw + .04f) + vec3{0, .02f, 0}, B + s * (hw + .04f) + vec3{0, .02f, 0}, B - s * (hw + .04f) + vec3{0, .02f, 0},
         A - s * (hw + .04f) + vec3{0, .02f, 0});
  solid(SOL_WEDGE, (a + b) * .5f, {L * .5f, 0, hw}, atan2f(d.z, d.x), 0, A.y, B.y, SF_CONCRETE, true);
  for (float q : {-1.f, 1.f}) rail({B + s * (q * hw) + vec3{0, .02f, 0}, A + s * (q * hw) + vec3{0, .02f, 0}}, SF_CONCRETE, nm);
}

// A drivable slope of concrete or timber from a to b (middle of the low and the high end), with its underside closed.
void Kit::wSlope(vec3 a, vec3 b, float hw, Finish top, Finish side, int surf, bool nr, float thick) {
  bool up = b.y >= a.y;
  if (!up) std::swap(a, b);
  vec3 d = flat(b - a);
  float L = len(d), yaw = atan2f(d.z, d.x);
  d = d / L;
  vec3 s = vec3{-d.z, 0, d.x} * hw;
  auto lo = [&](vec3 p) { return vec3{p.x, thick < 0 ? 0 : p.y - thick, p.z}; };
  MB m = mb();
  m.st = top;
  m.quad(a + s, b + s, b - s, a - s);
  m.st = side;
  m.quad(lo(a) + s, lo(b) + s, b + s, a + s);
  m.quad(lo(b) - s, lo(a) - s, a - s, b - s);
  m.quad(lo(b) + s, lo(b) - s, b - s, b + s);
  if (thick >= 0) m.quad(lo(a) - s, lo(b) - s, lo(b) + s, lo(a) + s);
  if (nr) solid(SOL_WEDGE, (a + b) * .5f, {L * .5f, 0, hw}, yaw, thick < 0 ? 0 : a.y - thick, a.y, b.y, surf);
}

void Kit::wBeam(MB &m, vec3 a, vec3 b, float w, float h) {
  mat4 X = m.X;
  m.X = X * mTrans((a + b) * .5f) * mQuat(qbasis(norm(b - a), fabsf(norm(b - a).y) > .95f ? vec3{1, 0, 0} : vec3{0, 1, 0}));
  m.box({0, 0, 0}, {len(b - a) * .5f, h, w}, 3);
  m.X = X;
}

void Kit::wFlag(vec3 p, float h, int seed) {
  MB m = mb();
  m.st = S(0xd8dade, M_METAL, .3f, 0, .8f);
  m.cyl(p, p + vec3{0, h, 0}, .09f, .05f, 8, false);
  m.st = S(0xd8b040, M_METAL, .3f, 0, .9f);
  m.ball(p + vec3{0, h + .12f, 0}, {.14f, .14f, .14f}, 8, 6);
  float t = seed * 1.7f;
  const int N = 8;
  vec3 d = norm(vec3{1, 0, .35f});
  float W = h * .28f, H = W * .56f;
  auto q = [&](float u, float v) {
    return p + vec3{0, h - .1f - H * (1 - v) - u * u * W * .10f, 0} + d * (u * W) + vec3{-d.z, 0, d.x} * (sinf(u * 7 + t) * .16f * W * .4f * u);
  };
  vec4 r = tFlag;
  m.st = S(0xffffff, M_SIGN, .8f, 0, 0);
  for (int i = 0; i < N; i++) {
    float u0 = (float)i / N, u1 = (i + 1.f) / N;
    m.quadUV(q(u0, 0), q(u1, 0), q(u1, 1), q(u0, 1), {lerp(r.x, r.z, u0), r.y, lerp(r.x, r.z, u1), r.w});
  }
}

// ---- streets around our blocks ----------------------------------------------
// Lamps and clutter along the kerbs (posts() sets the signals). trees: every other lamp gap gets one.
void Kit::wKerb(const Block &b, bool trees) {
  Rng r(b.id * 5 + 1);
  for (auto &p : b.pad) {
    if (fabsf(polyArea(p)) < 120) continue;
    for (auto &w : wWalls(p)) {
      if (w.w < 16 || (b.special == BK_BRYANT && fabsf(w.o.z - 456) < .1f)) continue;
      float yaw = atan2f(w.n.z, w.n.x);
      int n = std::max(1, (int)(w.w / 24));
      for (int i = 0; i < n; i++) {
        float s = (i + .5f) * w.w / n;
        auto at = [&](float q, float in) { return wPt(w, s + q, 0, -in); };
        prop(PR_LAMP, at(0, .55f), yaw);
        int k = r.i(12);
        if (trees && k & 1) prop(PR_TREE_A + r.i(3), at(8, 1.3f), r.r(0, 6));
        if (k == 0) prop(PR_HYDRANT, at(-7, .6f), 0);
        if (k == 2) prop(PR_MAILBOX, at(5, .8f), yaw);
        if (k == 4) {
          prop(PR_NEWSBOX, at(-4, .6f), yaw + PI);
          prop(PR_NEWSBOX, at(-4.6f, .6f), yaw + PI);
        }
        if (k == 6) prop(PR_PHONE, at(6.5f, .8f), yaw + PI);
        if (k == 8) prop(PR_BIKERACK, at(-6, 1.1f), yaw);
        if (k == 10) prop(PR_GARBAGE, at(4.5f, .9f), r.r(0, 6));
      }
    }
  }
  for (int c = 0; c < 4; c++) {
    float sx = c & 1 ? -1.f : 1.f, sz = c & 2 ? -1.f : 1.f;
    vec2 q{(c & 1 ? b.x1 : b.x0) + sx * .8f, (c & 2 ? b.z1 : b.z0) + sz * .8f};
    bool in = false;
    for (auto &p : b.pad) in |= wHas(p, q);
    if (!in) continue;
    prop(PR_TRASH, {q.x + sx * 1.6f, CURB, q.y + sz * .2f}, 0);
  }
}

void Kit::wStreet(const Block &b, bool nr, bool trees) {
  roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
  walks(b, nr);
  if (nr) wKerb(b, trees);
}
