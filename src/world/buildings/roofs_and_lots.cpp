// GRIDLOCK '02 - upper floors, roofs, plazas, parking lots, building sites

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"

// ---- upper floors, roofs and lots without a building ------------------------
// Fire escape with cut-out railings and gratings: cheap enough for every tenement.
void Kit::escapeLite(MB &m, float x, float w, float base, int floors, float F, int seed) {
  const float D = 1.0f;
  Rng r(seed);
  auto iron = [&] { m.st = S(0xffffff, M_SIGN, .6f); };
  auto grate = [&](vec3 a, vec3 b, vec3 c, vec3 d, float len2) {
    iron();
    vec4 u = tGrate;
    u.z = lerp(u.x, u.z, std::min(1.f, len2 / 3.2f));
    m.quadUV(a, b, c, d, u);
  };
  for (int f = 0; f < floors; f++) {
    float y = base + f * F + .62f;
    if (farView) {
      iron();
      m.quadUV({x, y, D}, {x + w, y, D}, {x + w, y + .95f, D}, {x, y + .95f, D}, tRail);
      continue;
    }
    grate({x, y, D}, {x + w, y, D}, {x + w, y, .02f}, {x, y, .02f}, w);
    iron();
    vec4 e = tRail;
    e.z = lerp(e.x, e.z, .42f);
    m.quadUV({x, y, D}, {x + w, y, D}, {x + w, y + .95f, D}, {x, y + .95f, D}, tRail);
    m.quadUV({x, y, 0}, {x, y, D}, {x, y + .95f, D}, {x, y + .95f, 0}, e);
    m.quadUV({x + w, y, D}, {x + w, y, 0}, {x + w, y + .95f, 0}, {x + w, y + .95f, D}, e);
    m.st = S(0x1d2322, M_METAL, .6f, 0, .15f);
    m.bbox({x, y - .09f, D - .02f}, {x + w, y, D + .03f}, 16 | 3);
    for (float s : {x + .05f, x + w - .05f}) {
      m.cyl({s, y - .05f, D}, {s, y - .85f, .02f}, .018f, .018f, 4, false);
      m.bbox({s - .02f, y - .08f, 0}, {s + .02f, y - .01f, D}, 48);
    }
    if (f + 1 < floors) {
      bool fl = f & 1;
      vec3 a{fl ? x + w - .3f : x + .3f, y, .55f}, b{fl ? x + .7f : x + w - .7f, y + F, .55f};
      for (float s : {-.24f, .24f}) m.cyl(a + vec3{0, 0, s}, b + vec3{0, 0, s}, .028f, .028f, 4, false);
      vec3 k{0, 0, .22f};
      grate(a - k, a + k, b + k, b - k, 1.0f);
    } else {
      for (float s : {.25f, .6f}) m.cyl({x + w * .5f + s, y, .1f}, {x + w * .5f + s, y + F + .8f, .1f}, .018f, .018f, 4, false);
      for (int i = 1; i < 11; i++) m.cyl({x + w * .5f + .25f, y + i * .37f, .1f}, {x + w * .5f + .6f, y + i * .37f, .1f}, .012f, .012f, 3, false);
    }
    if (r.chance(.25f)) {
      m.st = S(0xa8583a, M_PLAIN, .8f);
      float p = x + r.r(.4f, w - .6f);
      m.cyl({p, y, .8f}, {p, y + .22f, .8f}, .08f, .11f, 7);
      foliage(m, {p, y + .4f, .8f}, {.16f, .2f, .14f}, 9, r, .12f, .2f);
    }
  }
  if (farView) return;
  m.st = S(0x1d2322, M_METAL, .6f, 0, .15f);
  float y = base + .62f;
  for (float s : {.3f, .7f}) m.cyl({x + s, y - 1.7f, D - .1f}, {x + s, y + .9f, D - .1f}, .02f, .02f, 4, false);
  for (int i = 0; i < 7; i++) m.cyl({x + .3f, y - 1.6f + i * .36f, D - .1f}, {x + .7f, y - 1.6f + i * .36f, D - .1f}, .013f, .013f, 3, false);
}

void Kit::waterTankFar(vec3 p, float s) {
  MB m = mb();
  m.X = mAt(p);
  m.st = S(0x2a2c2c, M_METAL, .7f);
  for (float x : {-1.2f, 1.2f})
    for (float z : {-1.2f, 1.2f})
      m.quad({x * s - .13f, 0, z * s - x * .1f}, {x * s + .13f, 0, z * s + x * .1f}, {x * s + .1f, 3.5f * s, z * s + x * .1f},
             {x * s - .1f, 3.5f * s, z * s - x * .1f});
  m.quad({-1.3f * s, 3.2f * s, 1.3f * s}, {1.3f * s, 3.2f * s, 1.3f * s}, {1.3f * s, 3.2f * s, -1.3f * s}, {-1.3f * s, 3.2f * s, -1.3f * s});
  m.st = S(0x6a4a34, M_WOOD, .9f);
  m.cyl({0, 3.5f * s, 0}, {0, 6.6f * s, 0}, 1.65f * s, 1.55f * s, 6, false);
  m.st = S(0x3c3834, M_ROOF);
  m.cyl({0, 6.6f * s, 0}, {0, 7.9f * s, 0}, 1.75f * s, .05f, 6, false);
}

