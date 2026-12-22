// GRIDLOCK '02 - the kit everything in the world is built with: collision and simple shapes
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "render/gpu_mesh.h"
#include "render/sky.h"
#include "render/paint.h"
#include "map/layout.h"
#include "map/jersey.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/props.h"

struct Kit {
  Mesh mesh, glass;
  std::vector<Solid> sol;
  std::vector<Rail> rails;
  std::vector<Emitter> emit;
  std::vector<Light> lights;
  std::vector<Prop> props;
  vec3 fountain{-17, 0, 18.5f};
  float fountainR = 3.7f, fountainY = .42f;

  // ---- collision ----
  int solid(SolidType t, vec3 c, vec3 h, float yaw, float y0, float ya, float yb, int surf, bool thin = false);
  int solidBox(vec3 lo, vec3 hi, int surf, bool thin = false) {
    vec3 c = (lo + hi) * .5f;
    return solid(SOL_BOX, c, (hi - lo) * .5f, 0, lo.y, hi.y, hi.y, surf, thin);
  }
  int solidPoly(const Poly &p, float y0, float y1, int surf, bool thin = false);
  Ground ground(float x, float z, float yMax) const;
  Rail &rail(std::vector<vec3> p, int surf, const char *name, bool closed = false);

  void edges();
  void settle();

  // ---- small building blocks ----
  MB mb() { return MB(&mesh); }
  void slab(vec3 lo, vec3 hi, Finish s, int surf, bool thin = false);
  void ledge(vec3 lo, vec3 hi, Finish s, int surf, const char *name, Finish cap, bool capMetal = true);
  void pipeRail(vec3 a, vec3 b, float r, Finish s, const char *name, float postEvery, bool square = false);
  void sign(vec3 a, vec3 r, vec3 u, vec4 uv, float emis = 0, vec3 tint = {1, 1, 1}, bool opaque = false);

  void prop(int kind, vec3 p, float yaw = 0);

  // ---- street furniture (local frame: +x forward, +z right, y up) ----
  // ---- shape helpers ----
  using Fuv = std::function<vec3(float, float)>;
  static void patch(MB &m, int nu, int nv, const Fuv &f, vec4 r = {0, 0, 1, 1});
  static void lathe(MB &m, vec3 c, vec3 d, const std::vector<vec2> &p, int seg);
  static void decal(MB &m, vec3 a, vec3 r, vec3 u, vec4 uv, float emis = 0, vec3 tint = {1, 1, 1}) {
    m.st = S(tint, M_SIGN, .55f, emis);
    m.quadUV(a, a + r, a + r + u, a + u, uv);
  }
  static float tab(const std::vector<vec2> &t, float x);

  inline static vec4 tPolice, tTaxi, tPlate, tMail, tNews[4], tPay, tOneWay, tMetro, tBus, tAds[8], tTags[8], tPosters[12], tMural, tGraf, tGhost[3], tBoard,
      tHot, tWork, tMenu, tCabDoor, tPoliceDoor, tVan, tTruck, tBlade[8], tPole[2], tBanner, tBanner2, tDock, tSteel, tFlag, tDJ, tShuttle, tChalk[2], tCrown,
      tFresh, tMeter, tCD, tHydro;
  static vec3 mix3(unsigned a, unsigned b, float t) { return lerp(rgb(a), rgb(b), t); }
  static unsigned hex(vec3 c) { return (unsigned)(sat(c.x) * 255) << 16 | (unsigned)(sat(c.y) * 255) << 8 | (unsigned)(sat(c.z) * 255); }
  static void banded(Paint &p, const char *s, const char *font, float size, float x, float y, unsigned lo, unsigned hi, float maxW, float rot,
                     int n = 14);
  static void star(Paint &p, unsigned c, float x, float y, float r, int n = 5, float in = .42f, float rot = PI / 2);
  static void weather(Paint &p, int nx, int ny, int seed, float amt);
  struct Sheet;  // world/street/prop_meshes.h
  void pack(void (Kit::*paint)(Sheet &));
  void paintProps() { pack(&Kit::props_); }
  void props_(Sheet &A);

  void lamp(float x, float z, float yaw);
  void hydrant(float x, float z, float yaw);
  void mailbox(float x, float z, float yaw);
  void newsbox(float x, float z, float yaw, int k);
  void trash(float x, float z);
  void payphone(float x, float z, float yaw);
  void bench(float x, float z, float yaw, const char *name = "Park Bench");
  void picnic(float x, float z, float yaw);
  void tree(float x, float z, float h, unsigned leaf, int seed, bool pit = true, int leaves = 620);
  void planter(vec3 lo, vec3 hi, const char *name, int seed);
  void cone(float x, float z);
  void sawhorse(float x, float z, float yaw);
  void jersey(float x, float z, float yaw, float L, unsigned col, int tag);
  void kicker(float x, float z, float yaw, float L, float w, float h, float by = 0);
  void quarter(float x, float z, float yaw, float L, float w, float h, float deck, const char *name,
               float by = CURB);
  void fence(vec3 a, vec3 b, float h);
  void busShelter(float x, float z, float yaw);
  static void cartWheel(MB &m, vec3 h, float q);
  void hotdog(float x, float z, float yaw);
  void dumpster(float x, float z, float yaw, unsigned c, int tag);
  void manhole(float x, float z, bool steam);
  void steamStack(float x, float z);
  void subway(float x0, float x1, float z0, float z1);
  void boombox(vec3 p, float yaw);

