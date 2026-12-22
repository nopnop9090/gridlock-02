// GRIDLOCK '02 - traffic: what is drawn, signals
#include "destruction/fixtures.h"
#include "traffic/drawing.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "core/keys.h"
#include "render/mesh.h"
#include "render/gpu_mesh.h"
#include "render/view.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "map/roads.h"
#include "world/kit.h"
#include "people/skeleton.h"
#include "people/skinning.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"
#include "vehicles/bike_build.h"
#include "vehicles/riders.h"
#include "traffic/traffic.h"
#include "skate/skater.h"

// ---- what is drawn ----------------------------------------------------------
// The drivers without a slot in `cars` are written down thirty times a second for as long as a replay can reach back.
void Traffic::record() {
  const int k = (int)(recN++ % FAR_N);
  recT[k] = gTime;
  auto &o = rec[k];
  o.clear();
  for (auto &a : ag)
    if (a.on && a.car < 0) {
      const float late = (tick - a.at) * DT;
      o.push_back({a.p + a.dir * (a.v * late), a.v, atan2f(a.dir.z, a.dir.x), asinf(clampf(a.dir.y, -1, 1)), fmodf(a.odo, 500.f), a.gen, a.lights, a.kind,
                   b8(a.col.x), b8(a.col.y), b8(a.col.z)});
    }
}

// Vehicles for the renderer beyond those in the snapshot: far traffic as it was at that moment, and the cars at the kerbs.
void Traffic::gather(const Snap &s, const View &v) {
  extra.clear();
  if (!ready || !recN) return;
  uint32_t here[VEH_MAX];
  int nh = 0;
  for (auto &o : s.veh_)
    if (o.kind >= 0) here[nh++] = o.gen;
  std::sort(here, here + nh);
  auto real = [&](uint32_t g) { return std::binary_search(here, here + nh, g); };
  const vec3 look = norm(v.at - v.eye);
  const float side = 1 / sqrtf(1 + powf(tanf(std::min(v.fov, 2.4f) * .5f) * 2.05f, 2));
  auto inView = [&](vec3 p, float R) {
    const vec3 d = p - v.eye;
    const float x = dot(d, look), L = len(d);
    return L < 14 || x > L * side - R * 1.6f;
  };
  long a = std::max(0L, recN - FAR_N), b = recN - 1;
  while (a < b) {
    const long m = (a + b + 1) / 2;
    if (recT[m % FAR_N] <= s.t + 1e-3f)
      a = m;
    else
      b = m - 1;
  }
  const float dt = clampf(s.t - recT[a % FAR_N], 0, .05f);
  for (auto &f : rec[a % FAR_N]) {
    const vec3 d{cosf(f.yaw) * cosf(f.pitch), sinf(f.pitch), sinf(f.yaw) * cosf(f.pitch)}, p = f.p + d * (f.v * dt);
    if (!inView(p, 6) || real(f.gen)) continue;
    VehS o;
    o.p = p;
    o.q = qbasis(d, {0, 1, 0});
    o.col = {f.r / 255.f, f.g / 255.f, f.b / 255.f};
    o.kind = f.kind;
    o.gen = f.gen;
    o.lights = f.lights;
    o.driver = f.kind == VK_POLICE ? DR_COP : DR_CIVIL;
    o.spinF = o.spinR = fmodf((f.odo + f.v * dt) / VEH[f.kind].wheelR, TAU * 40);
    for (float &q : o.susp) q = VEH[f.kind].cls == VC_CAR ? SUSP_REST : BIKE_SAG;
    if (VEH[f.kind].cls != VC_CAR) o.ex[BX_KICK] = -sat(1.2f - f.v);
    extra.push_back(o);
  }
  for (int i : near_) {
    const Spot &k = spot[i];
    if ((s.t - k.gone < 900 && s.t > k.gone) || !inView(k.p, 4) || len(k.p - v.eye) > 250 || real(PARKED + i)) continue;
    VehS o;
    o.p = k.p;
    o.q = qaxis({0, 1, 0}, -k.yaw);
    o.col = k.col;
    o.kind = k.kind;
    o.gen = PARKED + i;
    for (float &q : o.susp) q = VEH[k.kind].cls == VC_CAR ? SUSP_REST : BIKE_SAG;
    if (VEH[k.kind].cls != VC_CAR) o.ex[BX_KICK] = 1, o.steer = .30f;
    extra.push_back(o);
  }
}

