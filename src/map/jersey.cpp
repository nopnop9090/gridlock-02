// GRIDLOCK '02 - the lie of the land in New Jersey
#include "map/jersey.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/math.h"
#include "map/layout.h"

const Course &njCourse() {
  static const Course c = [] {
    Course c;
    Tracer t({-1770, 700}, 0);  // start straight along the south wall, then switchbacks north and home down the west side
    t.run(120, .5f)
        .turn(-PI, 17, .5f)
        .run(96, .5f)
        .turn(PI, 16, .5f)
        .run(112, .5f)
        .turn(-PI, 17, .5f)
        .run(92, .5f)
        .turn(PI, 16, .5f)
        .run(96, .5f)
        .turn(-PI / 2, 15, .5f)
        .run(16, .5f)
        .turn(-PI / 2, 15, .5f)
        .run(137, .5f)
        .turn(-PI / 2, 15, .5f);
    float gap = t.at.y;
    t.run(std::max(1.f, 685 - gap), .5f).turn(-PI / 2, 15, .5f);
    c.p = t.p;
    c.len = c.p.size() * .5f;
    auto bump = [&](float s0, float up, float top, float down, float h, float dy = 0) {
      for (size_t i = 0; i < c.p.size(); i++) {
        float s = i * .5f - s0;
        if (s < 0 || s > up + top + down) continue;
        c.p[i].y += (s < up ? h * powf(s / up, 1.35f) : s < up + top ? h : h * (1 - smooth(0, 1, (s - up - top) / down))) + (s > up && s < up + top ? dy : 0);
      }
    };
    bump(34, 11, 9, 13, 2.6f);
    bump(74, 9, .5f, 6, 2.2f);
    bump(92, 6, .5f, 11, 2.0f);                                       // tabletop, then a double
    for (int k = 0; k < 11; k++) bump(196 + k * 6.f, 3, 0, 3, .75f);  // whoops
    bump(322, 12, 14, 14, 3.4f);
    bump(372, 8, .5f, 6, 1.9f);
    for (int k = 0; k < 3; k++) bump(492 + k * 19.f, 7, 1, 8, 1.6f);
    bump(640, 13, 10, 15, 3.8f);
    bump(700, 8, .5f, 7, 1.7f);
    bump(800, 9, .5f, 7, 2.4f);
    bump(819, 7, .5f, 12, 2.2f);
    for (int k = 0; k < 7; k++) bump(852 + k * 6.f, 3, 0, 3, .7f);
    for (float g = 6; g < c.len; g += 62) {
      vec3 q = c.p[(size_t)(g * 2)];
      c.gate.push_back({q.x, q.z});
    }
    return c;
  }();
  return c;
}

float NjLand::tri(const std::vector<float> &g, int nx, int nz, float u, float v) {
  int i = std::max(0, std::min(nx - 2, (int)floorf(u))), j = std::max(0, std::min(nz - 2, (int)floorf(v)));
  u = sat(u - i);
  v = sat(v - j);
  float a = g[j * nx + i], b = g[j * nx + i + 1], c = g[(j + 1) * nx + i], d = g[(j + 1) * nx + i + 1];
  return u > v ? a + (b - a) * u + (d - b) * v : a + (d - c) * u + (c - a) * v;
}

float NjLand::talus(float x, float z) {
  float t = x - brink(z);
  if (t <= 0) return NJ_Y;
  float T = talusTop(z);
  if (t < 3) return lerp(NJ_Y, T, t / 3);
  float q = sat((t - 3) / (T * 1.35f));
  return NJ_LOW + (T - NJ_LOW) * powf(1 - q, 1.25f) + (1 - q) * sat(q * 8) * 2.2f * (landNoise(x * .22f, z * .22f) - .4f);
}