// Tar, parapet and what stands on it. top: the last tier, which carries the machinery.
void Kit::roof(const Lot &l, const Tier &t, bool top) {
  Rng r(l.seed * 7 + (int)(t.y1 * 3));
  static const unsigned tar[] = {0x3c3a38, 0x4a4744, 0x5e5850, 0x8a8a86, 0x55504a};
  unsigned rc = tar[(l.seed + (int)t.y0) % 5];
  float y = CURB + t.y1, ph = l.use == US_GARAGE ? 1.1f : l.H < 9 ? .6f : .85f;
  padPoly(t.p, y, S(rc, M_ROOF, .9f), Finish(), 0);
  size_t n = t.p.size();
  bool corn = l.use == US_TENEMENT || l.use == US_BROWNSTONE;
  for (size_t i = 0; i < n; i++) {  // parapet; tenements carry a pressed-metal cornice on the street side
    vec2 a = t.p[i], b = t.p[(i + 1) % n];
    float w = len(b - a);
    if (w < .2f) continue;
    vec3 rr{(b.x - a.x) / w, 0, (b.y - a.y) / w}, nn = cross(rr, vec3{0, 1, 0});
    MB m = facade({a.x, y, a.y}, rr, nn);
    bool front = t.face[i] >= FC_STREET;
    if (farView && t.face[i] == FC_PARTY) continue;
    m.st = front ? S(rgb(corn ? l.wall : l.trim) * .95f, corn ? M_BRICK : M_STONE, .9f, 0, .5f) : wallOf(l, .86f);
    flatWall(m, 0, w, 0, ph);
    if (farView) {
      if (corn && front) {
        m.st = S(l.trim, M_PLAIN, .7f);
        m.quad({0, -.1f, .02f}, {w, -.1f, .02f}, {w, .45f, .6f}, {0, .45f, .6f});
      }
      continue;
    }
    m.quad({w, 0, -.28f}, {0, 0, -.28f}, {0, ph, -.28f}, {w, ph, -.28f});
    m.st = S(rgb(l.trim) * .9f, M_STONE, .8f, 0, 1);
    m.bbox({0, ph, -.32f}, {w, ph + .08f, .04f}, 3);
    if (!front) continue;
    if (corn) {
      m.st = S(l.trim, M_PLAIN, .7f);
      m.bbox({-.03f, -.25f, 0}, {w + .03f, .1f, .22f}, 16);
      m.bbox({-.08f, .1f, 0}, {w + .08f, .36f, .5f}, 16);
      m.bbox({-.1f, .36f, -.05f}, {w + .1f, .46f, .64f});
      int nd = std::max(3, (int)(w / .8f));
      for (int k = 0; k <= nd; k++) {
        float x = lerp(.12f, w - .12f, (float)k / nd);
        m.bbox({x - .08f, -.2f, .22f}, {x + .08f, .1f, .44f}, 16 | 8);
      }
    } else if (l.mat == M_FACADE && l.style != 4 && l.style != 2) {
      m.bbox({-.05f, -.3f, 0}, {w + .05f, .05f, .3f}, 16);
      m.bbox({-.1f, .05f, 0}, {w + .1f, .22f, .45f}, 16);
    }
  }
  // room for a stair head, tanks and machines
  vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f}, c{0, 0};
  for (vec2 q : t.p) {
    lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
    hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
    c = c + q * (1.f / n);
  }
  float sx = hi.x - lo.x, sz = hi.y - lo.y;
  if (!top || sx < 5 || sz < 5) return;
  MB m = mb();
  auto on = [&](vec2 q, float pad) {
    for (float a : {-pad, pad})
      for (float b : {-pad, pad})
        if (!inside(t.p, q + vec2{a, b})) return false;
    return true;
  };
  auto box = [&](vec2 q, float hx, float hz, float h, Finish f) {
    m.st = f;
    m.bbox({q.x - hx, y, q.y - hz}, {q.x + hx, y + h, q.y + hz}, 4);
  };
  bool high = l.H > 38;
  float bx = high ? std::min(sx * .28f, 9.f) : 1.5f, bz = high ? std::min(sz * .28f, 7.f) : 1.3f, bh = high ? r.r(4, 7) : 2.6f;
  vec2 bp = high ? c : c + vec2{r.r(-.2f, .2f) * sx, r.r(-.2f, .2f) * sz};
  if (on(bp, std::max(bx, bz) * .8f)) {
    box(bp, bx, bz, bh, l.mat == M_CURTAIN ? S(l.wall, M_CORRUGATE, .7f) : wallOf(l, .92f));
    if (!farView) {
      m.st = S(0x4a4846, M_ROOF, .9f);
      m.quad({bp.x - bx - .1f, y + bh + .02f, bp.y + bz + .1f}, {bp.x + bx + .1f, y + bh + .02f, bp.y + bz + .1f},
             {bp.x + bx + .1f, y + bh + .02f, bp.y - bz - .1f}, {bp.x - bx - .1f, y + bh + .02f, bp.y - bz - .1f});
      m.st = S(0x3a4a48, M_METAL, .6f);
      m.bbox({bp.x - .45f, y, bp.y + bz}, {bp.x + .45f, y + 2.05f, bp.y + bz + .04f}, 16);
      solidBox({bp.x - bx, y, bp.y - bz}, {bp.x + bx, y + bh, bp.y + bz}, SF_BRICK);
    }
  }
  bool tank = l.mat != M_CURTAIN && l.use != US_GARAGE && l.use != US_SHED && l.floors >= 4 && r.chance(l.floors > 7 ? .8f : .42f);
  if (tank) {
    float s = l.floors > 12 ? 1.25f : 1.f;
    vec3 p = high ? vec3{bp.x + bx * .3f, y + bh, bp.y} : vec3{lerp(lo.x, hi.x, r.chance(.5f) ? .27f : .73f), y, lerp(lo.y, hi.y, r.r(.3f, .7f))};
    if (on({p.x, p.z}, 1.7f)) {
      if (farView)
        waterTankFar(p, s);
      else
        waterTower(p, s);
    }
  }
  int nu = farView ? (high ? 2 : sx * sz > 350 ? 3 : 0) : clampi((int)(sx * sz / 90), 1, 7);
  for (int i = 0; i < nu; i++) {
    vec2 q{r.r(lo.x + 2, hi.x - 2), r.r(lo.y + 2, hi.y - 2)};
    float hx = r.r(.6f, high ? 2.6f : 1.2f), hz = r.r(.6f, 1.5f), h = r.r(.7f, high ? 2.6f : 1.4f);
    if (!on(q, std::max(hx, hz)) || (fabsf(q.x - bp.x) < bx + hx + .3f && fabsf(q.y - bp.y) < bz + hz + .3f)) continue;
    box(q, hx, hz, h, S(rgb(0x8c8f90) * r.r(.8f, 1.1f), M_METAL, .6f, 0, .3f));
    if (!farView && hx > .8f) {
      m.st = S(0x2a2c2e, M_METAL, .6f);
      m.cyl({q.x, y + h, q.y}, {q.x, y + h + .18f, q.y}, std::min(hx, hz) * .7f, std::min(hx, hz) * .7f, 12);
    }
  }
  if (farView) return;
  if (l.H < 34) {
    for (int i = 0; i < 2; i++) {
      vec2 q{r.r(lo.x + 1.5f, hi.x - 1.5f), r.r(lo.y + 1.5f, hi.y - 1.5f)};
      if (!on(q, 1.1f) || fabsf(q.x - bp.x) < bx + 1.3f) continue;
      box(q, .9f, .6f, .35f, S(0x9aa0a0, M_METAL, .5f, 0, .5f));
      m.st = S(0x6a8086, M_PLAIN, .08f);
      m.quad({q.x - .8f, y + .36f, q.y + .5f}, {q.x + .8f, y + .36f, q.y + .5f}, {q.x + .8f, y + .55f, q.y}, {q.x - .8f, y + .55f, q.y});
      m.quad({q.x + .8f, y + .36f, q.y - .5f}, {q.x - .8f, y + .36f, q.y - .5f}, {q.x - .8f, y + .55f, q.y}, {q.x + .8f, y + .55f, q.y});
    }
  }
  for (int i = 0; i < 3; i++) {
    vec2 q{r.r(lo.x + 1, hi.x - 1), r.r(lo.y + 1, hi.y - 1)};
    if (!on(q, .4f)) continue;
    m.st = S(i ? 0x8a8e90 : 0x6a3426, i ? M_METAL : M_BRICK, .7f, 0, .3f);
    if (i) {
      m.cyl({q.x, y, q.y}, {q.x, y + 1.1f, q.y}, .13f, .13f, 8, false);
      m.cyl({q.x, y + 1.1f, q.y}, {q.x, y + 1.4f, q.y}, .24f, .08f, 8);
    } else
      m.bbox({q.x - .35f, y, q.y - .35f}, {q.x + .35f, y + 1.9f, q.y + .35f}, 4);
  }
  if (r.chance(.5f)) {
    vec2 q{r.r(lo.x + 1, hi.x - 1), r.r(lo.y + 1, hi.y - 1)};
    if (on(q, .5f)) {
      m.st = S(0x44484a, M_METAL, .5f);
      m.cyl({q.x, y, q.y}, {q.x, y + 3, q.y}, .02f, .015f, 4, false);
      for (int i = 0; i < 4; i++)
        m.cyl({q.x - .5f + i * .06f, y + 2.9f - i * .22f, q.y}, {q.x + .5f - i * .06f, y + 2.9f - i * .22f, q.y}, .01f, .01f, 3, false);
    }
  }
}

