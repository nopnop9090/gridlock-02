// GRIDLOCK '02 - car meshes on the GPU
#include "vehicles/car_art.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "render/gpu_mesh.h"
#include "vehicles/car_signs.h"
#include "world/world.h"
#include "people/skeleton.h"
#include "people/skinning.h"
#include "people/looks.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/car_skin.h"
#include "vehicles/car_build.h"
#include "vehicles/wheels.h"

void CarArt::wheelsFor(int k, std::vector<int> &w) {
  static const std::vector<int> t[] = {{WS_COVER, WS_POLICE},
                                       {WS_FIVE, WS_AERO, WS_MULTI},
                                       {WS_AERO, WS_FIVE, WS_MULTI},
                                       {WS_EXOTIC, WS_FIVE},
                                       {WS_MUSCLE, WS_FIVE},
                                       {WS_SIX, WS_FIVE},
                                       {WS_LIMO},
                                       {WS_POLICE},
                                       {WS_POLICE, WS_COVER},
                                       {WS_TRUCK},
                                       {WS_BUS}};
  w = t[k];
}

void CarArt::init() {
  struct Out {
    Mesh far;
    CarModel m[2];
    Mesh w[3][3];
  };
  std::vector<Out> out(VK_SPORTBIKE);
  World::parallel(VK_SPORTBIKE, [&](int k) {
    Out &q = out[k];
    CarDef d = CarBuild::defOf(k);
    for (int l = 0; l < 2; l++) {
      CarBuild b(k, l, d, q.m[l]);
      b.build();
    }
    CarModel f;
    CarBuild(k, 1, d, f).silhouette(q.far);
    std::vector<int> ws;
    wheelsFor(k, ws);
    for (size_t i = 0; i < ws.size(); i++)
      for (int l = 0; l < 3; l++) buildWheel(q.w[i][l], VEH[k].wheelR, VEH[k].wheelW, ws[i], l);
  });
  for (int k = 0; k < VK_SPORTBIKE; k++) {
    Out &q = out[k];
    for (int l = 0; l < 2; l++) {
      CarModel &m = q.m[l];
      m.body = road(m.body, VEH[k].wheelR);
      for (auto &a : m.part) a = road(a, VEH[k].wheelR);
      Lod &g = lod[k][l];
      Mesh w = m.body, p;
      g.body.upload(m.body);
      for (int i = 0; i < VP_N; i++) {
        if (!m.part[i].i.empty()) {
          g.part[i].upload(m.part[i]);
          addMesh(w, m.part[i]);
        }
        if (!m.pane[i].i.empty()) {
          g.pane[i].upload(m.pane[i]);
          addMesh(p, m.pane[i]);
        }
      }
      for (int i = 0; i < 4; i++)
        if (!m.dpane[i].i.empty()) {
          g.dpane[i].upload(m.dpane[i]);
          addMesh(p, m.dpane[i]);
        }
      g.whole.upload(w);
      if (!p.i.empty()) g.glass.upload(p);
      if (l) {
        addMesh(w, p);
        for (int i = 0; i < 4; i++) {
          Mesh t = q.w[0][1];
          vec3 h = hub(k, i, SUSP_REST);
          for (auto &v : t.v) {
            if (!(i & 1)) {
              v.p.x = -v.p.x;
              v.p.z = -v.p.z;
              v.n.x = -v.n.x;
              v.n.z = -v.n.z;
            }
            v.p += h;
          }
          addMesh(w, t);
        }
        mids[k].upload(w);
      }
    }
    CarModel &m = q.m[0];
    husk[k].body.upload(burnt(m.body));
    husk[k].wheel.upload(burnt(q.w[0][1]));
    if (!m.guts.i.empty()) husk[k].guts.upload(burnt(m.guts));
    for (int i = 0; i < VP_N; i++)
      if (!m.part[i].i.empty()) husk[k].part[i].upload(burnt(m.part[i]));
    for (int i = 0; i < LT_N; i++)
      if (!m.lit[i].i.empty()) lit[k][i].upload(m.lit[i]);
    if (!m.guts.i.empty()) guts[k].upload(m.guts);
    far[k].upload(q.far);
    shape[k] = q.far;
    std::vector<int> ws;
    wheelsFor(k, ws);
    wheels[k] = (int)ws.size();
    for (size_t i = 0; i < ws.size(); i++)
      for (int l = 0; l < 3; l++) wheel[k][i][l].upload(q.w[i][l]);
    for (int i = 0; i < VP_N; i++) {
      const Mesh &a = m.part[i].v.empty() ? m.pane[i] : m.part[i];
      vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
      for (auto &v : a.v) {
        lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)};
        hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)};
      }
      if (i >= VP_WHEEL_FL && i <= VP_WHEEL_RR) {
        const VehSpec &s = VEH[k];
        int c = i - VP_WHEEL_FL;
        vec3 h{c < 2 ? s.axF : s.axR, s.wheelR, c & 1 ? s.track : -s.track};
        lo = h - vec3{s.wheelR, s.wheelR, s.wheelW * .5f};
        hi = h + vec3{s.wheelR, s.wheelR, s.wheelW * .5f};
      }
      if (lo.x > hi.x) lo = hi = {0, VEH[k].cy, 0};
      mid[k][i] = (lo + hi) * .5f;
      size[k][i] = (hi - lo) * .5f;
      pivot[k][i] = len(m.pivot[i]) > 0 ? m.pivot[i] : mid[k][i];
    }
    for (int i = 0; i < 4; i++)
      if (!m.livery[i].i.empty()) livery[k][i].upload(m.livery[i]);
    for (int i = 0; i < 8; i++) {
      const Mesh &a = i < 4 ? m.pane[VP_GLASS_F + i] : m.dpane[i - 4];
      if (!a.i.empty()) {
        crack[k][i].upload(printed(a, i < 2, CarSigns::crack));
        shard[k][i].upload(printed(a, i < 2, CarSigns::shard));
      }
    }
    info[k] = {m.helm, m.head, m.tail, m.helmR, m.helmTilt, m.floorY, m.roofY, {m.plate[0], m.plate[1]}, {m.plateOn[0], m.plateOn[1]}};
  }
  {
    Mesh m;
    MB b(&m);
    b.st = S(0x131415, M_PLAIN, .55f);
    std::vector<vec3> r;
    const int N = 26;
    uint32_t v0 = 0;
    for (int i = 0; i <= N; i++)
      for (int j = 0; j <= 7; j++) {
        float a = TAU * i / N, c = TAU * j / 7;
        vec3 e{0, cosf(a), sinf(a)}, n = e * cosf(c) + vec3{sinf(c), 0, 0};
        uint32_t k = b.vert(e + n * .075f, n, {0, 0});
        if (!i && !j) v0 = k;
      }
    for (int i = 0; i < N; i++)
      for (int j = 0; j < 7; j++) {
        uint32_t k = v0 + i * 8 + j;
        b.tri(k, k + 1, k + 9);
        b.tri(k, k + 9, k + 8);
      }
    b.roundBox({.10f, 0, 0}, {.10f, .30f, .36f}, .08f);
    for (float a : {.25f, PI - .25f, -PI / 2}) {
      vec3 e{0, sinf(a), cosf(a)};
      b.cyl(vec3{.06f, 0, 0} + e * .25f, e * .98f, .09f, .06f, 7, false);
    }
    helm.upload(m);
  }
  for (int c = 0; c < CREW; c++)
    for (int e = 0; e < 2; e++) {
      Mesh m;
      MB b(&m);
      drawPerson(b, sit(info[VK_CAB], VEH[VK_CAB].seat, 0, e), crewLook(c * 31 + 5, c == CREW - 1 ? DR_COP : DR_CIVIL), 2);
      for (auto &v : m.v) v.p -= VEH[VK_CAB].seat;
      sitter[e][c].upload(m);
    }
  for (int i = 0; i < CarSigns::PLATES; i++) {
    Mesh m;
    MB b(&m);
    b.st = S(0x8a8e92, M_METAL, .4f, 0, .7f);
    b.box({0, 0, -.002f}, {.156f, .079f, .002f});
    CarBuild::flag(b, mTrans({0, 0, .0015f}), .305f, .152f, CarSigns::plate[i], .01f);
    plate[i].upload(m);
  }
}

