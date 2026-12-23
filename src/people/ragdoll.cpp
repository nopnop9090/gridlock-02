// GRIDLOCK '02 - limp bodies
#include "people/ragdoll.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "core/math.h"
#include "map/jersey.h"
#include "world/solids.h"
#include "world/world.h"
#include "people/skeleton.h"
#include "people/poses.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "vehicles/car_solid.h"

const int (*Ragdoll::bones())[2] {
  static const int C[33][2] = {{0, 1},   {1, 2},   {2, 3},   {3, 4},  {2, 4},  {1, 5},   {1, 8},   {2, 5},   {2, 8},   {5, 8},   {5, 6},
                               {6, 7},   {8, 9},   {9, 10},  {0, 11}, {0, 14}, {11, 14}, {11, 12}, {12, 13}, {14, 15}, {15, 16}, {13, 17},
                               {16, 18}, {12, 17}, {15, 18}, {5, 11}, {8, 14}, {5, 14},  {8, 11},  {1, 11},  {1, 14},  {1, 3},   {0, 2}};
  return C;
}

void Ragdoll::start(const Skel &k, vec3 v, vec3 spin, int skipVeh, float dt) {
  const int(*C)[2] = bones();
  on = true;
  t = still = slam = 0;
  upT = -1;
  skip = skipVeh;
  over = -1;
  for (int i = 0; i < 33; i++) L[i] = len(k.j[C[i][0]] - k.j[C[i][1]]);
  for (int i = 0; i < J_N; i++) {
    p[i] = k.j[i];
    q[i] = p[i] - (v + cross(spin, k.j[i] - k.j[J_PELVIS])) * dt;
  }
}