// The one garage door of a building that leads somewhere: the edge it is in and its x range there. -1: none, or the plot is too shallow.
int Kit::garageBay(const Lot &q, int salt, float &a, float &b) {
  for (size_t i = 0; i < q.p.size(); i++)
    if (q.face[i] >= FC_STREET)
      for (auto &m : modules(q, i, salt))
        if (m.kind == MD_GARAGE) {
          vec2 A = q.p[i], r = norm(q.p[(i + 1) % q.p.size()] - A), n{-r.y, r.x};
          a = m.x + .8f;
          b = m.x + m.w - .8f;
          if (inside(q.p, A + r * a - n * (BAY_D + 1)) && inside(q.p, A + r * b - n * (BAY_D + 1))) return (int)i;
        }
  return -1;
}

// The solids of a building with a drive-in bay: everything but the bay, and the ramp in it.
void Kit::carveBay(const Poly &p, int e, float a, float b, float top) {
  vec2 A = p[e], r = norm(p[(e + 1) % p.size()] - A), n{-r.y, r.x}, in = n * -1.f, l = r * -1.f, D = A - n * BAY_D,
       c = A + r * ((a + b) * .5f) - n * (BAY_D * .5f);
  Poly strip = clipPoly(p, D, n), mid = clipPoly(clipPoly(strip, A + r * a, r), A + r * b, l);
  auto put = [&](const Poly &q, float y0) {
    if (q.size() > 2 && fabsf(polyArea(q)) > .05f) solidPoly(q, y0, top, SF_BRICK);
  };
  put(clipPoly(p, D, in), 0);
  put(clipPoly(strip, A + r * a, l), 0);
  put(clipPoly(strip, A + r * b, r), 0);
  put(mid, CURB + BAY_H);
  put(clipPoly(mid, A - n * .3f, n), CURB + 3.1f);
  solid(SOL_WEDGE, {c.x, 0, c.y}, {BAY_D * .5f, 0, (b - a) * .5f}, atan2f(in.y, in.x), 0, CURB, CURB + BAY_UP, SF_CONCRETE);
}

