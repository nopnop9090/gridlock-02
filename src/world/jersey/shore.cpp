// GRIDLOCK '02 - New Jersey: tiles, the low bank and the horizon

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "map/jersey.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"
#include "world/landmarks/east_parts.h"
#include "world/river/bridge.h"

// ---- everything on one tile of the Jersey side ------------------------------
void Kit::jersey(const Rect &t, bool fine) {
  const float Y = NJ_Y, HW = NJ_HW, xe = NjLand::CX0, ZN = NJ_ST[0] - HW, ZS = NJ_ST[9] + HW;
  bank(t, fine);
  lowBank(t, fine);
  noiseWall(t, fine);
  if (t.x0 >= xe) return;
  const float px1 = std::min(t.x1, xe);
  MB m = mb();
  const Finish pave = S(0xb0a99c, M_SIDEWALK, .92f);
  // open country north and south of the town, and round the quarry
  auto land = [&](float a, float b, float c, float d) { grass(std::max(a, t.x0), std::min(b, px1), std::max(c, t.z0), std::min(d, t.z1), Y); };
  land(-1960, xe, -1500, ZN);
  if (t.z1 > ZS) {
    land(-1960, xe, ZS, PIT_Z0);
    land(-1960, PIT_X0, PIT_Z0, PIT_Z1);
    land(PIT_X1, xe, PIT_Z0, PIT_Z1);
    land(-1960, xe, PIT_Z1, 1200);
    quarry(t, fine);
    m.st = S(0x9a7448, M_ROOF, .95f);
    if (t.has(-1790, 425)) {
      m.quad({-1806, Y + .02f, 453}, {-1794, Y + .02f, 453}, {-1735, Y + .02f, 412}, {-1747, Y + .02f, 405});
      m.quad({-1747, Y + .02f, 405}, {-1735, Y + .02f, 412}, {-1733.5f, Y + .02f, 400}, {-1746.5f, Y + .02f, 400});
    }
  }
  woods(t, -1960, -1392, -1500, ZN - 5, Y, 12, fine);
  woods(t, -1960, -1392, 775, 1200, Y, 12, fine);
  woods(t, -1560, -1392, ZS + 8, 775, Y, 11, fine);
  woods(t, -1960, -1826, ZS + 8, 775, Y, 11, fine);
  if (fine && t.meets(-1960, -1392, ZS, PIT_Z1 + 4)) {
    auto pf = [&](vec3 a, vec3 b) {
      vec3 d = norm(b - a);
      float L = len(b - a);
      for (float s = 0; s < L; s += 24) {
        vec3 p = a + d * s, q = a + d * std::min(L, s + 24);
        vec3 c = (p + q) * .5f;
        if (t.has(c.x, c.z)) {
          fence(p, q, 1.8f);
        }
      }
    };
    pf({PIT_X0 + 24, Y, PIT_Z0 - 2}, {PIT_X1 + 2, Y, PIT_Z0 - 2});
    pf({PIT_X1 + 2, Y, PIT_Z0 - 2}, {PIT_X1 + 2, Y, PIT_Z1 + 2});
  }
  // the street grid
  std::vector<float> avs(NJ_AV, NJ_AV + 3), sts(NJ_ST, NJ_ST + 10);
  for (int i = 0; i < 3; i++) street_(t, {NJ_AV[i], Y, ZN}, {NJ_AV[i], Y, ZS}, HW, sts, fine);
  for (int k = 0; k < 10; k++) {
    for (int i = 0; i < 2; i++) {
      bool toll = k == 2 && i == 0;
      street_(t, {NJ_AV[i + 1] + HW, Y, NJ_ST[k]}, {NJ_AV[i] - HW, Y, NJ_ST[k]}, toll ? TOLL_HW : HW, {NJ_AV[i], NJ_AV[i + 1]}, fine);
    }
  }
  street_(t, {-1960, Y, BR_Z}, {NJ_AV[2] - HW, Y, BR_Z}, 8, {NJ_AV[2]}, fine);
  street_(t, {NJ_AV[0] + HW, Y, BR_Z}, {BR_X2 + 1, Y, BR_Z}, BR_HW, {}, false);
  street_(t, {NJ_AV[0] + HW, Y, NJ_ST[8]}, {xe, Y, NJ_ST[8]}, HW, {}, false);
  street_(t, {NJ_AV[0] + HW, Y, NJ_ST[4]}, {xe, Y, NJ_ST[4]}, 5, {}, false);
  for (int i = 0; i < 3; i++)
    for (int k = 0; k < 10; k++) {
      vec3 n{NJ_AV[i], Y, NJ_ST[k]};
      if (!t.has(n.x, n.z) || !fine) continue;
      bool sig = (i == 0 && (k == 2 || k == 8)) || (i == 1 && k == 2) || (i == 2 && (k == 2 || k == 5));
      if (sig) {
        float e = k != 2 ? HW + 5 : i == 0 ? 19 : i == 1 ? TOLL_HW : HW + 5, w = k == 2 && i == 0 ? TOLL_HW : k == 2 && i == 2 ? 8 : HW;
        prop(PR_SIGNAL, {n.x + HW + .8f, Y, n.z + e + .8f}, PI);
        prop(PR_SIGNAL, {n.x - HW - .8f, Y, n.z - w - .8f}, 0);
      } else {
        for (float s : {-1.f, 1.f}) {
          vec3 q{n.x + s * (HW + 1.2f), Y + CURB, n.z - s * (HW + 5)};
          if (i == 0 && s > 0 && q.x > NJ_AV[0]) continue;
          m.st = S(0x9aa0a2, M_METAL, .5f);
          m.cyl(q, q + vec3{0, 2.6f, 0}, .035f, .035f, 6);
          decal(m, q + vec3{-.38f * -s, 1.85f, s * .05f}, {-s * .76f, 0, 0}, {0, .76f, 0}, tStop);
          solid(SOL_CYL, q, {.05f, 0, .05f}, 0, q.y, q.y + 2.6f, q.y + 2.6f, SF_METAL, true);
        }
      }
    }
  // blocks
  struct Bk {
    int c, k;
    Rect r;
  };
  std::vector<Bk> bk;
  for (int k = 0; k < 9; k++) {
    float a = NJ_ST[k] + HW, b = NJ_ST[k + 1] - HW;
    bk.push_back({0, k, {NJ_AV[1] + HW, NJ_AV[0] - HW, k == 2 ? BR_Z + TOLL_HW : a, k == 1 ? BR_Z - TOLL_HW : b}});
    bk.push_back({1, k, {NJ_AV[2] + HW, NJ_AV[1] - HW, a, b}});
    bk.push_back({2,
                  k,
                  {-1960, NJ_AV[2] - HW,
                   k == 0   ? ZN
                   : k == 2 ? BR_Z + 8
                   : k == 1 ? NJ_ST[1]
                            : NJ_ST[k],
                   k == 1   ? BR_Z - 8
                   : k == 8 ? ZS
                            : NJ_ST[k + 1]}});
    bk.push_back({3,
                  k,
                  {NJ_AV[0] + HW, xe,
                   k == 0   ? ZN
                   : k == 2 ? BR_Z + BR_HW
                   : k == 4 ? NJ_ST[4] + 5
                   : k == 8 ? NJ_ST[8] + HW
                            : NJ_ST[k],
                   k == 1   ? BR_Z - BR_HW
                   : k == 3 ? NJ_ST[4] - 5
                   : k == 7 ? NJ_ST[8] - HW
                   : k == 8 ? ZS
                            : NJ_ST[k + 1]}});
  }
  for (auto &q : bk) {
    const Rect &b = q.r;
    if (!t.meets(b.x0 - 3, b.x1 + 3, b.z0 - 3, b.z1 + 3)) continue;
    const float y = Y + CURB;
    int id = q.c * 10 + q.k;
    const bool lotted = id == 2 || id == 11 || id == 12 || id == 17 || id == 18;
    Rect bed{b.x0 + 3.4f, b.x1 - 3.4f, b.z0 + 3.4f, b.z1 - 3.4f};
    if (q.c == 2) bed = {b.x0, b.x1 - 3.4f, b.z0 + (q.k == 0 || q.k == 2 ? 3.4f : 0), b.z1 - (q.k == 1 || q.k == 8 ? 3.4f : 0)};
    if (q.c == 3) bed = {b.x0 + 4.4f, b.x1, b.z0 + 1, b.z1 - 1};
    slabIn(t, b.x0, b.x1, b.z0, b.z1, Y, pave, fine, &bed, lotted ? S(0x48484a, M_ASPHALT, .95f) : S(q.k & 1 ? 0x62723e : 0x64763e, M_GRASS, .95f));
    vec3 c{(b.x0 + b.x1) * .5f, y, (b.z0 + b.z1) * .5f};
    switch (id) {
      case 1:
        motel(t, {b.x0 + 40, y, b.z0 + 24}, fine);
        homes(t, {b.x0, b.x0 + 76, b.z0 + 62, b.z1}, id, fine, 4 | 8);
        homes(t, {b.x0 + 78, b.x1, b.z0, b.z0 + 42}, id + 50, fine, 1);
        gasStation(t, {b.x1 - 25, y, b.z1 - 21}, fine);
        break;
      case 2:
        carPark(t, {b.x0 + 4, b.x1 - 4, b.z0 + 4, b.z1 - 50}, y, .35f, 7, fine, {b.z0 + 40, b.z0 + 54});
        diner(t, {b.x1 - 30, y, b.z0 + 22}, fine);
        carWash(t, {b.x0 + 26, y, b.z0 + 16}, fine);
        homes(t, {b.x0, b.x1, b.z1 - 45, b.z1}, id, fine, 2);
        break;
      case 5:
        church(t, {b.x1 - 24, y, b.z0 + 32}, fine);
        homes(t, {b.x0, b.x1, b.z0 + 60, b.z1}, id, fine, 2 | 4 | 8);
        homes(t, {b.x0, b.x0 + 62, b.z0, b.z0 + 60}, id + 50, fine, 1);
        break;
      case 7:
        ballPark(t, b, fine);
        break;
      case 11:
        carPark(t, {b.x0 + 4, b.x1 - 4, b.z0 + 28, b.z1 - 4}, y, .42f, 11, fine, {b.z0 + 44, b.z0 + 56, b.z0 + 74, b.z0 + 86, b.z0 + 104, b.z0 + 116});
        stripMall(t, {c.x, y, b.z0 + 24}, 126, fine);
        if (t.has(b.x1 - 12, b.z1 - 10)) poleSign({b.x1 - 12, y, b.z1 - 10}, 0, 6, 7, tTown[22], 6, fine);
        if (fine) {
          for (float x = b.x0 + 24; x < b.x1; x += 38)
            for (float z : {b.z0 + 65, b.z0 + 95})
              if (t.has(x, z)) prop(PR_LAMP, {x, Y, z}, PI / 2);
          if (t.has(c.x + 30, b.z0 + 95)) kicker(c.x + 30, b.z0 + 95, PI / 2, 2.6f, 1.8f, 1.2f, y + .03f);
        }
        break;
      case 12:
        mainStreet(t, {b.x0 + 3.4f, y, b.z0 + 5}, {0, 0, 1}, {-1, 0, 0}, b.z1 - b.z0 - 10, 21, fine);
        mainStreet(t, {b.x1 - 3.4f, y, b.z1 - 5}, {0, 0, -1}, {1, 0, 0}, b.z1 - b.z0 - 10, 33, fine);
        mainStreet(t, {b.x0 + 24, y, b.z1 - 3.4f}, {1, 0, 0}, {0, 0, 1}, b.x1 - b.x0 - 48, 47, fine);
        carPark(t, {b.x0 + 24, b.x1 - 24, b.z0 + 4, b.z1 - 24}, y, .5f, 12, fine, {b.z0 + 20, b.z0 + 34, b.z0 + 58, b.z0 + 72});
        break;
      case 14:
        if (t.has(b.x0 + 34, b.z0 + 40)) townTower({b.x0 + 34, y, b.z0 + 40}, fine);
        fireHouse(t, {b.x1 - 30, y, b.z1 - 20}, fine);
        skatePark(t, {b.x1 - 21.6f, y, b.z0 + 79}, fine);
        homes(t, {b.x0 + 66, b.x1, b.z0, b.z0 + 60}, id, fine, 1);
        homes(t, {b.x0, b.x1 - 62, b.z0 + 80, b.z1}, id + 50, fine, 2);
        break;
      case 17:
        bodyShop(t, b, fine);
        break;
      case 18:
        carPark(t, {b.x0 + 4, b.x1 - 4, b.z0 + 60, b.z0 + 84}, y, .4f, 18, fine, {b.z0 + 66, b.z0 + 78});
        for (int s = 0; s < 2; s++) {
          float z0 = s ? b.z0 + 90 : b.z0 + 8, z1 = z0 + 48;
          vec3 mid{c.x, y, (z0 + z1) * .5f};
          if (t.has(mid.x, mid.z)) {
            shed(b.x0 + 12, b.x1 - 12, z0, z1, y, 9.5f, s ? 0x7a8a8c : 0xb0a088, 0x4a4a48, fine, true);
            docks({s ? b.x1 - 14 : b.x0 + 14, y, s ? z0 : z1}, {s ? -1.f : 1.f, 0, 0}, {0, 0, s ? -1.f : 1.f}, b.x1 - b.x0 - 28, 10, 4.4f, 4.2f,
                  fine ? 2 : -1);
            say(32 + s, {b.x0 + 30, y + 6.4f, z1 + .1f}, {18, 0, 0}, 3);
            billboard({c.x, y + 9.5f, mid.z}, 16, 7, s ? PI / 2 : -PI / 2, 3 + s, 2.4f);
          }
        }
        homes(t, {b.x0, b.x1, b.z1 - 42, b.z1}, id, fine, 2);
        break;
      default:
        if (q.c == 2) {
          homes(t, {b.x0, b.x1, b.z0, b.z1}, id, fine, 8);
          if (q.k != 2 && q.k != 3)
            homes(t, {-1960, -1826, b.z0, b.z1}, id + 50, fine, 8);
          else {
            woods(t, -1960, -1834, b.z0 + 2, b.z1 - 2, y, 11, fine);
            site(t, fine);
          }
        } else if (q.c == 3) {
          for (float z = b.z0 + 6; z < b.z1 - 4; z += fine ? 10.f : 15.f) {
            Rng r((int)(z * 13));
            float gx = -1392 - r.r(0, 12);
            if (t.has(gx, z) && fabsf(z + 560) > 30) grove(gx, y, z, r.r(6, 9.5f), fall(r), (int)(z * 3) & 1023, fine);
          }
        } else
          homes(t, b, id, fine);
    }
  }
  tollPlaza(t, fine);
  overpass(t, fine);
  lookout(t, fine);
  greenGantry(t, fine);
  // railing along the brink, with one gap where Duer Place runs out over the edge
  if (px1 > -1400) {
    std::vector<vec3> p;
    auto put = [&]() {
      if (p.size() > 1) {
        Way w(p);
        if (fine) {
          MB q = mb();
          for (size_t i = 0; i + 1 < p.size(); i++) {
            q.st = S(0x2c3a34, M_METAL, .5f, 0, .3f);
            strut(q, p[i] + vec3{0, 1.05f, 0}, p[i + 1] + vec3{0, 1.05f, 0}, .08f, .06f);
            strut(q, p[i] + vec3{0, .25f, 0}, p[i + 1] + vec3{0, .25f, 0}, .04f, .05f);
            for (int k = 0; k < 6; k++) q.box(lerp(p[i], p[i + 1], k / 6.f) + vec3{0, .54f, 0}, {.018f, .52f, .018f}, 12);
            slope(p[i], p[i + 1], .06f, .2f, 1.06f, SF_METAL, true);
          }
          std::vector<vec3> e;
          for (vec3 v : p) e.push_back(v + vec3{0, 1.09f, 0});
          rail(e, SF_METAL, "Palisade Railing");
        } else {
          MB q = mb();
          q.st = S(0x2c3a34, M_METAL, .5f);
          for (size_t i = 0; i + 1 < p.size(); i++)
            q.quad(p[i] + vec3{0, .8f, 0}, p[i + 1] + vec3{0, .8f, 0}, p[i + 1] + vec3{0, 1.05f, 0}, p[i] + vec3{0, 1.05f, 0});
        }
      }
      p.clear();
    };
    const float st = fine ? 2.5f : 15.f;
    for (float z = t.z0; z <= t.z1 + .01f; z += st) {
      bool gap = fabsf(z - BR_Z) < 17 || fabsf(z - NJ_ST[4]) < 5.5f || (z > 188 && z < 212) || z < ZN || z > ZS;
      if (gap) {
        put();
        continue;
      }
      p.push_back({std::min(brink(z) - .8f, -1377.f), Y, z});
    }
    put();
  }
  if (t.has(-1384, NJ_ST[4])) {
    float bx = brink(NJ_ST[4]);
    MB q = mb();
    vec3 a{bx - 15, Y + .02f, NJ_ST[4]}, b{bx + .6f, Y + 3.4f, NJ_ST[4]};
    Way w({a, b});
    ribbon(w, 0, 1, -4, 4, .02f, S(0xc49a62, M_PLY, .6f));
    q.st = S(0x8d6a40, M_WOOD, .8f);
    for (float s : {-4.f, 4.f}) q.quad({a.x, Y, a.z + s}, {b.x, Y, b.z + s}, {b.x, b.y, b.z + s}, {a.x, a.y, a.z + s});
    q.quad({b.x, Y - 2, b.z + 4}, {b.x, Y - 2, b.z - 4}, {b.x, b.y, b.z - 4}, {b.x, b.y, b.z + 4});
    for (int k = 0; k < 7; k++) {
      q.st = S(k & 1 ? 0xf2efe8 : 0xd8301f, M_PLAIN, .6f);
      q.quad({b.x - .5f, b.y + .02f - .11f, b.z - 4 + (k + 1) * 8 / 7.f}, {b.x, b.y + .03f, b.z - 4 + (k + 1) * 8 / 7.f},
             {b.x, b.y + .03f, b.z - 4 + k * 8 / 7.f}, {b.x - .5f, b.y + .02f - .11f, b.z - 4 + k * 8 / 7.f});
    }
    if (fine) {
      slope(a, b, 4, 2, .02f, SF_WOOD);
      for (float s : {-5.5f, 5.5f}) {
        prop(PR_SAWHORSE, {-1405, Y, NJ_ST[4] + s}, 0);
        prop(PR_CONE, {a.x, Y, a.z + s * .9f});
      }
    }
  }
  if (!fine) return;
  for (int i = 0; i < 3; i++) {
    poleLine(t, {NJ_AV[i] - HW - .7f, Y + CURB, ZN + 6}, {NJ_AV[i] - HW - .7f, Y + CURB, ZS - 6}, 0, i * 50, sts);
  }
  for (int k = 0; k < 10; k++)
    for (int i = 0; i < 2; i++) {
      float a = NJ_AV[i + 1] + HW + 12, b = NJ_AV[i] - HW - 12, hw = k == 2 && i == 0 ? TOLL_HW : HW;
      Rng r(k * 7 + i);
      for (float x = a; x < b; x += 14) {
        float z = NJ_ST[k] + hw + 1.3f;
        if (t.has(x, z)) {
          if ((int)((x - a) / 14) % 3 == 0)
            prop(PR_LAMP, {x, Y, z - .7f}, -PI / 2);
          else if (hw < 10)
            grove(x, Y + CURB, z, r.r(5.5f, 8), fall(r), (int)(x + z) & 1023, true);
        }
        z = NJ_ST[k] - hw - 1.3f;
        if (t.has(x + 7, z)) {
          if (r.chance(.2f))
            prop(PR_HYDRANT, {x + 7, Y + CURB, z + .4f});
          else if (hw < 10)
            grove(x + 7, Y + CURB, z, r.r(5.5f, 8), fall(r), (int)(x - z) & 1023, true);
        }
      }
    }
  for (float z = ZN + 20; z < ZS; z += 36)
    if (t.has(-1408, z) && fabsf(z - BR_Z) > 14 && fabsf(z - NJ_ST[8]) > 9 && fabsf(z - NJ_ST[4]) > 9) {
      prop(PR_LAMP, {NJ_AV[0] + HW + .5f, Y, z}, PI);
      prop(PR_BENCH, {-1389, Y + CURB, z + 12}, PI / 2);
    }
}

