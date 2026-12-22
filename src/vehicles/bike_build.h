// GRIDLOCK '02 - motorcycles and the BMX: frames and parts
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"

// ---- motorcycles and the BMX: shape, moving parts and drawing ---------------
// A bike is drawn as a handful of rigid parts. BikeRig works out where each one is from the snapshot alone; the rider's hands and feet use the same numbers.

enum BikePart {
  BP_BODY,
  BP_BARS,
  BP_LEGS,
  BP_ARM,
  BP_WHEEL_F,
  BP_WHEEL_R,
  BP_CRANK,
  BP_PEDAL,
  BP_STAND,
  BP_HEADLAMP,
  BP_TAILLAMP,
  BP_N
};  // LEGS: the half of the fork that slides with the front wheel. ARM: the rear swingarm

enum BikeX {
  BX_BARS,
  BX_WHIP,
  BX_CRANK,
  BX_TABLE,
  BX_POSE,
  BX_CROUCH,
  BX_RISE,
  BX_BACK,
  BX_TUCK,
  BX_KICK,
  BX_N
};  // VehS::ex. BARS, WHIP, CRANK: extra bar, frame and crank angles. TABLE: bike laid flat, -1..1. POSE: how far into pose VehS::pose. CROUCH, RISE (off the
    // seat), BACK (hips over the rear wheel), TUCK, KICK (stand down): 0..1

inline const float BIKE_SAG = .34f;  // share of the suspension used up by standing still

// Fixed points of each bike in its own frame, metres. head and rake give the steering axis; grip and foot are the right-hand ones, straight ahead.
struct BikeGeo {
  vec3 head;
  float rake;
  vec3 grip, foot, pivot, bb;
  float crankR, susF, susR;
};

inline const BikeGeo BIKE[4] = {{{.410f, .880f, 0}, .420f, {.262f, .925f, .275f}, {-.300f, .400f, .185f}, {-.235f, .425f, 0}, {}, 0, .115f, .105f},
                                {{.520f, .860f, 0}, .660f, {.140f, 1.060f, .335f}, {.420f, .330f, .235f}, {-.270f, .300f, 0}, {}, 0, .120f, .080f},
                                {{.310f, .860f, 0}, .450f, {.215f, .985f, .285f}, {.160f, .262f, .135f}, {-.250f, .300f, 0}, {}, 0, .080f, .070f},
                                {{.342f, .640f, 0}, .270f, {.300f, .955f, .315f}, {}, {-.095f, .285f, 0}, {-.095f, .285f, 0}, .172f, .050f, .046f}};

inline int bikeIdx(int kind) { return kind >= VK_SPORTBIKE && kind <= VK_BMX ? kind - VK_SPORTBIKE : 0; }

struct BikeFrame {  // a rigid placement; at() takes points of the straight, unladen bike
  vec3 p;
  quat q;
  vec3 at(vec3 a) const { return p + qrot(q, a); }
  vec3 dir(vec3 a) const { return qrot(q, a); }
  BikeFrame turn(vec3 c, quat r) const {
    quat n = qmul(q, r);
    return {p + qrot(q, c) - qrot(n, c), n};
  }
  BikeFrame shift(vec3 d) const { return {p + qrot(q, d), q}; }
  mat4 mat() const { return mTrans(p) * mQuat(q); }
};

struct BikeRig {
  const BikeGeo *g;
  const VehSpec *s;
  vec3 axis;
  BikeFrame base, body, bars, legs, arm, wheelF, wheelR, crank;  // axis: steering axis, pointing up; base: the bike without tail whips
  explicit BikeRig(const VehS &o);
  vec3 grip(int right) const;
  vec3 pedal(int right) const {
    return crank.at(g->bb + vec3{right ? g->crankR : -g->crankR, 0, right ? .135f : -.135f});
  }  // where the ball of the foot goes on the BMX
  vec3 foot(int right) const;
};

