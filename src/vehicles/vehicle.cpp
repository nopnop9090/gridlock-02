// GRIDLOCK '02 - a vehicle: state, soft body, snapshot
#include "vehicles/vehicle.h"

#include <cstdio>
#include <cstring>

#include "core/math.h"
#include "render/mesh.h"
#include "vehicles/specs.h"

int DentPool::put(const vec3 *s) {
  int i = at;
  at = (at + 1) % N;
  puts++;
  memcpy(d[i].d, s, sizeof(Dent));
  return i;
}

// ---- the soft body: LX x LY x LZ nodes spread over the body box; d is how far each has moved, in the body frame ----
vec3 latticeAt(const VehSpec &s, const vec3 *d, vec3 p) {  // displacement at a point of the undeformed body; the vertex shader does the same
  float x = clampf((p.x / s.half.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f), y = clampf(((p.y - s.cy) / s.half.y * .5f + .5f) * (LY - 1), 0, LY - 1.001f),
        z = clampf((p.z / s.half.z * .5f + .5f) * (LZ - 1), 0, LZ - 1.001f);
  int i = (int)x, j = (int)y, k = (int)z;
  x -= i;
  y -= j;
  z -= k;
  vec3 o{0, 0, 0};
  for (int c = 0; c < 8; c++) {
    int a = c & 1, b = c >> 1 & 1, e = c >> 2;
    o += d[((i + a) * LY + j + b) * LZ + k + e] * ((a ? x : 1 - x) * (b ? y : 1 - y) * (e ? z : 1 - z));
  }
  return o;
}

vec3 wheelHub(int kind, int w, float susp, const vec3 *d) {
  const VehSpec &s = VEH[kind];
  vec3 h{w < 2 ? s.axF : s.axR, s.wheelR, w & 1 ? s.track : -s.track};
  if (d) {
    vec3 b = latticeAt(s, d, h);
    h += vec3{b.x * .8f, b.y * .3f, b.z * .8f};
  }
  h.y += (susp - SUSP_REST) * suspTravel(kind);
  return h;
}

void wheelBend(int kind, int w, const vec3 *d, float &toe,
               float &camber) {  // toe turns the wheel about its upright (positive to the right), camber leans its top towards +z
  const VehSpec &s = VEH[kind];
  vec3 h{w < 2 ? s.axF : s.axR, s.wheelR, w & 1 ? s.track : -s.track};
  auto z = [&](float x, float y) { return latticeAt(s, d, {h.x + x, h.y + y, h.z}).z; };
  toe = clampf((z(.5f, 0) - z(-.5f, 0)) * .9f, -.32f, .32f);
  camber = clampf((z(0, .5f) - z(0, 0)) * 1.1f, -.42f, .42f);
}
