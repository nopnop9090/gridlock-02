// GRIDLOCK '02 - kerbs, corner posts and signals

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "map/roads.h"
#include "world/solids.h"
#include "world/kit.h"

// ---- the street: kerbs, paint on the road, corner posts and everything that stands on the sidewalk ----
// Flat polygon at height y with an optional kerb wall down to the road.
void Kit::padPoly(const Poly &p, float y, Finish top, Finish side, float drop) {
  MB m = mb();
  m.st = top;
  bool cc = polyArea(p) > 0;
  uint32_t i0 = 0;
  for (size_t i = 0; i < p.size(); i++) {
    vec2 q = p[cc ? p.size() - 1 - i : i];
    uint32_t v = m.vert({q.x, y, q.y}, {0, 1, 0}, {q.x, q.y});
    if (!i) i0 = v;
  }
  for (uint32_t i = 1; i + 1 < p.size(); i++) m.tri(i0, i0 + i, i0 + i + 1);
  if (drop > 0) {
    m.st = side;
    for (size_t i = 0; i < p.size(); i++) {
      vec2 a = p[i], b = p[(i + 1) % p.size()];
      if (cc) std::swap(a, b);
      m.quad({a.x, y - drop, a.y}, {b.x, y - drop, b.y}, {b.x, y, b.y}, {a.x, y, a.y});
    }
  }
}

Poly Kit::tidy(const Poly &p) {
  Poly r;
  for (vec2 q : p)
    if (r.empty() || len(q - r.back()) > .05f) r.push_back(q);
  while (r.size() > 1 && len(r[0] - r.back()) < .05f) r.pop_back();
  return r;
}

std::vector<Kit::Side> Kit::sides(const Poly &pad) {
  std::vector<Side> o;
  Poly p = wound(tidy(pad));
  for (size_t i = 0; i < p.size(); i++) {
    Side s;
    s.a = p[i];
    s.b = p[(i + 1) % p.size()];
    s.L = len(s.b - s.a);
    s.d = norm(s.b - s.a);
    s.n = {-s.d.y, s.d.x};
    s.av = s.st = -1;
    s.bway = false;
    vec2 m = (s.a + s.b) * .5f + s.n * 12.f;
    if (fabsf(s.n.x) > .995f) {
      s.walk = WALK_AV;
      s.av = (int)clampf(roundf((m.x - AV_X0) / AV_P), 0, AV_N - 1);
    } else if (fabsf(s.n.y) > .995f) {
      s.walk = WALK_ST;
      s.st = (int)clampf(roundf(47 - m.y / ST_P), ST_LO, ST_HI);
    } else {
      s.walk = BWAY_WALK;
      s.bway = true;
    }
    o.push_back(s);
  }
  return o;
}

// ---- corner posts and signals -----------------------------------------------
std::vector<Kit::Corner> Kit::corners(const Block &b) {
  std::vector<Corner> o;
  for (auto &pad : b.pad) {
    auto s = sides(pad);
    for (size_t i = 0; i < s.size(); i++) {
      const Side &q = s[(i + s.size() - 1) % s.size()], &r = s[i];
      Corner c;
      c.v = r.a;
      c.e0 = q.d * -1.f;
      c.e1 = r.d;
      c.node = -1;
      float bd = 34;
      for (int k = 0; k < (int)gMap.node.size(); k++) {
        const Junction &j = gMap.node[k];
        if (j.p.x < SHORE_W) continue;
        float d = len(vec2{j.p.x, j.p.z} - c.v);
        if (d < bd) {
          bd = d;
          c.node = k;
        }
      }
      if (c.node < 0) continue;
      const Junction &j = gMap.node[c.node];
      c.sx = c.v.x > j.p.x ? 1 : -1;
      c.sz = c.v.y > j.p.z ? 1 : -1;
      float ang = dot(c.e0, c.e1), k = 1.35f * (ang > .3f ? 1.8f : 1);
      vec2 m = c.v + (c.e0 + c.e1) * k;
      c.p = {m.x, CURB, m.y};
      c.kind = 0;
      c.yaw = 0;
      bool dup = false;
      for (auto &a : o)
        if (a.node == c.node && a.sx == c.sx && a.sz == c.sz) {
          dup = true;
          if (bd < len(vec2{j.p.x, j.p.z} - a.v)) a = c;
        }
      if (!dup) o.push_back(c);
    }
  }
  for (auto &c : o) {
    const Junction &j = gMap.node[c.node];
    if (!j.signal) continue;
    int ax = 0, az = 0;
    bool two[2] = {false, false};
    for (int l : j.in) {
      vec3 d;
      gMap.at(l, gMap.lane[l].len, &d);
      if (gMap.lane[l].phase == 0) {
        int k = d.z > 0 ? 1 : -1;
        if (az && az != k) two[0] = true;
        if (!az) az = k;
      } else {
        int k = d.x > 0 ? 1 : -1;
        if (ax && ax != k) two[1] = true;
        if (!ax) ax = k;
      }
    }
    if (two[0]) az = -1;
    if (two[1]) ax = 1;
    if (!ax) ax = 1;
    if (!az) az = 1;
    bool far0 = c.sx == ax && c.sz == az, opp = c.sx == -ax && c.sz == -az;
    float arm = c.sx > 0 ? PI : 0;  // the arm reaches out over the avenue
    if (far0 || (opp && (two[0] || two[1]))) {
      c.yaw = arm;
      c.kind = (c.sx > 0) == (c.sz > 0) ? 1 : 2;
    } else if (opp)
      c.kind = 4;
    else if (!two[0] && !two[1]) {
      c.kind = 3;
      c.yaw = c.sx == ax ? (ax > 0 ? PI : 0) : (az > 0 ? -PI / 2 : PI / 2);
    } else
      c.kind = c.sx == ax ? 4 : 0;
  }
  return o;
}

