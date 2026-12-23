// GRIDLOCK '02 - motorcycles and the BMX: meshes and drawing
#pragma once

#include "render/gpu_mesh.h"
#include "render/view.h"
#include "vehicles/vehicle.h"
#include "vehicles/bike_build.h"

void paintBikes();

struct BikeArt {
  GpuMesh part[4][BP_N][3];
  int verts[4][3] = {};
  void init();

  static void sport(BikeKit *k);

  static void chopper(BikeKit *k);

  static void scooter(BikeKit *k);

  static void bmx(BikeKit *k);

  void draw(const VehS &o, const View &v, float dist);
};

inline BikeArt bikeArt;
inline void drawBike(const VehS &o, const View &v, float dist) { bikeArt.draw(o, v, dist); }
