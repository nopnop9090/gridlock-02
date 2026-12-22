// GRIDLOCK '02 - ferries, boats and parked cars out on the lots
#pragma once
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "render/gpu_mesh.h"
#include "render/view.h"

// ---- the harbour in motion --------------------------------------------------
// River traffic, buoys, gulls and the lights of the crossing. Everything here is a function of gTime and gEnv alone, so a replay shows it as it was.
struct Harbor {
  enum { RING, FERRY, TUG, BARGE, SAIL_A, SAIL_B, BUOY_R, BUOY_G, N };
  GpuMesh mesh[N];
  bool built = false;
  struct Run {
    int mesh;
    float x, z0, v, L, B;
  };  // v: metres a second along +z
  void build();
  static void bulb(MB &b, vec3 p, vec3 eye, vec3 c, float r, float e);
  void wake(MB &b, vec3 p, float dir, float B, float v);
  void gulls(MB &b, vec3 eye);
  void draw(MB &b, const View &v);
};

inline Harbor harbor;

// Real, stealable vehicles left standing in the lots, yards and stunt spots across the river and along the piers; the traffic system only parks at kerbs.
struct Lots {
  struct Spot {
    int kind;
    float x, z, y, yaw, step;
  };  // y: highest ground to stand on. step: spacing of the stalls tried along x when the first is taken
  struct Held {
    int car = -1;
    uint32_t gen = 0;
    bool gone = false;
  };
  std::vector<Spot> spot;
  std::vector<Held> held;
  int tick = 0;
  void init();
  bool place(const Spot &s, vec3 &p) const;
  void step(vec3 c);
};

inline Lots lots;