void Kit::raise(const Lot &l, int salt) {  // one building
  for (size_t ti = 0; ti < l.tier.size(); ti++) {
    const Tier &t = l.tier[ti];
    size_t n = t.p.size();
    bool ground0 = t.y0 < .1f, set = ground0 && fabsf(polyArea(t.p)) < fabsf(polyArea(l.p)) * .98f;
    Lot q = l;
    q.p = t.p;
    q.face = t.face;
    float by = CURB + t.y0, ba = 0, bb = 0;
    int bay = l.use == US_GARAGE && ground0 && !farView ? garageBay(q, salt, ba, bb) : -1;
    for (size_t i = 0; i < n; i++) {
      vec2 a = t.p[i], b = t.p[(i + 1) % n];
      float w = len(b - a);
      if (w < .06f) continue;
      vec3 r{(b.x - a.x) / w, 0, (b.y - a.y) / w}, nn = cross(r, vec3{0, 1, 0});
      MB m = facade({a.x, CURB, a.y}, r, nn);
      int f = t.face[i];
      bool front = f >= FC_STREET && ground0, small = l.use == US_TENEMENT || l.use == US_BROWNSTONE;
      if (front) {
        if (farView) {
          m.st = wallOf(l);
          flatWall(m, 0, w, 0, l.G);
        }
        auto mods = modules(q, i, salt);
        for (size_t k = 0; k < mods.size(); k++)
          bayOpen = bay == (int)i, module(m, l, mods[k], l.seed * 97 + (int)(i * 13 + k) + salt * 5, set ? 3.f : f == FC_STREET ? WALK_ST : WALK_AV);
        if (l.floors < 1) {
          m.st = wallOf(l);
          flatWall(m, 0, w, l.G, t.y1);
          continue;
        }
        if (!farView) {
          m.st = S(l.trim, M_STONE, .7f, 0, 1);
          m.bbox({0, l.G - .08f, 0}, {w, l.G + .16f, .2f}, 16);
        }
        float y0 = l.G;
        if (!farView && small && w > 3) {  // the floor above the shops is modelled
          int nb = std::max(1, (int)roundf(w / 2.1f));
          float bw = w / nb;
          std::vector<Op> ops;
          for (int k = 0; k < nb; k++) ops.push_back({(k + .5f) * bw - .56f, 1.12f, 0});
          m.st = wallOf(l);
          Rng rg(l.seed + (int)i);
          band(m, 0, w, y0, l.F, .85f, 1.85f, ops, l.trim, 0, rg, l.seed + (int)i);
          y0 += l.F;
        }
        if (y0 < t.y1 - .1f) windows(m, l, small ? w * 3.2f / (w / std::max(1.f, roundf(w / 2.1f))) : w, 0, w, y0, t.y1);
        if (l.use == US_TENEMENT && l.floors >= 3 && w > 5 && (l.seed % 5)) {
          float ew = std::min(w * .55f, 4.2f);
          escapeLite(m, (w - ew) * .5f, ew, l.G, l.floors, l.F, l.seed);
        }
        continue;
      }
      if (f == FC_PARTY && ground0 && (small || l.use == US_LOFT || l.use == US_SHED || l.use == US_RETAIL || l.use == US_FIRE || l.floors < 9)) {
        m.st = wallOf(l, .84f);
        flatWall(m, 0, w, 0, t.y1);
        if (l.use == US_LOFT && w > 12 && l.H > 26) {
          float gw = std::min(w - 2, 17.f);
          decal(m, {(w - gw) * .5f, t.y1 - gw * .42f - 1.2f, .03f}, {gw, 0, 0}, {0, gw * .418f, 0}, tGhost[l.seed % 3]);
        }
        continue;
      }
      windows(m, l, w, 0, w, t.y0, t.y1);
      if (!farView && f == FC_REAR && small && ground0) {
        if (l.seed & 1) escapeLite(m, w * .25f, std::min(3.f, w * .5f), l.G, l.floors, l.F, l.seed + 9);
        downpipe(m, .3f, 0, t.y1);
      }
    }
    roof(l, t, ti + 1 == l.tier.size());
    if (bay >= 0)
      carveBay(t.p, bay, ba, bb, CURB + t.y1);
    else if (!farView)
      solidPoly(t.p, by - (ground0 ? CURB : 0), CURB + t.y1, SF_BRICK);
    if (set) {
      padPoly(l.p, CURB + .012f, S(0x9a9288, M_PAVER, .8f), Finish(), 0);
      if (!farView) plazaFurniture(l, t);
    }
  }
  if (l.use == US_GARAGE && l.H > 14 && !farView) return;
  if ((l.use == US_LOFT || l.use == US_TENEMENT || l.use == US_RETAIL || l.use == US_SHED) && l.main && l.seed % 7 == 0 && l.H < 45)
    for (size_t i = 0; i < l.p.size(); i++)
      if (l.face[i] == FC_AVENUE && len(l.p[(i + 1) % l.p.size()] - l.p[i]) > 7.5f) {
        vec2 a = l.p[i], b = l.p[(i + 1) % l.p.size()];
        float w = std::min(len(b - a) - 1, 13.f);
        hoarding(a, b, CURB + l.H + .2f, w, l.seed % 6);
        break;
      }
}

void Kit::hoarding(vec2 a, vec2 b, float y, float w, int k) {  // rooftop billboard over the front of a building
  float L = len(b - a);
  vec3 r{(b.x - a.x) / L, 0, (b.y - a.y) / L}, n = cross(r, vec3{0, 1, 0});
  MB m = facade(vec3{a.x, y, a.y} - n * 1.2f, r, n);
  float x = (L - w) * .5f, h = w * .4545f, leg = 2.2f;
  decal(m, {x, leg, .02f}, {w, 0, 0}, {0, h, 0}, tBoards[k], .05f);
  m.st = S(0x2b3032, M_METAL, .6f);
  m.quad({x + w, leg, -.06f}, {x, leg, -.06f}, {x, leg + h, -.06f}, {x + w, leg + h, -.06f});
  if (farView) return;
  m.bbox({x - .12f, leg - .12f, -.05f}, {x + w + .12f, leg, .06f});
  m.bbox({x - .12f, leg + h, -.05f}, {x + w + .12f, leg + h + .12f, .06f});
  for (float q : {x - .12f, x + w}) m.bbox({q, leg, -.05f}, {q + .12f, leg + h, .06f});
  for (int i = 0; i < 4; i++) {
    float q = lerp(x + .5f, x + w - .5f, i / 3.f);
    m.cyl({q, 0, -.12f}, {q, leg + h, -.12f}, .07f, .07f, 5, false);
    m.cyl({q, 0, -2.4f}, {q, leg + h * .7f, -.12f}, .05f, .05f, 4, false);
    m.st = S(0xffe2b0, M_GLOW, .5f, .2f);
    m.box({q, leg - .3f, 1.0f}, {.16f, .04f, .06f});
    m.st = S(0x2b3032, M_METAL, .6f);
    m.cyl({q, leg - .1f, 0}, {q, leg - .35f, 1.0f}, .018f, .018f, 4, false);
  }
}