void Ragdoll::step(float dt) {
  t += dt;
  if (upT >= 0) {
    upT += dt;
    return;
  }
  const int(*C)[2] = bones();
  static const float RAD[J_SOL] = {.13f, .14f, .07f, .11f, .06f, .07f, .05f, .04f, .07f, .05f, .04f, .10f, .07f, .06f, .10f, .07f, .06f, .035f, .035f};
  const float g2 = 11.2f * dt * dt, vmax = 45 * dt;
  wet = false;
  for (int i = 0; i < J_SOL; i++) {
    vec3 v = (p[i] - q[i]) * .9992f;
    float l = len(v), wy = waterY(p[i].x, p[i].z);
    if (l > vmax) v *= vmax / l;
    bool w = p[i].y < wy;
    if (w) {
      v *= .955f;
      wet = true;
    }
    if (l > RAD[i] * .8f && l > .02f) {
      float r = W.ray(p[i], v / l, l + RAD[i], true);
      if (r < l) v *= std::max(0.f, r - RAD[i] * .5f) / l;
    }
    q[i] = p[i];
    p[i] += v + vec3{0, w ? g2 * sat((wy - p[i].y) * 3) * .8f - g2 * .35f : -g2, 0};
  }
  auto apart = [&](int a, int b, float m) {
    vec3 d = p[b] - p[a];
    float l = len(d);
    if (l < m && l > 1e-5f) {
      d *= .5f * (l - m) / l;
      p[a] += d;
      p[b] -= d;
    }
  };
  auto hinge = [&](int a, int k, int c, vec3 f, float lim) {
    float e = lim - dot(p[k] - (p[a] + p[c]) * .5f, f);
    if (e > 0) {
      p[k] += f * (e * .4f);
      p[a] -= f * (e * .2f);
      p[c] -= f * (e * .2f);
    }
  };  // knees bend forward, elbows back
  for (int it = 0; it < 9; it++) {
    for (int i = 0; i < 33; i++) {
      vec3 &a = p[C[i][0]], &b = p[C[i][1]];
      vec3 d = b - a;
      float l = len(d);
      if (l < 1e-5f) continue;
      d *= .5f * (l - L[i]) / l;
      a += d;
      b -= d;
    }
    vec3 up = p[J_CHEST] - p[J_PELVIS], f = norm(cross(up, p[J_HIPR] - p[J_HIPL])), fc = norm(cross(p[J_NECK] - p[J_CHEST], p[J_SHR] - p[J_SHL]));
    hinge(J_HIPL, J_KNL, J_ANL, f, .01f);
    hinge(J_HIPR, J_KNR, J_ANR, f, .01f);
    hinge(J_SHL, J_ELL, J_HAL, -fc, -.04f);
    hinge(J_SHR, J_ELR, J_HAR, -fc, -.04f);
    for (int q_ : {(int)J_HIPL, (int)J_HIPR}) {
      float e = -.17f - dot(p[q_ + 1] - p[q_], f);
      if (e > 0) {
        p[q_ + 1] += f * (e * .5f);
        p[J_PELVIS] -= f * (e * .3f);
      }
    }  // hips do not fold backwards
    apart(J_HIPL, J_ANL, .36f);
    apart(J_HIPR, J_ANR, .36f);
    apart(J_CHEST, J_KNL, .32f);
    apart(J_CHEST, J_KNR, .32f);
    apart(J_CHEST, J_ANL, .50f);
    apart(J_CHEST, J_ANR, .50f);
    apart(J_ANL, J_ANR, .16f);
    apart(J_KNL, J_KNR, .16f);
    apart(J_SHL, J_HAL, .22f);
    apart(J_SHR, J_HAR, .22f);
    apart(J_HEAD, J_HAL, .17f);
    apart(J_HEAD, J_HAR, .17f);
    apart(J_CHEST, J_HAL, .19f);
    apart(J_CHEST, J_HAR, .19f);
    apart(J_PELVIS, J_HAL, .2f);
    apart(J_PELVIS, J_HAR, .2f);
    apart(J_HEAD, J_KNL, .24f);
    apart(J_HEAD, J_KNR, .24f);
  }
  const Vehicle *near[4];
  int nn = 0;
  for (auto &c : cars.v)
    if (nn < 4 && c.on && !((c.id == skip || c.id == over) && t < .5f) && carNear(c, p[0], 1.3f)) near[nn++] = &c;
  float fast = 0;
  for (int i = 0; i < J_SOL; i++) {  // contacts change the speed only by the impact, never by the push out
    vec3 &a = p[i], v = a - q[i], pn;
    float rd = RAD[i];
    Ground g = W.ground(a.x, a.z, a.y + .35f);
    int ramp = g.n.y < .999f ? g.id : -1;
    if (ramp < 0 && g.y > a.y - rd + .13f) g = W.ground(a.x, a.z, a.y - rd + .13f);
    auto touch = [&](vec3 nn_, float mu, vec3 cv) {
      v -= cv;
      float vn = dot(v, nn_);
      if (vn < 0) {
        slam = std::max(slam, -vn / dt);
        vec3 vt = v - nn_ * vn;
        float l = len(vt), cut = mu * (g2 - vn);
        v = vt * (l > cut ? 1 - cut / l : 0) - nn_ * (vn * .18f);
      }
      v += cv;
    };
    if (g.y + rd > a.y) {
      a.y = g.y + rd;
      touch(g.n, .55f, {0, 0, 0});
    }
    vec3 b = a;
    b.y -= rd;
    if (W.collide(b, rd, .12f, rd * 2, pn, ramp)) {
      a.x = b.x;
      a.z = b.z;
      touch(pn, .3f, {0, 0, 0});
    }
    for (int k = 0; k < nn; k++)
      if (float dp = carBall(*near[k], a, rd, pn); dp > 0) {
        const vec3 cv = carVel(*near[k], a) * dt;
        a += pn * std::min(dp, .02f + std::max(0.f, dot(cv - v, pn)));
        touch(pn, .35f, cv);
      }  // eased out of a body he lies in: the bones would turn a jump into speed
    q[i] = a - v;
    fast = std::max(fast, dot(v, v));
  }
  still = sqrtf(fast) < .55f * dt || (t > 1.3f && dot(vel(), vel()) < .3f * .3f) ? still + dt
          : wet && t > 1.2f                                                      ? still + dt * .5f
                                                                                 : std::max(0.f, still - dt);
  p[J_SOL] = p[J_ANL];
  p[J_SOR] = p[J_ANR];
  p[J_PML] = p[J_HAL];
  p[J_PMR] = p[J_HAR];
}

void Ragdoll::rise() {  // on his back he sits up towards his feet, on his face he pushes himself up
  lie = raw();
  upT = 0;
  vec3 up = p[J_CHEST] - p[J_PELVIS], f = cross(up, p[J_HIPR] - p[J_HIPL]), h = flat(up);
  front = f.y < 0;
  if (len(h) < .08f) h = flat(front ? f : -f);
  if (len(h) < .01f) h = {1, 0, 0};
  h = norm(h);
  yaw = front ? atan2f(h.z, h.x) : atan2f(-h.z, -h.x);
  foot = p[J_PELVIS] + (front ? h * -.02f : h * -.42f);
  foot.y = p[J_PELVIS].y;
  vec3 n;
  W.collide(foot, .3f, .4f, 1.6f, n);
  for (auto &c : cars.v)
    if (carNear(c, foot, .5f))
      if (float d = carBall(c, foot + vec3{0, .5f, 0}, .32f, n); d > 0 && n.y < .7f) foot += norm(flat(n)) * d;
  foot.y = std::max(W.ground(foot.x, foot.z, p[J_PELVIS].y + .45f).y, carsGround(foot, p[J_PELVIS].y + .25f, nullptr));
}

Skel Ragdoll::raw() const {
  Skel k;
  memcpy(k.j, p, sizeof k.j);
  return k;
}

Skel Ragdoll::skel(const Look &l) const {
  if (upT < 0) return raw();
  return blendSkel(lie, clipSkel(foot, yaw, front ? CL_UPFRONT : CL_UPBACK, upT + .06f, l), smooth(0, .42f, upT));
}
