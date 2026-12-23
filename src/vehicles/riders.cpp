// GRIDLOCK '02 - people in and on vehicles
#include "vehicles/riders.h"

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/mesh.h"
#include "render/gpu_mesh.h"
#include "render/view.h"
#include "people/skeleton.h"
#include "people/skinning.h"
#include "people/looks.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"
#include "vehicles/bike_build.h"
#include "physics/bike.h"

// ---- people in and on vehicles ----------------------------------------------
// Everything here works from the snapshot alone, so the player, traffic and replays all sit the same way.

// The body posture of one kind of bike in the rider's frame: hips, how far the back leans forward (radians from upright), and which way the knees go.
struct Posture {
  vec3 hip;
  float back;
  vec3 knee;
  float look;
};

static Posture mixPose(const Posture &a, const Posture &b, float t) {
  return {lerp(a.hip, b.hip, t), lerp(a.back, b.back, t), lerp(a.knee, b.knee, t), lerp(a.look, b.look, t)};
}

// Joints of someone riding o. effort 0..1 leans the rider into it: pedalling hard, tucking down.
Skel bikeSkel(const VehS &o, const Look &L, float effort) {
  const int k = bikeIdx(o.kind);
  const bool bmx = k == 3;
  const BikeRig g(o);
  const float *e = o.ex, w = smooth(0, 1, e[BX_POSE]), crouch = e[BX_CROUCH], back = e[BX_BACK];
  const int z = o.pose;
  BodyIn b;
  BikeFrame R0{o.p, o.q};
  static const Posture SIT[] = {{{-.245f, .905f, 0}, .80f, {.95f, .30f, .42f}, -.05f},
                                {{-.345f, .770f, 0}, .10f, {.35f, .90f, .42f}, 0},
                                {{-.270f, .865f, 0}, .16f, {.80f, .60f, .20f}, 0},
                                {{-.225f, .765f, 0}, .50f, {.95f, .35f, .30f}, 0}},
                       UP[] = {{{-.200f, 1.060f, 0}, .82f, {.95f, .20f, .50f}, 0},
                               {{-.260f, .930f, 0}, .28f, {.6f, .70f, .50f}, 0},
                               {{-.180f, 1.020f, 0}, .40f, {.9f, .40f, .30f}, 0},
                               {{-.170f, .985f, 0}, .66f, {.95f, .25f, .42f}, 0}},
                       TUCK[] = {{{-.300f, .895f, 0}, 1.20f, {.95f, .20f, .30f}, .10f},
                                 {{-.340f, .770f, 0}, .34f, {.4f, .9f, .3f}, 0},
                                 {{-.300f, .865f, 0}, .52f, {.8f, .6f, .1f}, 0},
                                 {{-.200f, .960f, 0}, .95f, {.95f, .25f, .30f}, 0}};
  Posture P = mixPose(SIT[k], UP[k], sat(e[BX_RISE]));
  P = mixPose(P, TUCK[k], std::max(e[BX_TUCK], bmx ? effort * .3f : effort * .6f));
  P.hip.y -= crouch * (bmx ? .17f : .06f);
  P.hip.x -= crouch * .05f;
  P.back += crouch * (bmx ? .30f : .10f);
  if (back > 0)
    P = mixPose(P, bmx ? Posture{{-.50f, .86f, 0}, .62f, {.9f, .3f, .4f}, .05f} : Posture{P.hip + vec3{-.10f, .06f, 0}, P.back * .55f + .12f, P.knee, .1f},
                back);
  else {
    P.hip.x += -back * .10f;
    P.hip.y += -back * .10f;
    P.back += -back * .12f;
  }
  float lean = o.lean, side = sgn(lean) * std::min(fabsf(lean) / .9f, 1.f), hang = bmx ? .03f : k == 0 ? .13f : .05f;
  P.hip.z += side * hang;
  float roll = bmx ? -side * .18f : side * (k == 0 ? .28f : .08f);  // sports riders hang off the inside; on a BMX the bike leans under the body
  vec3 grip[2] = {g.grip(0), g.grip(1)}, foot[2] = {g.foot(0), g.foot(1)};
  bool onBar[2] = {true, true}, onPeg[2] = {true, true};
  float toeUp = 0;
  vec3 look{1, -.10f + P.look - .10f * P.back, -o.steer * .5f + side * .35f};
  look.z = o.steer * .55f + side * .30f;
  const float ped = bmx ? sinf(e[BX_CRANK]) * (1 - sat(e[BX_RISE])) * .015f : 0;
  P.hip.z += ped;
  auto at = [&](vec3 a) { return R0.at(a); };
  vec3 kneeL{P.knee.x, P.knee.y, -P.knee.z}, kneeR = P.knee, elbow{-.35f, -.55f, .75f};
  if (k == 1) elbow = {-.2f, -.75f, .5f};
  if (k == 2) elbow = {-.35f, -.8f, .45f};
  auto put = [&](int q, vec3 a) {
    foot[q] = lerp(foot[q], at(a), w);
    if (w > .3f) onPeg[q] = false;
  };
  auto hand = [&](int q, vec3 a, float t) {
    grip[q] = lerp(grip[q], at(a), t);
    if (t > .3f) onBar[q] = false;
  };
  float arch = sinf(std::min(1.f, w) * PI * .5f);
  switch (w > 0 ? z : z >= BZ_BARSPIN ? z : 0) {
    case BZ_SUPERMAN:
      P = mixPose(P, {{-.62f, 1.22f, 0}, 1.42f, {-.1f, -1, .1f}, .25f}, w);
      put(0, {-1.42f, 1.30f, -.12f});
      put(1, {-1.38f, 1.22f, .14f});
      toeUp = -1.2f * w;
      kneeL = lerp(kneeL, {0, -1, -.1f}, w);
      kneeR = lerp(kneeR, {0, -1, .1f}, w);
      break;
    case BZ_CANCAN:
      P = mixPose(P, {{-.22f, bmx ? 1.02f : 1.06f, .05f}, .42f, {.8f, .5f, .3f}, .1f}, w);
      put(0, {.18f, bmx ? .98f : 1.08f, .58f * arch + .05f});
      kneeL = lerp(kneeL, {.3f, 1, .2f}, w);
      toeUp = .4f * w;
      break;
    case BZ_NACNAC:
      P = mixPose(P, {{-.20f, 1.12f, -.06f}, .52f, {.8f, .5f, .3f}, .15f}, w);
      put(1, {-.86f, .98f, -.44f * arch});
      kneeR = lerp(kneeR, {-.4f, -.6f, .5f}, w);
      toeUp = -.6f * w;
      break;
    case BZ_NOHAND:
      P = mixPose(P, {{bmx ? -.26f : -.30f, bmx ? .96f : 1.0f, 0}, -.06f, {.9f, .3f, .15f}, .3f}, w);
      for (int q = 0; q < 2; q++) hand(q, {-.12f, 1.62f, q ? .74f : -.74f}, w);
      break;
    case BZ_NOFOOT:
      P = mixPose(P, {{-.20f, 1.04f, 0}, .50f, {.4f, .6f, .9f}, 0}, w);
      put(0, {-.05f, .62f, -.66f});
      put(1, {-.05f, .62f, .66f});
      kneeL = lerp(kneeL, {.5f, 1, -.4f}, w);
      kneeR = lerp(kneeR, {.5f, 1, .4f}, w);
      break;
    case BZ_HEEL:
      P = mixPose(P, {{-.30f, 1.16f, 0}, .25f, {.2f, .5f, 1}, .1f}, w);
      put(0, {.42f, 1.24f, -.10f});
      put(1, {.42f, 1.24f, .10f});
      kneeL = lerp(kneeL, {.2f, .6f, -1.2f}, w);
      kneeR = lerp(kneeR, {.2f, .6f, 1.2f}, w);
      toeUp = .7f * w;
      break;
    case BZ_CLIFF:
      P = mixPose(P, {{-.02f, 1.62f, 0}, -.10f, {1, .2f, .3f}, .5f}, w);
      put(0, {g.g->grip.x - .02f, g.g->grip.y - .05f, -.20f});
      put(1, {g.g->grip.x - .02f, g.g->grip.y - .05f, .20f});
      kneeL = lerp(kneeL, {1, .3f, -.3f}, w);
      kneeR = lerp(kneeR, {1, .3f, .3f}, w);
      for (int q = 0; q < 2; q++) hand(q, {-.10f, 2.62f, q ? .34f : -.34f}, w);
      break;
    case BZ_LAZY:
      P = mixPose(P, {{-.36f, .93f, 0}, -1.10f, {.4f, 1, .4f}, 1.1f}, w);
      put(0, {g.g->grip.x - .10f, g.g->grip.y - .02f, -.20f});
      put(1, {g.g->grip.x - .10f, g.g->grip.y - .02f, .20f});
      kneeL = lerp(kneeL, {0, 1, -.4f}, w);
      kneeR = lerp(kneeR, {0, 1, .4f}, w);
      for (int q = 0; q < 2; q++) hand(q, {-.86f, 1.30f, q ? .10f : -.10f}, w);
      break;
    case BZ_BARSPIN: {
      float t = e[BX_BARS] / TAU, u = t - floorf(t), a = smooth(0, .16f, u) * smooth(1, .86f, u);
      P.back -= .25f * a;
      for (int q = 0; q < 2; q++) hand(q, {.08f, 1.16f, q ? .36f : -.36f}, a);
      break;
    }
    case BZ_WHIP: {
      float t = e[BX_WHIP] / TAU, u = t - floorf(t), a = smooth(0, .14f, u) * smooth(1, .84f, u);
      P = mixPose(P, {{-.22f, 1.18f, 0}, .85f, {.9f, .7f, .4f}, 0}, a);
      vec3 l = at({-.16f, .86f, -.17f}), r = at({-.10f, .84f, .17f});
      foot[0] = lerp(R0.at(bmx ? qrot(qaxis({0, 0, 1}, -e[BX_CRANK]), {-g.g->crankR, 0, 0}) + g.g->bb + vec3{0, 0, -.135f} : vec3{}), l, a);
      foot[1] = lerp(R0.at(qrot(qaxis({0, 0, 1}, -e[BX_CRANK]), {g.g->crankR, 0, 0}) + g.g->bb + vec3{0, 0, .135f}), r, a);
      break;
    }
    default:
      break;
  }
  if (float t = sat(-e[BX_KICK]); t > 0) {
    vec3 f = o.p + qrot(o.q, {bmx ? .02f : -.06f, 0, bmx ? -.24f : -.36f});
    f.y = o.p.y + .01f;
    foot[0] = lerp(foot[0], f, t);
    if (t > .5f) onPeg[0] = false;
    P.hip.z -= .035f * t;
    P.back *= 1 - .35f * t;
    kneeL = lerp(kneeL, {.9f, .2f, -.35f}, t);
    if (k == 0) P.hip.x += .02f * t;
    if (bmx) {
      P.hip = lerp(P.hip, {-.12f, .82f, -.05f}, t);
      P.back = lerp(P.back, .30f, t);
    }
  }
  vec3 up = R0.dir({0, 1, 0}), fw = R0.dir({1, 0, 0}), rt = R0.dir({0, 0, 1});
  auto dv = [&](vec3 a) { return fw * a.x + up * a.y + rt * a.z; };
  vec3 sp = norm(vec3{sinf(P.back), cosf(P.back), sinf(roll)});
  b.pelvis = at(P.hip);
  b.spine = dv(sp);
  b.up = norm(dv({sinf(P.back * .55f), cosf(P.back * .55f), roll * .5f}));
  b.hipR = b.shR = rt;
  b.shR = norm(rt + fw * (-o.steer * .30f - (z == BZ_XUP ? w * .35f : 0)));
  b.look = norm(dv(look));
  if (L.fem) b.shW = .165f;
  b.kneeL = dv(kneeL);
  b.kneeR = dv(kneeR);
  b.elbL = dv({elbow.x, elbow.y, -elbow.z});
  b.elbR = dv(elbow);
  for (int q = 0; q < 2; q++) {
    float s = q ? 1.f : -1.f;
    const BikeFrame &ff = onPeg[q] ? g.body : R0;
    vec3 fu = ff.dir({0, 1, 0}), fx_ = ff.dir({1, 0, 0}), fz = ff.dir({0, 0, 1});
    float ta = onPeg[q] ? (k == 0 ? -.40f : k == 1 ? .55f : bmx ? -.10f - .20f * sinf(e[BX_CRANK] + (q ? 0 : PI)) * (1 - sat(e[BX_RISE])) : 0) : toeUp;
    if (!q && e[BX_KICK] < -.5f) ta = 0;
    vec3 d = fx_ * cosf(ta) + fu * sinf(ta), u = fu * cosf(ta) - fx_ * sinf(ta);
    d = norm(d + fz * (s * .14f));
    vec3 an = foot[q] - d * (k == 1 && onPeg[q] ? .02f : .075f) + u * (ANKLE + .012f);
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + d * .15f;
    (q ? b.upR : b.upL) = u;
    const BikeFrame &hf = onBar[q] ? g.bars : R0;
    vec3 pal = onBar[q] ? norm(hf.dir({k == 1 ? .35f : .30f, -.95f, 0})) : norm(hf.dir({.1f, .2f, s}));
    (q ? b.pmR : b.pmL) = onBar[q] ? pal * .125f : pal * .08f;
    (q ? b.haR : b.haL) = grip[q] - (onBar[q] ? pal * .055f : vec3{}) - (onBar[q] ? hf.dir({.035f, 0, 0}) : vec3{});
  }
  return solveBody(b);
}

