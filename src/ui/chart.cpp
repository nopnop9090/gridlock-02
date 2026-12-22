// GRIDLOCK '02 - the city plan: drawing it
#include "ui/chart.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "platform/gl.h"
#include "core/math.h"
#include "core/random.h"
#include "render/program.h"
#include "map/layout.h"
#include "map/jersey.h"
#include "map/blocks.h"
#include "map/roads.h"
#include "world/kit.h"
#include "world/world.h"
#include "ui/dash.h"
#include "player/player.h"
#include "player/player_step.h"
#include "ui/ink.h"

// ---- drawing it -------------------------------------------------------------
void Chart::fill(const Poly &q, vec4 c) {
  const size_t N = q.size();
  if (N < 3) return;
  float s = polyArea(q) > 0 ? 1.f : -1.f;
  std::vector<vec2> u(N);
  vec2 m{0, 0};
  for (size_t i = 0; i < N; i++) {
    m = m + q[i] * (1.f / N);
    vec2 a = norm(q[i] - q[(i + N - 1) % N]), b = norm(q[(i + 1) % N] - q[i]), k = norm(vec2{a.y + b.y, -a.x - b.x} * s);
    u[i] = k * (1 / std::max(.4f, dot(k, vec2{b.y, -b.x} * s)));
  }
  for (size_t i = 0; i < N; i++) {
    size_t j = (i + 1) % N;
    put(m, {0, 0}, 0, 0, 0, c);
    put(q[i], u[i], 0, 0, 0, c);
    put(q[j], u[j], 0, 0, 0, c);
    for (int k : {0, 1, 2, 0, 2, 3}) {
      bool a = k == 0 || k == 3;
      put(q[a ? i : j], u[a ? i : j], 0, 0, k > 1 ? 1.f : 0.f, c);
    }
  }
}

void Chart::disc(float x, float z, float r, vec4 c, float ry) {
  Poly q;
  for (int i = 0; i < 28; i++) q.push_back({x + r * cosf(TAU * i / 28), z + (ry > 0 ? ry : r) * sinf(TAU * i / 28)});
  fill(q, c);
}

void Chart::band(const std::vector<vec2> &p, float hw, float least, vec4 c) {
  const size_t N = p.size();
  if (N < 2) return;
  std::vector<vec2> u(N);
  for (size_t i = 0; i < N; i++) {
    vec2 a = norm(p[std::max<size_t>(i, 1)] - p[std::max<size_t>(i, 1) - 1]), b = norm(p[std::min(i + 1, N - 1)] - p[std::min(i + 1, N - 1) - 1]),
         k = norm(vec2{-a.y - b.y, a.x + b.x});
    u[i] = k * (1 / std::max(.5f, dot(k, vec2{-b.y, b.x})));
  }
  for (size_t i = 0; i + 1 < N; i++) {
    vec2 a = p[i], b = p[i + 1], ua = u[i], ub = u[i + 1];
    put(a, ua, hw, least, 0, c);
    put(b, ub, hw, least, 0, c);
    put(b, ub * -1.f, hw, least, 0, c);
    put(a, ua, hw, least, 0, c);
    put(b, ub * -1.f, hw, least, 0, c);
    put(a, ua * -1.f, hw, least, 0, c);
    for (float s : {1.f, -1.f})
      for (int k : {0, 1, 2, 0, 2, 3}) {
        bool e = k == 0 || k == 3;
        put(e ? a : b, (e ? ua : ub) * s, hw, least, k > 1 ? 1.f : 0.f, c);
      }
  }
}

std::vector<vec2> Chart::flatten(const std::vector<vec3> &p, float ext) {
  std::vector<vec2> o;
  for (vec3 v : p)
    if (o.empty() || len(vec2{v.x, v.z} - o.back()) > .5f) o.push_back({v.x, v.z});
  if (ext > 0 && o.size() > 1) {
    o.front() = o.front() - norm(o[1] - o[0]) * ext;
    size_t k = o.size() - 1;
    o[k] = o[k] + norm(o[k] - o[k - 1]) * ext;
  }
  return o;
}

