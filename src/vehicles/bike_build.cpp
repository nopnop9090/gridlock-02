// GRIDLOCK '02 - motorcycles and the BMX: frames and parts
#include "vehicles/bike_build.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"

BikeRig::BikeRig(const VehS &o) {
  g = &BIKE[bikeIdx(o.kind)];
  s = &VEH[o.kind];
  const vec3 Z{0, 0, 1}, X{1, 0, 0};
  axis = {-sinf(g->rake), cosf(g->rake), 0};
  base = {o.p, o.q};
  if (o.ex[BX_KICK] > 0) base = base.turn({0, 0, 0}, qaxis(X, -.19f * o.ex[BX_KICK]));
  if (float t = o.ex[BX_TABLE]; t != 0) base = base.turn({.05f, .80f, 0}, qmul(qaxis({0, 1, 0}, .35f * t), qaxis(X, 1.25f * t)));
  body = base.turn(g->head, qaxis(axis, o.ex[BX_WHIP]));
  bars = base.turn(g->head, qaxis(axis, -(o.steer + o.ex[BX_BARS])));
  legs = bars.shift(axis * ((o.susp[0] - BIKE_SAG) * g->susF));
  vec3 af{s->axF, s->wheelR, 0}, ar{s->axR, s->wheelR, 0};
  wheelF = legs.turn(af, qaxis(Z, -fmodf(o.spinF, TAU)));
  arm = body.turn(g->pivot, qaxis(Z, -(o.susp[2] - BIKE_SAG) * g->susR / std::max(.2f, g->pivot.x - s->axR)));
  wheelR = arm.turn(ar, qaxis(Z, -fmodf(o.spinR, TAU)));
  crank = body.turn(g->bb, qaxis(Z, -o.ex[BX_CRANK]));
}

vec3 BikeRig::grip(int right) const {
  vec3 a = g->grip;
  if (!right) a.z = -a.z;
  return bars.at(a);
}

vec3 BikeRig::foot(int right) const {
  if (g->crankR > 0) return pedal(right);
  vec3 a = g->foot;
  if (!right) a.z = -a.z;
  return body.at(a);
}

// Surface of revolution about the z axis through c. pr is (radius, z); walking from +z to -z over the outside gives outward normals.
void BikeKit::rev(vec3 c, const std::vector<vec2> &pr, int seg) {
  int k = (int)pr.size() - 1;
  std::vector<vec2> nm(k);
  for (int i = 0; i < k; i++) {
    vec2 t = norm(pr[i + 1] - pr[i]);
    nm[i] = {-t.y, t.x};
  }
  for (int i = 0; i < k; i++) {
    vec2 a = nm[i], b = nm[i];
    if (i && dot(nm[i - 1], a) > .55f) a = norm(nm[i - 1] + a);
    if (i + 1 < k && dot(nm[i + 1], b) > .55f) b = norm(nm[i + 1] + b);
    uint32_t base = 0;
    for (int j = 0; j <= seg; j++) {
      float t = TAU * j / seg, x = cosf(t), y = sinf(t);
      uint32_t v = m.vert(c + vec3{x * pr[i].x, y * pr[i].x, pr[i].y}, {x * a.x, y * a.x, a.y}, {t * pr[i].x, pr[i].y});
      m.vert(c + vec3{x * pr[i + 1].x, y * pr[i + 1].x, pr[i + 1].y}, {x * b.x, y * b.x, b.y}, {t * pr[i].x, pr[i + 1].y});
      if (!j) base = v;
    }
    for (int j = 0; j < seg; j++) {
      uint32_t v = base + j * 2;
      m.tri(v, v + 1, v + 3);
      m.tri(v, v + 3, v + 2);
    }
  }
}

