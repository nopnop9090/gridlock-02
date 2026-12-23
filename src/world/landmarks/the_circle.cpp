// GRIDLOCK '02 - the concert hall and the circle

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "map/jersey.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"
#include "world/landmarks/east_parts.h"

// ---- the concert hall, the needle beside it, the tea room and the black wedge ----
void Kit::East::hall(const Block &b) {
  street(b);
  const float x0 = 453, x1 = 500, z0 = -745.5f, z1 = -695.5f;
  Finish tc = S(0x9a6a4a, M_STONE, .8f, 0, .6f), dk = S(0x7d5238, M_STONE, .8f, 0, .8f), wn = curtain(0x4a3a28, 1);
  Poly p = rc(x0, x1, z0, z1);
  solidP(p, 0, 27);
  for (int i = 0; i < 4; i++) {
    MB w = fr(p[i], p[(i + 1) & 3], C);
    float L = len(p[(i + 1) & 3] - p[i]);
    int n = i == 2 ? 7 : 8;
    bool front = i == 2;
    if (i == 1) {
      w.st = S(0x7a4a34, M_BRICK, .9f);
      w.quad({0, 0, 0}, {L, 0, 0}, {L, 27, 0}, {0, 27, 0});
      continue;
    }
    for (int j = 0; j < n; j++) {
      float a = L * j / n, c = L * (j + 1) / n, mid = (a + c) * .5f;
      bool door = front && j > 0 && j < n - 1;
      if (!nr) {
        w.st = tc;
        if (!j) w.quad({0, 0, 0}, {L, 0, 0}, {L, 27, 0}, {0, 27, 0});
        w.st = wn;
        for (vec2 y : {vec2{door ? 0 : 1.2f, 5.7f}, vec2{10, 16.3f}, vec2{20.4f, 23.6f}})
          w.quad({mid - 1.8f, y.x, .05f}, {mid + 1.8f, y.x, .05f}, {mid + 1.8f, y.y, .05f}, {mid - 1.8f, y.y, .05f});
        continue;
      }
      Arch g{mid, 2, door ? 0 : 1.2f, 4.2f, 2};
      arched(w, a, c, 0, 8, g, 1, dk, dk);
      if (door)
        pane(w, g, -1, S({1, 1, 1}, M_SIGN, .5f, .04f), &tEntry);
      else
        pane(w, g, -1, wn, nullptr, j * 20.f);
      archTrim(w, g, .4f, .25f, tc);
      Arch u{mid, 1.7f, 10, 15, 1.7f};
      arched(w, a, c, 9, 19, u, .7f, tc, dk);
      pane(w, u, -.7f, wn, nullptr, j * 20.f);
      archTrim(w, u, .35f, .3f, S(0xac7c5c, M_STONE, .8f));
      w.st = tc;
      w.quad({a, 8, 0}, {c, 8, 0}, {c, 9, 0}, {a, 9, 0});
      w.quad({a, 19, 0}, {c, 19, 0}, {c, 27, 0}, {a, 27, 0});
      w.st = wn;
      w.quadUV({mid - 1.6f, 20.4f, .05f}, {mid + 1.6f, 20.4f, .05f}, {mid + 1.6f, 23.6f, .05f}, {mid - 1.6f, 23.6f, .05f},
               {j * 7.f, 0, j * 7.f + 3.2f, 3.9f});
      if (nr) {
        w.st = tc;
        w.bbox({a - .35f, 9, 0}, {a + .35f, 25, .4f}, 16);
        if (!door || j % 2) decal(w, {c - 1.0f, 1.4f, .12f}, {1.7f, 0, 0}, {0, 1.8f, 0}, tPost[(i + j) % 3], .03f);
      }
    }
    if (front) {
      decal(w, {L * .5f - 9, 8.05f, .7f}, {18, 0, 0}, {0, 2.5f, 0}, tConcert, .06f);
      if (nr) {
        w.st = bronze();
        w.bbox({L * .5f - 13, 6.9f, 0}, {L * .5f + 13, 7.3f, 3.6f});
        w.st = lit(0xffdca0, .3f);
        for (int j = 0; j < 13; j++) w.box({L * .5f - 12 + j * 2, 6.88f, 2}, {.2f, .03f, .2f});
        for (int j = 0; j < 3; j++) flag(xform(w.X, {L * .5f - 6 + j * 6, 11, .6f}), 4.5f, tFlags[j * 4], PI / 2, 2.2f);
      }
    }
  }
  cornice(p, 8.2f, 1, .6f, tc);
  cornice(p, 18.6f, .9f, .5f, tc);
  cornice(p, 25.6f, 2, 1.3f, tc);
  lid(p, 27, roofing());
  parapet(p, 27, 1.2f, tc);
  prism(rc(x0 + 4, x1 - 8, z0 + 16, z1 - 4), 27, 47, S(0x8a5a40, M_BRICK, .9f), 3);
  hip(x0 + 2, x1 - 2, z0 + 2, z0 + 15, 27, 33, 5, S(0x5a4a42, M_ROOF));
  if (nr) k.waterTower({x0 + 12, 47, z1 - 14}, 1);
  // the needle: sixty storeys, five windows wide, belts of green and ochre
  {
    Poly q = rc(502, 519.5f, z0, -713);
    shopRow(q[2], q[3], C, 5.1f, 0x8a5230, 71);
    for (int i : {0, 1, 3}) wall(q[i], q[(i + 1) & 3], C, C + 5.1f, S(0x9a5a36, M_BRICK, .9f));
    solidP(q, 0, 6);
    tower({{q, 150}, {rc(502, 519.5f, z0 + 4, -716), 231}}, C + 5.1f, face(0x8f6446, 7), S(0x6a3a22, M_STONE, .8f), 13, 0, 0, 0, 6.8f);
    for (int i = 1; i < 14; i++)
      course(i < 9 ? q : rc(502, 519.5f, z0 + 4, -716), 5 + i * 16.4f, .8f, .18f, S(i & 1 ? 0x3a5a48 : 0xc89a4a, M_STONE, .7f, 0, 1));
    Poly o = rc(502, 519.5f, z0 + 4, -716);
    for (int i : {0, 2}) {
      MB w = fr(o[i], o[(i + 1) & 3], 231);
      w.st = iron();
      w.bbox({-.4f, 0, 0}, {17.9f, 3.4f, 1.6f}, 16);
    }
  }
  {
    Poly q = rc(521.5f, 529.5f, z0, -713);
    solidP(q, 0, 15);
    walls(q, C, 15, S(0x9a3a2a, M_BRICK, .9f));
    lid(q, 15, roofing());
    cornice(q, 14, 1, .5f, gold());
    MB w = fr(q[2], q[3], C);
    w.st = S(0x7a1420, M_CLOTH, .8f);
    w.quad({.6f, 3.9f, 0}, {7.4f, 3.9f, 0}, {7.4f, 3.1f, 2.4f}, {.6f, 3.1f, 2.4f});
    decal(w, {.4f, 4.2f, .15f}, {7.2f, 0, 0}, {0, 1.16f, 0}, tVaria, .12f);
    decal(w, {3, 0, .06f}, {2, 0, 0}, {0, 2.9f, 0}, tEntry, .04f);
    w.st = S({1, 1, 1}, M_WINDOW, .3f);
    for (float x : {.6f, 5.4f}) w.quadUV({x, 1, .06f}, {x + 2, 1, .06f}, {x + 2, 2.9f, .06f}, {x, 2.9f, .06f}, {.5f, .6f, 2.6f, 2.6f});
    w.st = wn;
    for (int j = 0; j < 2; j++)
      for (int i = 0; i < 3; i++) {
        float x = .8f + i * 2.3f, y = 6.4f + j * 3.6f;
        w.quadUV({x, y, .06f}, {x + 1.7f, y, .06f}, {x + 1.7f, y + 2.4f, .06f}, {x, y + 2.4f, .06f},
                 {i * 3.2f, j * 3.9f, i * 3.2f + 1.6f, j * 3.9f + 3.5f});
      }
  }
  {
    Poly q = {{531.5f, -697}, {563, -697}, {567, -712}, {567, z0}, {543, z0}, {531.5f, -735}};
    for (size_t i = 0; i < 6; i++) lobby(q[i], q[(i + 1) % 6], C, 8.6f, S(0x24262a, M_METAL, .3f, 0, .5f), (int)i, i == 3);
    solidP(q, 0, C + 8.6f);
    prism(q, C + 8.6f, 196, curtain(0x14161a, 3), 17);
    Poly u = {{543, -701}, {559, -701}, {563, -714}, {563, z0 + 3}, {546, z0 + 3}, {538, -733}};
    prism(u, 196, 218, curtain(0x14161a, 3), 19);
    if (nr) ribs(q[4], q[5], C + 8.6f, 196, 3.2f, .1f, .3f, S(0x3a3c40, M_METAL, .3f));
  }
  plain(502, 529.5f, -711, z1, 52, 0x8a5a44, 7, 0xc8bca2, 141, 1);
  plain(569, 603, z0, z1, 102, 0xb0a288, 2, 0xc8bca2, 143, 7);
}