// ---- the low bank of the Jersey side: piers, marina, works, export terminal; and what can be seen beyond ----
void Kit::sailBoat(vec3 p, float yaw, float L, int seed, bool fine) {
  Rng r(seed);
  MB m = mb();
  m.X = mAt(p, yaw);
  static const unsigned hc[] = {0xf2f0ea, 0x1f3a5c, 0xf2f0ea, 0x7a1f1c, 0xe4ddc8};
  const float B = L * .3f;
  unsigned hc_ = hc[r.i(5)];
  if (!fine) {
    m.st = S(hc_, M_CARPAINT, .35f);
    m.quad({0, -1, B * .4f}, {L * .6f, -1, B * .5f}, {L, -.6f, 0}, {L, -.6f, 0});
    m.quad({L * .6f, -1, -B * .5f}, {0, -1, -B * .4f}, {L, -.6f, 0}, {L, -.6f, 0});
    m.quad({0, -2.3f, B * .4f}, {L * .6f, -2.3f, B * .45f}, {L * .6f, -1, B * .5f}, {0, -1, B * .4f});
    m.quad({L * .6f, -2.3f, -B * .45f}, {0, -2.3f, -B * .4f}, {0, -1, -B * .4f}, {L * .6f, -1, -B * .5f});
    m.st = S(0xf0eee6, M_PLAIN, .45f);
    if (r.chance(.6f)) {
      m.st = S(0xd8dcdc, M_METAL, .3f, 0, .8f);
      strip(m, {L * .55f, -1, 0}, {L * .55f, L * 1.15f, 0}, {0, 0, 1}, .1f);
    } else
      m.box({L * .5f, -.2f, 0}, {L * .2f, .8f, B * .3f}, 4);
    return;
  }
  hull(m, L, B, -1.1f, 1.2f, S(hc_, M_CARPAINT, .35f), 0x3a1a18, 10, .45f, .5f, .75f);
  m.st = S(0xc8b48c, M_WOOD, .7f);
  deckTop(m, L, B, -1.12f, .45f, .75f, .5f, 8);
  m.st = S(0xf0eee6, M_PLAIN, .45f);
  if (r.chance(.6f)) {
    m.roundBox({L * .45f, -.85f, 0}, {L * .2f, .35f, B * .3f}, .15f);
    m.st = S(0xd8dcdc, M_METAL, .3f, 0, .8f);
    m.cyl({L * .55f, -1, 0}, {L * .55f, L * 1.15f, 0}, .06f, .04f, 7, false);
    m.cyl({L * .55f, .3f, 0}, {L * .12f, .4f, 0}, .05f, .05f, 5, false);
    m.st = S(0x2a4a7a, M_CLOTH, .8f);
    m.cyl({L * .53f, .42f, 0}, {L * .14f, .5f, 0}, .14f, .11f, 7);
    wire({xform(m.X, {L * .55f, L * 1.15f, 0}), xform(m.X, {L * .98f, -.6f, 0})}, .012f, 0x9aa0a2);
  } else {
    m.roundBox({L * .5f, -.5f, 0}, {L * .24f, .65f, B * .34f}, .2f);
    m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
    m.bbox({L * .3f, -.35f, -B * .35f}, {L * .72f, .0f, B * .35f}, 12);
    m.st = S(0xf0eee6, M_PLAIN, .45f);
    m.bbox({L * .3f, .9f, -B * .28f}, {L * .55f, 1.0f, B * .28f});
    for (float s : {-1.f, 1.f})
      for (float x : {.32f, .53f}) m.cyl({L * x, .1f, s * B * .26f}, {L * x, .9f, s * B * .26f}, .03f, .03f, 5, false);
  }
  hullSolid(p, yaw, L, B, -1.0f, SF_METAL);
}

