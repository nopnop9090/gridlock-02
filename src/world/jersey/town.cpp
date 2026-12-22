// GRIDLOCK '02 - Palisade Heights, the town on the plateau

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

// ---- Palisade Heights -------------------------------------------------------
void Kit::blk(vec3 lo, vec3 hi, Finish f, bool fine, int surf, int skip) {
  MB m = mb();
  m.st = f;
  m.bbox(lo, hi, skip);
  if (fine) solidBox(lo, hi, surf);
}

// Sedan or van made of a few dozen faces, for car parks. p is the ground, nose +x.
void Kit::tinCar(vec3 p, float yaw, int kind, unsigned tint, bool fine) {
  MB m = mb();
  m.X = mAt(p, yaw);
  Finish body = S(tint, M_CARPAINT, .3f);
  if (!fine) {
    m.st = body;
    m.box({0, .72f, 0}, {2.4f, .3f, .9f}, 4);
    m.st = S(0x1a2226, M_METAL, .12f, 0, .85f);
    if (kind == 3)
      m.box({-.6f, 1.45f, 0}, {1.9f, .5f, .84f}, 4);
    else
      m.box({-.3f, 1.2f, 0}, {1.0f, .25f, .74f}, 4);
    return;
  }
  Finish gl = S(0x1a2226, M_METAL, .12f, 0, .85f);
  const bool van = kind == 3;
  const float L = van ? 2.6f : 2.45f, W_ = .92f, wr = van ? .82f : .68f;
  std::vector<vec2> pr =
      van ? std::vector<vec2>{{-L, .5f}, {-L, 1.1f}, {-L + .1f, 2.02f}, {.9f, 2.02f}, {1.7f, 1.2f}, {L, 1.02f}, {L, .45f}}
          : std::vector<vec2>{{-L, .48f}, {-L, .98f}, {-1.55f, 1.02f}, {-.95f, 1.43f}, {.35f, 1.45f}, {1.05f, 1.0f}, {L - .08f, .86f}, {L, .45f}};
  const float belt = van ? 1.2f : 1.0f;
  auto wd = [&](float y) { return y > belt ? lerp(W_, wr, sat((y - belt) / (van ? .8f : .42f))) : y < .6f ? W_ - .05f : W_; };
  for (size_t i = 0; i + 1 < pr.size(); i++) {
    vec2 a = pr[i], b = pr[i + 1];
    float wa = wd(a.y), wb = wd(b.y);
    bool g = van ? i == 3 : i == 2 || i == 4;
    m.st = body;
    m.quad({a.x, a.y, wa}, {b.x, b.y, wb}, {b.x, b.y, -wb}, {a.x, a.y, -wa});
    if (g) {
      m.st = gl;
      vec2 c = a + (b - a) * .12f, d = a + (b - a) * .9f;
      vec2 n = norm(vec2{-(b.y - a.y), b.x - a.x}) * .012f;
      float k = .86f;
      m.quad({c.x + n.x, c.y + n.y, wd(c.y) * k}, {d.x + n.x, d.y + n.y, wd(d.y) * k}, {d.x + n.x, d.y + n.y, -wd(d.y) * k},
             {c.x + n.x, c.y + n.y, -wd(c.y) * k});
    }
  }
  for (float s : {-1.f, 1.f}) {
    m.st = body;
    auto Q = [&](vec2 v) { return vec3{v.x, v.y, s * wd(v.y)}; };
    if (van) {
      m.quad(Q(pr[0]), Q(pr[6]), Q(pr[5]), Q(pr[1]));
      m.quad(Q(pr[1]), Q(pr[4]), Q(pr[3]), Q(pr[2]));
    } else {
      m.quad(Q(pr[0]), Q(pr[7]), Q(pr[6]), Q(pr[1]));
      m.quad(Q(pr[1]), Q(pr[6]), Q(pr[5]), Q(pr[2]));
      m.quad(Q(pr[2]), Q(pr[5]), Q(pr[4]), Q(pr[3]));
    }
    m.st = gl;
    auto P = [&](float x, float y) { return vec3{x, y, s * (wd(y) + .012f)}; };
    if (van)
      m.quad(P(.1f, 1.25f), P(1.5f, 1.25f), P(.95f, 1.85f), P(.1f, 1.85f));
    else
      m.quad(P(-1.35f, 1.05f), P(.88f, 1.05f), P(.3f, 1.37f), P(-.88f, 1.37f));
    if (fine) {
      m.st = body;
      m.quad(P(-.32f, 1.04f) + vec3{0, 0, s * .004f}, P(-.22f, 1.04f) + vec3{0, 0, s * .004f}, P(-.22f, 1.38f) + vec3{0, 0, s * .004f},
             P(-.32f, 1.38f) + vec3{0, 0, s * .004f});
    }
    for (float x : {-1.5f, 1.52f}) {
      m.st = S(0x141416, M_RUBBER, .9f);
      m.cyl({x, .33f, s * (W_ - .2f)}, {x, .33f, s * (W_ + .015f)}, .33f, .33f, fine ? 14 : 6);
      if (fine) {
        m.st = S(0xa8acb0, M_METAL, .35f, 0, .9f);
        m.cyl({x, .33f, s * (W_ + .01f)}, {x, .33f, s * (W_ + .025f)}, .19f, .19f, 10);
      }
    }
    for (float x : {-1.02f, .12f, 1.0f})
      if (!van || x > 0) {
        m.st = S(rgb(tint) * .45f, M_PLAIN, .8f);
        m.box({x, .74f, s * W_}, {.008f, .24f, .004f});
      }
    m.st = S(0x202224, M_PLAIN, .6f);
    m.box({.78f, belt + .06f, s * (W_ + .1f)}, {.07f, .06f, .1f});
    m.st = S(0xf4f0e0, M_PLAIN, .2f);
    m.box({L - .02f, .7f, s * .62f}, {.035f, .07f, .16f});
    m.st = S(0xa01818, M_PLAIN, .3f);
    m.box({-L - .0f, .82f, s * .68f}, {.02f, .07f, .15f});
  }
  m.st = S(0x1a1b1d, M_PLAIN, .9f);
  m.box({0, .3f, 0}, {L - .1f, .16f, W_ - .12f});
  m.st = S(van ? 0x2c2e30 : 0x9a9fa2, M_METAL, .4f, 0, .6f);
  m.box({L + .03f, .5f, 0}, {.07f, .09f, W_ - .04f});
  m.box({-L - .03f, .54f, 0}, {.07f, .09f, W_ - .04f});
  m.st = S(0x15161a, M_PLAIN, .6f);
  m.box({L - .015f, .72f, 0}, {.03f, .08f, .42f});
  m.st = S(0xe8e0c8, M_PLAIN, .6f);
  m.box({-L - .02f, .76f, 0}, {.02f, .075f, .16f});
  if (van) {
    m.st = gl;
    m.quad({-L + .03f, 1.35f, -.62f}, {-L + .03f, 1.35f, .62f}, {-L + .085f, 1.85f, .58f}, {-L + .085f, 1.85f, -.58f});
  }
  if (!fine) return;
  vec3 f = yawDir(yaw);
  if (van) {
    solid(SOL_BOX, p - f * .75f, {1.85f, 0, .9f}, yaw, p.y, p.y + 2.0f, p.y + 2.0f, SF_METAL, true);
    solid(SOL_WEDGE, p + f * 1.4f, {.5f, 0, .85f}, yaw + PI, p.y, p.y + 1.15f, p.y + 2, SF_METAL, true);
  } else {
    solid(SOL_BOX, p, {L, 0, .9f}, yaw, p.y, p.y + .93f, p.y + .93f, SF_METAL, true);
    solid(SOL_BOX, p - f * .3f, {.66f, 0, .7f}, yaw, p.y, p.y + 1.44f, p.y + 1.44f, SF_METAL, true);
  }
}