// ---- the circle: a column in the middle of the traffic, a curved white museum piece, the big hotel sign over the park ----
void Kit::East::circle(const Block &b) {
  keep.push_back({268, 292, -905, -840});
  street(b);
  const vec3 o{264, 0, -912};
  Finish wh = S(0xd8d6ce, M_STONE, .6f, 0, 1);
  // island with ringed steps, rim, fountains and the column with its rostra and the navigator on top
  cyl(o, C + .02f, 4.6f, 4.5f, 40, S(0xb4aca0, M_STONE, .7f, 0, 1), SF_CONCRETE);
  cyl(o + vec3{0, C, 0}, .45f, 3.2f, 3.1f, 36, granite(0x9a948c), SF_CONCRETE);
  cyl(o + vec3{0, C + .45f, 0}, .5f, 2.4f, 2.3f, 30, granite(0x8a847c), SF_CONCRETE);
  box(o + vec3{-1.3f, C + .95f, -1.3f}, o + vec3{1.3f, 4.2f, 1.3f}, granite(0xa09a92), SF_CONCRETE);
  box(o + vec3{-1.6f, 4.2f, -1.6f}, o + vec3{1.6f, 4.6f, 1.6f}, granite(0xa09a92));
  column(o + vec3{0, 4.6f, 0}, 15.2f, .85f, granite(0xa8a29a));
  if (nr) {
    k.solid(SOL_CYL, o, {.9f, 0, .9f}, 0, 4, 22, 22, SF_CONCRETE);
    for (float y : {8.f, 11.f, 14.f})
      for (float e : {-1.f, 1.f}) {
        m.st = bronze();
        m.cyl(o + vec3{0, y, 0}, o + vec3{e * 1.9f, y + .25f, 0}, .32f, .08f, 8);
      }
    m.st = gold();
    for (int i = 0; i < 4; i++) {
      float a = TAU * i / 4 + PI / 4;
      jet(o + vec3{cosf(a) * 2.8f, C + .46f, sinf(a) * 2.8f});
    }
    std::vector<vec3> r;
    for (int i = 0; i <= 20; i++) {
      float a = TAU * i / 20;
      r.push_back(o + vec3{cosf(a) * 3.12f, C + .46f, sinf(a) * 3.12f});
    }
    k.rail(r, SF_CONCRETE, "Circle Ledge");
  }
  figure(o + vec3{0, 19.8f, 0}, PI / 2, 1.9f, S(0xc8c4ba, M_STONE, .7f), standing(), true);
  // the white building: a shallow curve facing the column, lollipop arcade at its foot, portholes up its edges, loggia on top
  auto xw = [](float z) { return 277.6f + .1853f * (z + 903) + 1.2f; };
  Poly p = {{xw(-860), -860}, {322, -860}, {322, -897.5f}};
  const int na = nr ? 14 : 6;
  float a0 = atan2f(-897.5f + 912, 297.f - 264), a1 = atan2f(-880.8f + 912, xw(-880.8f) - 264);
  for (int i = 0; i <= na; i++) {
    float a = lerp(a0, a1, (float)i / na);
    p.push_back({264 + cosf(a) * 36, -912 + sinf(a) * 36});
  }
  const float H = 43;
  for (size_t i = 0; i < p.size(); i++) wall(p[i], p[(i + 1) % p.size()], i < 3 || i + 1 == p.size() ? C : 5.6f, H, wh);
  lid(p, H, roofing());
  if (nr)
    for (size_t i = 1; i + 1 < p.size(); i++) k.solidPoly({p[0], p[i], p[i + 1]}, 0, H, SF_CONCRETE);
  course(p, 5.4f, .7f, .3f, wh);
  course(p, 38, .5f, .25f, wh);
  course(p, H - .6f, .9f, .3f, wh);
  {
    float L = 36 * (a1 - a0);
    int n = 9;
    for (int i = 0; i < n; i++) {
      float a = lerp(a0, a1, (i + .5f) / n);
      vec3 c{264 + cosf(a) * 35.8f, C, -912 + sinf(a) * 35.8f}, d{-cosf(a), 0, -sinf(a)}, s{-sinf(a), 0, cosf(a)};
      m.st = wh;
      m.cyl(c, c + vec3{0, 3.2f, 0}, .28f, .24f, nr ? 10 : 5, false);
      m.cyl(c + vec3{0, 3.9f, 0} - d * .2f, c + vec3{0, 3.9f, 0} + d * .2f, .95f, .95f, nr ? 24 : 8);
      m.st = S(0x3a6a4a, M_STONE, .3f);
      m.cyl(c + vec3{0, 3.9f, 0} + d * .2f, c + vec3{0, 3.9f, 0} + d * .22f, .55f, .55f, nr ? 20 : 6);
      MB w = k.facade(c + d * .25f - s * (L / n * .5f), s, d);
      Arch g{L / n * .5f, L / n * .36f, 38.8f, 41, L / n * .36f};
      pane(w, g, .02f, curtain(0x3a3630, 1));
      archTrim(w, g, .2f, .25f, wh);
      if (nr)
        for (int j = 0; j < 9; j++)
          if (i == 0 || i == n - 1 || j == 0 || j == 8) {
            m.st = dark();
            vec3 q = c + d * .22f + vec3{0, 7.6f + j * 3.5f, 0};
            m.cyl(q, q + d * .05f, .42f, .42f, 14);
            m.st = wh;
            hoop(q + d * .05f, s, {0, 1, 0}, .5f, .07f, 14);
          }
    }
    m.st = dark();
    for (int i = 0; i < na; i++) {
      vec2 e = p[3 + i], f = p[4 + i];
      vec2 in = norm(e - vec2{264, -912}) * 1.2f;
      m.quad({e.x + in.x, C, e.y + in.y}, {f.x + in.x, C, f.y + in.y}, {f.x + in.x, 5.6f, f.y + in.y}, {e.x + in.x, 5.6f, e.y + in.y});
    }
  }
  for (size_t i : {(size_t)2, p.size() - 1}) {  // the two straight sides: portholes down the edges, show windows and posters at the pavement
    MB w = fr(p[i], p[(i + 1) % p.size()], C);
    float L = len(p[(i + 1) % p.size()] - p[i]);
    int n = (int)(L / 5);
    for (int j = 0; j < n; j++) {
      float x = L * (j + .5f) / n;
      if (j % 2) {
        decal(w, {x - 1.1f, 1.1f, .06f}, {2.2f, 0, 0}, {0, 2.4f, 0}, tPost[j % 3], .03f);
        continue;
      }
      Arch g{x, 1.5f, .4f, 2.9f, 1.5f};
      pane(w, g, .05f, curtain(0x3a3630, 1), nullptr, j * 9.f);
      if (nr) archTrim(w, g, .25f, .2f, wh);
      Arch t{x, 1.5f, 38.8f, 41, 1.5f};
      pane(w, t, .05f, curtain(0x3a3630, 1));
    }
    if (nr)
      for (int j = 0; j < 9; j++)
        for (float x : {1.f, 2.6f, L - 2.6f, L - 1}) {
          if (j && j < 8 && fabsf(x - L * .5f) < L * .5f - 2) continue;
          float y = 7.6f + j * 3.5f;
          w.st = dark();
          w.cyl({x, y, 0}, {x, y, .05f}, .42f, .42f, 14);
        }
  }
  // forecourt: a curved bench of granite that begs to be ground
  if (nr) {
    std::vector<vec3> r;
    for (int i = 0; i <= 12; i++) {
      float a = lerp(a0 + .10f, a1 - .10f, i / 12.f);
      r.push_back({264 + cosf(a) * 28.5f, C + .46f, -912 + sinf(a) * 28.5f});
    }
    for (int i = 0; i < 12; i++) {
      vec3 c = (r[i] + r[i + 1]) * .5f, d = r[i + 1] - r[i];
      float L = len(d), yaw = atan2f(d.z, d.x);
      MB w = k.mb();
      w.X = mAt({c.x, C, c.z}, yaw);
      w.st = granite(0x55524e);
      w.bbox({-L * .5f - .06f, 0, -.35f}, {L * .5f + .06f, .46f, .35f}, 4);
      k.solid(SOL_BOX, c, {L * .5f + .05f, 0, .35f}, yaw, 0, C + .46f, C + .46f, SF_CONCRETE, true);
    }
    for (auto &q : r) {
      vec3 d = norm(vec3{264, 0, -912} - vec3{q.x, 0, q.z}) * .33f;
      q = q + d;
    }
    k.rail(r, SF_CONCRETE, "Circle Bench");
  }
  // hotel with the red letters on its roof
  {
    Poly q = rc(344, 386, -897.5f, -858);
    shopRow(q[0], q[1], C, 5.1f, 0xc8bca2, 81);
    shopRow(q[2], q[3], C, 5.1f, 0xc8bca2, 83);
    for (int i : {1, 3}) wall(q[i], q[(i + 1) & 3], C, C + 5.1f, S(0xa08a70, M_BRICK, .9f));
    solidP(q, 0, 6);
    tower({{q, 62}, {rc(349, 381, -897.5f, -860), 104}, {rc(354, 376, -893, -864), 134}}, C + 5.1f, face(0xb09a80, 1), S(0xc8bca2, M_STONE, .8f, 0, .5f),
          21, 3.2f, .8f, .35f, 6.8f);
    MB w = k.facade({379, 134, -894}, {-1, 0, 0}, {0, 0, -1});
    w.st = iron();
    if (nr)
      for (int i = 0; i <= 8; i++) {
        w.cyl({i * 3.5f, 0, -.4f}, {i * 3.5f, 6.4f, -.4f}, .1f, .1f, 4, false);
        w.cyl({i * 3.5f, 0, -3}, {i * 3.5f, 5, -.4f}, .08f, .08f, 4, false);
      }
    decal(w, {0, 1.2f, 0}, {28, 0, 0}, {0, 4.8f, 0}, tSussex, .5f);
  }
  plain(324, 342, -897.5f, -858, 72, 0x9a8a74, 1, 0xc8bca2, 151, 4);
  plain(388, 427, -897.5f, -847.5f, 92, 0xb8a486, 2, 0xc8bca2, 153, 7, 62, 5);
  plain(xw(-858) + 1, 330, -858, -847.5f, 34, 0x7a4636, 0, 0xc8bca2, 157, 1);
  plain(332, 386, -856, -847.5f, 48, 0x8a7a66, 6, 0xc8bca2, 159, 1);
}

