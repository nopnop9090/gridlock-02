// GRIDLOCK '02 - barricades, crates, sandbags, checkpoints, fuel: things made of many parts that hold each other up
// Every part knows what it rests on. Take that away and it comes down. The parts stand still until then and are drawn as instances; what falls becomes rubble.
#pragma once
#include <cstdint>
#include <vector>

#include "../core/math.h"
#include "../core/random.h"
#include "../render/gpu_mesh.h"
#include "destruction.h"

struct Snap;
struct View;

enum PartKind {
  PT_PLANK, PT_BOARD, PT_POST, PT_HALF, PT_CRATE, PT_BOX, PT_BAG, PT_JERSEY, PT_MESH, PT_POLE, PT_CANVAS, PT_FLAP, PT_LEG, PT_DECK, PT_RAIL, PT_ROOF, PT_LIGHT,
  PT_BARREL, PT_BOTTLE, PT_CAGE, PT_CAB, PT_BED, PT_TARP, PT_WHEEL, PT_VAN, PT_VANCAB, PT_SIGN, PT_N
};

struct Works {
  inline static const int CAP = 1100;
  struct Part {
    vec3 p, half;       // middle
    float yaw = 0, tilt = 0;
    int kind = 0;
    float hp = 1, born = 0, gone = 1e9f, fall = 1e9f;  // fall: loses its hold at this moment
    float fuse = -1;                                    // seconds until it goes up, or -1
    vec3 leak;                                          // where the fuel runs out, seen from the middle
    int sol = -1, build = -1, by = -1;
    int8_t n = 0;                                       // how many it rests on; 0 with ground set
    int16_t on[5] = {};
    bool live = false, ground = false;
  };
  struct Build {
    int kind = -1, first = 0;
    vec3 p;
    float yaw = 0, until = 1e9f;
    int site = -1;  // key into sites, or -1
    bool on = false, night = true;
    std::vector<int> part;
    std::vector<uint8_t> was;  // parts broken before it was put away
  };
  struct Kind {
    vec3 half;
    float hp;
    int stuff;
    bool solid, thin;
  };
  static const Kind KIND[PT_N];
  std::vector<Part> part;
  std::vector<Build> build;
  GpuMesh mesh[PT_N], mesh2[PT_N];
  Rng r{1066};
  int alive = 0;
  bool dirty = false;
  bool siege = false;  // for test scripts: the city stands as in zombie time without there being one

  static void paint();  // stencils, while the atlas is open
  void init();
  int put(int kind, vec3 p, float yaw, bool night, int site = -1, const std::vector<uint8_t> *was = nullptr);
  void take(int b);                                                     // away without a trace
  int owner(int sol) const;                                             // the part this solid belongs to, or -1
  bool face(int i, vec3 o, vec3 d, vec3 &p, vec3 &n) const;             // where a ray meets it
  void hurt(int i, vec3 at, vec3 dir, float dmg, int by);
  void blast(vec3 p, float radius, float power, int by);
  void step(float dt);
  void draw(const Snap &s, const View &v);
  void ram(vec3 lo, vec3 hi, vec3 v, int by);
  void places(vec3 eye, vec3 fwd);                                      // puts up and takes away what belongs around here
  void mend();

 private:
  int add(Build &b, int kind, vec3 at, float yaw, bool ground, float tilt = 0);  // at: middle, seen from the build
  void link(Build &b);
  void smash(int i, vec3 dir, float power, bool drop);
  bool holds(const Part &q, bool now) const;
  void unsolid(Part &q);
  struct Site {
    uint32_t key;
    int kind;
    vec3 p;
    float yaw;
    bool night;
    std::vector<uint8_t> was;
    int build = -1;
  };
  std::vector<Site> site;
  void look(vec3 eye, vec3 fwd, bool night);
  int siteOf(uint32_t key, int kind, vec3 p, float yaw, bool night);
};
inline Works works;