// Clapboard: overlapping strips, each a little proud at its lower edge. width(y) narrows the wall under a gable. Far away it is one face.
void Kit::clap(vec3 o, vec3 r, vec3 n, float w, float y0, float y1, unsigned c, bool fine, float gable) {
  MB m = facade(o, r, n);
  m.st = S(c, M_PLAIN, .75f);
  if (!fine) {
    m.quad({0, y0, 0}, {w, y0, 0}, {w, y1, 0}, {0, y1, 0});
    if (gable > 0) m.quad({0, y1, 0}, {w, y1, 0}, {w * .5f, y1 + gable, 0}, {w * .5f, y1 + gable, 0});
    return;
  }
  float h = .22f;
  for (float y = y0; y < y1 + gable - .02f; y += h) {
    float t = std::min(y + h, y1 + gable), a = y > y1 ? w * .5f * (y - y1) / gable : 0, b = t > y1 ? w * .5f * (t - y1) / gable : 0;
    m.quad({a, y, .028f}, {w - a, y, .028f}, {w - b, t, 0}, {b, t, 0});
    m.quad({a, y, 0}, {w - a, y, 0}, {w - a, y, .028f}, {a, y, .028f});
  }
}

// Pitched roof over a w (z) x d (x) box in the current frame, ridge along x or z.
void Kit::roof2(MB &m, float x0, float x1, float z0, float z1, float y, float h, bool ridgeX, float ov, Finish f) {
  m.st = f;
  if (ridgeX) {
    float zc = (z0 + z1) * .5f, k = h / (zc - z0) * ov;
    plate(m, {x0 - ov, y - k, z1 + ov}, {x1 + ov, y - k, z1 + ov}, {x1 + ov, y + h, zc}, {x0 - ov, y + h, zc}, .14f);
    plate(m, {x1 + ov, y - k, z0 - ov}, {x0 - ov, y - k, z0 - ov}, {x0 - ov, y + h, zc}, {x1 + ov, y + h, zc}, .14f);
  } else {
    float xc = (x0 + x1) * .5f, k = h / (xc - x0) * ov;
    plate(m, {x1 + ov, y - k, z1 + ov}, {x1 + ov, y - k, z0 - ov}, {xc, y + h, z0 - ov}, {xc, y + h, z1 + ov}, .14f);
    plate(m, {x0 - ov, y - k, z0 - ov}, {x0 - ov, y - k, z1 + ov}, {xc, y + h, z1 + ov}, {xc, y + h, z0 - ov}, .14f);
  }
}