  // ---- block-party dressing and kerb clutter ----
  static std::vector<vec3> sag(vec3 a, vec3 b, float drop, int n);
  void wire(const std::vector<vec3> &p, float r, unsigned c = 0x15161a);
  void stringLights(vec3 a, vec3 b, float drop);
  void pennants(vec3 a, vec3 b, float drop, int seed);
  void banner(vec3 a, vec3 r, float h, vec4 uv);
  void sneakers(vec3 p, unsigned c, int seed);
  void meter(float x, float z, float yaw);
  void garbage(float x, float z, int n, int seed, float r0 = .55f);
  void crate(MB &m, vec3 p, float yaw, unsigned c, int fill = 0);
  void bikeRack(float x, float z, float yaw, int bikes);
  // ---- fixtures of the wider city, built at the origin with y = 0 on the sidewalk ----
  void signPost();
  void shedBay();
  void newsstand();
  void foodCart();
  void roundPlanter();
  void vent(vec3 p, float yaw);
  void station(vec3 p, float yaw);
  void djSet(float x, float z, float yaw);
  void popTent(float x, float z, float yaw);
  void roadSign(float x, float z, float yaw);
  void sidewalkSale(float x, float z, float yaw);
  void couch(float x, float z, float yaw);
  void aFrame(float x, float z, float yaw, vec4 uv);
  void fruitStand(float x, float z, float w);
  void gumball(float x, float z, unsigned c);
  void polePennant(float x, float z, float y, float side, int k);
  void laundry(vec3 a, vec3 b, int seed);
  // Flat artwork on the pavement.
  void groundArt(vec3 c, vec3 r, vec3 u, vec4 uv, float y = .006f) {
    sign({c.x - (r.x + u.x) * .5f, c.y + y, c.z - (r.z + u.z) * .5f}, r, u, uv, 0, {.92f, .92f, .92f});
  }

  // ---- vehicles ----  Parked and moving ones share these meshes. Local +x is the nose; origin on the ground.
  struct CarSpec {
    std::vector<vec2> top, wid;
    float y0, wf, wr, r, ra, belt, zb, roof, zr, a0, a1, c0, c1, bulge, crown;
  };  // top/wid: hood-roofline height and half width along x; a/c: windscreen and rear glass x at belt and roof
  static const CarSpec &carSpec(int kind);
  void car(MB &m, int kind, MB *pane = nullptr, unsigned tint = 0);
  static void gapRear(MB &m, float x0, bool sd);
  void truckBody(MB &m);
  void parked(float x, float z, float yaw, int kind, unsigned tint = 0);
  // ---- buildings ----  facade frame: local x = along the wall, y = up, z = out toward the viewer
  struct BStyle {
    unsigned wall, trim;
    Mat mat;
    int floors;
    float bay;
    int kind;
    bool escape;
    bool tower;
  };  // kind 0 tenement, 1 cast iron, 2 limestone, 3 warehouse
  inline static const int WIN_N = 22;
  inline static std::vector<vec4> tShop, tNeon;
  inline static vec4 tGate, tWin[WIN_N];
  static const std::vector<Shop> &shops();
  static int shopArt(int k) { return k == 21 ? 15 : k == 22 ? 21 : k; }
  void paintShops() { pack(&Kit::shops_); }
  void shops_(Sheet &A);
  void paintWindows(Sheet &A);
  MB facade(vec3 o, vec3 r, vec3 n);

  void windowAt(MB &m, float x, float y, float w, float h, int kind, unsigned trim, int bay, float floorY, Rng &r,
                int hash);
  static void acUnit(MB &m, float cx, float y, float zb);
  static void foliage(MB &m, vec3 c, vec3 h, int n, Rng &r, float size, float flower = 0);
  static void vine(MB &m, float x, float y, float w, float h, int n, int seed);
  struct Op {
    float x, w;
    int t;
  };  // opening in a wall: 0 window, 1 bricked up, 2 boarded, 3 glass block
  void band(MB &m, float xa, float xb, float y, float F, float sill, float wh, const std::vector<Op> &ops, unsigned trim, int kind, Rng &r, int hash);
  void gateTags(MB &m, float x, float y, float w, float h, float z, int k);
  static void downpipe(MB &m, float x, float y0, float y1);
  void fireEscape(MB &m, float x, float w, float base, int floors, float fh, int seed = 1);
  static void dish(MB &m, vec3 p, float r, float a);
  void waterTower(vec3 p, float s);
  void bladeSign(MB &m, float x, float y, float w, float h, vec4 uv, unsigned edge);
  static void racks(MB &m, vec3 o, vec3 u, vec3 n, float L, float H, float iw, float step, const unsigned *pal, int np, Rng &r);
  static void shopRoom(MB &m, float a, float b, int si, Rng &r, int open);
  void storefront(MB &m, float x0, float w, int k, float h, unsigned trim, Rng &r, bool gated,
                  int open = 0);
  void stoop(MB &m, vec3 o, float x0, float w, float h, const BStyle &b, Rng &r);
  void building(vec3 o, vec3 r, vec3 n, float w, BStyle b, std::vector<int> shopIdx, int seed, float depth = 16, int skip = 0);
  void partyWall(MB &m, float w, unsigned col, const std::vector<const char *> &rows, int seed);
  void steelDoor(MB &m, float x, float y0);
  void rollGate(MB &m, float x, float y0, float w, float h, vec4 uv, int tag = -1);
  void barWindow(MB &m, float x, float y, float w, float h, int k);
  void meters(MB &m, float x, float y);
  void billboard(vec3 c, float w, float h, float yaw, int ad, float leg = 2.f);
  void scaffold(float x0, float x1, float z0, float z1);
  // ---- the layout ----
  void line(float x0, float z0, float x1, float z1, float w, unsigned c, float y = .004f);
  void put(int kind, float x, float z, float yaw = 0, float y = CURB) { prop(kind, {x, y, z}, yaw); }
  void ground_();
  void plaza();
  void park();
  void streetPad(float x0, float x1, float z0, float z1);
  void puddles();
  void street();
  void city();
  void flanks();
  static void floods(MB &m, float a, float b, float y, int n);
  void backs();
  // ---- city blocks: streets, sidewalks, lots, buildings --------------------
  // blockNear makes everything seen and touched up close; blockFar draws the same plan from more than 150 m away with a few thousand vertices.
  // ---- printed matter for the wider city: shop fascias, marquees, street names, road markings ----
  // trade: d deli, p pizza, r restaurant, b bar, y cafe, g grocer, s souvenirs, v video, e electronics, f fabric and wholesale, c clothes, h shoes, x
  // drugstore, o office services, j jeweller, l laundry, n hair and nails, t tickets, q smart shop, m odds and ends
  struct Fascia {
    char trade;
    const char *name, *sub;
    unsigned bg, fg, trim;
    int font, look;
  };  // look: 0 framed board, 1 raised letters on dark, 2 split colour, 3 stripes, 4 roundel, 5 plain with a rule
  static const std::vector<Fascia> &fascias();
  struct Show {
    const char *house, *title, *line;
    unsigned bg, fg, hot;
    int font;
  };  // theatres and what is on. None of these ever ran
  static const std::vector<Show> &shows();
  struct Inn {
    const char *name;
    unsigned bg, fg;
    int font;
  };
  static const std::vector<Inn> &inns();
  static const char *face(int k) {
    const char *f[] = {F_COND, F_FUTURA, F_IMPACT, F_ROCK, F_BRUSH, F_COPPER};
    return f[k];
  }