std::vector<Kit::East::Way> Kit::East::plan() {
  std::vector<Way> o = {{7.4f, true, {{440, -946},  {530, -948},  {600, -945},  {680, -944},  {722, -954},  {744, -984},  {738, -1020},
                                      {718, -1060}, {711, -1110}, {712, -1160}, {715, -1225}, {713, -1290}, {702, -1345}, {670, -1380},
                                      {610, -1393}, {540, -1391}, {470, -1392}, {400, -1386}, {346, -1364}, {318, -1318}, {309, -1260},
                                      {313, -1190}, {311, -1120}, {315, -1060}, {318, -1010}, {332, -972},  {370, -951},  {440, -946}}},
                        {6.4f, true, {{440, -922}, {440, -946}}},
                        {6.4f, true, {{616, -922}, {613, -936}, {606, -945}}},
                        {6.4f, true, {{275, -975}, {296, -978}, {322, -992}}},
                        {6.4f, true, {{781, -975}, {762, -977}, {744, -984}}},
                        {6.2f,
                         true,
                         {{275, -1190},
                          {313, -1187},
                          {380, -1180},
                          {450, -1172},
                          {502, -1161},
                          {544, -1161},
                          {584, -1161},
                          {640, -1165},
                          {712, -1160},
                          {742, -1160},
                          {781, -1160}}},
                        {10.5f, false, {{544, -1062}, {544, -1100}, {544, -1134}}},  // the mall
                        {3.4f, false, {{616, -945}, {606, -962}, {598, -990}, {600, -1022}, {612, -1050}, {634, -1066}, {649, -1059}}},
                        {3.4f, false, {{704, -1004}, {708, -985}, {702, -962}, {726, -946}, {760, -938}}},
                        {3.2f, false, {{612, -1050}, {585, -1052}, {544, -1062}}},
                        {3.2f, false, {{318, -968}, {345, -1002}, {398, -1026}, {470, -1044}, {520, -1056}, {544, -1062}}},
                        {3.0f, false, {{345, -1002}, {338, -1050}, {338, -1108}, {378, -1138}, {440, -1138}, {478, -1112}, {480, -1072}, {470, -1044}}},
                        {3.0f, false, {{440, -946}, {432, -985}, {398, -1026}}},
                        {3.0f, false, {{532, -1246}, {532, -1274}, {516, -1318}, {470, -1348}, {420, -1360}, {400, -1386}}},
                        {3.0f, false, {{556, -1246}, {596, -1256}, {626, -1286}, {640, -1316}, {666, -1332}, {704, -1343}}},
                        {3.0f, false, {{275, -1232}, {309, -1230}, {334, -1223.6f}, {390, -1226}, {440, -1240}, {500, -1250}, {532, -1254}, {556, -1250}}},
                        {3.0f, false, {{550, -1086}, {600, -1088}, {624, -1102}}},
                        {3.0f, false, {{656, -1112}, {690, -1114}, {742, -1115}}},
                        {3.0f, false, {{540, -948}, {528, -968}, {530, -986}}},
                        {3.0f, false, {{598, -990}, {576, -1000}, {552, -1005}}},
                        {2.8f, false, {{458, -1172}, {458, -1203}}},
                        {3.2f, false, {{640, -1122}, {640, -1165}}}};
  for (auto &w : o) {
    std::vector<vec2> c = w.p, q;
    int n = (int)c.size();
    for (int i = 0; i + 1 < n; i++) {
      vec2 a = c[std::max(0, i - 1)], b = c[i], d = c[i + 1], e = c[std::min(n - 1, i + 2)];
      if (w.road && n > 20 && !i) a = c[n - 2];
      if (w.road && n > 20 && i == n - 2) e = c[1];
      int m = std::max(1, (int)(len(d - b) / 2.8f));
      for (int j = 0; j < m; j++) {
        float t = (float)j / m, t2 = t * t, t3 = t2 * t;
        q.push_back((b * 2 + (d - a) * t + (a * 2 - b * 5 + d * 4 - e) * t2 + (b * 3 - a - d * 3 + e) * t3) * .5f);
      }
    }
    q.push_back(c.back());
    w.p = q;
  }
  return o;
}