// Where people sit in a car. seat 0 drives; 1 is beside the driver, 2 and 3 behind, and buses go on row by row.
static vec3 carSeat(const VehSpec &s, int seat) {
  vec3 a = s.seat;
  if (seat == 1)
    a.z = -a.z;
  else if (seat > 1) {
    a.x -= s.half.x > 5 ? .95f * (seat / 2) + .5f : s.half.x > 3.9f ? 2.6f : .88f;
    a.z = seat & 1 ? -a.z : a.z;
    a.y += .02f;
  }
  return a;
}

static bool closedCab(int kind) { return kind == VK_TRUCK || kind == VK_BUS || kind == VK_VAN; }  // upright seats and flat, bus-like wheels

struct WheelPose {
  vec3 c, n;
  float r;
};  // steering wheel: middle, axis towards the driver, radius, in the body frame

static WheelPose steeringWheel(int kind) {
  const VehSpec &s = VEH[kind];
  bool up = closedCab(kind);
  return {s.seat + vec3{up ? .40f : .46f, up ? .30f : .34f, 0}, norm(up ? vec3{-.62f, .78f, 0} : vec3{-.92f, .39f, 0}),
          kind == VK_BUS || kind == VK_TRUCK ? .235f : .185f};
}

static Skel carSkel(const VehS &o, const Look &L, float effort, int seat) {
  const VehSpec &s = VEH[o.kind];
  BikeFrame R{o.p, o.q};
  BodyIn b;
  const bool cab = closedCab(o.kind), low = s.seat.y < .50f;
  vec3 h = carSeat(s, seat);
  float back = cab ? .02f : low ? -.38f : -.24f;
  if (seat > 1) back = -.18f;
  back += effort * .10f;
  vec3 fw = R.dir({1, 0, 0}), up = R.dir({0, 1, 0}), rt = R.dir({0, 0, 1});
  auto dv = [&](vec3 a) { return fw * a.x + up * a.y + rt * a.z; };
  b.pelvis = R.at(h + vec3{0, .09f, 0});
  b.spine = norm(dv({sinf(back), cosf(back), clampf(o.steer, -.5f, .5f) * .12f}));
  b.up = up;
  b.hipR = b.shR = rt;
  b.look = norm(dv({1, -.06f, seat ? .15f * sinf(gTime * .3f + (float)o.gen) : o.steer * .8f}));
  if (L.fem) b.shW = .165f;
  if (low || (!cab && L.scale > 1)) b.spine = norm(b.spine - fw * .05f);
  float gas = seat ? 0 : sat(o.rpm / 6000), reach = cab ? .42f : seat > 1 ? .44f : .60f, floor_ = h.y - (cab ? .36f : low ? .16f : .25f);
  for (int q = 0; q < 2; q++) {
    float z = q ? 1.f : -1.f;
    vec3 a = h + vec3{reach + (q ? .02f * gas : -.05f), 0, z * .12f};
    a.y = floor_ + ANKLE;
    (q ? b.anR : b.anL) = R.at(a);
    float t = seat > 1 || cab ? .1f : .5f - (q ? gas * .2f : 0);
    (q ? b.toeR : b.toeL) = R.at(a) + dv({cosf(t) * .15f, sinf(t) * .15f, z * .02f});
    (q ? b.upR : b.upL) = dv({-sinf(t), cosf(t), 0});
    (q ? b.kneeR : b.kneeL) = dv({.35f, 1, z * .18f});
    (q ? b.elbR : b.elbL) = dv({-.3f, -.8f, z * .6f});
  }
  if (seat == 0) {
    WheelPose w = steeringWheel(o.kind);
    vec3 u = norm(projPlane({0, 1, 0}, w.n)), r{0, 0, 1};
    float turn = clampf(o.steer * 2.4f, -1.35f, 1.35f);
    for (int q = 0; q < 2; q++) {
      float a = (q ? .95f : -.95f) + turn * .75f;
      vec3 d = u * cosf(a) + r * sinf(a), p = w.c + d * w.r;
      (q ? b.haR : b.haL) = R.at(p + d * .045f + w.n * .015f);
      (q ? b.pmR : b.pmL) = R.dir(norm(d * -1.f - w.n * .35f)) * .122f;
    }
  } else
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      (q ? b.haR : b.haL) = R.at(h + vec3{.30f, .20f, z * .11f});
      (q ? b.pmR : b.pmL) = dv({.02f, -1, z * -.1f}) * .07f;
    }
  return solveBody(b);
}

