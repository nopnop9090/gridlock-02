// GRIDLOCK '02 - walls and ground floors of the wider city

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "world/solids.h"
#include "world/kit.h"

// ---- building it: walls, ground floors, roofs. farView keeps the outline, colours and signs and drops the rest ----
void Kit::hold(const MB &m, vec3 lo, vec3 hi, int surf, bool thin) {
  if (farView) return;
  vec3 c = xform(m.X, (lo + hi) * .5f), r = alongOf(m);
  float y = m.X.m[13];
  solid(SOL_BOX, c, {(hi.x - lo.x) * .5f, 0, (hi.z - lo.z) * .5f}, atan2f(r.z, r.x), y + lo.y, y + hi.y, y + hi.y, surf, thin);
}  // a solid box given in wall space

// The upper floors: one quad whose shader draws the windows, scaled so that a whole number of bays fits.
void Kit::windows(MB &m, const Lot &l, float W, float x0, float x1, float y0, float y1, float z) {
  float bay = l.mat == M_CURTAIN ? 1.6f : 3.2f, k = std::max(1.f, roundf(W / bay)) * bay / W, u = l.seed * 64.f, v = 2 * l.F - l.G;
  m.st = S(l.wall, l.mat, .9f, 0, l.style / 8.f);
  m.quadUV({x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z}, {u + x0 * k, y0 + v, u + x1 * k, y1 + v});
}

// ---- ground floor modules, each x0..x0+w wide and G high --------------------
void Kit::shopLite(MB &m, float x0, float w, float G, int k, unsigned trim, int seed) {
  const Fascia &s = fascias()[k];
  Rng r(seed);
  const float gt = 2.85f, sg = 3.0f, sh = .84f, st = sg + sh + .06f;
  static const char *kinds = "dprbygsvefchxojlntqm";
  static const uint8_t neon[] = {0, 2, 8, 8, 8, 0, 11, 4, 6, 22, 11, 16, 0, 8, 17, 7, 12, 8, 11, 8},
                       room[] = {0,  2, 8, 8,  2, 2,  11, 4,  3, 10, 11,
                                 10, 0, 9, 13, 7, 12, 13, 11, 10};  // per trade: the neon word, and the interior M_SHOPWIN draws (0 4 10 11 shelves, 2 8
                                                                    // food, 3 screens, 7 washers, 9 13 desks, 12 barber)
  const int tr = (int)(strchr(kinds, s.trade) - kinds);
  float sw = std::min(w - .5f, sh * 8), u0 = (float)r.i(4),
        u = (room[tr] + 14 * (s.trade == 'b'                      ? 3
                              : strchr("rpyg", s.trade) && u0 > 2 ? s.trade == 'r'
                                                                  : u0)) *
                25.2f +
            r.r(2.7f, 12);  // the same trade comes in four kinds: a bar has bottles, a restaurant tables or a kitchen
  if (farView) {
    m.st = S(0xffffff, M_SHOPWIN, .1f);
    m.quadUV({x0 + .3f, 0, -.04f}, {x0 + w - .3f, 0, -.04f}, {x0 + w - .3f, sg, -.04f}, {x0 + .3f, sg, -.04f}, {u, 0, u + w - .6f, sg});
    m.st = S({.8f, .8f, .8f}, M_SIGN, .5f, .05f, 1);
    m.quadUV({x0 + .1f, sg, .1f}, {x0 + w - .1f, sg, .1f}, {x0 + w - .1f, st, .1f}, {x0 + .1f, st, .1f}, tFascia[k]);
    return;
  }
  const float a = x0 + .28f, b = x0 + w - .28f, bh = s.trade == 'q' || s.trade == 'y' ? .25f : r.chance(.5f) ? .5f : .7f, dw = 1.1f;
  bool shut = strchr("fjlmo", s.trade) && r.chance(.3f);
  float dx = r.chance(.6f) ? (r.chance(.5f) ? a + .1f : b - dw - .1f) : (a + b - dw) * .5f;
  Finish pil = S(trim, M_STONE, .8f, 0, .5f), dark = S(0x1c1f20, M_PLAIN, .5f),
         met = S(s.look == 1 || s.trade == 'q' ? 0x8a7444 : 0xa8acae, M_METAL, .35f, 0, .8f);
  m.st = pil;
  for (float q : {x0, b}) m.bbox({q, 0, -.3f}, {q + .28f, sg, .08f}, 16 | 4 | 8);
  m.st = S(rgb(s.bg) * .82f, M_PLAIN, .55f);
  m.bbox({x0 + .05f, sg, -.3f}, {x0 + w - .05f, st, .15f}, 16);
  m.st = pil;
  flatWall(m, x0, x0 + w, st, G);
  float c = x0 + w * .5f;
  m.st = S({.82f, .82f, .82f}, M_SIGN, .5f, .05f, 1);
  m.quadUV({c - sw * .5f, sg + .03f, .156f}, {c + sw * .5f, sg + .03f, .156f}, {c + sw * .5f, sg + .03f + sw / 8, .156f},
           {c - sw * .5f, sg + .03f + sw / 8, .156f}, tFascia[k]);
  if (shut) {
    rollGate(m, a, 0, b - a, gt - .3f, tGate, r.chance(.7f) ? r.i(8) : -1);
    return;
  }
  m.st = S(0xffffff, M_SHOPWIN, .1f);
  auto pane = [&](float p, float q, float y0, float z) { m.quadUV({p, y0, z}, {q, y0, z}, {q, gt, z}, {p, gt, z}, {u + p - a, y0, u + q - a, gt}); };
  if (dx - a > .2f) pane(a, dx, bh, -.12f);
  if (b - dx - dw > .2f) pane(dx + dw, b, bh, -.12f);
  pane(dx + .1f, dx + dw - .1f, .15f, -.75f);
  m.st = S(rgb(s.trim) * .8f, M_PLAIN, .5f);
  m.bbox({a, 0, -.2f}, {dx, bh, -.02f}, 16 | 4);
  m.bbox({dx + dw, 0, -.2f}, {b, bh, -.02f}, 16 | 4);
  m.st = dark;
  m.bbox({a, gt, -.2f}, {b, sg, .02f}, 16 | 8 | 3);
  m.quad({dx, .012f, -.02f}, {dx + dw, .012f, -.02f}, {dx + dw, .012f, -.8f}, {dx, .012f, -.8f});
  m.st = pil;
  m.quad({dx, 0, -.02f}, {dx, 0, -.75f}, {dx, gt, -.75f}, {dx, gt, -.02f});
  m.quad({dx + dw, 0, -.75f}, {dx + dw, 0, -.02f}, {dx + dw, gt, -.02f}, {dx + dw, gt, -.75f});
  m.quad({dx, gt, -.78f}, {dx + dw, gt, -.78f}, {dx + dw, gt, -.02f}, {dx, gt, -.02f});
  m.st = met;
  for (float q : {dx + .06f, dx + dw - .06f}) m.bbox({q - .05f, 0, -.78f}, {q + .05f, gt, -.70f}, 16 | 12);
  m.bbox({dx, 2.2f, -.78f}, {dx + dw, 2.27f, -.70f}, 19);
  m.bbox({dx + dw - .26f, .95f, -.70f}, {dx + dw - .22f, 1.35f, -.65f}, 16);
  auto bars = [&](float p, float q) {
    if (q - p < .3f) return;
    int n = std::max(1, (int)roundf((q - p) / 1.9f));
    for (int i = 0; i <= n; i++) {
      float t = lerp(p, q, (float)i / n);
      m.bbox({t - .03f, bh, -.13f}, {t + .03f, gt, -.04f}, 28);
    }
    m.bbox({p, bh, -.13f}, {q, bh + .05f, -.02f}, 23);
  };
  bars(a, dx);
  bars(dx + dw, b);
  for (int i = r.i(3); i < 4; i++) {
    float q = r.r(a + .1f, b - .7f);
    if (q > dx - .62f && q < dx + dw) continue;
    decal(m, {q, r.r(bh + .1f, 1.7f), -.112f}, {.52f, 0, 0}, {0, .72f, 0}, tPosters[r.i(12)]);
  }
  if (strchr("rbyp", s.trade)) decal(m, {dx > c ? dx - .6f : dx + dw + .1f, 1.1f, -.10f}, {.5f, 0, 0}, {0, .42f, 0}, tMenuBoard);
  if (r.chance(.45f)) {
    float q = dx > c ? a + .3f : b - 1.6f;
    decal(m, {q, 2.1f, -.105f}, {1.2f, 0, 0}, {0, .46f, 0}, tNeon[s.trade == 'n' && strstr(s.name, "NAIL") ? 18 : neon[tr]], .30f);
  }
  if (strchr("dgrylnc", s.trade) && r.chance(.62f)) {  // awning, striped or plain with a scalloped edge
    bool stripe = r.chance(.4f);
    int n = stripe ? std::max(5, (int)(w / .55f)) : std::max(3, (int)(w / 1.6f));
    float d = r.r(.9f, 1.3f);
    for (int i = 0; i < n; i++) {
      float p = lerp(a, b, (float)i / n), q = lerp(a, b, (i + 1.f) / n), y = 2.42f;
      m.st = S(stripe && !(i & 1) ? rgb(0xd8d2c4) : rgb(s.trade == 'r' || s.look == 5 ? s.trim : s.bg) * .9f, M_CLOTH, .9f);
      m.quad({p, y, d}, {q, y, d}, {q, sg - .02f, .1f}, {p, sg - .02f, .1f});
      m.quad({p, y - .16f, d}, {q, y - .16f, d}, {q, y, d}, {p, y, d});
    }
    m.st = met;
    for (float q : {a + .08f, b - .08f}) m.cyl({q, 2.4f, d - .02f}, {q, 2.75f, .02f}, .013f, .013f, 4, false);
  } else
    for (float q : {.28f, .72f}) {
      float t = x0 + w * q;
      m.st = dark;
      m.bbox({t - .012f, st + .08f, 0}, {t + .012f, st + .105f, .5f}, 16);
      m.st = S(0xffd9a0, M_GLOW, .5f, .16f);
      m.box({t, st + .06f, .5f}, {.09f, .025f, .07f});
    }
  if (r.chance(.22f)) {
    m.st = S(0x5a5e60, M_METAL, .5f, 0, .4f);
    m.quad({a + .3f, .012f, .35f}, {a + 1.7f, .012f, .35f}, {a + 1.7f, .012f, 1.5f}, {a + .3f, .012f, 1.5f});
    m.bbox({a + .98f, .012f, .35f}, {a + 1.02f, .03f, 1.5f}, 20);
  }  // cellar doors in the sidewalk
}