// ---- open ground: plazas, parking lots, building sites ----------------------
void Kit::plazaFurniture(const Lot &l, const Tier &t) {  // ledges and planters on the open strip in front of a slab
  Rng r(l.seed * 5 + 3);
  static const unsigned g[] = {0x5a5856, 0x7a6a60, 0x8c8a86, 0x4a4c50};
  unsigned gc = g[l.seed % 4];
  float y = CURB;
  for (size_t i = 0; i < l.p.size(); i++)
    if (l.face[i] >= FC_STREET) {
      vec2 a = l.p[i], b = l.p[(i + 1) % l.p.size()], d = norm(b - a), n{-d.y, d.x};
      float L = len(b - a);
      if (L < 18 || (fabsf(d.x) < .995f && fabsf(d.y) < .995f)) continue;
      (void)t;
      for (float s = 4; s + 7 < L - 3; s += 13) {
        if (fabsf(s + 3.5f - L * .5f) < 5.5f) continue;
        vec2 p = a + d * s - n * 1.6f, q = p + d * 6.5f - n * 1.0f;
        vec3 lo{std::min(p.x, q.x), y, std::min(p.y, q.y)}, hi{std::max(p.x, q.x), y + .48f, std::max(p.y, q.y)};
        int k = r.i(3);
        if (k == 0) {
          planter(lo, {hi.x, hi.y + .08f, hi.z}, "Plaza Planter", l.seed + (int)s);
          vec2 c = (p + q) * .5f;
          prop(PR_TREE_A + r.i(3), {c.x, y + .5f, c.y}, r.r(0, 6));
        } else
          granite(lo, hi, gc, "Granite Ledge");
        if (k == 2) prop(PR_BENCH, {(p.x + q.x) * .5f - n.x * 2.2f, y, (p.y + q.y) * .5f - n.y * 2.2f}, faceTo(n));
      }
      vec2 e = a + d * (L * .5f + 3) - n * 1.2f;
      if (r.chance(.6f)) {
        MB m = mb();
        m.X = mAt({e.x, y, e.y});
        m.st = S(rgb(0xb0aca4) * .9f, M_STONE, .5f, 0, 1);
        m.bbox({-.9f, 0, -.9f}, {.9f, .4f, .9f}, 4);
        m.st = S(l.seed & 1 ? 0xb3301b : 0x8a7a50, M_METAL, .35f, 0, l.seed & 1 ? .1f : .9f);
        for (int k = 0; k < 9; k++) {
          float q = k * .7f, q2 = q + .7f;
          m.cyl({cosf(q) * .55f, .4f + k * .3f, sinf(q) * .55f}, {cosf(q2) * .55f, .4f + (k + 1) * .3f, sinf(q2) * .55f}, .16f, .16f, 8);
        }
        solidBox({e.x - .9f, 0, e.y - .9f}, {e.x + .9f, y + .4f, e.y + .9f}, SF_CONCRETE);
        solid(SOL_CYL, {e.x, 0, e.y}, {.6f, 0, .6f}, 0, 0, y + 3, y + 3, SF_METAL);
      }
    }
}

// Pocket park between two buildings: steps up to a terrace with a rail, planters and a water wall. Built for sitting; skated after dark.
void Kit::pocket(const Lot &l) {
  padPoly(l.p, CURB + .012f, S(0x8a7a6c, M_PAVER, .8f), Finish(), 0);
  int e = -1;
  for (size_t i = 0; i < l.p.size(); i++)
    if (l.face[i] >= FC_STREET && e < 0) e = (int)i;
  if (e < 0) return;
  vec2 a = l.p[e], b = l.p[(e + 1) % l.p.size()];
  float w = len(b - a), D = 0;
  vec3 r{(b.x - a.x) / w, 0, (b.y - a.y) / w}, n = cross(r, vec3{0, 1, 0});
  for (vec2 q : l.p) D = std::max(D, dot(vec2{a.x - q.x, a.y - q.y}, vec2{n.x, n.z}));
  if (w < 9 || D < 12) return;
  MB m = facade({a.x, CURB, a.y}, r, n);
  Finish gr = S(0x7c7a78, M_STONE, .4f, 0, 1), cap = S(0x9a9894, M_STONE, .3f, 0, 1);
  const float h = .54f, z0 = -4.6f, zb = -D + .5f;
  float c = w * .5f, sw = std::min(3.f, w * .3f);
  m.st = S(0x9a8c7e, M_PAVER, .8f);
  m.quad({.3f, h, z0 - 1.02f}, {w - .3f, h, z0 - 1.02f}, {w - .3f, h, zb}, {.3f, h, zb});
  hold(m, {.3f, -CURB, zb}, {w - .3f, h, z0 - 1.02f}, SF_CONCRETE);
  m.st = gr;
  flatWall(m, .3f, c - sw, 0, h, z0 - 1.02f);
  flatWall(m, c + sw, w - .3f, 0, h, z0 - 1.02f);
  for (int i = 0; i < 3; i++) {
    float y = h * (i + 1) / 3;
    m.st = cap;
    m.bbox({c - sw, 0, z0 - 1.02f}, {c + sw, y, z0 - i * .34f}, 16 | 4);
    if (i < 2)
      hold(m, {c - sw, -CURB, z0 - 1.02f}, {c + sw, y, z0 - i * .34f}, SF_CONCRETE);
    else
      hold(m, {c - sw, -CURB, z0 - 1.02f}, {c + sw, y, z0 - .68f}, SF_CONCRETE);
  }
  for (float s : {-1.f, 1.f}) {
    float x0 = s < 0 ? .5f : c + sw + .3f, x1 = s < 0 ? c - sw - .3f : w - .5f;
    if (x1 - x0 > 1.2f) {
      m.st = gr;
      m.bbox({x0, 0, z0 - 1.02f}, {x1, .46f, z0 - .1f}, 16 | 4 | 8);
      m.st = cap;
      m.bbox({x0 - .03f, .42f, z0 - 1.02f}, {x1 + .03f, .48f, z0 - .07f}, 16);
      hold(m, {x0, -CURB, z0 - 1.02f}, {x1, .48f, z0 - .1f}, SF_CONCRETE);
      edgeRail(m, {x0, .48f, z0 - .1f}, {x1, .48f, z0 - .1f}, SF_CONCRETE, "Pocket Park Ledge");
      m.st = S(0x4a3424, M_PLAIN, .95f);
    }
  }
  if (!farView) {
    vec3 ra = xform(m.X, {c, h + .72f, z0 - 1.5f}), rb = xform(m.X, {c, .72f, z0 + .55f});
    pipeRail(ra, rb, .03f, S(0xb8bcc0, M_METAL, .25f, 0, .9f), "Three Stair Rail", 1.4f);
  }
  m.st = S(0x5a5c5e, M_STONE, .25f, 0, 1);
  m.bbox({1.2f, h, zb}, {w - 1.2f, h + 4.2f, zb + .5f}, 4);
  hold(m, {1.2f, 0, zb}, {w - 1.2f, h + 4.2f, zb + .5f}, SF_CONCRETE, false);
  m.st = S(0x2c383e, M_STONE, .06f, 0, .5f);
  flatWall(m, 1.6f, w - 1.6f, h + .3f, h + 4.1f, zb + .53f);
  if (!farView)
    for (int i = 0; i < 26; i++) {
      float x = lerp(1.7f, w - 1.9f, fmodf(i * .618f, 1)), y1 = h + 4.1f - fmodf(i * .37f, 1) * .8f;
      m.st = S(i % 3 ? 0xa8bcc4 : 0xd8e4e8, M_PLAIN, .15f, .012f);
      m.quad({x, h + .4f, zb + .54f}, {x + .05f, h + .4f, zb + .54f}, {x + .03f, y1, zb + .54f}, {x + .015f, y1, zb + .54f});
    }
  m.st = gr;
  m.bbox({1.0f, h, zb + .5f}, {w - 1.0f, h + .42f, zb + 2.0f}, 16 | 4);
  hold(m, {1.0f, 0, zb + .5f}, {w - 1.0f, h + .42f, zb + 2.0f}, SF_CONCRETE);
  edgeRail(m, {1.0f, h + .42f, zb + 2.0f}, {w - 1.0f, h + .42f, zb + 2.0f}, SF_CONCRETE, "Fountain Ledge");
  m.st = S(0x9ac0c8, M_WATER, .1f);
  m.quad({1.2f, h + .43f, zb + 1.85f}, {w - 1.2f, h + .43f, zb + 1.85f}, {w - 1.2f, h + .43f, zb + .5f}, {1.2f, h + .43f, zb + .5f});
  if (farView) return;
  Rng rg(l.seed);
  for (float s : {.18f, .82f})
    for (float z = z0 - 4; z > zb + 4; z -= 5) {
      vec3 p = xform(m.X, {w * s, h, z});
      prop(PR_TREE_A + rg.i(3), p, z);
      vec3 q = xform(m.X, {w * (s < .5f ? s + .16f : s - .16f), h, z - 2.2f});
      prop(PR_BENCH, q, faceTo(vec2{r.x, r.z} * (s < .5f ? 1.f : -1.f)));
    }
  vec3 q = xform(m.X, {c + 1.5f, h, z0 - 3});
  prop(PR_TRASH, q);
}