Kit::East::Raster::Raster() : c(NX * NZ, 0) {
  auto disc = [&](vec2 p, float r, int f) {
    for (int j = (int)(p.y - r - PARK_Z0) - 1; j <= p.y + r - PARK_Z0; j++)
      for (int i = (int)(p.x - r - PARK_X0) - 1; i <= p.x + r - PARK_X0; i++)
        if (i >= 0 && j >= 0 && i < NX && j < NZ && len(vec2{PARK_X0 + i + .5f, PARK_Z0 + j + .5f} - p) <= r) c[j * NX + i] |= f;
  };
  for (auto &w : ways())
    for (size_t i = 0; i + 1 < w.p.size(); i++)
      for (float t : {0.f, .33f, .67f}) {
        vec2 p = mid(w.p[i], w.p[i + 1], t);
        disc(p, w.w * .5f, w.road ? ROAD : PATH);
        disc(p, w.w * .5f + (w.road ? 2.6f : 1.9f), KEEP);
      }
  for (vec3 q : {vec3{532, -1005, 23}, {640, -1110, 14}, {650, -1302, 9},  {510, -1082, 13}, {458, -1213, 13}, {768, -937, 14},
                 {287, -936, 13},      {334, -1216, 7},  {594, -1005, 9},  {676, -1032, 30}, {535, -1185, 12}, {544, -1160, 28},
                 {544, -1186, 24},     {544, -1212, 24}, {544, -1232, 18}, {759, -1115, 28}, {506, -958, 9},   {470, -958, 5},
                 {479, -958, 5},       {488, -958, 5},   {522, -958, 6},   {531, -957, 6},   {540, -956, 6},   {430, -1288, 26}})
    disc({q.x, q.y}, q.z, KEEP);
}