void Chart::build() {
  auto C = [](unsigned h, float a = 1) { return Ink::C(h, a); };
  const float FAR = 4200;
  const vec4 road = C(ROAD), walk = C(WALK), dim = C(0x403e46);
  // the land, with streets in it and blocks laid on top; beyond the edge of play the grid goes on, fainter
  rect(SHORE_W, -FAR, SHORE_E, FAR, C(0x5b5860));
  rect(SHORE_W, stZ(ST_HI) - 6, SHORE_E, stZ(ST_LO) + 6, road);
  rect(SHORE_E + 235, -FAR, FAR, FAR, C(0x3f3d44));
  for (int i = -1; i < AV_N; i++)
    for (int k = 21; k < 86; k++) {
      if (k >= ST_LO && k < ST_HI) continue;
      float x0 = i < 0 ? SHORE_W + 6 : avX(i) + 9, x1 = i + 1 < AV_N ? avX(i + 1) - 9 : SHORE_E - 24;
      if (x0 > x1 || (i >= A8 && i < A5 && k >= 59)) continue;
      rect(x0, stZ(k + 1) + 6, x1, stZ(k) - 6, dim);
    }
  rect(SHORE_W, stZ(ST_HI) - 6, avX(A12) - 13, stZ(ST_LO) + 6, walk);
  rect(avX(A1) + 8, stZ(ST_HI) - 6, EDR_X - EDR_HW, stZ(ST_LO) + 6, C(0x44424a));
  for (int k : {59, 42, 34}) rect(avX(A1), stZ(k) - 9, EDR_X, stZ(k) + 9, road);
  rect(PARK_X0, -FAR, PARK_X1, PARK_Z1, C(GREEN));
  disc(POND.x, POND.y, POND_R, C(WATER));
  {
    static const vec2 lawn[] = {{360, -1000}, {470, -1120}, {600, -1230}, {390, -1260}, {700, -1150}};
    for (vec2 q : lawn) disc(q.x, q.y, 34, C(0x4c7a40), 24);
    std::vector<vec2> w;
    for (int i = 0; i <= 40; i++) {
      float t = i / 40.f;
      w.push_back({lerp(300, 760, t), -950 - 90 * sinf(t * PI * 1.6f) - 60 * t});
    }
    band(w, 2.2f, .8f, C(0x8a8a68));
    w.clear();
    for (int i = 0; i <= 40; i++) {
      float t = i / 40.f;
      w.push_back({420 + 60 * sinf(t * 5), lerp(-935, -1420, t)});
    }
    band(w, 2.2f, .8f, C(0x8a8a68));
    w.clear();
    for (int i = 0; i <= 40; i++) {
      float t = i / 40.f;
      w.push_back({lerp(770, 300, t), -1180 - 60 * sinf(t * 6)});
    }
    band(w, 5, .9f, C(0x9a9484));
  }
  cut({0, 0}, 1e9f);
  // blocks and what stands on them
  std::vector<std::vector<Kit::Lot>> lots(gMap.block.size());
  World::parallel((int)gMap.block.size(), [&](int i) { lots[i] = Kit::plan(gMap.block[i]); });
  for (size_t i = 0; i < gMap.block.size(); i++) {
    const Block &b = gMap.block[i];
    if (b.special == BK_PARK) continue;
    if (b.special != BK_BRYANT)
      for (auto &p : b.pad) fill(p, walk);
    for (auto &l : lots[i]) {
      float k = sat(l.H / 150);
      fill(insetPoly(l.p, [](vec2) { return .5f; }), Ink::lit(C(0x2a2930), 1 + .75f * k));
    }
    if (b.special != BK_CITY && b.special != BK_SKATE) special(b);
    cut({(b.x0 + b.x1) * .5f, (b.z0 + b.z1) * .5f}, 120);
  }
  rect(-80, stZ(47) - 6, 80, stZ(47) + 6, C(0x6d6455));  // the skate block has no traffic
  for (int i = 1; i < 4; i++) {
    vec4 c = C(0x2b5a70, .75f - i * .17f);
    float o = 9.f * i;
    band({{SHORE_W - o, -FAR}, {SHORE_W - o, FAR}}, .7f, .5f, c);
    band({{SHORE_E + o, -FAR}, {SHORE_E + o, FAR}}, .7f, .5f, c);
    band({{SHORE_E + 235 - o, -FAR}, {SHORE_E + 235 - o, FAR}}, .7f, .5f, c);
    band({{NJ_SHORE + o, -FAR},
          {NJ_SHORE + o, YARD_Z0 - o},
          {YARD_X + o, YARD_Z0 - o},
          {YARD_X + o, YARD_Z1 + o},
          {NJ_SHORE + o, YARD_Z1 + o},
          {NJ_SHORE + o, FAR}},
         .7f, .5f, c);
  }  // lines in the water along the banks
  // the shore: piers, the ship, the ferry docks
  struct P {
    float x, z0, z1;
    int k;
  };
  static const P pier[] = {{-606, -902, -866, 1}, {-700, -676, -618, 1}, {-700, -314, -232, 1}, {-556, -140, -124, 0}, {-700, 2, 23, 0},
                           {-650, 168, 214, 2},   {-590, 262, 274, 0},   {-560, 320, 331, 0},   {-520, 414, 424, 0},   {-540, 466, 524, 1},
                           {-630, 618, 676, 0},   {-690, 772, 830, 2},   {-566, 926, 966, 0},   {-600, 1000, 1050, 1}};
  for (auto &p : pier) {
    rect(p.x, p.z0, SHORE_W + 1, p.z1, C(0x5a5650));
    if (p.k == 1) rect(p.x + 6, p.z0 + 5, SHORE_W - 14, p.z1 - 5, C(0x35333a));
    if (p.k == 2) rect(p.x + 8, p.z0 + 6, SHORE_W - 40, p.z1 - 6, C(GREEN));
  }
  fill({{-488, 30}, {-618, 27}, {-690, 37}, {-702, 40}, {-702, 52}, {-690, 56}, {-638, 67}, {-512, 67}, {-488, 61}}, C(0x5c666e));
  for (vec2 h : {vec2{-502, 948}, vec2{-525, 948}, vec2{-548, 948}}) disc(h.x, h.y, 7, C(0x2c2b31));
  // New Jersey: the bank, the cliff, the town, the quarry
  Poly low = {{NJ_TOP - 10, -FAR}, {NJ_SHORE, -FAR}, {NJ_SHORE, FAR}, {NJ_TOP - 10, FAR}};
  fill(low, C(0x4f5146));
  rect(NJ_SHORE - 1, YARD_Z0, YARD_X, YARD_Z1, C(0x5a5650));
  rect(NJ_SHORE, 482, YARD_X - 30, 545, C(0x474349));
  rect(NJ_SHORE, 636, YARD_X - 60, 694, C(0x474349));
  fill({{-1147, 594}, {-1121, 594}, {-1121, 822}, {-1134, 846}, {-1147, 822}}, C(0x6b3a34));
  for (vec4 j : {vec4{-1186, -452, -446, 0}, vec4{-1186, -402, -396, 0}, vec4{-1186, -352, -346, 0}}) rect(NJ_SHORE, j.y, j.x, j.z, C(0x5a5650));
  rect(-1290, -232, -1273, -98, C(0x35333a));
  rect(-1289, -694, -1273, -590, C(0x35333a));
  rect(-1290, 270, -1274, 400, C(0x35333a));
  for (int i = 0; i < 6; i++) disc(-1291, 745 + i * 34.f, 13, C(0x6a6a64));
  std::vector<vec2> edge;
  for (float z = -1700; z <= 1500; z += 12) edge.push_back({brink(z), z});
  for (size_t i = 0; i + 1 < edge.size(); i++) fill({{-FAR, edge[i].y}, edge[i], edge[i + 1], {-FAR, edge[i + 1].y}}, C(LAND));
  rect(-FAR, -FAR, NJ_TOP, -1690, C(LAND));
  rect(-FAR, 1490, NJ_TOP, FAR, C(LAND));
  band(edge, 1.6f, 1.1f, C(0x8c7f6c));
  for (size_t i = 0; i < edge.size(); i++)
    band({edge[i], edge[i] + vec2{11.f + 4 * (i & 1), 0}}, .8f, .5f, C(0x8c7f6c, .8f));  // hachures down the cliff face
  for (int k = -1; k < 10; k++)
    for (int i = 0; i < 4; i++) {
      float x0 = i == 0 ? NJ_TOP - 6 : NJ_AV[i - 1] - 8, x1 = i < 3 ? NJ_AV[i] + 8 : -2100, z0 = k < 0 ? -1240 : NJ_ST[k] + 8,
            z1 = k < 9 ? NJ_ST[k + 1] - 8 : 700;
      if (i == 0 && k == 9) continue;
      if (x0 - x1 < 10) continue;
      rect(x1, z0, x0, z1, C(0x38363d));
      if (i == 1 || i == 2) {
        float x = x1 + 7;
        Rng r(k * 5 + i);
        while (x < x0 - 18) {
          float w = r.r(12, 20);
          for (int s = 0; s < 2; s++) {
            float d = r.r(13, 22), z = s ? z1 - 5 - d : z0 + 5;
            rect(x, z, x + w, z + d, Ink::lit(C(0x2b2a30), r.r(1, 1.3f)));
          }
          x += w + r.r(3, 8);
        }
      }
    }
  rect(PIT_X0, PIT_Z0, PIT_X1, PIT_Z1, C(0x6a5c42));
  rect(PIT_X0 + 18, PIT_Z0 + 18, PIT_X1 - 18, PIT_Z1 - 18, C(SAND));
  {
    std::vector<vec2> t;
    for (size_t i = 0; i < njCourse().p.size(); i += 6) t.push_back({njCourse().p[i].x, njCourse().p[i].z});
    t.push_back(t[0]);
    band(t, 3.4f, 1, C(0x4e4130));
  }
  rect(-1310, -1240, RIVER_RD + 8, -1000, C(0x4f5146));
  // roads over it all, so that none is thinner than a line can be
  for (int pass = 0; pass < 2; pass++)
    for (auto &r : gMap.road) {
      bool high = r.kind == RK_BRIDGE;
      if (high != (pass == 1)) continue;
      auto p = flatten(r.p, high ? 1.f : 4.f);
      float hw = r.kind == RK_JERSEY && r.hw > 12 ? 12.f : r.hw;
      if (high) band(p, hw + 3, 2.4f, C(0x201e25));
      if (r.kind == RK_JERSEY) band(p, hw + 1.8f, 1.1f, C(0x33313a));
    }
  for (int pass = 0; pass < 2; pass++)
    for (auto &r : gMap.road) {
      bool high = r.kind == RK_BRIDGE;
      if (high != (pass == 1)) continue;
      float hw = r.kind == RK_JERSEY && r.hw > 12 ? 12.f : r.hw;
      band(flatten(r.p, high ? 1.f : 4.f), hw,
           r.kind == RK_AVENUE || r.kind == RK_BROADWAY ? 1.1f
           : high                                       ? 1.2f
                                                        : .7f,
           r.kind == RK_BROADWAY ? C(HOT)
           : high                ? C(0xc8bba2)
                                 : road);
    }
  for (float x : {BR_TOWER_E, BR_TOWER_W})
    for (float s : {-1.f, 1.f}) rect(x - 5, BR_Z + s * 15 - 4, x + 5, BR_Z + s * 15 + 4, C(0xb0563a));
}