void Kit::crane(vec3 p, float H, float reach, bool fine) {  // ship-to-shore gantry; its boom points along +x
  MB m = mb();
  m.st = S(0xd8641c, M_METAL, .55f);
  for (float x : {-9.f, 9.f})
    for (float z : {-7.f, 7.f}) {
      m.bbox({p.x + x - .6f, p.y, p.z + z - .6f}, {p.x + x + .6f, p.y + H, p.z + z + .6f}, 4);
      if (fine) solidBox({p.x + x - .8f, p.y, p.z + z - .8f}, {p.x + x + .8f, p.y + H, p.z + z + .8f}, SF_METAL);
    }
  for (float x : {-9.f, 9.f}) {
    strut(m, {p.x + x, p.y + 5, p.z - 7}, {p.x + x, p.y + 5, p.z + 7}, .8f, 1);
    strut(m, {p.x + x, p.y + H, p.z - 7}, {p.x + x, p.y + H, p.z + 7}, .9f, 1.2f);
    strut(m, {p.x + x, p.y + 5, p.z - 7}, {p.x + x, p.y + H, p.z + 7}, .4f, .4f);
  }
  for (float z : {-7.f, 7.f}) {
    strut(m, {p.x - 9, p.y + H * .55f, p.z + z}, {p.x + 9, p.y + H * .55f, p.z + z}, .8f, 1);
    strut(m, {p.x - 9, p.y + H * .55f, p.z + z}, {p.x + 9, p.y + H, p.z + z}, .4f, .4f);
  }
  for (float z : {-2.4f, 2.4f}) {
    strut(m, {p.x - 22, p.y + H + .8f, p.z + z}, {p.x + reach, p.y + H + .8f, p.z + z}, .6f, 1.6f, true);
    strut(m, {p.x + 4, p.y + H + 14, p.z + z * .4f}, {p.x + reach * .92f, p.y + H + 1.6f, p.z + z}, .14f, .14f);
    strut(m, {p.x + 4, p.y + H + 14, p.z + z * .4f}, {p.x - 20, p.y + H + 1.6f, p.z + z}, .14f, .14f);
    strut(m, {p.x + 9, p.y + H, p.z + z}, {p.x + 4, p.y + H + 14, p.z + z * .4f}, .6f, .6f);
    strut(m, {p.x - 9, p.y + H, p.z + z}, {p.x + 4, p.y + H + 14, p.z + z * .4f}, .5f, .5f);
  }
  if (fine)
    for (float x = -20; x < reach; x += 5) strut(m, {p.x + x, p.y + H + .8f, p.z - 2.4f}, {p.x + x, p.y + H + .8f, p.z + 2.4f}, .3f, .5f);
  m.st = S(0xf0ece2, M_PLAIN, .5f);
  m.bbox({p.x - 20, p.y + H + 1.6f, p.z - 2.6f}, {p.x - 12, p.y + H + 5, p.z + 2.6f}, 4);
  m.st = S(0x24343a, M_METAL, .15f, 0, .8f);
  m.box({p.x + 14, p.y + H - 1.6f, p.z}, {1.2f, 1.1f, 1.2f});
  m.st = S(0x1c1e20, M_METAL);
  for (float z : {-1.f, 1.f}) m.cyl({p.x + 18, p.y + 9, p.z + z}, {p.x + 18, p.y + H, p.z + z}, .04f, .04f, 4, false);
  m.st = S(0xd8b01c, M_METAL, .5f);
  m.box({p.x + 18, p.y + 8.8f, p.z}, {1.2f, .2f, 5.6f});
}