// ---- signals ----------------------------------------------------------------
// Lamps in the housings of Kit::signalHeads, as instances of a few small meshes. They depend on the time alone, so a replay shows them as they were.
struct SignalArt {
  enum { LAMP = 0, HAND = 3, MAN = 4 };
  GpuMesh m[5];
  std::vector<std::vector<Kit::SignalHead>> head;
  void init() {
    static const unsigned lit[] = {0x2ee68a, 0xffb81c, 0xff2a14};
    for (int i = 0; i < 3; i++) {
      Mesh o;
      MB b(&o);
      b.st = S(lit[i], M_GLOW, .5f, .62f);
      b.cyl({.021f, 0, 0}, {.034f, 0, 0}, .112f, .098f, 14);
      b.st = S(lerp(rgb(lit[i]), vec3{1, 1, 1}, .45f), M_GLOW, .5f, .8f);
      b.cyl({.034f, 0, 0}, {.037f, 0, 0}, .055f, .05f, 10);
      m[i].upload(o);
    }
    auto bar = [](MB &b, float z0, float y0, float z1, float y1, float w) {
      vec3 p{.0395f, y0, z0}, q{.0395f, y1, z1}, d = norm(q - p), n{0, -d.z * w, d.y * w};
      b.quad(p + n, p - n, q - n, q + n);
      b.quad(p - n, p + n, q + n, q - n);
    };
    {
      Mesh o;
      MB b(&o);
      b.st = S(0xff6a1c, M_GLOW, .5f, .62f);
      bar(b, 0, -.10f, 0, .012f, .042f);
      static const float f[4][2] = {{-.032f, .078f}, {-.011f, .10f}, {.011f, .096f}, {.032f, .07f}};
      for (auto &q : f) bar(b, q[0], .0f, q[0], q[1], .0082f);
      bar(b, .034f, -.045f, .073f, .018f, .0095f);
      m[HAND].upload(o);
    }
    {
      Mesh o;
      MB b(&o);
      b.st = S(0xf6f2e6, M_GLOW, .5f, .55f);
      b.cyl({.038f, .088f, .004f}, {.040f, .088f, .004f}, .017f, .017f, 9);
      bar(b, .002f, .066f, -.004f, -.008f, .019f);
      bar(b, -.004f, -.006f, .026f, -.055f, .0095f);
      bar(b, .026f, -.055f, .022f, -.105f, .0085f);
      bar(b, -.006f, -.006f, -.024f, -.06f, .0095f);
      bar(b, -.024f, -.06f, -.052f, -.098f, .0085f);
      bar(b, .006f, .056f, .040f, .018f, .0075f);
      bar(b, .040f, .018f, .060f, .026f, .0065f);
      bar(b, -.004f, .056f, -.034f, .026f, .0075f);
      bar(b, -.034f, .026f, -.040f, -.010f, .0065f);
      m[MAN].upload(o);
    }
    head.resize(gMap.node.size());
    for (size_t i = 0; i < head.size(); i++)
      if (gMap.node[i].signal) Kit::signalHeads((int)i, head[i]);
  }
};

static SignalArt signalArt;

void Traffic::drawSignals(MB &b, vec3 eye) {
  for (auto &o : extra)
    if (o.kind >= VK_SPORTBIKE && o.driver >= 0)
      if (float L = len(o.p - eye); L < 150) {
        bool lid = o.kind != VK_BMX;
        Look l = driverLook(o);
        Skel k = riderSkel(o, l, lid ? 0 : .5f);
        if (lid) l.hatT = 0, l.hairT = 3;
        drawPerson(b, k, l, 2);
        if (lid) drawHelmet(k, o.kind == VK_SCOOTER ? rgb(0xeeeae0) : o.kind == VK_CHOPPER ? rgb(0x18181a) : o.col, true);
      }  // riders of the bikes in far traffic
  static const vec3 glow[] = {{.10f, 1, .45f}, {1, .62f, .08f}, {1, .10f, .05f}};
  const float dark = gEnv.night();
  int lights = 0;
  if (signalArt.head.empty()) signalArt.init();
  for (size_t id = 0; id < signalArt.head.size(); id++) {
    const vec3 c = gMap.node[id].p;
    const float D = len(c - eye);
    if (D > 330 || signalArt.head[id].empty()) continue;
    for (auto &h : signalArt.head[id]) {
      const vec3 d = h.p - eye;
      if (dot(d, h.n) > 0 || fixtures.dead(h.p, gTime)) continue;
      const Signal s = gMap.light((int)id, h.phase, gTime);
      const mat4 X = mAt(h.p, atan2f(h.n.z, h.n.x));
      if (h.walk) {
        if (D > 130) continue;
        const bool go = s == SG_GREEN && gMap.light((int)id, h.phase, gTime + 6) == SG_GREEN, wait = s == SG_RED;
        if (go || wait || fmodf(gTime, 1.f) < .55f) R.inst(&signalArt.m[go ? SignalArt::MAN : SignalArt::HAND], X);
        continue;
      }
      R.inst(&signalArt.m[s], X * mTrans({0, (s - 1) * .3f, 0}));
      if (dark > .3f && D < 60 && lights < 14 && h.p.y > 4) {
        lights++;
        R.light(h.p + h.n * .7f + vec3{0, (s - 1) * .3f, 0}, glow[s] * (dark * .8f), 9);
      }
    }
  }
}