  inline static std::vector<vec4> tFascia, tShow, tHouse, tInn, tInnUp, tAvName;
  inline static vec4 tStName[ST_HI + 1], tBwayName, tArrow[3], tBusLane, tRail, tGrate, tPark, tRates, tBank, tGarage, tBoards[6], tFireHouse, tFreight,
      tNoPark, tOneWayL, tNewsTop, tCoffee, tMags, tStation[ST_HI - ST_LO + 1], tShed, tHoist, tAutoBody, tMenuBoard, tNumber[6];
  void paintCity() { pack(&Kit::city_); }
  void city_(Sheet &A);
  static int dealShop(const char *trades, int &hand, int salt);
  // ---- the street: kerbs, paint on the road, corner posts and everything that stands on the sidewalk ----
  bool farView = false;  // building the version seen from more than 150 m away
  void padPoly(const Poly &p, float y, Finish top, Finish side, float drop);

  // The outline of a pad with its corners named, wound so that walking along it keeps the block on the left hand and the road on the right (normal n points at
  // the road).
  struct Side {
    vec2 a, b, d, n;
    float L, walk;
    int av, st;
    bool bway;
  };  // av or st: which avenue or street it faces, -1 if none
  static Poly wound(Poly p) {
    if (polyArea(p) > 0) std::reverse(p.begin(), p.end());
    return p;
  }
  static Poly tidy(const Poly &p);
  static std::vector<Side> sides(const Poly &pad);
  static float walkDepth(vec2 n) { return fabsf(n.x) > .995f ? WALK_AV : fabsf(n.y) > .995f ? WALK_ST : BWAY_WALK; }