// Lamp housings on the corner posts of a junction. The traffic system lights them.
void Kit::signalHeads(int node, std::vector<SignalHead> &out) {
  out.clear();
  const Junction &j = gMap.node[node];
  bool in[4] = {false, false, false, false};
  for (int l : j.in) {
    vec3 d;
    gMap.at(l, gMap.lane[l].len, &d);
    if (gMap.lane[l].phase == 0)
      in[d.z > 0] = true;
    else
      in[2 + (d.x > 0)] = true;
  }  // traffic heading -z, +z, -x, +x
  auto add = [&](const Corner &c, vec3 at, float face, bool walk, bool arm = false) {
    mat4 X = mAt(c.p, c.yaw);
    vec3 n = norm(flat(xdir(X, yawDir(face))));
    int ph = fabsf(n.z) > .7f ? 0 : 1;
    bool live = ph == 0 ? in[n.z < 0] : in[2 + (n.x < 0)];
    if (live || walk || arm) out.push_back({xform(X, at), n, ph, walk, c.p});
  };
  std::vector<int> seen;
  for (int dz = -1; dz <= 0; dz++)
    for (int dx = -1; dx <= 0; dx++) {
      const Block *b = gMap.blockAt(j.p.x + 20 + dx * 40, j.p.z + 20 + dz * 40);
      if (!b) continue;
      if (std::find(seen.begin(), seen.end(), b->id) != seen.end()) continue;
      seen.push_back(b->id);
      for (auto &c : corners(*b)) {
        if (c.node != node) continue;
        if (c.kind == 1 || c.kind == 2) {
          float s = c.kind == 1 ? PI / 2 : -PI / 2, z = c.kind == 1 ? .2f : -.2f;
          add(c, {6.1f, 5.05f, z}, s, false, true);
          add(c, {3.3f, 5.05f, z}, s, false, true);
          add(c, {.24f, 3.55f, 0}, 0, false);
          add(c, {0, 2.55f, z}, s, true);
        }
        if (c.kind == 3) {
          add(c, {.2f, 3.0f, 0}, 0, false);
          add(c, {.2f, 2.2f, 0}, 0, true);
        }
      }
    }
}

void Kit::housing(MB &m, vec3 c, float yaw, bool walk) {  // yellow three-lamp signal, or a WALK box, facing yaw
  mat4 X = m.X;
  m.X = X * mAt(c, yaw);
  if (walk) {
    m.st = S(0xd8a010, M_PLAIN, .5f);
    m.box({-.06f, 0, 0}, {.09f, .17f, .17f});
    m.st = S(0x101214, M_PLAIN, .4f);
    m.box({.032f, 0, 0}, {.004f, .145f, .145f}, 1);
    m.X = X;
    return;
  }
  m.st = S(0xd8a010, M_PLAIN, .5f);
  m.box({-.09f, 0, 0}, {.10f, .47f, .17f});
  for (int i = -1; i <= 1; i++) {
    m.st = S(0x141618, M_PLAIN, .4f);
    m.cyl({.01f, i * .3f, 0}, {.02f, i * .3f, 0}, .12f, .12f, 12);
    m.st = S(0xb88808, M_PLAIN, .5f);
    for (int k = 0; k < 6; k++) {
      float a = PI * k / 6 - .1f, e = PI * (k + 1) / 6 + .1f;
      vec3 p{.01f, i * .3f + sinf(a) * .13f, cosf(a) * .13f}, q{.01f, i * .3f + sinf(e) * .13f, cosf(e) * .13f};
      m.quad(q, p, p + vec3{.17f, -.02f, 0}, q + vec3{.17f, -.02f, 0});
    }
  }
  m.X = X;
}

