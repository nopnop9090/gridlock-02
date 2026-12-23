// GRIDLOCK '02 - roads, lanes, crossings and signals
#include "map/roads.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <utility>
#include <vector>

#include "core/math.h"
#include "map/layout.h"
#include "map/blocks.h"

void RoadMap::seal(Lane &l) {
  l.d.assign(l.p.size(), 0);
  for (size_t k = 1; k < l.p.size(); k++) l.d[k] = l.d[k - 1] + len(l.p[k] - l.p[k - 1]);
  l.len = l.d.back();
}

vec3 RoadMap::at(int id, float s, vec3 *dir) const {
  const Lane &l = lane[id];
  s = clampf(s, 0, l.len);
  size_t k = 1;
  while (k + 1 < l.p.size() && l.d[k] < s) k++;
  vec3 e = l.p[k] - l.p[k - 1];
  float L = l.d[k] - l.d[k - 1];
  if (dir) *dir = norm(e);
  return l.p[k - 1] + e * (L > 1e-4f ? (s - l.d[k - 1]) / L : 0);
}

// Nearest lane to a point; dir (optional) prefers lanes heading that way. Links are skipped unless asked for.
int RoadMap::nearest(vec3 p, float *s, vec3 dir, bool links, float maxD) const {
  int best = -1;
  float bd = maxD, bs = 0;
  for (int dz = -1; dz <= 1; dz++)
    for (int dx = -1; dx <= 1; dx++) {
      int b = binOf(p.x + dx * BIN, p.z + dz * BIN);
      if (b < 0) continue;
      for (int id : bin[b]) {
        const Lane &l = lane[id];
        if (l.link && !links) continue;
        for (size_t k = 1; k < l.p.size(); k++) {
          vec3 e = l.p[k] - l.p[k - 1];
          float L2 = dot(e, e);
          if (L2 < 1e-6f) continue;
          float t = sat(dot(p - l.p[k - 1], e) / L2);
          float d = len(p - (l.p[k - 1] + e * t));
          if (dot(dir, dir) > 0 && dot(norm(e), dir) < .2f) d += 14;
          if (d < bd) {
            bd = d;
            best = id;
            bs = l.d[k - 1] + sqrtf(L2) * t;
          }
        }
      }
    }
  if (s) *s = bs;
  return best;
}

// Lanes passing within r of a point.
void RoadMap::around(vec3 p, float r, std::vector<int> &out, bool links) const {
  static std::vector<uint32_t> seen;
  static uint32_t stamp = 0;
  seen.resize(lane.size(), 0);
  stamp++;
  out.clear();
  int a0 = (int)floorf((p.x - r - MAP_X0) / BIN), a1 = (int)floorf((p.x + r - MAP_X0) / BIN), b0 = (int)floorf((p.z - r - MAP_Z0) / BIN),
      b1 = (int)floorf((p.z + r - MAP_Z0) / BIN);
  for (int b = std::max(0, b0); b <= std::min(BZ - 1, b1); b++)
    for (int a = std::max(0, a0); a <= std::min(BX - 1, a1); a++)
      for (int id : bin[b * BX + a])
        if (seen[id] != stamp && (links || !lane[id].link)) {
          seen[id] = stamp;
          out.push_back(id);
        }
}

// ---- signals: a 44 s cycle, avenues first, set off along each avenue the way it runs, so a platoon can ride the greens ----
Signal RoadMap::light(int nd, int phase, float t) const {
  const Junction &j = node[nd];
  if (!j.signal) return SG_GREEN;
  float q = fmodf(t + j.off, CYCLE);
  if (q < 0) q += CYCLE;
  if (phase == 1) q -= G_AV + YEL + ALLRED;
  if (q < 0) return SG_RED;
  float g = phase ? G_ST : G_AV;
  return q < g ? SG_GREEN : q < g + YEL ? SG_YELLOW : SG_RED;
}

int RoadMap::addNode(vec3 p, float rx, float rz, bool sig) {
  Junction j;
  j.p = p;
  j.rx = rx;
  j.rz = rz;
  j.signal = sig;
  j.off = p.z / 13.f + (fabsf(p.x) > 1200 ? 9 : 0);
  node.push_back(j);
  return (int)node.size() - 1;
}

