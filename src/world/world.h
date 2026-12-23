// GRIDLOCK '02 - the loaded city: queries, props, tiles, workers
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

#include "core/math.h"
#include "render/cook.h"
#include "render/gpu_mesh.h"
#include "render/sky.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"
#include "destruction/skin.h"

// ---- the loaded city --------------------------------------------------------
enum TileKind { TK_BLOCK, TK_SHORE, TK_EAST, TK_PARK, TK_EDGE_N, TK_EDGE_S, TK_BRIDGE, TK_JERSEY, TK_WATER };

struct Tile {
  enum State { EMPTY, QUEUED, BUILT, LIVE };
  int id = 0;
  TileKind kind = TK_BLOCK;
  int a = 0, b = 0;
  float x0 = 0, x1 = 0, z0 = 0, z1 = 0;
  std::atomic<int> state{EMPTY};  // a, b: which block, street or cell of its kind
  GpuMesh mesh, glass, far;
  Kit *kit = nullptr;
  std::unique_ptr<Skin> skin;  // what can be seen of it near the ground, for bullets and blasts
  Cooked cm, cg;
  int sol0 = 0, nsol = 0, rail0 = 0, nrail = 0, prop0 = 0, nprop = 0;
  std::vector<Emitter> emit;
  std::vector<Light> lights;
  vec4 fountain{0, 0, 0, 0};
  float d = 0, swap = -9;
  bool going = false;  // swap: when its near and far looks last changed places; going: on the way back to the far one
  float dist(vec3 p) const {
    float dx = std::max({x0 - p.x, 0.f, p.x - x1}), dz = std::max({z0 - p.z, 0.f, p.z - z1});
    return sqrtf(dx * dx + dz * dz);
  }
};

// Hands out runs of consecutive slots, so indices into the shared arrays stay valid while a tile is loaded.
struct Slots {
  std::vector<std::pair<int, int>> gap;
  int top = 0;
  int take(int n);
  void give(int a, int n);
};

struct World {
  static constexpr float GC = 8, PAD = 1.3f, NEAR_R = 150, DROP_R = 230, SWAP = .7f;
  inline static const int GX = 512, GZ = 340;  // collision cells; NEAR_R: tiles closer than this are built in full, and dropped beyond DROP_R; SWAP: seconds in which
                                        // one look melts into the other
  std::vector<Solid> sol;
  std::vector<Rail> rails;
  std::vector<Prop> props;
  std::vector<Emitter> emit;
  Slots sSol, sRail, sProp;
  std::vector<std::vector<int>> cell, rcell;
  mutable std::vector<uint32_t> mark;
  mutable uint32_t stamp = 0;
  std::vector<std::unique_ptr<Tile>> tile;
  vec3 fountain{-17, 0, 18.5f};
  float fountainR = 3.7f, fountainY = .42f;
  int version = 0;
  GpuMesh propMesh[PR_COUNT], propGlass[PR_COUNT];
  Kit proto[PR_COUNT];
  int live = 0;  // version changes whenever the loaded set does

  // ---- queries. Indices into sol, rails and props stay valid while their tile is loaded ----
  static int cx(float x) { return std::max(0, std::min(GX - 1, (int)floorf((x + 2060) / GC))); }
  static int cz(float z) { return std::max(0, std::min(GZ - 1, (int)floorf((z + 1480) / GC))); }
  // Calls fn(index, solid) for every solid whose footprint may come within r of (x, z); fn returns true to stop.
  template <class F>
  void near(float x, float z, float r, F &&fn) const {
    if (r <= PAD) {
      for (int i : cell[cz(z) * GX + cx(x)])
        if (fn(i, sol[i])) return;
      return;
    }
    stamp++;
    int a0 = cx(x - r), a1 = cx(x + r), b0 = cz(z - r), b1 = cz(z + r);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++)
        for (int i : cell[b * GX + a])
          if (mark[i] != stamp) {
            mark[i] = stamp;
            if (fn(i, sol[i])) return;
          }
  }
  template <class F>
  void railsNear(float x, float z, float r, F &&fn) const;
  std::vector<int> list(vec3 p, float r) const;
  std::vector<int> railList(vec3 p, float r) const;
  Ground ground(float x, float z, float yMax) const;
  bool cone(const Solid &s) const {
    return s.prop >= 0 && props[s.prop].kind == PR_CONE;
  }  // only cars feel traffic cones; whoever walks or rolls into one kicks it over
  bool collide(vec3 &p, float r, float step, float height, vec3 &nOut, int ignore = -1, int *who = nullptr) const;
  float ray(vec3 o, vec3 d, float maxT, bool all = false,
            int *who = nullptr) const;
  float sight(vec3 o, vec3 d, float maxT, bool all = false) const;
  bool clear(vec3 a, vec3 b) const;

  // ---- solids that come and go while the game runs: barricades, a fallen tree ----
  int addSolid(const Solid &s);  // returns its index, valid until dropSolid
  void dropSolid(int i);

  // ---- props ----
  void mendProp(int i);  // stands again as if nothing had happened
  void breakProp(int i);
  static void place(const Kit &k, const Prop &q, std::vector<Solid> &so, std::vector<Rail> &ra,
                    std::vector<Emitter> *em);

  // ---- tiles ----
  void addTile(TileKind k, int a, int b, float x0, float x1, float z0, float z1);
  void listTiles();
  static void buildNear(const Tile &t, Kit &k);
  static void buildFar(const Tile &t, Kit &k);
  Kit *assemble(const Tile &t) const;
  void prepare(Tile &t) const;
  void commit(Tile &t);
  template <class F>
  static void eachCellOf(const Rail &r, std::vector<std::vector<int>> &g, F &&f);
  template <class F>
  void eachCell(const Rail &r, F &&f) {
    eachCellOf(r, rcell, f);
  }
  void drop(Tile &t);
  void relist();

  // ---- workers ----
  bool hold = false, steady = false;  // steady: everything in range is there at once and always in the same order, for runs that must repeat exactly
  std::vector<std::thread> pool;
  std::mutex mx;
  std::condition_variable cv;
  std::deque<Tile *> jobs;
  bool stop = false;
  int workers = 1;
  void run();
  void shut();
  ~World() { shut(); }  // whichever way the program ends
  template <class F>
  static void parallel(int n, F &&f) {
    int k = std::max(1, (int)std::thread::hardware_concurrency());
    std::atomic<int> at{0};
    std::vector<std::thread> v;
    for (int i = 0; i < k; i++)
      v.emplace_back([&] {
        for (int j; (j = at++) < n;) f(j);
      });
    for (auto &t : v) t.join();
  }

  void init(const std::function<void(float)> &show);
  void stream(vec3 p, vec3 v, bool block = false);
  void draw(vec3 eye, vec3 fwd);
};

inline World W;
