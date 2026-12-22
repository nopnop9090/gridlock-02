// GRIDLOCK '02 - what surrounds the old street, and where the map ends

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"

// ---- the block party's own block: what surrounds the old street, and how it looks from far away ----
// Buildings of 33_block as lots, so that the far version has the same outlines and colours.
std::vector<Kit::Lot> Kit::skateOld(int n) {
  std::vector<Lot> o;
  int k = 0;
  auto add = [&](float x0, float x1, float z0, float z1, unsigned wall, unsigned trim, int floors, int style, bool north) {
    if (north != (n == 47)) return;
    Lot l;
    l.p = {{x0, z1}, {x1, z1}, {x1, z0}, {x0, z0}};
    l.face = {(uint8_t)(z1 < 60 && z1 > 50  ? FC_REAR
                        : z0 > 0 && z1 < 46 ? FC_PARTY
                                            : FC_STREET),
              FC_PARTY, (uint8_t)(z0 > 0 ? FC_STREET : FC_REAR), FC_PARTY};
    l.use = US_RETAIL;
    l.floors = floors;
    l.seed = 7 + k++;
    l.style = style;
    l.G = 4.3f;
    l.F = 3.3f;
    l.H = 4.3f + floors * 3.3f;
    l.wall = wall;
    l.trim = trim;
    l.mat = M_FACADE;
    l.corner = false;
    l.main = false;
    Tier t;
    t.p = l.p;
    t.face = l.face;
    t.y0 = 0;
    t.y1 = l.H;
    l.tier.push_back(t);
    o.push_back(l);
  };
  struct R {
    float w;
    unsigned c, t;
    int f, s;
  };
  float x = -75;
  for (R r : {R{14, 0x8a4632, 0xb8a88c, 4, 0}, R{12, 0x5a3a30, 0xc8bca4, 5, 0}, R{16, 0xb9ae98, 0xd4cab4, 5, 1}, R{15, 0x3f5a58, 0x7a9a94, 4, 6},
              R{13, 0x9c5238, 0xcabfa4, 5, 0}, R{14, 0xc7a27a, 0xe0d2b4, 4, 0}, R{14, 0x74382c, 0xb0a08a, 6, 0}, R{13, 0xcfc8b8, 0xe8e2d2, 4, 6},
              R{14, 0x6a4438, 0x8c7c6a, 4, 6}, R{13, 0x935040, 0xc4b69c, 5, 0}, R{12, 0xa89a84, 0xcabea6, 6, 1}}) {
    add(x, x + r.w, -27.5f, -11.5f, r.c, r.t, r.f, r.s, true);
    x += r.w;
  }
  x = 44;
  for (R r : {R{15, 0x7c4030, 0xb0a08a, 2, 0}, R{14, 0xb09a7c, 0xd0c4a8, 3, 0}, R{15, 0x5c3830, 0x9a8a76, 2, 6}, R{14, 0x94543c, 0xc4b69c, 3, 0},
              R{16, 0x8a8276, 0xb4ac9c, 2, 1}, R{14, 0x6e3a2e, 0xb0a08a, 3, 0}}) {
    add(x - r.w, x, 45, 59, r.c, r.t, r.f, r.s, false);
    x -= r.w;
  }
  add(-60, -44, 11, 45, 0x8a4a36, 0xc4b69c, 3, 0, false);
  add(-75, -60, 11, 45, 0xb4a68c, 0xd8ccb0, 4, 1, false);
  add(60, 75, 11, 45, 0x6a3c30, 0xb8a88c, 3, 0, false);
  add(44, 60, 11, 45, 0x9c8a70, 0xc8bca4, 3, 0, false);
  return o;
}

