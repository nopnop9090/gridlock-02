// GRIDLOCK '02 - see stands.h
#include "night/stands.h"

#include <cmath>

#include "ai/streets.h"
#include "game/snapshot.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "map/roads.h"
#include "night/atmosphere.h"
#include "night/night.h"
#include "places/beacons.h"
#include "places/places.h"
#include "render/fx.h"
#include "render/renderer.h"
#include "world/world.h"

namespace {
constexpr float HW = 2.1f, HD = .72f, TOP = 2.45f;  // half its width along the wall, half its depth, height of the opening
}

void Stands::init() {
  Mesh m;
  MB b(&m);
  auto done = [&](GpuMesh &g) {
    g.upload(m);
    m.clear();
    b.X = mat4();
  };
  // +x looks at the street
  for (int k = 0; k < 2; k++) {
    const bool gun = k;
    const Finish wall = gun ? S(0x434c36, M_CORRUGATE, .6f, 0, .3f) : S(0xd9e6dc, M_PAINT, .6f), trim = gun ? S(0x23261f, M_METAL, .5f) : S(0x1c7a55, M_PAINT, .5f),
                 in = gun ? S(0x6b6048, M_WOOD, .85f, .05f) : S(0xa9c4b4, M_PAINT, .7f, .03f);
    b.st = wall;
    for (float s : {-1.f, 1.f}) b.box({0, 1.62f, s * HW}, {HD, 1.62f, .06f});
    b.box({-HD + .04f, 1.62f, 0}, {.04f, 1.62f, HW});
    b.box({0, 3.27f, 0}, {HD + .06f, .05f, HW + .1f});
    b.box({HD - .06f, 2.86f, 0}, {.05f, .40f, HW});
    b.st = in;
    b.quad({-HD + .09f, .9f, HW - .07f}, {-HD + .09f, .9f, -HW + .07f}, {-HD + .09f, 2.6f, -HW + .07f}, {-HD + .09f, 2.6f, HW - .07f});
    b.st = trim;
    for (float s : {-1.f, 1.f}) b.box({HD, 1.62f, s * HW}, {.06f, 1.64f, .10f});
    // the counter
    b.box({HD - .24f, .50f, 0}, {.22f, .50f, HW - .06f});
    b.st = gun ? S(0x8a6a42, M_WOOD, .6f) : S(0xb9c4bd, M_METAL, .3f);
    b.box({HD - .16f, 1.03f, 0}, {.34f, .03f, HW - .04f});
    // a strip light under the lintel
    b.st = S(gun ? 0xffc98a : 0xd8ffe8, M_PLAIN, .3f, gun ? 1.6f : 1.3f);
    b.box({HD - .16f, 2.50f, 0}, {.05f, .025f, HW - .35f});
    // shelves, and what stands on them
    Rng q(gun ? 31 : 17);
    for (int row = 0; row < 3; row++) {
      const float y = 1.22f + row * .44f;
      b.st = trim;
      b.box({-HD + .22f, y, 0}, {.14f, .015f, HW - .1f});
      for (float z = -HW + .25f; z < HW - .2f;) {
        if (gun && row == 1) {  // long things on hooks
          b.st = S(0x1d1e22, M_METAL, .4f);
          b.box({-HD + .18f, y + .22f, z + .32f}, {.02f, .028f, .34f});
          b.box({-HD + .18f, y + .16f, z + .16f}, {.018f, .07f, .03f});
          b.st = S(0x6a4426, M_WOOD, .6f);
          b.box({-HD + .18f, y + .19f, z + .02f}, {.02f, .05f, .10f});
          z += .82f;
          continue;
        }
        const float w = q.r(.05f, .13f), h = q.r(.06f, .15f);
        static const unsigned A[] = {0xf4f6f2, 0x2f9f74, 0xdfe9f2, 0xf0d9a0, 0x4a90a8}, B[] = {0x5a6a3c, 0x8a7a4a, 0x3b3f36, 0xa8842f, 0x6e2f22};
        b.st = S((gun ? B : A)[q.i(5)], M_PLAIN, .6f, .05f);
        if (!gun && q.chance(.35f))
          b.cyl({-HD + .22f, y + .015f, z + w}, {-HD + .22f, y + .03f + h * 1.4f, z + w}, .045f, .04f, 8);
        else
          b.box({-HD + .22f, y + .02f + h, z + w}, {.10f, h, w * .9f});
        z += w * 2 + q.r(.02f, .12f);
      }
    }
    // the awning, striped
    for (int i = 0; i < 10; i++) {
      const float z0 = lerp(-HW - .1f, HW + .1f, i / 10.f), z1 = lerp(-HW - .1f, HW + .1f, (i + 1) / 10.f);
      b.st = i & 1 ? S(gun ? 0xb39a55 : 0xeef4ee, M_CLOTH, .9f, .03f) : S(gun ? 0x3a4a2a : 0x1f8a60, M_CLOTH, .9f, .03f);
      const vec3 a{HD + .05f, 2.86f, z1}, c{HD + .05f, 2.86f, z0}, d{HD + 1.05f, 2.50f, z0}, e{HD + 1.05f, 2.50f, z1};
      b.quad(a, e, d, c);
      b.quad(a, c, d, e);
      const vec3 dn{0, -.17f, 0};
      b.quad(e, e + dn, d + dn, d);
      b.quad(d, d + dn, e + dn, e);
    }
    if (gun) {  // crates and a sandbag or two beside it
      b.st = S(0x55603a, M_WOOD, .9f);
      b.box({.1f, .26f, HW + .42f}, {.36f, .26f, .26f});
      b.box({.05f, .70f, HW + .40f}, {.28f, .18f, .22f});
    }
    done(body[k]);
  }
  // name boards. They stand on the roof
  for (int i = 0; i < 9; i++) {
    b.st = S(0x24272b, M_METAL, .6f);
    b.box({HD - .06f, 3.80f, 0}, {.06f, .48f, HW + .06f});
    b.st = S(0xffffff, M_SIGN, .55f, .85f, 1);
    const float x = HD + .005f, y0 = 3.35f, y1 = 4.24f, z = HW;
    b.quadUV({x, y0, z}, {x, y0, -z}, {x, y1, -z}, {x, y1, z}, i ? tDepot[i - 1] : tClinic);
    done(sign[i]);
  }
  // a green cross on an arm, lit from inside, to be read from along the street
  b.st = S(0x24272b, M_METAL, .5f);
  b.box({HD + .50f, 4.05f, HW - .1f}, {.50f, .025f, .025f});
  b.st = S(0x35e08a, M_PLAIN, .4f, 3.2f);
  for (int k = 0; k < 2; k++) b.box({HD + .72f, 3.62f, HW - .1f}, k ? vec3{.38f, .125f, .06f} : vec3{.125f, .38f, .06f});
  b.st = S(0x14382a, M_PLAIN, .5f);
  for (int k = 0; k < 2; k++) b.box({HD + .72f, 3.62f, HW - .1f}, k ? vec3{.42f, .165f, .045f} : vec3{.165f, .42f, .045f});
  done(cross);
  // the steel curtain hangs from y = 0 and is one high
  b.st = S(0x8c8f92, M_CORRUGATE, .5f, 0, .25f);
  b.quad({0, -1, HW - .09f}, {0, -1, -HW + .09f}, {0, 0, -HW + .09f}, {0, 0, HW - .09f});
  b.quad({-.01f, -1, -HW + .09f}, {-.01f, -1, HW - .09f}, {-.01f, 0, HW - .09f}, {-.01f, 0, -HW + .09f});
  b.st = S(0xffffff, M_SIGN, .7f, .04f, 0);
  b.quadUV({.012f, -.92f, HW - .15f}, {.012f, -.92f, -HW + .15f}, {.012f, -.10f, -HW + .15f}, {.012f, -.10f, HW - .15f}, tClosed);
  done(shutter);

  for (auto &q : CLINIC) Places::solid(q.p + vec3{0, 1.6f, 0}, {HD, 1.6f, HW + .06f}, q.yaw);
  for (int i = 1; i < DEPOT_N; i++) Places::solid(DEPOT[i].p + vec3{0, 1.6f, 0}, {HD, 1.6f, HW + .06f}, DEPOT[i].yaw);
}