// Export terminal on the landfill. A painted square with a sign marks where cars for shipping are left (NJ_YARD).
void Kit::yard(const Rect &t, bool fine) {
  const float Y = NJ_LOW;
  auto in = [&](float x, float z) { return t.has(std::min(x, -1261.f), z); };
  const Rect f{NJ_SHORE, YARD_X, YARD_Z0, YARD_Z1};
  float z0 = std::max(t.z0, f.z0), z1 = std::min(t.z1, f.z1);
  if (z1 <= z0) return;
  MB m = mb();
  m.st = S(0x5c5c5e, M_ASPHALT, .95f);
  m.quad({f.x0, Y, z1}, {f.x1, Y, z1}, {f.x1, Y, z0}, {f.x0, Y, z0});
  m.st = S(0x6b6154, M_STONE, .95f, 0, .6f);
  m.quad({f.x1, RIVERBED, z1}, {f.x1, RIVERBED, z0}, {f.x1, Y, z0}, {f.x1, Y, z1});
  if (z0 == f.z0) m.quad({f.x1, RIVERBED, z0}, {f.x0, RIVERBED, z0}, {f.x0, Y, z0}, {f.x1, Y, z0});
  if (z1 == f.z1) m.quad({f.x0, RIVERBED, z1}, {f.x1, RIVERBED, z1}, {f.x1, Y, z1}, {f.x0, Y, z1});
  if (fine) {
    solidBox({f.x1 - 1.2f, RIVERBED, z0}, {f.x1, Y, z1}, SF_CONCRETE);
    if (z0 == f.z0) {
      solidBox({f.x0, RIVERBED, z0}, {f.x1, Y, z0 + 1.2f}, SF_CONCRETE);
      ladder({f.x0 + 30, WATER_Y, z0}, -PI / 2, Y - WATER_Y);
    }
    if (z1 == f.z1) {
      solidBox({f.x0, RIVERBED, z1 - 1.2f}, {f.x1, Y, z1}, SF_CONCRETE);
      ladder({f.x0 + 30, WATER_Y, z1}, PI / 2, Y - WATER_Y);
    }
    for (float z = f.z0 + 10; z < f.z1; z += 26)
      if (z >= z0 && z < z1) {
        m.st = S(0x2c2e30, M_METAL, .6f);
        m.cyl({f.x1 - .8f, Y, z}, {f.x1 - .8f, Y + .5f, z}, .2f, .16f, 10);
        m.st = S(0x161718, M_RUBBER, .9f);
        m.cyl({f.x1 + .35f, WATER_Y + .4f, z + 6}, {f.x1 + .35f, WATER_Y + 3.4f, z + 6}, .45f, .45f, 12);
      }
    street_(t, {RIVER_RD + NJ_HW, Y + .006f, 560}, {-1160, Y + .006f, 560}, NJ_HW, {RIVER_RD}, true);
  }
  // stacks of boxes: rows along x, blocks separated by lanes for the trucks
  static const unsigned cc[] = {0x8a2c22, 0x1f4a7a, 0x2a6a4a, 0xc8761c, 0x6a6e72, 0x7a2a4a, 0xd0b03a, 0x2a7a8a, 0xb8b4a8};
  for (int b = 0; b < 4; b++) {
    float bz = b < 2 ? 482 + b * 29.f : 640 + (b - 2) * 27.f;
    for (int i = 0; i < 5; i++)
      for (int j = 0; j < 7; j++) {
        Rng r(b * 1000 + i * 50 + j);
        float x = -1262 + i * 13.1f + (b & 1) * 4, z = bz + j * 2.62f;
        int h = r.i(5);
        if (b == 3 && i > 2) h = std::max(0, 3 - j / 2);
        if (!in(-1230, z) || !h) continue;
        for (int k = 0; k < h; k++) {
          unsigned c = cc[r.i(9)];
          int tag = r.i(12);
          if (fine)
            container(m, {x, Y + k * 2.61f, z}, true, c, tag);
          else if (k == h - 1) {
            m.st = S(c, M_CORRUGATE, .7f);
            m.bbox({x, Y, z}, {x + 12.2f, Y + h * 2.61f, z + 2.44f}, 4);
          }
        }
        if (fine) solidBox({x, Y, z}, {x + 12.2f, Y + h * 2.61f, z + 2.44f}, SF_METAL);
        if (fine && h < 3) rail({{x, Y + h * 2.61f + .01f, z + 2.44f}, {x + 12.2f, Y + h * 2.61f + .01f, z + 2.44f}}, SF_METAL, "Container");
      }
  }
  // the ship and its cranes
  if (in(-1240, 600)) {
    vec3 p{-1134, 0, 716};
    {
      MB q = mb();
      q.X = mAt(p, -PI / 2);
      hull(q, 246, 27, 6, 12, S(0x7a1f1c, M_CARPAINT, .5f), 0x3a4a3a, fine ? 26 : 12, .74f, 1.4f, .92f);
      q.st = S(0x6a4a3c, M_PLAIN, .8f);
      deckTop(q, 246, 27, 6, .74f, .92f, 1.4f, fine ? 16 : 8);
      q.st = S(0xf0ece2, M_PLAIN, .5f);
      q.bbox({12, 6, -12}, {28, 27, 12}, 4);
      q.bbox({14, 27, -14.5f}, {24, 30, 14.5f}, 4);
      q.st = S(0x24343a, M_METAL, .12f, 0, .85f);
      q.bbox({13.9f, 28.2f, -14.6f}, {24.1f, 29.4f, 14.6f}, 12);
      q.st = S(0x7a1f1c, M_CARPAINT, .5f);
      q.bbox({6, 6, -4}, {12, 31, 4}, 4);
      decal(q, {70, 1.6f, -13.6f}, {-1, 0, 0}, {0, .1f, 0}, tSay[32]);
      for (int s = 0; s < 2; s++) decal(q, {s ? 150.f : 70, .4f, s ? -13.62f : 13.62f}, {s ? -80.f : 80, 0, 0}, {0, 4.6f, 0}, tSay[32]);
      Rng r(77);
      for (int i = 0; i < 13; i++)
        for (int j = 0; j < 9; j++) {
          int h = 1 + r.i(5);
          for (int k = 0; k < h; k++) {
            unsigned c = cc[r.i(9)];
            vec3 lo{36 + i * 13.f, 6.6f + k * 2.61f, -11.4f + j * 2.54f};
            if (fine)
              container(q, lo, true, c, -1);
            else if (k == h - 1 || ((j == 0 || j == 8) && i % 3 == 0)) {
              q.st = S(c, M_CORRUGATE, .7f);
              q.bbox({lo.x, k == h - 1 && j > 0 && j < 8 ? 6.f : lo.y, lo.z}, lo + vec3{12.2f, 2.6f, 2.44f}, k == h - 1 ? 4 : 12);
            }
          }
        }
    }
    if (fine) {
      hullSolid(p, -PI / 2, 246, 27, 6.6f);
      solidBox({-1146, 6, 516}, {-1122, 11.5f, 680}, SF_METAL);
      solidBox({-1146, 6, 686}, {-1122, 30, 706}, SF_METAL);
    }
  }
  for (float z : {516.f, 640.f})
    if (in(-1240, z)) crane({YARD_X - 12, Y, z}, 34, 44, fine);
  vec3 q = NJ_YARD;
  if (!in(q.x, q.z)) return;
  m.st = S(0xf2c21a, M_PAINT, .7f);
  for (float s : {-1.f, 1.f}) {
    m.quad({q.x - 5, Y + .02f, q.z + s * 3.6f + .12f}, {q.x + 5, Y + .02f, q.z + s * 3.6f + .12f}, {q.x + 5, Y + .02f, q.z + s * 3.6f - .12f},
           {q.x - 5, Y + .02f, q.z + s * 3.6f - .12f});
    m.quad({q.x + s * 5 - .12f, Y + .02f, q.z + 3.6f}, {q.x + s * 5 + .12f, Y + .02f, q.z + 3.6f}, {q.x + s * 5 + .12f, Y + .02f, q.z - 3.6f},
           {q.x + s * 5 - .12f, Y + .02f, q.z - 3.6f});
  }
  container(m, {q.x + 7, Y, q.z - 9}, false, 0x24303a, -1);
  for (float s : {-1.f, 1.f}) {
    m.st = S(0x24303a, M_CORRUGATE, .7f);
    plate(m, {q.x + 7 + (s > 0 ? 2.44f : 0), Y + 2.6f, q.z + 3.2f}, {q.x + 7 + (s > 0 ? 2.44f : 0), Y + .1f, q.z + 3.2f},
          {q.x + 7 + (s > 0 ? 3.4f : -1), Y + .1f, q.z + 4.1f}, {q.x + 7 + (s > 0 ? 3.4f : -1), Y + 2.6f, q.z + 4.1f}, .06f);
  }
  blk({q.x - 22, Y, q.z - 14}, {q.x - 12, Y + 3, q.z - 10.5f}, S(0xd8d0b8, M_CORRUGATE, .7f), fine);
  panes({q.x - 22, Y, q.z - 10.5f}, {1, 0, 0}, {0, 0, 1}, 10, 3, 1, 1.8f, 1.2f, 1, 3, 811);
  sign({q.x - 21, Y + 3.05f, q.z - 10.45f}, {8, 0, 0}, {0, 1.3f, 0}, tTown[23], .3f);
  if (!fine) return;
  solidBox({q.x + 7, Y, q.z - 9}, {q.x + 9.44f, Y + 2.6f, q.z + 3.2f}, SF_METAL);
  Rng r(4);
  for (int i = 0; i < 16; i++) tinCar({-1258 + (i % 8) * 3.1f, Y, 590.f + (i / 8) * 16}, i & 1 ? PI / 2 : -PI / 2, r.chance(.75f) ? 1 : 3, carTint(r), true);
  for (float x : {-1255.f, -1215.f, -1172.f}) prop(PR_LAMP, {x, Y, 572}, -PI / 2);
  {
    vec3 a{-1254, Y, 628}, b{-1242, Y + 3.2f, 628};
    m.st = S(0xb8a030, M_METAL, .6f);
    Way w({a, b});
    ribbon(w, 0, 1, -2.4f, 2.4f, .02f, S(0x8a8478, M_METAL, .7f));
    m.st = S(0xb8a030, M_METAL, .6f);
    for (float s : {-2.4f, 2.4f}) strut(m, a + vec3{0, -.1f, s}, b + vec3{0, -.25f, s}, .2f, .5f, true);
    strut(m, {b.x - .3f, Y, b.z - 2}, {b.x - .3f, b.y, b.z - 2}, .3f, .3f);
    strut(m, {b.x - .3f, Y, b.z + 2}, {b.x - .3f, b.y, b.z + 2}, .3f, .3f);
    slope(a, b, 2.4f, .1f, .02f, SF_METAL);
  }  // loading ramp left pointing at the river
}