static Skel passengerSkel(const VehS &o, const Look &L, int seat) {
  if (VEH[o.kind].cls == VC_CAR) return carSkel(o, L, 0, seat);
  BikeFrame R{o.p, o.q};
  BodyIn b;
  int k = bikeIdx(o.kind);
  static const vec3 HIP[] = {{-.62f, 1.03f, 0}, {-.66f, .83f, 0}, {-.60f, .87f, 0}, {-.62f, .70f, 0}},
                    PEG[] = {{-.52f, .56f, .20f}, {-.36f, .36f, .24f}, {-.16f, .28f, .20f}, {-.46f, .28f, .17f}};
  vec3 h = HIP[k], fw = R.dir({1, 0, 0}), up = R.dir({0, 1, 0}), rt = R.dir({0, 0, 1});
  b.pelvis = R.at(h);
  b.spine = norm(up + fw * (k == 0 ? .45f : .18f));
  b.up = up;
  b.hipR = b.shR = rt;
  b.look = norm(fw + rt * .25f - up * .05f);
  if (L.fem) b.shW = .165f;
  for (int q = 0; q < 2; q++) {
    float z = q ? 1.f : -1.f;
    vec3 a = PEG[k];
    a.z *= z;
    vec3 an = R.at(a) + up * ANKLE - fw * .05f;
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + fw * .15f;
    (q ? b.upR : b.upL) = up;
    (q ? b.kneeR : b.kneeL) = fw * .8f + up * .5f + rt * (z * .5f);
    (q ? b.elbR : b.elbL) = rt * z - up * .6f;
    (q ? b.haR : b.haL) = R.at({h.x + .42f, h.y + .20f, z * .13f});
    (q ? b.pmR : b.pmL) = rt * (z * -.07f) + fw * .04f;
  }
  return solveBody(b);  // arms round the rider's waist
}