// Lays a stretch of road between two junctions and its lanes, trimmed back to the stop lines.
void RoadMap::addRoad(const char *name, RoadKind k, std::vector<vec3> p, float hw, std::vector<float> fwd, std::vector<float> back, float spd, int a, int b) {
  Road r{name, k, std::move(p), hw, std::move(fwd), std::move(back), spd, a, b};
  int id = (int)road.size();
  road.push_back(r);
  const Road &q = road.back();
  auto trim = [&](std::vector<vec3> v, int na, int nb) {
    auto cut = [&](std::vector<vec3> &w, int nd) {
      const Junction &j = node[nd];
      while (w.size() > 2 && fabsf(w[1].x - j.p.x) < j.rx + 4 && fabsf(w[1].z - j.p.z) < j.rz + 4) w.erase(w.begin());
      vec3 d = w[1] - w[0];
      float L = len(d);
      d = d / L;
      float t = std::min(fabsf(d.x) > .01f ? (j.rx + 4.2f) / fabsf(d.x) : 1e9f, fabsf(d.z) > .01f ? (j.rz + 4.2f) / fabsf(d.z) : 1e9f);
      w[0] += d * std::min(t, L * .45f);
    };
    cut(v, na);
    std::reverse(v.begin(), v.end());
    cut(v, nb);
    std::reverse(v.begin(), v.end());
    return v;
  };
  for (int s = 0; s < 2; s++) {
    const auto &of = s ? q.back : q.fwd;
    std::vector<vec3> c = q.p;
    int na = a, nb = b;
    if (s) {
      std::reverse(c.begin(), c.end());
      std::swap(na, nb);
    }
    int first = (int)lane.size();
    for (size_t k2 = 0; k2 < of.size(); k2++) {
      Lane l;
      l.road = id;
      l.idx = (int)k2;
      l.n0 = na;
      l.n1 = nb;
      l.spd = spd;
      std::vector<vec3> v = c;
      for (size_t m = 0; m < c.size(); m++) {
        vec3 d = norm(flat(c[std::min(m + 1, c.size() - 1)] - c[m ? m - 1 : 0]));
        v[m] = c[m] + vec3{-d.z, 0, d.x} * of[k2];
      }
      std::vector<vec3> t = trim(v, na, nb);
      std::vector<vec3> fine;
      for (size_t m = 0; m + 1 < t.size(); m++) {
        vec3 e = t[m + 1] - t[m];
        int n = std::max(1, (int)(len(e) / 24));
        for (int z = 0; z < n; z++) fine.push_back(t[m] + e * ((float)z / n));
      }
      fine.push_back(t.back());
      l.p = fine;
      vec3 d = norm(flat(t.back() - t[t.size() - 2]));
      l.phase = fabsf(d.z) >= fabsf(d.x) ? 0 : 1;
      seal(l);
      if (k2) {
        l.left = first + (int)k2 - 1;
        lane[first + k2 - 1].right = first + (int)k2;
      }
      node[na].out.push_back((int)lane.size());
      node[nb].in.push_back((int)lane.size());
      lane.push_back(l);
    }
  }
}

