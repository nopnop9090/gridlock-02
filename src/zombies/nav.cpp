// GRIDLOCK '02 - the way to the living
#include "zombies/nav.h"

#include <algorithm>
#include <cmath>

#include "map/jersey.h"
#include "vehicles/car_solid.h"
#include "vehicles/garage.h"
#include "world/world.h"

static size_t slotOf(int x, int z) {
  const int n = ZomNav::N, a = ((x % n) + n) % n, b = ((z % n) + n) % n;
  return (size_t)b * n + a;
}

void ZomNav::reset() {
  cell.assign((size_t)N * N, Cell());
  for (Field &q : f) {
    q.d.assign((size_t)N * N, FAR);
    q.ok = false;
  }
  bin.assign(1024, {});
  busy = false;
  inBin = 0;
}

void ZomNav::look(int x, int z) {
  Cell &c = cell[slotOf(x, z)];
  c.x = x;
  c.z = z;
  c.wall = c.car = 0;
  const float X = x + .5f, Z = z + .5f, top = ref + 2.4f;
  const Ground g = W.ground(X, Z, top);
  c.y = g.y;
  if (g.surf == SF_WATER || g.y < waterY(X, Z)) c.y = waterY(X, Z) - 1.35f;
  float hi = c.y;
  bool block = false, fence = false;
  auto feel = [&](float X, float Z) {
    block = false;
    W.near(X, Z, .55f, [&](int i, const Solid &s) {
      if (s.yb < s.y0 || W.cone(s) || s.y0 > c.y + 1.7f) return false;
      float u, v;
      const float r = s.thin ? .52f : .30f;
      if (!s.local(X, Z, u, v, r)) return false;
      vec2 w;
      if (!s.push(X, Z, r, w)) return false;
      const float t = s.top(clampf(u, -s.hx, s.hx));
      if (t <= c.y + .45f) return false;
      if (t > c.y + 2.3f)
        block = true, fence |= s.thin;
      else
        hi = std::max(hi, t);
      (void)i;
      return block;
    });
  };
  feel(X, Z);
  static const float DX[] = {.32f, -.32f, 0, 0}, DZ[] = {0, 0, .32f, -.32f};
  for (int k = 0; k < 4 && block && !fence; k++) {  // a passage as wide as a man may lie beside the middle of the cell
    const float was = hi;
    hi = c.y;
    feel(X + DX[k], Z + DZ[k]);
    if (block) hi = was;
  }
  c.wall = block;
  c.y = hi;
}

void ZomNav::begin(vec3 goal) {
  Field &q = f[shown ^ 1];
  q.x0 = (int)floorf(goal.x) - N / 2;
  q.z0 = (int)floorf(goal.z) - N / 2;
  q.goal = goal;
  q.ok = false;
  std::fill(q.d.begin(), q.d.end(), FAR);
  for (auto &b : bin) b.clear();
  at = 0;
  inBin = 0;
  busy = true;
  for (int dz = -1; dz <= 1; dz++)
    for (int dx = -1; dx <= 1; dx++) {
      const int k = (N / 2 + dz) * N + N / 2 + dx;
      q.d[k] = len(vec2{(float)dx, (float)dz});
      bin[(int)(q.d[k] * 4)].push_back(k);
      inBin++;
    }
  for (Cell &c : cell) c.car = 0;
  for (const Vehicle &v : cars.v) {  // cars that stand about are climbed over, if it must be
    if (!v.on || dot(v.v, v.v) > 2 || fabsf(v.p.x - goal.x) > N / 2 || fabsf(v.p.z - goal.z) > N / 2) continue;
    const VehSpec &s = v.s();
    const vec3 a = flat(v.fwd()), b = flat(v.right());
    for (float i = -s.half.x; i <= s.half.x + .01f; i += .8f)
      for (float k = -s.half.z; k <= s.half.z + .01f; k += .6f) {
        const vec3 p = v.p + a * i + b * k;
        const int x = (int)floorf(p.x), z = (int)floorf(p.z);
        Cell &c = cell[slotOf(x, z)];
        if (c.x == x && c.z == z) c.car = s.cls == VC_CAR ? 2 : 1;
      }
  }
}