// Bent tube through p, smoothed; the radius runs from r0 to r1.
void BikeKit::pipe(const std::vector<vec3> &p, float r0, float r1, int seg, int sub, bool caps) {
  std::vector<vec3> c;
  int k = (int)p.size();
  if (k == 2 || q == 0) sub = 1;
  auto P = [&](int i) { return p[std::max(0, std::min(k - 1, i))]; };
  for (int i = 0; i + 1 < k; i++)
    for (int s = 0; s < sub; s++) {
      float t = (float)s / sub, t2 = t * t, t3 = t2 * t;
      c.push_back((P(i) * 2.f + (P(i + 1) - P(i - 1)) * t + (P(i - 1) * 2.f - P(i) * 5.f + P(i + 1) * 4.f - P(i + 2)) * t2 +
                   (P(i) * 3.f - P(i - 1) - P(i + 1) * 3.f + P(i + 2)) * t3) *
                  .5f);
    }
  c.push_back(p.back());
  int N = (int)c.size();
  vec3 d = norm(c[1] - c[0]), u = norm(cross(d, fabsf(d.y) < .9f ? vec3{0, 1, 0} : vec3{1, 0, 0}));
  uint32_t base = 0;
  for (int i = 0; i < N; i++) {
    vec3 e = norm(c[std::min(N - 1, i + 1)] - c[std::max(0, i - 1)]);
    u = norm(projPlane(u, e));
    vec3 w = cross(e, u);
    float r = lerp(r0, r1, (float)i / (N - 1));
    for (int j = 0; j <= seg; j++) {
      float t = TAU * j / seg;
      vec3 nn = u * cosf(t) + w * sinf(t);
      uint32_t v = m.vert(c[i] + nn * r, nn, {t * r, 0});
      if (!i && !j) base = v;
    }
  }
  for (int i = 0; i + 1 < N; i++)
    for (int j = 0; j < seg; j++) {
      uint32_t v = base + i * (seg + 1) + j;
      m.tri(v, v + 1, v + seg + 2);
      m.tri(v, v + seg + 2, v + seg + 1);
    }
  if (caps && q)
    for (int e = 0; e < 2; e++) {
      vec3 o = e ? c[N - 1] : c[0], nn = e ? norm(c[N - 1] - c[N - 2]) : norm(c[0] - c[1]);
      uint32_t v0 = m.vert(o, nn, {0, 0});
      for (int j = 0; j <= seg; j++) {
        uint32_t v = base + (e ? (N - 1) * (seg + 1) : 0) + j;
        Vtx x = m.out->v[v];
        x.n = norm(xdir(m.X, nn));
        m.out->v.push_back(x);
      }
      for (int j = 0; j < seg; j++) m.tri(v0, v0 + 1 + j, v0 + 2 + j);
    }
}

// Closed body lofted along x, tail first: each ring is (x, y, half width, half height).
void BikeKit::hull(const std::vector<vec4> &r, int seg, float pw, float z) {
  if (r[0].x > r.back().x) return hull({r.rbegin(), r.rend()}, seg, pw, z);
  std::vector<Ring> g;
  for (auto &k : r) g.push_back({{k.x, k.y, z}, {0, 0, k.z}, {0, k.w, 0}, m.st.col, m.st.mat, m.st.rough});
  float e = m.st.param, s = m.st.emis;
  m.loft(g.data(), (int)g.size(), n(seg), true, pw);
  m.st.param = e;
  m.st.emis = s;
}

// A print wrapped onto both sides of a hull: rear and front are the ends of its centre line, h its half height. Lettering reads left to right from either
// side; flip mirrors the picture instead.
void BikeKit::decal(const std::vector<vec4> &r, float pw, vec2 rear, vec2 front, float h, vec4 uv, bool flip) {
  if (!q) return;
  m.st = S(0xffffff, M_SIGN, .3f);
  const int N = q == 2 ? 14 : 6, M = 6;
  for (float z : {-1.f, 1.f}) {
    uint32_t base = (uint32_t)m.out->v.size();
    for (int i = 0; i <= N; i++)
      for (int j = 0; j <= M; j++) {
        float a = (float)i / N, b = (float)j / M, x = lerp(rear.x, front.x, a), y = lerp(rear.y, front.y, a) + (b * 2 - 1) * h;
        size_t k = 0;
        while (k + 2 < r.size() && (r[k + 1].x - x) * (r[0].x - x) > 0) k++;
        float w = sat((x - r[k].x) / (r[k + 1].x - r[k].x));
        vec4 g{x, lerp(r[k].y, r[k + 1].y, w), lerp(r[k].z, r[k + 1].z, w), lerp(r[k].w, r[k + 1].w, w)};
        float sn = clampf((y - g.y) / g.w, -.96f, .96f), c = sqrtf(1 - powf(fabsf(sn), 2 / pw));
        m.vert({x, y, z * (g.z * powf(c, pw) + .0022f)}, norm(vec3{0, sn * 1.1f, z * (.25f + c)}),
               {lerp(uv.x, uv.z, z > 0 || flip ? a : 1 - a), lerp(uv.y, uv.w, b)});
      }
    for (int i = 0; i < N; i++)
      for (int j = 0; j < M; j++) {
        uint32_t v = base + i * (M + 1) + j;
        m.tri(v, v + 1, v + M + 2);
        m.tri(v, v + M + 2, v + M + 1);
      }
  }
}