// The rest of the two blocks: a row on 48th Street, thin fronts on 46th against the backs of the plaza's buildings, and the avenue corners.
std::vector<Kit::Lot> Kit::skateLots(int n) {
  std::vector<Lot> o;
  Rng r(n * 11 + 3);
  Poly all = {{-75, n == 47 ? -64.5f : 11.f}, {75, n == 47 ? -64.5f : 11.f}, {75, n == 47 ? -11.5f : 64.5f}, {-75, n == 47 ? -11.5f : 64.5f}};
  std::vector<Side> yard;
  for (auto &s : sides(all))
    if (!(s.st >= 0 && s.st == 47) && !(n == 47 && s.n.y > .9f) && !(n == 46 && s.n.y < -.9f)) yard.push_back(s);
  auto put = [&](float x0, float x1, float z0, float z1, int use) { o.push_back(makeLot({{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}}, use, yard, r)); };
  auto row = [&](float x0, float x1, float z0, float z1, const char *mix) {
    float x = x0;
    while (x < x1 - .1f) {
      int u = useOf(mix[r.i((int)strlen(mix))]);
      float w = usual(u) * r.r(.9f, 1.15f), e = x + w;
      if (x1 - e < 6) e = x1;
      put(x, e, z0, z1, u);
      x = e;
    }
  };
  if (n == 47) {
    for (float s : {-1.f, 1.f}) {
      float a = s < 0 ? -75.f : 51.f;
      put(a, a + 24, -40.6f, -27.6f, US_TENEMENT);
      put(a, a + 24, -48.6f, -40.6f, US_TENEMENT);
      put(a, a + 24, -64.5f, -48.6f, s < 0 ? US_LOFT : US_TENEMENT);
    }
    row(-51, 51, -64.5f, -47.5f, "TTTTWTL");
  } else {
    row(-44, 44, 59.1f, 64.5f, "T");
    for (float s : {-1.f, 1.f}) {
      float a = s < 0 ? -75.f : 44.f;
      put(a, a + 31, 45.1f, 54, US_TENEMENT);
      put(a, a + 31, 54, 64.5f, US_TENEMENT);
    }
  }
  expose(o);
  return o;
}

std::vector<Kit::Spot> Kit::skateCars() {
  std::vector<Spot> o;
  for (float x : {-60.f, -50.f, -39.f, -32.5f, 27.f, 35.f, 56.f}) o.push_back({{x, 0, -4.85f}, PI, x == -50 || x == 35 ? 2 : 0});
  for (float x : {-64.f, -54.f, 49.f, 57.f, 64.f}) o.push_back({{x, 0, 4.85f}, 0, x == -64 ? 2 : 0});
  return o;
}  // both kerbs of the closed street

// Shops and windows for the walls of the old corner buildings that now stand on an avenue.
void Kit::dress(vec3 o, vec3 r, float w, float H, unsigned wall, unsigned trim, int style, int seed) {
  Lot l;
  l.wall = wall;
  l.trim = trim;
  l.style = style;
  l.mat = M_FACADE;
  l.G = 4.3f;
  l.F = 3.3f;
  l.H = H;
  l.seed = seed;
  l.floors = (int)((H - 4.3f) / 3.3f);
  l.use = US_TENEMENT;
  l.corner = false;
  l.main = true;
  vec3 n = cross(r, vec3{0, 1, 0});
  vec3 a = o + n * .04f, b = a + r * w;
  l.p = {{a.x, a.z}, {b.x, b.z}, {b.x - n.x * 4, b.z - n.z * 4}, {a.x - n.x * 4, a.z - n.z * 4}};
  l.face = {FC_AVENUE, FC_PARTY, FC_PARTY, FC_PARTY};
  MB m = facade(a, r, n);
  if (farView) {
    m.st = wallOf(l);
    flatWall(m, 0, w, 0, l.G);
  }
  auto mods = modules(l, 0, seed);
  for (size_t k = 0; k < mods.size(); k++) module(m, l, mods[k], seed * 31 + (int)k, WALK_AV);
  windows(m, l, w * 1.5f, 0, w, l.G, H);
  if (farView) return;
  m.st = S(trim, M_STONE, .7f, 0, 1);
  m.bbox({0, l.G - .08f, 0}, {w, l.G + .16f, .2f}, 16);
  if (w > 12) escapeLite(m, w * .5f - 2, 4, l.G, l.floors, l.F, seed);
}