// Fastest way by car from a to b as points along the lanes, ends included. A few milliseconds: ask when the goal changes or every second or so, not every
// tick. Empty when there is none.
std::vector<vec3> RoadMap::route(vec3 a, vec3 b, vec3 heading) const {
  float sa = 0, sb = 0;
  int la = nearest(a, &sa, heading, true, 60), lb = nearest(b, &sb, {0, 0, 0}, false, 60);
  std::vector<vec3> out;
  if (la < 0) la = nearest(a, &sa, {0, 0, 0}, true, 90);
  if (la < 0 || lb < 0) return out;
  std::vector<float> best(lane.size(), 1e9f);
  std::vector<int> from(lane.size(), -1);
  typedef std::pair<float, int> Q;
  std::vector<Q> h;
  auto push = [&](float c, int id) {
    h.push_back({-c, id});
    std::push_heap(h.begin(), h.end());
  };
  auto cost = [&](int id) {
    const Lane &l = lane[id];
    return l.len / std::max(4.f, l.spd) + (l.link ? 1.f + (l.turn == 2 ? 9 : l.turn != 0) : 0);
  };
  bool direct = la == lb && sb >= sa;
  if (!direct) {
    best[la] = 0;
    push(0, la);
    while (!h.empty()) {
      std::pop_heap(h.begin(), h.end());
      float c = h.back().first;
      int id = h.back().second;
      h.pop_back();
      if (-c > best[id]) continue;
      if (id == lb && id != la) break;
      auto relax = [&](int n, float w) {
        if (n < 0) return;
        float d = -c + w;
        if (d < best[n] || (n == lb && n == la && from[n] < 0 && d > 0)) {
          best[n] = n == la ? best[n] : d;
          from[n] = id;
          if (n != la) push(d, n);
        }
      };
      for (int n : lane[id].next) relax(n, cost(id));
      if (!lane[id].link) {
        relax(lane[id].left, 1.5f);
        relax(lane[id].right, 1.5f);
      }
    }
    if (from[lb] < 0) return out;
  }
  std::vector<int> ids{lb};
  if (!direct)
    for (int id = from[lb]; id >= 0 && ids.size() < 4000; id = from[id]) {
      ids.push_back(id);
      if (id == la) break;
    }
  std::reverse(ids.begin(), ids.end());
  out.push_back(a);
  for (size_t k = 0; k < ids.size(); k++) {
    const Lane &l = lane[ids[k]];
    bool side = k + 1 < ids.size() && (ids[k + 1] == l.left || ids[k + 1] == l.right);
    float s0 = k ? 0 : sa, s1 = ids[k] == lb && k + 1 == ids.size() ? sb : l.len;
    if (side) s1 = std::max(s0, l.len * .4f);
    for (size_t j = 0; j < l.p.size(); j++)
      if (l.d[j] >= s0 && l.d[j] <= s1) out.push_back(l.p[j]);
  }
  out.push_back(b);
  return out;
}

void RoadMap::link(int a, int b, int nd, int turn) {
  Lane l;
  l.link = true;
  l.turn = turn;
  l.n0 = l.n1 = nd;
  l.road = lane[b].road;
  l.phase = lane[a].phase;
  l.idx = lane[b].idx;
  l.spd = turn == 0 ? lane[a].spd : turn == 2 ? 4.f : 6.5f;
  vec3 p0 = lane[a].p.back(), p1 = lane[b].p[0], d0 = norm(p0 - lane[a].p[lane[a].p.size() - 2]), d1 = norm(lane[b].p[1] - p1);
  float L = len(p1 - p0), k = turn == 0 ? L * .33f : L * .52f;
  if (turn == 2) {  // the end of a road: swing out to the right, then round in a circle a real car can follow
    vec3 n{-d0.z, 0, d0.x}, mid = (p0 + p1) * .5f;
    float R = std::max(4.9f, L * .5f), F = std::max(6.f, dot(node[nd].p - mid, d0) - 2);
    vec3 c = mid + d0 * F, A = c + n * R, B = c - n * R;
    auto curve = [&](vec3 a, vec3 e, vec3 da, vec3 de, int m, int first) {
      float h = len(e - a) * .4f;
      for (int i = first; i <= m; i++) {
        float t = (float)i / m, u = 1 - t;
        l.p.push_back(a * (u * u * u) + (a + da * h) * (3 * u * u * t) + (e - de * h) * (3 * u * t * t) + e * (t * t * t));
      }
    };
    curve(p0, A, d0, d0, 6, 0);
    for (int i = 1; i < 10; i++) {
      float a = PI * i / 10;
      l.p.push_back(c + n * (cosf(a) * R) + d0 * (sinf(a) * R));
    }
    curve(B, p1, d0 * -1.f, d1, 6, 0);
    seal(l);
    l.next = {b};
    lane[a].next.push_back((int)lane.size());
    lane.push_back(l);
    return;
  }
  const vec3 rc{264, 0, -912};
  if (len(node[nd].p - rc) < 1) {  // the rotary: everybody goes counter-clockwise round the column
    auto ang = [&](vec3 p) { return atan2f(p.z - rc.z, p.x - rc.x); };
    float a0 = ang(p0), sw = a0 - ang(p1), ring = l.idx == 0 ? 6.3f : 8.9f;  // between the column and the crossings, off both
    while (sw <= 0) sw += TAU;
    l.spd = 6.5f;
    const float in = std::min(.6f, sw * .3f), a1 = a0 - in, a2 = a0 - sw + in;
    auto at = [&](float a) { return rc + vec3{cosf(a), 0, sinf(a)} * ring; };
    auto way = [](float a) { return vec3{sinf(a), 0, -cosf(a)}; };
    auto bend = [&](vec3 p, vec3 q, vec3 dp, vec3 dq) {
      const float h = len(q - p) * .38f;
      for (int i = 0; i < 6; i++) {
        const float t = i / 6.f, u = 1 - t;
        l.p.push_back(p * (u * u * u) + (p + dp * h) * (3 * u * u * t) + (q - dq * h) * (3 * u * t * t) + q * (t * t * t));
      }
    };  // curve in, round, curve out
    bend(p0, at(a1), d0, way(a1));
    for (int i = 0, m = std::max(1, (int)((a1 - a2) / .25f)); i < m; i++) l.p.push_back(at(a1 + (a2 - a1) * i / m));
    bend(at(a2), p1, way(a2), d1);
    l.p.push_back(p1);
    seal(l);
    l.next = {b};
    lane[a].next.push_back((int)lane.size());
    lane.push_back(l);
    return;
  }
  int n = turn == 0 ? 3 : 9;
  for (int i = 0; i <= n; i++) {
    float t = (float)i / n, u = 1 - t;
    l.p.push_back(p0 * (u * u * u) + (p0 + d0 * k) * (3 * u * u * t) + (p1 - d1 * k) * (3 * u * t * t) + p1 * (t * t * t));
    if (nd == join && fabsf(l.p.back().z - BR_Z) < BR_HW + 4) l.p.back().y = bridgeY(l.p.back().x);
  }
  seal(l);
  l.next = {b};
  lane[a].next.push_back((int)lane.size());
  lane.push_back(l);
}