void Kit::parkingLot(const Lot &l, int salt) {
  padPoly(l.p, CURB + .012f, S(0x46464a, M_ASPHALT, .95f), Finish(), 0);
  int e = -1;
  for (size_t i = 0; i < l.p.size(); i++)
    if (l.face[i] >= FC_STREET && e < 0) e = (int)i;
  if (e < 0) return;
  vec2 a = l.p[e], b = l.p[(e + 1) % l.p.size()];
  float w = len(b - a);
  vec3 r{(b.x - a.x) / w, 0, (b.y - a.y) / w}, n = cross(r, vec3{0, 1, 0});
  MB m = facade({a.x, CURB, a.y}, r, n);
  for (auto &s : stalls(l)) {
    MB q = mb();
    q.X = mAt({s.p.x, CURB, s.p.z}, s.yaw);
    q.st = S(0xd8d4c4, M_PAINT, .7f);
    for (float z : {-1.35f, 1.35f}) q.quad({-2.4f, .02f, z + .05f}, {2.4f, .02f, z + .05f}, {2.4f, .02f, z - .05f}, {-2.4f, .02f, z - .05f});
  }
  if (farView) return;
  float gx = w * .5f;
  for (float s : {0.f, 1.f}) {
    float x0 = s < .5f ? .3f : gx + 3.4f, x1 = s < .5f ? gx - 3.4f : w - .3f;
    if (x1 - x0 < 1) continue;
    fence(xform(m.X, {x0, 0, -.15f}), xform(m.X, {x1, 0, -.15f}), 2.4f);
    hold(m, {x0, 0, -.2f}, {x1, 2.4f, -.1f}, SF_METAL);
  }
  m.st = S(0xe0c020, M_PLAIN, .6f);
  m.bbox({gx + 3.5f, 0, -2.8f}, {gx + 5.1f, 2.5f, -1.2f}, 4);
  m.st = S(0x202a30, M_PLAIN, .08f);
  m.bbox({gx + 3.7f, 1.0f, -1.2f}, {gx + 4.9f, 2.1f, -1.19f}, 16);
  m.st = S(0x3a3c40, M_METAL, .6f);
  m.bbox({gx + 3.3f, 2.5f, -3.0f}, {gx + 5.3f, 2.62f, -1.0f});
  hold(m, {gx + 3.5f, 0, -2.8f}, {gx + 5.1f, 2.5f, -1.2f}, SF_METAL);
  decal(m, {gx + 3.45f, 2.65f, -1.1f}, {1.9f, 0, 0}, {0, .97f, 0}, tRates);
  bladeSign(m, gx - 3.6f, 2.8f, 1.1f, 4.0f, tPark, 0x24282a);
  m.st = S(0x4a5250, M_METAL, .6f);
  m.cyl({gx - 3.6f, 0, -.1f}, {gx - 3.6f, 7.2f, -.1f}, .09f, .09f, 8);
  hold(m, {gx - 3.7f, 0, -.2f}, {gx - 3.5f, 7, 0}, SF_METAL);
  (void)salt;
}

std::vector<Kit::Spot> Kit::stalls(const Lot &l) {  // two rows of cars nose to the side walls
  std::vector<Spot> o;
  int e = -1;
  for (size_t i = 0; i < l.p.size(); i++)
    if (l.face[i] >= FC_STREET && e < 0) e = (int)i;
  if (e < 0) return o;
  vec2 a = l.p[e], b = l.p[(e + 1) % l.p.size()], d = norm(b - a), n{-d.y, d.x};
  float w = len(b - a), D = 0;
  for (vec2 q : l.p) D = std::max(D, dot(a - q, n));
  for (int s = 0; s < (w < 14 ? 1 : 2); s++)
    for (float z = 6; z < D - 2; z += 2.75f) {
      vec2 q = a + d * (s ? w - 3 : 3) - n * z;
      if (!inside(l.p, q + d * 2.f) || !inside(l.p, q - d * 2.f)) continue;
      float yaw = atan2f(d.y, d.x) + (s ? 0 : PI);
      o.push_back({{q.x, CURB, q.y}, yaw, 3});
    }
  return o;
}