void Kit::skateEdges(int n) {
  const vec3 W_{0, 0, 1}, E_{0, 0, -1};
  if (n == 47) {
    dress({-75, CURB, -27.5f}, W_, 16, 17.5f, 0x8a4632, 0xb8a88c, 0, 3);
    dress({75, CURB, -11.5f}, E_, 16, 24.1f, 0xa89a84, 0xcabea6, 1, 5);
  } else {
    dress({-75, CURB, 11}, W_, 34, 17.5f, 0xb4a68c, 0xd8ccb0, 1, 8);
    dress({75, CURB, 45}, E_, 34, 14.2f, 0x6a3c30, 0xb8a88c, 0, 12);
  }
  MB m = mb();
  m.st = S(0xd8d6cc, M_PAINT, .7f);
  if (n == 46)
    for (float s : {-1.f, 1.f})
      for (int i = 0; i < 10; i++) {
        float z = lerp(-5.4f, 5.4f, (i + .5f) / 10), y = farView ? .045f : .012f;
        m.quad({s * 77.6f - 1.4f, y, z + .28f}, {s * 77.6f + 1.4f, y, z + .28f}, {s * 77.6f + 1.4f, y, z - .28f}, {s * 77.6f - 1.4f, y, z - .28f});
      }
}

// Keeps the part of everything built so far that lies on this tile's side of 47th Street, without the old blind walls on the avenues.
void Kit::keepHalf(bool north) {
  for (Mesh *q : {&mesh, &glass}) {
    std::vector<uint32_t> idx, map(q->v.size(), ~0u);
    std::vector<Vtx> v;
    for (size_t i = 0; i + 2 < q->i.size(); i += 3) {
      float z = (q->v[q->i[i]].p.z + q->v[q->i[i + 1]].p.z + q->v[q->i[i + 2]].p.z) / 3;
      if ((z < 0) != north || (fabsf(q->v[q->i[i]].p.x) > 74.7f && fabsf(q->v[q->i[i]].p.x) < 75.35f &&
                               fabsf(q->v[q->i[i]].p.x - q->v[q->i[i + 1]].p.x) + fabsf(q->v[q->i[i]].p.x - q->v[q->i[i + 2]].p.x) < .01f &&
                               q->v[q->i[i]].p.y > .1f && fabsf(z) > 9))
        continue;
      for (int k = 0; k < 3; k++) {
        uint32_t a = q->i[i + k];
        if (map[a] == ~0u) {
          map[a] = (uint32_t)v.size();
          v.push_back(q->v[a]);
        }
        idx.push_back(map[a]);
      }
    }
    q->v = std::move(v);
    q->i = std::move(idx);
  }
  auto drop = [&](auto &v, auto z) { v.erase(std::remove_if(v.begin(), v.end(), [&](const auto &e) { return (z(e) < 0) != north; }), v.end()); };
  drop(sol, [](const Solid &s) { return s.cz; });
  drop(rails, [](const Rail &r) { return (r.p[0].z + r.p.back().z) * .5f; });
  drop(emit, [](const Emitter &e) { return e.p.z; });
  drop(props, [](const Prop &p) { return p.p.z; });
}

void Kit::skateNear(const Block &b) {
  ground_();
  plaza();
  park();
  street();
  city();
  keepHalf(b.n == 47);
  roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
  skateEdges(b.n);
  for (auto &l : skateLots(b.n)) raise(l, b.id);
  sidewalkLife(b, skateLots(b.n));
}