  // ---- corner posts and signals ----
  // Every signalled junction gets a mast arm on the far right corner for its avenue and street traffic, and one on the opposite corner when either road is
  // two-way. Otherwise two short poles repeat the signal.
  struct SignalHead {
    vec3 p, n;
    int phase;
    bool walk;
    vec3 post;
  };  // p: middle of the housing (red .3 above it, green .3 below), n: the way it faces, phase: whose light it shows, walk: a WALK sign, for people going the
      // same way as that phase, post: foot of its pole
  struct Corner {
    int node;
    vec2 v, e0, e1;
    vec3 p;
    int sx, sz, kind;
    float yaw;
  };  // v: kerb corner, e0 e1: the ways along its two kerbs. kind: 0 plain, 1 mast arm, 2 mast arm mirrored, 3 short pole, 4 lamp with street names
  static std::vector<Corner> corners(const Block &b);
  static void signalHeads(int node, std::vector<SignalHead> &out);
  static void housing(MB &m, vec3 c, float yaw, bool walk);
  void mastArm(bool mirror);
  void shortSignal();
  void cornerLamp(const Corner &c);
  static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }

  // ---- what stands where along the kerbs. Pure data, so the traffic system can ask for the legal parking spaces of any block ----
  struct Spot {
    vec3 p;
    float yaw;
    int want;
  };  // a parking space: centre of the car on the road, heading. want: 0 anything, 1 a cab stand, 2 trucks loading, 3 a parking lot stall
  struct Item {
    int kind;
    vec3 p;
    float yaw;
  };
  struct Cut {
    float s0, s1;
  };  // stretch of kerb lowered for a crossing or a driveway
  static bool stationAt(int av, int n) {
    return ((av == A8 || av == A7) && (n == 34 || n == 42 || n == 50 || n == 59)) || (av == A8 && n == 50) ||
           (av == A6 && (n == 34 || n == 42 || n == 47 || n == 57)) || (av == ALEX && (n == 33 || n == 42 || n == 51 || n == 59)) || (av == A5 && n == 53);
  }
  // ---- the plan: which building stands on which lot. Pure data from the block number, shared by the near and far versions ----
  enum Use {
    US_TENEMENT,
    US_BROWNSTONE,
    US_LOFT,
    US_PREWAR,
    US_POSTWAR,
    US_HOTEL,
    US_OFFICE,
    US_SLAB,
    US_THEATRE,
    US_GARAGE,
    US_BANK,
    US_RETAIL,
    US_SITE,
    US_PARKING,
    US_POCKET,
    US_SHED,
    US_FIRE
  };
  enum Face { FC_PARTY, FC_REAR, FC_STREET, FC_AVENUE };  // a wall against a neighbour, over the back yards, on a side street, on an avenue or Broadway
  struct Tier {
    Poly p;
    std::vector<uint8_t> face;
    float y0, y1;
  };  // one stack of floors; heights above the sidewalk
  struct Lot {
    Poly p;
    std::vector<uint8_t> face;
    int use, floors, seed, style;
    float G, F, H;
    unsigned wall, trim;
    Mat mat;
    std::vector<Tier> tier;
    bool corner, main;
  };  // G: height of the ground floor, F: of the others, H: roof. style: M_FACADE style or M_CURTAIN tint. main: the avenue is its front

  static float centre(float x, float z) {
    float a = (x - 790) / 430, b = (z + 130) / 620;
    return expf(-a * a - b * b);
  }  // 1 in the middle of the business district, 0 by the rivers
  static int useOf(char c);
  static const char *avenueMix(int a, int n);
  static const char *middleMix(int i, int n);
  static std::vector<uint8_t> faces(const Poly &q, const std::vector<Side> &yard);
  static Lot makeLot(const Poly &raw, int use, const std::vector<Side> &yard, Rng &r);
  static float usual(int use) {
    static const float w[] = {7.6f, 6.4f, 19, 22, 30, 24, 28, 38, 27, 20, 18, 14, 30, 22, 17, 24, 10};
    return w[use];
  }  // usual width of a lot on the street
  static std::vector<Lot> plan(const Block &b);
  static void expose(std::vector<Lot> &out);
  static bool inside(const Poly &p, vec2 q);

  // ---- the ground floor, cut into modules along each street front ----
  enum ModKind { MD_WALL, MD_SHOP, MD_OLD, MD_DOOR, MD_STOOP, MD_LOBBY, MD_APT, MD_HOTEL, MD_DOCK, MD_THEATRE, MD_GARAGE, MD_BANK, MD_GATE, MD_FIRE };
  struct Module {
    int kind;
    float x, w;
    int art;
  };                                                                                    // art: which sign, show, hotel...
  static bool drives(int k) { return k == MD_GARAGE || k == MD_GATE || k == MD_FIRE; }  // needs a lowered kerb
  static const char *tradesAt(vec2 c, bool ave);
  static std::vector<Module> modules(const Lot &l, size_t e, int salt);
  // ---- building it: walls, ground floors, roofs. farView keeps the outline, colours and signs and drops the rest ----
  static vec3 alongOf(const MB &m) { return {m.X.m[0], 0, m.X.m[2]}; }
  void hold(const MB &m, vec3 lo, vec3 hi, int surf, bool thin = true);
  void edgeRail(const MB &m, vec3 a, vec3 b, int surf, const char *name) {
    if (!farView) rail({xform(m.X, a), xform(m.X, b)}, surf, name);
  }
  static void flatWall(MB &m, float x0, float x1, float y0, float y1, float z = 0) {
    if (x1 - x0 > .01f && y1 - y0 > .01f) m.quad({x0, y0, z}, {x1, y0, z}, {x1, y1, z}, {x0, y1, z});
  }
  static Finish wallOf(const Lot &l, float shade = 1) {
    return S(rgb(l.wall) * shade, l.mat == M_CURTAIN || (l.style >= 1 && l.style <= 5) ? M_STONE : M_BRICK, .9f, 0, .5f);
  }
  static void windows(MB &m, const Lot &l, float W, float x0, float x1, float y0, float y1, float z = 0);

  // ---- ground floor modules, each x0..x0+w wide and G high ----
  void shopLite(MB &m, float x0, float w, float G, int k, unsigned trim, int seed);
  void groundWall(MB &m, float x0, float w, const Lot &l, int seed);
  void tenementDoor(MB &m, float x0, float w, const Lot &l, int seed);
  void lobby(MB &m, float x0, float w, const Lot &l, int art);
  void canopyDoor(MB &m, float x0, float w, const Lot &l, int seed, float walk);
  void flagpole(MB &m, float x, float y, int k);
  void hotelDoor(MB &m, float x0, float w, const Lot &l, int k);
  void dock(MB &m, float x0, float w, const Lot &l, int seed);
  void gates(MB &m, float x0, float w, const Lot &l, int seed, bool sign);
  bool bayOpen = false;  // the garage being drawn can be driven into; the others have their shutter down
  static constexpr float BAY_D = 9, BAY_H = 4.4f, BAY_UP = 2.0f;
  void garageDoor(MB &m, float x0, float w, const Lot &l);
  void theatre(MB &m, float x0, float w, const Lot &l, int k);
  void bank(MB &m, float x0, float w, const Lot &l);
  void fireHouse(MB &m, float x0, float w, const Lot &l);

  void module(MB &m, const Lot &l, const Module &q, int seed, float walk);
  // ---- upper floors, roofs and lots without a building ----
  void escapeLite(MB &m, float x, float w, float base, int floors, float F, int seed);
  void waterTankFar(vec3 p, float s);
  void roof(const Lot &l, const Tier &t, bool top);
  static int garageBay(const Lot &q, int salt, float &a, float &b);
  void carveBay(const Poly &p, int e, float a, float b, float top);
  void raise(const Lot &l, int salt);
  void hoarding(vec2 a, vec2 b, float y, float w, int k);

  // ---- open ground: plazas, parking lots, building sites ----
  void granite(vec3 lo, vec3 hi, unsigned c, const char *name) {
    ledge(lo, hi, S(c, M_STONE, .35f, 0, 1), SF_CONCRETE, name, S(rgb(c) * 1.12f, M_STONE, .25f, 0, 1), false);
  }
  void plazaFurniture(const Lot &l, const Tier &t);
  void pocket(const Lot &l);
  void parkingLot(const Lot &l, int salt);
  static std::vector<Spot> stalls(const Lot &l);
  // Steel frame going up behind a plywood fence, with a tower crane.
  static Finish yelRail() { return S(0xe0a818, M_METAL, .5f); }
  void site(const Lot &l);
  // ---- the layout of every sidewalk: driveways, stops, posts, trees, parking ----
  enum { IT_SUBWAY = PR_COUNT, IT_VENT, IT_STEAM };
  struct Street {
    std::vector<Item> item;
    std::vector<Spot> spot;
    std::vector<std::vector<Cut>> cut;
  };                                                                                      // cut: one list per side, pads in order
  static float yawTo(vec2 f) { return atan2f(f.y, f.x); }                                 // yaw whose +x looks along f
  static float faceTo(vec2 f) { return atan2f(f.x, -f.y); }                               // yaw whose -z looks along f: benches and shelters
  static bool ramp57(const Side &s, float x) { return s.st == 57 && x < avX(A10) + 12; }  // the bridge approach runs over this stretch
  static Street furnish(const Block &b, const std::vector<Lot> &lots);
  static int newsKind(int k) { return k & 3 ? PR_NEWS2 + (k & 3) - 1 : PR_NEWSBOX; }
  static void kerbSpots(const Block &b, std::vector<Spot> &out);

  // ---- pavement ----
  void pavement(const Poly &pad, const std::vector<std::vector<Cut>> &cuts, size_t first, bool solidToo);
  void walks(const Block &b, bool solidToo);

  // ---- the roadway: asphalt and everything painted on it ----
  void roads(float x0, float x1, float z0, float z1);
  void median(vec3 c, float hl, float w);
  // ---- the block party's own block: what surrounds the old street, and how it looks from far away ----
  static std::vector<Lot> skateOld(int n);
  static std::vector<Lot> skateLots(int n);
  static std::vector<Spot> skateCars();
  void dress(vec3 o, vec3 r, float w, float H, unsigned wall, unsigned trim, int style, int seed);
  void skateEdges(int n);
  void keepHalf(bool north);
  void skateNear(const Block &b);
  void skateFar(const Block &b);
  void protoProp(int k);
  void farTree(vec3 p, unsigned leaf);
  void sidewalkLife(const Block &b, const std::vector<Lot> &lots);
  void posts(const Block &b);
  void openGround(const Lot &l, int salt);
  void cityBlock(const Block &b);
  void yards(const Block &b, const std::vector<Lot> &lots);
  void blockNear(const Block &b);
  void blockFar(const Block &b);

  // ---- where the map ends: one more row of blocks beyond 33rd and 60th Street, then the skyline ----
  static Block beyond(bool north, int i);
  void riverEnd(bool west, float x0, float x1, float z0, float z1);
  void edge(bool north, int i, float x0, float x1, float z0, float z1);
  void edgeNear(bool north, int i, float x0, float x1, float z0, float z1) { edge(north, i, x0, x1, z0, z1); }
  void edgeFar(bool north, int i, float x0, float x1, float z0, float z1) {
    farView = true;
    edge(north, i, x0, x1, z0, z1);
  }
  // ---- landmarks and the park ----------------------------------------------
  // Return true when a block is one of ours, false to leave it to the ordinary city builder.
  // ---- the west side: Times Square and its theatres, Herald Square, the arena, the post office, the bus terminal, the Empire State, Bryant Park and the
  // library, the convention center ---- Every builder makes the near and the far version from the same numbers, so the swap between them cannot be seen; `nr`
  // adds solids, ledges, props and relief.
  struct WWall {
    vec3 o, r, n;
    float w;
  };  // a straight wall seen from outside: lower left corner at the pavement, direction along it, outward normal, length
  static Poly wRect(float x0, float x1, float z0, float z1) { return {{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}}; }
  static Poly wCut(const Poly &p, float x0, float x1, float z0, float z1) {
    return clipPoly(clipPoly(clipPoly(clipPoly(p, {x0, 0}, {1, 0}), {x1, 0}, {-1, 0}), {0, z0}, {0, 1}), {0, z1}, {0, -1});
  }
  static Poly wIn(const Poly &p, float d) {
    return insetPoly(p, [d](vec2) { return d; });
  }
  static Poly wLine(const Poly &pad) {
    return insetPoly(pad, [](vec2 n) { return fabsf(n.x) > .995f ? WALK_AV : fabsf(n.y) > .995f ? WALK_ST : BWAY_WALK; });
  }  // building line behind the sidewalks
  static bool wHas(const Poly &p, vec2 q);
  static WWall wSide(vec2 a, vec2 b, float y = CURB);
  static std::vector<WWall> wWalls(const Poly &p, float y = CURB);
  static WWall wFace(const Poly &p, vec2 n);
  MB wAt(const WWall &w) { return facade(w.o, w.r, w.n); }
  static vec3 wPt(const WWall &w, float x, float y, float z) { return w.o + w.r * x + vec3{0, y, 0} + w.n * z; }
  static Finish wStyle(int st, unsigned c) {
    return st < 10 ? S(c, M_FACADE, .9f, 0, st / 8.f) : S(c, M_CURTAIN, .1f, 0, (st - 10) / 8.f);
  }  // 0..7 a masonry wall with windows, 10.. a glass curtain wall
  void wSkin(const WWall &w, float y0, float y1, Finish f, int seed, float x0 = 0, float x1 = -1);
  void wPiers(const WWall &w, float y0, float y1, float bay, float half, float d, Finish f, float x0 = 0, float x1 = -1);
  void wBelt(const WWall &w, float y, float h, float d, Finish f);
  enum { WM_NOSOLID = 1, WM_PLAINTOP = 2, WM_PIERS = 4, WM_CORNICE = 8 };
  void wMass(const Poly &p, float y0, float y1, Finish f, int seed, bool nr, int k = 0, unsigned trim = 0xb0a894, vec3 shops = {0, 0, 0});
  void wRoof(const Poly &p, float y, int seed, bool nr, bool tank = false);

  // ---- signs ----
  static Finish wVideo(int ch, float em = .30f) { return S(0xffffff, M_SCREEN, .5f, em, (ch & 15) / 16.f); }
  void wBoard(const WWall &w, float x, float y, float W, float H, vec4 uv, float em, bool nr, float out = .6f,
              int video = -1);
  void wSigns(const WWall &w, float x0, float x1, float y0, float y1, int seed, bool nr, float maxW = 15);
  void wName(const WWall &w, float cx, float y, float h, vec4 uv, float em, float z = .12f);
  void wBlade(const WWall &w, float x, float y, float h, float d, vec4 uv, bool nr,
              unsigned edge = 0x8a1a1a);
  static void wBulbs(MB &m, vec3 a, vec3 b, vec3 up, float step, float s = .07f);
  void wMarquee(const WWall &w, float cx, float W, int show, bool nr, float D = 4.1f);
  void wGlass(const WWall &w, float x0, float x1, int kind, bool nr, float h = 4.3f, unsigned trim = 0x2c3034, bool posh = false);
  void wShops(const WWall &w, float x0, float x1, int seed, bool nr, int open = 0);
  void wLamp(vec3 p, vec3 c, float r) { lights.push_back({p, c, r, {0, 0, 0}, 0}); }

  // ---- masonry ----
  static void wArch(MB &m, float cx, float y, float w, float h, Finish glass, Finish trim, float d, float uSeed = 0, int bars = 2);
  static void wColumn(MB &m, vec3 p, float r, float h, Finish f, int seg = 14);
  void wBalustrade(vec3 a, vec3 b, Finish f, float h = .95f, bool rl = true,
                   const char *nm = "Stone Balustrade");
  static void wFigure(MB &m, vec3 p, float yaw, float h, Finish f, int pose = 0);
  void wSteps(vec3 p, float yaw, int n, float rise, float tread, float hw, Finish f, bool nose = true);
  void wHubba(vec3 a, vec3 b, float hw, float lift, Finish f, const char *nm = "Hubba Ledge");
  void wSlope(vec3 a, vec3 b, float hw, Finish top, Finish side, int surf, bool nr, float thick = -1);
  void wBeam(MB &m, vec3 a, vec3 b, float w, float h);
  void wFlag(vec3 p, float h, int seed);

  // ---- streets around our blocks ----
  void wKerb(const Block &b, bool trees = false);
  void wStreet(const Block &b, bool nr, bool trees = false);

  // ---- printed art of the west side: billboards, theatre boards, names in stone and neon. Every brand and show is made up ----
  inline static vec4 twWide[16], twTall[12], twShow[16], twBlade[8], twTick[2], twName[10], twCarve[3], twWin[4], twDoor[2], twWork[4], twGate, twClock, twYear,
      twBus[3], twBag, twPort, twCup, twFlag, twPosh[8];
  static void wGrad(Paint &p, unsigned lo, unsigned hi, float x, float y, float w, float h, int n = 48) {
    for (int i = 0; i < n; i++) p.fill(hex(mix3(lo, hi, (i + .5f) / n)), x, y + h * i / n, w, h / n + 1);
  }
  static void wCity(Paint &p, unsigned c, unsigned lit, float y, float h, int seed);
  static void wBottle(Paint &p, float x, float y, float s, unsigned c, unsigned lab);
  static void wShoe(Paint &p, float x, float y, float s, unsigned a, unsigned b);
  static void wFace(Paint &p, float x, float y, float s, unsigned skin, unsigned hair, unsigned lip);
  void paintWest();
  // ---- Times Square: ten blocks around the crossing of Broadway and 7th Avenue ----
  enum WLotKind { WL_SIGN, WL_OLD, WL_OFFICE, WL_THEATER_N, WL_THEATER_S, WL_HOTEL, WL_CLOCK, WL_FINS, WL_CORNER };
  struct WLot {
    float x0, x1, f0, f1, ph, h, in;
    int st;
    unsigned col;
    int k;
  };  // f0..f1: share of the block's depth, north to south; ph: podium height, in: how far the tower stands back from it; st: see wStyle
  static const std::vector<WLot> &timesLots(int i, int n);
  void theatre(const Poly &p, float side, float H, int show, int seed, bool stone, bool nr);
  void oldBlock(const Poly &p, const WLot &l, int seed, float ave, bool nr);
  void wPlaza(float x0, float x1, float z0, float z1, int seed);
  void timesLot(const Block &b, const Poly &in, const WLot &l, int seed, float ave, float sq, bool nr);
  static Poly tickerPoly();
  void tickerTower(bool nr);
  void timesIsland(const Poly &pad, int n, bool nr);
  void timesBlock(const Block &b, bool nr);
  static void westLive(MB &b, vec3 eye);
  // ---- 34th Street: the store on Herald Square, the arena, the post office, the Empire State; and the bus terminal ----
  static constexpr float WE_X = 718, WE_Z = 1027.5f;  // axis of the Empire State
  // Stages of the tower: half width east-west, half depth, foot and head above the pavement.
  struct WStage {
    float hx, hz, y0, y1;
  };
  static const std::vector<WStage> &empireStages();
  static void wCrown(MB &m, bool glow);
  inline static GpuMesh wGlowMesh;
  void empire(const Block &b, bool nr);

  // ---- the department store that fills a whole block, and the little square in front of it ----
  void herald(const Block &b, bool nr);

  // ---- the round arena behind its office slab ----
  void wOvalSolid(float x, float z, float a, float b, float y0, float y1);
  void arena(const Block &b, bool nr);

  // ---- the post office: twenty columns' worth of granite over a full-width flight of steps, and a truck run straight through the mail hall ----
  void postOffice(const Block &b, bool nr);

  // ---- the bus terminal: two wings joined over 41st Street, steel X-trusses, a ramp up to rooftop parking and a gap to jump between the roofs ----
  void wTruss(const WWall &w, float x0, float x1, float y0, float y1, float bay, bool nr, float out = .9f);
  void wCoach(vec3 p, float yaw, unsigned stripe);
  void busTerminal(const Block &b, bool nr);
  // ---- the park behind the library: one double block from 42nd to 40th. Tile 41 owns the library and the north half of the park, tile 40 the south half ----
  void wLion(vec3 p, float yaw, Finish f);
  static void wChair(MB &m, vec3 p, float yaw);
  void wTable(float x, float z, float y, int seed, bool open);
  void wKiosk(float x, float z, float y, int k);
  void wCarousel(float x, float z, float y);
  void library(bool nr);
  void bryant(const Block &b0, bool nr);

  // ---- the glass hall along the river: one building over four blocks, with 35th, 36th and 37th Street running underneath it ----
  static constexpr float CV_X0 = -418, CV_X1 = -278, CV_Z0 = 696, CV_Z1 = 941;
  void wLattice(const WWall &w, float y0, float y1, float cell, bool nr);
  void convention(const Block &b, bool nr);
  bool westNear(const Block &b) { return west(b, true); }
  bool westFar(const Block &b) { return west(b, false); }
  bool west(const Block &b, bool nr);
  // ---- the East Side landmarks and Central Park ----------------------------
  struct East;  // world/landmarks/east_parts.h
  void paintEast();
  bool eastNear(const Block &b);
  bool eastFar(const Block &b);
  void parkNear(float x0, float x1, float z0, float z1);
  void parkFar(float x0, float x1, float z0, float z1);
  static int parkSurf(float x, float z);
  void hills(float x0, float x1, float z0, float z1, float step);
  bool specialNear(const Block &b);
  bool specialFar(const Block &b) { return b.special != BK_CITY && (westFar(b) || eastFar(b)); }
  // ---- the river, the bridge and New Jersey --------------------------------
  struct Way;  // world/river/bridge.h
  static void strut(MB &m, vec3 a, vec3 b, float w, float h, bool caps = false);
  // Single flat strip between two points, for things seen from afar.
  static void strip(MB &m, vec3 a, vec3 b, vec3 n, float w) {
    vec3 s = norm(cross(b - a, n)) * (w * .5f);
    m.quad(a - s, a + s, b + s, b - s);
  }
  int slope(vec3 a, vec3 b, float hw, float down, float up, int surf, bool thin = false, float grow = 0);
  void ribbon(const Way &w, size_t i0, size_t i1, float a, float b, float y, Finish f);
  void wall(const Way &w, size_t i0, size_t i1, float o, float th, float y0, float y1, Finish f, Finish cap);
  void stripe(const Way &w, float s0, float s1, float o, float wd, unsigned c, float dash = 0, float gap = 0, float y = .016f);
  static void plate(MB &m, vec3 a, vec3 b, vec3 c, vec3 d, float th);
  void panes(vec3 o, vec3 r, vec3 n, float w, int nx, int ny, float ww, float wh, float y0, float fh, int seed, unsigned trim = 0);
  static void hull(MB &m, float L, float B, float yd, float rake, Finish paint, unsigned boot, int n, float full = .66f, float sheer = 0, float stern = .8f);
  static void deckTop(MB &m, float L, float B, float y, float full, float stern, float sheer, int n);
  void hullSolid(vec3 p, float yaw, float L, float B, float y1, int surf = SF_METAL);
  // ---- the Hudson Bridge ----  steel towers, two pairs of cables, a stiffening truss, and the approach viaduct over W 57th Street
  static constexpr unsigned STEEL = 0x74868c, STEEL2 = 0x5d6f76;
  static constexpr float CAB_E = -463, CAB_W = -1352, TOWER_TOP = 116, CAB_GAP = .78f, CAB_R = .40f;
  static float cableY(float x);
  static float cableZ(float x) {
    float t = std::max(0.f, 1 - std::min(fabsf(x - BR_TOWER_E), fabsf(x - BR_TOWER_W)) / 110);
    return 14.3f + 1.9f * t * t * (3 - 2 * t);
  }  // how far from the centre line; the planes lean out to the towers
  static bool mouth(float s, float x) { return s > 0 ? x > -559 && x < -535 : x > -566 && x < -550; }  // where a ramp breaks through the side of the deck
  static bool merge(float s, float x) { return s < 0 && x > -590 && x <= -566; }  // no kerb here: cars from the ramp swing wide into the slow lane
  static float trussDepth(float x) { return x > BR_X1 ? 0.f : x > BR_TOWER_E ? 2.4f : 5.6f; }
  Way deckWay(float x0, float x1) const;
  void tower(float tx, bool fine);
  void ladder(vec3 p, float yaw, float h);
  void roadSignBoard(vec3 a, vec3 r, float h, vec4 uv, float depth = .10f);
  void gantry(float x, float y, float z0, float z1, const std::vector<std::pair<vec2, vec4>> &west, const std::vector<std::pair<vec2, vec4>> &east);
  void bridgeNear(float x0, float x1);
  void under(float x0, float x1, bool fine);
  void cables(float x0, float x1, bool fine);
  void anchorages(float x0, float x1, bool fine);
  void bridgeFar(float x0, float x1);
  // ---- the interchange beside the eastern tower ----
  void ramps(float z0, float z1, bool fine);
  // ---- the Manhattan side of the river: 12th Avenue, the promenade, the piers and what is tied up at them ----
  static constexpr float PROM = -466, KERB12 = -453;
  static float bikeX(float z) { return lerp(-457.4f, -466.5f, smooth(58, 26, fabsf(z - BR_Z))); }  // the bike path swings through the arch of the anchorage
  void pier(float x0, float x1, float z0, float z1, bool fine, Finish top, float y = CURB, bool curb = true);
  void stumps(float x0, float x1, float z0, float z1, int seed, bool fine);
  void shed(float x0, float x1, float z0, float z1, float y, float h, unsigned wall, unsigned roof, bool fine, bool flat_ = false);
  void docks(vec3 o, vec3 r, vec3 n, float w, int k, float dw, float dh, int tag = -1);
  void say(int k, vec3 a, vec3 r, float h, float emis = .05f) { sign(a, r, {0, h, 0}, tSay[k], emis); }
  void lawn(float x0, float x1, float z0, float z1, float y);
  void grove(float x, float y, float z, float h, unsigned leaf, int seed, bool fine);
  static unsigned fall(Rng &r) {
    static const unsigned c[] = {0x5f7a30, 0x6c8232, 0xb79a2a, 0xc8761c, 0xa8481f, 0x4f6e2c, 0xd0a030};
    return c[r.i(7)];
  }
  void jet(vec3 p, float yaw, int kind, bool fine);
  void helicopter(vec3 p, float yaw, unsigned c, unsigned trim, bool fine);
  void tourBoat(vec3 p, float yaw, float L, float B, int decks, unsigned hullC, unsigned band_, int name, bool fine);
  void container(MB &m, vec3 lo, bool alongX, unsigned c, int tag, float L = 12.2f);

  void carrier(bool fine);
  void submarine(vec3 p, bool fine);
  void airliner(vec3 p, float yaw, bool fine);
  void liner(bool fine);
  void landing(float x1, float zc, float L, bool fine);
  void terminal(bool fine);
  static unsigned carTint(Rng &r) {
    static const unsigned c[] = {0x8a1c1c, 0x1f3a5c, 0x2c4a38, 0xb8b4a8, 0x202226, 0x6a7276, 0x7a6a4a, 0x9aa2a4, 0x3a2a44, 0xd8d4c8};
    return c[r.i(10)];
  }
  void parkedAt(vec3 p, float yaw, int kind, unsigned tint);
  void drivingRange(bool fine);
  void lamps(float x, float z0, float z1, float step, float yaw = 0) {
    for (float z = z0; z < z1; z += step) prop(PR_LAMP, {x, 0, z}, yaw);
  }
  void heliport(bool fine);
  void ventTower(vec3 c, bool fine);
  void piers(int n, bool fine);
  static std::vector<vec2> openings(int n);
  void shore(int n, bool fine);
  void shoreNear(int n) { shore(n, true); }
  void shoreFar(int n) { shore(n, false); }
  // ---- New Jersey: the land ----  grid terrain, basalt columns, roads and pavements. Each call draws what lies inside one tile.
  struct Rect {
    float x0, x1, z0, z1;
    bool has(float x, float z) const { return x >= x0 && x < x1 && z >= z0 && z < z1; }
    bool meets(float a, float b, float c, float d) const { return a < x1 && b > x0 && c < z1 && d > z0; }
  };
  void ground_mesh(float x0, float x1, float z0, float z1, int nx, int nz, const std::function<float(float, float)> &h,
                   const std::function<Finish(vec3, vec3)> &tint, const std::function<bool(float, float)> &skip = nullptr);
  static Finish earth(vec3 p, vec3 n);
  static Finish dirt(vec3 p, vec3 n);
  void grass(float x0, float x1, float z0, float z1, float y, unsigned c = 0x687a40);
  void floor_(const Rect &t, const Rect &r, float y, Finish f);
  void board(vec3 a, vec3 r, vec3 u, vec4 uv, float emis);
  void slabIn(const Rect &t, float x0, float x1, float z0, float z1, float y, Finish top, bool fine, const Rect *bed = nullptr, Finish soil = Finish());
  void street_(const Rect &t, vec3 a, vec3 b, float hw, const std::vector<float> &gaps, bool fine);
  void utility(vec3 p, float yaw, bool lampOn, int seed);
  void poleLine(const Rect &t, vec3 a, vec3 b, float yaw, int seed, const std::vector<float> &gaps);

  // ---- cliff and bank ----
  void columns(const Rect &t, bool fine);
  static float cliffFace(float z) { return fabsf(terrainY(brink(z) + 4.2f, z) - NJ_Y); }  // how far the land has fallen just east of the brink
  static bool hitsRoad(float x, float z, float r);
  void bank(const Rect &t, bool fine);
  void woods(const Rect &t, float x0, float x1, float z0, float z1, float y, float gap, bool fine);
  // ---- the quarry with its dirt track ----
  void quarry(const Rect &t, bool fine);
  void digger(vec3 p, float yaw);
  // ---- Palisade Heights ----  the town on the plateau
  void blk(vec3 lo, vec3 hi, Finish f, bool fine, int surf = SF_CONCRETE, int skip = 4);
  void tinCar(vec3 p, float yaw, int kind, unsigned tint, bool fine);
  void clap(vec3 o, vec3 r, vec3 n, float w, float y0, float y1, unsigned c, bool fine, float gable = 0);
  static void roof2(MB &m, float x0, float x1, float z0, float z1, float y, float h, bool ridgeX, float ov, Finish f);
  void house(vec3 p, float yaw, int seed, bool fine);
  void lot(vec3 p, float yaw, float w, float D, int seed, bool fine);
  void homes(const Rect &t, Rect b, int id, bool fine, int faces = 15);
  void carPark(const Rect &t, Rect b, float y, float full, int seed, bool fine, std::vector<float> rowsZ);
  void poleSign(vec3 p, float yaw, float w, float h, vec4 uv, float up, bool fine);

  // ---- places with a name ----
  void tollPlaza(const Rect &t, bool fine);
  static constexpr float ARM_L = 3.7f;
  void tollArm();

  void gasStation(const Rect &t, vec3 c, bool fine);
  void motel(const Rect &t, vec3 c, bool fine);
  void diner(const Rect &t, vec3 c, bool fine);
  void carWash(const Rect &t, vec3 c, bool fine);
  void stripMall(const Rect &t, vec3 c, float w, bool fine);
  void mainStreet(const Rect &t, vec3 o, vec3 r, vec3 n, float L, int seed, bool fine);
  void church(const Rect &t, vec3 c, bool fine);
  void townTower(vec3 c, bool fine);
  void fireHouse(const Rect &t, vec3 c, bool fine);
  void skatePark(const Rect &t, vec3 c, bool fine);
  void ballPark(const Rect &t, Rect b, bool fine);
  void bodyShop(const Rect &t, Rect b, bool fine);
  void overpass(const Rect &t, bool fine);
  void site(const Rect &t, bool fine);
  void lookout(const Rect &t, bool fine);
  void greenGantry(const Rect &t, bool fine);

  // ---- everything on one tile of the Jersey side ----
  void jersey(const Rect &t, bool fine);
  void jerseyNear(float x0, float x1, float z0, float z1) { jersey({x0, x1, z0, z1}, true); }
  void jerseyFar(float x0, float x1, float z0, float z1) { jersey({x0, x1, z0, z1}, false); }
  // ---- the low bank of the Jersey side: piers, marina, works, export terminal; and what can be seen beyond ----
  void sailBoat(vec3 p, float yaw, float L, int seed, bool fine);
  void crane(vec3 p, float H, float reach, bool fine);
  void yard(const Rect &t, bool fine);
  void lowBank(const Rect &t, bool fine);
  void boxcar(vec3 p, unsigned c, int name);
  void gabled(MB &m, Rng &r, vec3 p);
  void noiseWall(const Rect &t, bool fine);
  void horizon();

  // ---- the East River front ----
  void east(int n, bool fine);
  void council(int n, bool fine);
  void fountainAt(vec3 c);
  void eastNear(int n) { east(n, true); }
  void eastFar(int n) { east(n, false); }
  // ---- printed matter: two atlas pages ----
  inline static vec4 tGreen[16], tLine[4], tStars, tSay[64], tTown[32], tRoad[8];
  static void highway(Paint &p, unsigned bg, std::vector<std::pair<const char *, float>> lines, const char *foot = nullptr);
  static void arrow(Paint &p, unsigned c, float x, float y, float s, float a);
  inline static vec4 tStop;
  void paintJersey();
  void waterFar();
};