// A dwelling. p: middle of the front wall on the ground, yaw: the way it faces.
void Kit::house(vec3 p, float yaw, int seed, bool fine) {
  Rng r(seed * 7919 + 13);
  static const unsigned side[] = {0xe8e2d0, 0xc8d2d4, 0xd8cda8, 0xb8c4b0, 0xe0c8b0, 0x9aa8b0, 0xd0d0cc, 0xb09a88, 0x8fa08a, 0xe4dcc4},
                        tr[] = {0xf4f2ea, 0xf4f2ea, 0x3a4a3a, 0x6a2a24, 0x2a3a52}, rf[] = {0x4a4644, 0x5a4a40, 0x3c4246, 0x6a4a3c, 0x54504a};
  const int type = r.i(8);
  const bool brick = type == 1 || type == 5;
  const float w = type == 3 ? 8 : type == 4 ? 11 : r.r(7.4f, 9.2f), d = type == 4 ? 9 : r.r(10, 12.5f), F = 2.9f, b0 = brick ? .5f : r.r(.45f, .9f);
  const int fl = type == 3 ? 3 : type == 4 ? 1 : 2;
  const float h = b0 + fl * F, x0 = -d, z0 = -w * .5f, z1 = w * .5f;
  unsigned wall = brick ? (r.chance(.5f) ? 0x8a4a38 : 0xa06a4c) : side[r.i(10)], trim = tr[r.i(5)], rc = rf[r.i(5)];
  const bool flat_ = brick || type == 3;
  mat4 X = mAt(p, yaw);
  auto Wd = [&](vec3 q) { return xform(X, q); };
  auto Dr = [&](vec3 q) { return xdir(X, q); };
  MB m = mb();
  m.X = X;
  vec3 o[4] = {{0, 0, z1}, {x0, 0, z1}, {x0, 0, z0}, {0, 0, z0}}, rr[4] = {{0, 0, -1}, {1, 0, 0}, {0, 0, 1}, {-1, 0, 0}},
       nn[4] = {{1, 0, 0}, {0, 0, 1}, {-1, 0, 0}, {0, 0, -1}};
  const float wl[4] = {w, d, w, d};
  const float gh = flat_ ? 0 : w * r.r(.34f, .5f);
  const bool ridgeX = type != 2 && type != 4;
  m.st = S(0x9a9488, M_STONE, .9f, 0, .5f);
  m.bbox({x0 + .05f, 0, z0 + .05f}, {-.05f, b0, z1 - .05f}, fine ? 12 : 13);
  const float gz = type == 2 || type == 4 ? d * .32f : gh;
  for (int s = 0; s < 4; s++) {
    bool front = s == 0, gab = !flat_ && (ridgeX ? s % 2 == 0 : s % 2 == 1);
    if (brick) {
      MB q = facade(Wd(o[s]), Dr(rr[s]), Dr(nn[s]));
      q.st = S(wall, M_BRICK, .9f, 0, .6f);
      q.quad({0, b0, 0}, {wl[s], b0, 0}, {wl[s], h, 0}, {0, h, 0});
    } else
      clap(Wd(o[s]), Dr(rr[s]), Dr(nn[s]), wl[s], b0, h, wall, fine, gab ? gz : 0);
    int nx = s % 2 ? (fine ? 3 : 1) : !fine && s == 2 ? 2 : type == 4 ? 4 : 3;
    panes(Wd(o[s] + vec3{0, b0, 0}), Dr(rr[s]), Dr(nn[s]), wl[s], nx, fl, front ? 1.15f : .95f, 1.45f, .85f, F, seed * 3 + s,
          fine ? (brick ? 0xd8d0c0 : trim) : 0);
  }
  if (!brick && fine) {
    m.st = S(0xf4f2ea, M_PLAIN, .6f);
    for (float x : {x0, 0.f})
      for (float z : {z0, z1}) m.box({x, (b0 + h) * .5f, z}, {.09f, (h - b0) * .5f, .09f}, 12);
  }
  if (flat_) {
    m.st = S(0x55504a, M_ROOF, .95f);
    m.quad({x0, h, z1}, {0, h, z1}, {0, h, z0}, {x0, h, z0});
    m.st = S(brick ? 0xc8bfa8 : trim, M_STONE, .8f, 0, 1);
    m.bbox({-.05f, h - .35f, z0 - .1f}, {.32f, h + .45f, z1 + .1f}, fine ? 0 : 4);
    if (fine) {
      m.st = S(brick ? wall : 0x8a8478, brick ? M_BRICK : M_PLAIN, .9f, 0, .6f);
      for (float z : {z0, z1 - .2f}) m.bbox({x0, h, z}, {0, h + .35f, z + .2f}, 4);
    }
  } else {
    if (fine)
      roof2(m, x0, 0, z0, z1, h, gz, ridgeX, .45f, S(rc, M_ROOF, .95f));
    else {
      m.st = S(rc, M_ROOF, .95f);
      const float e = .45f;
      if (ridgeX)
        for (float s : {-1.f, 1.f}) m.quad({x0 - e, h - .2f, s * (z1 + e)}, {e, h - .2f, s * (z1 + e)}, {e, h + gz, 0}, {x0 - e, h + gz, 0});
      else
        for (float s : {-1.f, 1.f})
          m.quad({x0 * .5f + s * (d * .5f + e), h - .2f, z0 - e}, {x0 * .5f + s * (d * .5f + e), h - .2f, z1 + e}, {x0 * .5f, h + gz, z1 + e},
                 {x0 * .5f, h + gz, z0 - e});
    }
    if (fine && type != 4) {
      m.st = S(0x8a4a38, M_BRICK, .9f, 0, .6f);
      m.box({x0 * .62f, h + gz * .7f + .6f, z0 + w * .3f}, {.38f, gz * .3f + .8f, .32f});
    }
  }
  // the entrance: porch, stoop or stacked porches
  const float dz = type == 4 ? 1.2f : (r.chance(.5f) ? z0 + w * .5f / 3 : z1 - w * .5f / 3), pd = brick ? 0 : 2.1f;
  if (type == 0 || type == 6 || type == 7 || type == 3) {
    for (int f = 0; f < (type == 3 ? 3 : 1); f++) {
      float y = b0 + f * F;
      m.st = S(0x8a8478, M_WOOD, .8f, 0, .3f);
      m.bbox({0, y - .18f, z0}, {pd, y, z1}, fine ? 0 : 53);
      m.st = S(trim == 0x3a4a3a ? 0xf4f2ea : trim, M_PLAIN, .6f);
      for (float z : {z0 + .12f, 0.f, z1 - .12f})
        if (fine || z != 0) m.bbox({pd - .22f, y, z - .08f}, {pd - .06f, y + 2.5f, z + .08f}, 12);
      m.st = S(rc, M_ROOF, .95f);
      if (type != 3 || f == 2) m.bbox({-.05f, y + 2.5f, z0 - .15f}, {pd + .2f, y + 2.68f, z1 + .15f}, fine ? 0 : 1);
      if (fine) {
        m.st = S(0xf4f2ea, M_PLAIN, .6f);
        for (float s : {z0, z1}) m.bbox({.05f, y + .82f, s - .03f}, {pd - .1f, y + .9f, s + .03f});
        auto railz = [&](float a, float b) {
          if (b - a < .3f) return;
          m.bbox({pd - .18f, y + .82f, a}, {pd - .1f, y + .9f, b});
          for (float z = a + .1f; z < b; z += .17f) m.bbox({pd - .155f, y + .05f, z}, {pd - .125f, y + .82f, z + .03f}, 12);
          vec3 u = Wd({pd - .14f, y + .91f, a}), v = Wd({pd - .14f, y + .91f, b});
          rail({u, v}, SF_WOOD, "Porch Rail");
          solid(SOL_BOX, (u + v) * .5f, {.05f, 0, (b - a) * .5f}, yaw, p.y + y, p.y + y + .9f, p.y + y + .9f, SF_WOOD, true);
        };
        if (f == 0) {
          railz(z0, dz - .8f);
          railz(dz + .8f, z1);
        } else
          railz(z0, z1);
        solid(SOL_BOX, Wd({pd * .5f, 0, 0}), {pd * .5f, 0, w * .5f}, yaw, p.y + y - (f ? .18f : 1), p.y + y, p.y + y, SF_WOOD, f > 0);
        if (f == (type == 3 ? 2 : 0))
          solid(SOL_BOX, Wd({pd * .5f, 0, 0}), {pd * .5f + .1f, 0, w * .5f}, yaw, p.y + y + 2.5f, p.y + y + 2.68f, p.y + y + 2.68f, SF_WOOD, true);
      }
    }
  }
  if (fine) {
    float sx = pd > 0 && (type == 0 || type == 6 || type == 7 || type == 3) ? pd : 0;
    int k = std::max(2, (int)ceilf(b0 / .19f));
    m.st = brick ? S(0xb8ae9c, M_STONE, .85f, 0, .5f) : S(0xa8a296, M_STONE, .85f, 0, .5f);
    for (int i = 0; i < k; i++) m.bbox({sx, 0, dz - .75f}, {sx + .3f * (k - i), b0 * (i + 1) / k, dz + .75f}, 4);
    solid(SOL_WEDGE, Wd({sx + .15f * k, 0, dz}), {.15f * k, 0, .75f}, yaw + PI, p.y, p.y, p.y + b0, SF_CONCRETE, true);
    m.st = S(0x2a2c30, M_METAL, .5f);
    for (float s : {-.72f, .72f}) {
      vec3 a{sx + .3f * k, .85f, dz + s}, b{sx + .05f, b0 + .85f, dz + s};
      m.cyl(a, b, .025f, .025f, 6);
      m.cyl({a.x, 0, a.z}, a, .022f, .022f, 6, false);
      if (s > 0) rail({Wd(a) + vec3{0, .02f, 0}, Wd(b) + vec3{0, .02f, 0}}, SF_METAL, "Stoop Rail");
    }
    MB q = facade(Wd({0, b0, dz + .5f}), Dr({0, 0, -1}), Dr({1, 0, 0}));
    static const unsigned dc[] = {0x6a1f1c, 0x1f3a2c, 0x23324e, 0xf0ece2, 0x4a3422};
    q.st = S(0xf4f2ea, M_PLAIN, .6f);
    q.bbox({-.12f, 0, 0}, {1.12f, 2.35f, .05f}, 16);
    q.st = S(dc[r.i(5)], M_PLAIN, .5f);
    q.bbox({0, 0, .05f}, {1, 2.15f, .08f}, 16);
    q.st = S(0xffffff, M_WINDOW, .1f);
    q.quadUV({.25f, 1.3f, .085f}, {.75f, 1.3f, .085f}, {.75f, 1.95f, .085f}, {.25f, 1.95f, .085f}, {seed * 5.f, 1, seed * 5.f + .5f, 1.6f});
    q.st = S(0xffe0b0, M_GLOW, .5f, .35f);
    q.box({1.3f, 1.95f, .1f}, {.05f, .09f, .05f});
    if (brick) {
      static const unsigned ac[] = {0x2a5a3a, 0x8a2020, 0x2a3a6a};
      m.st = S(ac[seed % 3], M_CLOTH, .8f);
      m.quad({0, b0 + 2.75f, dz + .9f}, {1.4f, b0 + 2.35f, dz + .9f}, {1.4f, b0 + 2.35f, dz - .9f}, {0, b0 + 2.75f, dz - .9f});
      m.quad({1.4f, b0 + 2.35f, dz + .9f}, {1.4f, b0 + 2.15f, dz + .9f}, {1.4f, b0 + 2.15f, dz - .9f}, {1.4f, b0 + 2.35f, dz - .9f});
    }
    if (r.chance(.5f)) dish(m, {-.6f, h + (flat_ ? .1f : gz * .3f), z0 + 1}, .34f, r.r(0, 6));
  }
  // dormer or garage
  if (type == 2 && fine) {
    m.st = S(wall, M_PLAIN, .7f);
    m.bbox({-d * .32f, h, -1.3f}, {-.9f, h + 1.7f, 1.3f}, 4);
    m.st = S(0xffffff, M_WINDOW, .1f);
    m.quadUV({-.88f, h + .5f, .6f}, {-.88f, h + .5f, -.6f}, {-.88f, h + 1.5f, -.6f}, {-.88f, h + 1.5f, .6f}, {seed * 2.f, .9f, seed * 2.f + 1.2f, 1.9f});
    roof2(m, -d * .45f, -.9f, -1.3f, 1.3f, h + 1.7f, .8f, true, .2f, S(rc, M_ROOF, .95f));
  }
  if (type == 4) {
    MB q = facade(Wd({.02f, 0, z0 + 3.6f}), Dr({0, 0, -1}), Dr({1, 0, 0}));
    q.st = S(0xf0ece2, M_CORRUGATE, .7f);
    q.quad({0, .05f, .03f}, {2.9f, .05f, .03f}, {2.9f, 2.4f, .03f}, {0, 2.4f, .03f});
  }
  if (!fine) return;
  solid(SOL_BOX, Wd({x0 * .5f, 0, 0}), {d * .5f, 0, w * .5f}, yaw, p.y - .5f, p.y + h, p.y + h, brick ? SF_BRICK : SF_WOOD);
  if (!flat_) {
    if (ridgeX)
      for (float s : {-1.f, 1.f})
        solid(SOL_WEDGE, Wd({x0 * .5f, 0, s * w * .25f}), {w * .25f, 0, d * .5f}, yaw + (s > 0 ? -PI / 2 : PI / 2), p.y + h, p.y + h, p.y + h + gz, SF_WOOD);
    else
      for (float s : {-1.f, 1.f})
        solid(SOL_WEDGE, Wd({x0 * .5f + s * d * .25f, 0, 0}), {d * .25f, 0, w * .5f}, yaw + (s > 0 ? PI : 0), p.y + h, p.y + h, p.y + h + gz, SF_WOOD);
  }
}