void ZomNav::flood(int n) {
  Field &q = f[shown ^ 1];
  static const int DX[] = {1, -1, 0, 0, 1, 1, -1, -1}, DZ[] = {0, 0, 1, -1, 1, -1, 1, -1};
  while (inBin && n > 0) {
    while (at < (int)bin.size() && bin[at].empty()) at++;
    if (at >= (int)bin.size()) break;
    const int k = bin[at].back();
    bin[at].pop_back();
    inBin--;
    if ((int)(q.d[k] * 4) < at) continue;  // reached on a shorter way since
    n--;
    const int i = k % N, j = k / N;
    const Cell &a = cell[slotOf(q.x0 + i, q.z0 + j)];
    bool side[4] = {};
    for (int e = 0; e < 8; e++) {
      const int u = i + DX[e], v = j + DZ[e];
      if (u < 0 || v < 0 || u >= N || v >= N) continue;
      const Cell &c = cell[slotOf(q.x0 + u, q.z0 + v)];
      if (c.x != q.x0 + u || c.z != q.z0 + v || c.wall) continue;
      const float up = a.y - c.y;  // they walk from c to a
      if (up > 2.3f || up < -5.5f) continue;
      if (e < 4) side[e] = up < .5f && up > -.7f;
      else if (!(side[DX[e] > 0 ? 0 : 1] && side[DZ[e] > 0 ? 2 : 3]) ) continue;  // not around the corner of a wall
      const float cost = (e < 4 ? 1.f : 1.414f) + (up > 1.3f ? 9.f : up > .5f ? 4.f : up < -.7f ? 1.5f : 0.f) + 2.5f * c.car, d = q.d[k] + cost;
      const int t = v * N + u;
      if (d < q.d[t] - .01f && d < bin.size() * .25f - 1) {
        q.d[t] = d;
        bin[(int)(d * 4)].push_back(t);
        inBin++;
      }
    }
  }
  if (!inBin || at >= (int)bin.size()) {
    q.ok = true;
    shown ^= 1;
    busy = false;
  }
}

void ZomNav::step(vec3 goal, float) {
  if (cell.empty()) reset();
  ref = goal.y;
  const int gx = (int)floorf(goal.x) - N / 2, gz = (int)floorf(goal.z) - N / 2;
  for (int k = 0, left = 70; k < 1500 && left > 0; k++) {  // first what is not known yet, and all the time a few old ones again
    const int i = scan % N, j = scan / N, x = gx + i, z = gz + j;
    scan = (scan + 1) % (N * N);
    const Cell &c = cell[slotOf(x, z)];
    if (c.x == x && c.z == z && (++fresh & 63)) continue;
    look(x, z);
    left--;
  }
  if (busy)
    flood(700);
  else
    begin(goal);
}

vec3 ZomNav::way(vec3 p, float &d, float &up) const {
  d = FAR;
  up = 0;
  const Field &q = f[shown];
  if (!q.ok) return {};
  const int i = (int)floorf(p.x) - q.x0, j = (int)floorf(p.z) - q.z0;
  if (i < 1 || j < 1 || i >= N - 1 || j >= N - 1) return {};
  float best = q.d[(size_t)j * N + i], own = best;
  int bu = 0, bv = 0;
  for (int v = -1; v <= 1; v++)
    for (int u = -1; u <= 1; u++) {
      const float e = q.d[(size_t)(j + v) * N + i + u];
      if (e >= FAR || (!u && !v)) continue;
      const float w = u && v ? e + .42f : e;
      if (w < best) {
        best = w;
        bu = u;
        bv = v;
      }
    }
  d = own < FAR ? own : best;
  if (best >= FAR || (!bu && !bv)) return {};
  const Cell &a = cell[slotOf(q.x0 + i, q.z0 + j)], &c = cell[slotOf(q.x0 + i + bu, q.z0 + j + bv)];
  up = c.y - a.y;
  // one step further, for a smoother line
  int bi = i + bu, bj = j + bv, cu = bu, cv = bv;
  if (bi > 0 && bj > 0 && bi < N - 1 && bj < N - 1) {
    float b2 = q.d[(size_t)bj * N + bi];
    cu = cv = 0;
    for (int v = -1; v <= 1; v++)
      for (int u = -1; u <= 1; u++) {
        const float e = q.d[(size_t)(bj + v) * N + bi + u];
        if (e < b2) {
          b2 = e;
          cu = u;
          cv = v;
        }
      }
  }
  const vec3 to{q.x0 + i + bu + .5f, 0, q.z0 + j + bv + .5f}, t2 = to + vec3{(float)cu, 0, (float)cv} * .5f;
  return norm(flat(t2 - p) + vec3{1e-4f, 0, 0});
}

bool ZomNav::open(vec3 p) const {
  const int x = (int)floorf(p.x), z = (int)floorf(p.z);
  if (cell.empty()) return false;
  const Cell &c = cell[slotOf(x, z)];
  return c.x == x && c.z == z && !c.wall;
}