void Kit::skateFar(const Block &b) {
  roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
  for (auto &p : b.pad) pavement(p, {}, 0, false);
  skateEdges(b.n);
  for (auto &l : skateLots(b.n)) raise(l, b.id);
  for (auto &l : skateOld(b.n)) {
    raise(l, b.id);
  }
  if (b.n == 47) return;
  MB m = mb();
  const float y = CURB + .03f;
  m.st = S(0x8a8078, M_PAVER, .85f);
  m.quad({-44, y, 45}, {0, y, 45}, {0, y, 11}, {-44, y, 11});
  m.st = S(0x3a3a3c, M_ASPHALT);
  m.quad({0, y, 45}, {44, y, 45}, {44, y, 11}, {0, y, 11});
  m.st = S(0x7d7a74, M_PAVER, .85f);
  m.bbox({-44, CURB, 31}, {-6, 1.4f, 45}, 4);
  m.st = S(0x8a3f2c, M_BRICK, .9f);
  m.quad({-27, CURB, 27.4f}, {-10, CURB, 27.4f}, {-10, 1.42f, 31}, {-27, 1.42f, 31});
  m.st = S(0xb08a5a, M_PLY, .5f);
  m.bbox({15.4f, CURB, 22.4f}, {28.4f, 1, 27.6f}, 4);
  m.st = S(0x9d978e, M_STONE, .8f, 0, .6f);
  m.cyl({fountain.x, CURB, fountain.z}, {fountain.x, CURB + .46f, fountain.z}, fountainR, fountainR, 14);
  m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
  m.cyl({fountain.x, CURB + .46f, fountain.z}, {fountain.x, CURB + .47f, fountain.z}, fountainR - .4f, fountainR - .4f, 14);
  static const unsigned lf[] = {0xd99a1e, 0xc8761c, 0xb7a52a, 0xa8451c};
  int k = 0;
  for (vec2 t : {vec2{-41.6f, 12.8f}, vec2{-38, 12.8f}, vec2{-7.8f, 12.8f}, vec2{-4.4f, 12.8f}, vec2{-42, 42.8f}, vec2{-33, 43}, vec2{-24, 42.8f},
                 vec2{-16, 43}, vec2{-9, 42.6f}, vec2{12, 41.5f}, vec2{18, 41.8f}, vec2{37, 41.8f}})
    farTree({t.x, t.y > 40 && t.x < 0 ? 1.4f : CURB, t.y}, lf[k++ % 4]);
}

void Kit::protoProp(int k) {  // prototypes stand on y = 0 and face +x
  const float y0 = CURB;
  bool shift = true;
  switch (k) {  // the old block's fixtures were drawn standing on its sidewalk
    case PR_LAMP:
      lamp(0, 0, 0);
      break;
    case PR_HYDRANT:
      hydrant(0, 0, 0);
      break;
    case PR_MAILBOX:
      mailbox(0, 0, 0);
      break;
    case PR_NEWSBOX:
      newsbox(0, 0, 0, 1);
      break;
    case PR_NEWS2:
    case PR_NEWS3:
    case PR_NEWS4:
      newsbox(0, 0, 0, k == PR_NEWS2 ? 0 : k - PR_NEWS2 + 1);
      break;
    case PR_TRASH:
      trash(0, 0);
      break;
    case PR_PHONE:
      payphone(0, 0, 0);
      break;
    case PR_METER:
      meter(0, 0, 0);
      break;
    case PR_SHELTER:
      busShelter(0, 0, 0);
      break;
    case PR_BIKERACK:
      bikeRack(0, 0, 0, 2);
      break;
    case PR_HOTDOG:
      hotdog(0, 0, 0);
      break;
    case PR_AFRAME:
      aFrame(0, 0, 0, tPosters[5]);
      break;
    default:
      shift = false;
      break;
  }
  if (shift) {
    for (auto &v : mesh.v) v.p.y -= y0;
    for (auto &v : glass.v) v.p.y -= y0;
    for (auto &s : sol) {
      s.y0 -= y0;
      s.ya -= y0;
      s.yb -= y0;
    }
    for (auto &r : rails)
      for (auto &p : r.p) p.y -= y0;
    for (auto &e : emit) e.p.y -= y0;
    return;
  }
  switch (k) {
    case PR_SIGNAL:
      mastArm(false);
      break;
    case PR_SIGNAL_B:
      mastArm(true);
      break;
    case PR_SIGPOLE:
      shortSignal();
      break;
    case PR_CONE:
      cone(0, 0);
      solid(SOL_CYL, {0, 0, 0}, {.13f, 0, .13f}, 0, 0, .62f, .62f, SF_WOOD, true);
      break;
    case PR_SAWHORSE:
      sawhorse(0, 0, 0);
      break;
    case PR_BENCH:
      bench(0, 0, 0);
      break;
    case PR_TREE_A:
      tree(0, 0, 7.5f, 0xb7a52a, 31, true, 430);
      break;
    case PR_TREE_B:
      tree(0, 0, 7, 0xd99a1e, 32, true, 430);
      break;
    case PR_TREE_C:
      tree(0, 0, 8.2f, 0xc8761c, 33, true, 430);
      break;
    case PR_DUMPSTER:
      dumpster(0, 0, 0, 0x24553a, 1);
      break;
    case PR_JERSEY:
      jersey(0, 0, 0, 4, 0xb8b2a6, 0);
      break;
    case PR_GARBAGE:
      garbage(0, 0, 8, 4);
      break;
    case PR_SIGNPOST:
      signPost();
      break;
    case PR_SHED:
      shedBay();
      break;
    case PR_NEWSSTAND:
      newsstand();
      break;
    case PR_CART:
      foodCart();
      break;
    case PR_PLANTER:
      roundPlanter();
      break;
    case PR_TOLLARM:
      tollArm();
      break;
    default:
      break;
  }
}

