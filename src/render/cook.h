// GRIDLOCK '02 - sorting a mesh for the GPU, on any thread
#pragma once
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "render/culling.h"

struct Cooked {
  std::vector<GVtx> v;
  std::vector<uint32_t> i;
  std::vector<Chunk> ch;
  std::vector<vec3> wall;
  vec3 lo, hi;
};  // a mesh sorted for the GPU, and the corners of its biggest walls; made on any thread

Cooked cook(const Mesh &m, float grain, bool lod = true);
void brew(const Mesh &m, Cooked &o);

struct InstV {
  float m[12];
  float tint[4];
  float def, pad[3];
};  // one instance as the vertex shader reads it
