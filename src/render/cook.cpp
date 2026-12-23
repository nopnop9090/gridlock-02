// GRIDLOCK '02 - sorting a mesh for the GPU, on any thread
#include "render/cook.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "render/culling.h"

// Finds equal keys: same(i, j) compares two items, hash(i) mixes one; returns for each item the first one equal to it.
template <class H, class E>
static std::vector<uint32_t> firstOf(uint32_t n, H &&hash, E &&same) {
  uint32_t cap = 16;
  while (cap < n * 2) cap *= 2;
  std::vector<uint32_t> tab(cap, ~0u), o(n);
  for (uint32_t i = 0; i < n; i++) {
    uint32_t h = hash(i) * 2654435761u;
    for (h = (h ^ h >> 15) & (cap - 1);; h = (h + 1) & (cap - 1)) {
      if (tab[h] == ~0u) {
        tab[h] = o[i] = i;
        break;
      }
      if (same(tab[h], i)) {
        o[i] = tab[h];
        break;
      }
    }
  }
  return o;
}

struct Cell3 {
  int x, y, z;
  bool operator==(const Cell3 &o) const { return x == o.x && y == o.y && z == o.z; }
  uint32_t mix() const { return (uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u ^ (uint32_t)z * 83492791u; }
};

static std::vector<Cell3> cellsOf(const Mesh &m, float k) {
  std::vector<Cell3> o(m.v.size());
  for (size_t i = 0; i < o.size(); i++) {
    vec3 p = m.v[i].p;
    o[i] = {(int)floorf(p.x * k), (int)floorf(p.y * k), (int)floorf(p.z * k)};
  }
  return o;
}

// Coarsest level at which each triangle still shows, judged by the whole connected piece it belongs to: a small box counts as small, a sliver of a wall does
// not.
static std::vector<uint8_t> partLevels(const Mesh &m) {
  const uint32_t nv = (uint32_t)m.v.size();
  auto cl = cellsOf(m, 512);
  auto up = firstOf(nv, [&](uint32_t i) { return cl[i].mix(); }, [&](uint32_t a, uint32_t b) { return cl[a] == cl[b]; });
  auto root = [&](uint32_t i) {
    while (up[i] != i) i = up[i] = up[up[i]];
    return i;
  };
  for (size_t t = 0; t + 2 < m.i.size(); t += 3) {
    uint32_t a = root(m.i[t]), b = root(m.i[t + 1]), c = root(m.i[t + 2]);
    up[b] = a;
    up[root(c)] = a;
  }
  std::vector<vec3> lo(nv, vec3{1e9f, 1e9f, 1e9f}), hi(nv, vec3{-1e9f, -1e9f, -1e9f});
  for (uint32_t i = 0; i < nv; i++) {
    uint32_t r = root(i);
    vec3 p = m.v[i].p;
    lo[r] = {std::min(lo[r].x, p.x), std::min(lo[r].y, p.y), std::min(lo[r].z, p.z)};
    hi[r] = {std::max(hi[r].x, p.x), std::max(hi[r].y, p.y), std::max(hi[r].z, p.z)};
  }
  std::vector<uint8_t> o(m.i.size() / 3);
  for (size_t t = 0; t < o.size(); t++) {
    uint32_t r = root(m.i[t * 3]);
    vec3 d = hi[r] - lo[r];
    float a = std::max(d.x, std::max(d.y, d.z)), c = std::min(d.x, std::min(d.y, d.z)), b = d.x + d.y + d.z - a - c, s = sqrtf(a * std::max(b, a * .02f));
    int k = LODS - 1;
    while (k > 0 && s < LOD_SIZE[k] * 1.5f) k--;
    o[t] = famOf(m.v[m.i[t * 3]].m[0]) == FM_CUT ? LODS - 1 : (uint8_t)k;
  }
  return o;  // leaves are small but make up a tree
}

// Sorts triangles by family and cell, turns them to face along their normals, and adds the coarser levels, which use the same vertices. grain: cell size in
// metres, 0 for a single cell; lod: false for meshes that are rebuilt every frame.
Cooked cook(const Mesh &m, float grain, bool lod) {
  Cooked o;
  size_t nt = m.i.size() / 3;
  o.i.resize(nt * 3);
  o.v.resize(m.v.size());
  o.lo = {1e9f, 1e9f, 1e9f};
  o.hi = {-1e9f, -1e9f, -1e9f};
  auto cell = [&](float v) { return (uint32_t)std::max(0, std::min(1023, (int)floorf((v + 4096) / grain))); };
  for (size_t k = 0; k < m.v.size(); k++) {
    const Vtx &a = m.v[k];
    auto q = [](float f) { return (uint32_t)((int)lrintf(clampf(f, -1, 1) * 511) & 1023); };
    GVtx &g = o.v[k];
    g.p = a.p;
    g.n = q(a.n.x) | q(a.n.y) << 10 | q(a.n.z) << 20;
    g.uv = a.uv;
    memcpy(g.c, a.c, 4);
    memcpy(g.m, a.m, 4);
  }
  std::vector<uint64_t> key(nt);
  for (size_t t = 0; t < nt; t++) {
    const Vtx &a = m.v[m.i[t * 3]];
    key[t] = (uint64_t)((uint32_t)famOf(a.m[0]) << 20 | (grain > 0 ? cell(a.p.x) << 10 | cell(a.p.z) : 0)) << 32 | (uint32_t)t;
  }
  if (grain > 0)
    std::sort(key.begin(), key.end());
  else {
    size_t at[FM_N + 1] = {};
    for (uint64_t k : key) at[(k >> 52) + 1]++;
    for (int f = 0; f < FM_N; f++) at[f + 1] += at[f];
    std::vector<uint64_t> t(nt);
    for (uint64_t k : key) t[at[k >> 52]++] = k;
    key.swap(t);
  }
  for (size_t t = 0; t < nt;) {
    size_t e = t;
    uint64_t k0 = key[t] >> 32;
    vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
    Chunk c{};
    for (; e < nt && key[e] >> 32 == k0; e++) {
      const uint32_t *w = &m.i[(size_t)(uint32_t)key[e] * 3];
      const Vtx &va = m.v[w[0]], &vb = m.v[w[1]], &vc = m.v[w[2]];
      bool rev = lod && dot(cross(vb.p - va.p, vc.p - va.p), va.n + vb.n + vc.n) < 0;
      for (int j = 0; j < 3; j++) {
        uint32_t q = o.i[e * 3 + j] = w[rev ? 2 - j : j];
        vec3 p = m.v[q].p;
        lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
        hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
      }
    }
    c.c = (lo + hi) * .5f;
    c.h = (hi - lo) * .5f;
    c.fam = (Fam)(k0 >> 20);
    for (int l = 0; l < LODS; l++) {
      c.first[l] = (uint32_t)t * 3;
      c.n[l] = (uint32_t)(e - t) * 3;
    }
    o.ch.push_back(c);
    o.lo = {std::min(lo.x, o.lo.x), std::min(lo.y, o.lo.y), std::min(lo.z, o.lo.z)};
    o.hi = {std::max(hi.x, o.hi.x), std::max(hi.y, o.hi.y), std::max(hi.z, o.hi.z)};
    t = e;
  }
  for (size_t t = 0; t < nt && lod; t++) {
    const Vtx &a = m.v[o.i[t * 3]], &b = m.v[o.i[t * 3 + 1]], &c = m.v[o.i[t * 3 + 2]];
    if ((famOf(a.m[0]) == FM_WALL || a.m[0] == M_ROOF) && len(cross(b.p - a.p, c.p - a.p)) > 20)
      for (vec3 p : {a.p, b.p, c.p}) o.wall.push_back(p);
  }
  if (!lod || nt < 60) return o;
  auto lev = partLevels(m);
  const std::vector<uint32_t> full = o.i;
  o.i.reserve(nt * 6);
  auto near_ = [&](uint32_t a, uint32_t b) {  // two house fronts share a corner but not their windows: there the texture coordinates have to agree too
    const uint8_t k = m.v[a].m[0];
    if (k != M_FACADE && k != M_CURTAIN && k != M_WINDOW && k != M_SHOPWIN && k != M_SCREEN) return true;
    vec2 d = m.v[a].uv - m.v[b].uv;
    const float t = k == M_SCREEN ? .01f : .8f;
    return fabsf(d.x) < t && fabsf(d.y) < t && abs(m.v[a].c[0] - m.v[b].c[0]) + abs(m.v[a].c[1] - m.v[b].c[1]) + abs(m.v[a].c[2] - m.v[b].c[2]) < 12;
  };
  for (int l = 1; l < LODS; l++) {  // merge points of one material that face the same way and share a cell of this level's size
    auto cl = cellsOf(m, 1 / LOD_SIZE[l]);
    std::vector<uint32_t> tag(m.v.size());
    for (size_t i = 0; i < tag.size(); i++) {
      const Vtx &v = m.v[i];
      tag[i] = (uint32_t)(lrintf(v.n.x * 1.4f) + 1) | (uint32_t)(lrintf(v.n.y * 1.4f) + 1) << 2 | (uint32_t)(lrintf(v.n.z * 1.4f) + 1) << 4 |
               (uint32_t)v.m[0] << 6 | (uint32_t)(v.c[0] >> 6) << 14 | (uint32_t)(v.c[1] >> 6) << 16 | (uint32_t)(v.c[2] >> 6) << 18 |
               (uint32_t)(v.m[2] >> 5) << 20;
    }
    auto rep = firstOf((uint32_t)m.v.size(), [&](uint32_t i) { return cl[i].mix() ^ tag[i] * 40503u; },
                       [&](uint32_t a, uint32_t b) { return tag[a] == tag[b] && cl[a] == cl[b] && near_(a, b); });
    for (auto &c : o.ch) {
      uint32_t f = (uint32_t)o.i.size();
      for (uint32_t k = c.first[0], e = k + c.n[0]; k < e; k += 3) {
        if (lev[(uint32_t)key[k / 3]] < l) continue;
        uint32_t q[3] = {full[k], full[k + 1], full[k + 2]};
        if (c.fam != FM_CUT)
          for (uint32_t &i : q) i = rep[i];
        else if (l > 1 && m.v[q[0]].m[0] == M_LEAF && (uint32_t)key[k / 3] / 2 * 2654435761u >> 24 > (l == 2 ? 190u : 130u))
          continue;
        if (q[0] == q[1] || q[1] == q[2] || q[0] == q[2]) continue;
        o.i.insert(o.i.end(), q, q + 3);
      }
      c.first[l] = f;
      c.n[l] = (uint32_t)o.i.size() - f;
    }
  }
  return o;
}

// The short form of cook() for the mesh of all that moves, which is made anew for every picture: one part per family, a single level, one box around
// everything, and the memory is kept.
void brew(const Mesh &m, Cooked &o) {
  static const std::array<uint8_t, 256> FAM = [] {
    std::array<uint8_t, 256> t;
    for (int i = 0; i < 256; i++) t[i] = famOf((uint8_t)i);
    return t;
  }();
  const size_t nv = m.v.size(), nt = m.i.size() / 3;
  o.v.resize(nv);
  o.i.resize(nt * 3);
  o.ch.clear();
  float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
  for (size_t k = 0; k < nv; k++) {
    const Vtx &a = m.v[k];
    GVtx &g = o.v[k];
    auto q = [](float f) { return (uint32_t)((int)(clampf(f, -1, 1) * 511 + 512.5f) - 512) & 1023; };
    g.p = a.p;
    g.n = q(a.n.x) | q(a.n.y) << 10 | q(a.n.z) << 20;
    g.uv = a.uv;
    memcpy(g.c, a.c, 4);
    memcpy(g.m, a.m, 4);
    const float p[3] = {a.p.x, a.p.y, a.p.z};
    for (int j = 0; j < 3; j++) {
      lo[j] = std::min(lo[j], p[j]);
      hi[j] = std::max(hi[j], p[j]);
    }
  }
  uint32_t n[FM_N] = {}, at[FM_N] = {};
  for (size_t t = 0; t < nt; t++) n[FAM[m.v[m.i[t * 3]].m[0]]] += 3;
  for (int f = 1; f < FM_N; f++) at[f] = at[f - 1] + n[f - 1];
  o.lo = {lo[0], lo[1], lo[2]};
  o.hi = {hi[0], hi[1], hi[2]};
  for (int f = 0; f < FM_N; f++)
    if (n[f]) {
      Chunk c{};
      c.c = (o.lo + o.hi) * .5f;
      c.h = (o.hi - o.lo) * .5f;
      c.fam = (Fam)f;
      for (int l = 0; l < LODS; l++) {
        c.first[l] = at[f];
        c.n[l] = n[f];
      }
      o.ch.push_back(c);
    }
  for (size_t t = 0; t < nt; t++) {
    const uint32_t *w = &m.i[t * 3];
    uint32_t &k = at[FAM[m.v[w[0]].m[0]]];
    memcpy(&o.i[k], w, 12);
    k += 3;
  }
}
