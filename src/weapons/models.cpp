// GRIDLOCK '02 - what the weapons look like
#include "weapons/models.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "audio/audio.h"
#include "audio/synth.h"
#include "core/random.h"
#include "game/snapshot.h"
#include "people/skinning.h"
#include "physics/debris.h"
#include "places/beacons.h"
#include "render/mesh.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "world/world.h"

// ---- a gunsmith's tools -------------------------------------------------------
namespace {
struct Smith : MB {
  using MB::MB;
  // finishes
  void blued() { st = S(0x24262b, M_METAL, .36f, 0, .6f); }
  void steel() { st = S(0x8f949c, M_METAL, .30f, 0, .9f); }
  void worn() { st = S(0x55585e, M_METAL, .42f, 0, .75f); }
  void nickel() { st = S(0xb9bcc2, M_METAL, .20f, 0, 1.f); }
  void park() { st = S(0x32352f, M_METAL, .60f, 0, .35f); }
  void black() { st = S(0x141518, M_PLAIN, .62f); }
  void rubber() { st = S(0x101012, M_RUBBER, .85f); }
  void walnut() { st = S(0x6e4326, M_WOOD, .42f); }
  void brass_() { st = S(0xc79a42, M_METAL, .28f, 0, .9f); }
  void paint(unsigned c, float r = .5f) { st = S(c, M_PAINT, r); }
  void glow(unsigned c, float e) { st = S(c, M_GLOW, .5f, e); }

  void face(const std::vector<vec3> &q, vec3 out_) {
    vec3 n = norm(cross(q[1] - q[0], q[2] - q[0]));
    const bool flip = dot(n, out_) < 0;
    if (flip) n = -n;
    const uint32_t k = vert(q[0], n, {q[0].x, q[0].z});
    for (size_t i = 1; i < q.size(); i++) vert(q[i], n, {q[i].x, q[i].z});
    for (uint32_t i = 1; i + 1 < q.size(); i++) flip ? tri(k, k + i + 1, k + i) : tri(k, k + i, k + i + 1);
  }
  // A convex outline in the x-z plane, w thick to either side of y, with its edges broken by b.
  void slab(const std::vector<vec2> &o, float w, float b = .003f, float y = 0) {
    vec2 c{0, 0};
    for (vec2 q : o) c = c + q * (1.f / o.size());
    const size_t n = o.size();
    std::vector<vec3> cap[2];
    for (int s = 0; s < 2; s++)
      for (vec2 q : o) {
        const vec2 d = norm(q - c);
        cap[s].push_back({q.x - d.x * b, y + (s ? w : -w), q.y - d.y * b});
      }
    face(cap[0], {0, -1, 0});
    face(cap[1], {0, 1, 0});
    for (size_t i = 0; i < n; i++) {
      const vec2 p = o[i], q = o[(i + 1) % n], e = (p + q) * .5f - c;
      const vec3 N{e.x, 0, e.y};
      const float in = w - b;
      face({{p.x, y - in, p.y}, {q.x, y - in, q.y}, {q.x, y + in, q.y}, {p.x, y + in, p.y}}, projPlane(N, norm(vec3{q.x - p.x, 0, q.y - p.y})));
      for (int s = 0; s < 2; s++) {
        const float yy = y + (s ? in : -in);
        face({{p.x, yy, p.y}, {q.x, yy, q.y}, cap[s][(i + 1) % n], cap[s][i]}, projPlane(N, norm(vec3{q.x - p.x, 0, q.y - p.y})) * .5f + vec3{0, s ? .3f : -.3f, 0});
      }
    }
  }
  void bar(float x0, float x1, float z, float r, int seg = 10) { cyl({x0, 0, z}, {x1, 0, z}, r, r, seg); }
  void hollow(float x, float z, float r, float bore) {  // the dark hole one looks into
    const Finish k = st;
    st = S(0x050506, M_PLAIN, .9f);
    cyl({x - .002f, 0, z}, {x + .0008f, 0, z}, bore, bore, 10);
    st = k;
    (void)r;
  }
  void ribs(float x0, float x1, int n, float hy, float z0, float z1) {  // grooves for the fingers: thin raised bars
    for (int i = 0; i < n; i++) {
      const float x = lerp(x0, x1, n > 1 ? i / (n - 1.f) : 0);
      for (float s : {-1.f, 1.f}) box({x, hy * s, (z0 + z1) * .5f}, {.0012f, .0011f, (z1 - z0) * .5f});
    }
  }
  void screw(float x, float y, float z, float r = .0032f) { cyl({x, y, z}, {x, y + sgn(y) * .0016f, z}, r, r * .8f, 7); }
  void grip(float slant = .24f, float h = .058f, float w = .0145f) {  // round the fist
    const mat4 X0 = X;
    X = X * mTrans({-.010f, 0, 0}) * mQuat(qaxis({0, 1, 0}, slant));
    roundBox({0, 0, -.010f}, {.0215f, w, h}, .006f);
    for (int i = 0; i < 5; i++)
      for (float s : {-1.f, 1.f}) box({.001f, s * w, -.046f + i * .015f}, {.013f, .0009f, .0022f});
    X = X0;
  }
  void guard(float x0 = .016f, float x1 = .074f, float z = .040f, float d = .036f) {  // trigger and its guard
    box({(x0 + x1) * .5f, 0, z - d}, {(x1 - x0) * .5f, .0035f, .0016f});
    box({x1, 0, z - d * .5f}, {.0018f, .0035f, d * .5f});
    const Finish k = st;
    steel();
    const mat4 X0 = X;
    X = X * mTrans({x0 + .020f, 0, z - .010f}) * mQuat(qaxis({0, 1, 0}, -.25f));
    box({0, 0, -.006f}, {.0022f, .0028f, .011f});
    X = X0;
    st = k;
  }
  void sights(float x0, float x1, float z) {
    box({x1, 0, z + .006f}, {.003f, .0013f, .007f});
    box({x0, .005f, z + .005f}, {.003f, .0022f, .005f});
    box({x0, -.005f, z + .005f}, {.003f, .0022f, .005f});
  }
};

const float SPIN_Z = -.085f, SPIN_X = .30f;  // axis of the minigun's barrels, below the hand on the top handle
}  // namespace