// Outlines of the great buildings, each in a warmer tone than the rows around it.
void Chart::special(const Block &b) {
  const vec4 c = Ink::C(0x5c4b37), hi = Ink::C(0x8f7043), g = Ink::C(GREEN);
  const float x0 = b.x0 + 6, x1 = b.x1 - 6, z0 = b.z0 + 6, z1 = b.z1 - 6, cx = (x0 + x1) * .5f, cz = (z0 + z1) * .5f;
  auto whole = [&](vec4 k) {
    for (auto &p : b.pad) fill(insetPoly(p, [](vec2) { return 6.f; }), k);
  };
  switch (b.special) {
    case BK_GARDEN:
      rect(cx + 34, z0, x1, z1, c);
      disc(cx - 14, cz, 34, hi, 25);
      break;
    case BK_BRYANT:
      if (b.n == 41) break;
      {
        float a = avX(b.i) + avHW(b.i), e = avX(b.i + 1) - avHW(b.i + 1), t = b.z0, u = b.z1;
        rect(a, t, e, u, Ink::C(WALK));
        rect(a + 7, t + 8, a + 84, u - 8, g);
        rect(a + 18, t + 22, a + 74, u - 22, Ink::C(0x4c7a40));
        rect(a + 96, t + 10, e - 8, u - 10, hi);
      }
      break;
    case BK_EMPIRE:
      whole(c);
      rect(cx - 8, cz - 16, cx + 46, cz + 16, hi);
      break;
    case BK_ROCK:
      whole(c);
      if (b.n == 49)
        rect(x0 + 8, cz - 11, cx + 8, cz + 11, hi);
      else
        rect(x0 + 6, z0 + 4, x0 + 40, z1 - 4, hi);
      rect(cx + 18, cz - 9, x1 - 8, cz + 9, Ink::C(WALK));
      break;
    case BK_PATRICK:
      rect(x0, cz - 13, x1 - 40, cz + 13, hi);
      rect(cx - 2, cz - 22, cx + 14, cz + 22, hi);
      break;
    case BK_CIRCLE:
      whole(c);
      break;
    case BK_JAVITS:
      rect(x0 + 4, z0 - 4, x1 - 4, z1 + 4, Ink::C(0x465a5c));
      rect(x0 + 30, z0 - 4, x1 - 30, z1 + 4, Ink::C(0x5a7376));
      break;
    case BK_CHRYSLER:
      whole(c);
      rect(x0 + 12, cz - 15, x0 + 42, cz + 15, hi);
      break;
    case BK_CENTRAL:
      whole(c);
      rect(x0 + 10, z0 + 4, x1 - 60, z1 - 4, hi);
      break;
    case BK_LEVER:
      rect(x0, z0 + 8, x0 + 60, z1 - 8, c);
      rect(cx + 20, z0, x1, z1, c);
      break;
    default:
      whole(c);
  }
}

