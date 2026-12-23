// GRIDLOCK '02 - the road network as a driver sees it
#include "ai/streets.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "core/math.h"
#include "map/layout.h"
#include "map/roads.h"
#include "world/world.h"
#include "game/snapshot.h"

// Can things appear or vanish at p without the player noticing? near: never closer than this.
bool unseen(vec3 p, float near) {
  vec3 e = hero.p + vec3{0, 2.2f, 0} - norm(flat(hero.look)) * 5.f, d = p + vec3{0, 1, 0} - e;
  float l = len(d);
  if (l < near) return false;
  if (l > 260 || dot(flat(d) / l, norm(flat(hero.look))) < .35f) return true;
  return !W.clear(e, p + vec3{0, 1.2f, 0}) && !W.clear(e, p + vec3{0, 3, 0});
}

void Streets::init() {
  if (!way.empty()) return;
  auto add = [&](std::vector<vec3> p, float hw, float spd, int a, int b, bool f, bool k, bool split) {
    Way w;
    w.p = std::move(p);
    w.d = {0};
    for (size_t i = 1; i < w.p.size(); i++) w.d.push_back(w.d.back() + len(w.p[i] - w.p[i - 1]));
    w.len = w.d.back();
    w.hw = hw;
    w.spd = spd;
    w.n0 = a;
    w.n1 = b;
    w.law[0] = f;
    w.law[1] = k;
    w.split = split;
    way.push_back(w);
  };
  for (const Road &r : gMap.road)
    add(r.p, r.hw, r.spd, r.n0, r.n1, !r.fwd.empty(), !r.back.empty(), !r.fwd.empty() && !r.back.empty() && (r.kind == RK_AVENUE || r.kind == RK_BRIDGE));
  {
    int a = gMap.grid[A10][47], b = gMap.grid[A9][47];
    add({gMap.node[a].p, gMap.node[b].p}, 5, 7, a, b, true, true, false);
  }  // the last one is the skaters' block, closed to traffic but open to a determined driver
  out.resize(gMap.node.size());
  for (int i = 0; i < (int)way.size(); i++) {
    out[way[i].n0].push_back(2 * i);
    out[way[i].n1].push_back(2 * i + 1);
  }
}

vec3 Streets::at(int leg, float s, vec3 *dir) const {
  const Way &w = way[leg >> 1];
  bool b = leg & 1;
  float u = clampf(b ? w.len - s : s, 0, w.len);
  size_t k = 1;
  while (k + 1 < w.p.size() && w.d[k] < u) k++;
  vec3 e = w.p[k] - w.p[k - 1];
  float l = std::max(1e-4f, w.d[k] - w.d[k - 1]);
  if (dir) *dir = norm(b ? -e : e);
  return w.p[k - 1] + e * ((u - w.d[k - 1]) / l);
}

// The road nearest to a point and how far along it, whatever the distance.
int Streets::nearest(vec3 p, float &s) const {
  auto on = [&](int i, float &u) {
    const Way &w = way[i];
    float bd = 1e9f;
    for (size_t k = 1; k < w.p.size(); k++) {
      vec3 e = w.p[k] - w.p[k - 1];
      float t = sat(dot(p - w.p[k - 1], e) / std::max(dot(e, e), 1e-4f)), d = len(p - w.p[k - 1] - e * t);
      if (d < bd) {
        bd = d;
        u = w.d[k - 1] + (w.d[k] - w.d[k - 1]) * t;
      }
    }
    return bd;
  };
  float u = 0;
  int l = gMap.nearest(p, nullptr, {0, 0, 0}, true, 40);
  if (l >= 0) {
    const Lane &q = gMap.lane[l];
    if (!q.link) {
      on(q.road, u);
      s = u;
      return q.road;
    }
    int b = -1;
    float bd = 1e9f;
    for (int n : out[q.n0]) {
      float d = on(n >> 1, u);
      if (d < bd) {
        bd = d;
        b = n >> 1;
        s = u;
      }
    }
    return b;
  }
  int b = -1;
  float bd = 1e9f;
  for (int i = 0; i < (int)way.size(); i++) {
    float d = on(i, u);
    if (d < bd) {
      bd = d;
      b = i;
      s = u;
    }
  }
  return b;
}

