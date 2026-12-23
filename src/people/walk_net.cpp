// GRIDLOCK '02 - where people walk
#include "people/walk_net.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

#include "core/math.h"
#include "map/layout.h"
#include "map/jersey.h"
#include "map/blocks.h"
#include "map/roads.h"
#include "world/kit.h"
#include "world/landmarks/east_parts.h"

int WalkNet::join(int a, int b, int kind, float lo, float hi) {
  vec3 e = node[b].p - node[a].p;
  float L = len(e);
  if (a == b || L < .1f) return -1;
  int i = (int)link.size();
  Link l;
  l.a = a;
  l.b = b;
  l.rev = i + 1;
  l.p = node[a].p;
  l.d = e / L;
  l.len = L;
  l.lo = lo;
  l.hi = hi;
  l.kind = kind;
  link.push_back(l);
  l.a = b;
  l.b = a;
  l.rev = i;
  l.p = node[b].p;
  l.d = l.d * -1.f;
  l.lo = -hi;
  l.hi = -lo;
  link.push_back(l);
  node[a].out.push_back(i);
  node[b].out.push_back(i + 1);
  return i;
}

// Puts a node on a link at the point nearest q, or returns the end that is close by.
int WalkNet::split(int i, vec3 q) {
  Link A = link[i];
  float s = clampf(dot(q - A.p, A.d), 0, A.len);
  if (s < 2.5f) return A.a;
  if (A.len - s < 2.5f) return A.b;
  int m = add(A.p + A.d * s), r = A.rev, n = (int)link.size();
  Link f = A, g = link[r];
  link[i].b = m;
  link[i].len = s;
  link[r].b = m;
  link[r].len = A.len - s;
  f.a = m;
  f.p = node[m].p;
  f.len = A.len - s;
  f.rev = r;
  g.a = m;
  g.p = node[m].p;
  g.len = s;
  g.rev = i;
  link.push_back(f);
  link.push_back(g);
  link[i].rev = n + 1;
  link[r].rev = n;
  node[m].out = {n, n + 1};
  return m;
}

int WalkNet::nearest(vec3 p, float maxD, int skip) const {  // brute force, for building; skip: bit per kind
  int b = -1;
  float bd = maxD;
  for (size_t i = 0; i < link.size(); i++) {
    const Link &l = link[i];
    if (skip >> l.kind & 1) continue;
    float s = clampf(dot(p - l.p, l.d), 0, l.len), d = len(p - l.p - l.d * s);
    if (d < bd) {
      bd = d;
      b = (int)i;
    }
  }
  return b;
}

void WalkNet::tie(int n, float maxD, int kind, int skip) {
  int l = nearest(node[n].p, maxD, skip | 1 << CROSS);
  if (l < 0) return;
  int m = split(l, node[n].p);
  if (m != n) join(n, m, kind, -1, 1);
}

std::vector<int> WalkNet::strip(std::vector<vec3> p, int kind, float lo, float hi, bool closed) {
  std::vector<int> o;
  for (vec3 q : p) o.push_back(add(q));
  for (size_t i = 0; i + 1 < o.size(); i++) join(o[i], o[i + 1], kind, lo, hi);
  if (closed) join(o.back(), o[0], kind, lo, hi);
  return o;
}

// A loop of pavement inside a kerb outline.
void WalkNet::loop(const Poly &pad, float in, float walk, float y, int id, int kind, const std::function<bool(vec3, vec3)> &skip) {
  Poly q = insetPoly(pad, [&](vec2) { return in; });
  if (q.size() < 3) return;
  float sg = polyArea(q) > 0 ? 1.f : -1.f;
  own.push_back(pad);
  std::vector<int> n;
  for (vec2 c : q) {
    n.push_back(add({c.x, y, c.y}));
    corner.push_back({n.back(), &own.back(), id});
  }
  for (size_t i = 0; i < n.size(); i++) {
    int a = n[i], b = n[(i + 1) % n.size()];
    vec3 e = node[b].p - node[a].p;
    if (len(e) < .5f || (skip && skip(node[a].p, node[b].p))) continue;
    vec3 r = side(norm(e));
    vec2 inw = vec2{-e.z, e.x} * sg;
    bool in_ = r.x * inw.x + r.z * inw.y > 0;
    float k = in - .75f, w = walk - in - .45f;
    join(a, b, kind, in_ ? -k : -w, in_ ? w : k);
  }
}