// Plain street level: stone or brick with a few barred windows.
void Kit::groundWall(MB &m, float x0, float w, const Lot &l, int seed) {
  Rng r(seed);
  m.st = wallOf(l);
  if (farView) return;
  flatWall(m, x0, x0 + w, 0, l.G);
  bool stone = l.style >= 1 && l.style <= 5;
  m.st = S(rgb(stone ? l.trim : l.wall) * .8f, M_STONE, .8f, 0, 1);
  m.bbox({x0, 0, 0}, {x0 + w, .7f, .06f}, 16 | 4);
  int n = (int)(w / 3.2f);
  for (int i = 0; i < n; i++) {
    float c = x0 + (i + .5f) * w / n, ww = stone ? 1.7f : 1.2f, y = 1.35f, h = stone ? 2.2f : 1.75f;
    if (r.chance(.12f)) continue;
    if (r.chance(.14f)) {
      steelDoor(m, c - .5f, 0);
      continue;
    }
    m.st = S(l.trim, M_STONE, .8f, 0, 1);
    m.bbox({c - ww * .5f - .1f, y - .1f, 0}, {c + ww * .5f + .1f, y, .1f}, 16);
    m.bbox({c - ww * .5f - .12f, y + h, 0}, {c + ww * .5f + .12f, y + h + .2f, .07f}, 16);
    m.st = S(0xffffff, M_WINDOW, .1f);
    float u = r.i(60) * 3.1f + .8f;
    m.quadUV({c - ww * .5f, y, .012f}, {c + ww * .5f, y, .012f}, {c + ww * .5f, y + h, .012f}, {c - ww * .5f, y + h, .012f}, {u, .9f, u + ww, .9f + h});
    decal(m, {c - ww * .5f, y, .06f}, {ww, 0, 0}, {0, h * .55f, 0}, tRail);
  }
  if (r.chance(.4f)) {
    float q = r.r(x0 + .5f, x0 + w - .5f);
    m.st = S(0x7a2a1c, M_METAL, .5f);
    m.cyl({q, 0, .16f}, {q, .55f, .16f}, .05f, .05f, 7, false);
    for (float s : {-.1f, .1f}) m.cyl({q, .55f, .16f}, {q + s, .68f, .28f}, .045f, .055f, 8);
  }  // standpipe
}