// Quickest way from a to b for someone heading along head: turn: seconds it costs to turn round. Gives the legs in order, and how far along the first and
// last one it starts and ends.
bool Streets::find(vec3 a, vec3 head, vec3 b, std::vector<int> &leg, float &s0, float &s1, float turn) {
  init();
  leg.clear();
  float sa = 0, sb = 0;
  int ra = nearest(a, sa), rb = nearest(b, sb);
  if (ra < 0 || rb < 0) return false;
  best.assign(way.size() * 2, 1e9f);
  from.assign(way.size() * 2, -1);
  typedef std::pair<float, int> Q;
  static std::vector<Q> h;
  h.clear();
  auto speed = [&](int l) {
    const Way &w = way[l >> 1];
    return w.spd * 1.5f * (w.law[l & 1] ? 1 : .8f);
  };
  auto bend = [&](vec3 u, vec3 v) {
    float c = dot(flat(u), flat(v));
    return c > .8f ? 0.f : c > -.5f ? 2.2f : 7.f;
  };
  float goal = 1e9f;
  int last = -1;
  auto far = [&](int l) {
    if (!way[rb].split) return 0.f;
    vec3 d, p = at(l, l & 1 ? way[rb].len - sb : sb, &d);
    return cross(flat(d), flat(b - p)).y > 1 ? 25.f : 0.f;
  };
  auto reach = [&](int l, float c, int f) {
    if (l >> 1 != rb) return;
    float t = c + far(l) + (l & 1 ? way[rb].len - sb : sb) / speed(l);
    if (t < goal) {
      goal = t;
      last = f;
      s1 = l & 1 ? way[rb].len - sb : sb;
      tail = l;
    }
  };
  auto put = [&](int l, float c, int f) {
    if (c < best[l]) {
      best[l] = c;
      from[l] = f;
      h.push_back({-c, l});
      std::push_heap(h.begin(), h.end());
    }
  };
  const Way &w = way[ra];
  int node = -1;
  for (int n : {w.n0, w.n1}) {
    const Junction &j = gMap.node[n];
    if (fabsf(a.x - j.p.x) < j.rx + 2 && fabsf(a.z - j.p.z) < j.rz + 2 && fabsf(a.y - j.p.y) < 4) node = n;
  }
  if (node >= 0) {
    for (int l : out[node]) {
      vec3 d;
      at(l, 0, &d);
      float c = bend(head, d);
      reach(l, c, -1);
      put(l, c + way[l >> 1].len / speed(l), -1);
    }
    s0 = 0;
  } else
    for (int k = 0; k < 2; k++) {
      int l = 2 * ra + k;
      vec3 d;
      float s = k ? w.len - sa : sa;
      at(l, s, &d);
      float c = dot(d, head) < -.3f ? (w.split ? 25.f : turn) : 0, to = k ? w.len - sb : sb;
      if (ra == rb && to >= s) {
        float t = c + far(l) + (to - s) / speed(l);
        if (t < goal) {
          goal = t;
          last = -1;
          tail = l;
          s1 = to;
        }
      }
      put(l, c + (w.len - s) / speed(l), -1);
    }
  while (!h.empty()) {
    std::pop_heap(h.begin(), h.end());
    float c = -h.back().first;
    int l = h.back().second;
    h.pop_back();
    if (c > best[l]) continue;
    if (c >= goal) break;
    vec3 u, v;
    at(l, way[l >> 1].len, &u);
    for (int n : out[end(l)]) {
      if (n >> 1 == l >> 1 && !way[l >> 1].split && out[end(l)].size() > 1) continue;
      at(n, 0, &v);
      float t = c + bend(u, v);
      reach(n, t, l);
      put(n, t + way[n >> 1].len / speed(n), l);
    }
  }
  if (goal > 1e8f) return false;
  leg.push_back(tail);
  for (int l = last; l >= 0 && leg.size() < 400; l = from[l]) leg.push_back(l);
  std::reverse(leg.begin(), leg.end());
  if (node < 0) s0 = leg[0] & 1 ? w.len - sa : sa;
  return true;
}