// ---- each of them -------------------------------------------------------------
void Armory::make() {
  if (made) return;
  made = true;
  Mesh m;
  Smith b(&m);
  auto done = [&](GpuMesh &g) {
    g.upload(m);
    m.clear();
    b.X = mat4();
  };
  auto ring = [&](std::vector<Ring> v, Mat mat, float rough, int seg = 14) {
    for (auto &q : v) {
      q.mat = mat;
      q.rough = rough;
    }
    b.loft(v.data(), (int)v.size(), seg);
  };
  auto R1 = [](float z, float r, unsigned c, float rx = 0) { return Ring{{0, 0, z}, {rx > 0 ? rx : r, 0, 0}, {0, r, 0}, rgb(c)}; };
  auto X1 = [](float x, float z, float ry, float rz, unsigned c) { return Ring{{x, 0, z}, {0, ry, 0}, {0, 0, rz}, rgb(c)}; };

  // --- baseball bat
  ring({R1(-.13f, .017f, 0x3a2a1c), R1(-.115f, .014f, 0x2a2422), R1(.12f, .014f, 0x2a2422), R1(.13f, .0145f, 0xc09a5e), R1(.40f, .024f, 0xc8a468),
        R1(.62f, .032f, 0xcfae72), R1(.70f, .030f, 0xcfae72), R1(.715f, .012f, 0xcfae72)}, M_WOOD, .45f);
  b.st = S(0x8c1f1a, M_PAINT, .5f);
  b.cyl({0, 0, .455f}, {0, 0, .475f}, .0275f, .0282f, 14, false);
  done(body[WP_BAT]);

  // --- fire axe: hickory, a red head with a bright edge and a pick behind
  ring({R1(-.20f, .016f, 0x7a4c28, .021f), R1(-.17f, .0135f, 0x9a6a38, .018f), R1(0, .0125f, 0x9a6a38, .0165f), R1(.30f, .012f, 0xa8763f, .0165f),
        R1(.62f, .012f, 0xa8763f, .018f)}, M_WOOD, .5f, 12);
  b.st = S(0x1b1b1d, M_RUBBER, .8f);
  for (int i = 0; i < 7; i++) b.cyl({0, 0, -.13f + i * .034f}, {0, 0, -.108f + i * .034f}, .0168f, .0168f, 10);
  b.paint(0xa81f14, .42f);
  b.slab({{-.026f, .515f}, {.030f, .515f}, {.030f, .600f}, {-.026f, .600f}}, .0185f, .004f);
  b.slab({{.028f, .520f}, {.100f, .492f}, {.108f, .600f}, {.028f, .592f}}, .0095f, .004f);
  b.slab({{-.025f, .540f}, {-.025f, .584f}, {-.085f, .564f}, {-.118f, .545f}}, .0085f, .004f);
  b.steel();
  b.slab({{.098f, .488f}, {.120f, .478f}, {.133f, .545f}, {.128f, .612f}, {.104f, .604f}}, .0032f, .0022f);
  b.slab({{-.112f, .551f}, {-.112f, .543f}, {-.150f, .533f}}, .003f, .001f);
  b.st = S(0xd9d4c4, M_PAINT, .6f);
  for (float s : {-1.f, 1.f}) b.box({.052f, .0098f * s, .548f}, {.013f, .0006f, .017f});
  done(body[WP_AXE]);

  // --- machete: a long belly towards the tip
  b.black();
  b.slab({{-.017f, -.075f}, {.015f, -.070f}, {.013f, .058f}, {-.016f, .062f}, {-.021f, -.050f}}, .0125f, .004f);
  b.brass_();
  for (float z : {-.045f, -.005f, .038f})
    for (float s : {-1.f, 1.f}) b.screw(-.003f, .0125f * s, z, .004f);
  b.st = S(0x7d8288, M_METAL, .34f, 0, .85f);
  b.slab({{-.017f, .058f}, {.016f, .058f}, {.020f, .260f}, {-.017f, .260f}}, .0021f, .0008f);
  b.slab({{-.017f, .258f}, {.020f, .258f}, {.036f, .430f}, {.030f, .492f}, {.004f, .520f}, {-.013f, .500f}, {-.018f, .430f}}, .0021f, .0008f);
  b.nickel();
  b.slab({{.016f, .062f}, {.0215f, .064f}, {.0255f, .260f}, {.020f, .260f}}, .0009f, .0004f);
  b.slab({{.020f, .258f}, {.0255f, .258f}, {.042f, .430f}, {.036f, .430f}}, .0009f, .0004f);
  b.slab({{.036f, .428f}, {.042f, .428f}, {.034f, .499f}, {.028f, .492f}}, .0009f, .0004f);
  b.st = S(0x6b3a20, M_PAINT, .9f);
  for (float s : {-1.f, 1.f}) b.box({.002f, .0024f * s, .33f}, {.013f, .0004f, .032f});  // rust, let us say
  done(body[WP_MACHETE]);

  // --- chainsaw: the rear hand on the trigger, the other over the bow
  {
    b.paint(0xd8551a, .38f);
    b.slab({{.045f, -.045f}, {.255f, -.045f}, {.268f, .010f}, {.250f, .085f}, {.110f, .105f}, {.050f, .070f}}, .062f, .012f);
    b.slab({{.075f, .078f}, {.215f, .078f}, {.195f, .125f}, {.105f, .125f}}, .040f, .010f);
    b.st = S(0xe8e2d2, M_PAINT, .5f);
    for (float s : {-1.f, 1.f}) b.box({.150f, .0625f * s, .034f}, {.055f, .0008f, .010f});
    b.black();
    b.slab({{-.075f, .028f}, {.060f, .050f}, {.060f, .078f}, {-.070f, .060f}}, .015f, .006f);  // rear handle, upper bow
    b.slab({{-.090f, -.055f}, {-.060f, -.060f}, {-.045f, .055f}, {-.078f, .055f}}, .015f, .006f);
    b.slab({{-.080f, -.060f}, {.070f, -.050f}, {.070f, -.022f}, {-.070f, -.034f}}, .017f, .006f);
    b.box({-.004f, 0, .018f}, {.010f, .004f, .012f});
    for (int i = 0; i < 6; i++) b.box({.092f + i * .022f, -.0625f, -.012f}, {.006f, .001f, .022f});  // cooling slots
    b.cyl({.120f, -.062f, .055f}, {.120f, -.078f, .055f}, .030f, .026f, 14);                         // starter
    b.tube({{.165f, .066f, -.020f}, {.165f, .082f, .060f}, {.165f, .070f, .150f}, {.165f, .030f, .188f}, {.165f, -.045f, .188f}, {.165f, -.074f, .150f},
            {.165f, -.082f, .040f}}, .0095f, 8);
    b.slab({{.205f, .110f}, {.225f, .100f}, {.245f, .195f}, {.232f, .200f}}, .048f, .004f);  // chain brake
    b.worn();
    b.cyl({.215f, .064f, -.02f}, {.250f, .072f, -.02f}, .018f, .018f, 10);  // exhaust
    b.steel();
    b.slab({{.262f, .014f}, {.262f, .062f}, {.600f, .067f}, {.640f, .056f}, {.655f, .038f}, {.640f, .020f}, {.600f, .009f}}, .0028f, .001f);
    b.st = S(0xb81c12, M_PAINT, .5f);
    for (float s : {-1.f, 1.f}) b.box({.43f, .0032f * s, .038f}, {.095f, .0005f, .009f});
    done(body[WP_CHAINSAW]);
    std::vector<vec2> path;
    for (int i = 0; i <= 17; i++) path.push_back({.262f + i * .020f, .067f});
    for (int i = 1; i < 6; i++) path.push_back({.610f + .048f * sinf(PI * i / 6), .038f + .031f * cosf(PI * i / 6)});
    for (int i = 17; i >= 0; i--) path.push_back({.262f + i * .020f, .009f});
    for (int k = 0; k < 2; k++) {  // the chain at two moments; in turn they run
      b.st = S(0x3c3f45, M_METAL, .35f, 0, .9f);
      for (size_t i = 0; i + 1 < path.size(); i++) b.cyl({path[i].x, 0, path[i].y}, {path[i + 1].x, 0, path[i + 1].y}, .0042f, .0042f, 5, false);
      b.nickel();
      for (size_t i = 0; i + 1 < path.size(); i++) {
        const vec2 a = path[i] + (path[i + 1] - path[i]) * (k ? .75f : .25f), d = norm(path[i + 1] - path[i]), n{-d.y, d.x};
        const float s = i & 1 ? .0035f : -.0035f;
        b.slab({a - d * .005f, a + d * .005f, a + d * .003f + n * .0095f, a - d * .003f + n * .006f}, .0022f, .0006f, s);
      }
      done(part[WP_CHAINSAW][k]);
    }
  }

  // --- pistol: frame, and a slide that comes back
  b.blued();
  b.roundBox({.055f, 0, .052f}, {.092f, .0115f, .009f}, .003f);
  b.black();
  b.grip(.22f);
  b.blued();
  b.guard();
  b.worn();
  b.box({-.030f, 0, .066f}, {.005f, .003f, .009f});
  for (float s : {-1.f, 1.f}) b.screw(-.010f, .0145f * s, .006f), b.screw(-.016f, .0145f * s, -.034f);
  done(body[WP_PISTOL]);
  b.st = S(0x3a3d44, M_METAL, .28f, 0, .75f);
  b.slab({{-.040f, .060f}, {.150f, .060f}, {.150f, .078f}, {.144f, .088f}, {-.036f, .088f}, {-.041f, .080f}}, .0125f, .0025f);
  b.blued();
  b.ribs(-.034f, -.010f, 6, .0126f, .063f, .085f);
  b.sights(-.028f, .138f, .087f);
  b.steel();
  b.box({.050f, -.0122f, .080f}, {.017f, .0012f, .006f});
  b.bar(.140f, .154f, .071f, .0062f);
  b.hollow(.154f, .071f, .006f, .0042f);
  done(part[WP_PISTOL][0]);

  // --- .44: long nickel barrel, walnut grips, a cylinder that turns
  b.nickel();
  b.slab({{-.022f, .040f}, {.066f, .040f}, {.070f, .100f}, {-.004f, .100f}, {-.022f, .082f}}, .0095f, .003f);
  b.slab({{.064f, .062f}, {.100f, .062f}, {.240f, .070f}, {.240f, .078f}, {.064f, .078f}}, .0085f, .003f);
  b.bar(.066f, .243f, .084f, .0108f, 14);
  b.slab({{.068f, .092f}, {.238f, .092f}, {.238f, .101f}, {.068f, .101f}}, .0045f, .001f);
  b.hollow(.243f, .084f, .010f, .0062f);
  b.st = S(0xd8481c, M_PAINT, .5f);
  b.slab({{.210f, .100f}, {.232f, .100f}, {.230f, .113f}, {.224f, .113f}}, .0016f, .0005f);
  b.nickel();
  b.box({-.002f, 0, .104f}, {.006f, .006f, .004f});
  b.guard(.014f, .070f, .040f, .034f);
  b.walnut();
  {
    const mat4 X0 = b.X;
    b.X = mTrans({-.012f, 0, 0}) * mQuat(qaxis({0, 1, 0}, .30f));
    b.slab({{-.020f, .044f}, {.016f, .040f}, {.018f, .0f}, {.024f, -.052f}, {.012f, -.066f}, {-.022f, -.064f}, {-.026f, -.020f}}, .0165f, .006f);
    b.X = X0;
  }
  b.brass_();
  for (float s : {-1.f, 1.f}) b.screw(-.014f, .0165f * s, .0f, .0045f);
  done(body[WP_MAGNUM]);
  b.nickel();
  b.cyl({-.020f, 0, 0}, {.022f, 0, 0}, .0205f, .0205f, 18);
  for (int i = 0; i < 6; i++) {
    const float a = TAU * i / 6;
    b.st = S(0x3b3d42, M_METAL, .4f, 0, .8f);
    b.box({.006f, sinf(a) * .0198f, cosf(a) * .0198f}, {.0125f, .0028f, .0028f});
    b.st = S(0x08080a, M_PLAIN, .9f);
    const float c = a + TAU / 12;
    b.cyl({.0215f, sinf(c) * .013f, cosf(c) * .013f}, {.0226f, sinf(c) * .013f, cosf(c) * .013f}, .0052f, .0052f, 8);
    b.brass_();
    b.cyl({-.0215f, sinf(c) * .013f, cosf(c) * .013f}, {-.0195f, sinf(c) * .013f, cosf(c) * .013f}, .0058f, .0058f, 8);
  }
  done(part[WP_MAGNUM][0]);
  b.nickel();
  b.slab({{-.004f, -.012f}, {.006f, -.010f}, {.002f, .012f}, {-.014f, .020f}, {-.016f, .014f}, {-.006f, .006f}}, .0035f, .001f);
  done(part[WP_MAGNUM][1]);

  // --- submachine gun, stock pulled out
  b.st = S(0x1f2125, M_METAL, .45f, 0, .5f);
  b.slab({{-.068f, .046f}, {.245f, .046f}, {.245f, .100f}, {.236f, .106f}, {-.060f, .106f}, {-.068f, .098f}}, .0185f, .005f);
  b.st = S(0x2c2f35, M_METAL, .35f, 0, .6f);
  b.bar(.24f, .36f, .080f, .010f);
  b.bar(.31f, .367f, .080f, .0145f, 12);
  for (int i = 0; i < 4; i++) b.bar(.318f + i * .012f, .322f + i * .012f, .080f, .0158f, 12);
  b.hollow(.367f, .080f, .014f, .0068f);
  b.black();
  b.grip(.10f);
  b.slab({{.128f, .008f}, {.205f, .008f}, {.232f, .048f}, {.124f, .048f}}, .0175f, .006f);
  b.ribs(.140f, .205f, 7, .0176f, .014f, .042f);
  b.st = S(0x1f2125, M_METAL, .45f, 0, .5f);
  b.slab({{.060f, .030f}, {.108f, .030f}, {.108f, .050f}, {.060f, .050f}}, .0145f, .003f);
  b.guard(.016f, .062f, .044f, .034f);
  b.st = S(0x1b1d21, M_METAL, .5f, 0, .4f);
  for (float s : {-1.f, 1.f}) b.cyl({-.205f, .012f * s, .090f}, {-.050f, .015f * s, .090f}, .0042f, .0042f, 7);
  b.slab({{-.214f, .000f}, {-.200f, .004f}, {-.198f, .098f}, {-.212f, .102f}}, .0165f, .004f);
  b.worn();
  b.box({.085f, -.0190f, .086f}, {.032f, .0012f, .010f});
  b.cyl({.150f, .018f, .090f}, {.150f, .034f, .090f}, .0045f, .0055f, 8);
  b.blued();
  b.sights(-.030f, .215f, .105f);
  b.screw(.02f, .0185f, .062f);
  b.screw(.02f, -.0185f, .062f);
  done(body[WP_SMG]);
  b.st = S(0x2a2c31, M_METAL, .4f, 0, .5f);
  b.X = mTrans({.085f, 0, .036f}) * mQuat(qaxis({0, 1, 0}, -.14f));
  b.slab({{-.017f, -.170f}, {.013f, -.176f}, {.017f, 0}, {-.017f, 0}}, .011f, .003f);
  b.worn();
  for (int i = 0; i < 4; i++) b.box({.001f, 0, -.145f + i * .032f}, {.0162f, .0118f, .0016f});
  done(part[WP_SMG][0]);

  // --- pump shotgun: walnut and blue steel
  b.st = S(0x26282d, M_METAL, .30f, 0, .7f);
  b.slab({{-.050f, .040f}, {.150f, .034f}, {.165f, .050f}, {.165f, .092f}, {.150f, .098f}, {-.020f, .098f}, {-.055f, .080f}}, .0185f, .006f);
  b.bar(.16f, .650f, .080f, .0112f, 14);
  b.bar(.16f, .560f, .053f, .0125f, 14);
  b.bar(.552f, .572f, .053f, .0142f, 12);
  b.slab({{.545f, .040f}, {.560f, .040f}, {.560f, .094f}, {.545f, .094f}}, .0085f, .003f);
  b.hollow(.650f, .080f, .011f, .0088f);
  b.brass_();
  b.ball({.636f, 0, .0935f}, {.0032f, .0032f, .0032f}, 8, 5);
  b.st = S(0x08080a, M_PLAIN, .9f);
  b.box({.062f, -.0186f, .076f}, {.036f, .0009f, .011f});
  b.steel();
  b.box({.045f, -.0188f, .078f}, {.018f, .0009f, .007f});
  b.st = S(0x26282d, M_METAL, .30f, 0, .7f);
  b.guard(.004f, .066f, .038f, .036f);
  b.walnut();
  b.slab({{-.060f, .040f}, {-.045f, .086f}, {-.098f, .070f}, {-.120f, .020f}, {-.092f, .002f}}, .0165f, .006f);
  b.slab({{-.095f, .003f}, {-.112f, .066f}, {-.330f, .058f}, {-.335f, -.070f}, {-.300f, -.074f}}, .0195f, .008f);
  b.slab({{-.022f, .036f}, {-.055f, .062f}, {-.098f, .028f}, {-.072f, -.020f}, {-.034f, -.026f}, {-.018f, .004f}}, .0155f, .006f);  // wrist of the stock
  b.rubber();
  b.slab({{-.334f, .060f}, {-.352f, .058f}, {-.356f, -.072f}, {-.338f, -.072f}}, .0195f, .005f);
  done(body[WP_SHOTGUN]);
  b.walnut();
  ring({X1(.290f, .052f, .0190f, .0200f, 0x6e4326), X1(.300f, .051f, .0225f, .0230f, 0x7a4c2c), X1(.440f, .051f, .0225f, .0230f, 0x7a4c2c),
        X1(.455f, .052f, .0180f, .0190f, 0x6e4326)}, M_WOOD, .42f, 14);
  b.st = S(0x3a2415, M_WOOD, .6f);
  for (int i = 0; i < 8; i++) b.cyl({.315f + i * .0155f, 0, .051f}, {.319f + i * .0155f, 0, .051f}, .0236f, .0236f, 14);
  b.worn();
  for (float s : {-1.f, 1.f}) b.box({.225f, .0135f * s, .053f}, {.075f, .0014f, .004f});
  done(part[WP_SHOTGUN][0]);

  // --- automatic shotgun with a drum
  b.park();
  b.slab({{-.075f, .042f}, {.235f, .042f}, {.245f, .056f}, {.245f, .100f}, {.225f, .108f}, {-.060f, .108f}, {-.080f, .090f}}, .0225f, .006f);
  b.bar(.24f, .46f, .080f, .0150f, 14);
  b.bar(.44f, .497f, .080f, .0190f, 14);
  for (int i = 0; i < 3; i++) b.box({.455f + i * .013f, 0, .0985f}, {.0035f, .010f, .001f});
  b.hollow(.497f, .080f, .018f, .0095f);
  b.black();
  b.slab({{.235f, .014f}, {.385f, .020f}, {.395f, .060f}, {.235f, .060f}}, .0215f, .007f);
  b.ribs(.255f, .370f, 9, .0216f, .022f, .054f);
  b.grip(.26f, .056f, .0155f);
  b.slab({{-.075f, .050f}, {-.075f, .098f}, {-.300f, .092f}, {-.305f, -.040f}, {-.255f, -.036f}, {-.190f, .036f}}, .0165f, .006f);
  b.rubber();
  b.slab({{-.303f, .094f}, {-.322f, .092f}, {-.326f, -.044f}, {-.306f, -.044f}}, .0185f, .005f);
  b.park();
  b.guard(.016f, .070f, .044f, .036f);
  b.slab({{-.020f, .108f}, {.170f, .108f}, {.160f, .138f}, {.145f, .138f}, {.140f, .118f}, {.008f, .118f}, {.002f, .138f}, {-.012f, .138f}}, .006f, .002f);
  b.st = S(0x08080a, M_PLAIN, .9f);
  b.box({.085f, -.0226f, .084f}, {.034f, .0008f, .012f});
  done(body[WP_AUTOSHOT]);
  b.X = mTrans({.118f, 0, -.022f});
  b.park();
  b.cyl({0, -.034f, 0}, {0, .034f, 0}, .064f, .064f, 24);
  b.worn();
  b.cyl({0, -.037f, 0}, {0, .037f, 0}, .020f, .020f, 14);
  for (int i = 0; i < 8; i++) {
    const float a = TAU * i / 8;
    for (float s : {-1.f, 1.f}) b.cyl({cosf(a) * .044f, .0335f * s, sinf(a) * .044f}, {cosf(a) * .044f, .0362f * s, sinf(a) * .044f}, .0085f, .0075f, 8);
  }
  done(part[WP_AUTOSHOT][0]);

  // --- assault rifle
  b.st = S(0x202226, M_METAL, .50f, 0, .45f);
  b.slab({{-.055f, .040f}, {.128f, .036f}, {.185f, .046f}, {.185f, .088f}, {-.070f, .088f}, {-.070f, .056f}}, .0155f, .004f);
  b.slab({{-.075f, .086f}, {.190f, .086f}, {.190f, .104f}, {-.062f, .104f}}, .0130f, .004f);
  b.slab({{-.050f, .103f}, {.090f, .103f}, {.078f, .140f}, {.060f, .143f}, {.050f, .126f}, {-.020f, .124f}, {-.036f, .143f}, {-.050f, .138f}}, .0065f, .002f);
  b.black();
  for (int i = 0; i < 9; i++) b.bar(.192f + i * .0205f, .206f + i * .0205f, .072f, .0245f - .0006f * i, 12);
  b.bar(.188f, .380f, .072f, .0205f, 12);
  b.st = S(0x202226, M_METAL, .50f, 0, .45f);
  b.bar(.375f, .560f, .074f, .0078f, 10);
  b.bar(.548f, .585f, .074f, .0112f, 10);
  for (int i = 0; i < 3; i++) b.box({.556f + i * .009f, 0, .074f}, {.0018f, .0116f, .0035f});
  b.hollow(.585f, .074f, .011f, .0048f);
  b.slab({{.415f, .072f}, {.440f, .072f}, {.424f, .134f}, {.417f, .134f}}, .0042f, .0015f);
  b.black();
  b.grip(.34f, .054f, .0135f);
  b.slab({{-.070f, .054f}, {-.070f, .092f}, {-.120f, .092f}, {-.310f, .094f}, {-.315f, -.028f}, {-.290f, -.030f}, {-.130f, .046f}}, .0155f, .006f);
  b.rubber();
  b.slab({{-.312f, .096f}, {-.322f, .094f}, {-.327f, -.030f}, {-.314f, -.030f}}, .0165f, .004f);
  b.st = S(0x202226, M_METAL, .50f, 0, .45f);
  b.guard(.012f, .064f, .040f, .036f);
  b.slab({{.074f, .000f}, {.126f, -.006f}, {.130f, .040f}, {.074f, .040f}}, .0145f, .003f);
  b.worn();
  b.box({.045f, -.0136f, .088f}, {.028f, .0010f, .007f});
  b.cyl({-.010f, .0155f, .064f}, {-.010f, .0190f, .064f}, .0055f, .0055f, 8);
  done(body[WP_RIFLE]);
  b.st = S(0x35383d, M_METAL, .45f, 0, .6f);
  b.X = mTrans({.100f, 0, .010f});
  b.slab({{-.023f, .010f}, {.022f, .004f}, {.030f, -.070f}, {-.016f, -.078f}}, .0108f, .003f);
  b.slab({{-.016f, -.074f}, {.030f, -.068f}, {.050f, -.142f}, {.006f, -.156f}}, .0108f, .003f);
  b.worn();
  for (float s : {-1.f, 1.f}) b.slab({{-.004f, -.010f}, {.010f, -.012f}, {.016f, -.066f}, {.002f, -.068f}}, .0006f, .0002f, .0110f * s);
  done(part[WP_RIFLE][0]);

  // --- hunting rifle: a long walnut stock and good glass
  b.walnut();
  b.slab({{-.060f, .034f}, {-.050f, .062f}, {.150f, .062f}, {.340f, .062f}, {.352f, .048f}, {.330f, .034f}, {.120f, .020f}, {-.020f, .022f}}, .0195f, .007f);
  b.slab({{-.020f, .024f}, {-.056f, .062f}, {-.105f, .044f}, {-.092f, -.004f}, {-.050f, -.034f}, {-.026f, -.030f}, {-.014f, .000f}}, .0160f, .006f);
  b.slab({{-.090f, -.006f}, {-.100f, .050f}, {-.160f, .070f}, {-.325f, .062f}, {-.332f, -.066f}, {-.296f, -.072f}}, .0190f, .008f);
  b.st = S(0x3a2415, M_WOOD, .7f);
  b.ribs(.180f, .290f, 14, .0197f, .034f, .054f);
  b.rubber();
  b.slab({{-.324f, .064f}, {-.344f, .062f}, {-.350f, -.068f}, {-.331f, -.068f}}, .0195f, .005f);
  b.st = S(0x24262b, M_METAL, .26f, 0, .8f);
  b.slab({{-.050f, .058f}, {.150f, .058f}, {.150f, .084f}, {-.042f, .084f}}, .0150f, .005f);
  b.cyl({.148f, 0, .070f}, {.290f, 0, .070f}, .0135f, .0100f, 14);
  b.cyl({.290f, 0, .070f}, {.735f, 0, .070f}, .0100f, .0078f, 14);
  b.hollow(.735f, .070f, .008f, .0045f);
  b.box({.715f, 0, .082f}, {.007f, .0014f, .006f});
  b.guard(.000f, .058f, .024f, .030f);
  b.black();  // the telescope
  b.bar(-.020f, .160f, .118f, .0128f, 14);
  b.cyl({.150f, 0, .118f}, {.180f, 0, .118f}, .0128f, .0215f, 16);
  b.bar(.180f, .232f, .118f, .0215f, 16);
  b.cyl({-.052f, 0, .118f}, {-.020f, 0, .118f}, .0180f, .0128f, 16);
  b.bar(-.078f, -.052f, .118f, .0180f, 16);
  b.cyl({.062f, 0, .118f}, {.062f, 0, .142f}, .0095f, .0095f, 12);
  b.cyl({.062f, 0, .118f}, {.062f, -.024f, .118f}, .0095f, .0095f, 12);
  b.steel();
  for (float x : {.012f, .118f}) b.slab({{x - .008f, .082f}, {x + .008f, .082f}, {x + .008f, .132f}, {x - .008f, .132f}}, .0140f, .004f);
  b.st = S(0x3f5fa0, M_METAL, .05f, .05f, 1.f);
  b.bar(.2305f, .2328f, .118f, .0188f, 16);
  b.bar(-.0788f, -.0770f, .118f, .0150f, 16);
  b.st = S(0x5a3a1e, M_CLOTH, .9f);  // the sling
  b.tube({{.300f, .004f, .032f}, {.170f, .012f, -.022f}, {.020f, .016f, -.072f}, {-.150f, .012f, -.084f}, {-.270f, .004f, -.060f}}, .0045f, 6);
  done(body[WP_HUNTING]);
  b.nickel();
  b.bar(-.058f, .055f, .072f, .0085f, 10);
  b.cyl({-.030f, 0, .072f}, {-.036f, -.042f, .050f}, .0042f, .0042f, 7);
  b.st = S(0x141518, M_PLAIN, .4f);
  b.ball({-.037f, -.046f, .048f}, {.0085f, .0085f, .0085f}, 10, 7);
  done(part[WP_HUNTING][0]);

  // --- minigun: held by a spade grip behind and a handle on top
  {
    const float z = SPIN_Z;
    b.park();
    b.cyl({.02f, 0, z}, {.24f, 0, z}, .066f, .066f, 20);
    b.cyl({.24f, 0, z}, {.275f, 0, z}, .066f, .052f, 20);
    b.cyl({-.010f, 0, z}, {.02f, 0, z}, .040f, .066f, 20);
    b.worn();
    for (int i = 0; i < 8; i++) {
      const float a = TAU * i / 8;
      b.cyl({.236f, sinf(a) * .058f, z + cosf(a) * .058f}, {.246f, sinf(a) * .058f, z + cosf(a) * .058f}, .0055f, .0055f, 6);
    }
    b.bar(.10f, .112f, z, .0695f, 20);
    b.black();
    b.grip(.05f, .054f, .0155f);
    b.st = S(0x1b1d21, M_METAL, .5f, 0, .4f);
    b.slab({{-.034f, -.070f}, {.030f, -.066f}, {.030f, -.044f}, {-.034f, -.050f}}, .014f, .004f);
    b.slab({{-.034f, .040f}, {.055f, .036f}, {.055f, .058f}, {-.034f, .056f}}, .012f, .004f);
    b.slab({{.034f, -.020f}, {.055f, -.028f}, {.055f, .050f}, {.034f, .050f}}, .012f, .004f);
    b.st = S(0xb8261c, M_PLAIN, .5f);
    b.box({.012f, 0, .028f}, {.006f, .008f, .008f});
    b.st = S(0x1b1d21, M_METAL, .5f, 0, .4f);  // top handle
    b.slab({{.105f, -.026f}, {.125f, -.026f}, {.135f, .105f}, {.118f, .105f}}, .0085f, .003f);
    b.slab({{.268f, -.030f}, {.286f, -.030f}, {.286f, .105f}, {.270f, .105f}}, .0085f, .003f);
    b.rubber();
    b.bar(.112f, .292f, .112f, .0155f, 12);
    b.paint(0x3c4433, .7f);  // the box of belts, slung underneath
    b.roundBox({.105f, .012f, z - .135f}, {.105f, .068f, .066f}, .010f);
    b.st = S(0xd8b23a, M_PAINT, .6f);
    b.box({.105f, -.0568f, z - .125f}, {.060f, .0008f, .009f});
    b.box({.105f, -.0568f, z - .152f}, {.040f, .0008f, .005f});
    b.brass_();
    for (int i = 0; i < 9; i++) {
      const float u = i / 8.f, y = -.052f - .034f * sinf(PI * u), zz = lerp(z - .070f, z + .010f, u);
      b.cyl({.055f, y, zz}, {.100f, y, zz}, .0058f, .0058f, 7);
      b.cyl({.100f, y, zz}, {.116f, y, zz}, .0045f, .0012f, 7);
    }
    b.black();
    b.tube({{-.004f, .035f, z}, {-.050f, .055f, z - .05f}, {-.020f, .060f, z - .13f}, {.02f, .055f, z - .14f}}, .0085f, 7);
    done(body[WP_MINIGUN]);
    b.st = S(0x3a3d42, M_METAL, .32f, 0, .8f);
    for (int i = 0; i < 6; i++) {
      const float a = TAU * i / 6, y = sinf(a) * .032f, q = cosf(a) * .032f;
      b.cyl({-.03f, y, q}, {.41f, y, q}, .0092f, .0085f, 9);
      b.st = S(0x050506, M_PLAIN, .9f);
      b.cyl({.408f, y, q}, {.4108f, y, q}, .0052f, .0052f, 8);
      b.st = S(0x3a3d42, M_METAL, .32f, 0, .8f);
    }
    b.worn();
    for (float x : {.09f, .23f, .372f}) b.cyl({x, 0, 0}, {x + .014f, 0, 0}, .0455f, .0455f, 18);
    b.cyl({-.03f, 0, 0}, {.40f, 0, 0}, .0095f, .0095f, 8);
    done(part[WP_MINIGUN][0]);
  }

  // --- hand grenade
  b.st = S(0x3b4a26, M_PAINT, .55f);
  ring({R1(-.046f, .010f, 0x36431f), R1(-.040f, .024f, 0x3b4a26), R1(-.012f, .0325f, 0x415229), R1(.018f, .0305f, 0x415229), R1(.036f, .018f, 0x3b4a26)}, M_PAINT,
       .55f, 14);
  b.st = S(0x2b3519, M_PAINT, .7f);
  for (int i = 0; i < 4; i++) b.cyl({0, 0, -.030f + i * .017f}, {0, 0, -.026f + i * .017f}, .0318f - .001f * abs(i - 1), .0318f - .001f * abs(i - 1), 14);
  for (int i = 0; i < 8; i++) {
    const float a = TAU * i / 8;
    b.X = mQuat(qaxis({0, 0, 1}, a));
    b.slab({{.028f, -.034f}, {.0325f, -.030f}, {.0325f, .020f}, {.027f, .028f}}, .0018f, .0005f);
  }
  b.X = mat4();
  b.st = S(0xd8b23a, M_PAINT, .6f);
  b.cyl({0, 0, .028f}, {0, 0, .032f}, .0235f, .0215f, 14, false);
  b.worn();
  b.cyl({0, 0, .034f}, {0, 0, .060f}, .0105f, .0090f, 10);
  b.steel();
  b.slab({{-.004f, .056f}, {.020f, .058f}, {.030f, .052f}, {.0385f, .010f}, {.0365f, -.026f}, {.0345f, -.026f}, {.0360f, .010f}, {.0270f, .046f}, {-.004f, .050f}}, .0055f,
         .0012f);
  for (int i = 0; i < 10; i++) {
    const float a = TAU * i / 10, c = TAU * (i + 1) / 10;
    b.cyl({-.014f + cosf(a) * .011f, .012f, .055f + sinf(a) * .011f}, {-.014f + cosf(c) * .011f, .012f, .055f + sinf(c) * .011f}, .0014f, .0014f, 5, false);
  }
  done(body[WP_GRENADE]);

  // --- molotov: a brown bottle, a label, a rag that burns
  ring({R1(-.105f, .030f, 0x3a2208), R1(-.098f, .0345f, 0x4a2c0c), R1(.020f, .0345f, 0x4a2c0c), R1(.050f, .026f, 0x51310e), R1(.075f, .0135f, 0x51310e),
        R1(.120f, .0120f, 0x51310e), R1(.126f, .0145f, 0x51310e), R1(.136f, .0140f, 0x51310e)}, M_PLAIN, .10f, 16);
  b.st = S(0xd9cfae, M_PAINT, .8f);
  b.cyl({0, 0, -.070f}, {0, 0, -.005f}, .0350f, .0350f, 16, false);
  b.st = S(0x9c2015, M_PAINT, .7f);
  b.cyl({0, 0, -.048f}, {0, 0, -.026f}, .0353f, .0353f, 16, false);
  ring({R1(.120f, .0110f, 0xcfc4a4), R1(.146f, .0130f, 0xc9bb95), R1(.170f, .0085f, 0x7a6a48), Ring{{.012f, .004f, .186f}, {.004f, 0, 0}, {0, .004f, 0}, rgb(0x221a10)}},
       M_CLOTH, .9f, 9);
  done(body[WP_MOLOTOV]);
  ring({R1(0, .010f, 0xffb040), R1(.022f, .017f, 0xffa030), R1(.052f, .011f, 0xff8418), R1(.090f, .001f, 0xff5a08)}, M_GLOW, .5f, 9);
  for (auto &q : m.v) q.m[2] = MB::b8(.9f);
  done(part[WP_MOLOTOV][0]);

  // --- grenade launcher with a drum of six
  b.park();
  b.bar(.175f, .455f, .070f, .0265f, 18);
  b.bar(.435f, .462f, .070f, .0300f, 18);
  b.hollow(.462f, .070f, .029f, .0215f);
  b.slab({{-.065f, .044f}, {.055f, .030f}, {.055f, .128f}, {-.030f, .120f}, {-.070f, .092f}}, .0175f, .006f);
  b.slab({{.050f, .118f}, {.200f, .110f}, {.200f, .126f}, {.050f, .134f}}, .010f, .003f);
  b.bar(.045f, .185f, .012f, .0080f, 10);
  b.black();
  b.grip(.26f, .056f, .0160f);
  b.X = mTrans({.270f, 0, .0f}) * mQuat(qaxis({0, 1, 0}, .06f));
  b.roundBox({0, 0, -.012f}, {.0190f, .0165f, .058f}, .006f);
  b.X = mat4();
  b.slab({{-.068f, .056f}, {-.066f, .096f}, {-.290f, .086f}, {-.296f, -.034f}, {-.262f, -.034f}, {-.215f, .040f}}, .0160f, .006f);
  b.rubber();
  b.slab({{-.290f, .090f}, {-.312f, .088f}, {-.318f, -.040f}, {-.296f, -.040f}}, .0205f, .006f);
  b.park();
  b.guard(.016f, .070f, .040f, .034f);
  b.slab({{.300f, .095f}, {.312f, .095f}, {.310f, .138f}, {.302f, .138f}}, .0035f, .001f);
  b.slab({{.020f, .124f}, {.032f, .124f}, {.032f, .144f}, {.022f, .144f}}, .0100f, .002f);
  done(body[WP_LAUNCHER]);
  b.st = S(0x2c2f2a, M_METAL, .52f, 0, .5f);
  b.cyl({-.058f, 0, 0}, {.058f, 0, 0}, .0580f, .0580f, 24);
  for (int i = 0; i < 6; i++) {
    const float a = TAU * i / 6;
    b.st = S(0x17181a, M_METAL, .5f, 0, .5f);
    b.box({.0f, sinf(a) * .0560f, cosf(a) * .0560f}, {.046f, .0060f, .0060f});
    const float c = a + TAU / 12;
    b.st = S(0xb87a20, M_PAINT, .4f);
    b.cyl({.0555f, sinf(c) * .036f, cosf(c) * .036f}, {.0605f, sinf(c) * .036f, cosf(c) * .036f}, .0165f, .0130f, 12);
    b.st = S(0x9a9da2, M_METAL, .3f, 0, .9f);
    b.cyl({-.0600f, sinf(c) * .036f, cosf(c) * .036f}, {-.0560f, sinf(c) * .036f, cosf(c) * .036f}, .0170f, .0170f, 12);
  }
  done(part[WP_LAUNCHER][0]);

  // --- rocket launcher: a green tube on the shoulder
  b.paint(0x47502f, .6f);
  b.bar(-.420f, .600f, .125f, .0430f, 20);
  b.cyl({-.560f, 0, .125f}, {-.420f, 0, .125f}, .0700f, .0430f, 20);
  b.cyl({.600f, 0, .125f}, {.660f, 0, .125f}, .0430f, .0540f, 20);
  b.st = S(0x050506, M_PLAIN, .95f);
  b.cyl({-.5612f, 0, .125f}, {-.5590f, 0, .125f}, .0610f, .0610f, 18);
  b.cyl({.6590f, 0, .125f}, {.6612f, 0, .125f}, .0460f, .0460f, 18);
  b.st = S(0xd8b23a, M_PAINT, .6f);
  b.bar(.360f, .378f, .125f, .0438f, 20);
  b.st = S(0xd9d4c4, M_PAINT, .6f);
  for (float s : {-1.f, 1.f}) b.box({.10f, .0436f * s, .128f}, {.075f, .0008f, .006f}), b.box({.08f, .0432f * s, .113f}, {.050f, .0008f, .004f});
  b.black();
  b.bar(-.180f, -.020f, .125f, .0470f, 20);  // pad on the shoulder
  b.grip(.16f, .056f, .0150f);
  b.slab({{-.040f, .046f}, {.085f, .046f}, {.085f, .086f}, {-.040f, .086f}}, .0120f, .004f);
  b.guard(.016f, .070f, .044f, .034f);
  b.X = mTrans({.210f, 0, .022f});
  b.roundBox({0, 0, .000f}, {.0175f, .0150f, .058f}, .006f);
  b.X = mat4();
  b.slab({{.190f, .072f}, {.232f, .072f}, {.232f, .090f}, {.190f, .090f}}, .0120f, .003f);
  b.st = S(0x1b1d21, M_METAL, .5f, 0, .4f);  // sight, on the left, before his eye
  b.box({.040f, .052f, .150f}, {.020f, .010f, .008f});
  b.roundBox({.040f, .068f, .176f}, {.060f, .016f, .022f}, .006f);
  b.st = S(0x5a1414, M_METAL, .06f, .10f, 1.f);
  b.box({.1006f, .068f, .176f}, {.0008f, .012f, .016f});
  done(body[WP_ROCKET]);
  b.paint(0x4d5a30, .5f);
  ring({X1(.560f, .125f, .0360f, .0360f, 0x4d5a30), X1(.690f, .125f, .0440f, .0440f, 0x4d5a30), X1(.740f, .125f, .0420f, .0420f, 0x56643a),
        X1(.840f, .125f, .0140f, .0140f, 0x56643a), X1(.862f, .125f, .0060f, .0060f, 0xb9a060)}, M_PAINT, .5f, 16);
  b.st = S(0xb8261c, M_PAINT, .6f);
  b.bar(.700f, .712f, .125f, .0448f, 16);
  done(part[WP_ROCKET][0]);

  // --- flamethrower: a pipe, a grip, two gas bottles, somebody's idea of a pilot light
  b.st = S(0x7d3a22, M_METAL, .6f, 0, .5f);
  b.bar(-.060f, .560f, .066f, .0145f, 12);
  b.worn();
  b.bar(.540f, .690f, .066f, .0225f, 14);
  for (int i = 0; i < 5; i++)
    for (int k = 0; k < 6; k++) {
      const float a = TAU * k / 6 + i * .5f;
      const Finish q = b.st;
      b.st = S(0x050506, M_PLAIN, .9f);
      b.cyl({.560f + i * .026f, sinf(a) * .0215f, .066f + cosf(a) * .0215f}, {.560f + i * .026f, sinf(a) * .0232f, .066f + cosf(a) * .0232f}, .0050f, .0050f, 6);
      b.st = q;
    }
  b.hollow(.690f, .066f, .022f, .0175f);
  b.steel();
  b.tube({{.200f, .018f, .040f}, {.420f, .020f, .034f}, {.640f, .010f, .030f}, {.700f, 0, .036f}}, .0042f, 6);
  b.black();
  b.grip(.22f, .056f, .0150f);
  b.guard(.016f, .070f, .044f, .034f);
  b.st = S(0x23252a, M_METAL, .5f, 0, .5f);
  b.slab({{-.080f, .040f}, {.120f, .040f}, {.120f, .090f}, {-.080f, .090f}}, .0190f, .005f);
  b.rubber();
  b.X = mTrans({.330f, 0, .010f});
  b.roundBox({0, 0, 0}, {.0190f, .0160f, .050f}, .006f);
  b.X = mat4();
  for (float s : {-1.f, 1.f}) {  // the bottles, under the pipe
    b.paint(s > 0 ? 0xb8261c : 0x2f5f86, .38f);
    ring({Ring{{.055f, .046f * s, -.105f}, {0, .012f, 0}, {0, 0, .012f}, rgb(s > 0 ? 0xb8261c : 0x2f5f86)},
          Ring{{.070f, .046f * s, -.105f}, {0, .038f, 0}, {0, 0, .038f}, rgb(s > 0 ? 0xb8261c : 0x2f5f86)},
          Ring{{.095f, .046f * s, -.105f}, {0, .044f, 0}, {0, 0, .044f}, rgb(s > 0 ? 0xb8261c : 0x2f5f86)},
          Ring{{.260f, .046f * s, -.105f}, {0, .044f, 0}, {0, 0, .044f}, rgb(s > 0 ? 0xb8261c : 0x2f5f86)},
          Ring{{.284f, .046f * s, -.105f}, {0, .034f, 0}, {0, 0, .034f}, rgb(s > 0 ? 0xb8261c : 0x2f5f86)},
          Ring{{.294f, .046f * s, -.105f}, {0, .010f, 0}, {0, 0, .010f}, rgb(0x8f949c)}}, M_PAINT, .38f, 16);
    b.brass_();
    b.cyl({.292f, .046f * s, -.105f}, {.318f, .046f * s, -.105f}, .0075f, .0075f, 8);
    b.cyl({.306f, .046f * s, -.092f}, {.306f, .046f * s, -.118f}, .0110f, .0110f, 8);
    b.black();
    b.tube({{.316f, .046f * s, -.105f}, {.350f, .040f * s, -.090f}, {.300f, .026f * s, -.030f}, {.200f, .012f * s, .038f}}, .0062f, 6);
  }
  b.st = S(0x8f949c, M_METAL, .35f, 0, .9f);
  for (float x : {.115f, .235f}) {
    b.slab({{x - .008f, -.064f}, {x + .008f, -.064f}, {x + .008f, .052f}, {x - .008f, .052f}}, .0060f, .002f);
    b.box({x, 0, -.0600f}, {.008f, .092f, .0025f});
    b.box({x, 0, -.1510f}, {.008f, .060f, .0025f});
    for (float s : {-1.f, 1.f}) b.box({x, .0918f * s, -.105f}, {.008f, .0020f, .044f});
  }
  b.steel();
  b.cyl({.150f, -.019f, .066f}, {.150f, -.036f, .066f}, .0190f, .0190f, 14);  // the gauge
  b.st = S(0xf0ead8, M_PAINT, .5f);
  b.cyl({.150f, -.036f, .066f}, {.150f, -.0368f, .066f}, .0165f, .0165f, 14);
  b.st = S(0xc02015, M_PAINT, .5f);
  b.box({.156f, -.0372f, .072f}, {.008f, .0004f, .0014f});
  done(body[WP_FLAMER]);
  ring({X1(0, 0, .0045f, .0045f, 0x70a8ff), X1(.014f, 0, .0090f, .0090f, 0x8fb8ff), X1(.034f, .003f, .0070f, .0070f, 0xffb050), X1(.066f, .010f, .0008f, .0008f, 0xff7818)},
       M_GLOW, .5f, 8);
  for (auto &q : m.v) q.m[2] = MB::b8(.9f);
  done(part[WP_FLAMER][0]);

  // --- CON-ARC: a transformer from a manhole, porcelain, copper, a car battery
  b.st = S(0x2e5a7d, M_PAINT, .45f);
  b.slab({{-.090f, .036f}, {.160f, .036f}, {.175f, .060f}, {.165f, .112f}, {-.070f, .112f}, {-.095f, .090f}}, .0300f, .008f);
  b.st = S(0xe8e4d8, M_PAINT, .5f);
  for (float s : {-1.f, 1.f}) b.box({.050f, .0304f * s, .092f}, {.070f, .0006f, .0085f});
  b.st = S(0xd8b23a, M_PAINT, .5f);
  for (float s : {-1.f, 1.f})
    for (int i = 0; i < 6; i++) {
      b.X = mTrans({-.050f + i * .034f, .0304f * s, .056f}) * mQuat(qaxis({0, 1, 0}, .6f));
      b.box({0, 0, 0}, {.0050f, .0006f, .0150f});
    }
  b.X = mat4();
  b.st = S(0x23252a, M_METAL, .5f, 0, .5f);
  b.bar(.160f, .520f, .070f, .0120f, 10);
  b.st = S(0xe9e3d3, M_PLAIN, .15f);  // porcelain
  for (int i = 0; i < 4; i++) {
    const float x = .372f + i * .032f;
    b.cyl({x, 0, .070f}, {x + .020f, 0, .070f}, .0330f - .003f * i, .0180f, 16);
  }
  b.brass_();
  b.ball({.520f, 0, .070f}, {.0220f, .0220f, .0220f}, 16, 10);
  for (int k = 0; k < 3; k++) {  // a fork of three horns
    const float a = TAU * k / 3 + PI / 2;
    const vec3 o{0, cosf(a), sinf(a)};
    b.tube({vec3{.515f, 0, .070f} + o * .018f, vec3{.545f, 0, .070f} + o * .044f, vec3{.580f, 0, .070f} + o * .040f, vec3{.605f, 0, .070f} + o * .022f}, .0040f, 6);
  }
  b.black();
  b.grip(.24f, .056f, .0150f);
  b.guard(.016f, .070f, .040f, .034f);
  b.X = mTrans({.270f, 0, .010f});
  b.roundBox({0, 0, -.004f}, {.0190f, .0165f, .046f}, .006f);
  b.X = mat4();
  b.st = S(0x17181a, M_PLAIN, .55f);  // the battery
  b.roundBox({.150f, 0, -.085f}, {.080f, .050f, .048f}, .006f);
  b.st = S(0xb8261c, M_PAINT, .5f);
  b.box({.150f, 0, -.046f}, {.074f, .046f, .0030f});
  for (float s : {-1.f, 1.f}) b.box({.150f, .0503f * s, -.088f}, {.045f, .0006f, .014f});
  b.st = S(0x9a9da2, M_METAL, .3f, 0, .9f);
  for (float s : {-1.f, 1.f}) b.cyl({.205f, .026f * s, -.042f}, {.205f, .026f * s, -.026f}, .0075f, .0065f, 8);
  b.st = S(0xb8261c, M_RUBBER, .5f);
  b.tube({{.205f, .026f, -.026f}, {.235f, .044f, .004f}, {.200f, .046f, .040f}, {.140f, .034f, .062f}}, .0052f, 7);
  b.st = S(0x101012, M_RUBBER, .5f);
  b.tube({{.205f, -.026f, -.026f}, {.240f, -.046f, .000f}, {.200f, -.048f, .040f}, {.130f, -.034f, .062f}}, .0052f, 7);
  b.st = S(0x3a3d42, M_METAL, .4f, 0, .7f);
  for (float x : {.095f, .205f}) b.slab({{x - .007f, -.050f}, {x + .007f, -.050f}, {x + .007f, .045f}, {x - .007f, .045f}}, .0050f, .001f);
  b.steel();
  b.cyl({-.020f, 0, .112f}, {-.020f, 0, .132f}, .0200f, .0200f, 14);
  b.st = S(0xe8f4ff, M_GLOW, .4f, .35f);
  b.cyl({-.020f, 0, .132f}, {-.020f, 0, .1335f}, .0165f, .0165f, 14);
  done(body[WP_ARC]);
  for (int k = 0; k < PARTS; k++) {  // the coil, cold, warm and white
    b.st = k == 0 ? S(0xb0622c, M_METAL, .25f, .02f, .9f) : k == 1 ? S(0xff9a50, M_METAL, .3f, .35f, .9f) : S(0xbfe4ff, M_GLOW, .3f, .75f);
    for (int i = 0; i < 11; i++) {
      const float x = .186f + i * .0155f;
      if (x > .245f && x < .296f) continue;  // room for the hand
      b.cyl({x, 0, .070f}, {x + .0105f, 0, .070f}, .0250f, .0250f, 16);
    }
    done(part[WP_ARC][k]);
  }

  // --- nail gun: a yellow magnesium body, the strip in front of the hand
  b.paint(0xe0a01c, .42f);
  b.slab({{-.045f, .034f}, {.100f, .030f}, {.150f, .044f}, {.150f, .082f}, {.128f, .108f}, {-.020f, .112f}, {-.050f, .090f}}, .0300f, .010f);
  b.black();
  b.cyl({-.052f, 0, .072f}, {-.030f, 0, .072f}, .0330f, .0360f, 18);
  b.grip(.10f, .058f, .0170f);
  b.guard(.018f, .066f, .034f, .034f);
  b.roundBox({-.012f, 0, -.082f}, {.036f, .0300f, .020f}, .006f);  // battery
  b.st = S(0xe0a01c, M_PAINT, .42f);
  b.box({-.012f, 0, -.066f}, {.030f, .0305f, .003f});
  b.st = S(0x1b1d21, M_PLAIN, .55f);
  for (float s : {-1.f, 1.f}) b.box({.045f, .0302f * s, .072f}, {.044f, .0006f, .014f});
  b.st = S(0xf2ead8, M_PAINT, .5f);
  for (float s : {-1.f, 1.f}) b.box({.045f, .0308f * s, .075f}, {.034f, .0005f, .005f});
  b.steel();
  b.slab({{.146f, .046f}, {.205f, .052f}, {.205f, .074f}, {.146f, .080f}}, .0110f, .003f);
  b.cyl({.203f, 0, .062f}, {.225f, 0, .062f}, .0085f, .0060f, 10);
  b.hollow(.225f, .062f, .006f, .0032f);
  b.black();
  b.slab({{.196f, .050f}, {.222f, .052f}, {.222f, .058f}, {.196f, .058f}}, .0130f, .002f);
  done(body[WP_NAILGUN]);
  b.st = S(0x2a2c31, M_METAL, .45f, 0, .5f);
  b.slab({{.150f, .046f}, {.186f, .050f}, {.052f, -.078f}, {.018f, -.078f}}, .0105f, .003f);
  b.brass_();
  for (int i = 0; i < 9; i++) {
    const float u = i / 8.f;
    b.cyl({lerp(.160f, .040f, u), -.0112f, lerp(.040f, -.070f, u)}, {lerp(.178f, .058f, u), -.0112f, lerp(.042f, -.068f, u)}, .0018f, .0018f, 5);
  }
  done(part[WP_NAILGUN][0]);
}

