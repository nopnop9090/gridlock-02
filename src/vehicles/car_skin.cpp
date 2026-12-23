// GRIDLOCK '02 - skins, pens and cuts: what car bodies are drawn with
#include "vehicles/car_skin.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"

// ---- vehicle bodies ---------------------------------------------------------
float spl(const Tab &t, float x) {  // smooth lookup in a table sorted by x; never overshoots its points
  int n = (int)t.size();
  if (x <= t[0].x) return t[0].y;
  if (x >= t[n - 1].x) return t[n - 1].y;
  int i = 1;
  while (t[i].x < x) i++;
  auto sl = [&](int k) { return (t[k + 1].y - t[k].y) / (t[k + 1].x - t[k].x); };
  auto tan = [&](int k) {
    if (k == 0) return sl(0);
    if (k == n - 1) return sl(n - 2);
    float a = sl(k - 1), b = sl(k);
    return a * b <= 0 ? 0.f : 2 * a * b / (a + b);
  };
  float h = t[i].x - t[i - 1].x, u = (x - t[i - 1].x) / h, u2 = u * u, u3 = u2 * u;
  return t[i - 1].y * (2 * u3 - 3 * u2 + 1) + tan(i - 1) * h * (u3 - 2 * u2 + u) + t[i].y * (3 * u2 - 2 * u3) + tan(i) * h * (u3 - u2);
}

Cuts cuts(float a, float b, float step,
          std::initializer_list<float> ex) {  // evenly spaced from a to b, passing exactly through every extra value inside
  Cuts k{a};
  for (float e : ex)
    if ((e - a) * (e - b) < 0) k.push_back(e);
  k.push_back(b);
  std::sort(k.begin(), k.end());
  if (a > b) std::reverse(k.begin(), k.end());
  Cuts o;
  for (size_t i = 0; i + 1 < k.size(); i++) {
    float d = k[i + 1] - k[i];
    if (fabsf(d) < 1e-4f) continue;
    int n = std::max(1, (int)(fabsf(d) / step + .5f));
    for (int j = 0; j < n; j++) o.push_back(k[i] + d * j / n);
  }
  o.push_back(b);
  return o;
}

BodySkin::BodySkin(const CarDef &c) : d(c) {
  const Tab &q = d.plan;
  int m = (int)q.size();
  auto P = [&](int i) { return i < 0 ? vec2{q[-i].x, -q[-i].y} : i >= m ? vec2{q[2 * m - 2 - i].x, -q[2 * m - 2 - i].y} : q[i]; };
  auto T = [&](int i) {
    vec2 a = P(i) - P(i - 1), b = P(i + 1) - P(i);
    float la = len(a), lb = len(b);
    return (a * (lb / la) + b * (la / lb)) * (1 / (la + lb));
  };
  std::vector<vec2> f;
  for (int i = 0; i + 1 < m; i++) {
    vec2 a = P(i), b = P(i + 1);
    float h = len(b - a);
    vec2 ta = T(i) * h, tb = T(i + 1) * h;
    for (int k = 0; k < 24; k++) {
      float u = k / 24.f, u2 = u * u, u3 = u2 * u;
      f.push_back(a * (2 * u3 - 3 * u2 + 1) + ta * (u3 - 2 * u2 + u) + b * (3 * u2 - 2 * u3) + tb * (u3 - u2));
    }
  }
  f.push_back(P(m - 1));
  std::vector<float> s{0};
  for (size_t i = 1; i < f.size(); i++) s.push_back(s.back() + len(f[i] - f[i - 1]));
  L = s.back();
  size_t j = 1;
  for (int i = 0; i <= N; i++) {
    float u = L * i / N;
    while (j + 1 < f.size() && s[j] < u) j++;
    p[i] = f[j - 1] + (f[j] - f[j - 1]) * sat((u - s[j - 1]) / (s[j] - s[j - 1]));
  }
  for (int i = 0; i <= N; i++) {
    vec2 a = i ? p[i - 1] : vec2{p[1].x, -p[1].y}, b = i < N ? p[i + 1] : vec2{p[N - 1].x, -p[N - 1].y}, t = norm(b - a);
    n[i] = {t.y, -t.x};
  }
  for (int i = 0; i <= N; i++) rim[i] = lip(L * i / N, 0);
}