void BikeKit::rbox(vec3 c, vec3 h, float r, float pitch) {
  mat4 X = m.X;
  m.X = X * mTrans(c) * mQuat(qaxis({0, 0, 1}, pitch));
  if (q == 2)
    m.roundBox({0, 0, 0}, h, r);
  else
    m.box({0, 0, 0}, h);
  m.X = X;
}

void BikeKit::sticker(vec3 a, vec3 r, vec3 u, vec4 uv, vec3 tint) {
  if (!q) return;
  m.st = S(tint, M_SIGN, .4f);
  m.quadUV(a, a + r, a + r + u, a + u, uv);
}

// ---- wheels, built round the origin with the axle along z -------------------
void BikeKit::tyre(vec3 c, float r, float hw, float rim, bool wall) {
  std::vector<vec2> p;
  int k = q == 2 ? 9 : q ? 6 : 4;
  float mid = (r + rim) * .5f + (r - rim) * .06f, a0 = 2.15f;
  for (int i = 0; i <= k; i++) {
    float a = lerp(a0, -a0, (float)i / k);
    p.push_back({mid + (r - mid) * cosf(a), hw * sinf(a) * (fabsf(a) > PI / 2 ? .96f : 1.f)});
  }
  rubber();
  int sg = q == 2 ? 38 : q ? 20 : 12;
  rev(c, p, sg);
  if (wall && q) {
    st(0xb98e58, M_RUBBER, .8f);
    for (float s : {1.f, -1.f})
      rev(c,
          s > 0 ? std::vector<vec2>{{rim + .002f, hw * .80f}, {rim + (r - rim) * .52f, hw * 1.015f}}
                : std::vector<vec2>{{rim + (r - rim) * .52f, -hw * 1.015f}, {rim + .002f, -hw * .80f}},
          sg);
  }
}

void BikeKit::rimRing(vec3 c, float r, float hw) {
  int sg = q == 2 ? 34 : q ? 18 : 10;
  float t = q ? .012f : .010f;
  rev(c, {{r - t * 1.3f, hw * .55f}, {r - t * .5f, hw * .86f}, {r + t * .45f, hw * .90f}, {r + t * .45f, hw * .62f}}, sg);
  rev(c,
      {{r + t * .45f, -hw * .62f},
       {r + t * .45f, -hw * .90f},
       {r - t * .5f, -hw * .86f},
       {r - t * 1.3f, -hw * .55f},
       {r - t * 1.6f, 0},
       {r - t * 1.3f, hw * .55f}},
      sg);
}

void BikeKit::disc(vec3 c, float r, float r0, unsigned carrier) {  // drilled brake disc on a spider
  steel();
  rev(c, {{r0, .0025f}, {r, .0025f}, {r, -.0025f}, {r0, -.0025f}, {r0, .0025f}}, n(40));
  if (q < 2) return;
  m.st = S(0x202225, M_PLAIN, .6f);
  for (int k = 0; k < 24; k++) {
    float a = TAU * k / 24, rr = lerp(r0, r, k & 1 ? .32f : .70f);
    vec3 o = c + vec3{cosf(a) * rr, sinf(a) * rr, 0}, u = vec3{cosf(a), sinf(a), 0} * .0052f, w{-u.y, u.x, 0};
    for (float z : {.0029f, -.0029f}) {
      vec3 e = o + vec3{0, 0, z}, w2 = w * sgn(z);
      m.quad(e - u, e - w2, e + u, e + w2);
    }
  }
  st(carrier, M_METAL, .35f, .7f);
  for (int k = 0; k < 6; k++) {
    float a = TAU * k / 6;
    vec3 d{cosf(a), sinf(a), 0};
    m.cyl(c + d * .03f, c + d * (r0 + .006f), .0062f, .005f, 5);
  }
}