void Kit::lowBank(const Rect &t, bool fine) {
  if (t.x1 < -1300) return;
  const float Y = NJ_LOW;
  MB m = mb();
  yard(t, fine);
  auto on = [&](float z) { return z >= t.z0 && z < t.z1; };
  const Finish wd = S(0x7a6a56, M_WOOD, .9f, 0, .5f);
  auto jetty = [&](float x0, float x1, float a, float b, Finish top, float y) {
    m.st = top;
    m.quad({x0, y, b}, {x1, y, b}, {x1, y, a}, {x0, y, a});
    m.st = S(0x4a3c30, M_WOOD, .9f, 0, .6f);
    m.bbox({x0, y - .5f, a}, {x1, y - .001f, b}, 12);
    if (fine) {
      solidBox({x0, RIVERBED, a}, {x1, y, b}, SF_WOOD);
      for (float x = x0 + 2; x < x1; x += 5)
        for (float z : {a + .2f, b - .2f}) m.cyl({x, RIVERBED + 4, z}, {x, y - .4f, z}, .18f, .18f, 6, false);
      ladder({x1 - 4, WATER_Y, b}, PI / 2, y - WATER_Y);
    }
  };
  if (on(-930)) {
    stumps(-1266, -1196, -952, -910, 301, fine);
    m.st = S(0x5a3a2c, M_METAL, .8f);
    for (float z : {-944.f, -918.f})
      for (float x : {-1258.f, -1246.f}) {
        m.bbox({x - .3f, RIVERBED, z - .3f}, {x + .3f, 15, z + .3f});
        if (fine) solidBox({x - .3f, RIVERBED, z - .3f}, {x + .3f, 15, z + .3f}, SF_METAL);
      }
    for (float x : {-1258.f, -1246.f}) {
      strut(m, {x, 14.5f, -944}, {x, 14.5f, -918}, .5f, 1.2f);
      strut(m, {x, 7, -944}, {x, 14, -918}, .25f, .25f);
      strut(m, {x, 14, -944}, {x, 7, -918}, .25f, .25f);
    }
    jetty(NJ_SHORE, -1210, -884, -872, wd, Y);
  }
  if (on(-880) && fine) {
    m.st = S(0x5a4030, M_METAL, .8f);
    for (float x = -1286; x < -1274; x += 6) {
      m.box({x, Y + .08f, -905}, {.06f, .07f, 50});
      m.box({x + 1.44f, Y + .08f, -905}, {.06f, .07f, 50});
    }
    m.st = S(0x4a3a2c, M_WOOD, .95f);
    for (float z = -954; z < -856; z += 1.2f)
      for (float x : {-1285.3f, -1279.3f}) m.box({x, Y + .02f, z}, {1.3f, .05f, .12f});
    boxcar({-1285.3f, Y, -930}, 0x7a3a24, 34);
    boxcar({-1285.3f, Y, -912}, 0x2a4a6a, 36);
    boxcar({-1279.3f, Y, -890}, 0x6a5a34, 32);
  }
  if (on(-640)) {
    shed(-1289, -1273, -694, -590, Y, 12, 0x8a5a44, 0x4a4540, fine, true);
    docks({-1289, Y, -692}, {0, 0, 1}, {-1, 0, 0}, 100, 9, 5, 4.4f, fine ? 4 : -1);
    sign({-1272.9f, Y + 7.6f, -600}, {0, 0, -84}, {0, 3.6f, 0}, tTown[24], .15f);
    jetty(NJ_SHORE, -1222, -650, -636, wd, Y);
  }
  if (on(-400)) {  // marina
    jetty(NJ_SHORE, -1186, -452, -446, wd, -.5f);
    jetty(NJ_SHORE, -1186, -402, -396, wd, -.5f);
    jetty(NJ_SHORE, -1186, -352, -346, wd, -.5f);
    if (fine)
      for (float z : {-449.f, -399.f, -349.f}) {
        slope({NJ_SHORE - 7, Y, z}, {NJ_SHORE + .2f, -.5f, z}, 2.4f, .5f, .02f, SF_WOOD);
        slope({NJ_SHORE + 6, -.5f, z}, {NJ_SHORE - 1, Y, z}, 2, .3f, .02f, SF_WOOD);
        m.st = wd;
        m.quad({NJ_SHORE + 6, -.48f, z + 2}, {NJ_SHORE + 6, -.48f, z - 2}, {NJ_SHORE - 1, Y + .02f, z - 2}, {NJ_SHORE - 1, Y + .02f, z + 2});
      }
    for (int k = 0; k < 3; k++)
      for (int i = 0; i < 11; i++)
        for (int s = 0; s < 2; s++) {
          Rng r(k * 100 + i * 2 + s);
          if (r.chance(.2f)) continue;
          float x = -1258 + i * 6.4f, z = -449 + k * 50.f + (s ? 3.8f : -3.8f);
          sailBoat({x, 0, z}, s ? PI / 2 : -PI / 2, r.r(8, 13), k * 100 + i * 2 + s, fine);
        }
    blk({-1290, Y, -372}, {-1276, Y + 6, -330}, S(0x8fa4b0, M_PLAIN, .8f), fine, SF_WOOD);
    {
      MB q = mb();
      roof2(q, -1290, -1276, -372, -330, Y + 6, 3.2f, false, .8f, S(0x4a4644, M_ROOF, .95f));
    }
    panes({-1276, Y, -330}, {0, 0, -1}, {1, 0, 0}, 42, 10, 2, 2.4f, 1.5f, .9f, 2.8f, 820, fine ? 0xf4f2ea : 0);
    panes({-1290, Y, -372}, {0, 0, 1}, {-1, 0, 0}, 42, 10, 2, 2.0f, 1.5f, .9f, 2.8f, 822, fine ? 0xf4f2ea : 0);
    sign({-1290.1f, Y + 4.6f, -362}, {0, 0, 22}, {0, 1.3f, 0}, tTown[25], .3f);
  }
  if (on(-165)) {  // the coffee works, with a cup that steams in neon toward Manhattan
    blk({-1290, Y, -232}, {-1273, Y + 24, -98}, S(0xb8a078, M_FACADE, .9f, 0, 6 / 8.f), fine);
    m.st = S(0xb8a078, M_BRICK, .9f, 0, .6f);
    m.bbox({-1290.3f, Y + 23.4f, -232.3f}, {-1272.7f, Y + 24.6f, -97.7f});
    panes({-1273, Y, -98}, {0, 0, -1}, {1, 0, 0}, 134, 26, 6, 3.6f, 2.4f, 1.2f, 3.8f, 830);
    panes({-1290, Y, -232}, {0, 0, 1}, {-1, 0, 0}, 134, 26, 6, 3.6f, 2.4f, 1.2f, 3.8f, 834);
    m.st = S(0x9a8462, M_BRICK, .9f, 0, .6f);
    m.cyl({-1282, Y + 24, -112}, {-1282, Y + 52, -112}, 2.4f, 1.8f, fine ? 20 : 8);
    if (fine) solid(SOL_CYL, {-1282, 0, -112}, {2.4f, 0, 2.4f}, 0, Y + 20, Y + 52, Y + 52, SF_BRICK);
    m.st = S(0x2a2c30, M_METAL, .5f);
    for (float z = -224; z < -128; z += 8) {
      m.cyl({-1275, Y + 24.6f, z}, {-1275, Y + 40, z}, .14f, .14f, 5, false);
      m.cyl({-1284, Y + 24.6f, z}, {-1275, Y + 36, z}, .09f, .09f, 4, false);
    }
    for (float h : {27.f, 33.f, 40.f}) m.cyl({-1275, Y + h, -224}, {-1275, Y + h, -128}, .1f, .1f, 5, false);
    sign({-1274.7f, Y + 27, -150}, {0, 0, -74}, {0, 10.5f, 0}, tTown[26], .9f);
    sign({-1274.7f, Y + 26, -128}, {0, 0, -19}, {0, 19, 0}, tTown[27], .9f);
    jetty(NJ_SHORE, -1236, -190, -170, S(0x8c867a, M_SIDEWALK, .9f), Y);
    if (fine) {
      docks({-1290, Y, -228}, {0, 0, 1}, {-1, 0, 0}, 60, 6, 5, 4.4f, 1);
      m.st = S(0x5a4632, M_CLOTH, .9f);
      for (int i = 0; i < 9; i++) m.roundBox({-1250 + (i % 3) * 1.3f, Y + .4f + (i / 6) * .7f, -186.f + (i % 2) * 1.1f}, {.6f, .36f, .5f}, .2f);
    }
  }
  if (on(110)) {
    m.st = S(0xc8b48c, M_ROOF, .95f);
    m.quad({RIVER_RD + NJ_HW + 2.6f, Y + .01f, 190}, {NJ_SHORE, Y + .01f, 190}, {NJ_SHORE, Y + .01f, 30}, {RIVER_RD + NJ_HW + 2.6f, Y + .01f, 30});
    m.st = S(0x6a4438, M_METAL, .8f);
    m.bbox({-1258, WATER_Y - 1, 70}, {-1212, .8f, 142}, 4);
    m.st = S(0x9a7448, M_ROOF, .95f);
    m.quad({-1257.5f, .82f, 122}, {-1212.4f, .82f, 122}, {-1212.4f, .82f, 90}, {-1257.5f, .82f, 90});
    m.quad({-1224, .82f, 118}, {-1212.4f, 3.4f, 116}, {-1212.4f, 3.4f, 96}, {-1224, .82f, 94});
    m.quad({-1212.4f, .8f, 118}, {-1212.4f, .8f, 94}, {-1212.4f, 3.4f, 96}, {-1212.4f, 3.4f, 116});
    m.quad({-1224, .82f, 118}, {-1212.4f, .8f, 118}, {-1212.4f, 3.4f, 116}, {-1212.4f, 3.4f, 116});
    m.quad({-1212.4f, .8f, 94}, {-1224, .82f, 94}, {-1212.4f, 3.4f, 96}, {-1212.4f, 3.4f, 96});
    if (fine) {
      solidBox({-1258, RIVERBED, 70}, {-1212, .8f, 142}, SF_METAL);
      solidBox({-1257.5f, .5f, 90}, {-1212.4f, .82f, 122}, SF_DIRT);
      solid(SOL_WEDGE, {-1218.2f, 0, 106}, {5.8f, 0, 11}, 0, .5f, .82f, 3.4f, SF_DIRT);
      ladder({-1212, WATER_Y, 84}, 0, .8f - WATER_Y);
      ladder({-1230, WATER_Y, 142}, PI / 2, .8f - WATER_Y);
      ladder({-1230, WATER_Y, 70}, -PI / 2, .8f - WATER_Y);
    }
    m.st = S(0x8a7058, M_ROOF, .95f);
    for (float z : {82.f, 129.f}) {
      m.cyl({-1247, .8f, z}, {-1247, 6.2f, z}, 7.5f, .4f, fine ? 22 : 8);
      if (fine)
        for (int k = 0; k < 6; k++) {
          float q = k * PI / 3;
          solid(SOL_WEDGE, vec3{-1247, 0, z} - yawDir(q) * 3.6f, {3.6f, 0, 2.2f}, q, .5f, .8f, 6.0f, SF_DIRT);
        }
    }
    vec3 a{-1283.6f, Y, 106}, b{-1270.6f, Y + 3.0f, 106};
    Way w({a, b});
    ribbon(w, 0, 1, -3.4f, 3.4f, .02f, S(0x9a7448, M_ROOF, .95f));
    m.st = S(0x9a7448, M_ROOF, .95f);
    for (float s : {-1.f, 1.f}) m.quad({a.x, Y, a.z + s * 3.4f}, {b.x, Y, b.z + s * 5.4f}, {b.x, b.y, b.z + s * 3.4f}, {a.x, a.y, a.z + s * 3.4f});
    m.quad({b.x, Y, b.z + 5.4f}, {b.x, Y, b.z - 5.4f}, {b.x, b.y, b.z - 3.4f}, {b.x, b.y, b.z + 3.4f});
    if (fine) {
      slope(a, b, 3.4f, .4f, .02f, SF_DIRT);
      Rng r(9);
      for (int i = 0; i < 7; i++) tinCar({-1286, Y + .01f, 40.f + i * 6}, r.chance(.5f) ? 0 : PI, 1, carTint(r), true);
    }
  }  // dirt barge and a jump onto it
  if (on(330)) {
    shed(-1290, -1274, 270, 400, Y, 9, 0x7a7466, 0x504a44, fine, true);
    stumps(-1266, -1206, 300, 344, 330, fine);
    if (fine) docks({-1290, Y, 274}, {0, 0, 1}, {-1, 0, 0}, 120, 10, 5, 4.6f, 0);
    say(35, {-1273.9f, Y + 5.4f, 360}, {0, 0, -26}, 3);
  }
  if (on(830))
    for (int i = 0; i < 6; i++) {
      float z = 745 + i * 34.f, x = -1291;
      if (z > 990) break;
      m.st = S(i % 3 == 1 ? 0xc8d0ce : 0xe0dccc, M_PLAIN, .6f);
      m.cyl({x, Y, z}, {x, Y + 11, z}, 13, 13, fine ? 36 : 14);
      m.st = S(0x9a9f9c, M_METAL, .6f);
      m.cyl({x, Y + 11, z}, {x, Y + 11.4f, z}, 13.2f, 13.2f, fine ? 36 : 14);
      if (i % 2 == 0) sign({x + 13.06f, Y + 5.5f, z + 5}, {0, 0, -10}, {0, 2.6f, 0}, tTown[28]);
      if (fine) {
        solid(SOL_CYL, {x, 0, z}, {13, 0, 13}, 0, Y - 1, Y + 11.4f, Y + 11.4f, SF_METAL);
        m.st = S(0xb8a030, M_METAL, .5f);
        const int N = 26;
        for (int k = 0; k < N; k++) {
          float a = -.6f + 2.6f * k / N;
          vec3 q{x + cosf(a) * 13.7f, Y + 11.f * (k + 1) / N, z + sinf(a) * 13.7f};
          m.box(q, {.7f, .04f, .7f});
          solid(SOL_BOX, q, {.8f, 0, .8f}, a, q.y - .1f, q.y, q.y, SF_METAL, true);
        }
      }
    }
}