void Kit::farTree(vec3 p, unsigned leaf) {
  MB m = mb();
  m.st = S(0x4a3a2c, M_WOOD, .9f, 0, 1);
  m.cyl(p, p + vec3{0, 4.6f, 0}, .13f, .08f, 3, false);
  m.crown(p + vec3{0, 5.4f, 0}, {1.75f, 2.0f, 1.75f}, rgb(leaf), p.x + p.z);
}

// Posts, props and people magnets along the kerbs of a block; from afar only the trees.
void Kit::sidewalkLife(const Block &b, const std::vector<Lot> &lots) {
  Street st = furnish(b, lots);
  static const unsigned lf[] = {0xb7a52a, 0xd99a1e, 0xc8761c};
  if (farView) {
    for (auto &i : st.item)
      if (i.kind >= PR_TREE_A && i.kind <= PR_TREE_C) farTree(i.p, lf[i.kind - PR_TREE_A]);
    return;
  }
  if (b.special == BK_CITY) {
    size_t k = 0;
    for (auto &p : b.pad) {
      pavement(p, st.cut, k, true);
      k += sides(p).size();
    }
  }
  for (auto &i : st.item) {
    if (i.kind < PR_COUNT)
      prop(i.kind, i.p, i.yaw);
    else if (i.kind == IT_SUBWAY)
      station(i.p, i.yaw);
    else if (i.kind == IT_VENT)
      vent(i.p, i.yaw);
    else if (i.kind == IT_STEAM)
      steamStack(i.p.x, i.p.z);
  }
  posts(b);
}

void Kit::posts(const Block &b) {
  for (auto &c : corners(b)) {
    if (b.special == BK_BRYANT && (c.p.z < stZ(b.n + 1) || c.p.z > stZ(b.n))) continue; /* its other half does that corner */
    if (c.kind >= 1 && c.kind <= 3)
      prop(c.kind == 1 ? PR_SIGNAL : c.kind == 2 ? PR_SIGNAL_B : PR_SIGPOLE, c.p, c.yaw);
    else if (c.kind == 4)
      cornerLamp(c);
  }
}

void Kit::openGround(const Lot &l, int salt) {
  if (l.use == US_PARKING)
    parkingLot(l, salt);
  else if (l.use == US_POCKET)
    pocket(l);
  else if (l.use == US_SITE)
    site(l);
}

void Kit::cityBlock(const Block &b) {
  roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
  auto lots = plan(b);
  if (farView)
    for (auto &p : b.pad) pavement(p, {}, 0, false);
  sidewalkLife(b, lots);
  for (auto &l : lots) {
    if (l.tier.empty())
      openGround(l, b.id);
    else
      raise(l, b.id);
  }
  if (!farView) yards(b, lots);
}