Mesh CarArt::printed(Mesh a, bool across, vec4 uv) {  // a pane as a carrier for printed cracks
  vec3 lo = a.v[0].p, hi = lo;
  for (auto &v : a.v) {
    lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)};
    hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)};
  }
  for (auto &v : a.v) {
    float u = across ? (v.p.z - lo.z) / (hi.z - lo.z) : (v.p.x - lo.x) / (hi.x - lo.x);
    v.uv = {lerp(uv.x, uv.z, clampf(u, .004f, .996f)), lerp(uv.y, uv.w, clampf((v.p.y - lo.y) / (hi.y - lo.y), .004f, .996f))};
    v.p += v.n * .003f;
    v.m[0] = M_SIGN;
    v.m[1] = MB::b8(.2f);
    v.m[2] = v.m[3] = 0;
    v.c[0] = v.c[1] = v.c[2] = 255;
  }
  return a;
}

Mesh CarArt::burnt(Mesh a) {
  for (auto &v : a.v) {
    vec3 q = v.p * 2.3f;
    float f = sat(.5f + .5f * sinf(q.x * 1.7f + sinf(q.y * 3.1f + q.z)) * sinf(q.z * 2.3f + q.y * 1.3f));
    vec3 c = lerp(vec3{.045f, .040f, .038f}, v.m[0] == M_CARPAINT ? vec3{.27f, .16f, .10f} : vec3{.10f, .085f, .075f}, f * f);
    v.c[0] = MB::b8(c.x);
    v.c[1] = MB::b8(c.y);
    v.c[2] = MB::b8(c.z);
    v.m[0] = M_PLAIN;
    v.m[1] = MB::b8(.92f);
    v.m[2] = v.m[3] = 0;
  }
  return a;
}