void Kit::mastArm(bool mirror) {  // pole with an arm over the avenue along +x; the heads look toward +z, or -z when mirrored
  MB m = mb();
  float s = mirror ? -1.f : 1.f;
  m.st = S(0x4a5250, M_METAL, .55f, 0, .3f);
  m.cyl({0, 0, 0}, {0, .55f, 0}, .17f, .15f, 12);
  m.cyl({0, .55f, 0}, {0, 6.3f, 0}, .10f, .075f, 10);
  m.ball({0, 6.3f, 0}, {.09f, .09f, .09f}, 8, 5);
  std::vector<vec3> arm;
  for (int i = 0; i <= 6; i++) {
    float t = i / 6.f;
    arm.push_back({t * 6.4f, 5.35f + .42f * sinf(t * PI * .55f), 0});
  }
  for (int i = 0; i < 6; i++) m.cyl(arm[i], arm[i + 1], .05f - i * .003f, .047f - i * .003f, 7, false);
  for (float x : {2.2f, 4.6f}) m.cyl({0, 6.2f, 0}, {x, 5.62f, 0}, .008f, .008f, 4, false);
  for (float x : {3.3f, 6.1f}) {
    m.st = S(0x4a5250, M_METAL, .55f, 0, .3f);
    m.cyl({x, 5.5f, s * .1f}, {x, 5.72f, 0}, .022f, .022f, 5, false);
    housing(m, {x, 5.05f, s * .2f}, s * PI / 2, false);
  }
  housing(m, {.24f, 3.55f, 0}, 0, false);
  housing(m, {0, 2.55f, s * .2f}, s * PI / 2, true);
  solid(SOL_CYL, {0, 0, 0}, {.13f, 0, .13f}, 0, 0, 6.2f, 6.2f, SF_METAL, true);
}

void Kit::shortSignal() {
  MB m = mb();
  m.st = S(0x4a5250, M_METAL, .55f, 0, .3f);
  m.cyl({0, 0, 0}, {0, .4f, 0}, .14f, .12f, 12);
  m.cyl({0, .4f, 0}, {0, 3.6f, 0}, .06f, .055f, 9);
  m.ball({0, 3.62f, 0}, {.07f, .07f, .07f}, 8, 5);
  housing(m, {.2f, 3.0f, 0}, 0, false);
  housing(m, {.2f, 2.2f, 0}, 0, true);
  m.st = S(0x9aa0a2, M_METAL, .5f, 0, .5f);
  m.box({.05f, 1.1f, .1f}, {.05f, .09f, .04f});
  solid(SOL_CYL, {0, 0, 0}, {.09f, 0, .09f}, 0, 0, 3.6f, 3.6f, SF_METAL, true);
}

// Heavy cast lamp standard at a corner with the street names on it. Not a prop: its signs are its own, and it stops a car.
void Kit::cornerLamp(const Corner &c) {
  MB m = mb();
  m.X = mAt(c.p);
  Finish ir = S(0x3f4745, M_METAL, .55f, 0, .3f);
  m.st = ir;
  m.cyl({0, 0, 0}, {0, .18f, 0}, .26f, .24f, 8);
  m.cyl({0, .18f, 0}, {0, 1.0f, 0}, .19f, .13f, 8);
  m.cyl({0, 1.0f, 0}, {0, 8.4f, 0}, .10f, .065f, 10);
  vec2 out = norm((c.e0 + c.e1) * -1.f);
  vec3 o3{out.x, 0, out.y}, tip = vec3{0, 9.0f, 0} + o3 * 2.1f;
  m.cyl({0, 8.3f, 0}, tip, .04f, .032f, 7, false);
  m.roundBox(tip + o3 * .3f - vec3{0, .03f, 0}, {.32f, .08f, .32f}, .05f);
  m.st = S(0xffd9a0, M_GLOW, .5f, .5f);
  m.box(tip + o3 * .3f - vec3{0, .12f, 0}, {.22f, .02f, .22f});
  const Junction &j = gMap.node[c.node];
  int st = (int)roundf(47 - j.p.z / ST_P), av = (int)roundf((j.p.x - AV_X0) / AV_P);
  bool bw = fabsf(j.p.x - avX(clampi(av, 0, AV_N - 1))) > 3 || av < 0 || av >= AV_N;
  vec4 a = bw ? tBwayName : tAvName[av];
  vec3 ad = (bw ? vec3{BWAY_D.x, 0, BWAY_D.y} : vec3{0, 0, 1}) * (float)c.sz;
  auto blade = [&](float y, vec3 d, vec4 uv) {
    vec3 n = cross(d, vec3{0, 1, 0});
    m.st = S(0x0d5c36, M_PLAIN, .5f);
    vec3 p = d * .12f + vec3{0, y, 0};
    for (float s : {1.f, -1.f}) {
      vec3 q = p + n * (.012f * s) + (s < 0 ? d * .95f : vec3{});
      decal(m, q, d * (.95f * s), {0, .20f, 0}, uv);
    }
  };
  blade(3.15f, {c.sx * 1.f, 0, 0}, tStName[clampi(st, ST_LO, ST_HI)]);
  blade(3.42f, ad, a);
  for (int l : j.out)
    if (gMap.lane[l].phase == 1 && gMap.road[gMap.lane[l].road].back.empty()) {
      vec3 d;
      gMap.at(l, 0, &d);
      for (float q : {1.f, -1.f}) {
        vec3 n{0, 0, q}, r{q, 0, 0};
        decal(m, vec3{0, 2.62f, 0} + n * .11f - r * .45f, r * .9f, {0, .28f, 0}, dot(r, d) > 0 ? tOneWay : tOneWayL);
      }
      break;
    }
  solid(SOL_CYL, c.p, {.15f, 0, .15f}, 0, 0, 8, 8, SF_METAL, true);
}