// Courtyards between the rows: board fences, a tree, laundry lines.
void Kit::yards(const Block &b, const std::vector<Lot> &lots) {
  Rng r(b.id + 7);
  for (auto &p : b.pad) {
    Poly in = insetPoly(p, [](vec2 n) { return walkDepth(n) + .5f; });
    if (in.size() >= 3) padPoly(in, CURB + .006f, S(0x7c766c, M_STONE, .95f, 0, .5f), Finish(), 0);
  }
  int hung = 0;
  for (auto &l : lots)
    for (size_t i = 0; i < l.p.size(); i++)
      if (l.face[i] == FC_REAR && (l.use == US_TENEMENT || l.use == US_BROWNSTONE) && r.chance(.8f)) {
        vec2 a = l.p[i], e = l.p[(i + 1) % l.p.size()], d = norm(e - a), n{-d.y, d.x};
        vec2 q = a + n * 6.f;
        bool hit = false;
        for (auto &o : lots)
          if (inside(o.p, q) || inside(o.p, a + n * 3.f)) hit = true;
        if (hit || fabsf(d.x) < .9f) continue;
        MB m = mb();
        m.st = S(0x6a5a46, M_WOOD, .9f);
        vec3 A{a.x, CURB, a.y}, B{q.x, CURB, q.y};
        float yf = atan2f(B.z - A.z, B.x - A.x);
        m.X = mAt((A + B) * .5f, yf);
        m.box({0, .95f, 0}, {len(B - A) * .5f, .95f, .03f}, 4);
        m.X = mat4();
        solid(SOL_BOX, (A + B) * .5f, {len(B - A) * .5f, 0, .05f}, yf, 0, CURB + 1.9f, CURB + 1.9f, SF_WOOD, true);
        if (r.chance(.25f)) {
          vec2 t = (a + e) * .5f + n * 4.f;
          prop(PR_TREE_A + r.i(3), {t.x, CURB, t.y}, r.r(0, 6));
        }
        if (hung < 3 && len(e - a) > 6 && r.chance(.3f)) {
          hung++;
          vec2 f = e - d * .5f, g = f + n * 7.f;
          laundry({f.x, 9, f.y}, {g.x, 9.2f, g.y}, r.i(99));
        }
      }
}

void Kit::blockNear(const Block &b) {
  if (b.special == BK_SKATE) {
    skateNear(b);
    return;
  }
  if (specialNear(b)) {
    posts(b);
    return;
  }
  cityBlock(b);
}

void Kit::blockFar(const Block &b) {
  farView = true;
  if (b.special == BK_SKATE) {
    skateFar(b);
    return;
  }
  if (specialFar(b)) return;
  cityBlock(b);
}

// ---- where the map ends: one more row of blocks beyond 33rd and 60th Street, then the skyline ----
Block Kit::beyond(bool north, int i) {
  Block b;
  b.id = 900 + (north ? 40 : 0) + i;
  b.i = i;
  b.n = north ? ST_HI : ST_LO - 1;
  b.special = BK_CITY;
  b.x0 = avX(i) + avHW(i);
  b.x1 = avX(i + 1) - avHW(i + 1);
  b.z0 = stZ(b.n + 1) + 6;
  b.z1 = stZ(b.n) - 6;
  b.pad = {{{b.x0, b.z0}, {b.x1, b.z0}, {b.x1, b.z1}, {b.x0, b.z1}}};
  return b;
}