bool WalkNet::inside(const Poly &p, float x, float z) {
  float s = polyArea(p) > 0 ? 1.f : -1.f;
  for (size_t i = 0; i < p.size(); i++) {
    vec2 a = p[i], b = p[(i + 1) % p.size()];
    if (((b.x - a.x) * (z - a.y) - (b.y - a.y) * (x - a.x)) * s < 0) return false;
  }
  return true;
}

// Crosswalks: from every corner straight ahead to the nearest corner on the far side of the road.
void WalkNet::crossings() {
  const vec3 D[4] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}};
  std::vector<std::vector<int>> grid(CX * CZ);
  for (size_t i = 0; i < corner.size(); i++) grid[cellOf(node[corner[i].n].p)].push_back((int)i);
  for (size_t i = 0; i < corner.size(); i++)
    for (int k = 0; k < 4; k++) {
      vec3 c = node[corner[i].n].p;
      if (inside(*corner[i].pad, c.x + D[k].x * 4, c.z + D[k].z * 4)) continue;
      int best = -1;
      float bd = 36;
      int g = cellOf(c);
      for (int dz = -1; dz <= 1; dz++)
        for (int dx = -1; dx <= 1; dx++) {
          int h = g + dz * CX + dx;
          if (h < 0 || h >= CX * CZ) continue;
          for (int j : grid[h])
            if (corner[j].id != corner[i].id) {
              vec3 e = node[corner[j].n].p - c;
              float a = dot(e, D[k]);
              if (a > 9 && a < bd && len(e - D[k] * a) < 4.2f) {
                bd = a;
                best = j;
              }
            }
        }
      if (best <= (int)i) continue;
      vec3 m = (c + node[corner[best].n].p) * .5f;
      int nd = -1;
      float nb = 30;
      for (size_t q = 0; q < gMap.node.size(); q++)
        if (gMap.node[q].signal) {
          float d = len(gMap.node[q].p - m);
          if (d < nb) {
            nb = d;
            nd = (int)q;
          }
        }
      int l = join(corner[i].n, corner[best].n, CROSS, -1.5f, 1.5f);
      if (l >= 0)
        for (int q : {l, l + 1}) {
          link[q].nd = nd;
          link[q].ph = k < 2 ? 0 : 1;
          if (nd >= 0 && len(gMap.node[nd].p - vec3{264, 0, -912}) < 1) {
            const bool r = dot(m - gMap.node[nd].p, side(link[q].d)) > 0;
            link[q].lo = r ? -.2f : -2;
            link[q].hi = r ? 2 : .2f;
          }
        }  // at the rotary they keep off the ring
    }
}