void RoadMap::connect() {  // allowed movements across every junction
  for (int nd = 0; nd < (int)node.size(); nd++)
    for (int a : std::vector<int>(node[nd].in)) {
      struct C {
        int b, turn;
      };
      std::vector<C> c;
      vec3 da;
      at(a, lane[a].len, &da);
      int na = (int)(lane[a].right < 0), nl = (int)(lane[a].left < 0);
      for (int b : node[nd].out) {
        vec3 db;
        at(b, 0, &db);
        float ang = atan2f(da.x * db.z - da.z * db.x, dot(flat(da), flat(db)));
        if (road[lane[b].road].n0 == road[lane[a].road].n0 && lane[b].road == lane[a].road) {
          c.push_back({b, 2});
          continue;
        }
        int t = fabsf(ang) < .62f ? 0 : ang > 0 ? 1 : -1;
        if (fabsf(ang) > 2.8f) t = 2;
        if (nd == join && ((t != 0 && t != 1) || road[lane[a].road].hw + road[lane[b].road].hw < BR_HW)) continue;
        c.push_back({b, t});
      }
      for (int pass = 0; pass < 3 && lane[a].next.empty(); pass++)
        for (auto &q : c) {
          const Lane &lb = lane[q.b];
          bool ok = q.turn == 0    ? (lb.idx == lane[a].idx || (lane[a].idx > lb.idx && lb.right < 0))
                    : q.turn == 1  ? na && lb.right < 0
                    : q.turn == -1 ? nl && lb.left < 0
                                   : false;
          vec3 pa = lane[a].p.back();
          const RoadKind ka = road[lane[a].road].kind, kb = road[lb.road].kind;
          if (q.turn == 0 && ka != kb && (ka == RK_BROADWAY || kb == RK_BROADWAY)) {
            vec3 dv = da;
            if (kb != RK_BROADWAY) at(q.b, 0, &dv);
            const bool rt = dot(lb.p[0] - pa, vec3{-dv.z, 0, dv.x}) > 0;
            ok = kb == RK_BROADWAY ? (rt ? na : nl) : (rt ? lb.left : lb.right) < 0;
          }
          ok &= dot(lb.p[0] - pa, da) > 1.5f;  // from Broadway to the avenue beside it, or back, by the lanes next to each other, so that nobody cuts across
          if (pass == 1) ok = q.turn != 2 && (q.turn == 1 ? lb.right < 0 : q.turn == -1 ? lb.left < 0 : lb.right < 0);
          if (pass == 2) ok = q.turn == 2 && lb.left < 0;
          if (ok) link(a, q.b, nd, q.turn);
        }
    }
}