void Kit::tenementDoor(MB &m, float x0, float w, const Lot &l, int seed) {
  m.st = wallOf(l);
  if (farView) return;
  Rng r(seed);
  float c = x0 + w * .5f, d = .52f, t = 2.5f;
  flatWall(m, x0, c - d, 0, l.G);
  flatWall(m, c + d, x0 + w, 0, l.G);
  flatWall(m, c - d, c + d, t, l.G);
  m.st = S(l.trim, M_STONE, .8f, 0, 1);
  for (float q : {c - d - .2f, c + d}) m.bbox({q, 0, -.3f}, {q + .2f, t, .1f}, 16);
  m.bbox({c - d - .28f, t, -.3f}, {c + d + .28f, t + .34f, .2f}, 16);
  m.st = S(0x9a948a, M_STONE, .8f);
  m.bbox({c - d, 0, -.3f}, {c + d, .14f, .28f}, 16 | 4);
  static const unsigned dc[] = {0x5a1c18, 0x1c3a2c, 0x2a2420, 0x1c2c4a, 0x6a4a2c};
  m.st = S(dc[r.i(5)], M_CARPAINT, .35f);
  m.bbox({c - d, .14f, -.34f}, {c + d, 2.1f, -.28f}, 16);
  m.st = S(0x9ab0b4, M_PLAIN, .06f);
  m.bbox({c - .28f, 1.05f, -.28f}, {c + .28f, 1.9f, -.272f}, 16);
  m.st = S(0xffd9a0, M_GLOW, .5f, .10f);
  m.bbox({c - d, 2.12f, -.3f}, {c + d, t, -.29f}, 16);
  m.st = S(0xb8a060, M_METAL, .3f, 0, .8f);
  m.bbox({c + d + .03f, 1.2f, .1f}, {c + d + .17f, 1.55f, .12f}, 16);
  m.ball({c + .4f, 1.05f, -.24f}, {.03f, .03f, .03f}, 6, 4);
}

// Glass lobby with a lit marble hall behind it. art: street number over the door, or -1 for a bay without one.
void Kit::lobby(MB &m, float x0, float w, const Lot &l, int art) {
  const float top = l.G - 1.0f, d = 5.5f;
  Finish pier = S(l.trim, M_STONE, .5f, 0, 1);
  if (farView) {
    m.st = S(0x6a5c48, M_PLAIN, .2f, .03f);
    flatWall(m, x0 + .4f, x0 + w - .4f, 0, top, .02f);
    return;
  }
  m.st = pier;
  for (float q : {x0, x0 + w - .45f}) m.bbox({q, 0, -.6f}, {q + .45f, top, .06f}, 16 | 12);
  m.bbox({x0, top, -.6f}, {x0 + w, l.G, .1f}, 16 | 8);
  float a = x0 + .45f, b = x0 + w - .45f, c = (a + b) * .5f;
  vec3 mar = lerp(rgb(l.trim), rgb(0xd8c8a8), .5f);
  static const unsigned core[] = {0x4a3028, 0x2c3a34, 0x6a5038, 0x3a3436, 0x7a6248, 0x26282c};
  const int look = (l.seed + (int)l.floors) % 6;
  vec3 cw = rgb(core[look]);
  auto wall = [&](vec3 A, vec3 B, vec3 c0, float e) {
    m.st = S(c0, M_STONE, .3f, e, 1);
    m.quad(A, B, B + vec3{0, top, 0}, A + vec3{0, top, 0});
  };
  wall({a, 0, -d}, {b, 0, -d}, cw, .035f);
  wall({a, 0, -d}, {a, 0, -.1f}, mar * .85f, .045f);
  wall({b, 0, -.1f}, {b, 0, -d}, mar * .85f, .045f);
  m.st = S(look % 2 ? 0x8a8078 : 0x4c443e, M_STONE, .12f, .03f, 1);
  m.quad({a, .02f, -.1f}, {b, .02f, -.1f}, {b, .02f, -d}, {a, .02f, -d});
  m.st = S(0xe0d2b4, M_PLAIN, .6f, .085f);
  m.quad({a, top, -d}, {b, top, -d}, {b, top, -.1f}, {a, top, -.1f});
  m.st = S(0xffe2b4, M_GLOW, .5f, .4f);
  if (look < 3)
    for (float z : {-1.4f, -3.6f}) m.box({c, top - .03f, z}, {(b - a) * .38f, .02f, .07f}, 8);
  else
    for (int i = 0, k = std::max(2, (int)((b - a) / 1.3f)); i < k; i++)
      for (float z : {-1.2f, -3.f, -4.7f}) m.box({lerp(a, b, (i + .5f) / k), top - .02f, z}, {.09f, .02f, .09f}, 8);
  int nl = std::max(1, (int)((b - a) / 2.1f));
  for (int i = 0; i < nl; i++) {
    float q = lerp(a, b, (i + .5f) / nl);
    m.st = S(0xb09a6c, M_METAL, .3f, .02f, .9f);
    m.bbox({q - .66f, 0, -d}, {q + .66f, 2.42f, -d + .05f}, 16 | 4);
    m.st = S(0x8c9092, M_METAL, .25f, .035f, .9f);
    m.bbox({q - .55f, 0, -d + .05f}, {q - .01f, 2.3f, -d + .07f}, 16 | 4);
    m.bbox({q + .01f, 0, -d + .05f}, {q + .55f, 2.3f, -d + .07f}, 16 | 4);
    m.st = S(i % 2 ? 0xff5030 : 0xffd080, M_GLOW, .4f, .12f);
    m.box({q, 2.62f, -d + .03f}, {.13f, .035f, .02f}, 16);
  }
  if (top > 3.6f) {
    m.st = S(0xb09a6c, M_METAL, .35f, .02f, .9f);
    m.bbox({a, 2.95f, -d}, {b, 3.0f, -d + .04f}, 16 | 3);
    static const unsigned art_[] = {0xb0442c, 0x2a5a7a, 0xc8a03c, 0x3a6a4a};
    m.st = S(art_[l.seed % 4], M_PLAIN, .8f, .05f);
    m.quad({a + .03f, 1.2f, -d + 1.1f}, {a + .03f, 1.2f, -1.5f}, {a + .03f, 2.7f, -1.5f}, {a + .03f, 2.7f, -d + 1.1f});
    m.st = S(art_[(l.seed + 1) % 4], M_PLAIN, .8f, .05f);
    m.quad({a + .04f, 1.5f, -d + 1.9f}, {a + .04f, 1.4f, -2.2f}, {a + .04f, 2.4f, -2.6f}, {a + .04f, 2.5f, -d + 1.4f});
  }
  if (art >= 0 && w > 4.5f) {
    float e = std::min(b - .2f, c + 3.4f);
    m.st = S(cw * 1.3f, M_STONE, .25f, .03f, 1);
    m.bbox({c + 1.2f, 0, -3.5f}, {e, 1.08f, -2.8f}, 4);
    m.st = S(0xb09a6c, M_METAL, .3f, .02f, .9f);
    m.bbox({c + 1.15f, 1.08f, -3.55f}, {e + .05f, 1.13f, -2.75f});
    m.st = S(0x18243a, M_CLOTH, .9f, .015f);
    m.box({(c + 1.2f + e) * .5f, 1.28f, -3.95f}, {.23f, .30f, .13f}, 4);
    m.st = S(0x9a6a4c, M_SKIN, .7f, .02f);
    m.ball({(c + 1.2f + e) * .5f, 1.74f, -3.95f}, {.10f, .13f, .11f}, 10, 7);
  }
  if (w > 4.5f) {
    Rng pr(l.seed);
    float q = art >= 0 ? a + .75f : lerp(a, b, .3f + .4f * pr.f());
    m.st = S(0x6a6258, M_STONE, .6f, .03f, 1);
    m.cyl({q, 0, -1.1f}, {q, .55f, -1.1f}, .2f, .27f, 10);
    foliage(m, {q, 1.15f, -1.1f}, {.38f, .65f, .38f}, 34, pr, .14f);
  }
  MB pane(&glass);
  pane.X = m.X;
  pane.st = S(0x7c8c90, M_PANE, .06f);
  pane.quad({a, 0, -.12f}, {b, 0, -.12f}, {b, top, -.12f}, {a, top, -.12f});
  m.st = S(l.mat == M_CURTAIN && l.style == 3 ? 0x202226 : 0x8a8e90, M_METAL, .35f, 0, .8f);
  int n = std::max(1, (int)roundf((b - a) / 1.7f));
  for (int i = 1; i < n; i++) {
    float q = lerp(a, b, (float)i / n);
    m.bbox({q - .035f, 0, -.18f}, {q + .035f, top, -.06f}, 16 | 12);
  }
  m.bbox({a, 2.6f, -.17f}, {b, 2.68f, -.07f}, 19);
  if (art >= 0) {
    m.st = S(0x9a8248, M_METAL, .3f, 0, .9f);
    m.cyl({c, 0, -.2f}, {c, .06f, -.2f}, 1.05f, 1.05f, 16);
    m.cyl({c, 2.35f, -.2f}, {c, 2.6f, -.2f}, 1.05f, 1.05f, 16);
    for (int i = 0; i < 4; i++) {
      float q = PI / 4 + i * PI / 2;
      vec3 v{cosf(q) * 1.0f, 0, sinf(q) * 1.0f};
      m.bbox({c + v.x - .03f, .06f, -.2f + v.z - .03f}, {c + v.x + .03f, 2.35f, -.2f + v.z + .03f}, 12);
    }
    for (float q : {.4f, 1.97f})
      pane.quad({c - cosf(q) * .95f, .06f, -.2f - sinf(q) * .95f}, {c + cosf(q) * .95f, .06f, -.2f + sinf(q) * .95f},
                {c + cosf(q) * .95f, 2.35f, -.2f + sinf(q) * .95f}, {c - cosf(q) * .95f, 2.35f, -.2f - sinf(q) * .95f});
    hold(m, {c - .8f, 0, 0}, {c + .8f, 2.6f, .75f}, SF_METAL);
    m.st = S(0x4a4c4c, M_METAL, .4f, 0, .6f);
    m.bbox({c - 2, top - .5f, 0}, {c + 2, top - .28f, 1.7f}, 16);
    decal(m, {c - 1.0f, top + .3f, .115f}, {2.0f, 0, 0}, {0, .41f, 0}, tNumber[art % 6], .03f);
    m.st = S(0xffe8c0, M_GLOW, .5f, .35f);
    m.box({c, top - .51f, .9f}, {1.4f, .01f, .2f}, 8);
  }
}