void HelmetArt::init() {
  for (int q = 0; q < 2; q++) {
    Mesh o;
    BikeKit k(&o, q ? 1 : 2);
    k.paint();
    k.m.st.rough = .15f;
    auto dome = [&](float u, float v) {
      float a = (u - .5f) * TAU * .998f, y = lerp(-.115f, .150f, v), fl = sqrtf(std::max(0.f, 1 - powf((y - .015f) / .137f, 2))),
            r = std::max(.004f, .130f * powf(fl, .8f));
      if (y < -.02f) r = std::max(r, lerp(.094f, .128f, sat((y + .115f) / .095f)));
      float c = cosf(a), chin = smooth(.55f, 1, c) * smooth(.02f, -.05f, y) * .026f;
      return vec3{(r * 1.10f + chin) * c + .004f, y + .015f, -r * .97f * sinf(a)};
    };
    k.skin(34, 20, dome, true);
    k.m.st = S(0x1a2026, M_PLAIN, .05f);
    k.skin(
        16, 8,
        [&](float u, float v) {
          vec3 p = dome(.5f + (u - .5f) * .52f, lerp(.36f, .72f, v));
          vec3 n = norm(vec3{p.x, 0, p.z});
          return p + n * .0045f;
        },
        false);
    if (!q) {
      k.dark();
      for (float z : {-1.f, 1.f}) k.m.cyl({.012f, .055f, z * .124f}, {.012f, .055f, z * .134f}, .017f, .015f, 12);
    }
    shell[q].upload(o);
  }
}