void Kit::boxcar(vec3 p, unsigned c, int name) {
  MB m = mb();
  m.st = S(c, M_CORRUGATE, .75f);
  m.bbox({p.x - 1.5f, p.y + 1.1f, p.z - 7}, {p.x + 1.5f, p.y + 4.2f, p.z + 7});
  m.st = S(0x2a2624, M_METAL, .7f);
  m.bbox({p.x - 1.3f, p.y + .8f, p.z - 7.4f}, {p.x + 1.3f, p.y + 1.1f, p.z + 7.4f});
  for (float z : {-5.2f, -3.6f, 3.6f, 5.2f})
    for (float s : {-.78f, .78f}) m.cyl({p.x + s - .06f, p.y + .55f, p.z + z}, {p.x + s + .06f, p.y + .55f, p.z + z}, .42f, .42f, 14);
  decal(m, {p.x + 1.52f, p.y + 2.2f, p.z + 5}, {0, 0, -7}, {0, 1.4f, 0}, tSay[name]);
  decal(m, {p.x - 1.52f, p.y + 2.2f, p.z - 5}, {0, 0, 7}, {0, 1.4f, 0}, tSay[name]);
  solidBox({p.x - 1.5f, p.y, p.z - 7}, {p.x + 1.5f, p.y + 4.2f, p.z + 7}, SF_METAL);
  rail({{p.x + 1.5f, p.y + 4.21f, p.z - 7}, {p.x + 1.5f, p.y + 4.21f, p.z + 7}}, SF_METAL, "Boxcar");
}