void WalkNet::build() {
  // the city's own blocks; the pavements of 57th Street under the bridge approach belong to the viaduct
  for (auto &b : gMap.block) {
    if (b.special == BK_PARK || (b.special == BK_BRYANT && b.n == 40)) continue;
    int k = 0;
    for (auto &p : b.pad)
      if (fabsf(polyArea(p)) > 260)
        loop(p, 2.4f, 5.1f, CURB, b.id * 4 + k++, SIDE,
             [](vec3 a, vec3 c) { return fabsf(a.z - BR_Z) < 14 && fabsf(c.z - BR_Z) < 14 && std::min(a.x, c.x) < avX(A10) - 9; });
  }
  {
    Poly pk = {{272, -1405}, {784, -1405}, {784, -921}, {272, -921}};
    loop(pk, 2.4f, 4.7f, CURB, 9000, SIDE);
    for (int s = 0; s < 2; s++) {
      float z = stZ(60) + 8.4f;
      int l = nearest({s ? 781.6f : 274.4f, CURB, z}, 3);
      if (l >= 0) corner.push_back({split(l, {s ? 781.6f : 274.4f, CURB, z}), corner.back().pad, 9000});
    }
  }
  auto stops = [&](float x, float z0, float z1, float y, int kind, float lo, float hi, std::vector<float> at, float out, int id) {
    std::vector<vec3> p{{x, y, z0}};
    std::sort(at.begin(), at.end());
    for (float z : at)
      if (z > z0 + 3 && z < z1 - 3) p.push_back({x, y, z});
    p.push_back({x, y, z1});
    own.push_back({{x - out, z0}, {x + out, z0}, {x + out, z1}, {x - out, z1}});
    const Poly *pad = &own.back();
    auto n = strip(p, kind, lo, hi);
    for (int q : n) corner.push_back({q, pad, id});
    return n;
  };
  std::vector<float> zs;
  for (int n = ST_LO; n <= ST_HI; n++)
    for (float s : {-1.f, 1.f}) zs.push_back(stZ(n) + s * (stHW(n) + 2.4f));
  const float RZ = RAMP_FOOT.z, G = RAMP_HW + 3;
  for (vec2 z : {vec2{-985, RZ - G}, vec2{RZ + G, 1000}}) {
    stops(-454.9f, z.x, z.y, CURB, SIDE, -.6f, 1.0f, zs, 3, 9001);
    std::vector<vec3> p;
    for (float a = z.x + 4; a < z.y; a += 38) p.push_back({-471.5f, CURB, a});
    auto n = strip(p, PIER, -3.2f, 3.2f);
    for (size_t i = 1; i < n.size(); i += 3) tie(n[i], 20, PIER, 1 << PIER);
  }
  {
    const float x = avX(A1) + 8 + 2.4f;
    float z = stZ(ST_HI);
    for (int s : {59, 42, 34, 32}) {
      float e = s == 32 ? stZ(33) : stZ(s) - stHW(s);
      stops(x, z + 2.4f, e - 2.4f, CURB, SIDE, -1.7f, 1.7f, zs, 3, 9100 + s);
      z = s == 32 ? 0 : stZ(s) + stHW(s);
    }
  }
  // Jersey: two columns of blocks, and one pavement along either edge of town
  std::vector<float> nz;
  for (float q : NJ_ST)
    for (float s : {-1.f, 1.f}) nz.push_back(q + s * (NJ_HW + 1.7f));
  const float NY = NJ_Y + CURB;
  for (int k = 0; k < 9; k++)
    for (int c = 0; c < 2; c++) {
      float a = NJ_ST[k] + NJ_HW, b = NJ_ST[k + 1] - NJ_HW;
      if (!c && k == 2) a = BR_Z + TOLL_HW;
      if (!c && k == 1) b = BR_Z - TOLL_HW;
      Poly q = c ? Poly{{NJ_AV[2] + NJ_HW, a}, {NJ_AV[1] - NJ_HW, a}, {NJ_AV[1] - NJ_HW, b}, {NJ_AV[2] + NJ_HW, b}}
                 : Poly{{NJ_AV[1] + NJ_HW, a}, {NJ_AV[0] - NJ_HW, a}, {NJ_AV[0] - NJ_HW, b}, {NJ_AV[1] + NJ_HW, b}};
      loop(q, 1.8f, 3.5f, NY, 9200 + k * 2 + c, TOWN);
    }
  for (int s = 0; s < 2; s++) {
    float x = s ? NJ_AV[0] + NJ_HW + 2 : NJ_AV[2] - NJ_HW - 1.8f, h = s ? BR_HW + 3 : 11;
    stops(x, NJ_ST[0], BR_Z - h, NY, TOWN, -1.2f, 1.2f, nz, 3, 9300 + s * 4);
    stops(x, BR_Z + h, NJ_ST[9], NY, TOWN, -1.2f, 1.2f, nz, 3, 9301 + s * 4);
  }
  crossings();
  for (int k = 0; k < (int)link.size(); k += 2)
    if (link[k].kind == CROSS && link[k].p.x < NJ_SHORE && link[k].nd >= 0 && len(gMap.node[link[k].nd].p - link[k].p) > 24) link[k].nd = link[k + 1].nd = -1;
  // the bridge, with a gap to look both ways where the ramps join
  for (float s : {-1.f, 1.f}) {
    int last = -1;
    float w0 = s > 0 ? -559 : -566, w1 = s > 0 ? -535 : -550;
    std::vector<float> xs;
    for (float x = -104; x > w1 + 6; x -= 24) xs.push_back(x);
    xs.push_back(w1 + 3);
    xs.push_back(w0 - 3);
    for (float x = w0 - 24; x > BR_X2 + 6; x -= 24) xs.push_back(x);
    xs.push_back(BR_X2 - 1);
    for (float x : xs) {
      int n = add({x, x < BR_X2 ? NY : bridgeY(x) + .17f, BR_Z + s * 11.5f});
      if (last >= 0)
        join(last, n, x == w0 - 3 ? CROSS : DECK, -.75f, .75f);
      else
        tie(n, 16, SIDE, 0);
      last = n;
    }
    tie(last, 45, TOWN, 1 << DECK);
  }
  // Central Park
  const auto &ways = Kit::East::ways();
  size_t first = node.size();
  for (auto &w : ways) {
    std::vector<vec3> p;
    int n = (int)w.p.size(), k = w.road ? 4 : 3;
    for (int i = 0; i < n; i += k) p.push_back({w.p[i].x, terrainY(w.p[i].x, w.p[i].y) + .02f, w.p[i].y});
    if ((n - 1) % k) p.push_back({w.p[n - 1].x, terrainY(w.p[n - 1].x, w.p[n - 1].y) + .02f, w.p[n - 1].y});
    bool loop_ = &w == &ways[0];
    if (loop_) p.pop_back();
    float h = w.w * .5f - .45f;
    auto o = strip(p, w.road ? DRIVE : PATH, -h, h, loop_);
    if (!loop_)
      for (int e : {o.front(), o.back()}) {
        int b = -1;
        float bd = 12;
        for (size_t i = 0; i < node.size(); i++)
          if (std::find(o.begin(), o.end(), (int)i) == o.end()) {
            float d = len(node[i].p - node[e].p);
            if (d < bd && i >= first) {
              bd = d;
              b = (int)i;
            }
          }
        if (b >= 0)
          join(e, b, PATH, -h, h);
        else
          tie(e, 9, PATH, 1 << PATH | 1 << DRIVE);
      }
  }
  // the skate block: a loop through the plaza, and ways over the closed street
  auto pl = strip({{-.5f, CURB, 10.4f},
                   {.8f, CURB, 14.4f},
                   {-1.f, CURB, 27},
                   {-1, CURB, 36},
                   {6.4f, CURB, 37.2f},
                   {7, CURB, 41},
                   {-7.4f, 1.4f, 41},
                   {-20, 1.4f, 37.4f},
                   {-34.4f, 1.4f, 36},
                   {-34.2f, CURB, 26.6f},
                   {-35.6f, CURB, 21.6f},
                   {-31, CURB, 15},
                   {-22, CURB, 14.1f},
                   {-12, CURB, 14.7f}},
                  PLAZA, -.8f, .8f, true);
  tie(pl[0], 6, PLAZA, 1 << PLAZA);
  tie(pl[12], 9, PLAZA, 1 << PLAZA);
  for (float x : {-37.f, 6.f, 30.f, 47.f}) {
    int a = nearest({x, CURB, -8.4f}, 3, 1 << PLAZA), b = nearest({x, CURB, 8.4f}, 3, 1 << PLAZA);
    if (a < 0 || b < 0) continue;
    a = split(a, {x, CURB, -8.4f});
    b = split(b, {x, CURB, 8.4f});
    join(a, b, PLAZA, -1.4f, 1.4f);
  }
  cell.assign(CX * CZ, {});
  for (int i = 0; i < (int)link.size(); i++)
    if (link[i].rev > i) {
      int last = -1;
      const Link &l = link[i];
      for (float s = 0;; s += 10) {
        int c = cellOf(l.p + l.d * std::min(s, l.len));
        if (c != last) cell[c].push_back(i);
        last = c;
        if (s >= l.len) break;
      }
    }
  corner.clear();
  own.clear();
}

// The stretch of pavement nearest to p, -1 when there is none within r. s: how far along it.
int WalkNet::find(vec3 p, float r, float *s) const {
  int b = -1;
  float bd = r, bs = 0;
  near(p, r, [&](int i) {
    const Link &l = link[i];
    float q = clampf(dot(p - l.p, l.d), 0, l.len), d = len(p - l.p - l.d * q) + (l.kind == CROSS ? 2 : 0);
    if (d < bd) {
      bd = d;
      b = i;
      bs = q;
    }
  });
  if (s) *s = bs;
  return b;
}