void RoadMap::build() {
  for (auto &g : grid)
    for (int &v : g) v = -1;
  for (int i = 0; i < AV_N; i++)
    for (int n = ST_LO; n <= ST_HI; n++) {
      if (n == ST_HI && i > A8 && i < A5) continue;
      grid[i][n] = addNode({avX(i), 0, stZ(n)}, avHW(i), stHW(n), !(n == 57 && i < A10));
      if (avDir(i) < 0) node[grid[i][n]].off = -stZ(n) / 13.f;
    }
  std::vector<int> bw(ST_HI + 1, -1);
  for (int n = 34; n <= 59; n++) {
    float x = bwayX(stZ(n));
    int near = -1;
    for (int i = 0; i < AV_N; i++)
      if (fabsf(x - avX(i)) < 27) near = i;
    bw[n] = near >= 0 ? grid[near][n] : addNode({x, 0, stZ(n)}, BWAY_HW + 1, stHW(n), true);
    if (near < 0) node[bw[n]].off = -stZ(n) / 13.f;
  }
  const std::vector<float> one3 = {-3.5f, 0, 3.5f}, two2 = {-1.8f, 1.8f};
  for (int i = 0; i < AV_N; i++)
    for (int n = ST_LO; n < ST_HI; n++) {
      int s = grid[i][n], u = grid[i][n + 1];
      if (s < 0 || u < 0) continue;
      vec3 a = node[s].p, b = node[u].p;
      int d = avDir(i);
      float v = i == A12 ? 19.f : 13.5f;
      if (d == 0) {
        std::vector<float> o = i == A12 ? std::vector<float>{3.1f, 6.6f, 10.1f} : std::vector<float>{3.3f, 6.7f};
        addRoad(AV_NAME[i], RK_AVENUE, {a, b}, avHW(i), o, o, v, s, u);
      } else if (d > 0)
        addRoad(AV_NAME[i], RK_AVENUE, {a, b}, avHW(i), one3, {}, v, s, u);
      else
        addRoad(AV_NAME[i], RK_AVENUE, {b, a}, avHW(i), one3, {}, v, u, s);
    }
  static char names[ST_HI + 1][16];
  for (int n = ST_LO; n <= ST_HI; n++) {
    snprintf(names[n], 16, "%d ST", n);
    std::vector<std::pair<float, int>> k;
    for (int i = 0; i < AV_N; i++)
      if (grid[i][n] >= 0) k.push_back({avX(i), grid[i][n]});
    if (n <= 59 && n >= 34 && bw[n] >= 0) {
      bool own = true;
      for (auto &q : k) own &= q.second != bw[n];
      if (own) k.push_back({node[bw[n]].p.x, bw[n]});
    }
    std::sort(k.begin(), k.end());
    for (size_t q = 0; q + 1 < k.size(); q++) {
      float x0 = k[q].first, x1 = k[q + 1].first;
      if ((n == 47 && x0 == avX(A10)) || (n == 41 && x0 == avX(A6))) continue;
      if (n == 57 && x1 <= avX(A10) + 1) continue;
      if (x1 - x0 > AV_P + 1) continue;
      vec3 a = node[k[q].second].p, b = node[k[q + 1].second].p;
      int d = stDir(n);
      float hw = stHW(n), v = hw > 7 ? 13.f : 10.f;
      if (d == 0) {
        std::vector<float> o = hw > 7 ? std::vector<float>{1.9f, 5.2f} : std::vector<float>{1.8f};
        addRoad(names[n], RK_STREET, {a, b}, hw, o, o, v, k[q].second, k[q + 1].second);
      } else if (d > 0)
        addRoad(names[n], RK_STREET, {a, b}, hw, two2, {}, v, k[q].second, k[q + 1].second);
      else
        addRoad(names[n], RK_STREET, {b, a}, hw, two2, {}, v, k[q + 1].second, k[q].second);
    }
  }
  for (int n = 59; n > 34; n--) {
    int a = bw[n], b = bw[n - 1];
    if (a < 0 || b < 0 || a == b) continue;
    vec3 pa = node[a].p, pb = node[b].p;
    auto snap = [&](int nd, float z) {
      return vec3{bwayX(z), 0, z};
      (void)nd;
    };
    addRoad("BROADWAY", RK_BROADWAY, {snap(a, pa.z), snap(b, pb.z)}, BWAY_HW, {-1.9f, 1.9f}, {}, 11.f, a, b);
  }
  // the crossing and New Jersey
  int nj[3][10];
  for (int i = 0; i < 3; i++)
    for (int k = 0; k < 10; k++)
      nj[i][k] = addNode({NJ_AV[i], NJ_Y, NJ_ST[k]}, NJ_HW + 1, i < 2 && k == 2 ? BR_HW + 1 : NJ_HW + 1,
                         (i == 0 && (k == 2 || k == 8)) || (i == 1 && k == 2) || (i == 2 && (k == 2 || k == 5)));
  const std::vector<float> three = {2.1f, 5.2f, 8.3f}, one = {1.9f};
  join = addNode({BR_JOIN.x, bridgeY(BR_JOIN.x), BR_Z}, 13, BR_HW, false);
  std::vector<vec3> dk, dw;
  for (float x = avX(A10); x > BR_JOIN.x + 1; x -= 20) dk.push_back({x, bridgeY(x), BR_Z});
  dk.push_back(node[join].p);
  for (float x = BR_JOIN.x; x > NJ_AV[0]; x -= 20) dw.push_back({x, bridgeY(x), BR_Z});
  dw.push_back({NJ_AV[0], NJ_Y, BR_Z});
  addRoad("HUDSON BRIDGE", RK_BRIDGE, dk, BR_HW, three, three, 24.f, grid[A10][57], join);
  addRoad("HUDSON BRIDGE", RK_BRIDGE, dw, BR_HW, three, three, 24.f, join, nj[0][2]);
  int fork = addNode(RAMP_FORK, 9, 9, false);
  addRoad("WEST SIDE RAMP", RK_BRIDGE, rampUp(), RAMP_HW, one, one, 13.f, grid[A12][52], fork);
  addRoad("WEST SIDE RAMP", RK_BRIDGE, rampOff(), SPUR_HW, {0}, {}, 12.f, join, fork);
  addRoad("BRIDGE RAMP", RK_BRIDGE, rampOn(), SPUR_HW, {0}, {}, 12.f, fork, join);
  for (int i = 0; i < 3; i++)
    for (int k = 0; k + 1 < 10; k++)
      addRoad(NJ_AV_NAME[i], RK_JERSEY, {node[nj[i][k]].p, node[nj[i][k + 1]].p}, NJ_HW, one, one, 13.f, nj[i][k], nj[i][k + 1]);
  static const char *NS[10] = {"PLEASANT AV", "HIGHWOOD AV", "BRIDGE PLAZA", "HIGHPOINT AV", "DUER PL",
                               "LIBERTY PL",  "OAK ST",      "MAPLE ST",     "PERSHING RD",  "EDGEWATER ST"};
  for (int k = 0; k < 10; k++)
    for (int i = 0; i < 2; i++) {
      bool toll = k == 2 && i == 0;
      std::vector<float> o = toll ? std::vector<float>{8.8f, 14.2f} : one;
      addRoad(NS[k], RK_JERSEY, {node[nj[i][k]].p, node[nj[i + 1][k]].p}, toll ? TOLL_HW : NJ_HW, o, o, 12.f, nj[i][k], nj[i + 1][k]);
    }
  int r0 = addNode({RIVER_RD, NJ_LOW, -1000}, 7, 7, false), r1 = addNode({RIVER_RD, NJ_LOW, -40}, 7, 7, false),
      r2 = addNode({RIVER_RD, NJ_LOW, 560}, 7, 7, false), r3 = addNode({YARD_X - 22, NJ_LOW, 560}, 7, 7, false);
  addRoad("RIVER RD", RK_JERSEY, {node[r0].p, node[r1].p}, NJ_HW, one, one, 14.f, r0, r1);
  addRoad("RIVER RD", RK_JERSEY, {node[r1].p, node[r2].p}, NJ_HW, one, one, 14.f, r1, r2);
  addRoad("TERMINAL RD", RK_JERSEY, {node[r2].p, node[r3].p}, NJ_HW, one, one, 9.f, r2, r3);
  addRoad("PERSHING RD", RK_JERSEY, cliffRoad(), NJ_HW, one, one, 11.f, nj[0][8], r1);
  // the drive along the East River, joined to the city at 59th, 42nd and 34th Streets
  {
    static const int st[3] = {59, 42, 34};
    int e[3], top = addNode({EDR_X, 0, -984}, 7, 7, false), end = addNode({EDR_X, 0, 1060}, 7, 7, false);
    const std::vector<float> two = {2.0f, 5.4f};
    for (int k = 0; k < 3; k++) {
      e[k] = addNode({EDR_X, 0, stZ(st[k])}, EDR_HW, stHW(st[k]), true);
      addRoad(names[st[k]], RK_STREET, {node[grid[A1][st[k]]].p, node[e[k]].p}, stHW(st[k]), one, one, 9.f, grid[A1][st[k]], e[k]);
    }
    int seq[5] = {top, e[0], e[1], e[2], end};
    for (int k = 0; k < 4; k++) addRoad("EAST RIVER DR", RK_STREET, {node[seq[k]].p, node[seq[k + 1]].p}, EDR_HW, two, two, 17.f, seq[k], seq[k + 1]);
  }
  connect();
  bin.assign(BX * BZ, {});
  for (int id = 0; id < (int)lane.size(); id++) {
    int last = -1;
    const Lane &l = lane[id];
    for (float s = 0; s <= l.len + 6; s += 6) {
      vec3 p = at(id, s);
      int b = binOf(p.x, p.z);
      if (b >= 0 && b != last && std::find(bin[b].begin(), bin[b].end(), id) == bin[b].end()) bin[b].push_back(id);
      last = b;
    }
  }
  for (int n = ST_LO; n < ST_HI; n++)
    for (int i = 0; i + 1 < AV_N; i++) {
      Block b;
      b.id = (int)block.size();
      b.i = i;
      b.n = n;
      b.x0 = avX(i) + avHW(i);
      b.x1 = avX(i + 1) - avHW(i + 1);
      b.z0 = stZ(n + 1) + stHW(n + 1);
      b.z1 = stZ(n) - stHW(n);
      b.special = specialAt(i, n);
      if (b.special == BK_BRYANT) {
        b.z0 = stZ(42) + stHW(42);
        b.z1 = stZ(40) - stHW(40);
      }
      Poly r = {{b.x0, b.z0}, {b.x1, b.z0}, {b.x1, b.z1}, {b.x0, b.z1}};
      vec2 nn{-BWAY_D.y, BWAY_D.x};  // nn points west of Broadway
      float xa = bwayX(b.z0), xb = bwayX(b.z1);
      if (n >= 34 && n <= 58 && std::max(xa, xb) + BWAY_HW > b.x0 && std::min(xa, xb) - BWAY_HW < b.x1) {
        for (float s : {1.f, -1.f}) {
          Poly q = clipPoly(r, vec2{xa, b.z0} + nn * (s * BWAY_HW), nn * s);
          if (q.size() >= 3 && fabsf(polyArea(q)) > 30) b.pad.push_back(q);
        }
      } else
        b.pad.push_back(r);
      block.push_back(b);
    }
}

const Block *RoadMap::blockAt(float x, float z) const {
  int i = (int)floorf((x - AV_X0) / AV_P), n = (int)floorf(47 - z / ST_P);
  if (i < 0 || i >= AV_N - 1 || n < ST_LO || n >= ST_HI) return nullptr;
  return &block[(n - ST_LO) * (AV_N - 1) + i];
}
