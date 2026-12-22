// GRIDLOCK '02 - shells and hulls of vehicles
#include "physics/hulls.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>

#include "core/math.h"
#include "render/mesh.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"

const Feel FEEL[VK_SPORTBIKE] = {{1.02f, 1.06f, .95f, 1.0f, 1.00f, .96f, 4, 5400, 1},      {1.02f, 1.08f, .92f, 1.0f, 1.00f, .94f, 4, 5600, 1},
                                 {1.04f, 1.08f, .85f, 1.25f, 1.05f, .95f, 5, 6400, 1.15f}, {1.06f, 1.10f, .45f, 1.45f, 1.05f, .96f, 6, 8000, 1},
                                 {1.05f, 1.00f, .80f, 1.15f, 1.20f, 1.35f, 4, 6200, 1},    {.98f, 1.08f, 1.0f, .85f, .85f, .93f, 5, 5400, 1},
                                 {.96f, 1.08f, .95f, .75f, .70f, .93f, 5, 5600, 1},        {1.05f, 1.07f, .70f, 1.2f, 1.10f, 1.02f, 5, 6000, 1},
                                 {.97f, 1.10f, 1.0f, .85f, .75f, .93f, 5, 4800, 1.3f},     {.95f, 1.12f, .95f, .7f, .50f, .92f, 5, 3400, 1.7f},
                                 {.95f, 1.14f, .95f, .62f, .40f, .92f, 5, 2700, 2.0f}};

void Hull::make(int kind) {
  static const float T[VK_N][LX] = {{.60f, .66f, .97f, 1, .76f, .64f, .54f},
                                    {.60f, .66f, .97f, 1, .76f, .64f, .54f},
                                    {.80f, .98f, 1, 1, .84f, .62f, .52f},
                                    {.74f, .82f, .96f, 1, .82f, .62f, .46f},
                                    {.62f, .68f, .95f, 1, .80f, .66f, .56f},
                                    {.94f, 1, 1, 1, .86f, .66f, .60f},
                                    {.60f, .95f, 1, 1, 1, .68f, .54f},
                                    {.60f, .66f, .97f, 1, .76f, .64f, .54f},
                                    {.98f, 1, 1, 1, 1, .82f, .54f},
                                    {1, 1, 1, 1, 1, .84f, .78f},
                                    {1, 1, 1, 1, 1, 1, .98f},
                                    {.8f, .9f, .75f, .8f, .9f, 1, .8f},
                                    {.6f, .7f, .6f, .7f, .8f, 1, .8f},
                                    {.7f, .9f, .8f, .6f, .8f, 1, .8f},
                                    {.6f, .8f, .8f, .7f, .8f, 1, .8f}};
  const VehSpec &s = VEH[kind];
  vec3 h = s.half;
  float sx = 2 * h.x / (LX - 1), sy = 2 * h.y / (LY - 1), sz = 2 * h.z / (LZ - 1);
  bool tall = kind == VK_BUS || kind == VK_TRUCK || kind == VK_VAN, car = s.cls == VC_CAR;
  tuck = !car ? .5f : tall ? .97f : .84f;
  low = s.cy - h.y + (car ? .05f : 0);
  for (int i = 0; i < LX; i++) top[i] = T[kind][i];
  for (int i = 0; i < LX; i++)
    for (int j = 0; j < LY; j++)
      for (int k = 0; k < LZ; k++) {
        int n0 = (i * LY + j) * LZ + k;
        vec3 p = rest[n0] = latticeRest(s, i, j, k);
        int e = std::min(i, LX - 1 - i);
        float ty = s.cy - h.y + 2 * h.y * top[i];
        p.y = j == 0 ? low + (e == 0 && car ? .06f : 0) : lerp(low, ty, j * .5f);
        if (j == 2) p.z *= tuck;
        shape[n0] = p;
        if (e == 0 || j != 1 || k == 0 || k == LZ - 1) skin[n++] = n0;
        float cx = std::min(sx * (e == 0   ? .90f
                                  : e == 1 ? .68f
                                           : .20f),
                            e == 0 ? .95f : .62f),
              cz = k == 0 || k == LZ - 1 ? std::min(sz * .72f, .46f) : .22f, cy = j == 2 ? std::min(sy * .60f, .55f) : .16f;
        lo[n0] = {i < 3 ? -.12f : -cx, -cy, k < 2 ? -.14f : -cz};
        hi[n0] = {i > 3 ? .12f : cx, j == 0 ? .22f : j == 2 && e == 1 && !tall ? .44f : .26f, k < 2 ? cz : .14f};
        give[n0] = e == 0 ? 1 : e == 1 ? .7f : j == 2 ? .5f : .34f;
      }
  vec3 b = h * h;
  float m = s.mass;
  invI = vec3{1 / (m * (b.y + b.z) * .42f), 1 / (m * (b.x + b.z) * .30f), 1 / (m * (b.x + b.y) * .34f)};
  yield = m * 11.5f;
  R = len(h) + .15f;
}

