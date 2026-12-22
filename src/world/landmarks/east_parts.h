// GRIDLOCK '02 - the East Side: massing, arches, columns, sculpture
#pragma once
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "map/jersey.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/kit.h"

// ---- the East Side landmarks and Central Park -------------------------------
// Every landmark is one function that draws both versions. `nr` (near) adds relief, street-level detail, props and solids; outline, heights and colours are
// shared, so the swap is hard to see.
struct Kit::East {
  Kit &k;
  const bool nr;
  MB m;
  East(Kit &kit, bool near_) : k(kit), nr(near_), m(&kit.mesh) {}
  inline static vec4 tHall, tMarq, tBill, tRelief, tClock, tTerm, tTrans, tRose, tDoor, tLancet, tMuseum, tBan[3], tDeco, tFrieze, tCiti, tHotel, tConcert,
      tPost[3], tZoo, tRink, tBoat, tMosaic, tFlags[12], tClosed, tEntry, tLobby, tSussex, tMerid, tLyra, tLow, tMarket, tAwn, tVaria, tStudio, tTile,
      tPlaque;
  const float C = CURB;
  std::vector<vec4> keep;  // keep: x0 x1 z0 z1 of places where street() must not plant lamps or trees

  // ---- finishes ----
  static Finish lime(float k = 1) { return S(rgb(0xc6bba2) * k, M_STONE, .8f, 0, .8f); }
  static Finish granite(unsigned c = 0x8d8a86) { return S(c, M_STONE, .55f, 0, .9f); }
  static Finish gold() { return S(0xe6b04a, M_METAL, .30f, .02f, .85f); }
  static Finish bronze() { return S(0x5a4630, M_METAL, .42f, 0, .6f); }
  static Finish steel() { return S(0xd4d8de, M_METAL, .22f, 0, .95f); }
  static Finish iron() { return S(0x23282a, M_METAL, .5f, 0, .25f); }
  static Finish verdigris(float k = 1) { return S(rgb(0x6fa08c) * k, M_ROOF, .8f); }
  static Finish roofing() { return S(0x5e5850, M_ROOF, .95f); }
  static Finish dark() { return S(0x14171a, M_PLAIN, .35f); }
  static Finish lit(unsigned c, float e = .4f) { return S(c, M_GLOW, .5f, e); }
  static Finish face(unsigned c, int style) {
    return S(c, M_FACADE, .85f, 0, style / 8.f);
  }  // see M_FACADE: 0 tenement 1 pre-war 2 post-war 3 ribbed 4 concrete grid 5 glass and panel 6 loft 7 dark brick
  static Finish curtain(unsigned c, int tint) { return S(c, M_CURTAIN, .12f, 0, tint / 8.f); }  // 0 blue-green 1 bronze 2 silver 3 black 4 green 5 clear blue

  // ---- outlines, wound so that walking along an edge keeps the outside on the right hand of someone facing the wall ----
  static Poly rc(float x0, float x1, float z0, float z1) { return {{x0, z1}, {x1, z1}, {x1, z0}, {x0, z0}}; }
  static Poly cham(float x0, float x1, float z0, float z1, float c) {
    return {{x0 + c, z1}, {x1 - c, z1}, {x1, z1 - c}, {x1, z0 + c}, {x1 - c, z0}, {x0 + c, z0}, {x0, z0 + c}, {x0, z1 - c}};
  }
  static Poly ngon(float x, float z, float r, int n, float ph = 0);
  MB fr(vec2 a, vec2 b, float y) {
    vec2 d = norm(b - a);
    return k.facade({a.x, y, a.y}, {d.x, 0, d.y}, {-d.y, 0, d.x});
  }  // wall space along a..b: x along, y up, z out

