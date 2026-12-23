// GRIDLOCK '02 - drawing vehicles from a snapshot

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "render/gpu_mesh.h"
#include "render/view.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "world/props.h"
#include "world/world.h"
#include "people/skinning.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/car_skin.h"
#include "vehicles/car_art.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "render/fx.h"
#include "vehicles/bike_art.h"
#include "vehicles/car_solid.h"
#include "traffic/drawing.h"

// ---- drawing vehicles from a snapshot ---------------------------------------
// Intact cars are one body mesh, one glass mesh and four wheels. Once something is loose or gone the car is drawn part by part.

// Hanging parts swing from how the car moves between two drawn snapshots, so replays need nothing extra. One per slot of the pool.
struct Hang {
  uint32_t gen = 0;
  float t = 0;
  vec3 p, v;
  float a[VP_LAMP_L] = {}, w[VP_LAMP_L] = {};  // a, w: angle and speed of every hinge
  static bool hatch(int k) { return k == VK_COMPACT || k == VK_SUV; }
  static float rest(int k, int i) {
    return i == VP_HOOD                         ? .07f
           : i == VP_TRUNK                      ? (hatch(k)        ? .10f
                                                   : k == VK_TRUCK ? .05f
                                                   : k == VK_VAN   ? .45f
                                                                   : .62f)
           : i >= VP_DOOR_FL && i <= VP_DOOR_RR ? .34f
                                                : 0;
  }
  void step(const VehS &o, float now) {
    float dt = now - t;
    if (o.gen != gen || dt < 0 || dt > .3f || len(o.p - p) > 8) {
      gen = o.gen;
      t = now;
      p = o.p;
      v = {};
      for (int i = 0; i < VP_LAMP_L; i++) {
        a[i] = rest(o.kind, i);
        w[i] = 0;
      }
      return;
    }
    if (dt < 1e-4f) return;
    vec3 vn = lerp(v, (o.p - p) / dt, 1 - expf(-18 * dt)), ac = (vn - v) / dt;
    v = vn;
    p = o.p;
    t = now;
    if (!o.loose) return;
    float al = len(ac);
    if (al > 45) ac = ac * (45 / al);
    quat iq = qconj(o.q);
    ac = qrot(iq, ac);
    float s = qrot(iq, v).x, ss = s * fabsf(s);
    for (int n = 0; n < 3; n++)
      for (int i = VP_HOOD; i <= VP_DOOR_RR; i++) {  // pendulum with wind, springs and stops
        if (!(o.loose >> i & 1)) continue;
        float &x = a[i], &u = w[i], q = 0, lo = .03f, hi = 1.15f, c = cosf(x), z = sinf(x), h = dt / 3;
        if (i == VP_HOOD) {
          q = -11 * c - ac.y * c + .030f * ss * (.3f + z) + sinf(now * 37) * .10f * std::min(20.f, fabsf(s));
          lo = .06f;
          hi = 1.05f;
        } else if (i == VP_TRUNK && (hatch(o.kind) || o.kind == VK_TRUCK)) {
          q = -11 * z + 1.3f * ac.x * c - .006f * ss * z;
          if (o.kind == VK_TRUCK) hi = .22f;
        } else if (i == VP_TRUNK && o.kind == VK_VAN)
          q = (rest(o.kind, i) - x) * 2 + 1.2f * ac.x * c;
        else if (i == VP_TRUNK) {
          q = (.66f - x) * 16 - ac.y * c - .016f * ss * z;
          hi = 1.0f;
        } else {
          float sg = i & 1 ? 1.f : -1.f;
          q = (rest(o.kind, i) - x) * 2.5f - 1.4f * (ac.x * z + ac.z * sg * c) - .011f * ss * z;
        }
        u += (q - 1.7f * u) * h;
        x += u * h;
        if (x < lo) {
          x = lo;
          u *= -.35f;
        }
        if (x > hi) {
          x = hi;
          u *= -.35f;
        }
      }
    for (int i : {VP_BUMP_F, VP_BUMP_R}) a[i] = .02f * sinf(now * 31 + i) * sat(fabsf(s) / 9) * (o.loose >> i & 1);
  }
  // Where a hanging part sits, relative to the body.
  mat4 pose(const VehS &o, int i) const {
    const int k = o.kind;
    vec3 h = carArt.pivot[k][i];
    quat r;
    if (i <= VP_BUMP_R) {
      vec3 m = carArt.mid[k][i], z = carArt.size[k][i];
      float sg = o.gen >> i & 1 ? 1.f : -1.f, dr = asinf(clampf((m.y - z.y - .03f) / (2 * z.z), 0, .4f));
      h = {m.x, m.y + z.y * .6f, -sg * z.z * .9f};
      r = qmul(qaxis({1, 0, 0}, sg * (dr + a[i])), qaxis({0, 1, 0}, (i ? .05f : -.05f) * sg));
    }  // one end down on the road
    else if (i == VP_HOOD)
      r = qaxis({0, 0, 1}, a[i]);
    else if (i == VP_TRUNK)
      r = k == VK_VAN ? qaxis({0, 1, 0}, -a[i]) : qaxis({0, 0, 1}, -a[i]);
    else if (i <= VP_DOOR_RR)
      r = qaxis({0, 1, 0}, i & 1 ? a[i] : -a[i]);
    else
      r = qaxis({1, .3f, .2f}, .22f);
    return mTrans(h) * mQuat(r) * mTrans(-h);
  }
};