// One lot: lawn, path, drive, fence, planting, and the house on it. p: middle of the lot's street edge; w: frontage; D: depth.
void Kit::lot(vec3 p, float yaw, float w, float D, int seed, bool fine) {
  Rng r(seed * 31 + 7);
  mat4 X = mAt(p, yaw);
  auto Wd = [&](vec3 q) { return xform(X, q); };
  MB m = mb();
  m.X = X;
  float set = r.r(4.5f, 6.5f), hz = 1.4f;
  vec3 c = rgb(0x667a40) * r.r(.8f, 1.15f);
  m.st = S(c, M_GRASS, .95f);
  m.quad({-D, .05f, w * .5f}, {0, .05f, w * .5f}, {0, .05f, -w * .5f}, {-D, .05f, -w * .5f});
  house(Wd({-set, 0, hz}), yaw, seed, fine);
  if (!fine) {
    if (seed % 3) {
      vec3 q = Wd({-D + 4, 0, r.r(-w * .3f, w * .3f)});
      grove(q.x, q.y, q.z, r.r(6, 10), fall(r), seed, false);
    }
    return;
  }
  m.st = S(0x8a8680, M_SIDEWALK, .95f);
  m.quad({-set - 11, .075f, -w * .5f + 3.0f}, {0, .075f, -w * .5f + 3.0f}, {0, .075f, -w * .5f + .4f}, {-set - 11, .075f, -w * .5f + .4f});
  m.quad({-set, .075f, hz + .6f}, {0, .075f, hz + .6f}, {0, .075f, hz - .6f}, {-set, .075f, hz - .6f});
  if (r.chance(.42f)) {
    vec3 q = Wd({-set - r.r(1, 6), .045f, -w * .5f + 1.7f});
    tinCar(q, yaw + (r.chance(.8f) ? 0 : PI), r.chance(.75f) ? 1 : 3, carTint(r), true);
  }
  if (r.chance(.3f)) {
    vec3 q = Wd({-.6f, 0, -w * .5f + 4.4f});
    prop(PR_GARBAGE, q, yaw);
  } else {
    vec3 q = Wd({-set - 1.2f, 0, -w * .5f + 3.5f});
    prop(PR_TRASH, q, yaw);
  }
  for (int i = 0; i < 4; i++) {
    float z = r.r(hz - 4, w * .5f - .8f);
    if (fabsf(z - hz) < 1.6f) continue;
    foliage(m, {-set + .9f, .4f, z}, {.6f, .4f, .7f}, 18, r, .2f, .1f);
  }
  float pool = w * .5f - 3.2f;
  if (r.chance(.55f)) {
    const float tz = r.r(-w * .3f, w * .3f);
    if (tz > 0) pool = -pool;
    vec3 q = Wd({-D + r.r(3, 8), 0, tz});
    grove(q.x, q.y, q.z, r.r(6, 11), fall(r), seed, true);
  }
  int k = r.i(6);
  if (k == 0) {
    vec3 q = Wd({-D + 6, 0, pool});
    m.st = S(0x8fb8c8, M_PLAIN, .5f);
    m.cyl({-D + 6, 0, pool}, {-D + 6, 1.1f, pool}, 2.6f, 2.6f, 20, false);
    m.st = S(0x3aa0c8, M_WATER, .08f);
    m.cyl({-D + 6, .9f, pool}, {-D + 6, .95f, pool}, 2.55f, 2.55f, 20);
    solid(SOL_CYL, q, {2.6f, 0, 2.6f}, 0, q.y, q.y + 1.1f, q.y + 1.1f, SF_METAL, true);
  } else if (k == 1) {
    m.st = S(0x7a6a58, M_WOOD, .8f, 0, .4f);
    m.bbox({-D + .8f, 0, 2}, {-D + 3.4f, 2.1f, 4.8f}, 4);
    roof2(m, -D + .8f, -D + 3.4f, 2, 4.8f, 2.1f, .8f, true, .2f, S(0x4a4644, M_ROOF, .95f));
    solid(SOL_BOX, Wd({-D + 2.1f, 0, 3.4f}), {1.3f, 0, 1.4f}, yaw, p.y, p.y + 2.5f, p.y + 2.5f, SF_WOOD);
  } else if (k == 2) {
    m.st = S(0xd8d8d2, M_METAL, .5f);
    for (float z : {-2.5f, 2.5f}) m.cyl({-D + 5, 0, z}, {-D + 5, 2, z}, .04f, .04f, 6, false);
    laundry(Wd({-D + 5, 1.95f, -2.5f}), Wd({-D + 5, 1.95f, 2.5f}), seed);
  }
  // fences: chain link or pickets down the side, rail-able low iron at the street
  if (r.chance(.7f)) {
    vec3 a = Wd({-D, 0, w * .5f}), b = Wd({-set, 0, w * .5f});
    fence(a, b, 1.25f);
    rail({a + vec3{0, 1.28f, 0}, b + vec3{0, 1.28f, 0}}, SF_METAL, "Chain-link Fence");
  }
  if (r.chance(.4f)) {
    m.st = S(0xf0ece2, M_PLAIN, .7f);
    float a = hz + .9f, b = w * .5f - .1f;
    m.bbox({-.35f, .25f, a}, {-.31f, .33f, b});
    m.bbox({-.35f, .68f, a}, {-.31f, .76f, b});
    for (float z = a; z < b; z += .19f) m.bbox({-.3f, .05f, z}, {-.27f, .95f, z + .11f}, 4);
    vec3 u = Wd({-.3f, .96f, a}), v = Wd({-.3f, .96f, b});
    rail({u, v}, SF_WOOD, "Picket Fence");
    solid(SOL_BOX, (u + v) * .5f, {.05f, 0, (b - a) * .5f}, yaw, p.y, p.y + .95f, p.y + .95f, SF_WOOD, true);
  }
}