// Apartment house door with its canopy out to the kerb.
void Kit::canopyDoor(MB &m, float x0, float w, const Lot &l, int seed, float walk) {
  Rng r(seed);
  static const unsigned cc[] = {0x1c4a34, 0x14284a, 0x6a1420, 0x24262a, 0x7a6a3a};
  unsigned col = cc[r.i(5)];
  float c = x0 + w * .5f, L = walk - .9f, hw = 1.15f, y = 2.75f;
  if (farView) {
    m.st = S(col, M_CLOTH, .9f);
    m.quad({c - hw, y + .4f, L}, {c + hw, y + .4f, L}, {c + hw, y + .4f, 0}, {c - hw, y + .4f, 0});
    return;
  }
  lobby(m, x0, w, l, -1);
  m.st = S(col, M_CLOTH, .9f);
  const int N = 6;
  for (int i = 0; i < N; i++) {
    float a = PI * i / N, b = PI * (i + 1) / N;
    auto p = [&](float q, float z) { return vec3{c - cosf(q) * hw, y + sinf(q) * .62f, z}; };
    m.quad(p(a, L), p(b, L), p(b, 0), p(a, 0));
    uint32_t t = m.vert({c, y, L}, {0, 0, 1}, {0, 0});
    m.vert(p(a, L), {0, 0, 1}, {0, 0});
    m.vert(p(b, L), {0, 0, 1}, {0, 0});
    m.tri(t, t + 1, t + 2);
  }
  for (float s : {-hw, hw}) m.quad({c + s, y - .25f, 0}, {c + s, y - .25f, L}, {c + s, y, L}, {c + s, y, 0});
  decal(m, {c - .62f, y + .06f, L + .01f}, {1.24f, 0, 0}, {0, .25f, 0}, tNumber[r.i(6)], .02f);
  m.st = S(0xb09858, M_METAL, .3f, 0, .9f);
  for (float s : {-hw + .05f, hw - .05f}) {
    m.cyl({c + s, 0, L - .08f}, {c + s, y, L - .08f}, .03f, .03f, 8, false);
    hold(m, {c + s - .04f, 0, L - .12f}, {c + s + .04f, y, L - .04f}, SF_METAL);
  }
  m.st = S(0x5a1a20, M_CLOTH, .95f);
  m.quad({c - .8f, .015f, L}, {c + .8f, .015f, L}, {c + .8f, .015f, 0}, {c - .8f, .015f, 0});
  for (float s : {-1.55f, 1.55f}) {
    m.st = S(0x8a7a68, M_STONE, .8f, 0, 1);
    m.bbox({c + s - .3f, 0, .15f}, {c + s + .3f, .6f, .75f}, 16 | 4);
    foliage(m, {c + s, .95f, .45f}, {.28f, .42f, .28f}, 26, r, .13f);
    hold(m, {c + s - .3f, 0, .15f}, {c + s + .3f, .6f, .75f}, SF_CONCRETE);
  }
}