struct BikeKit {  // mesh helpers. q: 2 close up, 1 across the street, 0 far off
  MB m;
  int q;
  BikeKit(Mesh *o, int lod) : m(o), q(lod) {}
  int n(int hi) const { return q == 2 ? hi : q ? std::max(5, hi / 2) : std::max(4, hi / 4); }
  void st(unsigned c, Mat t = M_PLAIN, float r = .5f, float p = 0) { m.st = S(c, t, r, 0, p); }
  void chrome() { st(0xdfe3e6, M_METAL, .14f, 1); }
  void steel() { st(0xa9aeb2, M_METAL, .34f, .85f); }
  void dark() { st(0x2b2d31, M_METAL, .42f, .35f); }
  void rubber() { st(0x17171a, M_RUBBER, .85f); }
  void plastic() { st(0x18181b, M_PLAIN, .48f); }
  void paint(float k = 1) { m.st = S(vec3{k, k, k}, M_CARPAINT, .28f); }

  void rev(vec3 c, const std::vector<vec2> &pr, int seg);
  void pipe(const std::vector<vec3> &p, float r0, float r1, int seg, int sub = 5, bool caps = true);
  void bar(vec3 a, vec3 b, float r, int seg = 8) { m.cyl(a, b, r, r, n(seg), q > 0); }
  void hull(const std::vector<vec4> &r, int seg, float pw = .8f, float z = 0);
  void decal(const std::vector<vec4> &r, float pw, vec2 rear, vec2 front, float h, vec4 uv, bool flip = false);
  // Curved panel over the unit square, seen from both sides; the inside is dark.
  template <class F>
  void skin(int nu, int nv, F P, bool inside = true) {
    Finish out = m.st;
    nu = n(nu);
    nv = n(nv);
    for (int side = 0; side < (inside && q ? 2 : 1); side++) {
      if (side) m.st = S(0x141416, M_PLAIN, .8f);
      uint32_t base = (uint32_t)m.out->v.size();
      const float e = .01f;
      for (int j = 0; j <= nv; j++)
        for (int i = 0; i <= nu; i++) {
          float u = (float)i / nu, v = (float)j / nv;
          vec3 p = P(u, v), du = P(std::min(1.f, u + e), v) - P(std::max(0.f, u - e), v), dv = P(u, std::min(1.f, v + e)) - P(u, std::max(0.f, v - e)),
               nn = norm(cross(du, dv));
          if (side) {
            nn = -nn;
            p += nn * .004f;
          }
          m.vert(p, nn, {p.x, p.y});
        }
      for (int j = 0; j < nv; j++)
        for (int i = 0; i < nu; i++) {
          uint32_t v = base + j * (nu + 1) + i;
          m.tri(v, v + 1, v + nu + 2);
          m.tri(v, v + nu + 2, v + nu + 1);
        }
    }
    m.st = out;
  }
  void rbox(vec3 c, vec3 h, float r, float pitch = 0);
  void bolt(vec3 c, float s, float r = .006f) {
    if (q < 2) return;
    m.cyl(c, c + vec3{0, 0, s * .005f}, r, r * .8f, 6);
  }
  void sticker(vec3 a, vec3 r, vec3 u, vec4 uv, vec3 tint = {1, 1, 1});

  // ---- wheels, built round the origin with the axle along z ----
  void tyre(vec3 c, float r, float hw, float rim, bool wall = false);
  void rimRing(vec3 c, float r, float hw);
  void disc(vec3 c, float r, float r0, unsigned carrier);
  void cast(vec3 c, float r, float hw, unsigned col, int spokes);
  void wire(vec3 c, float r, float hw, int spokes, float hub, float hubW);
  void chain(vec3 a, float ra, vec3 b, float rb, float z);
  void sprocket(vec3 c, float r, int teeth, unsigned col);
  void lever(vec3 g, float s, float rx);
  void mirror(vec3 a, vec3 c, float w, float h, bool round);
  void blinker(vec3 a, vec3 c);
  void plate(vec3 c, float tilt);
  inline static vec4 tPlate, tShuriken, t900, tNight, tCiao, tBmx, tRace, tFlame;
};