vec2 BodySkin::at(const vec2 *a, float u) const {
  if (u < 0 || u > L) {
    vec2 q = at(a, clampf(u < 0 ? -u : 2 * L - u, 0, L));
    return {q.x, -q.y};
  }
  float f = u / L * N;
  int i = std::min(N - 1, (int)f);
  f -= i;
  return a[i] * (1 - f) + a[i + 1] * f;
}

float BodySkin::ins(float u, float y) const {
  vec2 o = at(p, u);
  float nx = at(n, u).x, f = smooth(.20f, .92f, nx), r = smooth(.20f, .92f, -nx),
        i = spl(d.side, y) * (1 - f - r) + (f > 0 ? spl(d.nose, y) * f : 0) + (r > 0 ? spl(d.tail, y) * r : 0);
  for (float ax : {d.axF, d.axR}) {
    float e = len(vec2{o.x - ax, y - d.wy}) - d.ra;
    if (e < .2f && f + r < .5f && y > d.wy - .1f) i -= d.flare * expf(-std::max(e, 0.f) * std::max(e, 0.f) / .0045f) * smooth(d.wy - .1f, d.wy + .05f, y);
  }
  return i;
}

float BodySkin::uOf(float x) const {
  int a = 0, b = N;
  while (b - a > 1) {
    int c = (a + b) / 2;
    (p[c].x > x ? a : b) = c;
  }
  return L * (a + sat((p[a].x - x) / std::max(1e-5f, p[a].x - p[b].x))) / N;
}

float BodySkin::rimZ(float x) const {
  int a = 0, b = N;
  while (b - a > 1) {
    int c = (a + b) / 2;
    (rim[c].x > x ? a : b) = c;
  }
  return lerp(rim[a].y, rim[b].y, sat((rim[a].x - x) / std::max(1e-5f, rim[a].x - rim[b].x)));
}

// The skin. u runs round the outline; w is the height up to the shoulder, then the way over it and inwards along the top. off lifts the point off the metal.
vec3 BodySkin::tub(float u, float w) const {
  vec2 o = at(p, u), m = at(n, u);
  float ys = sh(u), y1 = ys - d.rs;
  if (w <= y1) {
    vec2 q = o - m * ins(u, w);
    return {q.x, w, q.y};
  }
  float i1 = ins(u, y1), th = (w - y1) / d.rs;
  if (th < PI / 2) {
    vec2 q = o - m * (i1 + d.rs * (1 - cosf(th)));
    return {q.x, y1 + d.rs * sinf(th), q.y};
  }
  vec2 q = o - m * (i1 + d.rs + (w - y1 - d.rs * PI / 2));
  return {q.x, topY(q.x, q.y), q.y};
}

vec3 BodySkin::nrm(float u, float w) const {
  const float e = .006f;
  vec3 a = tub(u + e, w) - tub(u - e, w), b = tub(u, w + e) - tub(u, w - e);
  return norm(cross(b, a));
}

vec3 BodySkin::G(float s, float h) const {
  vec2 a = bez(d.A, h), c = bez(d.C, h);
  float x = lerp(a.x, c.x, s), x0 = lerp(d.A[0].x, d.C[0].x, s), u0 = uOf(x0);
  vec2 b = lip(u0, over(u0));
  float yb = spl(d.sh, x0), yt = lerp(d.A[2].y, d.C[2].y, s) + d.roofUp * 4 * s * (1 - s),
        k = lerp((a.y - d.A[0].y) / (d.A[2].y - d.A[0].y), (c.y - d.C[0].y) / (d.C[2].y - d.C[0].y), s), y = lerp(yb, yt, k),
        z = lerp(b.y, d.roofW - .03f * (2 * s - 1) * (2 * s - 1), k) + d.bulge * 4 * k * (1 - k);
  float H = d.A[2].y - d.A[0].y, e = std::min(std::min((1 - h) * H, s * len0(h) * .75f), (1 - s) * len0(h) * .75f);
  e = sat(1 - e / d.edge);
  z -= d.edge * .8f * (1 - sqrtf(std::max(0.f, 1 - e * e)));
  return {x, y, z};
}