// ---- in the hand ----------------------------------------------------------------
vec3 Armory::magAt(int w) {
  switch (w) {
    case WP_PISTOL:
      return {-.014f, 0, -.062f};
    case WP_SMG:
      return {.085f, 0, -.03f};
    case WP_AUTOSHOT:
      return {.118f, 0, -.07f};
    case WP_RIFLE:
      return {.115f, 0, -.07f};
    case WP_NAILGUN:
      return {.075f, 0, -.05f};
    case WP_ARC:
      return {.150f, .02f, -.12f};
    case WP_MINIGUN:
      return {.105f, .05f, -.27f};
    case WP_FLAMER:
      return {.18f, .06f, -.14f};
    case WP_SHOTGUN:
      return {.10f, 0, .024f};
    case WP_HUNTING:
      return {.03f, 0, .10f};
    case WP_MAGNUM:
      return {.03f, .02f, .06f};
    case WP_LAUNCHER:
      return {.12f, .04f, .07f};
    case WP_ROCKET:
      return {.70f, 0, .125f};
    case WP_CHAINSAW:
      return {.12f, 0, .12f};
    default:
      return {.05f, 0, 0};
  }
}

float Armory::magSlip(int w, float u, bool &seen) {
  seen = true;
  if (u < 0 || WEAPON[w].load != WL_CLIP) return 0;
  if (u < .16f) return 0;
  if (u < .36f) {
    seen = u < .32f;
    return .30f * smooth(.16f, .36f, u);
  }
  seen = u > .48f;
  return .30f * smooth(.74f, .48f, u);
}