  // ---- massing ----
  void solidP(const Poly &p, float y0, float y1, int surf = SF_CONCRETE);
  void box(vec3 lo, vec3 hi, Finish f, int surf = -1, bool thin = false, int skip = 0);
  void wall(vec2 a, vec2 b, float y0, float y1, Finish f, int seed = 0, float v0 = -1);
  void walls(const Poly &p, float y0, float y1, Finish f, int seed = 0, float v0 = -1) {
    for (size_t i = 0; i < p.size(); i++) wall(p[i], p[(i + 1) % p.size()], y0, y1, f, seed + (int)i, v0);
  }
  void lid(const Poly &p, float y, Finish f) { k.padPoly(p, y, f, Finish(), 0); }
  void prism(const Poly &p, float y0, float y1, Finish f, int seed = 0, float v0 = -1, bool solid = true);
  void course(const Poly &p, float y, float h, float d, Finish f);
  void cornice(const Poly &p, float y, float h, float d, Finish f, bool dentils = true);
  void parapet(const Poly &p, float y, float h, Finish f, float t = .35f);
  void ribs(vec2 a, vec2 b, float y0, float y1, float step, float w, float d, Finish f, bool ends = true);
  void ribs(const Poly &p, float y0, float y1, float step, float w, float d, Finish f) {
    for (size_t i = 0; i < p.size(); i++) ribs(p[i], p[(i + 1) % p.size()], y0, y1, step, w, d, f);
  }
  // A stepped tower: each tier stands on the one below. Near ones get piers, belt courses and parapets.
  struct Tier {
    Poly p;
    float y1;
  };
  void tower(const std::vector<Tier> &t, float y0, Finish f, Finish trim, int seed, float ribStep = 0, float ribW = .7f, float ribD = .35f, float v0 = -1);
  void plant(float x0, float x1, float z0, float z1, float y, int seed);

  // ---- arches ----
  static vec2 arcAt(float s, float hw, float rise,
                      bool pointed);
  struct Arch {
    float cx, hw, sill, spring, rise;
    bool pointed = false;
  };
  void arched(MB &w, float x0, float x1, float y0, float y1, Arch a, float t, Finish f, Finish in);
  void pane(MB &w, Arch a, float z, Finish f, const vec4 *uv = nullptr, float u0 = 0);
  void archTrim(MB &w, Arch a, float b, float d, Finish f, bool jambs = true);

  // ---- classical parts ----
  void column(vec3 p, float h, float r, Finish f, bool fluted = false);
  void balustrade(vec3 a, vec3 b, float h, Finish f, bool solid = true, const char *name = nullptr);
  void stairs(vec3 foot, float yaw, float w, int n, float rise, float run, Finish f, int hub = 0, int rl = 0);
  void hubba(vec3 foot, float yaw, float L, float y0, float y1, float hw, Finish f);
  void slope(vec3 foot, float yaw, float L, float w, float h, Finish f, int surf = SF_CONCRETE, bool sides = true);
  void ledge(vec3 lo, vec3 hi, const char *name, unsigned c = 0x6a6560);
  void bed(vec3 lo, vec3 hi, const char *name, int seed, float flower = .35f, float hedge = .35f, unsigned c = 0xa89f8e);
  // ---- street level of a tower ----
  void lobby(vec2 a, vec2 b, float y, float h, Finish frame, int seed = 0, bool canopy = true);
  void shopRow(vec2 a, vec2 b, float y, float h, unsigned trim, int seed, int open = 0);

