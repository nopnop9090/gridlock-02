// GRIDLOCK '02 - something to do while it is dark: one small task after the other, drawn at random. None of them has to be done.
#pragma once

#include "../core/math.h"
#include "../core/random.h"
#include "../render/gpu_mesh.h"
#include "../render/mesh.h"

struct Snap;
struct View;

enum ErrandKind { ER_HEADS, ER_CLOSE, ER_FIRE, ER_CAR, ER_CLEAN, ER_VAN, ER_GENERATOR, ER_DROP, ER_BUS, ER_N };

struct Errands {
  int cur = -1;       // ErrandKind, -1 while there is none
  int count = 0, want = 0;
  float left = 0;     // seconds to do it in
  float meter = 0;    // generator: how far; bus: what is left of it
  vec3 p;             // where, for those that are somewhere
  void init();
  void clear();
  void step(float dt);
  void killed(int kind, int weapon, bool head);
  void draw(MB &b, const Snap &s, const View &v);
  bool begin(int kind);  // for tests; false when there is no place for it here

 private:
  Rng r{4242};
  float pause = 18, said = 0, grain = 0, honk = 0;
  int last = -1, done = 0, car = -1;
  uint32_t gen = 0;
  struct Prop {
    int what = 0;  // 1 generator, 2 crate
    vec3 p;
    float yaw = 0, t0 = 0, t1 = 0, lit = 1e9f;
  } prop[2];
  GpuMesh generator, crate;
  bool spot(vec3 &q, float &yaw, bool road, float lo, float hi);
  void finish(bool won);
};
inline Errands errands;