void Armory::draw(int w, const mat4 &X, const ArmS &a) {
  if (w <= 0 || w >= WP_N) return;
  if (!made) make();
  R.inst(&body[w], X);
  const float u = a.reload, back = a.work;
  bool seen = true;
  const float slip = magSlip(w, u, seen);
  auto put = [&](int k, const mat4 &q) { R.inst(&part[w][k], X * q); };
  switch (w) {
    case WP_PISTOL: {
      const float held = u > .3f && u < .88f ? 1.f : 0;  // locked open until the new magazine is in
      put(0, mTrans({-.036f * std::max(back, held), 0, 0}));
      break;
    }
    case WP_MAGNUM: {
      const float out_ = u < 0 ? 0 : smooth(.05f, .16f, u) * smooth(.94f, .84f, u);
      put(0, mTrans({.034f, .038f * out_, .074f - .012f * out_}) * mQuat(qaxis({1, 0, 0}, a.turn)));
      put(1, mTrans({-.020f, 0, .086f}) * mQuat(qaxis({0, 1, 0}, .8f * back - .1f)));
      break;
    }
    case WP_SMG:
    case WP_RIFLE:
    case WP_NAILGUN:
      if (seen) put(0, mTrans({-.05f * slip, 0, -slip}));
      break;
    case WP_AUTOSHOT:
      if (seen) put(0, mTrans({0, 0, -slip}) * (w == WP_AUTOSHOT ? mTrans({.118f, 0, -.022f}) * mQuat(qaxis({0, 1, 0}, a.turn)) * mTrans({-.118f, 0, .022f}) : mat4()));
      break;
    case WP_SHOTGUN:
      put(0, mTrans({-.085f * back, 0, 0}));
      break;
    case WP_HUNTING:
      put(0, mTrans({-.075f * smooth(.25f, .7f, back), 0, .072f}) * mQuat(qaxis({1, 0, 0}, 1.05f * smooth(0, .25f, back))) * mTrans({0, 0, -.072f}));
      break;
    case WP_MINIGUN:
      put(0, mTrans({SPIN_X, 0, SPIN_Z}) * mQuat(qaxis({1, 0, 0}, a.turn)));
      break;
    case WP_LAUNCHER:
      put(0, mTrans({.115f, 0, .070f}) * mQuat(qaxis({1, 0, 0}, a.turn)));
      break;
    case WP_ROCKET:
      if (a.glow > .5f) put(0, mTrans({.42f * (u < 0 ? 0 : smooth(.80f, .55f, u)), 0, 0}));
      break;
    case WP_CHAINSAW:
      put(((int)floorf(a.turn * 3) & 1), mTrans({0, 0, .0006f * sinf(a.turn * 9)}));
      break;
    case WP_ARC:
      put(a.glow < .12f ? 0 : a.glow < .6f ? 1 : 2, mat4());
      break;
    case WP_FLAMER: {
      const float f = .8f + .3f * sinf(a.turn * 5) + .2f * sinf(a.turn * 13.7f);
      put(0, mTrans({.702f, 0, .040f}) * mQuat(qaxis({0, 1, 0}, -.35f)) * mScale(f));
      R.light(xform(X, {.76f, 0, .06f}), vec3{.9f, .45f, .16f} * (.35f * f), 1.6f);
      break;
    }
    case WP_MOLOTOV: {
      const float f = .85f + .3f * sinf(a.turn * 5) + .2f * sinf(a.turn * 11.3f);
      const vec3 p = xform(X, {.012f, .004f, .180f});
      const vec3 y = norm(vec3{.12f * sinf(a.turn * 3), 1, .12f * cosf(a.turn * 2.3f)}), x = norm(cross(y, vec3{0, 0, 1})), z = cross(x, y);
      R.inst(&part[w][0], frame(x, z * -1.f, y, p, f));
      R.light(p + y * .06f, vec3{1.f, .52f, .18f} * (1.1f * f), 3.4f);
      break;
    }
    default:
      break;
  }
}