// How much a box hides what the live camera follows, 0..1: the lens is about to go inside it, or it stands across the line of sight. top: its height at x
template <class F>
static float inTheWay(vec3 p, quat q, vec3 mid, vec3 half, const View &v, bool line, F top) {
  const quat u = qconj(q);
  const vec3 e = qrot(u, v.eye - p) - mid;
  auto out = [&](vec3 a) {
    return std::max(std::max(fabsf(a.x) - half.x, fabsf(a.z) - half.z), a.y > 0 ? a.y - (top(clampf(a.x, -half.x, half.x)) - mid.y) : -a.y - half.y);
  };
  float w = smooth(.40f, .10f, out(e)), deep = 1;
  if (line)
    for (float h : {0.f, v.low}) {
      const vec3 k = qrot(u, v.keep - vec3{0, h, 0} - p) - mid;
      for (int i = 1; i < 24; i++) deep = std::min(deep, out(lerp(e, k, i / 26.f)));
      if (v.low <= 0) break;
    }
  return std::max(w, smooth(-.04f, .14f, -deep));
}

void Garage::draw(const Snap &s, const View &vw) {
  static Hang hang[VEH_MAX + 1];
  const CarArt &A = carArt;
  const vec3 look = norm(vw.at - vw.eye);
  const float zoom = tanf(vw.fov * .5f) / .55f, night = gEnv.night();
  static const mat4 I;
  const std::vector<VehS> &more = farTraffic(s, vw);
  static std::vector<std::pair<float, int>> near;
  near.resize(VEH_MAX + more.size());
  int n = 0;
  for (int i = 0; i < VEH_MAX; i++)
    if (s.veh_[i].kind >= 0) {
      float d = len(s.veh_[i].p - vw.eye);
      if (d < 420) near[n++] = {d, i};
    }
  for (size_t i = 0; i < more.size(); i++) near[n++] = {len(more[i].p - vw.eye), VEH_MAX + (int)i};
  std::sort(near.begin(), near.begin() + n);
  int beams = 0, crews = 0, flashes = 0;
  static Mesh crew;
  crew.clear();
  MB cm(&crew);
  for (int e = 0; e < n; e++) {
    const int at = near[e].second;
    const VehS &o = at < VEH_MAX ? s.veh_[at] : more[at - VEH_MAX];
    const float D = near[e].first, Z = D * zoom;
    const int k = o.kind;
    const VehSpec &sp = VEH[k];
    fx.under(o, D);
    R.thin = vw.live && D < 16 && at != s.veh ? (int)(3 * inTheWay(
                                                              o.p, o.q, {0, sp.cy, 0}, sp.half, vw, s.mode != PM_ENTER,
                                                              [&](float x) { return sp.cls == VC_CAR ? bodyTop(k, x) : sp.cy + sp.half.y; }) +
                                                      .5f)
                                              : 0;
    if (sp.cls != VC_CAR) {
      drawBike(o, vw, D);
      continue;
    }
    Hang &hg = hang[std::min(at, VEH_MAX)];
    hg.step(o, s.t);
    const mat4 X = mTrans(o.p) * mQuat(o.q);
    const uint32_t id = (o.gen * 2654435761u) >> 8;
    const vec3 fwd = qrot(o.q, {1, 0, 0}), up = qrot(o.q, {0, 1, 0}), rt = qrot(o.q, {0, 0, 1});
    const bool ahead = dot(o.p - vw.eye, look) > -sp.half.x - 1;
    // colour: sun-faded, dusty or freshly washed, and black once it has burned
    float dirt = (id & 255) / 255.f;
    dirt *= dirt * (k == VK_LIMO || k == VK_SPORT || k == VK_POLICE ? .06f : .20f);
    float char_ = sat(o.burn * 1.4f);
    vec3 c = lerp(lerp(o.col, vec3{.36f, .33f, .28f}, dirt), vec3{.030f, .026f, .024f}, char_ * .94f);
    vec4 tint{c.x, c.y, c.z, 1};
    // lamps burn at any distance
    const bool on = fmodf(s.t * 1.45f + (id & 15) / 16.f, 1.f) < .5f;
    const int L = char_ > .85f ? o.lights & VL_FIRE : o.lights;
    const uint32_t gone = o.broken;
    auto lit = [&](int m, int def = -1) {
      if (A.lit[k][m].n) R.inst(&A.lit[k][m], X, {1, 1, 1, 0}, def);
    };
    const vec3 *dn = o.dent >= 0 ? gDents.d[o.dent].d : nullptr;
    const int l = Z < 30 ? 0 : 1, row = dn && Z < 140 ? R.defRow(sp.half, sp.cy, dn) : -1;
    const bool lampL = !(gone >> VP_LAMP_L & 1), lampR = !(gone >> VP_LAMP_R & 1), lid = !((gone | o.loose) >> VP_TRUNK & 1) || k == VK_TRUCK;
    if (L & VL_HEAD) {
      if (lampL) lit(LT_HEAD_L, row);
      if (lampR) lit(LT_HEAD_R, row);
      if (lid) lit(LT_TAIL, row);
      if (k == VK_BUS) lit(LT_ROOF, row);
    }
    if (L & VL_BRAKE && lid) lit(LT_BRAKE, row);
    if (L & VL_REVERSE && lid) lit(LT_REV, row);
    if (L & VL_LEFT && on && lampL) lit(LT_IND_L, row);
    if (L & VL_RIGHT && on && lampR) lit(LT_IND_R, row);
    if (L & VL_TAXI) lit(LT_ROOF, row);
    const float fl = fmodf(s.t * 2.1f + (id & 7) / 8.f, 1.f);
    const bool strobe = fmodf(fl * 6, 1.f) < .55f;
    if (L & VL_SIREN && strobe) lit(fl < .5f ? LT_RED : LT_BLUE, row);
    if (L & VL_SIREN && k == VK_POLICE && flashes < 5) {
      flashes++;
      if (strobe)
        R.light(o.p + up * (sp.cy * 2 + .35f) + rt * (fl < .5f ? -.35f : .35f), (fl < .5f ? vec3{1, .08f, .06f} : vec3{.10f, .22f, 1}) * lerp(1.2f, 5.f, night),
                17);
    }
    if (night > .15f && D < 130 && beams < 12 && L & VL_HEAD && (lampL || lampR)) {
      const auto &f = A.info[k];
      vec3 dir = norm(fwd - up * .075f), col = vec3{1, .87f, .63f} * (night * 5.4f);
      if (beams < 3 && lampL && lampR)
        for (float q : {-1.f, 1.f}) R.light(o.p + qrot(o.q, vec3{f.head.x + .06f, f.head.y, f.head.z * q}), col * .62f, 34, norm(dir + rt * (q * .06f)), .90f);
      else
        R.light(o.p + qrot(o.q, vec3{f.head.x + .06f, f.head.y,
                                     lampL && lampR ? 0
                                     : lampL        ? -f.head.z
                                                    : f.head.z}),
                col * (lampL && lampR ? 1 : .6f), 34, dir, .88f);
      if (beams < 7)
        R.light(o.p + qrot(o.q, vec3{f.tail.x - .25f, f.tail.y, 0}), vec3{1, .05f, .03f} * (night * (L & VL_BRAKE ? 1.7f : .5f)), L & VL_BRAKE ? 5.f : 3.2f);
      beams++;
    }
    if (L & VL_FIRE && D < 160)
      R.light(o.p + up * (sp.cy + .5f) + fwd * (sp.half.x * .4f), vec3{1, .42f, .10f} * (2.6f + .7f * sinf(s.t * 23 + id) + .5f * sinf(s.t * 37)), 13);
    if (k == VK_BUS && L & VL_HEAD && night > .15f && D < 60)
      for (float x : {-3.2f, 1.6f}) R.light(o.p + qrot(o.q, vec3{x, 2.35f, 0}), vec3{.86f, 1, .88f} * (night * 1.3f), 4.2f);
    if (char_ > .85f && Z < 90) {  // a wreck that has burned out
      for (int i = -1; i < VP_N; i++) {
        const GpuMesh &h = i < 0 ? A.husk[k].body : A.husk[k].part[i];
        if (h.n && (i < 0 || !(gone >> i & 1))) R.inst(&h, i >= 0 && o.loose >> i & 1 ? X * hg.pose(o, i) : X, {1, 1, 1, 0}, row);
      }
      if (A.husk[k].guts.n && gone & (1u << VP_HOOD | 1u << VP_TRUNK)) R.inst(&A.husk[k].guts, X, {1, 1, 1, 0}, row);
      for (int i = 0; i < 4; i++)
        if (!(gone >> (VP_WHEEL_FL + i) & 1))
          R.inst(&A.husk[k].wheel, X * mTrans(CarArt::hub(k, i, o.susp[i]) - vec3{0, sp.wheelR * .12f, 0}) *
                                       mQuat(qmul(qaxis({1, 0, 0}, i & 1 ? .08f : -.08f), i & 1 ? quat() : qaxis({0, 1, 0}, PI))));
      continue;
    }
    const int lv = id >> 4 & 3;
    const GpuMesh *sign = k == VK_VAN && (id >> 9 & 3) == 0 ? nullptr : A.livery[k][lv].n ? &A.livery[k][lv] : nullptr;
    if (k == VK_MUSCLE && (gone | o.loose) >> VP_HOOD & 1) sign = nullptr;
    if (sign && Z < 260) {
      vec3 sc = k == VK_MUSCLE ? lerp(lv ? vec3{.05f, .05f, .055f} : vec3{.85f, .85f, .83f}, {.03f, .026f, .024f}, char_) : c;
      if (k == VK_MUSCLE && lv == (o.col.x + o.col.y + o.col.z < 1.2f)) sc = vec3{.9f, .9f, .9f} - sc;
      R.inst(sign, X, {sc.x, sc.y, sc.z, 1}, row);
    }
    if (Z > 140) {
      R.inst(&A.far[k], X, tint);
      continue;
    }

    // body: whole, or piece by piece
    const uint32_t PARTS = 0xff | 1u << VP_LAMP_L | 1u << VP_LAMP_R, PANES = 15u << VP_GLASS_F;
    const CarArt::Lod &g = A.lod[k][l];
    const int odd = l == 0 && k <= VK_SUV && k != VK_CAB && (id >> 12 & 31) == 0 ? VP_DOOR_FL + (id >> 17 & 3) : -1;
    const bool apart = (gone | o.loose) & PARTS || odd >= 0 || fabsf(o.door) > .01f;  // odd: one door from the scrapyard in another colour
    if (l && Z > 60 && !apart && !(gone >> VP_WHEEL_FL & 15)) {
      R.inst(&A.mids[k], X, tint, row);
      continue;
    }
    const bool rearInLid = Hang::hatch(k) || k == VK_VAN;
    const int swung = fabsf(o.door) > .01f ? (o.door > 0 ? VP_DOOR_FL : VP_DOOR_FR) : -1;
    auto place = [&](int i) {
      if (i == swung) {
        vec3 h = A.pivot[k][i];
        return X * mTrans(h) * mQuat(qaxis({0, 1, 0}, -1.12f * o.door)) * mTrans(-h);
      }
      return o.loose >> i & 1 ? X * hg.pose(o, i) : X;
    };
    if (!apart)
      R.inst(&g.whole, X, tint, row);
    else {
      R.inst(&g.body, X, tint, row);
      for (int i = 0; i < VP_N; i++)
        if (g.part[i].n && !(gone >> i & 1)) R.inst(&g.part[i], place(i), i == odd ? vec4{.23f, .22f, .21f, 1} : tint, row);
      if (l == 0 && A.guts[k].n && ((gone | o.loose) >> VP_HOOD & 1 || (gone | o.loose) >> VP_TRUNK & 1 || !lampL || !lampR)) R.inst(&A.guts[k], X, tint, row);
    }
    // glass: whole, cracked or knocked out; a door takes its window along
    if (!apart && !((gone | o.loose) & PANES && l == 0)) {
      if (g.glass.n) R.inst(&g.glass, X, {1, 1, 1, 0}, row);
    } else {
      for (int i : {VP_LAMP_L, VP_LAMP_R})
        if (g.pane[i].n && !(gone >> i & 1)) R.inst(&g.pane[i], place(i), {1, 1, 1, 0}, row);
      for (int i = 0; i < 8; i++) {
        const GpuMesh &pn = i < 4 ? g.pane[VP_GLASS_F + i] : g.dpane[i - 4];
        int bit = i < 4 ? VP_GLASS_F + i : i & 1 ? VP_GLASS_RT : VP_GLASS_L, host = i >= 4 ? VP_DOOR_FL + i - 4 : i == 1 && rearInLid ? (int)VP_TRUNK : -1;
        if (!pn.n || (host >= 0 && gone >> host & 1)) continue;
        mat4 Y = host >= 0 ? place(host) : X;
        bool out = gone >> bit & 1;
        if (l || !out) R.inst(&pn, Y, {1, 1, 1, 0}, row);
        if (l == 0 && (out || o.loose >> bit & 1)) R.inst(out ? &A.shard[k][i] : &A.crack[k][i], Y, {1, 1, 1, 0}, row);
      }
    }
    // wheels: suspension, steering, spin, and pushed askew by a bent body
    const int ws = id % A.wheels[k];
    const float spd = len(hg.v);
    for (int i = 0; i < 4; i++) {
      if (gone >> (VP_WHEEL_FL + i) & 1) continue;
      vec3 h = CarArt::hub(k, i, o.susp[i]);
      float camber = 0, toe = i < 2 ? -o.steer : 0;
      if (dn) {
        vec3 m = latticeAt(sp, dn, h), t = latticeAt(sp, dn, h + vec3{0, .25f, 0}), b = latticeAt(sp, dn, h - vec3{0, .25f, 0}),
             q = latticeAt(sp, dn, h + vec3{.3f, 0, 0});
        h.x += clampf(m.x * .8f, -.45f, .45f);
        h.z += clampf(m.z, -.24f, .24f) * .7f;
        camber = clampf((t.z - b.z) * 1.2f, -.35f, .35f);
        toe += clampf((m.z - q.z) * 1.5f, -.3f, .3f);
      }
      if (i > 1 && (k == VK_TRUCK || k == VK_BUS) && Z < 60)
        R.inst(&A.wheel[k][ws][1], X * mTrans(h + vec3{0, 0, (i & 1 ? -1.f : 1.f) * (sp.wheelW + .03f)}) * mQuat(qaxis({0, 0, 1}, -o.spinR)));  // twin tyres
      if (o.loose >> (VP_WHEEL_FL + i) & 1) camber += .10f * sinf(i < 2 ? o.spinF : o.spinR) + (i & 1 ? .14f : -.14f);
      R.inst(&A.wheel[k][ws][Z > 20     ? 1
                             : spd > 13 ? 2
                                        : 0],
             X * mTrans(h) *
                 mQuat(qmul(qmul(qaxis({0, 1, 0}, toe), qaxis({1, 0, 0}, camber)),
                            qmul(qaxis({0, 0, 1}, -(i < 2 ? o.spinF : o.spinR)), i & 1 ? quat() : qaxis({0, 1, 0}, PI)))));
    }
    if (l || !ahead) continue;
    const auto &f = A.info[k];
    auto in = [&](vec3 p) { return X * mTrans(dn ? p + latticeAt(sp, dn, p) : p); };  // things inside move with the shell around them
    if (Z < 32) {
      mat4 sc;
      sc.m[0] = sc.m[5] = sc.m[10] = f.helmR;
      R.inst(&A.helm, in(f.helm) * mQuat(qmul(qaxis({0, 0, 1}, -f.helmTilt), qaxis({1, 0, 0}, -o.steer * 3))) * sc);
    }
    if (Z < 36)
      for (int q = 0; q < 2; q++) {
        int on_ = f.plateOn[q];
        if (on_ >= 0 && gone >> on_ & 1) continue;
        if (!q && k != VK_BUS && (id >> 20 & 15) == 0) continue;
        mat4 P = f.plate[q];
        if (dn) P = mTrans(latticeAt(sp, dn, {P.m[12], P.m[13], P.m[14]})) * P;
        R.inst(&A.plate[k == VK_CAB ? 14 + (id & 1) : id % 14], (on_ >= 0 && o.loose >> on_ & 1 ? X * hg.pose(o, on_) : X) * P);
      }
    // people: posed and steering close by, frozen stand-ins farther off, fares and passengers in the back
    if (Z > 40) continue;
    if (o.driver >= 0) {
      bool me = o.driver == DR_PLAYER;
      vec3 hd = o.p + qrot(o.q, sp.seat + vec3{0, .7f, 0});
      if (me && !(s.flags & SNF_HIDE)) {
      } else if (len(hd - vw.eye) < .5f) {
      } else if (me || (Z < 13 && crews < 3)) {
        crews++;
        drawPerson(cm, driverSkel(o), CarArt::crewLook(o.gen, o.driver), me || Z < 7 ? 0 : 1);
      } else
        R.inst(&A.sitter[0][o.driver == DR_COP ? CarArt::CREW - 1 : id % (CarArt::CREW - 1)], in({sp.seat.x, std::min(sp.seat.y, f.roofY - .71f), sp.seat.z}));
      if (k == VK_POLICE && id >> 5 & 1) R.inst(&A.sitter[1][CarArt::CREW - 1], in({sp.seat.x, sp.seat.y, -sp.seat.z}));
      if (k == VK_CAB && !me && !(L & VL_TAXI)) R.inst(&A.sitter[1][(id >> 3) % (CarArt::CREW - 1)], in({-.84f, .60f, id >> 6 & 1 ? .40f : -.40f}));
      if (k == VK_BUS)
        for (int q = 0; q < 14; q++)
          if (id >> q & 1) {
            bool back = q > 9;
            R.inst(&A.sitter[1][(id + q * 5) % (CarArt::CREW - 1)],
                   in({back ? -3.95f - .75f * (q & 1) : 3.0f - .80f * (q / 2), back ? 1.38f : 1.0f, (q & 1 ? .74f : -.74f) + (q % 3 - 1) * .2f}));
          }
    }
  }
  R.thin = 0;
  if (!crew.i.empty()) {
    carArt.crew.upload(crew, true);
    R.inst(&carArt.crew, I);
  }
  for (auto &d : s.deb) {  // pieces that have come off
    if (d.mesh < 0 || len(d.p - vw.eye) > 130) continue;
    mat4 X = mTrans(d.p) * mQuat(d.q);
    if (R.thin = 0; vw.live && len(d.p - vw.eye) < 16) {
      const GpuMesh *m = d.mesh < PR_COUNT                                       ? &W.propMesh[d.mesh]
                         : d.mesh >= 100 && (d.mesh - 100) / VP_N < VK_SPORTBIKE ? &A.lod[(d.mesh - 100) / VP_N][0].part[(d.mesh - 100) % VP_N]
                                                                                 : nullptr;
      if (m && m->n && len(m->h) > .35f) R.thin = (int)(3 * inTheWay(d.p, d.q, m->c, m->h, vw, true, [&](float) { return m->c.y + m->h.y; }) + .5f);
    }
    if (d.mesh < 100) {
      if (d.mesh < PR_COUNT) R.inst(&W.propMesh[d.mesh], X);
      continue;
    }
    int k = (d.mesh - 100) / VP_N, i = (d.mesh - 100) % VP_N;
    if (k >= VK_SPORTBIKE) continue;
    vec4 t{d.col.x, d.col.y, d.col.z, 1};
    const int row = d.dent >= 0 && len(d.p - vw.eye) < 45 ? R.defRow(VEH[k].half, VEH[k].cy, gDents.d[d.dent].d) : -1;
    if (i >= VP_WHEEL_FL && i <= VP_WHEEL_RR) {
      R.inst(&A.wheel[k][0][0], X * mTrans(CarArt::hub(k, i - VP_WHEEL_FL, SUSP_REST)) * mQuat(i & 1 ? quat() : qaxis({0, 1, 0}, PI)));
      continue;
    }
    if (A.lod[k][0].part[i].n) R.inst(&A.lod[k][0].part[i], X, t, row);
  }
  R.thin = 0;
}
