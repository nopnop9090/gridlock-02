// GRIDLOCK '02 - tyres, engine and suspension
#include "physics/driving.h"

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/view.h"
#include "map/jersey.h"
#include "world/solids.h"
#include "world/world.h"
#include "world/events.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"
#include "render/fx.h"
#include "audio/synth.h"
#include "physics/hulls.h"
#include "physics/bending.h"
#include "physics/debris.h"

// ---- driving ----------------------------------------------------------------
static float surfaceGrip(int sf) {
  switch (sf) {
    case SF_GRASS:
      return .62f;
    case SF_DIRT:
      return .66f;
    case SF_WOOD:
      return .85f;
    case SF_METAL:
      return .82f;
    case SF_BRICK:
      return .95f;
    case SF_WATER:
      return .3f;
    default:
      return 1;
  }
}

// Height of the ground under a wheel: the tyre is round, so it meets a kerb a little early and climbs it.
static Ground underWheel(vec3 p, vec3 dir, float r, float yMax) {
  Ground g = W.ground(p.x, p.z, yMax);
  for (float q : {.66f, -.66f}) {
    Ground a = W.ground(p.x + dir.x * r * q, p.z + dir.z * r * q, yMax);
    a.y -= r * .249f;
    if (a.y > g.y) g.y = a.y;
  }
  return g;
}

static float gearTop(const VehSpec &s, const Feel &f, int g) {
  return s.vmax * 1.05f * powf(.27f, (float)(f.gears - g) / (f.gears - 1));
}  // speed at the red line in gear g