// Everything past the edge of play: more plateau, refinery flares, ridge lines, the far shores up and down the river. One call for the whole map.
// A house of the towns nobody can reach: four walls, a pitched roof.
void Kit::gabled(MB &m, Rng &r, vec3 p) {
  static const unsigned side[] = {0xe0dac8, 0xc0cacc, 0xcfc49f, 0xb0bca8, 0x8a4a38, 0xa06a4c}, rf[] = {0x4a4644, 0x5a4a40, 0x3c4246};
  const float w = r.r(3.8f, 5.2f), d = r.r(5, 6.5f), h = r.chance(.3f) ? 3.4f : 6.f, g = w * .75f;
  vec3 a = p + vec3{-d, 0, -w}, b = p + vec3{d, h, w};
  const Finish wall = S(rgb(side[r.i(6)]) * r.r(.8f, 1.05f), M_FACADE, .9f, 0, 1 / 8.f);
  m.st = wall;
  m.bbox(a, b, 12);
  vec3 r0{a.x, b.y + g, p.z}, r1{b.x, b.y + g, p.z};
  m.st = S(rf[r.i(3)], M_ROOF, .95f);
  m.quad({a.x - .4f, b.y - .2f, b.z + .4f}, {b.x + .4f, b.y - .2f, b.z + .4f}, r1, r0);
  m.quad({b.x + .4f, b.y - .2f, a.z - .4f}, {a.x - .4f, b.y - .2f, a.z - .4f}, r0, r1);
  m.st = S(rgb(side[r.i(6)]) * .9f, M_PLAIN, .9f);
  m.quad({a.x, b.y, a.z}, {a.x, b.y, b.z}, r0, r0);
  m.quad({b.x, b.y, b.z}, {b.x, b.y, a.z}, r1, r1);
}

// The Jersey side ends at a highway noise wall: concrete panels between posts that step with the ground, creeper and paint on some of them. The two roads
// that meet it are closed off.
void Kit::noiseWall(const Rect &t, bool fine) {
  const float X = MAP_X0 - 6, Z0 = MAP_Z0 - 4, Z1 = MAP_Z1 + 4;
  struct Run {
    vec2 a, b;
  };
  for (Run q : {Run{{X, Z1}, {X, Z0}}, Run{{X, Z0}, {NJ_SHORE, Z0}}, Run{{NJ_SHORE, Z1}, {X, Z1}}}) {
    vec2 d = norm(q.b - q.a);
    float L = len(q.b - q.a);
    int n = (int)roundf(L / 5);
    for (int i = 0; i < n; i++) {
      vec2 u = q.a + d * (L * i / n), v = q.a + d * (L * (i + 1) / n), c = (u + v) * .5f;
      if (!t.has(c.x, c.y)) continue;
      float ya = terrainY(u.x, u.y), yb = terrainY(v.x, v.y), w = L / n;
      if (fabsf(ya - yb) > 5) continue;
      const float lo = std::min(ya, yb) - .8f, hi = std::max(ya, yb) + 4.6f;
      Rng r((int)(c.x * 3 + c.y * 7));
      MB m = facade({u.x, 0, u.y}, {d.x, 0, d.y}, {-d.y, 0, d.x});
      m.st = S(rgb(0xa39780) * r.r(.88f, 1.06f), M_STONE, .92f, 0, .6f);
      m.bbox({0, lo, -.12f}, {w, hi, .12f}, 4);
      if (!fine) continue;
      m.st = S(0x8f8674, M_STONE, .9f, 0, 1);
      m.bbox({-.22f, lo, -.24f}, {.22f, hi + .25f, .24f}, 4);
      m.bbox({.22f, hi - .14f, -.18f}, {w - .22f, hi + .1f, .18f});
      m.bbox({.22f, hi - 1.5f, .12f}, {w - .22f, hi - 1.36f, .17f}, 32);
      solidBox({std::min(u.x, v.x) - .15f, lo, std::min(u.y, v.y) - .15f}, {std::max(u.x, v.x) + .15f, hi, std::max(u.y, v.y) + .15f}, SF_CONCRETE);
      if (r.chance(.22f)) {
        const float h = r.r(.9f, 2.1f);
        foliage(m, {w * .5f, std::max(ya, yb) + h, .22f}, {w * .52f, h, .13f}, (int)(130 * h), r, .15f);
      } else if (r.chance(.10f))
        decal(m, {.8f, std::max(ya, yb) + .7f, .13f}, {3.4f, 0, 0}, {0, 1.4f, 0}, tTags[r.i(8)]);
    }
  }
  for (float z = Z0; z < Z1; z += 8)
    if (t.has(X - 6, z) && fabsf(z - BR_Z) > 10) {
      Rng r((int)(z * 5));
      grove(X - r.r(5, 14), NJ_Y, z + r.r(0, 6), r.r(9, 15), fall(r), (int)(z * 3) & 1023, fine);
    }
  auto shut = [&](vec3 p, float yaw) {
    if (!fine || !t.has(p.x, p.z)) return;
    MB m = mb();
    m.X = mAt(p, yaw);
    for (float s : {-1.f, 0.f, 1.f}) prop(PR_SAWHORSE, xform(m.X, {0, 0, s * 2.7f}), yaw);
    m.st = S(0x6a7072, M_METAL, .5f);
    for (float s : {-1.35f, 1.35f}) m.bbox({-1.5f, 0, s - .04f}, {-1.42f, 2.6f, s + .04f});
    board(xform(m.X, {-1.4f, 1.6f, 1.6f}), xdir(m.X, {0, 0, -3.2f}), {0, .97f, 0}, East::tClosed, .05f);
  };
  shut({X + 5, NJ_Y, BR_Z}, 0);
}