void Stands::step(float) {}

void Stands::draw(const Snap &s, const View &v) {
  // one after the other they come down, the nearer ones are heard; in the recording the darkness itself says how far
  auto one = [&](const Stand &q, int kind, int name) {
    const float D2 = len2(q.p - v.eye);
    if (D2 > 260 * 260) return;
    const mat4 X = mAt(q.p, q.yaw);
    const vec3 f = yawDir(q.yaw);
    const float shut = smooth(.42f, .56f, gEnv.dark);
    R.inst(&body[kind], X, {1, 1, 1, 0});
    if (D2 < 200 * 200) R.inst(&sign[name], X, shut > .5f ? vec4{.25f, .25f, .25f, 0} : vec4{1, 1, 1, 0});
    if (!kind) R.inst(&cross, X, shut > .5f ? vec4{.10f, .12f, .10f, 0} : vec4{1, 1, 1, 0});
    if (shut > .01f) {
      mat4 k;
      k.m[5] = std::max(.01f, shut * (TOP + .03f));
      R.inst(&shutter, X * mTrans({HD + .015f, TOP + .03f, 0}) * k);
    }
    if (shut < .9f && D2 < 100 * 100) {
      const float night_ = 1 - smooth(6, 8, gEnv.hour) * smooth(20, 18, gEnv.hour);
      R.light(q.p + f * 1.2f + vec3{0, 2.3f, 0}, (kind ? vec3{1.7f, 1.15f, .62f} : vec3{.8f, 1.7f, 1.15f}) * (((kind ? .35f : .10f) + .8f * night_) * (1 - shut)), 6.5f);
    }
  };
  (void)s;
  for (auto &q : CLINIC) one(q, 0, 0);
  for (int i = 1; i < DEPOT_N; i++) one(DEPOT[i], 1, 1 + i);
}