void Kit::flagpole(MB &m, float x, float y, int k) {
  m.st = S(0xb8a060, M_METAL, .3f, 0, .8f);
  vec3 a{x, y, .1f}, b{x, y + 1.6f, 1.9f};
  m.cyl(a, b, .03f, .02f, 6, false);
  static const unsigned f[] = {0xb3141b, 0x1f3f9a, 0xf4f0e4};
  m.st = S(f[k % 3], M_CLOTH, .9f);
  patch(m, 4, 2, [&](float u, float v) {
    vec3 p = lerp(a, b, .35f + .62f * v);
    return p + vec3{.05f * sinf(u * 5 + v * 2), -u * 1.35f, .03f * sinf(u * 6)};
  });
}

void Kit::hotelDoor(MB &m, float x0, float w, const Lot &l, int k) {
  lobby(m, x0, w, l, farView ? -1 : k);
  const Inn &h = inns()[k];
  float c = x0 + w * .5f, hw = std::min(w * .42f, 3.3f), y = l.G - 1.45f, d = 2.9f;
  m.st = S(rgb(h.bg) * .8f, M_METAL, .4f, 0, .4f);
  m.bbox({c - hw, y, .05f}, {c + hw, y + .95f, d}, 16);
  float sh = std::min(.84f, hw * .24f);
  decal(m, {c - hw + .1f, y + .06f, d + .01f}, {hw * 2 - .2f, 0, 0}, {0, sh, 0}, tInn[k], .16f);
  float bw = .95f, bh = 5.0f, bx = x0 + .7f;
  if (farView) {
    decal(m, {bx, l.G + 1.2f, .3f + bw}, {0, 0, -bw}, {0, bh, 0}, tInnUp[k], .2f);
    return;
  }
  for (float s : {-1.f, 1.f})
    decal(m, {c + s * (hw + .01f), y + .28f, s < 0 ? .15f : d - .1f}, {0, 0, (s < 0 ? 1 : -1) * (d - .25f)}, {0, .36f, 0}, tInn[k], .16f);
  m.st = S(0xffe8b0, M_GLOW, .5f, .5f);
  for (int i = 0; i < 5; i++)
    for (int j = 0; j < 3; j++) m.box({c + hw * (-.8f + .4f * i), y - .01f, .6f + j * .85f}, {.09f, .015f, .09f}, 8);
  m.st = S(0xc8a850, M_METAL, .25f, 0, .9f);
  for (float yy : {y - .02f, y + .93f}) m.bbox({c - hw - .02f, yy, .05f}, {c + hw + .02f, yy + .05f, d + .02f}, 16);
  for (float s : {-.6f, .6f}) flagpole(m, c + s * hw, l.G + .3f, s > 0 ? 1 : 0);
  bladeSign(m, bx, l.G + 1.2f, bw, bh, tInnUp[k], inns()[k].bg);
  m.st = S(0x7a1a20, M_CLOTH, .95f);
  m.quad({c - 1.1f, .015f, 3.6f}, {c + 1.1f, .015f, 3.6f}, {c + 1.1f, .015f, .1f}, {c - 1.1f, .015f, .1f});
}

// Loading platform on the sidewalk: a chest-high ledge with a steel lip.
void Kit::dock(MB &m, float x0, float w, const Lot &l, int seed) {
  m.st = wallOf(l);
  if (farView) return;
  Rng r(seed);
  const float h = .82f, d = 1.35f;
  flatWall(m, x0, x0 + w, 0, l.G);
  int n = w > 6.4f ? 2 : 1;
  float gw = std::min(3.f, (w - 1.6f) / n - .3f), a = x0 + .3f, b = x0 + w - 1.3f;
  for (int i = 0; i < n; i++) rollGate(m, a + .2f + i * (gw + .3f), h, gw, 2.7f, r.chance(.5f) ? tGate : tDock, r.chance(.5f) ? r.i(8) : -1);
  decal(m, {a + .1f, 3.98f, .06f}, {3.5f, 0, 0}, {0, .6f, 0}, tFreight);
  m.st = S(0x8c867c, M_STONE, .9f, 0, .5f);
  m.bbox({a, 0, 0}, {b, h - .06f, d}, 16 | 4);
  m.st = S(0x6a6e70, M_METAL, .4f, 0, .7f);
  m.bbox({a - .02f, h - .1f, 0}, {b + .02f, h, d + .02f}, 16);
  m.st = S(0x17181a, M_PLAIN, .9f);
  for (int i = 0; i <= n * 2; i++) {
    float q = lerp(a + .3f, b - .3f, i / (n * 2.f));
    m.bbox({q - .12f, .25f, d}, {q + .12f, .7f, d + .09f}, 16);
  }
  hold(m, {a, 0, 0}, {b, h, d}, SF_CONCRETE);
  edgeRail(m, {a, h, d}, {b, h, d}, SF_METAL, "Loading Dock");
  for (int i = 0; i < 4; i++) {
    float y = h * (4 - i) / 5, q = b + i * .24f;
    m.st = S(0x8c867c, M_STONE, .9f, 0, .5f);
    m.bbox({q, 0, 0}, {q + .24f, y, d}, 16 | 4);
    hold(m, {q, 0, 0}, {q + .24f, y, d}, SF_CONCRETE);
  }
  if (r.chance(.6f)) {
    m.st = S(0x8a6238, M_WOOD, .8f);
    for (int i = 0; i < 1 + r.i(3); i++) m.box({b - .8f, h + .07f + i * .14f, .6f}, {.5f, .06f, .45f});
    for (int i = 0; i < 1 + r.i(3); i++) {
      m.st = S(rgb(0xa88458) * r.r(.8f, 1.1f), M_PLAIN, .9f);
      m.box({a + .4f + i * .6f, h + .2f, .4f}, {.25f, .2f, .2f}, 4);
    }
  }
}