void Kit::horizon() {
  MB m = mb();
  m.st = S(0x62723e, M_GRASS, .95f);
  auto q = [&](float a, float b, float c, float d, float y) {
    for (float x = a; x < b - 1; x += 400)
      for (float z = c; z < d - 1; z += 400) {
        float e = std::min(b, x + 400), f = std::min(d, z + 400);
        m.quad({x, y, f}, {e, y, f}, {e, y, z}, {x, y, z});
      }
  };
  q(-3400, -1960, -3000, 3000, NJ_Y);
  q(-1960, -1378, -3000, -1500, NJ_Y);
  q(-1960, -1378, 1200, 3000, NJ_Y);
  m.st = S(0x687a40, M_GRASS, .95f);
  q(-1378, NJ_SHORE, -3000, -1500, NJ_LOW);
  q(-1378, NJ_SHORE, 1200, 3000, NJ_LOW);
  Rng r(2002);
  for (int s = 0; s < 2; s++)
    for (float z = s ? 1200.f : -3000; z < (s ? 3000.f : -1500); z += 26) {
      float x = -1374 + r.r(-4, 4), h = r.r(-4, 1);
      m.st = S(rgb(0x6f665e) * r.r(.7f, 1.1f), M_ROCK, .95f);
      m.bbox({x - 6, 2, z}, {x + r.r(2, 8), NJ_Y + h, z + 26.2f}, 4);
      m.st = S(rgb(0x5a6a34) * r.r(.8f, 1.2f), M_GRASS, .95f);
      m.quad({x, 18, z + 26}, {x + 40, 2, z + 26}, {x + 40, 2, z}, {x, 18, z});
    }
  for (int i = 0; i < 150; i++) {
    float x = r.r(-2700, -1990), z = r.r(-2400, 2400), h = r.r(8, 13), w = r.r(14, 30), d = r.r(12, 24);
    if (r.chance(.12f)) h = r.r(24, 62);
    m.st = S(rgb(r.chance(.5f) ? 0x8a7a68 : 0x9a5a48) * r.r(.7f, 1.2f), M_FACADE, .9f, 0, r.i(8) / 8.f);
    m.bbox({x, NJ_Y, z}, {x + w, NJ_Y + h, z + d}, 4);
  }
  // the next towns: streets of gabled houses that thin out to the west, trees between them, and a wooded ridge behind
  for (int k = 0; k < 8; k++) {
    float x = -1996 - k * 92.f;
    m.st = S(0x4c4c4e, M_ASPHALT, .95f);
    m.bbox({x - 4.5f, NJ_Y - 1, -2200}, {x + 4.5f, NJ_Y + .35f, 2200}, 4);
    for (float z = -2190; z < 2190; z += 14.5f)
      for (float s : {-1.f, 1.f}) {
        if (!r.chance(.80f - k * .07f)) {
          if (r.chance(.4f)) {
            float h = r.r(7, 13);
            m.crown({x + s * r.r(12, 40), NJ_Y + h * .55f, z}, {h * .5f, h * .5f, h * .5f}, rgb(fall(r)) * .8f, z);
          }
          continue;
        }
        gabled(m, r, {x + s * r.r(14, 17), NJ_Y, z});
      }
  }
  const int RN = 60, RM = 5;
  auto hill = [](int i, int j) {
    float z = -3000 + 6000.f * i / RN, u = (float)j / RM;
    return vec3{-2700 - 680 * u, NJ_Y - 1 + sinf(u * 2.5f) * (46 + 62 * landNoise(z * .0021f, 5.5f) + 16 * landNoise(z * .013f, 1.7f)), z};
  };
  const uint32_t v0 = (uint32_t)m.out->v.size();
  for (int i = 0; i <= RN; i++)
    for (int j = 0; j <= RM; j++) {
      m.st = S(rgb(0x5c5a34) * r.r(.7f, 1.2f), M_GRASS, .95f);
      vec3 q = hill(i, j);
      m.vert(q, {.35f, .94f, 0}, {q.x, q.z});
    }
  for (int i = 0; i < RN; i++)
    for (int j = 0; j < RM; j++) {
      uint32_t a = v0 + i * (RM + 1) + j, b = a + RM + 1;
      m.tri(a, a + 1, b + 1);
      m.tri(a, b + 1, b);
    }
  for (int i = 0; i < 1200; i++) {
    int a = r.i(RN), b = i < 300 ? 0 : r.i(RM - 1);
    vec3 q = lerp(lerp(hill(a, b), hill(a + 1, b), r.f()), lerp(hill(a, b + 1), hill(a + 1, b + 1), r.f()), r.f());
    float h = r.r(12, 24);
    m.crown(q + vec3{0, h * .3f, 0}, {h, h * .6f, h * 1.2f}, rgb(fall(r)) * .62f, q.z);
  }
  for (int i = 0; i < 520; i++) {
    float x = r.r(-1950, -1330), z = (i & 1 ? 1 : -1) * r.r(1210, 2300) - (i & 1 ? 0 : 300), h = r.r(9, 16);
    m.crown({x, (x > -1375 ? 12 : NJ_Y) + h * .5f, z}, {h * .55f, h * .55f, h * .55f}, rgb(fall(r)) * .8f, x);
  }
  // refinery to the south-west: tanks, columns, striped stacks
  for (int i = 0; i < 26; i++) {
    float x = r.r(-2300, -2020), z = r.r(850, 1500), k = r.r(12, 26);
    m.st = S(rgb(0xd8d4c4) * r.r(.8f, 1.05f), M_PLAIN, .6f);
    m.cyl({x, NJ_Y, z}, {x, NJ_Y + r.r(9, 15), z}, k, k, 14);
  }
  for (int i = 0; i < 16; i++) {
    float x = r.r(-2200, -2020), z = r.r(900, 1300), h = r.r(26, 70);
    m.st = S(0x8a9294, M_METAL, .5f);
    m.cyl({x, NJ_Y, z}, {x, NJ_Y + h, z}, 2.6f, 2.0f, 8);
    if (i % 4 == 0)
      for (int k = 0; k < 6; k++) {
        m.st = S(k & 1 ? 0xf0ece2 : 0xc8301f, M_PLAIN, .6f);
        m.cyl({x + 14, NJ_Y + k * 14.f, z}, {x + 14, NJ_Y + k * 14.f + 14, z}, 3.2f - k * .2f, 3.0f - k * .2f, 10);
      }
    if (i % 5 == 0) {
      m.st = S(0xffa040, M_GLOW, .5f, 1);
      m.ball({x + 14, NJ_Y + (i % 4 ? h : 86.f) + 3, z}, {1.6f, 3.6f, 1.6f}, 7, 6);
    }
  }
  // across the East River: low works, four striped chimneys, a soft-drink sign in lights, and a cantilever bridge going over
  m.st = S(0x6a6e66, M_STONE, .9f);
  m.bbox({2160, -9, -3000}, {3400, .4f, 3000}, 4);
  for (int i = 0; i < 360; i++) {
    float x = 2172 + r.f() * r.f() * 900, z = r.r(-2700, 2700), h = r.r(8, 26) + (r.chance(.05f) ? r.r(20, 60) : 0), w = r.r(20, 60), d = r.r(16, 50);
    m.st = S(rgb(r.chance(.5f) ? 0x8a5a48 : 0x8a8478) * r.r(.75f, 1.15f), M_FACADE, .9f, 0, r.chance(.6f) ? 6 / 8.f : r.i(8) / 8.f);
    m.bbox({x, 0, z}, {x + w, h, z + d}, 4);
  }
  for (int k = 0; k < 4; k++)
    for (int j = 0; j < 5; j++) {
      m.st = S(j == 4 ? 0xc8301f : j == 3 ? 0xf0ece2 : 0xa8a298, M_STONE, .8f);
      m.cyl({2205, j * 22.f, -360.f + k * 34}, {2205, j * 22.f + 22, -360.f + k * 34}, 5.4f - j * .4f, 5.0f - j * .4f, 14);
    }
  m.st = S(0x8a8478, M_STONE, .9f);
  m.bbox({2180, 0, -400}, {2250, 34, -230}, 4);
  m.st = S(0x24282a, M_METAL, .6f);
  for (float z = 64; z < 130; z += 11) {
    m.bbox({2164, 0, z}, {2164.6f, 21, z + .6f}, 4);
  }
  sign({2163.6f, 6, 60}, {0, 0, 72}, {0, 15, 0}, tTown[29], 1);
  const float BZ = -1040;
  m.st = S(0x7a7464, M_METAL, .6f);
  auto top = [](float x) {
    float d = std::min(fabsf(x - 1990), fabsf(x - 2150));
    return 54 + 40 * expf(-d * .035f);
  };
  for (float x = 1800; x < 2420; x += 10)
    for (float z : {BZ - 12, BZ + 12}) {
      strut(m, {x, 42, z}, {x + 10, 42, z}, 1, 1.6f);
      strut(m, {x, top(x), z}, {x + 10, top(x + 10), z}, 1, 1.4f);
      strut(m, {x, 42, z}, {x + 10, top(x + 10), z}, .5f, .6f);
      strut(m, {x, top(x), z}, {x, 42, z}, .5f, .6f);
    }
  m.st = S(0x55555a, M_ASPHALT, .9f);
  m.bbox({1800, 41, BZ - 12}, {2420, 42, BZ + 12});
  for (float x : {1990.f, 2150.f}) {
    m.st = S(0x9a927e, M_STONE, .9f, 0, .7f);
    m.bbox({x - 5, -9, BZ - 15}, {x + 5, 40, BZ - 7}, 4);
    m.bbox({x - 5, -9, BZ + 7}, {x + 5, 40, BZ + 15}, 4);
    m.st = S(0x7a7464, M_METAL, .6f);
    for (float z : {BZ - 12, BZ + 12}) lathe(m, {x, 94, z}, {0, 1, 0}, {{1.4f, 0}, {.9f, 5}, {.05f, 14}}, 6);
  }
  for (int s = 0; s < 2; s++)
    for (int i = 0; i < 240; i++) {
      float x = r.r(-440, 1860), z = s ? r.r(1250, 2900) : r.r(-2900, -1640), u = 1 - std::min(1.f, fabsf(x - 700) / 1300),
            h = r.r(16, 44) + (r.chance(.18f) ? u * r.r(20, s ? 150 : 60) : 0), w = r.r(26, 60), d = r.r(26, 60);
      m.st = S(rgb(r.chance(.5f) ? 0x8a6a58 : 0xa09684) * r.r(.75f, 1.1f), M_FACADE, .9f, 0, r.i(8) / 8.f);
      m.bbox({x, 0, z}, {x + w, h, z + d}, 4);
    }
  m.st = S(0x55555a, M_ASPHALT, .9f);
  m.bbox({SHORE_W, -9, 1174}, {SHORE_E, -.05f, 3000}, 4);
  m.bbox({SHORE_W, -9, -3000}, {SHORE_E, -.05f, -1420}, 4);
  // north of 60th Street the blocks go on either side of the park
  for (int e = 0; e < 2; e++) m.bbox({e ? 792.f : SHORE_W, -9, -1420}, {e ? SHORE_E : 264.f, -.05f, -1098}, 4);
  static const unsigned hue[] = {0x8a6a58, 0xa09684, 0x7a4a3c, 0xb8a888, 0x94816c, 0x9a5f48};
  for (int i = 0; i + 1 < AV_N; i++)
    for (int k = 0; k < 6; k++) {
      const float x0 = avX(i) + 13, x1 = avX(i + 1) - 13, z1 = -1106.f - k * 76;
      if (x1 > 120 && x0 < 930 && (k < 5 || (x0 > 264 && x1 < 792))) continue;
      m.st = S(0xa8a094, M_SIDEWALK, .95f);
      m.bbox({x0 - 5, -.2f, z1 - 65}, {x1 + 5, .2f, z1 + 5}, 4);
      for (int row = 0; row < 2; row++)
        for (float x = x0; x < x1 - 1;) {
          float w = r.r(15, 38), h = r.r(15, 36) + (r.chance(.16f) ? r.r(16, 60) : 0), za = z1 - row * 32 - 28;
          if (x1 - x - w < 12) w = x1 - x;
          m.st = S(rgb(hue[r.i(6)]) * r.r(.8f, 1.12f), M_FACADE, .9f, 0, r.i(8) / 8.f);
          m.bbox({x, 0, za}, {x + w - .3f, h, za + 28}, 4);
          x += w;
        }
    }
}
