// GRIDLOCK '02 - the booths against the house walls that sell to those who are still about: clinics and depots
#pragma once

#include <string>
#include <vector>

#include "../core/math.h"
#include "../render/gpu_mesh.h"
#include "../render/view.h"

struct Snap;

struct Stand {
  const char *name;
  vec3 p;     // on the pavement, the middle of the booth
  float yaw;  // the way its front looks
};
inline vec3 frontOf(const Stand &s) { return s.p + yawDir(s.yaw) * 1.75f; }

inline const Stand CLINIC[] = {{"TIMES SQUARE CLINIC", {0, .14f, 0}, 0}};
inline const int CLINIC_N = sizeof CLINIC / sizeof *CLINIC;
inline const Stand DEPOT[] = {{"SAL'S SURPLUS", {-78.6f, .14f, 41.6f}, 0}};  // the first one is a table under an awning, see places.cpp
inline const int DEPOT_N = sizeof DEPOT / sizeof *DEPOT;

struct Stands {
  void init();   // meshes and solids, once
  void step(float dt);
  void draw(const Snap &s, const View &v);
  static bool find(vec3 near_, vec3 &p, float &yaw);  // a free place against a wall, for whoever sets up a new one

 private:
  GpuMesh body[2], sign[1 + 8], shutter, cross;
};
inline Stands stands;