void Kit::gates(MB &m, float x0, float w, const Lot &l, int seed, bool sign) {
  m.st = wallOf(l);
  if (farView) return;
  Rng r(seed);
  flatWall(m, x0, x0 + w, 0, l.G);
  float gw = std::min(w - 1.4f, 4.2f), a = x0 + (w - gw) * .4f, gh = 3.5f;
  if (r.chance(.7f))
    rollGate(m, a, 0, gw, gh, tGate, r.chance(.7f) ? r.i(8) : -1);
  else {
    m.st = S(0x0c0d0e, M_PLAIN, .9f);
    m.quad({a, .02f, -5}, {a + gw, .02f, -5}, {a + gw, gh, -5}, {a, gh, -5});
    decal(m, {a, gh - .9f, .05f}, {gw, 0, 0}, {0, .9f, 0}, tGate);
    m.st = S(0x6a6e70, M_METAL, .5f);
    m.bbox({a - .1f, gh, 0}, {a + gw + .1f, gh + .35f, .35f}, 16);
    m.st = S(0x2a2c2e, M_STONE, .9f, 0, .5f);
    flatWall(m, a, a + gw, 0, gh - .9f, .004f);
  }
  m.st = S(0xe0b020, M_PLAIN, .6f);
  for (float q : {a - .3f, a + gw + .3f}) {
    m.cyl({q, 0, .4f}, {q, 1.0f, .4f}, .09f, .09f, 9);
    hold(m, {q - .09f, 0, .31f}, {q + .09f, 1, .49f}, SF_METAL);
  }
  if (sign && w > 5) decal(m, {x0 + .3f, l.G - .85f, .08f}, {w - .6f, 0, 0}, {0, (w - .6f) / 8.9f, 0}, tAutoBody);
  if (a + gw + 1.4f < x0 + w) steelDoor(m, a + gw + .35f, 0);
}

void Kit::garageDoor(MB &m, float x0, float w, const Lot &l) {
  m.st = wallOf(l);
  float a = x0 + .8f, b = x0 + w - .8f, h = 3.1f;
  if (!farView) {
    flatWall(m, x0, a, 0, l.G);
    flatWall(m, b, x0 + w, 0, l.G);
    flatWall(m, a, b, h, l.G);
    if (bayOpen) {
      m.st = S(0x4a4844, M_STONE, .9f, .02f, .5f);
      const float D = BAY_D, H = BAY_H;
      m.quad({a, 0, 0}, {a, 0, -D}, {a, H, -D}, {a, H, 0});
      m.quad({b, 0, -D}, {b, 0, 0}, {b, H, 0}, {b, H, -D});
      m.quad({a, H, -D}, {b, H, -D}, {b, H, 0}, {a, H, 0});
      m.quad({b, h, -.02f}, {a, h, -.02f}, {a, H, -.02f}, {b, H, -.02f});
      m.quad({a, 0, -D}, {b, 0, -D}, {b, H, -D}, {a, H, -D});
      m.quad({a, .01f, 0}, {b, .01f, 0}, {b, BAY_UP, -D}, {a, BAY_UP, -D});
      m.st = S(0x8a2a20, M_METAL, .5f);
      m.bbox({(a + b) * .5f - .5f, BAY_UP, -D}, {(a + b) * .5f + .5f, BAY_UP + 2.1f, -D + .05f}, 16);
      m.st = S(0xffe8b0, M_GLOW, .5f, .35f);
      for (float z : {-1.5f, -4.5f, -7.5f}) m.box({(a + b) * .5f, H - .04f, z}, {.8f, .03f, .08f});
    } else {
      m.st = S(0x5a6064, M_METAL, .55f, 0, .3f);
      flatWall(m, a, b, 0, h, -.2f);
      for (float y = .14f; y < h; y += .28f) m.bbox({a, y, -.2f}, {b, y + .06f, -.14f}, 19);
      m.st = S(0x4a4844, M_STONE, .9f, 0, .5f);
      m.quad({a, 0, 0}, {a, 0, -.2f}, {a, h, -.2f}, {a, h, 0});
      m.quad({b, 0, -.2f}, {b, 0, 0}, {b, h, 0}, {b, h, -.2f});
      m.quad({a, h, -.2f}, {b, h, -.2f}, {b, h, 0}, {a, h, 0});
    }
    m.st = S(0xe0b020, M_PLAIN, .6f);
    for (float q : {a + .15f, b - .15f}) {
      m.cyl({q, 0, .2f}, {q, 1.05f, .2f}, .1f, .1f, 9);
      hold(m, {q - .1f, 0, .1f}, {q + .1f, 1.05f, .3f}, SF_METAL);
    }
    m.st = S(0xe0b020, M_PLAIN, .6f);
    m.bbox({a, h, 0}, {b, h + .22f, .12f}, 16);
    m.st = S(0x17181a, M_PLAIN, .6f);
    for (int i = 0; i < 6; i++) {
      float e = lerp(a, b, i / 6.f);
      m.quad({e, h, .124f}, {e + .4f, h, .124f}, {e + .6f, h + .22f, .124f}, {e + .2f, h + .22f, .124f});
    }
    m.st = S(0x24282a, M_METAL, .5f);
    m.bbox({x0 + .02f, 1.0f, 0}, {x0 + .74f, 1.42f, .05f}, 16);
    decal(m, {x0 + .03f, 1.01f, .055f}, {.70f, 0, 0}, {0, .40f, 0}, tRates);
  } else {
    m.st = S(0x101112, M_PLAIN, .9f);
    flatWall(m, a, b, 0, h, .02f);
  }
  const bool red = l.seed & 1;
  const vec4 up = red ? tGarage : tPark;
  float bw = red ? .95f : 1.2f;
  if (farView)
    decal(m, {x0 + .5f, l.G + .4f, .3f + bw}, {0, 0, -bw}, {0, 4.8f, 0}, up, .2f);
  else
    bladeSign(m, x0 + .5f, l.G + .4f, bw, 4.8f, up, 0x24282a);
}

