// GRIDLOCK '02 - where the big things lie: bridge, ramps, cliff
#include "map/layout.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

#include "core/math.h"

Tracer &Tracer::run(float L, float step) {
  int n = std::max(1, (int)(L / step));
  for (int i = 0; i < n; i++) {
    at = at + vec2{cosf(dir), sinf(dir)} * (L / n);
    p.push_back({at.x, 0, at.y});
  }
  return *this;
}

Tracer &Tracer::turn(float ang, float r, float step) {
  int n = std::max(2, (int)(fabsf(ang) * r / step));
  for (int i = 0; i < n; i++) {
    float a = ang / n;
    dir += a * .5f;
    at = at + vec2{cosf(dir), sinf(dir)} * (2 * r * sinf(fabsf(a) * .5f));
    dir += a * .5f;
    p.push_back({at.x, 0, at.y});
  }
  return *this;
}

std::vector<vec3> Tracer::climb(float y0, float y1, const std::function<float(vec3, float)> &pitch) {
  std::vector<float> h(p.size(), 0);
  float s = 0;
  for (size_t i = 1; i < p.size(); i++) {
    float L = len(p[i] - p[i - 1]);
    s += L;
    h[i] = h[i - 1] + L * pitch((p[i] + p[i - 1]) * .5f, s);
  }
  for (size_t i = 0; i < p.size(); i++) p[i].y = y0 + (y1 - y0) * h[i] / h.back();
  return p;
}

// The road down the face of the Palisades: out of Pershing Road, a long leg north, two hairpins, and into River Road.
const std::vector<vec3> &cliffRoad() {
  static const std::vector<vec3> p = [] {
    Tracer t({-1420, 200}, 0);
    t.run(30).turn(-PI / 2, 24).run(124).turn(PI, 12, 2).run(98).turn(-PI, 12, 2).run(172).turn(PI / 2, 18);
    t.p.back() = {-1300, 0, -40};
    return t.climb(NJ_Y, NJ_LOW, [](vec3 q, float) {
      bool hair = q.z < 54 && q.x < -1341, hair2 = q.z > 148 && q.x > -1343 && q.x < -1317;
      return q.x < -1376 ? 0.f : hair || hair2 ? .040f : q.x < -1330 ? .104f * smooth(200, 180, q.z) + .02f : q.z > 10 ? .070f : q.z > -10 ? .03f : 0.f;
    });
  }();
  return p;
}

const std::vector<vec3> &rampUp() {  // 12th Avenue to the fork
  static const std::vector<vec3> p = [] {
    Tracer t({RAMP_FOOT.x, RAMP_FOOT.z}, PI);
    t.run(30).turn(PI / 2, 26).run(RAMP_FOOT.z - 26 - RAMP_FORK.z);
    return t.climb(0, RAMP_FORK.y, [](vec3 q, float s) { return smooth(26, 50, s) * smooth(RAMP_FORK.z + 12, RAMP_FORK.z + 38, q.z); });
  }();
  return p;
}

std::vector<vec3> bend(vec2 a, vec2 ta, vec2 tb, vec2 b) {
  std::vector<vec3> o;
  for (int i = 0; i <= 34; i++) {
    float t = i / 34.f, u = 1 - t;
    vec2 q = a * (u * u * u) + ta * (3 * u * u * t) + tb * (3 * u * t * t) + b * (t * t * t);
    o.push_back({q.x, 0, q.y});
  }
  return o;
}  // a smooth curve between two headings

// Gives a ramp its heights: it lies on the deck while within the bridge's width, and climbs evenly from there to height y, which it keeps for the last `level`
// metres.
std::vector<vec3> hang(std::vector<vec3> v, float y, float level) {
  const float R_ = BR_HW + 4;
  bool front = fabsf(v[0].z - BR_Z) < R_;
  if (!front) std::reverse(v.begin(), v.end());
  std::vector<float> d(v.size(), 0);
  size_t k = 0;
  for (size_t i = 1; i < v.size(); i++) {
    d[i] = d[i - 1] + len(flat(v[i] - v[i - 1]));
    if (!k && fabsf(v[i].z - BR_Z) > R_) k = i;
  }
  float y0 = bridgeY(v[k].x), L = d.back() - d[k] - level;
  for (size_t i = 0; i < v.size(); i++) {
    float t = sat((d[i] - d[k]) / L), e = .10f;
    float s = 1 / (1 - e), c = t < e ? s * t * t / (2 * e) : t > 1 - e ? 1 - s * (1 - t) * (1 - t) / (2 * e) : s * (t - e * .5f);
    v[i].y = i <= k ? bridgeY(v[i].x) : lerp(y0, y, c);
  }
  if (!front) std::reverse(v.begin(), v.end());
  return v;
}

const std::vector<vec3> &rampOn() {  // fork to deck: under it, round, and into the westbound side
  static const std::vector<vec3> p = [] {
    std::vector<vec3> v;
    const float r = 30, z = -782;
    v.push_back({-493, 0, -776});
    for (int i = 0; i < 16; i++) {
      float a = PI / 2 * i / 16;
      v.push_back({-493 - r + r * cosf(a), 0, z - r * sinf(a)});
    }
    auto w = bend({-493 - r, z - r}, {-568, z - r}, {-564, -784}, {BR_JOIN.x, BR_JOIN.z});
    v.insert(v.end(), w.begin(), w.end());
    v = hang(v, RAMP_FORK.y, 0);
    std::vector<vec3> o;
    for (int i = 0; i < 28; i++) o.push_back({-493, RAMP_FORK.y, lerp(RAMP_FORK.z, -776, i / 28.f)});
    o.insert(o.end(), v.begin(), v.end());
    return o;
  }();
  return p;
}

float landNoise(float x, float z) {  // smooth value noise, one bump per unit, 0..1
  int i = (int)floorf(x), j = (int)floorf(z);
  float u = x - i, v = z - j;
  u = u * u * (3 - 2 * u);
  v = v * v * (3 - 2 * v);
  auto h = [](int a, int b) {
    uint32_t q = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u;
    q = (q ^ (q >> 13)) * 1274126177u;
    return ((q ^ (q >> 16)) & 0xffff) / 65535.f;
  };
  return lerp(lerp(h(i, j), h(i + 1, j), u), lerp(h(i, j + 1), h(i + 1, j + 1), u), v);
}