// Fills a block with dwellings along all four sides. faces: bit 0 north, 1 south, 2 west, 4... east.
void Kit::homes(const Rect &t, Rect b, int id, bool fine, int faces) {
  const float D = 34, WK = 3.4f, y = NJ_Y + CURB;
  Rng r(id * 977 + 3);
  int n = 0;
  auto row = [&](float a, float c, vec3 o, vec3 d, float yaw) {
    int k = std::max(1, (int)((c - a) / 13.2f));
    float w = (c - a) / k;
    for (int i = 0; i < k; i++) {
      vec3 p = o + d * (a + (i + .5f) * w);
      vec3 mid = p - yawDir(yaw) * (D * .35f);
      int sd = id * 100 + n++;
      if (t.has(mid.x, mid.z)) lot(p, yaw, w, D, sd, fine);
    }
  };
  float x0 = b.x0 + WK, x1 = b.x1 - WK, z0 = b.z0 + WK, z1 = b.z1 - WK;
  if (faces & 1) row(x0, x1, {0, y, z0}, {1, 0, 0}, -PI / 2);
  if (faces & 2) row(x0, x1, {0, y, z1}, {1, 0, 0}, PI / 2);
  float a = z0 + (faces & 1 ? D : 0), c = z1 - (faces & 2 ? D : 0);
  if (faces & 4) row(a, c, {x0, y, 0}, {0, 0, 1}, PI);
  if (faces & 8) row(a, c, {x1, y, 0}, {0, 0, 1}, 0);
}