  // ---- sculpture ----
  // A stone or metal person: joints in metres for a 1.8 m figure. up-raised arms, a seat or a stride are all just joints.
  struct Pose {
    vec3 hip, chest, head, lh, le, rh, re, lk, lf, rk, rf;
  };  // hips, chest, head; left and right hand, elbow, knee, foot (left is -z)
  void figure(vec3 at, float yaw, float s, Finish f, const Pose &o, bool robe = false);
  static Pose standing() {
    return {{0, .95f, 0},         {.02f, 1.35f, 0},    {.05f, 1.68f, 0}, {.10f, .92f, -.36f}, {-.02f, 1.12f, -.34f}, {.10f, .92f, .36f},
            {-.02f, 1.12f, .34f}, {.05f, .50f, -.12f}, {0, .05f, -.13f}, {.10f, .50f, .14f},  {.02f, .05f, .17f}};
  }
  static Pose seated() {
    return {{0, .50f, 0},       {.02f, .92f, 0},     {.06f, 1.26f, 0},    {.40f, .62f, -.26f}, {.08f, .70f, -.36f}, {.40f, .62f, .26f},
            {.08f, .70f, .36f}, {.48f, .52f, -.16f}, {.50f, .05f, -.18f}, {.48f, .52f, .16f},  {.62f, .05f, .2f}};
  }
  void horse(vec3 at, float yaw, float s, Finish f);
  void flag(vec3 p, float h, vec4 uv, float yaw, float w = 1.9f);
  void lantern(vec3 p, float h = 3.7f);
  void pool(vec3 lo, vec3 hi, const char *name, unsigned c = 0x6a6560, float rim = .45f);
  void jet(vec3 p) {
    if (nr) k.emit.push_back({4, p});
  }  // fountain plume
  void cyl(vec3 a, float h, float r0, float r1, int seg, Finish f, int surf = -1, bool caps = true);
  void hip(float x0, float x1, float z0, float z1, float y0, float y1, float in, Finish f, float inz = -1);
  void cone(const Poly &p, float y0, vec3 top, Finish f);