float Armory::length(int w) {
  static const float L[WP_N] = {.2f, .85f, .20f, .58f, .82f, .60f, .76f, .29f, 1.01f, .82f, .91f, 1.09f, .74f, .11f, .30f, .78f, 1.42f, .77f, .70f, .28f};
  return L[w];
}

void Armory::show(int w, const mat4 &X) {
  static const float mid[WP_N] = {0, .29f, .055f, .075f, .20f, .22f, .29f, .10f, .15f, .085f, .13f, .19f, .34f, 0, .03f, .07f, .15f, .31f, .26f, .09f};
  ArmS a;
  a.glow = w == WP_ROCKET ? 1.f : 0;
  const bool club = isMelee(w) && w != WP_CHAINSAW;
  // guns lie as they are built, along x and z; what is built along z is turned over
  draw(w, club ? X * mQuat(qaxis({0, 1, 0}, PI / 2)) * mTrans({0, 0, -mid[w]}) : X * mTrans({-mid[w], 0, w == WP_ROCKET ? -.1f : isThrown(w) ? 0 : -.04f}), a);
}

// ---- brass ------------------------------------------------------------------------
void Brass::toss(int kind, vec3 p, vec3 v) {
  static Rng r(909);
  Bit &b = bit[at++ % MAX];
  b.p = p;
  b.v = v + r.dir() * .35f;
  b.ax = norm(r.dir() + vec3{0, .2f, 0});
  b.spin = r.r(9, 26) * (kind >= MAG_S && kind != CASE_40 ? .3f : 1.f);
  b.t = gTime;
  b.kind = kind;
  b.y = W.ground(p.x, p.z, p.y).y + (kind == DRUM ? .04f : .012f);
  // when it comes down
  const float h = std::max(.02f, p.y - b.y);
  b.hit = (b.v.y + sqrtf(b.v.y * b.v.y + 2 * 9.8f * h)) / 9.8f;
  if (kind != MAG_S && kind != MAG_L && kind != DRUM)
    snd.at(SX_CASING, vec3{p.x + b.v.x * b.hit, b.y, p.z + b.v.z * b.hit}, .22f, kind == SHELL_12 ? .55f : kind == CASE_40 ? .4f : r.r(.9f, 1.1f));
}