float Kit::East::lawn(float x, float z) {
  auto e = [&](float cx, float cz, float rx, float rz) {
    float a = (x - cx) / rx, b = (z - cz) / rz;
    return a * a + b * b;
  };
  return std::min({e(408, -1086, 58, 40), e(430, -1288, 42, 34), e(650, -1230, 30, 24)});
}  // below 1 on the open meadows

// Rock outcrops: x, z, radius, height.
const std::vector<vec4> &Kit::East::rocks() {
  static const std::vector<vec4> r = {{478, -1012, 9, 2.4f}, {588, -1066, 7, 1.9f}, {700, -1052, 7.5f, 2.2f}, {604, -1352, 11, 3},
                                      {340, -1336, 8, 2},    {738, -1236, 9, 2.6f}, {404, -988, 7, 1.7f},     {506, -1128, 6.5f, 1.8f},
                                      {462, -976, 5, 1.2f},  {574, -968, 6, 1.5f},  {680, -1200, 8, 2.2f},    {360, -1290, 7, 1.8f},
                                      {556, -1318, 9, 2.4f}, {298, -1100, 6, 1.6f}, {762, -1040, 8, 2.4f},    {618, -1232, 6, 1.6f}};
  return r;
}

void Kit::East::ground() {
  float x0 = std::max(cell.x, PARK_X0), x1 = std::min(cell.y, PARK_X1), z0 = cell.z, z1 = std::min(cell.w, PARK_Z1), st = nr ? 2.f : 14.f;
  int nx = (int)ceilf((x1 - x0) / st), nz = (int)ceilf((z1 - z0) / st);
  const Raster &ra = raster();
  std::vector<uint32_t> id;
  m.st = S(0x5a6a34, M_GRASS, .95f);
  for (int j = 0; j <= nz; j++)
    for (int i = 0; i <= nx; i++) {
      float x = lerp(x0, x1, (float)i / nx), z = lerp(z0, z1, (float)j / nz), xs = clampf(x, PARK_X0 + .01f, PARK_X1 - .01f),
            zs = std::min(z, PARK_Z1 - .01f);
      bool low = nr && ((ra.at(xs - .7f, zs - .7f) | ra.at(xs + .7f, zs - .7f) | ra.at(xs - .7f, zs + .7f) | ra.at(xs + .7f, zs + .7f)) & (PATH | ROAD));
      id.push_back(m.vert({x, terrainY(xs, zs) - (low ? .03f : nr ? 0 : .12f), z}, terrainN(xs, zs), {x, z}));
    }
  for (int j = 0; j < nz; j++)
    for (int i = 0; i < nx; i++) {
      uint32_t a = id[j * (nx + 1) + i], b = a + 1, c = a + nx + 1;
      m.tri(a, c, c + 1);
      m.tri(a, c + 1, b);
    }
  auto skirt = [&](uint32_t a, uint32_t b) {
    vec3 p = m.out->v[a].p, q = m.out->v[b].p, d{0, -1.2f, 0}, n = m.out->v[a].n;
    uint32_t i = m.vert(p, n, {p.x, p.z});
    m.vert(q, n, {q.x, q.z});
    m.vert(q + d, n, {q.x, q.z});
    m.vert(p + d, n, {p.x, p.z});
    m.tri(i, i + 1, i + 2);
    m.tri(i, i + 2, i + 3);
  };
  for (int i = 0, e = nz * (nx + 1); i < nx; i++) {
    skirt(id[i + 1], id[i]);
    skirt(id[e + i], id[e + i + 1]);
  }
  for (int j = 0, w = nx + 1; j < nz; j++) {
    skirt(id[j * w], id[(j + 1) * w]);
    skirt(id[(j + 1) * w + nx], id[j * w + nx]);
  }  // hides the seam between near and far tiles
  if (dist2(POND) < 1) {
    m.st = S(0x31473c, M_RIVER, .05f, 0, .15f);
    int n = nr ? 48 : 16;
    for (int i = 0; i < n; i++) {
      float a = TAU * i / n, b = TAU * (i + 1) / n;
      uint32_t v = m.vert({POND.x, POND_Y, POND.y}, {0, 1, 0}, POND);
      for (float t : {a, b}) m.vert({POND.x + cosf(t) * 46, POND_Y, POND.y + sinf(t) * 46}, {0, 1, 0}, {POND.x + cosf(t) * 46, POND.y + sinf(t) * 46});
      m.tri(v, v + 2, v + 1);
    }
  }
}