// Between the last avenue and the water at both ends of the map: a strip of park with a path and a railing on the quay.
void Kit::riverEnd(bool west, float x0, float x1, float z0, float z1) {
  const float a = west ? x0 : avX(A1) + 8, b = west ? avX(A12) - 13 : x1, q = west ? x0 : x1, s = west ? 1.f : -1.f;
  MB m = mb();
  Rng r((int)(x0 + z0));
  padPoly({{a, z0}, {b, z0}, {b, z1}, {a, z1}}, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
  if (!farView) solidBox({a, -.5f, z0}, {b, CURB, z1}, SF_CONCRETE);
  lawn(std::min(q + s * 5, west ? b - 3.4f : a + 3.4f), std::max(q + s * 5, west ? b - 3.4f : a + 3.4f), z0, z1, CURB + .02f);
  m.st = S(0x7c766a, M_STONE, .95f, 0, .6f);
  if (west)
    m.quad({q, RIVERBED, z0}, {q, RIVERBED, z1}, {q, CURB, z1}, {q, CURB, z0});
  else
    m.quad({q, RIVERBED, z1}, {q, RIVERBED, z0}, {q, CURB, z0}, {q, CURB, z1});
  for (float z = z0 + 6; z < z1 - 4; z += 9)
    grove(r.r(std::min(q + s * 8, west ? b - 6 : a + 6), std::max(q + s * 8, west ? b - 6 : a + 6)), CURB, z + r.r(-2, 2), r.r(7, 11), fall(r),
          (int)(z + x0) & 1023, !farView);
  const float x = q + s * .4f;
  m.st = S(0x3c4a4a, M_METAL, .5f, 0, .3f);
  for (float y : {.4f, .72f, 1.03f}) strut(m, {x, CURB + y, z0}, {x, CURB + y, z1}, .08f, .06f);
  if (farView) return;
  for (float z = z0; z < z1; z += 2.5f) m.box({x, CURB + .5f, z}, {.04f, .5f, .04f}, 12);
  solidBox({x - .05f, 0, z0}, {x + .05f, CURB + 1.06f, z1}, SF_METAL, true);
  for (float z = z0 + 12; z < z1 - 24; z += 26) {
    prop(PR_LAMP, {q + s * 4.4f, CURB, z}, west ? PI : 0);
    prop(PR_BENCH, {q + s * 1.7f, CURB, z + 8}, west ? -PI / 2 : PI / 2);
  }
}

void Kit::edge(bool north, int i, float x0, float x1, float z0, float z1) {
  roads(x0, x1, z0, z1);
  const float road = north ? stZ(ST_HI) : stZ(ST_LO);
  MB m = mb();
  Block b = beyond(north, i);
  if (i < 0 || i + 1 >= AV_N)
    riverEnd(i < 0, x0, x1, z0, z1);
  else {
    auto lots = plan(b);
    if (farView) pavement(b.pad[0], {}, 0, false);
    sidewalkLife(b, lots);
    for (auto &l : lots) {
      if (l.tier.empty())
        openGround(l, b.id);
      else
        raise(l, b.id);
    }
  }
  Rng r(b.id * 3);
  float zb = north ? z0 : z1 - 22;
  const float sw = (x1 - x0) / roundf((x1 - x0) / 22), bw = sw - 1;
  for (float x = x0; x < x1 - 1; x += sw) {
    float h = 14 + r.r(0, 24) + centre(x, road) * 70;
    m.st = S(rgb(0x8a7c6a) * r.r(.7f, 1.2f), M_FACADE, .9f, 0, r.i(5) / 8.f);
    for (float q : {zb, zb + 22}) {
      MB w = facade({q > zb ? x : x + bw, 0, q}, {q > zb ? 1.f : -1.f, 0, 0}, {0, 0, q > zb ? 1.f : -1.f});
      w.st = m.st;
      float u = r.i(60) * 64.f;
      w.quadUV({0, 0, 0}, {bw, 0, 0}, {bw, h, 0}, {0, h, 0}, {u, 3.4f, u + bw + 1.4f, h + 3.4f});
    }
    m.bbox({x, 0, zb}, {x + bw, h, zb + 22}, 48 | 4 | 8);
    m.st = S(0x5e5850, M_ROOF, .95f);
    m.quad({x, h, zb + 22}, {x + bw, h, zb + 22}, {x + bw, h, zb}, {x, h, zb});
  }
  if (!farView) solidBox({x0, 0, north ? z0 : z1 - 22}, {x1, 60, north ? z0 + 22 : z1}, SF_CONCRETE);
}