// Suspension, tyres, engine and steering of a car for one tick: changes its velocity and spin.
void driveCar(Shell &b, float dt) {
  Vehicle &c = *b.c;
  const VehSpec &s = c.s();
  const Feel &f = FEEL[c.kind];
  const float m = s.mass, sp = dot(c.v, b.X), side = dot(c.v, b.Z), a = fabsf(sp), T = suspTravel(c.kind);
  bool dead = c.wrecked || c.health <= 0 || c.wetT > 1.5f;
  vec3 up{0, 1, 0};
  float thr = dead ? 0 : c.in.thr, brk = c.in.brk;
  if (thr < 0 && sp > 1.2f) {
    brk = std::max(brk, -thr);
    thr = 0;
  }
  if (thr > 0 && sp < -1.2f) {
    brk = std::max(brk, thr);
    thr = 0;
  }
  c.thr = damp(c.thr, fabsf(thr), 12, dt);
  c.v.y -= CAR_G * dt;
  c.shiftT = std::max(0.f, c.shiftT - dt);
  // steering: as much lock as the tyres can use at this speed, quicker back to the middle, and into a slide by itself
  float wb = s.axF - s.axR, V = sqrtf(sp * sp + side * side), beta = V > 3 && c.gear > 0 ? atan2f(side, sp) * sat((V - 3) / 5) : 0,
        lock = std::min(s.steer, atanf(wb * CAR_G * s.grip * 1.12f / std::max(a * a, 1.f)) + .055f), want = c.in.steer * lock;
  if (sp > 3) want = clampf(want + clampf(beta * .62f, -.42f, .42f), -s.steer, s.steer);
  float quick = (fabsf(want) < fabsf(c.steer) || want * c.steer < 0 ? 11 : 6.5f) * f.turn;
  c.steer = damp(c.steer, want, quick, dt);
  // engine and automatic gearbox
  float fwd = 0;
  {
    float n = 0;
    for (int w = 0; w < 4; w++) {
      float k = w < 2 ? s.drive : 1 - s.drive;
      fwd += c.wv[w] * s.wheelR * k;
      n += k;
    }
    fwd /= n;
  }
  bool rev = thr < 0 || (thr == 0 && sp < -.6f && c.gear == 0);
  if (rev)
    c.gear = 0;
  else if (c.gear < 1)
    c.gear = 1;
  float vg = rev ? 9.5f : gearTop(s, f, c.gear), x = fabsf(fwd) / vg;
  if (!rev && c.shiftT <= 0) {
    if (x > .95f && c.gear < f.gears && a > vg * .7f) {
      c.gear++;
      c.shiftT = .17f;
    } else if (c.gear > 1 && a < gearTop(s, f, c.gear - 1) * (thr > .8f ? .72f : .5f))
      c.gear--;
  }
  float fine = lerp(.5f, 1.f, sat((c.health - .08f) / .45f));
  if (c.health < .25f && fmodf(gTime * 1.7f + c.id, 1.f) < .22f) fine *= .3f;  // a hurt engine loses power, then stutters
  float push = 0;
  if (thr != 0 && c.shiftT <= 0 && x < 1.03f) {
    float q = std::max(x, .3f);
    push = s.power * f.pull * 1000 * (.72f + .9f * q - .75f * q * q) / (.87f * vg) * thr * fine * (rev ? .55f : 1);
  }
  float idle = c.kind == VK_BUS || c.kind == VK_TRUCK ? 620 : 850,
        rpm = dead ? 0 : idle + (f.red - idle) * std::max(std::min(x, 1.08f), c.thr * .34f * (x < .35f));
  c.rpm = damp(c.rpm, rpm, c.shiftT > 0 ? 9 : 16, dt);
  c.engine = !dead && c.driver != DR_NONE ? true : dead ? false : c.engine;
  // wheels
  vec3 hub[4];
  float comp[4], N0[4], N[4];
  Ground g[4];
  int down = 0;
  bool bent = c.dent >= 0;
  for (int w = 0; w < 4; w++) {
    N0[w] = m * CAR_G * (w < 2 ? -s.axR : s.axF) / wb * .5f;
    comp[w] = -1;
    c.contact[w] = false;
    if (c.broken >> (VP_WHEEL_FL + w) & 1 || b.Y.y < .3f) continue;
    hub[w] = b.world(wheelHub(c.kind, w, 0, bent ? c.d : nullptr));
    g[w] = underWheel(hub[w], b.X, s.wheelR, hub[w].y + T * b.Y.y + .08f);
    if (g[w].y < terrainY(hub[w].x, hub[w].z) - .5f) continue;
    comp[w] = (g[w].y + s.wheelR - hub[w].y) / std::max(.35f, b.Y.y);
  }
  const float tc = c.in.hand ? 1.6f : f.spin;
  float wet = 1 - .26f * gEnv.wet, slide = 0, slam = 6;
  vec3 slamP;
  vec3 X = b.X, Z = b.Z;
  const int first = lround(gTime * 120.) & 1;
  for (int i = 0; i < 4; i++) {  // left and right take turns to go first, or the car would pull to one side
    const int w = i ^ first;
    if (comp[w] <= 0) {
      c.susp[w] = damp(c.susp[w], 0, 12, dt);
      c.slip[w] = 0;
      c.marking &= ~(1 << w);
      c.wv[w] = damp(c.wv[w], w < 2 && s.drive < .4f ? c.wv[w] : c.thr > .1f ? vg * 1.05f * sgn(thr) / s.wheelR : 0, brk > .1f ? 9 : 1.6f, dt);
      c.spin[w] += c.wv[w] * dt;
      continue;
    }
    c.contact[w] = true;
    down++;
    float k = N0[w] / (SUSP_REST * T), z = comp[w];
    vec3 gp{hub[w].x, g[w].y, hub[w].z}, n = g[w].n, vc = b.vel(gp);
    float vd = -dot(vc, n) / std::max(.4f, dot(b.Y, n)), cd = 2 * sqrtf(k * N0[w] / CAR_G) * (vd > 0 ? .30f : .46f), o = std::max(0.f, comp[w ^ 1]),
          load = k * z + cd * vd + k * .16f * (z - o);
    if (z > T * .9f) load += k * 7 * (z - T * .9f);
    N[w] = clampf(load, 0, N0[w] * 6);
    if (z > T * .85f && c.susp[w] < .8f && vd > slam) slam = vd, slamP = hub[w] - b.O;
    c.susp[w] = clampf(z / T, 0, 1.45f);  // past its stop the wheel goes up into the arch, not into the road
    bool front = w < 2;
    float st = (front ? c.steer : 0) + c.toe[w], cs = cosf(st), sn = sinf(st);
    vec3 u = norm(projPlane(X * cs + Z * sn, n)), r = cross(u, n);
    float vx = dot(vc, u), vy = dot(vc, r), hold = N0[w] / CAR_G / dt, over = N[w] / N0[w],
          mu = s.grip * (front ? f.front : f.rear) * surfaceGrip(g[w].surf) * wet * (1.04f - .06f * std::min(over, 3.f)) * (1 - 1.1f * fabsf(c.toe[w])),
          F = mu * N[w];
    float drive = push * (front ? s.drive : 1 - s.drive) * .5f, stop = brk * s.brake * N[w] + (c.thr < .05f ? .045f : .012f) * N[w], fx_, fy;
    bool lock4 = c.in.hand && !front;
    float sl;
    if (lock4) {
      float v = sqrtf(vx * vx + vy * vy) + 1e-4f, q = std::min(F * (a > 4 ? .66f : 1.f), v * hold * .5f) / v;
      fx_ = -vx * q;
      fy = -vy * q * .82f;
      c.wv[w] = damp(c.wv[w], 0, 26, dt);
      sl = v;
    } else {
      float at = vy / (fabsf(vx) + .9f), curve = sinf(1.45f * atanf(13.5f * at));
      fy = -curve * F;
      float slow = fabsf(vy) * hold * .42f;
      fy = clampf(fy, -slow, slow);
      float brakeF = std::min(std::min(stop, F * .95f), fabsf(vx) * hold * .8f);
      float go = drive;
      if (tc < 1) {
        float q = fabsf(fy) / (F + 1), mx = F * tc * sqrtf(std::max(.12f, 1 - .72f * q * q));
        go = clampf(go, -mx, mx);
      }
      bool spinning = fabsf(go) > F * .97f;
      fx_ = clampf(go, -F * .96f, F * .96f) - sgn(vx) * brakeF;
      if (spinning) fx_ = clampf(fx_, -F * .88f, F * .88f);
      float used = std::min(1.f, fabsf(fx_) / (F + 1)), room = F * sqrtf(1 - .80f * used * used) * (spinning ? .72f : 1);
      fy = clampf(fy, -room, room);
      float roll = vx / s.wheelR, extra = spinning ? std::min(fabsf(go) / (F + 1) - .96f, tc - .9f) * 26 : 0;
      if (brakeF > F * .93f && a > 6) roll *= .8f;
      c.wv[w] = damp(c.wv[w], roll + sgn(go) * std::max(0.f, extra), spinning ? 7 : 30, dt);
      sl = sqrtf(vy * vy + (c.wv[w] * s.wheelR - vx) * (c.wv[w] * s.wheelR - vx));
    }
    c.spin[w] += c.wv[w] * dt;
    vec3 J = (u * fx_ + r * fy) * dt;
    b.push(gp + b.Y * (s.cgY * .9f * (1 - f.lean)), J);
    b.push(gp, n * (N[w] * dt));
    float mk = sat((sl - 2.4f) / 6) * sat(over * 1.2f);
    c.slip[w] = mk;
    slide = std::max(slide, mk);
    int sf = g[w].surf;
    bool soft = sf == SF_GRASS || sf == SF_DIRT;
    if (mk > .12f || (soft && a > 3)) {
      vec3 q = gp + n * .012f;
      if (c.marking >> w & 1) {
        float L = len(q - c.mark[w]);
        if (L > .24f) {
          if (L < 2.5f) fx.skid(c.mark[w], q, s.wheelW * .92f, soft ? .35f + mk * .4f : mk, sf);
          c.mark[w] = q;
        }
      } else {
        c.marking |= 1 << w;
        c.mark[w] = q;
      }
      if (debris.r.chance((soft ? .06f * sat(a / 12) + mk * .2f : mk * mk * .34f)) && len(gp - hero.p) < 90)
        fx.tyre(gp, c.v * .25f + u * (vx - c.wv[w] * s.wheelR) * .12f, soft ? sat(a / 14) : mk, sf);
    } else
      c.marking &= ~(1 << w);
  }
  if (slam > 6.3f && c.hitT > .15f) {  // down hard from a height: the springs go solid, the floor buckles, things shake loose
    float full = 0;
    const vec3 l = b.turnIn(slamP);
    dent(c, -1, l + vec3{0, .1f, 0}, {0, 1, 0}, clampf((slam - 6) * .022f, 0, .20f), full);
    c.health = std::max(0.f, c.health - (slam - 6) * (slam - 6) * .0022f);
    fx.sparks(b.O + slamP, c.v * .5f, 10);
    fx.dust(b.O + slamP, c.v * .2f, .3f);
    noiseAt(SX_CRASH, b.G, clampf(slam * .035f, .2f, .55f), .8f);
    if (slam > 7.5f)
      for (int p : {VP_BUMP_F, VP_BUMP_R})
        if (!(c.broken >> p & 1) && debris.r.chance((slam - 7) * .14f)) c.loose |= 1u << p;
    c.hitT = 0;
    c.hitV = slam * .6f;
  }
  auto yaw = [&](float r) { c.w -= b.Y * r; };
  float turn = -dot(c.w, b.Y);
  if (down >= 2) {  // the arcade part: the handbrake throws the tail round, and slides catch themselves unless the player keeps asking for them
    if (c.in.hand && V > 4 && turn * c.in.steer < 1.7f) yaw(c.in.steer * 4.2f * f.hand * sat(V / 9) * dt);
    if (!c.in.hand && V > 4) {
      const bool past = fabsf(beta) > 1.62f;
      const float al = past ? beta - sgn(beta) * PI : beta;  // past broadside he swings on round, tail first, instead of back
      yaw(clampf(al, -.8f, .8f) * 4.2f * sat(V / 12) * dt);
      if (!past && turn * beta < 0) yaw(-turn * std::min(1.f, sat((fabsf(beta) - .38f) * 3) * 11 * dt));
    }
    float mx = CAR_G * s.grip * 1.3f / std::max(a, 5.f) + (c.in.hand ? 1.3f : .15f);
    if (fabsf(turn) > mx) yaw(-sgn(turn) * std::min(fabsf(turn) - mx, 1.f) * 7 * dt);
    if (fabsf(c.in.steer) < .05f) yaw(-turn * std::min(1.f, .9f + a * .03f) * dt);
  } else if (!down) {
    c.w += cross(b.Y, up) * (2.2f * std::max(0.f, b.Y.y) * dt);
    c.w *= 1 - .9f * dt;
    yaw(c.in.steer * 1.3f * dt);
    c.w += b.Z * (c.in.lean * -1.6f * dt);
  }
  // on its side or roof: whoever wants to drive on rocks it back over, sooner when he asks for it; everybody else gets out
  if (b.Y.y < .4f && len(c.v) < 3 && c.driver >= 0 && c.driver != DR_CIVIL && !dead) {
    c.flipT += dt;
    if (c.flipT > (c.in.thr != 0 || c.in.steer != 0 ? .5f : 1.4f)) {
      float d = fabsf(b.Z.y) < .35f && fabsf(c.in.steer) > .1f ? c.in.steer : b.Z.y >= 0 ? 1.f : -1.f;
      c.w += b.X * ((2.4f * d - dot(c.w, b.X)) * 9 * dt);
      c.v.y += CAR_G * .35f * dt;
    }
  } else
    c.flipT = std::max(0.f, c.flipT - dt * 2);
  float cdA = s.power * 1000 * .84f / (s.vmax * s.vmax * s.vmax * m);
  c.v -= c.v * (std::min(len(c.v) * cdA, .5f) * dt);
  if (down) c.v -= b.Y * (a * a * (c.kind == VK_SPORT ? .0016f : .0007f) * CAR_G * .5f * dt);
  c.w *= 1 - .25f * dt;
  float wy = waterY(b.G.x, b.G.z);
  if (b.G.y < wy + .3f) {  // in the water: it floats for a moment, then goes down by the nose
    const vec3 top{b.G.x, wy, b.G.z};
    if (c.wetT == 0) {
      fx.splash(top, clampf(len(c.v) * .10f + fabsf(c.v.y) * .16f, .6f, 3), flat(c.v));
      gEvents.push(EV_SPLASH, top, -c.v.y, c.id, c.driver);
      noiseAt(SX_SPLASH, b.G, 1, .8f);
    }
    c.wetT += dt;
    float deep = sat((wy + .35f - b.G.y) / (s.half.y * 1.6f)), full = sat((c.wetT - 2.5f) / 6);
    c.v.y += (CAR_G * deep * lerp(1.75f, .74f, full) - c.v.y * (2.6f * deep)) * dt;
    c.v *= 1 - (.9f * deep) * dt;
    c.w *= 1 - 1.8f * deep * dt;
    c.w += cross(b.Y, up) * (1.8f * deep * (1 - .6f * full) * dt) - b.Z * (.42f * full * dt);
    if (b.G.y > wy - .8f) {
      if (len(flat(c.v)) > 1.5f && debris.r.chance(.3f))
        fx.wake(top, flat(c.v), s.half.z);
      else if (debris.r.chance(.05f))
        fx.foam(top + b.X * debris.r.r(-2, 2) + b.Z, .4f, .3f);
    } else if (c.wetT < 22 && debris.r.chance(.07f))
      fx.foam(top + vec3{debris.r.r(-1, 1), 0, debris.r.r(-1, 1)}, debris.r.r(.12f, .4f), .5f);
  }
  if (c.sndT[0] <= 0 && slide > .30f) {
    noiseAt(SX_SKID, b.G, .20f + .35f * slide, debris.r.r(.92f, 1.08f) * (m > 4000 ? .75f : 1));
    c.sndT[0] = .24f;
  }
  if (a > 1 || c.thr > .1f) c.exh += dt * (c.thr > .5f ? 14 : 7);
  if (c.engine && !dead && c.exh > 1 && len(b.G - hero.p) < 45 && a < 12) {
    c.exh = 0;
    fx.exhaust(b.world({-s.half.x - .05f, s.cy - s.half.y + .16f, s.half.z * .55f}), c.v * .4f - b.X * .9f, .3f + .5f * c.thr);
  }
  c.lights = (c.lights & ~(VL_BRAKE | VL_HEAD | VL_REVERSE | VL_HORN | VL_FIRE)) | (brk > .1f || c.in.hand ? VL_BRAKE : 0) |
             (gEnv.lamps() && !dead && c.driver != DR_NONE ? VL_HEAD : 0) | (rev && sp < 0 ? VL_REVERSE : 0) | (c.in.horn || c.stuck > 0 ? VL_HORN : 0);
}