bool Brass::where(const Bit &b, float t, vec3 &p, float &turn) {
  float s = t - b.t;
  if (s < 0 || s > 26) return false;
  p = b.p;
  turn = b.spin * std::min(s, b.hit + .55f);
  if (s < b.hit) {
    p += b.v * s;
    p.y -= 4.9f * s * s;
    return true;
  }
  // two small hops, then it lies there
  vec3 v = b.v;
  p += flat(v) * b.hit;
  p.y = b.y;
  s -= b.hit;
  float up = (9.8f * b.hit - b.v.y) * .32f, k = .5f;
  for (int i = 0; i < 2; i++) {
    const float T = 2 * up / 9.8f;
    const float q = std::min(s, T);
    p += flat(v) * (k * q);
    if (s < T) {
      p.y = b.y + up * s - 4.9f * s * s;
      return true;
    }
    s -= T;
    up *= .4f;
    k *= .5f;
  }
  if (s > 22) p.y -= .02f * (s - 22);
  return true;
}

void Brass::draw(float t, vec3 eye) {
  if (!mesh[0].n) {
    Mesh m;
    Smith b(&m);
    auto round = [&](int k, float r, float l) {
      b.brass_();
      b.cyl({-l, 0, 0}, {l, 0, 0}, r, r, 8);
      b.cyl({-l, 0, 0}, {-l * .86f, 0, 0}, r * 1.12f, r * 1.12f, 8);
      mesh[k].upload(m);
      m.clear();
    };
    round(CASE_S, .0055f, .010f);
    round(CASE_L, .0058f, .024f);
    round(CASE_40, .020f, .024f);
    b.st = S(0xb01c14, M_PLAIN, .45f);
    b.cyl({-.012f, 0, 0}, {.032f, 0, 0}, .0098f, .0098f, 9);
    b.brass_();
    b.cyl({-.026f, 0, 0}, {-.010f, 0, 0}, .0105f, .0105f, 9);
    mesh[SHELL_12].upload(m);
    m.clear();
    b.blued();
    b.slab({{-.055f, -.010f}, {.055f, -.013f}, {.055f, .013f}, {-.055f, .012f}}, .0095f, .003f);
    mesh[MAG_S].upload(m);
    m.clear();
    b.worn();
    b.slab({{-.085f, -.022f}, {.080f, -.030f}, {.085f, .016f}, {-.080f, .022f}}, .0110f, .003f);
    mesh[MAG_L].upload(m);
    m.clear();
    b.park();
    b.cyl({0, -.034f, 0}, {0, .034f, 0}, .064f, .064f, 20);
    mesh[DRUM].upload(m);
  }
  for (const Bit &b : bit) {
    vec3 p;
    float a;
    if (!where(b, t, p, a)) continue;
    const float d = len(p - eye);
    if (d > (b.kind >= MAG_S ? 40 : 22)) continue;
    const bool rest = t - b.t > b.hit + .5f;
    const mat4 q = rest ? mYaw(b.spin * 7) : mQuat(qaxis(b.ax, a));
    R.inst(&mesh[b.kind], mTrans(p) * q);
  }
}