void Chart::init() {
  prog = makeProg("plan", VS_PLAN, FS_PLAN, "", false, false);
  build();
  cut({0, 0}, 1e9f);
  n = (GLsizei)vb.size();
  auto arrays = [](GLuint &a, GLuint &b) {
    glGenVertexArrays(1, &a);
    glGenBuffers(1, &b);
    glBindVertexArray(a);
    glBindBuffer(GL_ARRAY_BUFFER, b);
    static const int k[] = {2, 2, 3};
    size_t o = 0;
    for (int i = 0; i < 3; i++) {
      glEnableVertexAttribArray(i);
      glVertexAttribPointer(i, k[i], GL_FLOAT, 0, sizeof(V), (void *)o);
      o += k[i] * 4;
    }
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, 1, sizeof(V), (void *)o);
  };
  arrays(vao, vbo);
  glBufferData(GL_ARRAY_BUFFER, vb.size() * sizeof(V), vb.data(), GL_STATIC_DRAW);
  arrays(rao, rbo);
  std::vector<V>().swap(vb);
  auto mid = [](int i, int k) { return vec2{avX(i) + AV_P * .5f, stZ(k) - ST_P * .5f}; };
  marks = {{"TIMES SQUARE", {bwayX(150), 150}, 0}, {"CENTRAL PARK", {520, -1105}, 0},       {"GRAND TERMINAL", mid(APARK, 42), 0},
           {"EMPIRE TOWER", mid(A6, 33), 0},       {"THE GARDEN", mid(A8, 33), 0},          {"HUDSON BRIDGE", {-880, BR_Z - 34}, 0},
           {"MERIDIAN CENTER", mid(A6, 49), 0},    {"CONVENTION CENTER", {-352, 798}, 0},   {"BUS TERMINAL", {176, 456}, 0},
           {"USS VIGILANCE", {-600, 46}, 0},       {"THE SKATE BLOCK", {0, 0}, 0},          {"COLUMBUS CIRCLE", {264, -912}, 1},
           {"PUBLIC LIBRARY", {735, 456}, 1},      {"HERALD SQUARE", {bwayX(960), 960}, 1}, {"POST OFFICE", mid(A9, 33), 1},
           {"CROWN TOWER", mid(ALEX, 42), 1},      {"ST. PATRICK'S", mid(A5, 50), 1},       {"THE CONCERT HALL", mid(A7, 56), 1},
           {"MODERN ART", mid(A6, 53), 1},         {"GRAND PLAZA", mid(A6, 58), 1},         {"SHIP TERMINAL", {-596, -273}, 1},
           {"HELIPORT", {-522, 946}, 1},           {"GREEN PIER", {-566, 191}, 1},          {"FERRIES", {-510, 495}, 1},
           {"QUARRY MOTOCROSS", {-1696, 606}, 0},  {"EXPORT TERMINAL", {-1208, 585}, 0},    {"CLIFF ROAD", {-1352, 110}, 1},
           {"MARINA", {-1222, -399}, 1},           {"COFFEE WORKS", {-1240, -165}, 1},      {"TANK FARM", {-1291, 830}, 1},
           {"SLANT TOWER", mid(ALEX, 53), 1}};
  for (int law = 0; law < 2; law++) {
    std::vector<const void *> seen;
    for (auto &j : gMap.node) {
      auto &r = player.refuge(j.p, law);
      if (std::find(seen.begin(), seen.end(), &r) != seen.end()) continue;
      seen.push_back(&r);
      fixed.push_back({r.p, law ? 0x3d7bffu : 0xf4f1e8u, law ? BI_PRECINCT : BI_HOSPITAL, false, r.name});
    }
  }
  fixed.push_back({{-33, 0, -1}, 0x62d884, BI_SKATE, false, "THE SKATE BLOCK"});
}