// Lot surface of asphalt with stalls. rows along x; cars fill a share of the stalls.
void Kit::carPark(const Rect &t, Rect b, float y, float full, int seed, bool fine, std::vector<float> rowsZ) {
  float a = std::max(b.x0, t.x0), c = std::min(b.x1, t.x1), e = std::max(b.z0, t.z0), f = std::min(b.z1, t.z1);
  if (c - a > 0 && f - e > 0) {
    MB m = mb();
    m.st = S(0x48484a, M_ASPHALT, .95f);
    m.quad({a, y + .03f, f}, {c, y + .03f, f}, {c, y + .03f, e}, {a, y + .03f, e});
  }
  Rng r(seed);
  for (size_t q = 0; q < rowsZ.size(); q++)
    for (float x = b.x0 + 2; x < b.x1 - 4.6f; x += 2.75f) {
      bool has = r.chance(full);
      unsigned tint = carTint(r);
      int kind = r.chance(.78f) ? 1 : 3;
      bool rev = r.chance(.5f);
      if (!t.has(x + 1.4f, rowsZ[q])) continue;
      if (fine) line(x, rowsZ[q] - 2.6f, x, rowsZ[q] + 2.6f, .1f, 0xe0dccf, y + .042f);
      if (has && (fine || !((int)(x * 4) & 7))) tinCar({x + 1.38f, y + .03f, rowsZ[q]}, rev ? PI / 2 : -PI / 2, kind, tint, fine);
    }
}

void Kit::poleSign(vec3 p, float yaw, float w, float h, vec4 uv, float up, bool fine) {
  MB m = mb();
  m.X = mAt(p, yaw);
  m.st = S(0x8a9092, M_METAL, .5f);
  for (float s : {-w * .3f, w * .3f}) m.cyl({s, 0, 0}, {s, up, 0}, .13f, .13f, fine ? 8 : 4, false);
  m.st = S(0x2a2c30, M_METAL, .5f);
  m.box({0, up + h * .5f, 0}, {w * .5f + .12f, h * .5f + .12f, .24f});
  decal(m, {-w * .5f, up, .25f}, {w, 0, 0}, {0, h, 0}, uv, .45f);
  decal(m, {w * .5f, up, -.25f}, {-w, 0, 0}, {0, h, 0}, uv, .45f);
  if (fine)
    for (float s : {-w * .3f, w * .3f}) {
      vec3 q = xform(m.X, {s, 0, 0});
      solid(SOL_CYL, q, {.13f, 0, .13f}, 0, p.y, p.y + up, p.y + up, SF_METAL, true);
    }
}
