// GRIDLOCK '02 - car meshes on the GPU
#pragma once
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "render/gpu_mesh.h"
#include "vehicles/car_signs.h"
#include "people/skeleton.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/car_skin.h"

struct CarArt {
  inline static const int CREW = 7;  // seated stand-ins: six civilians and a police officer
  struct Lod {
    GpuMesh whole, glass, body, part[VP_N], pane[VP_N], dpane[4];
  };  // whole and glass: everything in one piece, for cars that are still in one piece
  struct Husk {
    GpuMesh body, guts, wheel, part[VP_N];
  } husk[VK_N];  // burnt out: bare, rusting metal and ash
  Lod lod[VK_N][2];
  GpuMesh far[VK_N], mids[VK_N], guts[VK_N], lit[VK_N][LT_N], wheel[VK_N][3][3], helm, plate[CarSigns::PLATES], livery[VK_N][4], crack[VK_N][8], shard[VK_N][8],
      sitter[2][CREW], crew;
  Mesh shape[VK_N];  // mids: the middle version with glass and wheels baked in, one draw per car. sitter[0] holds a steering wheel, [1] rides along; crack,
                     // shard: windscreen, rear, left, right, then the four door windows
  vec3 pivot[VK_N][VP_N], mid[VK_N][VP_N],
      size[VK_N][VP_N];  // hinge, middle and half size of every part, in body axes. A flying piece (DebS) is drawn around its middle
  struct Info {
    vec3 helm, head, tail;
    float helmR, helmTilt, floorY, roofY;
    mat4 plate[2];
    int plateOn[2];
  } info[VK_N];
  int wheels[VK_N] = {};  // wheels: how many designs a kind comes with
  static void wheelsFor(int k, std::vector<int> &w);
  void init();
  static Mesh printed(Mesh a, bool across, vec4 uv);
  static Mesh burnt(Mesh a);
  static Mesh road(Mesh a, float r);
  static Skel sit(const Info &f, vec3 hip, float steer, bool ride);
  static Look crewLook(uint32_t gen, int driver);
  // Where a wheel hangs: its hub in body axes.
  static vec3 hub(int k, int i, float susp) { return wheelHub(k, i, susp, nullptr); }
};

inline CarArt carArt;