Mesh CarArt::road(Mesh a, float r) {
  for (auto &v : a.v)
    if (v.m[0] == M_CARPAINT) {
      float k = smooth(r * 1.7f, r * .5f, v.p.y);
      for (int i = 0; i < 3; i++) v.c[i] = MB::b8(v.c[i] / 255.f * lerp(1.f, i == 0 ? .74f : i == 1 ? .69f : .62f, k));
    }
  return a;
}  // grime thrown up along the sills

// Joints of someone sitting in a car, in body axes. steer: angle of the steering wheel; ride: a passenger, hands in the lap.
Skel CarArt::sit(const Info &f, vec3 hip, float steer, bool ride) {
  float rec = .30f;
  while (rec < .54f && hip.y + .36f * cosf(rec) + .45f > f.roofY) rec += .04f;
  hip.y = std::min(hip.y, f.roofY - .36f * cosf(rec) - .45f);
  BodyIn b;
  b.up = norm(vec3{-.25f, 1, 0});
  b.hipR = b.shR = {0, 0, 1};
  b.spine = {-sinf(rec), cosf(rec), 0};
  if (!ride)
    for (int i = 0; i < 4; i++) {
      const vec3 rim = f.helm + vec3{sinf(f.helmTilt) * .32f * f.helmR - .03f, cosf(f.helmTilt) * .32f * f.helmR, f.helmR},
                 sh = hip + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f + vec3{0, 0, .185f};
      hip.x += clampf(len(rim - sh) - .49f, 0, .08f);
    }
  b.pelvis = hip;  // near enough to hold the wheel
  b.look = norm(vec3{1, -.06f, ride ? .3f : 0});
  float fx = ride ? hip.x + .52f : f.helm.x + .20f, fy = ride ? hip.y - .30f : f.floorY + ANKLE + .02f;
  vec3 e1{sinf(f.helmTilt), cosf(f.helmTilt), 0}, ax{cosf(f.helmTilt), -sinf(f.helmTilt), 0};
  for (int q = 0; q < 2; q++) {
    float o = q ? 1.f : -1.f;
    vec3 an{fx - (q ? 0 : .04f), fy, hip.z + o * .12f};
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + norm(vec3{1, .25f, o * .15f}) * .15f;
    (q ? b.upR : b.upL) = norm(vec3{-.25f, 1, 0});
    (q ? b.kneeR : b.kneeL) = {.35f, 1, o * .22f};
    float a = o * 1.25f + clampf(steer, -.7f, .7f);
    vec3 h = ride ? hip + vec3{.26f, .11f, o * .08f} : f.helm + (e1 * cosf(a) + vec3{0, 0, sinf(a)}) * f.helmR - ax * .035f;
    (q ? b.haR : b.haL) = h;
    (q ? b.pmR : b.pmL) = ride ? vec3{0, -.07f, 0} : ax * .108f;
    (q ? b.elbR : b.elbL) = {-.3f, -1, o * .7f};
  }
  return solveBody(b);
}

Look CarArt::crewLook(uint32_t gen, int driver) {  // who drives this one: nothing that would not fit under a roof
  Rng r(gen * 7 + 3);
  Look l = randomLook(r);
  l.bag = l.hold = 0;
  l.skirt = false;
  if (l.topT == 3) l.topT = 2;
  if (l.hatT > 2) l.hatT = 0;
  if (driver == DR_PLAYER) return skaterLook();
  if (driver == DR_COP) {
    l.fem = false;
    l.topT = 0;
    l.longS = true;
    l.top = l.top2 = rgb(0x16203a);
    l.pants = rgb(0x12182c);
    l.hatT = 2;
    l.hat = rgb(0x10182e);
    l.phones = l.open = l.stripes = l.capBack = false;
    l.hairT = 0;
    l.baggy = 1.1f;
    l.belly *= .5f;
    l.shoe = rgb(0x121214);
    l.shoeT = 1;
  } else if (driver == DR_GANG) {
    l.topT = 1;
    l.top = rgb(0x1a1a1e);
    l.hatT = 1;
    l.hat = rgb(0x121214);
    l.glasses = true;
  }
  return l;
}