  // ---- ground ----
  void street(const Block &b, bool trees = true);
  void paving(float x0, float x1, float z0, float z1, float y, Finish f) {
    m.st = f;
    m.quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0});
  }
  void wheelRamp(vec3 p, float yaw, float L, float w, float h);
  void plain(float x0, float x1, float z0, float z1, float h, unsigned col, int style, unsigned trim, int seed, int shopSides, float setAt = 0,
               float setBy = 0);

  // ---- printed art: signs, reliefs, clocks, stained glass, flags. Two atlas pages ----
  static void paint();
  // ---- shared bits of plaza furniture ----
  void hoop(vec3 c, vec3 u, vec3 v, float R, float r, int seg = 28);
  void umbrella(vec3 p, unsigned c, float r = 1.3f);
  void railings(vec3 a, vec3 b, float h, Finish f, bool solid = true);

  // ---- Meridian Center: three blocks of limestone slabs round a sunken rink ----
  void rock(const Block &b);
  void rink();
  void shrub(vec3 p, float h, unsigned c, int seed, int n = 90);
  void leaves(vec3 c, vec3 h, int n, float s0, unsigned col, Rng &r);
  void musicHall();
  void bench_(float x, float z, float yaw);
  void studios();
  // ---- the cathedral: twin spires on Fifth, nave, transept, lady chapel ----
  Finish marble(float q = 1) const { return S(rgb(0xc4bfb2) * q, M_STONE, .8f, 0, .35f); }
  void pinnacle(vec3 p, float w, float h, float tip);
  void gothicWindow(MB &w, float cx, float y0, float hw, float spring, float rise);
  void gable(MB &w, float x0, float x1, float y0, float h, float z, Finish f, bool cope = true);
  void patrick(const Block &b);

  // ---- the museum: white marble and glass on 53rd, a sculpture garden behind, a sliver of a tower ----
  void moma(const Block &b);
  void stabile(vec3 p, float h, unsigned c);
  // ---- Grand Terminal, the raised drive round it, and the slab tower at its back ----
  static constexpr float DK = 6.4f;  // height of the raised roadway
  void rampLeg(float x0, float x1, float z0, float z1, float ya, float yb, bool wallW, bool wallE);
  void deckBox(float x0, float x1, float z0, float z1, bool beams = false);
  void terminal(const Block &b);
  void overpass(float z0, float z1);
  void stub();
  void slabTower(Finish st, Finish dk);

  // ---- the gatehouse: an ornate tower sitting astride Park Avenue, traffic running through its base ----
  void gate(const Block &b);
  // ---- the steel-crowned tower, 319 m to the tip of its needle ----
  void crown(const Block &b);

  // ---- the silver tower on stilts with its sloping top, a court cut into its corner, the angular church, the market hall ----
  void slant(const Block &b);

  // ---- two slabs across Park Avenue: green glass over an open courtyard, and bronze behind a fountain plaza ----
  void lever(const Block &b);

  // ---- the chateau hotel on its fountain square ----
  void hotel(const Block &b);
  void carriage(vec3 p, float yaw, int seed);

  // ---- the concert hall, the needle beside it, the tea room and the black wedge ----
  void hall(const Block &b);

  // ---- the circle: a column in the middle of the traffic, a curved white museum piece, the big hotel sign over the park ----
  void circle(const Block &b);
  // ======== Central Park =================================================
  // The plan. Every path is a smoothed centre line with a width. A one-metre map made from them tells the ground what it is paved with and the trees where
  // not to stand.
  static vec2 mid(vec2 a, vec2 b, float t) { return a + (b - a) * t; }
  struct Way {
    float w;
    bool road;
    std::vector<vec2> p;
  };
  static std::vector<Way> plan();
  static const std::vector<Way> &ways() {
    static const std::vector<Way> w = plan();
    return w;
  }
  enum { PATH = 1, ROAD = 2, KEEP = 4 };  // KEEP: no trees
  struct Raster {
    static constexpr int NX = 508, NZ = 500;
    std::vector<uint8_t> c;
    Raster();
    int at(float x, float z) const {
      int i = (int)floorf(x - PARK_X0), j = (int)floorf(z - PARK_Z0);
      return i < 0 || j < 0 || i >= NX || j >= NZ ? 0 : c[j * NX + i];
    }
  };
  static const Raster &raster() {
    static const Raster r;
    return r;
  }
  static float lawn(float x, float z);
  static const std::vector<vec4> &rocks();

  vec4 cell{0, 0, 0, 0};  // the park tile being built: x0 x1 z0 z1
  bool in(float x, float z) const { return x >= cell.x && x < cell.y && z >= cell.z && z < cell.w; }
  static float gy(float x, float z) { return inPark(x, z) ? terrainY(x, z) : CURB; }
  static vec3 on(float x, float z, float h = 0) { return {x, gy(x, z) + h, z}; }

  void ground();
  float dist2(vec2 c) const { return in(c.x, c.y) ? 0.f : 2.f; }
  void strips();
  static bool built(float x, float z);

  // ---- trees ----
  void bigTree(float x, float z, float h, unsigned leaf, int seed, int kind);
  void litter(float x, float z, float s, unsigned c, Rng &r);
  static unsigned autumn(Rng &r, float x, float z);
  void woods();

  // ---- schist ----
  void outcrop(vec4 q, int seed);
  void launchRock();

  // ---- the pond: stone arch bridge between two rocky points, jetty, boats, birds ----
  void bridge();
  void rowboat(vec3 p, float yaw, unsigned c);
  void bird(vec3 p, float yaw, bool swan, unsigned c = 0xf4f2ea);
  void shore();

  // ---- the Saucer: an old skating rink poured into a bowl ----
  void saucer();

  // ---- the mall's end: a stone terrace, two flights of steps, the angel's fountain below ----
  void terrace();

  // ---- the small landmarks ----
  void carousel();
  void bandshell();
  void obelisk();
  void folly();
  void zoo();
  void plaza(vec3 c, float R, vec3 foot, float yaw);
  void corners();
  void ballfield();

  // ---- the edge: roads, sidewalk, boundary wall, and what faces the park across the avenues ----
  void border();
  static bool wallAt(bool ew, float x, float z);
  void north(float x0, float x1);

  void park(vec4 c);
  static int surface(float x, float z) {
    int f = raster().at(x, z);
    return f & ROAD ? SF_ASPHALT : f & PATH ? SF_CONCRETE : SF_GRASS;
  }
  bool block(const Block &b);
};
