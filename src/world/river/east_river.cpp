// GRIDLOCK '02 - the East River front, and printed matter for both rivers

#include <cmath>
#include <utility>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "render/paint.h"
#include "map/layout.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"

// ---- the East River front ---------------------------------------------------
void Kit::east(int n, bool fine) {
  const float za = stZ(n + 1), zb = stZ(n), xw = avX(A1), xk = xw + 8, xd = EDR_X - EDR_HW, xe = EDR_X + EDR_HW;
  MB m = mb();
  Rng r(n * 53 + 9);
  m.st = S(0x434345, M_ASPHALT, .9f);
  m.quad({xw, 0, zb}, {xk, 0, zb}, {xk, 0, za}, {xw, 0, za});
  m.quad({xd, 0, zb}, {xe, 0, zb}, {xe, 0, za}, {xd, 0, za});
  auto cross_ = [](int s) { return s == 59 || s == 42 || s == 34; };
  float a = za + (cross_(n + 1) ? stHW(n + 1) : 0), b = zb - (cross_(n) ? stHW(n) : 0);
  if (cross_(n + 1)) m.quad({xk, 0, a}, {xd, 0, a}, {xd, 0, za}, {xk, 0, za});
  if (cross_(n)) m.quad({xk, 0, zb}, {xd, 0, zb}, {xd, 0, b}, {xk, 0, b});
  padPoly({{xk, a}, {xd - .02f, a}, {xd - .02f, b}, {xk, b}}, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
  padPoly({{xe, za}, {SHORE_E, za}, {SHORE_E, zb}, {xe, zb}}, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
  m.st = S(0x7c766a, M_STONE, .95f, 0, .6f);
  m.quad({SHORE_E, RIVERBED, zb}, {SHORE_E, RIVERBED, za}, {SHORE_E, CURB, za}, {SHORE_E, CURB, zb});
  const Finish conc = S(0xb8b0a0, M_STONE, .85f, 0, 1);
  m.st = conc;
  float g0 = za + (cross_(n + 1) ? 16.f : n == 59 ? 24.f : 0), g1 = zb - (cross_(n) ? 16.f : n == 33 ? 24.f : 0);
  m.bbox({EDR_X - .22f, 0, g0}, {EDR_X + .22f, .82f, g1}, 4);
  if (n >= 43 && n <= 47)
    council(n, fine);
  else if (n == 48 || n == 42 || n == 50 || n == 53) {
    lawn(xk + 4, xd - 1, a + 2, b - 2, CURB + .02f);
    for (int i = 0; i < 9; i++) grove(r.r(xk + 6, xd - 3), CURB, r.r(a + 4, b - 4), r.r(6, 10), fall(r), n * 10 + i, fine);
  } else {
    float x0 = xk + 4.6f, x1 = xd - 2, z0 = a + 1, z1 = b - 1, h = 26 + r.f() * r.f() * 90, sp = r.i(8);
    unsigned c = oneOf({0x8a5a48, 0xc8bca4, 0x9a8c7c, 0x7a4a3c, 0xb8b0a4}, r.i(5));
    float mid = z0 + (z1 - z0) * r.r(.35f, .65f), h2 = r.r(18, 40);
    for (int k = 0; k < 2; k++) {
      float u = k ? mid + .3f : z0, v = k ? z1 : mid - .3f, H = k ? h2 : h;
      Finish f = S(k ? 0x94705c : c, M_FACADE, .9f, 0, (int)(sp + k * 3) % 8 / 8.f);
      vec3 cr[4] = {{x1, CURB, v}, {x1, CURB, u}, {x0, CURB, u}, {x0, CURB, v}};
      for (int s = 0; s < 4; s++) {
        vec3 p = cr[s], q = cr[(s + 1) % 4], d = norm(q - p);
        float w = len(q - p);
        MB g = facade(p, d, cross(d, vec3{0, 1, 0}));
        g.st = f;
        float U = (n * 4 + k * 2 + s) * 64.f;
        g.quadUV({0, 0, 0}, {w, 0, 0}, {w, H, 0}, {0, H, 0}, {U, 0, U + w, H});
      }
      m.st = S(0x5e5850, M_ROOF, .95f);
      m.quad({x0, CURB + H, v}, {x1, CURB + H, v}, {x1, CURB + H, u}, {x0, CURB + H, u});
      m.st = S(0xc8bfa8, M_STONE, .8f, 0, 1);
      m.bbox({x0 - .15f, CURB + H - .8f, u - .1f}, {x1 + .15f, CURB + H + .9f, v + .1f}, 12);
      m.bbox({x0 - .1f, CURB, u}, {x1 + .1f, CURB + 4.6f, v}, 12);
      if (fine) {
        solidBox({x0, 0, u}, {x1, CURB + H, v}, SF_BRICK);
        for (float z = u + 2; z < v - 3; z += 4.4f) {
          m.st = S(0x24343a, M_METAL, .12f, 0, .85f);
          m.bbox({x0 - .13f, CURB + .6f, z}, {x0 - .1f, CURB + 3.4f, z + 2.8f}, 60);
          m.bbox({x1 + .1f, CURB + .6f, z}, {x1 + .13f, CURB + 3.4f, z + 2.8f}, 60);
        }
        m.st = S(0x2a5a3a, M_CLOTH, .8f);
        m.box({x0 - 1.4f, CURB + 3.1f, (u + v) * .5f}, {1.3f, .1f, 1.5f});
      }
    }
  }
  if (!fine) return;
  solidBox({xk, -.5f, a}, {xd, CURB, b}, SF_CONCRETE);
  solidBox({xe, RIVERBED, za}, {SHORE_E, CURB, zb}, SF_CONCRETE);
  solidBox({EDR_X - .2f, 0, g0}, {EDR_X + .2f, .82f, g1}, SF_CONCRETE, true);
  rail({{EDR_X, .84f, g0}, {EDR_X, .84f, g1}}, SF_CONCRETE, "Drive Divider");
  for (float s : {-1.f, 1.f}) {
    line(EDR_X + s * .55f, g0, EDR_X + s * .55f, g1, .1f, 0xd8a81c);
    line(EDR_X + s * (EDR_HW - .4f), za, EDR_X + s * (EDR_HW - .4f), zb, .1f, 0xe8e4d8);
    for (float z = za + 3; z < zb - 3; z += 12) line(EDR_X + s * 3.7f, z, EDR_X + s * 3.7f, z + 3, .1f, 0xe8e4d8);
  }
  if (cross_(n)) {
    line(xk + 2, zb - .15f, xd - 5, zb - .15f, .1f, 0xd8a81c);
    for (float x = xk + 1.2f; x < xk + 1.3f; x += 1)
      for (float z = zb - 8; z < zb; z += 1.1f) line(x - 1, z, x + 1.4f, z, .5f, 0xe8e4d8);
    prop(PR_SIGNAL, {xd - .8f, 0, zb - stHW(n) - .8f}, PI / 2);
    prop(PR_SIGNAL, {xe + .6f, 0, zb + .1f - stHW(n)}, PI);
  }
  const float x = SHORE_E - .4f, ra = n == 41 ? za + 3.3f : za, rb = n == 42 ? zb - 3.3f : zb;
  {
    MB q = mb();  // the railing leaves a gap at the end of 42nd Street, where somebody built a ramp
    q.st = S(0x3c4a4a, M_METAL, .5f, 0, .3f);
    for (float y : {.4f, .72f, 1.03f}) strut(q, {x, CURB + y, ra}, {x, CURB + y, rb}, y > 1 ? .1f : .04f, .06f);
    for (float z = ra; z < rb; z += 2.53f) q.box({x, CURB + .5f, z}, {.04f, .5f, .04f}, 12);
  }
  solidBox({x - .05f, 0, ra}, {x + .05f, CURB + 1.06f, rb}, SF_METAL, true);
  rail({{x, CURB + 1.08f, ra}, {x, CURB + 1.08f, rb}}, SF_METAL, "East River Railing");
  ladder({SHORE_E, WATER_Y, za + 38}, 0, CURB - WATER_Y);
  for (float z = za + 8; z < zb - 4; z += 24) {
    prop(PR_LAMP, {xe + .7f, 0, z}, PI);
    prop(PR_BENCH, {SHORE_E - 1.6f, CURB, z + 9}, PI / 2);
    if (fabsf(z - a) > 6) prop(PR_LAMP, {xk + .6f, 0, z + 6}, PI);
    if (r.chance(.6f) && z + 15 > a + 1 && z + 15 < b - 1) prop(PR_TREE_A + r.i(3), {xk + 1.5f, CURB, z + 15});
  }
}

// The World Council: a marble-ended glass slab, a low hall with a saucer dome, a row of flags. Built tile by tile between 43rd and 48th Streets.
void Kit::council(int n, bool fine) {
  MB m = mb();
  const float X0 = 1862, X1 = 1878;
  if (n == 46 || n == 45) {
    float z0 = n == 46 ? 18.f : 76, z1 = n == 46 ? 76.f : 112, H = 150;
    for (int s = 0; s < 2; s++) {
      MB q = facade({s ? X1 : X0, CURB, s ? z1 : z0}, {0, 0, s ? -1.f : 1.f}, {s ? 1.f : -1.f, 0, 0});
      float w = z1 - z0;
      q.st = S(0x6a9a94, M_CURTAIN, .15f, 0, 0);
      q.quadUV({0, 0, 0}, {w, 0, 0}, {w, H, 0}, {0, H, 0}, {z0 + 300, 0, z0 + 300 + w, H});
      q.st = S(0x8a928e, M_METAL, .5f);
      for (float y : {38.f, 78.f, 118.f}) q.bbox({0, y, 0}, {w, y + 3.4f, .12f}, 16);
    }
    m.st = S(0xe0dccf, M_STONE, .7f, 0, 1);
    if (n == 46)
      m.bbox({X0 - .3f, CURB, z0 - 1}, {X1 + .3f, H + 2, z0});
    else
      m.bbox({X0 - .3f, CURB, z1}, {X1 + .3f, H + 2, z1 + 1});
    m.bbox({X0 - .3f, H, z0}, {X1 + .3f, H + 2, z1});
    if (fine) solidBox({X0 - .3f, 0, z0 - (n == 46 ? 1 : 0)}, {X1 + .3f, H + 2, z1 + (n == 45 ? 1 : 0)}, SF_CONCRETE);
  }
  if (n == 47) {
    m.st = S(0xd8d4c6, M_STONE, .75f, 0, .4f);
    const int N = fine ? 20 : 8;
    patch(m, N, 1, [](float u, float v) {
      float z = lerp(-66, -4, u), h = 11 + 5 * powf(fabsf(u - .5f) * 2, 1.6f);
      return vec3{1885 - 0 * v, v * h, lerp(-4, -66, u) + 0 * z};
    });
    patch(m, N, 1, [](float u, float v) {
      float h = 11 + 5 * powf(fabsf(u - .5f) * 2, 1.6f);
      return vec3{1861.5f, v * h, lerp(-66, -4, u)};
    });
    patch(m, N, 1, [](float u, float v) {
      float h = 11 + 5 * powf(fabsf(u - .5f) * 2, 1.6f);
      return vec3{lerp(1885, 1861.5f, v), h, lerp(-4, -66, u)};
    });
    for (float z : {-66.f, -4.f}) m.quad({1861.5f, CURB, z}, {1885, CURB, z}, {1885, 16, z}, {1861.5f, 16, z});
    m.st = S(0x8fb0a0, M_METAL, .4f, 0, .5f);
    lathe(m, {1873, 11.0f, -38}, {0, 1, 0}, {{9, 0}, {9, 1.2f}, {8, 2.6f}, {5, 4.2f}, {.1f, 5}}, fine ? 28 : 12);
    m.st = S(0x24343a, M_METAL, .12f, 0, .85f);
    m.bbox({1861.4f, CURB + .3f, -58}, {1861.5f, 6, -12}, 60);
    if (fine) solidBox({1861.5f, 0, -66}, {1885, 11, -4}, SF_CONCRETE);
  }
  if (n == 44 || n == 43) lawn(1861, 1886, stZ(n + 1) + 6, stZ(n) - 6, CURB + .02f);
  static const unsigned fc[] = {0xb0202c, 0x1f4a8a, 0xf2c21a, 0x2a7a4a, 0xf0ece2, 0xe8641c, 0x141414, 0x5a9ad0};
  Rng r(n * 3);
  for (float z = stZ(n + 1) + 3; z < stZ(n); z += 5.2f) {
    vec3 p{1858.6f, CURB, z};
    m.st = S(0xd8d8d2, M_METAL, .4f);
    m.cyl(p, p + vec3{0, 9, 0}, .07f, .05f, fine ? 7 : 3, false);
    int a = r.i(8), b = r.i(8), k = r.i(3);
    for (int i = 0; i < 3; i++) {
      m.st = S(fc[i == 1 ? b : k ? a : r.i(8)], M_CLOTH, .8f);
      float u0 = i / 3.f, u1 = (i + 1) / 3.f;
      m.quad(p + vec3{-u0 * 1.9f, 7.6f - u0 * .5f, .12f * sinf(u0 * 6)}, p + vec3{-u1 * 1.9f, 7.6f - u1 * .5f, .12f * sinf(u1 * 6)},
             p + vec3{-u1 * 1.9f, 8.8f - u1 * .3f, .12f * sinf(u1 * 6)}, p + vec3{-u0 * 1.9f, 8.8f - u0 * .3f, .12f * sinf(u0 * 6)});
    }
  }
  if (n == 45 && fine) {
    fountainAt({1868, CURB, 132});
    say(22, {1859.4f, CURB + .5f, 124}, {0, 0, -9}, .8f);
    m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
    m.bbox({1859.4f, CURB, 114.6f}, {1859.9f, CURB + 1.5f, 124.4f}, 4);
    solidBox({1859.4f, 0, 114.6f}, {1859.9f, CURB + 1.5f, 124.4f}, SF_CONCRETE, true);
  }
}

void Kit::fountainAt(vec3 c) {
  MB m = mb();
  m.st = S(0xb8b0a0, M_STONE, .8f, 0, 1);
  lathe(m, c, {0, 1, 0}, {{5, 0}, {5, .5f}, {5, .5f}, {4.6f, .5f}, {4.6f, .5f}, {4.6f, .1f}}, 32);
  m.st = S(0x3a7a8a, M_WATER, .06f);
  m.cyl(c, c + vec3{0, .34f, 0}, 4.6f, 4.6f, 32);
  m.st = S(0x5a7a6a, M_METAL, .4f, 0, .6f);
  lathe(m, c, {0, 1, 0}, {{.9f, .3f}, {.3f, 1.2f}, {1.4f, 2.2f}, {1.3f, 2.3f}, {.1f, 2.1f}}, 18);
  solid(SOL_CYL, c, {5, 0, 5}, 0, c.y - .2f, c.y + .5f, c.y + .5f, SF_CONCRETE);
  std::vector<vec3> p;
  for (int i = 0; i < 28; i++) {
    float a = TAU * i / 28;
    p.push_back({c.x + cosf(a) * 5, c.y + .52f, c.z + sinf(a) * 5});
  }
  rail(p, SF_CONCRETE, "Council Fountain", true);
}

// ---- printed matter: two atlas pages ----------------------------------------
// Highway sign: green (or another colour) with a white border. lines: text, size, and an optional shield before it.
void Kit::highway(Paint &p, unsigned bg, std::vector<std::pair<const char *, float>> lines, const char *foot) {
  p.all(bg);
  p.frame(0xf4f4ee, 9, 5);
  float sum = 0;
  for (auto &l : lines) sum += l.second * 1.18f;
  float y0 = foot ? 52 : 8, y = y0 + (p.h - y0 - 8 + sum) * .5f;
  for (auto &l : lines) {
    y -= l.second * 1.18f;
    p.text(l.first, F_HELV, l.second, p.w * .5f, y + l.second * .56f, 0xf4f4ee, p.w - 50);
  }
  if (foot) {
    p.fill(0xf2c21a, 14, 14, p.w - 28, 44);
    p.text(foot, F_HELV, 34, p.w * .5f, 36, 0x141414, p.w - 60);
  }
}

void Kit::arrow(Paint &p, unsigned c, float x, float y, float s, float a) {
  auto R_ = [&](float u, float v) { return vec2{x + (u * cosf(a) - v * sinf(a)) * s, y + (u * sinf(a) + v * cosf(a)) * s}; };
  p.poly(c, {R_(-1, -.16f), R_(.25f, -.16f), R_(.25f, .16f), R_(-1, .16f)});
  p.poly(c, {R_(.1f, -.55f), R_(1, 0), R_(.1f, .55f)});
}

void Kit::paintJersey() {
  tStop = gAtlas.add(200, 200, [](Paint &p) {
    std::vector<vec2> o;
    for (int i = 0; i < 8; i++) {
      float a = TAU * (i + .5f) / 8;
      o.push_back({100 + cosf(a) * 98, 100 + sinf(a) * 98});
    }
    p.poly(0xffffff, o);
    for (auto &q : o) q = {100 + (q.x - 100) * .93f, 100 + (q.y - 100) * .93f};
    p.poly(0xb3141b, o);
    p.text("STOP", F_COND, 76, 100, 100, 0xffffff, 160);
  });
  Atlas &A = gAtlas;
  auto G = [&](int i, std::vector<std::pair<const char *, float>> l, const char *foot = nullptr, unsigned bg = 0x0c5a3a) {
    tGreen[i] = A.add(500, 180, [&](Paint &p) { highway(p, bg, l, foot); });
  };
  G(0, {{"HUDSON BRIDGE", 56}, {"New Jersey", 48}}, "ALL LANES");
  G(1, {{"10 Avenue", 56}, {"W 57 St  Midtown", 48}}, "SIGNAL AHEAD");
  G(2, {{"Palisade Heights", 54}, {"Jersey Turnpike", 50}}, "TOLL AHEAD");
  tGreen[3] = A.add(500, 180, [](Paint &p) {
    highway(p, 0x0c5a3a, {{"West Side Hwy", 54}, {"12 Avenue", 48}}, "EXIT 1    RIGHT LANE");
    arrow(p, 0xf4f4ee, 448, 100, 30, -PI / 4);
  });
  G(4, {{"TOLL PLAZA  1/2 MILE", 44}, {"Cars $6   Trucks $6 per axle", 34}}, "QUIKTAG  ALL LANES");
  G(5, {{"Manhattan", 60}, {"W 57 St   West Side Hwy", 38}});
  G(6, {{"Boulevard East", 52}, {"Palisade Av   Bergenline Av", 38}}, "TOLLS");
  G(7, {{"HUDSON BRIDGE", 52}, {"New York City", 48}}, "SPEED LIMIT 45");
  tGreen[8] = A.add(500, 214, [](Paint &p) { highway(p, 0x0c5a3a, {{"HUDSON BRIDGE", 54}, {"New Jersey", 50}}, "TOLL BRIDGE"); });
  tLine[0] = A.add(300, 102, [](Paint &p) {
    p.all(0x1f3f7a);
    p.frame(0xf4f4ee, 5, 3);
    p.text("WELCOME TO", F_HELV, 24, 150, 78, 0xf4f4ee);
    p.text("NEW JERSEY", F_ROCK, 42, 150, 38, 0xf7d95a, 280);
  });
  tLine[1] = A.add(300, 102, [](Paint &p) {
    p.all(0x1f3f7a);
    p.frame(0xf4f4ee, 5, 3);
    p.text("WELCOME TO", F_HELV, 24, 150, 78, 0xf4f4ee);
    p.text("NEW YORK", F_ROCK, 42, 150, 38, 0xf7d95a, 280);
  });
  tLine[2] = A.add(900, 156, [](Paint &p) {
    p.text("HUDSON RIVER BRIDGE", F_COPPER, 74, 450, 108, 0x6e6452, 860);
    p.text("A.D.  MCMXXXI", F_COPPER, 44, 450, 34, 0x6e6452);
  });
  // plain lettering: text, face, ground, letters, and a second line
  struct T {
    int k;
    const char *s;
    const char *font;
    unsigned bg, fg;
    int w, h;
    const char *sub;
  };
  static const T say[] = {{1, "USS VIGILANCE", F_ROCK, 0x1f2f55, 0xf4f0e4, 500, 104, "SEA AIR AND SPACE MUSEUM"},
                          {2, "11", F_HELV, 0, 0xf0ece2, 200, 200, nullptr},
                          {3, "NO STEP", F_HELV, 0xb01c1c, 0xffffff, 120, 30, nullptr},
                          {4, "577", F_HELV, 0, 0xe8e4d8, 220, 76, nullptr},
                          {5, "AEROLINEA ATLANTICA", F_FUTURA, 0, 0x1f3f7a, 620, 44, nullptr},
                          {6, "MERIDIAN STAR", F_COPPER, 0, 0xf4f0e4, 520, 56, nullptr},
                          {7, "PASSENGER SHIP TERMINAL", F_HELV, 0x2f5f86, 0xf4f4ee, 800, 54, nullptr},
                          {8, "HUDSON TEES", F_IMPACT, 0x16402c, 0xf7e27a, 800, 62, nullptr},
                          {9, "MIDTOWN HELIPORT", F_HELV, 0x1f3f7a, 0xffffff, 540, 46, nullptr},
                          {10, "W 60 ST YARDS", F_ROCK, 0, 0xc8b8a0, 420, 64, nullptr},
                          {11, "MARINE TRANSFER STATION", F_COND, 0x3c5a4a, 0xe8e4d8, 560, 54, nullptr},
                          {12, "PIER 94  EXPO HALL", F_FUTURA, 0x2a2a30, 0xffffff, 700, 44, nullptr},
                          {13, "MARINE COMPANY 4", F_ROCK, 0x8a1c1c, 0xf7d95a, 440, 44, nullptr},
                          {14, "FIRE BOAT", F_HELV, 0, 0xffffff, 400, 46, nullptr},
                          {15, "USS VIGILANCE", F_HELV, 0x1f2f55, 0xf4f0e4, 420, 92, "ADULTS $14  KIDS $7  VETS FREE"},
                          {16, "HARBOR RING CRUISES", F_FUTURA, 0x2a7a4a, 0xffffff, 560, 64, nullptr},
                          {17, "THE RUSTY ANCHOR", F_BRUSH, 0x20303a, 0xffd060, 480, 46, nullptr},
                          {18, "TRANS-HUDSON FERRY", F_HELV, 0x1f3f8a, 0xffffff, 640, 46, nullptr},
                          {19, "TRANS-HUDSON", F_HELV, 0, 0x1f3f8a, 480, 54, nullptr},
                          {20, "TOW POUND  CASH ONLY", F_COND, 0xf2c21a, 0x141414, 560, 36, nullptr},
                          {22, "WORLD COUNCIL", F_COPPER, 0, 0x5a5444, 480, 48, nullptr},
                          {21, "ELEVENTH AV COLD STORAGE", F_ROCK, 0, 0xe8dcc0, 700, 42, nullptr},
                          {32, "KESTREL LINE", F_HELV, 0, 0xf4f4ee, 300, 60, nullptr},
                          {33, "OROSUN", F_IMPACT, 0, 0xf7e27a, 300, 60, nullptr},
                          {34, "NORDHAV", F_HELV, 0, 0xffffff, 300, 60, nullptr},
                          {35, "BLUE CAPE", F_FUTURA, 0, 0xd8ecff, 300, 60, nullptr},
                          {36, "TRANSPAC 7", F_COND, 0, 0xf4f4ee, 300, 60, nullptr},
                          {37, "MARISOL", F_BRUSH, 0, 0xffffff, 300, 60, nullptr}};
  for (auto &t : say)
    tSay[t.k] = A.add(t.w, t.h, [&](Paint &p) {
      if (t.bg) p.all(t.bg);
      float y = t.sub ? t.h * .62f : t.h * .5f, z = t.sub ? t.h * .5f : t.h * .78f;
      p.text(t.s, t.font, z, t.w * .5f, y, t.fg, t.w * .92f);
      if (t.sub) p.text(t.sub, F_HELV, t.h * .2f, t.w * .5f, t.h * .2f, t.fg, t.w * .9f);
    });
  G(9, {{"JERSEY TURNPIKE", 48}, {"Pay Toll Ahead   West  South", 34}}, "TRUCKS KEEP RIGHT");
  // the town's shop fronts and signs: name, second line, face, ground, letters, trim, script size
  struct B {
    int k;
    const char *s, *sub, *font;
    unsigned bg, fg, trim;
    int w, h;
  };
  static const B town[] = {{0, "PALCO", nullptr, F_IMPACT, 0xf0ece2, 0xd8301f, 0x1f4a8a, 300, 30},
                           {1, "PALCO MART", nullptr, F_HELV, 0xd8301f, 0xffffff, 0xffffff, 440, 30},
                           {4, "THE CHROMIUM DINER", "OPEN 24 HOURS", F_BRUSH, 0, 0xff4060, 0, 640, 80},
                           {5, "SUDZ  CAR WASH", nullptr, F_IMPACT, 0x1f5fb0, 0xffffff, 0xf2c21a, 480, 86},
                           {8, "FOODARAMA", nullptr, F_ROCK, 0xb01c1c, 0xffffff, 0xf2c21a, 380, 60},
                           {9, "HUDSON CARPETS", nullptr, F_COND, 0xf2c21a, 0x141414, 0x141414, 380, 60},
                           {10, "TV BARN", nullptr, F_IMPACT, 0x141414, 0xf2c21a, 0xd8301f, 380, 60},
                           {11, "SOL Y MAR BAKERY", nullptr, F_BRUSH, 0x2a7a8a, 0xffffff, 0xf7e27a, 380, 60},
                           {12, "DISCOUNT LIQUORS", nullptr, F_HELV, 0x1f5a34, 0xffffff, 0xffffff, 380, 60},
                           {13, "NAIL PALACE", nullptr, F_COPPER, 0xd86a9a, 0xffffff, 0xffffff, 380, 60},
                           {14, "MARINO'S PIZZA", nullptr, F_ROCK, 0xf0ece2, 0xb01c1c, 0x1f5a34, 380, 60},
                           {16, "ST. BRENDAN", "SUNDAY  8  10  NOON", F_COPPER, 0x2a2a30, 0xf0ece2, 0xc8b070, 260, 130},
                           {18, "PALISADE HEIGHTS ENGINE CO. 3", nullptr, F_ROCK, 0, 0x5a1c14, 0, 700, 40},
                           {19, "TRI-COUNTY COLLISION", "FREE ESTIMATES  24 HR TOWING", F_COND, 0x2a4a86, 0xffffff, 0xf2c21a, 760, 40},
                           {20, "HONEST GUS", "NO CREDIT?  NO PROBLEM!", F_IMPACT, 0xf2c21a, 0xb01c1c, 0x1f3f9a, 560, 82},
                           {21, "MIDTOWN VIEW", "PALISADE HEIGHTS PARKS DEPT", F_FUTURA, 0x3a4a3a, 0xf0ece2, 0xc8b070, 280, 140},
                           {23, "GARDEN STATE EXPORT", "CARS BOUGHT  NO QUESTIONS", F_COND, 0x24303a, 0xf2c21a, 0xf2c21a, 340, 56},
                           {24, "WEEHAWK TERMINAL WAREHOUSE", nullptr, F_ROCK, 0, 0xf0e4c8, 0, 1000, 46},
                           {25, "CLIFFSIDE MARINA", "BAIT  FUEL  SLIPS", F_BRUSH, 0x1f3f5a, 0xffffff, 0xf2c21a, 380, 40},
                           {30, "EAT", "BREAKFAST ALL DAY   PIE ALL NIGHT", F_IMPACT, 0x1f6a72, 0xfff2d8, 0xffd060, 420, 120},
                           {28, "HARGROVE OIL", nullptr, F_HELV, 0, 0x1f4a8a, 0, 400, 100}};
  for (auto &t : town)
    tTown[t.k] = A.add(t.w, t.h, [&](Paint &p) {
      if (t.bg) {
        p.all(t.bg);
        if (t.h > 50) p.frame(t.trim, 5, 3);
      }
      p.text(t.s, t.font, t.sub ? t.h * .50f : t.h * .70f, t.w * .5f, t.sub ? t.h * .62f : t.h * .5f, t.fg, t.w * .9f);
      if (t.sub) p.text(t.sub, F_HELV, t.h * .20f, t.w * .5f, t.h * .21f, t.bg ? t.trim : t.fg, t.w * .88f);
    });
  tTown[2] = A.add(180, 135, [](Paint &p) {
    p.all(0xf0ece2);
    p.fill(0xd8301f, 0, 88, 180, 47);
    p.text("PALCO", F_IMPACT, 40, 90, 111, 0xffffff);
    p.text("REG  1.39", F_HELV, 28, 90, 64, 0x141414, 164);
    p.text("SUP  1.57", F_HELV, 28, 90, 26, 0x141414, 164);
  });
  tTown[3] = A.add(320, 240, [](Paint &p) {
    p.all(0x2f7a86);
    p.frame(0xf7e27a, 8, 6);
    star(p, 0xf7e27a, 262, 190, 34, 5);
    p.text("SKYVIEW", F_BRUSH, 78, 150, 170, 0xffffff, 280);
    p.text("MOTOR LODGE", F_HELV, 30, 160, 108, 0xffffff, 280);
    p.fill(0xd8301f, 24, 26, 272, 48);
    p.text("POOL  CABLE  VACANCY", F_COND, 32, 160, 50, 0xffffff, 256);
  });
  tTown[17] = A.add(1000, 230, [](Paint &p) {
    p.text("PALISADE", F_ROCK, 108, 500, 166, 0x1f3f6a, 960);
    p.text("HEIGHTS", F_ROCK, 108, 500, 56, 0x1f3f6a, 960);
  });
  tTown[22] = A.add(280, 326, [](Paint &p) {
    p.all(0xf0ece2);
    p.fill(0x8a4a38, 0, 250, 280, 76);
    p.text("HEIGHTS PLAZA", F_ROCK, 36, 140, 288, 0xffffff, 260);
    static const char *s[] = {"FOODARAMA", "HUDSON CARPETS", "TV BARN", "SOL Y MAR", "LIQUORS"};
    static const unsigned c[] = {0xb01c1c, 0x141414, 0x1f3f9a, 0x2a7a8a, 0x1f5a34};
    for (int i = 0; i < 5; i++) {
      p.fill(c[i], 12, 204 - i * 48.f, 256, 40);
      p.text(s[i], F_HELV, 26, 140, 224 - i * 48.f, 0xffffff, 240);
    }
  });
  tTown[26] = A.add(1000, 142, [](Paint &p) { p.text("MONTALVO COFFEE", F_ROCK, 112, 500, 74, 0xff3a28, 980); });
  tTown[27] = A.add(260, 260, [](Paint &p) {
    p.poly(0xff3a28, {{40, 130}, {60, 34}, {160, 34}, {180, 130}});
    p.fill(0xff3a28, 20, 16, 180, 12);
    for (int i = 0; i < 20; i++) {
      float a = -1.4f + 2.8f * i / 19;
      p.disc(0xff3a28, 180 + cosf(a) * 32, 88 + sinf(a) * 30, 8);
    }
    for (int k = 0; k < 3; k++)
      for (int i = 0; i < 40; i++) {
        float v = i / 39.f;
        p.disc(0xffe0b0, 70 + k * 40 + sinf(v * 7 + k) * 10, 148 + v * 92, 5.5f - v * 2);
      }
  });
  tTown[29] = A.add(1000, 208, [](Paint &p) { p.text("Sparkle Cola", F_BRUSH, 190, 500, 108, 0xff2a2a, 980); });
  tRoad[0] = A.add(140, 140, [](Paint &p) {
    p.poly(0x141414, {{70, 2}, {138, 70}, {70, 138}, {2, 70}});
    p.poly(0xf2c21a, {{70, 8}, {132, 70}, {70, 132}, {8, 70}});
    for (int i = 0; i < 24; i++) {
      float t = i / 23.f;
      p.disc(0x141414, 70 + sinf(t * TAU) * 16, 34 + t * 66, 5);
    }
    arrow(p, 0x141414, 70, 104, 14, PI / 2);
  });
  tRoad[1] = A.add(700, 88, [](Paint &p) {
    p.all(0xf2c21a);
    p.frame(0x141414, 6, 4);
    p.text("PALISADE MX  QUARRY RACEWAY", F_IMPACT, 50, 350, 44, 0x141414, 650);
  });
  tRoad[2] = A.add(900, 56, [](Paint &p) {
    p.all(0x14402c);
    p.text("HUDSON BRIDGE    TOLL PLAZA", F_HELV, 40, 450, 28, 0xf4f4ee, 860);
  });
  tRoad[3] = A.add(260, 80, [](Paint &p) {
    p.all(0x0c0c0e);
    p.text("CASH  $6.00", F_COND, 50, 130, 40, 0xffb030, 240);
  });
  tRoad[4] = A.add(260, 80, [](Paint &p) {
    p.all(0x5a2a8a);
    p.text("QUIKTAG", F_HELV, 46, 130, 40, 0xffffff, 230);
  });
  tStars = A.add(270, 500, [](Paint &p) {
    for (int i = 0; i < 13; i++) p.fill(i & 1 ? 0xf0ece2 : 0xb0202c, i * 270.f / 13, 0, 270 / 13.f + .5f, 500);
    float cw = 270 * 7 / 13.f, ch = 200;
    p.fill(0x26356a, 0, 500 - ch, cw, ch);
    for (int r = 0; r < 11; r++)
      for (int c = 0; c < 9; c++)
        if (!((r + c) & 1)) star(p, 0xf0ece2, (c + 1) * cw / 10, 500 - ch + (r + 1) * ch / 12, 6.4f, 5, .42f, 0);
  });
}

void Kit::waterFar() {
  MB m = mb();
  m.st = S(0x2a4a50, M_RIVER, .05f, 0, .3f);
  for (float x = -3400; x < 3400; x += 200)
    if (x < SHORE_W || x + 200 > SHORE_E)
      for (float z = -3000; z < 3000; z += 200) m.quad({x, WATER_Y, z + 200}, {x + 200, WATER_Y, z + 200}, {x + 200, WATER_Y, z}, {x, WATER_Y, z});
  horizon();
}