void Kit::theatre(MB &m, float x0, float w, const Lot &l, int k) {
  const Show &s = shows()[k];
  float c = x0 + w * .5f, hw = std::min(w * .36f, 5.2f), y = 3.6f, d = 3.3f, sh = std::min(2.6f, hw * .56f);
  if (!farView) {
    m.st = wallOf(l);
    flatWall(m, x0, c - hw, 0, l.G);
    flatWall(m, c + hw, x0 + w, 0, l.G);
    flatWall(m, c - hw, c + hw, 2.9f, l.G);
    int n = (int)(hw * 2 / 1.25f);
    m.st = S(0xffe0a8, M_PLAIN, .5f, .30f);
    m.quad({c - hw, 0, -.5f}, {c + hw, 0, -.5f}, {c + hw, 2.9f, -.5f}, {c - hw, 2.9f, -.5f});
    for (int i = 0; i < n; i++) {
      float a = lerp(c - hw, c + hw, (float)i / n), b = lerp(c - hw, c + hw, (i + 1.f) / n);
      m.st = S(0x9a7a34, M_METAL, .3f, .03f, .9f);
      for (float q : {a, b - .07f}) m.bbox({q, 0, -.45f}, {q + .07f, 2.9f, -.35f}, 28);
      m.bbox({a, 2.25f, -.45f}, {b, 2.4f, -.35f}, 19);
      m.bbox({a, 0, -.45f}, {b, .3f, -.36f}, 23);
      m.bbox({(a + b) * .5f - .02f, .95f, -.35f}, {(a + b) * .5f + .02f, 1.35f, -.29f}, 16);
    }
    for (float q : {-1.f, 1.f})
      for (int i = 0; i < 2; i++) {
        float e = c + q * (hw + .5f + i * 1.25f) - (q < 0 ? .95f : 0);
        if (e < x0 || e + .95f > x0 + w) continue;
        m.st = S(0x9a7a34, M_METAL, .3f, 0, .9f);
        m.bbox({e - .06f, 1.0f, 0}, {e + 1.01f, 2.55f, .07f}, 16);
        decal(m, {e, 1.06f, .075f}, {.95f, 0, 0}, {0, 1.42f, 0}, tHouse[(k + i * 3 + (q > 0)) % 8], .10f);
      }
    m.st = S(l.trim, M_STONE, .7f, 0, 1);
    for (float q : {c - hw - .45f, c + hw + .05f}) m.bbox({q, 0, 0}, {q + .4f, l.G, .16f}, 16 | 4);
    if (w > 17)
      for (float q : {x0 + .1f, x0 + w - .7f}) {
        m.bbox({q, 0, 0}, {q + .6f, l.H - .5f, .28f}, 16 | 4);
        m.bbox({q - .1f, l.H - .5f, 0}, {q + .7f, l.H - .1f, .42f}, 16);
      }
    for (float q : {-1.f, 1.f}) {
      float e = c + q * (hw * .62f + 1), bw_ = 2.1f;
      if (l.H < 13 || fabsf(e - c) + bw_ > w * .5f - .8f) continue;
      m.st = S(0x9a7a34, M_METAL, .35f, 0, .9f);
      m.bbox({e - bw_, 7.4f, 0}, {e + bw_, 11.8f, .09f}, 16);
      decal(m, {e - bw_ + .12f, 7.52f, .1f}, {bw_ * 2 - .24f, 0, 0}, {0, 4.16f, 0}, tShow[k], .05f);
    }
  }
  m.st = S(rgb(s.hot) * .7f, M_METAL, .4f, 0, .3f);
  m.bbox({c - hw, y, .05f}, {c + hw, y + sh, d}, 16);
  decal(m, {c - hw + .05f, y + .03f, d + .01f}, {hw * 2 - .1f, 0, 0}, {0, sh - .06f, 0}, tShow[k], .24f);
  for (float q : {-1.f, 1.f})
    decal(m, {c + q * (hw + .01f), y + .15f, q < 0 ? .1f : d - .05f}, {0, 0, (q < 0 ? 1 : -1) * (d - .15f)}, {0, sh - .3f, 0}, tShow[k], .24f);
  float bh = 6.6f, bw = 1.25f;
  if (farView) {
    decal(m, {c, y + sh + .3f, .3f + bw}, {0, 0, -bw}, {0, bh, 0}, tHouse[k], .25f);
    return;
  }
  bladeSign(m, c, y + sh + .3f, bw, bh, tHouse[k], s.hot);
  m.st = S(0xffe9b0, M_GLOW, .5f, .55f);
  int nb = (int)(hw * 2 / .28f), ns = (int)(d / .28f);
  for (float yy : {y - .03f, y + sh + .03f}) {
    for (int i = 0; i <= nb; i++) m.box({lerp(c - hw, c + hw, (float)i / nb), yy, d + .02f}, {.045f, .045f, .045f}, 16 | 3 | (yy < y ? 8 : 4));
    for (int i = 0; i < ns; i++)
      for (float q : {-1.f, 1.f})
        m.box({c + q * (hw + .02f), yy, lerp(.15f, d, (float)i / ns)}, {.045f, .045f, .045f}, 48 | (q < 0 ? 2 : 1) | (yy < y ? 8 : 4));
  }
  for (int i = 0; i < 6; i++)
    for (int j = 0; j < 4; j++) m.box({lerp(c - hw, c + hw, (i + .5f) / 6), y - .012f, lerp(.3f, d, (j + .5f) / 4)}, {.10f, .012f, .10f}, 8);
  m.st = S(0x2a2c30, M_METAL, .5f);
  for (float q : {-.8f, .8f}) m.cyl({c + q * hw, y + sh, d - .3f}, {c + q * hw, y + sh + 2.6f, .02f}, .025f, .025f, 5, false);
  m.st = S(0x7a1a20, M_CLOTH, .95f);
  m.quad({c - hw * .7f, .015f, d}, {c + hw * .7f, .015f, d}, {c + hw * .7f, .015f, -.3f}, {c - hw * .7f, .015f, -.3f});
}