void BikeKit::cast(vec3 c, float r, float hw, unsigned col, int spokes) {  // cast alloy wheel with paired spokes
  st(col, M_METAL, .30f, .55f);
  rimRing(c, r, hw);
  rev(c, {{.0f, hw * .62f}, {.034f, hw * .62f}, {.040f, hw * .42f}, {.040f, -hw * .42f}, {.034f, -hw * .62f}, {0, -hw * .62f}}, n(18));
  if (!q) {
    rev(c, {{0, .006f}, {r, .006f}, {r, -.006f}, {0, -.006f}}, 10);
    return;
  }
  for (int k = 0; k < spokes; k++) {
    float a = TAU * k / spokes;
    for (float s : {-1.f, 1.f}) {
      float a0 = a + s * .10f, a1 = a + s * .19f;
      vec3 d0{cosf(a0), sinf(a0), 0}, d1{cosf(a1), sinf(a1), 0}, p0 = c + d0 * .030f, p1 = c + d1 * (r - .008f), t = norm(p1 - p0), w = cross({0, 0, 1}, t);
      Ring g[] = {{p0, w * .013f, {0, 0, hw * .42f}, m.st.col, M_METAL, .3f},
                  {lerp(p0, p1, .5f), w * .0085f, {0, 0, hw * .26f}, m.st.col, M_METAL, .3f},
                  {p1, w * .012f, {0, 0, hw * .46f}, m.st.col, M_METAL, .3f}};
      m.loft(g, 3, q == 2 ? 8 : 5, false, .55f);
      m.st.param = .55f;
    }
  }
}

void BikeKit::wire(vec3 c, float r, float hw, int spokes, float hub, float hubW) {  // laced spokes between two hub flanges and the rim
  chrome();
  rimRing(c, r, hw);
  steel();
  rev(c,
      {{0, hubW + .012f},
       {.008f, hubW + .012f},
       {.010f, hubW},
       {hub, hubW},
       {hub, hubW - .005f},
       {hub * .55f, hubW - .010f},
       {hub * .55f, -hubW + .010f},
       {hub, -hubW + .005f},
       {hub, -hubW},
       {.010f, -hubW},
       {.008f, -hubW - .012f},
       {0, -hubW - .012f}},
      n(16));
  int k0 = q == 2 ? 1 : q ? 2 : 5;
  m.st = S(0xc9cdd1, M_METAL, .25f, 0, .9f);
  if (!q) spokes = 20;
  for (int k = 0; k < spokes; k += k0) {
    float a = TAU * k / spokes, off = (k / 2 & 1 ? 1.f : -1.f) * .62f, s = k & 1 ? 1.f : -1.f;
    vec3 p0 = c + vec3{cosf(a + off) * hub * .92f, sinf(a + off) * hub * .92f, s * (hubW - .003f)},
         p1 = c + vec3{cosf(a) * (r - .006f), sinf(a) * (r - .006f), s * hw * .12f};
    m.cyl(p0, p1, .0016f * (q == 2 ? 1.f : 1.7f), .0016f * (q == 2 ? 1.f : 1.7f), q == 2 ? 4 : 3, false);
  }
}

void BikeKit::chain(vec3 a, float ra, vec3 b, float rb, float z) {  // both runs between two sprockets
  dark();
  vec3 d = norm(b - a);
  vec3 u{-d.y, d.x, 0};
  for (float s : {1.f, -1.f}) {
    vec3 p = a + u * (ra * s), e = b + u * (rb * s);
    p.z = e.z = z;
    mat4 X = m.X;
    vec3 w = e - p;
    float L = len(w);
    m.X = X * mTrans((p + e) * .5f) * mQuat(qbasis(w, {0, 1, 0}));
    m.box({0, 0, 0}, {L * .5f, .0055f, .0045f});
    if (q == 2) {
      steel();
      int k = (int)(L / .030f);
      for (int i = 0; i < k; i++) m.box({-L * .5f + (i + .5f) * L / k, 0, 0}, {.0065f, .0062f, .0052f});
      dark();
    }
    m.X = X;
  }
}