// ---- helmets, and the riders of traffic -------------------------------------
// Who is at the controls of a vehicle: the same person for as long as it exists.
Look driverLook(const VehS &o) {
  Rng r((int)(o.gen * 7919u % 1000003u));
  Look l = randomLook(r);
  if (o.driver == DR_COP) {
    l.topT = 2;
    l.top = rgb(0x16203a);
    l.top2 = rgb(0x24365c);
    l.pants = rgb(0x141a2c);
    l.shoeT = 2;
    l.shoe = rgb(0x141416);
    l.hatT = 2;
    l.hat = rgb(0x121a30);
    l.bag = 0;
  }
  if (l.topT == 3 && VEH[o.kind].cls != VC_CAR) l.topT = 2;
  l.hold = 0;
  l.skirt = false;
  if (l.bag == 2 || l.bag == 3) l.bag = 0;
  if (o.kind == VK_BMX) {
    l.bag = 4;
    l.bagC = rgb(r.chance(.5f) ? 0xd8a01c : 0xc8361e);
    if (l.topT > 2) l.topT = 1;
    l.hatT = r.chance(.6f) ? 2 : 1;
  }
  if (o.kind == VK_SPORTBIKE || o.kind == VK_CHOPPER) {
    l.topT = 2;
    l.open = false;
    l.top = o.kind == VK_CHOPPER ? rgb(0x1c1a1a) : o.col * .55f + vec3{.05f, .05f, .05f};
    l.top2 = rgb(0x26262a);
    l.bag = 0;
    l.shoeT = 2;
    l.shoe = rgb(0x17171a);
    l.phones = false;
  }
  return l;
}

// Draws everybody on two wheels except the player. b is the frame's dynamic mesh.
void drawRiders(MB &b, const Snap &s, const View &v) {
  vec3 f = norm(v.at - v.eye);
  for (int i = 0; i < VEH_MAX; i++) {
    const VehS &o = s.veh_[i];
    if (o.kind < 0 || o.driver < 0 || i == s.veh || VEH[o.kind].cls == VC_CAR) continue;
    vec3 d = o.p - v.eye;
    float L = len(d);
    if (L > 110 * std::min(2.f, 1.05f / v.fov) || (L > 5 && dot(d, f) < -2)) continue;
    bool lid = o.kind != VK_BMX;
    Look l = driverLook(o);
    Skel k = riderSkel(o, l, lid ? 0 : .5f);
    if (lid) {
      l.hatT = 0;
      l.hairT = 3;
    }
    drawPerson(b, k, l, lodFor(L));
    if (lid && !(o.gen % 5 == 0 && o.kind == VK_CHOPPER))
      drawHelmet(k, o.kind == VK_SCOOTER ? rgb(o.gen & 1 ? 0xeeeae0 : 0xc8362a) : o.kind == VK_CHOPPER ? rgb(0x18181a) : o.col, L > 14);
  }
}