bool Stands::find(vec3 want, vec3 &p, float &yaw) {
  float best = 1e9f;
  auto free_ = [](vec3 q, float y, bool wall = true) {
    const vec3 f = yawDir(y), s{-f.z, 0, f.x};
    if (fabsf(W.ground(q.x, q.z, q.y + .3f).y - q.y) > .03f) return false;
    if (wall && W.ray(q + vec3{0, 1.2f, 0}, f * -1.f, 3, true) > 1.25f) return false;  // a wall at its back
    for (float x : {-.66f, 0.f, .7f, 1.5f, 2.2f})
      for (float h : {.25f, .9f, 1.8f, 2.9f}) {
        const float w = x > 1 ? 1.8f : 2.75f;
        if (W.ray(q + f * x + s * -w + vec3{0, h, 0}, s, w * 2, true) < w * 2 - .01f) return false;
      }
    return true;
  };
  for (auto &b : gMap.block)
    for (int side = 0; side < 4; side++) {
      const bool av = side < 2;
      const float len_ = av ? b.z1 - b.z0 : b.x1 - b.x0;
      for (float u = 8; u < len_ - 8; u += 1) {
        const float in = (av ? WALK_AV : WALK_ST) - HD - .06f;
        const vec3 q = side == 0 ? vec3{b.x0 + in, CURB, b.z0 + u} : side == 1 ? vec3{b.x1 - in, CURB, b.z0 + u} : side == 2 ? vec3{b.x0 + u, CURB, b.z0 + in} : vec3{b.x0 + u, CURB, b.z1 - in};
        const float D = len(flat(q - want));
        if (D >= best || D > 130 || !tileReady(q)) continue;
        const float y = side == 0 ? PI : side == 1 ? 0 : side == 2 ? -PI / 2 : PI / 2;
        if (!free_(q, y)) continue;
        best = D;
        p = q;
        yaw = y;
      }
    }
  if (best < 1e8f) return true;
  // across the river there are no blocks to measure from: along the pavements people walk on, looking at the road, with room to pass
  life.net.near(want, 90, [&](int i) {
    const auto &l = life.net.link[i];
    if (l.kind != WalkNet::SIDE && l.kind != WalkNet::TOWN) return;
    for (float u = 2; u < l.len - 2; u += 1.5f)
      for (float s : {-1.f, 1.f}) {  // s: where the road is
        const vec3 road = WalkNet::side(l.d) * s, o = onLand(l.p + l.d * u + vec3{0, .5f, 0});
        float kerb = 0;
        for (float k = .5f; k < 6 && kerb == 0; k += .25f)
          if (W.ground(o.x + road.x * k, o.z + road.z * k, o.y + .3f).y < o.y - .06f) kerb = k;
        if (kerb == 0) continue;
        for (float back = 0; back < 5; back += .5f) {
          const vec3 q = o - road * back;
          const float D = len(flat(q - want)) - back, y = atan2f(road.z, road.x);
          if (D >= best || kerb + back < 3.4f || !tileReady(q) || !free_(q, y, false)) continue;
          best = D;
          p = q;
          yaw = y;
        }
      }
  });
  return best < 1e8f;
}