void Kit::bank(MB &m, float x0, float w, const Lot &l) {
  float fr = l.G - 1.3f;
  if (farView) {
    m.st = S(0x3a3a38, M_PLAIN, .1f);
    flatWall(m, x0 + 1, x0 + w - 1, .6f, fr - .3f, .02f);
    if (w > 7) decal(m, {x0 + w * .5f - 3, l.G - 1.05f, .04f}, {6, 0, 0}, {0, .9f, 0}, tBank);
    return;
  }
  m.st = wallOf(l);
  int n = std::max(1, (int)roundf(w / 4.2f));
  float q = w / n;
  flatWall(m, x0, x0 + w, fr, l.G);
  m.st = S(l.trim, M_STONE, .7f, 0, 1);
  m.bbox({x0, 0, -.2f}, {x0 + w, .55f, .22f}, 16 | 4);
  m.bbox({x0, fr, 0}, {x0 + w, fr + .18f, .34f}, 16);
  m.bbox({x0 - .05f, l.G - .12f, 0}, {x0 + w + .05f, l.G + .12f, .5f}, 16);
  for (int i = 0; i <= n; i++) {
    float c = clampf(x0 + i * q, x0 + .34f, x0 + w - .34f);
    m.st = S(l.trim, M_STONE, .7f, 0, 1);
    m.cyl({c, .7f, .06f}, {c, fr - .3f, .06f}, .33f, .28f, 14, false);
    m.bbox({c - .4f, .55f, -.2f}, {c + .4f, .72f, .44f}, 16);
    m.bbox({c - .42f, fr - .32f, -.2f}, {c + .42f, fr, .46f}, 16);
  }
  for (int i = 0; i < n; i++) {
    float a = x0 + i * q + .34f, b = x0 + (i + 1) * q - .34f;
    bool door = i == n / 2;
    m.st = wallOf(l, .9f);
    m.quad({a, .5f, -.35f}, {b, .5f, -.35f}, {b, fr, -.35f}, {a, fr, -.35f});
    float c = (a + b) * .5f, ww = std::min(1.25f, (b - a) * .4f);
    if (door) {
      m.st = S(0x6a5428, M_METAL, .35f, 0, .8f);
      m.bbox({c - ww, 0, -.35f}, {c + ww, 3.0f, .24f}, 16);
      m.st = S(0x1c1e20, M_PLAIN, .06f);
      for (float s : {-1.f, 1.f}) m.bbox({c + s * ww * .48f - ww * .4f, .25f, .24f}, {c + s * ww * .48f + ww * .4f, 2.4f, .25f}, 16);
      hold(m, {c - ww, 0, 0}, {c + ww, 3, .24f}, SF_METAL);
    } else {
      m.st = S(0x5a4a28, M_METAL, .4f, 0, .7f);
      m.bbox({c - ww, .75f, -.35f}, {c + ww, fr - .5f, -.28f}, 16);
      m.st = S(0x1c2224, M_PLAIN, .05f, .012f);
      m.quad({c - ww + .1f, .85f, -.27f}, {c + ww - .1f, .85f, -.27f}, {c + ww - .1f, fr - .6f, -.27f}, {c - ww + .1f, fr - .6f, -.27f});
      m.st = S(0x8a7444, M_METAL, .35f, 0, .9f);
      for (int k = 1; k < 4; k++) m.bbox({c - ww + k * ww * .5f - .02f, .85f, -.27f}, {c - ww + k * ww * .5f + .02f, fr - .6f, -.24f}, 28);
      for (int k = 1; k < 4; k++) m.bbox({c - ww, lerp(.85f, fr - .6f, k * .25f) - .02f, -.27f}, {c + ww, lerp(.85f, fr - .6f, k * .25f) + .02f, -.24f}, 19);
    }
  }
  if (w > 6.4f) decal(m, {x0 + w * .5f - 3, l.G - 1.05f, .02f}, {6, 0, 0}, {0, .9f, 0}, tBank, .04f);
  hold(m, {x0, 0, 0}, {x0 + w, .55f, .22f}, SF_CONCRETE);
}

void Kit::fireHouse(MB &m, float x0, float w, const Lot &l) {
  m.st = wallOf(l);
  if (!farView) flatWall(m, x0, x0 + w, 0, l.G);
  float c = x0 + w * .5f, hw = std::min(2.1f, w * .4f);
  m.st = S(0xb3141b, M_CARPAINT, .35f);
  m.bbox({c - hw, 0, 0}, {c + hw, 3.6f, .05f}, 16);
  if (farView) return;
  m.st = S(0x9ab0b4, M_PLAIN, .06f);
  for (int i = 0; i < 4; i++) m.bbox({c - hw + .2f + i * hw * .48f, 2.0f, .05f}, {c - hw + .2f + i * hw * .48f + hw * .36f, 2.6f, .06f}, 16);
  m.st = S(0x7a0c12, M_CARPAINT, .4f);
  for (int i = 1; i < 6; i++) m.bbox({c - hw, i * .6f, .05f}, {c + hw, i * .6f + .02f, .06f}, 16);
  m.st = S(l.trim, M_STONE, .8f, 0, 1);
  for (float s : {-hw - .4f, hw}) m.bbox({c + s, 0, 0}, {c + s + .4f, 3.8f, .16f}, 16);
  m.bbox({c - hw - .4f, 3.8f, 0}, {c + hw + .4f, 4.6f, .2f}, 16);
  decal(m, {c - hw, 3.86f, .21f}, {hw * 2, 0, 0}, {0, hw * 2 / 5.83f, 0}, tFireHouse);
  flagpole(m, c, 4.9f, 0);
}

void Kit::module(MB &m, const Lot &l, const Module &q, int seed, float walk) {
  switch (q.kind) {
    case MD_SHOP:
      shopLite(m, q.x, q.w, l.G, q.art, l.trim, seed);
      break;
    case MD_OLD:
      if (farView) {
        m.st = S(0xffffff, M_SHOPWIN, .1f);
        float u = q.art * 25.2f + 2.7f;
        m.quadUV({q.x + .3f, 0, -.04f}, {q.x + q.w - .3f, 0, -.04f}, {q.x + q.w - .3f, 3.05f, -.04f}, {q.x + .3f, 3.05f, -.04f}, {u, 0, u + q.w, 3});
        m.st = S({.8f, .8f, .8f}, M_SIGN, .5f, .05f, 1);
        m.quadUV({q.x + .1f, 3.05f, .1f}, {q.x + q.w - .1f, 3.05f, .1f}, {q.x + q.w - .1f, 3.95f, .1f}, {q.x + .1f, 3.95f, .1f}, tShop[q.art]);
      } else {
        Rng rg(seed);
        storefront(m, q.x, q.w, q.art, l.G, l.trim, rg, rg.chance(.12f));
      }
      break;
    case MD_DOOR:
      tenementDoor(m, q.x, q.w, l, seed);
      break;
    case MD_STOOP:
      if (!farView) {
        BStyle b{l.wall, l.trim, M_BRICK, 3, 2, 0, false, false};
        Rng rg(seed);
        stoop(m, {m.X.m[12], m.X.m[13], m.X.m[14]}, q.x, q.w, l.G, b, rg);
      }
      break;
    case MD_LOBBY:
      lobby(m, q.x, q.w, l, q.art);
      break;
    case MD_APT:
      canopyDoor(m, q.x, q.w, l, seed, walk);
      break;
    case MD_HOTEL:
      hotelDoor(m, q.x, q.w, l, q.art);
      break;
    case MD_DOCK:
      dock(m, q.x, q.w, l, seed);
      break;
    case MD_THEATRE:
      theatre(m, q.x, q.w, l, q.art);
      break;
    case MD_GARAGE:
      garageDoor(m, q.x, q.w, l);
      break;
    case MD_BANK:
      bank(m, q.x, q.w, l);
      break;
    case MD_GATE:
      gates(m, q.x, q.w, l, seed, q.art == 1);
      break;
    case MD_FIRE:
      fireHouse(m, q.x, q.w, l);
      break;
    default:
      groundWall(m, q.x, q.w, l, seed);
      break;
  }
}