void Kit::East::strips() {
  for (auto &w : ways()) {
    int nx = nr ? std::max(2, (int)ceilf(w.w / 1.9f)) : 1, step = nr ? 1 : 4, n = (int)w.p.size();
    auto side = [&](int i) {
      vec2 a = w.p[std::max(0, i - 1)], b = w.p[std::min(n - 1, i + 1)];
      if (n > 200 && (i == 0 || i == n - 1)) {
        a = w.p[n - 2];
        b = w.p[1];
      }
      vec2 d = norm(b - a);
      return vec2{-d.y, d.x};
    };
    const float lift = nr ? (w.road ? .012f : .006f) : .10f;
    Finish f = w.road ? S(0x45444a, M_ASPHALT, .9f) : w.w > 9 ? S(0x8d857a, M_PAVER, .8f) : S(0x77726a, M_ASPHALT, .9f);
    for (int i = 0; i + 1 < n; i += step) {
      int j = std::min(n - 1, i + step);
      vec2 a = w.p[i], b = w.p[j], c = (a + b) * .5f;
      if (!in(c.x, c.y)) continue;
      vec2 sa = side(i), sb = side(j);
      auto row = [&](float t, float up, float out = 0) {
        vec2 p = a + sa * t, q = b + sb * t;
        float dn = nr ? up : .10f;
        uint32_t v = m.vert(on(p.x, p.y, dn), out != 0 ? vec3{sa.x, 0, sa.y} * out : terrainN(p.x, p.y), {p.x + dn, p.y + dn});
        m.vert(on(q.x, q.y, dn), out != 0 ? vec3{sb.x, 0, sb.y} * out : terrainN(q.x, q.y), {q.x + dn, q.y + dn});
        return v;
      };
      m.st = f;
      uint32_t v = 0;
      for (int s = 0; s <= nx; s++) {
        uint32_t u = row((s / (float)nx - .5f) * w.w, lift);
        if (s) {
          m.tri(v, v + 1, u + 1);
          m.tri(v, u + 1, u);
        }
        v = u;
      }
      if (!nr) continue;
      m.st = S(0x8a8578, M_STONE, .9f, 0, 1);
      for (float e : {-.5f, .5f}) {
        float o = w.w * e, o2 = o + (e < 0 ? -.16f : .16f);
        vec2 out = a + sa * (o + e * 1.4f), at = a + sa * o;
        if (raster().at(out.x, out.y) & (PATH | ROAD) || built(at.x, at.y)) continue;
        uint32_t x1 = row(o, lift + .015f), x2 = row(o2, lift + .015f), x3 = row(o2, lift + .015f, e * 2), x4 = row(o2, -.10f, e * 2);
        auto band = [&](uint32_t p, uint32_t q) {
          if (e < 0) std::swap(p, q);
          m.tri(p, p + 1, q + 1);
          m.tri(p, q + 1, q);
        };
        band(x1, x2);
        band(x3, x4);
      }  // stone edging
      if (w.road && w.w > 7) {
        m.st = S(0xd8d4c4, M_PAINT, .7f);
        for (float o : {-1.3f, 3.35f}) {
          uint32_t x1 = row(o, lift + .012f), x2 = row(o + .13f, lift + .012f);
          m.tri(x1, x1 + 1, x2 + 1);
          m.tri(x1, x2 + 1, x2);
        }
        if (i % 14 < 2) {
          uint32_t x1 = row(1.0f, lift + .012f), x2 = row(1.12f, lift + .012f);
          m.tri(x1, x1 + 1, x2 + 1);
          m.tri(x1, x2 + 1, x2);
        }
      }
    }
    if (nr)
      for (int i = 5; i + 5 < n; i += w.road ? 13 : 9) {
        vec2 s = side(i), p = w.p[i] + s * (w.w * .5f + .7f);
        bool alt = (i / 9) & 1;
        if (!w.road && alt) p = w.p[i] - s * (w.w * .5f + .7f);
        if (!in(p.x, p.y) || raster().at(p.x, p.y) & (PATH | ROAD) || built(p.x, p.y)) continue;
        lantern(on(p.x, p.y), 3.7f);
        if (w.road) continue;
        vec2 q = w.p[std::min(n - 1, i + 1)] + s * ((alt ? -1 : 1) * (w.w * .5f + .55f));
        if (!(raster().at(q.x, q.y) & (PATH | ROAD))) k.prop(PR_BENCH, on(q.x, q.y), atan2f(s.y, s.x) + (alt ? -PI / 2 : PI / 2) + PI);
      }
  }
}

// Places taken by a raised structure, where the terrain is not the walking surface.
bool Kit::East::built(float x, float z) {
  auto b = [&](float x0, float x1, float z0, float z1) { return x > x0 && x < x1 && z > z0 && z < z1; };
  return b(500, 586, -1174, -1138) || b(522, 562, -1246, -1170) || b(740, 779, -1140, -1090) || b(509, 556, -1022, -988) || len(vec2{x, z} - POND) < 47 ||
         len(vec2{x, z} - vec2{334, -1216}) < 6.6f || len(vec2{x, z} - vec2{768, -937}) < 12.5f || len(vec2{x, z} - vec2{287, -936}) < 11 ||
         len(vec2{x, z} - vec2{640, -1110}) < 11;
}