vec3 BodySkin::roof(float s, float b) const {
  vec3 e = G(s, 1);
  float q = 1 - powf(fabsf(b), 2.5f);
  return {e.x + lerp(d.bowT, -d.bowT, s) * q, e.y + d.crown * q, e.z * b};
}

vec3 BodySkin::screen(bool rear, float b, float h) const {  // windshield or rear window
  float s = rear ? 1.f : 0.f;
  vec3 e = G(s, h), e0 = G(s, 0);
  float bow = rear ? -d.bowR : d.bowF, q = 1 - powf(fabsf(b), 2.4f), xb = e0.x + bow * q;
  float k = (e.y - e0.y) / (G(s, 1).y - e0.y);
  return {e.x + lerp(bow, rear ? -d.bowT : d.bowT, k) * q, e.y + lerp(topY(xb, b * e0.z) - topY(e0.x, e0.z), d.crown * q, k), e.z * b};
}

// Turned shape: profile of (radius, distance along the axis).
void Pen::turn(vec3 o, vec3 ax, const Tab &pr, int seg, float a0, float a1) {
  vec3 u = fabsf(ax.y) < .9f ? norm(cross(ax, vec3{0, 1, 0})) : vec3{1, 0, 0}, w = cross(ax, u);
  int n = (int)pr.size();
  uint32_t b = (uint32_t)m.out->v.size();
  for (int j = 0; j < n; j++) {
    vec2 t = pr[std::min(j + 1, n - 1)] - pr[std::max(j - 1, 0)];
    if (len(t) < 1e-6f) t = {0, 1};
    vec2 q = norm(vec2{t.y, -t.x});
    for (int i = 0; i <= seg; i++) {
      float a = lerp(a0, a1, (float)i / seg);
      vec3 r = u * cosf(a) + w * sinf(a);
      m.vert(o + r * pr[j].x + ax * pr[j].y, r * q.x + ax * q.y, {a * pr[j].x, pr[j].y});
    }
  }
  for (int j = 0; j + 1 < n; j++)
    for (int i = 0; i < seg; i++) {
      uint32_t k = b + j * (seg + 1) + i;
      m.tri(k, k + 1, k + seg + 2);
      m.tri(k, k + seg + 2, k + seg + 1);
    }
}

void Pen::turnFlat(vec3 c, vec3 a, vec3 b, int seg) {
  vec3 n = norm(cross(a, b));
  uint32_t k = m.vert(c, n, {0, 0});
  for (int i = 0; i <= seg; i++) {
    float t = TAU * i / seg, x = cosf(t), y = sinf(t);
    m.vert(c + a * (sgn(x) * powf(fabsf(x), .72f)) + b * (sgn(y) * powf(fabsf(y), .72f)), n, {x, y});
  }
  for (int i = 0; i < seg; i++) m.tri(k, k + 1 + i, k + 2 + i);
}  // flat disc with squarish corners

void Pen::bar(vec3 a, vec3 b, float w, float h, vec3 up) {
  vec3 d = b - a;
  mat4 k = m.X;
  m.X = k * mTrans((a + b) * .5f) * mQuat(qbasis(d, up));
  m.box({0, 0, 0}, {len(d) * .5f, h, w});
  m.X = k;
}

void addMesh(Mesh &o, const Mesh &a, bool mirror) {  // append, reflected left to right when asked
  uint32_t b = (uint32_t)o.v.size();
  for (Vtx v : a.v) {
    if (mirror) {
      v.p.z = -v.p.z;
      v.n.z = -v.n.z;
    }
    o.v.push_back(v);
  }
  for (size_t i = 0; i < a.i.size(); i += 3) {
    o.i.push_back(b + a.i[i]);
    o.i.push_back(b + a.i[i + (mirror ? 2 : 1)]);
    o.i.push_back(b + a.i[i + (mirror ? 1 : 2)]);
  }
}