void Kit::site(const Lot &l) {
  padPoly(l.p, CURB + .01f, S(0x7a6a54, M_GRASS, .95f), Finish(), 0);
  vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
  for (vec2 q : l.p) {
    lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
    hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
  }
  Poly in = wound(insetPoly(l.p, [](vec2) { return 1.6f; }));
  if (in.size() < 3) return;
  MB m = mb();
  int nx = std::max(2, (int)((hi.x - lo.x) / 7)), nz = std::max(2, (int)((hi.y - lo.y) / 7));
  Finish steel = S(0x7a3420, M_METAL, .7f), slabs = S(0x9a948a, M_STONE, .9f, 0, .5f);
  if (!farView) {  // it can be climbed: real floors, real columns, and a steel stair up the blind side
    solidPoly(in, 0, CURB + .02f, SF_CONCRETE);
    for (int f = 1; f < l.floors - 1; f++) solidPoly(in, CURB + l.G + (f - 1) * l.F - .23f, CURB + l.G + (f - 1) * l.F + .02f, SF_CONCRETE);
    for (int i = 0; i <= nx; i++)
      for (int k = 0; k <= nz; k++) {
        vec2 q{lerp(lo.x + 1.9f, hi.x - 1.9f, (float)i / nx), lerp(lo.y + 1.9f, hi.y - 1.9f, (float)k / nz)};
        if (inside(l.p, q)) solidBox({q.x - .16f, 0, q.y - .16f}, {q.x + .16f, CURB + l.H + .6f, q.y + .16f}, SF_METAL, true);
      }
    int se = -1;
    float best = 8.4f;
    vec2 mid{0, 0};
    for (vec2 q : in) mid = mid + q * (1.f / in.size());
    for (size_t e = 0; e < in.size(); e++) {
      vec2 a = in[e], b = in[(e + 1) % in.size()], c = (a + b) * .5f;
      bool blind = true;
      for (size_t i = 0; i < l.p.size(); i++)
        if (l.face[i] >= FC_STREET) {
          vec2 u = l.p[i], w = norm(l.p[(i + 1) % l.p.size()] - u);
          if (fabsf((c.x - u.x) * w.y - (c.y - u.y) * w.x) < 2.4f) blind = false;
        }
      if (blind && len(b - a) > best) {
        best = len(b - a);
        se = (int)e;
      }
    }
    if (se >= 0) {
      vec2 a = in[se], d = norm(in[(se + 1) % in.size()] - a), n{-d.y, d.x};
      if (dot(n, a - mid) < 0) n = n * -1.f;
      float yaw = atan2f(d.y, d.x);
      for (int f = 0; f + 2 < l.floors; f++) {
        float y = CURB + (f ? l.G + (f - 1) * l.F : 0) + .02f, h = f ? l.F : l.G;
        int k = (int)ceilf(h / .28f);
        for (int i = 0; i < k; i++) {
          vec2 q = a + d * (.9f + (i + .5f) * .36f) + n * .72f;
          float t = y + h * (i + 1) / k;
          solid(SOL_BOX, {q.x, 0, q.y}, {.19f, 0, .62f}, yaw, t - .3f, t, t, SF_METAL, true);
          m.st = S(0x6a6e70, M_METAL, .6f, 0, .4f);
          m.X = mAt({q.x, t, q.y}, yaw);
          m.box({0, -.02f, 0}, {.19f, .02f, .6f});
          if (i % 5 == 0) {
            m.st = yelRail();
            m.box({0, .5f, n.x * -d.y + n.y * d.x > 0 ? .6f : -.6f}, {.02f, .5f, .02f});
          }
          m.X = mat4();
        }
        {
          vec2 q = a + d * (1.5f + k * .36f) + n * .72f;
          float t = y + h;
          mat4 X = mAt({q.x, t, q.y}, yaw);
          solid(SOL_BOX, {q.x, 0, q.y}, {.6f, 0, .72f}, yaw, t - .3f, t, t, SF_METAL, true);
          m.st = S(0x6a6e70, M_METAL, .6f, 0, .4f);
          m.X = X;
          m.box({0, -.05f, 0}, {.6f, .05f, .72f});
          m.st = yelRail();
          for (float o : {-.6f, .6f}) m.box({.58f, .5f, o}, {.025f, .5f, .025f});
          for (float o : {.5f, 1.f}) m.box({.58f, o, 0}, {.025f, .025f, .6f});
          m.X = mat4();
          vec2 g = q + d * .58f;
          solid(SOL_BOX, {g.x, 0, g.y}, {.04f, 0, .66f}, yaw, t, t + 1.02f, t + 1.02f, SF_METAL, true);
        }
        vec2 u = a + d * .9f + n * 1.32f, w = a + d * (.9f + k * .36f) + n * 1.32f;
        m.st = yelRail();
        strut(m, {u.x, y + 1, u.y}, {w.x, y + h + 1, w.y}, .05f, .05f);
        m.st = S(0x6a6e70, M_METAL, .6f, 0, .4f);
        for (float o : {.12f, 1.32f}) {
          vec2 g = a + n * o + d * .9f, j = a + n * o + d * (.9f + k * .36f);
          strut(m, {g.x, y - .1f, g.y}, {j.x, y + h - .1f, j.y}, .05f, .2f);
        }
      }
    }
  }
  for (int f = 0; f <= l.floors; f++) {
    float y = CURB + (f ? l.G + (f - 1) * l.F : 0);
    bool open = f > l.floors - 2;
    if (!open || f == 0) {
      padPoly(in, y + .02f, slabs, slabs, f ? .25f : 0);
      if (f && !farView) {
        m.st = slabs;
        vec3 dn{0, -1, 0};
        uint32_t k0 = 0;
        for (size_t i = 0; i < in.size(); i++) {
          uint32_t v = m.vert({in[i].x, y - .23f, in[i].y}, dn, in[i]);
          if (!i) k0 = v;
          if (i > 1) {
            vec2 p = in[1] - in[0], q = in[2] - in[0];
            if (p.x * q.y - p.y * q.x > 0)
              m.tri(k0, v - 1, v);
            else
              m.tri(k0, v, v - 1);
          }
        }
      }
    }
    if (f == l.floors) break;
    float y1 = CURB + l.G + f * l.F;
    for (int i = 0; i <= nx; i++)
      for (int k = 0; k <= nz; k++) {
        vec2 q{lerp(lo.x + 1.9f, hi.x - 1.9f, (float)i / nx), lerp(lo.y + 1.9f, hi.y - 1.9f, (float)k / nz)};
        if (!inside(l.p, q)) continue;
        if (farView) {
          if (f || (i % nx && k % nz)) continue;
          y1 = CURB + l.H;
        }
        m.st = steel;
        m.bbox({q.x - .16f, y, q.y - .16f}, {q.x + .16f, y1 + (open ? .6f : 0), q.y + .16f}, 12 | (farView ? 18 : 0));
        if (open && i < nx && !farView) m.bbox({q.x, y1 - .3f, q.y - .1f}, {lerp(lo.x + 1.9f, hi.x - 1.9f, (i + 1.f) / nx), y1, q.y + .1f}, 3);
      }
    if (f > 2 && f < l.floors - 1 && (!farView || f > l.floors - 5))
      for (size_t e = 0; e < in.size(); e++) {
        vec2 a = in[e], b = in[(e + 1) % in.size()];
        MB q = mb();
        q.st = S(f % 2 ? 0xf07820 : 0x3a78c0, M_CLOTH, .9f);
        if ((f + e) % 3) q.quad({a.x, y, a.y}, {b.x, y, b.y}, {b.x, y + 1.3f, b.y}, {a.x, y + 1.3f, a.y});
      }
  }
  for (size_t i = 0; i < l.p.size(); i++)
    if (l.face[i] >= FC_STREET) {
      vec2 a = l.p[i], b = l.p[(i + 1) % l.p.size()];
      float w = len(b - a);
      vec3 r{(b.x - a.x) / w, 0, (b.y - a.y) / w};
      MB q = facade({a.x, CURB, a.y}, r, cross(r, vec3{0, 1, 0}));
      q.st = S(0x2f5a8a, M_PLY, .8f);
      const float g0 = w * .5f - .9f, g1 = w * .5f + .9f;
      if (farView) {
        q.bbox({0, 0, -.06f}, {w, 2.5f, 0});
        continue;
      }
      q.bbox({0, 0, -.06f}, {g0, 2.5f, 0});
      q.bbox({g1, 0, -.06f}, {w, 2.5f, 0});
      q.bbox({g0 - .08f, 2.5f, -.1f}, {g1 + .08f, 2.72f, .04f}); /* the workers' gate */
      for (float x = 1; x + 3 < w; x += 5.4f) {
        if (x + 5.4f > g0 && x < g1) continue;
        decal(q, {x, .7f, .02f}, {4.2f, 0, 0}, {0, 1.0f, 0}, (int)x % 2 ? tShed : tHoist);
        if ((int)x % 3 == 0)
          for (int k = 0; k < 2; k++) decal(q, {x + 4.3f + k * .55f, .6f, .02f}, {.52f, 0, 0}, {0, .74f, 0}, tPosters[(l.seed + k + (int)x) % 12]);
      }
      hold(q, {0, 0, -.1f}, {g0, 2.5f, 0}, SF_WOOD);
      hold(q, {g1, 0, -.1f}, {w, 2.5f, 0}, SF_WOOD);
    }
  // the crane: lattice mast, slewing jib, counterweight, hook
  float H = l.H + 22, yaw = l.seed * .7f;
  vec2 c{lerp(lo.x, hi.x, .5f) + 3, lerp(lo.y, hi.y, .5f)};
  m.X = mAt({c.x, 0, c.y});
  Finish yel = yelRail();
  m.st = yel;
  const float s = .85f;
  if (!farView) solidBox({c.x - s, 0, c.y - s}, {c.x + s, H, c.y + s}, SF_METAL);
  for (float x : {-s, s})
    for (float z : {-s, s}) m.bbox({x - .09f, 0, z - .09f}, {x + .09f, H, z + .09f}, 12);
  float st = farView ? 12.f : 2.4f;
  for (float y = l.H * .7f; y + st < H; y += st)
    for (int k = 0; k < 4; k++) {
      bool q = k & 1, o = k & 2;
      float e = o ? s : -s;
      auto P = [&](float t, float yy) { return q ? vec3{t, yy, e} : vec3{e, yy, t}; };
      m.quad(P(-s, y), P(-s, y + .16f), P(s, y + st + .16f), P(s, y + st));
      if (!farView) m.quad(P(s, y), P(s, y + .16f), P(-s, y + st + .16f), P(-s, y + st));
    }
  m.X = mAt({c.x, H, c.y}, yaw);
  m.st = yel;
  m.bbox({-1.2f, 0, -1.2f}, {1.2f, .7f, 1.2f});
  const float J = 38;
  for (float z : {-.6f, .6f}) m.bbox({-13, .8f, z - .08f}, {J, .96f, z + .08f}, 3);
  m.bbox({0, 2.0f, -.08f}, {J - 1, 2.16f, .08f}, 3);
  st = farView ? 9 : 2;
  for (float x = 0; x + st < J; x += st)
    for (float z : {-.6f, .6f}) {
      m.quad({x, .9f, z}, {x + .12f, .9f, z}, {x + st * .5f + .12f, 2.1f, 0}, {x + st * .5f, 2.1f, 0});
      m.quad({x + st, .9f, z}, {x + st + .12f, .9f, z}, {x + st * .5f + .12f, 2.1f, 0}, {x + st * .5f, 2.1f, 0});
    }
  m.bbox({-.35f, .7f, -.35f}, {.35f, 6.5f, .35f}, 12);
  m.quad({0, 6.4f, 0}, {.1f, 6.5f, 0}, {J * .7f, 2.2f, 0}, {J * .7f, 2.1f, 0});
  m.quad({0, 6.4f, 0}, {.1f, 6.5f, 0}, {-12, 1.1f, 0}, {-12, 1, 0});
  m.st = S(0x8a867e, M_STONE, .9f, 0, .5f);
  m.bbox({-13, -1.2f, -.9f}, {-10, .8f, .9f});
  m.st = S(0xe8e4dc, M_PLAIN, .5f);
  m.bbox({.6f, -1.3f, .8f}, {2.2f, .7f, 2.0f});
  if (!farView) {
    m.st = S(0x2a2c2e, M_METAL, .6f);
    m.cyl({24, .8f, 0}, {24, -14, 0}, .02f, .02f, 4, false);
    m.box({24, -14.3f, 0}, {.2f, .35f, .2f});
    m.st = steel;
    m.bbox({22, -16.4f, -.15f}, {26, -16.1f, .15f});
    m.quad({24, -14.6f, 0}, {24.05f, -14.6f, 0}, {25.6f, -16.1f, 0}, {25.5f, -16.1f, 0});
    m.quad({24, -14.6f, 0}, {24.05f, -14.6f, 0}, {22.5f, -16.1f, 0}, {22.4f, -16.1f, 0});
  }
  if (farView) return;
  m.st = S(0xff3020, M_GLOW, .5f, .5f);
  m.ball({0, 6.7f, 0}, {.15f, .15f, .15f}, 6, 4);
  m.ball({J, 1.3f, 0}, {.15f, .15f, .15f}, 6, 4);
}