NjLand::NjLand() {
  const auto &r = cliffRoad();
  size_t n = r.size(), h1 = 0, h2 = 0;
  for (size_t i = 0; i < n; i++) {
    if (r[i].x < -1340 && r[i].z < r[h1].z) h1 = i;
    if (r[i].x > -1343 && r[i].x < -1317 && r[i].z > r[h2].z - (r[h2].x < -1343 ? 1e4f : 0)) h2 = i;
  }
  const float S0 = NJ_HW + 1.7f;  // the level shelf the road needs
  cliff.resize(CX * CZ);
  for (int j = 0; j < CZ; j++)
    for (int i = 0; i < CX; i++) {
      float x = CX0 + i * 2, z = CZ0 + j * 2, y = talus(x, z);
      if (z > -80 && z < 230 && x > brink(z)) {
        float W = 1 / 36.f, H = y * W;
        size_t cut[4] = {0, h1, h2, n - 1};
        for (int k = 0; k < 3; k++) {
          float bd = 1e9f, by = 0;
          for (size_t q = cut[k]; q < cut[k + 1]; q++) {
            vec3 a = r[q], e = r[q + 1] - a;
            float L2 = e.x * e.x + e.z * e.z;
            if (L2 < 1e-6f) continue;
            float t = sat(((x - a.x) * e.x + (z - a.z) * e.z) / L2), dx = x - a.x - e.x * t, dz = z - a.z - e.z * t, d = dx * dx + dz * dz;
            if (d < bd) {
              bd = d;
              by = a.y + e.y * t;
            }
          }
          float d = std::max(0.f, sqrtf(bd) - S0), w = sat(1.4f - d / 40) / (d * d + .0004f);
          W += w;
          H += w * by;
        }
        y = H / W;
      }
      if (x > -1308) y = NJ_LOW;
      cliff[j * CX + i] = y;
    }
  pit.resize(PX * PZ);
  rut.resize(PX * PZ);
  std::vector<float> bd(PX * PZ, 1e9f), by(PX * PZ, 0);
  const auto &c = njCourse();
  for (auto &q : c.p) {
    int a = (int)(q.x - PIT_X0), b = (int)(q.z - PIT_Z0);
    for (int j = std::max(0, b - 9); j <= std::min(PZ - 1, b + 10); j++)
      for (int i = std::max(0, a - 9); i <= std::min(PX - 1, a + 10); i++) {
        float dx = PIT_X0 + i - q.x, dz = PIT_Z0 + j - q.z, d = dx * dx + dz * dz;
        if (d < bd[j * PX + i]) {
          bd[j * PX + i] = d;
          by[j * PX + i] = q.y;
        }
      }
  }
  for (int j = 0; j < PZ; j++)
    for (int i = 0; i < PX; i++) {
      float x = PIT_X0 + i, z = PIT_Z0 + j, w = 5 * landNoise(x * .05f, z * .05f),
            e = std::min(std::min(x - PIT_X0, PIT_X1 - x), std::min(z - PIT_Z0, PIT_Z1 - z)) - w;
      auto face = [](float a) { return smooth(0, 2.2f, a); };  // two benches cut into the rock, then the floor
      float d0 = sqrtf(bd[j * PX + i]);
      rut[j * PX + i] = d0;
      float y = NJ_Y - 7 * face(e - 3) - 7 * face(e - 14);
      float rx = x - (PIT_X0 + 12);
      if (fabsf(rx) < 9 && z < PIT_Z0 + 106)
        y = lerp(NJ_Y - 14 * smooth(4, 104, z - PIT_Z0), y, smooth(6, 9, fabsf(rx)));  // the haul road down from the north
      if (e > 17) y += .8f * (landNoise(x * .09f, z * .09f) - .5f) * sat((e - 17) / 6);
      float d = d0;
      if (d < 9) {
        float t = PIT_Y + .1f + by[j * PX + i];
        y = lerp(t, y, smooth(4.6f, 8.6f, d));
      }
      pit[j * PX + i] = y;
    }
  for (size_t k = 0; k + 12 < c.p.size(); k += 2) {  // banked walls on the outside of the bends
    vec3 a = c.p[k + 6] - c.p[k], b = c.p[k + 12] - c.p[k + 6];
    float t = cross(flat(a), flat(b)).y;
    if (fabsf(t) < .5f) continue;
    vec3 q = c.p[k + 6], o = norm(vec3{-a.z, 0, a.x}) * (t > 0 ? 1.f : -1.f);
    for (float s = 2; s < 8.5f; s += .5f)
      for (float f = -1; f <= 1; f += .5f) {
        vec3 g = q + o * s + norm(flat(a)) * f;
        int i = (int)roundf(g.x - PIT_X0), j = (int)roundf(g.z - PIT_Z0);
        if (i < 0 || j < 0 || i >= PX || j >= PZ) continue;
        float h = PIT_Y + .1f + q.y + 2.3f * powf(sat((s - 1.6f) / 4.4f), 1.7f) * smooth(8.5f, 7, s);
        pit[j * PX + i] = std::max(pit[j * PX + i], h);
      }
  }
}

float njY(float x, float z) {
  if (x > NJ_SHORE) return onFill(x, z) ? NJ_LOW : RIVERBED;
  if (x > -1308) return NJ_LOW;
  if (x > NjLand::CX0) return njLand().cliffY(x, z);
  return inPit(x, z) ? njLand().pitY(x, z) : NJ_Y;
}

float parkHill(float x, float z) {
  float e = std::min(std::min(x - PARK_X0, PARK_X1 - x), std::min(PARK_Z1 - z, z - PARK_Z0 + 60));
  if (e <= 0) return 0;
  float f = smooth(0, 42, e), h = 2.3f + 2.0f * sinf(x * .023f + 1.1f) * sinf(z * .027f) + 1.2f * sinf(x * .049f + z * .033f) + .5f * sinf(x * .11f - z * .09f);
  float d = len(vec2{x, z} - POND);
  return lerp(CURB, h, f) * smooth(POND_R * .8f, POND_R + 26, d) - 1.6f * smooth(POND_R + 2, POND_R - 14, d);
}
