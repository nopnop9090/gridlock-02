// GRIDLOCK '02 - what breaks off: bricks, lumps of concrete, shards, splinters, and whole parts of things that stood there
// A fixed pool of small bodies with the simplest physics that looks right: they fly, bounce, slide, tip over onto a flat side and go to sleep where they lie.
#pragma once
#include <cstdint>
#include <vector>

#include "../core/math.h"
#include "../core/random.h"
#include "../render/gpu_mesh.h"

struct Snap;
struct View;

// Where moving pieces were, thirty times a second, for replays. One ring for all; every entry knows the one before it of the same piece.
struct Trace {
  struct Mark {
    float t;
    vec3 p;
    int16_t q[4];
    uint32_t prev;
  };
  inline static const uint32_t N = 1u << 16;
  std::vector<Mark> ring;
  uint32_t top = 1;  // 0 means none
  uint32_t push(uint32_t prev, float t, vec3 p, quat q);
  bool sample(uint32_t last, float t, vec3 &p, quat &q) const;  // false when the piece did not exist yet or nobody remembers
};

enum Stuff { STU_BRICK, STU_STONE, STU_GLASS, STU_METAL, STU_WOOD, STU_TAR, STU_EARTH, STU_SAND, STU_CLOTH, STU_N };
Stuff stuffOf(int mat, float par);

enum Chunk_ { RB_BRICK, RB_HALF, RB_CHIP, RB_LUMP_A, RB_LUMP_B, RB_REBAR, RB_SLAB, RB_TAR, RB_CLOD, RB_SHARD_A, RB_SHARD_B, RB_SHARD_C, RB_SPLINT_A, RB_SPLINT_B, RB_SCRAP, RB_N };

struct Rubble {
  inline static const int CAP = 640;
  struct Bit {
    bool on = false, awake = false, part = false;
    const GpuMesh *m = nullptr;
    vec3 half, col;    // half sizes with s already in
    float s = 1, born = 0, still = 0, gone = 1e9f;
    vec3 p, p0, v, w;
    quat q, q0;
    uint32_t last = 0;
    int stuff = 0;
  };
  Bit b[CAP];
  Trace track;
  GpuMesh mesh[RB_N];
  vec3 size[RB_N];
  Rng r{4711};
  int awake = 0, live = 0, tick = 0;
  float now = 0, quiet[STU_N] = {};  // now: the newest moment simulated; quiet: until when a stuff keeps still

  void init();
  void clear();
  Bit *add(int kind, vec3 p, vec3 v, float s, vec3 col);                                         // one loose piece
  Bit *part(const GpuMesh *m, vec3 p, quat q, vec3 half, vec3 v, vec3 w, int stuff);              // a part of something bigger, as it stood
  void shower(int stuff, vec3 p, vec3 n, int count, float speed, float size, vec3 col);           // what a hit on that material throws about, n away from it
  void push(vec3 p, float radius, float power);                                                   // a blast throws what lies about
  void sweep(vec3 lo, vec3 hi, vec3 v);                                                           // a car drives through it
  void vanish(vec3 eye, vec3 fwd, bool all);                                                      // tidied up while nobody looks
  void step(float dt);
  void draw(const Snap &s, const View &v);

 private:
  Bit *slot(float worth);
};
inline Rubble rubble;