void BikeKit::sprocket(vec3 c, float r, int teeth, unsigned col) {
  st(col, M_METAL, .35f, .75f);
  rev(c, {{r * .30f, .0022f}, {r, .0022f}, {r, -.0022f}, {r * .30f, -.0022f}}, q == 2 ? teeth : n(24));
  if (q < 2) return;
  for (int k = 0; k < teeth; k++) {
    float a = TAU * k / teeth;
    vec3 d{cosf(a), sinf(a), 0};
    m.cyl(c + d * (r - .002f), c + d * (r + .006f), .0032f, .0010f, 4, false);
  }
  dark();
  for (int k = 0; k < 5; k++) {
    float a = TAU * k / 5;
    vec3 o = c + vec3{cosf(a) * r * .66f, sinf(a) * r * .66f, 0};
    m.cyl(o - vec3{0, 0, .003f}, o + vec3{0, 0, .003f}, r * .15f, r * .15f, 9);
  }
}

void BikeKit::lever(vec3 g, float s, float rx) {  // brake or clutch lever in front of a grip
  if (!q) return;
  steel();
  pipe({g + vec3{.022f, -.004f, -s * .075f}, g + vec3{.058f, -.010f, -s * .035f}, g + vec3{.062f, -.014f, s * .030f}, g + vec3{.056f, -.014f, s * .075f}},
       .0052f, .0040f, 6, 4);
  dark();
  m.cyl(g + vec3{0, 0, -s * .100f}, g + vec3{0, 0, -s * .070f}, rx + .008f, rx + .008f, n(10));
}

void BikeKit::mirror(vec3 a, vec3 c, float w, float h, bool round) {
  if (!q) return;
  dark();
  pipe({a, lerp(a, c, .55f) + vec3{0, .012f, 0}, c}, .0055f, .0045f, 6, 4);
  plastic();
  mat4 X = m.X;
  m.X = X * mTrans(c) * mQuat(qaxis({0, 1, 0}, c.z > 0 ? -.16f : .16f));
  if (round)
    m.cyl({.012f, 0, 0}, {-.012f, 0, 0}, w * .8f, w, n(16));
  else {
    Ring g[] = {{{.030f, 0, 0}, {0, 0, w * .55f}, {0, h * .55f, 0}, m.st.col, M_PLAIN, .4f},
                {{.008f, 0, 0}, {0, 0, w}, {0, h, 0}, m.st.col, M_PLAIN, .4f},
                {{-.012f, 0, 0}, {0, 0, w}, {0, h, 0}, m.st.col, M_PLAIN, .4f}};
    m.loft(g, 3, n(14), true, .6f);
  }
  m.st = S(0xb9c4cc, M_METAL, .04f, 0, 1);
  if (round)
    m.cyl({-.0125f, 0, 0}, {-.0135f, 0, 0}, w * .88f, w * .88f, n(16));
  else
    m.box({-.0125f, 0, 0}, {.0012f, h * .74f, w * .80f});
  m.X = X;
}

void BikeKit::blinker(vec3 a, vec3 c) {
  if (!q) return;
  dark();
  m.cyl(a, c, .005f, .005f, 5);
  m.st = S(0xf08a1c, M_PLAIN, .25f, .12f);
  m.ball(c, {.020f, .015f, .013f}, n(10), n(7));
}

void BikeKit::plate(vec3 c, float tilt) {
  if (!q) return;
  mat4 X = m.X;
  m.X = X * mTrans(c) * mQuat(qaxis({0, 0, 1}, tilt));
  dark();
  m.box({.004f, 0, 0}, {.002f, .055f, .094f});
  m.st = S(0xffffff, M_SIGN, .45f);
  m.quadUV({0, -.050f, -.089f}, {0, -.050f, .089f}, {0, .050f, .089f}, {0, .050f, -.089f}, tPlate);
  m.X = X;
}