Links::Links() {
  auto id = [](int i, int j, int k) { return (uint8_t)((i * LY + j) * LZ + k); };
  auto in = [](int i, int j, int k) { return i >= 0 && j >= 0 && k >= 0 && i < LX && j < LY && k < LZ; };
  static const int D[9][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 1, 0}, {1, -1, 0}, {1, 0, 1}, {1, 0, -1}, {0, 1, 1}, {0, 1, -1}};
  for (auto &d : D)
    for (int i = 0; i < LX; i++)
      for (int j = 0; j < LY; j++)
        for (int k = 0; k < LZ; k++)
          if (in(i + d[0], j + d[1], k + d[2]))
            l.push_back({id(i, j, k), id(i + d[0], j + d[1], k + d[2]), std::abs(d[0]) + std::abs(d[1]) + std::abs(d[2]) == 1 ? .30f : .16f});
}

void Shell::pose(Vehicle &v) {
  c = &v;
  h = &gHull[v.kind];
  X = v.fwd();
  Y = v.up();
  Z = v.right();
  O = v.p;
  G = O + Y * v.s().cgY;
  im = 1 / v.s().mass;
  vec3 d = h->invI;
  i0 = X * (d.x * X.x) + Y * (d.y * Y.x) + Z * (d.z * Z.x);
  i1 = X * (d.x * X.y) + Y * (d.y * Y.y) + Z * (d.z * Z.y);
  i2 = X * (d.x * X.z) + Y * (d.y * Y.z) + Z * (d.z * Z.z);
}

void Shell::set(Vehicle &v) {
  pose(v);
  work = bang = slide = 0;
  foe = -1;
  deep = false;
  v0 = v.v;
  move = {0, 0, 0};
  l0 = {1e9f, 1e9f, 1e9f};
  l1 = l0 * -1.f;
  lo = {1e9f, 1e9f, 1e9f};
  hi = lo * -1.f;
  bool bent = v.dent >= 0 || v.soft;
  for (int k = 0; k < h->n; k++) {
    int n = h->skin[k];
    vec3 p = world(bent ? h->shape[n] + v.d[n] : h->shape[n]);
    P[n] = p;
    lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
    hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
  }
}

float Shell::roof(float x) const {
  const VehSpec &s = c->s();
  const float u = clampf((x / s.half.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f);
  const int i = (int)u;
  return s.cy + s.half.y * (2 * lerp(h->top[i], h->top[i + 1], u - i) - 1);
}  // height of the undented body x metres ahead of its middle

// Is a point (body frame, moving at vl) inside the bent body, grown by rad? Gives the way out through the side it came in by. over, under: how far the body
// the point belongs to reaches below and above it. Out over the top or underneath the whole of that body has to go, not the point alone, or bonnets would act
// as wedges and lift the car in front (a truck at speed does climb over a car).
bool Shell::inside(vec3 l, vec3 vl, float rad, vec3 &n, float &depth, bool sides, float over, float under) const {
  const VehSpec &s = c->s();
  if (!(fabsf(l.x) <= s.half.x + rad + .15f) || fabsf(l.z) > s.half.z + rad + .15f || l.y < h->low - rad - .1f || l.y > s.cy + s.half.y + rad + .2f)
    return false;
  float u = clampf((l.x / s.half.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f);
  int i = (int)u;
  float ty = s.cy - s.half.y + 2 * s.half.y * lerp(h->top[i], h->top[i + 1], u - i), by = h->low,
        hz = s.half.z * lerp(1.f, h->tuck, sat((l.y - s.cy + s.half.y * .3f) / s.half.y)), xf = s.half.x, xr = -s.half.x, zl = -hz, zr = hz;
  if (c->dent >= 0 || c->soft) {
    xf += latticeAt(s, c->d, {s.half.x, l.y, l.z}).x;
    xr += latticeAt(s, c->d, {-s.half.x, l.y, l.z}).x;
    zr += latticeAt(s, c->d, {l.x, l.y, s.half.z}).z;
    zl += latticeAt(s, c->d, {l.x, l.y, -s.half.z}).z;
    ty += latticeAt(s, c->d, {l.x, s.cy + s.half.y, l.z}).y;
  }
  const float D[6] = {xf - l.x + rad, l.x - xr + rad, zr - l.z + rad, l.z - zl + rad, ty - l.y + rad, l.y - by + rad},
              in[6] = {-vl.x, vl.x, -vl.z, vl.z, -vl.y, vl.y};
  static const vec3 N[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}, {0, 1, 0}, {0, -1, 0}};
  float best = 1e9f;
  int b = -1;
  for (int k = 0; k < 6; k++) {
    if (D[k] <= 0) return false;
    if (sides && k > 3) continue;
    float way = k == 4 ? D[k] + over : k == 5 ? D[k] + under : D[k], q = way / (std::max(in[k], 0.f) + .5f);
    if (way > D[k] && way > .16f + .03f * std::max(in[k], 0.f)) q *= 5;
    if (q < best) {
      best = q;
      b = k;
    }
  }
  if (b < 0) return false;
  n = N[b];
  depth = D[b];
  return true;
}
