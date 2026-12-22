// GRIDLOCK '02 - damage, fire, explosions
#include "physics/damage.h"
#include "weapons/blast.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "world/solids.h"
#include "world/world.h"
#include "world/events.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "render/fx.h"
#include "audio/synth.h"
#include "physics/hulls.h"
#include "physics/bending.h"
#include "physics/debris.h"

// ---- damage -----------------------------------------------------------------
static int doorNode(const VehSpec &s, float x) { return std::max(1, std::min(LX - 2, (int)lroundf((x / s.half.x * .5f + .5f) * (LX - 1)))); }

// Looks at how far the metal has moved and lets go of whatever could not have stayed on.
static void shed(Vehicle &c, float bang, vec3 out) {
  if (c.s().cls != VC_CAR) return;
  auto D = [&](int i, int j, int k) -> const vec3 & { return c.d[(i * LY + j) * LZ + k]; };
  auto test = [&](int part, float amt, float loose, float off) {
    if (c.broken >> part & 1) return;
    if (amt > off)
      tearOff(c, part, out);
    else if (amt > loose && hasPart(c.kind, part))
      c.loose |= 1u << part;
  };
  float f = 0, b = 0, hood = 0, boot = 0;
  for (int k = 0; k < LZ; k++) {
    for (int j = 0; j < 2; j++) {
      f = std::max(f, -D(LX - 1, j, k).x);
      b = std::max(b, D(0, j, k).x);
    }
    hood = std::max(hood, std::max(-D(LX - 1, 2, k).x * .8f, D(LX - 2, 2, k).y * 2));
    boot = std::max(boot, std::max(D(0, 2, k).x * .8f, D(1, 2, k).y * 2));
  }
  test(VP_BUMP_F, f, .10f, bang > 9 ? .33f : 9);
  test(VP_BUMP_R, b, .10f, bang > 9 ? .33f : 9);
  test(VP_HOOD, hood, .20f, bang > 17 ? .52f : 9);
  test(VP_TRUNK, boot, .20f, bang > 15 ? .50f : 9);
  test(VP_LAMP_L, len(D(LX - 1, 1, 0)), 9, .07f);
  test(VP_LAMP_R, len(D(LX - 1, 1, LZ - 1)), 9, .07f);
  for (int part : {VP_DOOR_FL, VP_DOOR_FR, VP_DOOR_RL, VP_DOOR_RR}) {
    bool rt = part & 1 ? part == VP_DOOR_FR || part == VP_DOOR_RR : false;
    rt = part == VP_DOOR_FR || part == VP_DOOR_RR;
    int i = doorNode(c.s(), c.s().door.x + (part >= VP_DOOR_RL ? -1.05f : .1f));
    float z = D(i, 1, rt ? LZ - 1 : 0).z * (rt ? -1 : 1);
    test(part, z, .13f, bang > 11 ? .30f : 9);
  }
  auto shake = [&](int i, int j, int k) {
    int n = (i * LY + j) * LZ + k;
    return len(c.d[n]) + len(c.dv[n]) * .012f;
  };
  float gf = 0, gr = 0, gl = 0, gt = 0;
  for (int k = 0; k < LZ; k++) {
    gf = std::max(gf, shake(4, 2, k));
    gr = std::max(gr, shake(1, 2, k));
  }
  for (int i = 2; i < 5; i++) {
    gl = std::max(gl, shake(i, 2, 0));
    gt = std::max(gt, shake(i, 2, LZ - 1));
  }
  test(VP_GLASS_F, gf, 9, .115f);
  test(VP_GLASS_R, gr, 9, .17f);
  test(VP_GLASS_L, gl, 9, .11f);
  test(VP_GLASS_RT, gt, 9, .11f);
  if (bang > 15)
    for (int w = 0; w < 4; w++) {
      vec3 h = wheelHub(c.kind, w, SUSP_REST, nullptr);
      if (len(latticeAt(c.s(), c.d, h)) > .34f + .16f * nodeNoise(c.gen, w, 7)) tearOff(c, VP_WHEEL_FL + w, out + c.right() * (w & 1 ? 2.f : -2.f));
    }
}

// What a hard hit leaves behind: flakes of paint and trim, crumbs on the road, a radiator that bursts and a horn that will not stop.
static void scatter(Vehicle &c, vec3 at, vec3 v, float bang) {
  const float k = sat(bang / 20);
  fx.burst(at, v + vec3{0, 1.4f, 0}, 5 + (int)(26 * k), 2.2f + 3.5f * k, c.col * .8f, 1, .013f, Fx::DROP, 9.8f, 1.3f);
  fx.burst(at, v + vec3{0, 1.2f, 0}, 5 + (int)(24 * k), 2 + 3 * k, {.05f, .05f, .055f}, 1, .017f, Fx::DROP, 9.8f, 1.3f);
  if (bang > 9)
    fx.burst(at, v + vec3{0, 2.2f + 2 * k, 0}, 2 + (int)(9 * k), 2 + 3 * k, k > .7f ? c.col * .6f : vec3{.06f, .06f, .065f}, 1, .034f, Fx::DROP, 9.8f, 1.5f);
  if (const float g = W.ground(at.x, at.z, at.y + .3f).y; at.y - g < 1.6f && !inRiver(at.x))
    fx.litter({at.x + c.v.x * .06f, g, at.z + c.v.z * .06f}, .6f + 1.1f * k, .30f + .60f * k, c.col);
}

// A moment after a hard hit it shows what else has gone: the radiator, the horn.
static void aftermath(Vehicle &c) {
  Rng &r = debris.r;
  const float bang = c.hitV;
  const vec3 at = c.at({c.s().half.x * .8f, c.s().cy, 0});
  float in = 0;
  for (int q = 0; q < LZ; q++) in = std::max(in, -c.d[((LX - 1) * LY + 1) * LZ + q].x);
  if (in > .22f && c.boil == 0 && c.kind != VK_BUS && c.kind != VK_SPORT) c.boil = r.r(16, 30), noiseAt(SX_SPRAY, at, .5f, .7f);
  if (in > .28f && bang > 11 && c.stuck == 0 && r.chance(c.driver == DR_PLAYER ? .22f : .4f)) c.stuck = r.r(4, 12);
}

// After the contacts of a tick: health, parts, sound, sparks and the news.
void suffer(Shell &s, int by) {
  Vehicle &c = *s.c;
  float hard = c.kind == VK_BUS || c.kind == VK_TRUCK ? .55f : 1;
  if (s.work > .02f && !c.wrecked) {
    c.health = std::max(0.f, c.health - s.work / 760 * hard);
    c.blame = by;
  }
  if (s.bang > 1.6f) {
    if (s.bang > 2.4f && c.hitT > .3f) {
      gEvents.push(EV_CRASH, s.at, s.bang, c.id, by);
      bool big = s.bang > 5;
      if (c.sndT[1] <= 0) {
        noiseAt(big ? SX_CRASH : SX_THUD, s.at, big ? .35f + .85f * sat(s.bang / 24) : .15f + s.bang * .09f,
                debris.r.r(.9f, 1.1f) * (c.s().mass > 4000 ? .78f : 1));
        c.sndT[1] = .16f;
      }
      const vec3 v = s.v0 + s.away * (s.bang * .8f);
      const bool flank = fabsf(dot(s.away, s.Z)) > .7f;  // two bodies hide what happens between them, so it comes out at both ends of the touching part
      for (int e = 0; e < 2; e++) {
        vec3 l = s.local(s.at), q = flank ? s.X : s.Z;
        float &w = flank ? l.x : l.z;
        w = e ? (flank ? s.l1.x : s.l1.z) + .10f : (flank ? s.l0.x : s.l0.z) - .10f;
        l.y = lerp(s.l0.y, s.l1.y, .6f);
        q = q * ((e ? 1.f : -1.f) * (1 + s.bang * .13f));
        const vec3 at = s.world(l) + s.away * .1f;
        if (s.bang > 4) {
          fx.sparks(at, v * .6f + q * 1.6f + s.away * (s.bang * .2f), (int)(3 + s.bang));
          fx.dust(at, v * .25f + q * .5f + s.away * .5f, sat(s.bang / 18));
        }
        if (s.bang > 5.5f && c.s().cls == VC_CAR) scatter(c, at, v * .5f + q, s.bang * .8f);
      }
      if (c.kind == VK_BUS && s.bang > 13 && flank) tearOff(c, dot(s.away, s.Z) > 0 ? VP_GLASS_L : VP_GLASS_RT, s.away * -1.f);
    }
    if (s.bang > 2.4f || c.hitT > .3f) c.hitV = c.hitT > .3f ? s.bang : std::max(c.hitV, s.bang);
    c.hitT = 0;
    c.idle = 0;
  }
  if (s.slide > 2.6f && c.sndT[2] <= 0) {
    float k = sat(s.slide / 18);
    fx.sparks(s.slideP, s.slideV * .75f, 3 + (int)(k * 14));
    if (debris.r.chance(.35f)) noiseAt(SX_SCRAPE_CAR, s.slideP, .22f + .5f * k, debris.r.r(.9f, 1.1f));
    c.sndT[2] = .035f;
  }
  if (c.soft && (s.work > .05f || c.crushT < .3f))
    shed(c, std::max(s.bang, c.hitT < .2f ? c.hitV : 0), norm(c.p + vec3{0, .8f, 0} - s.at) * -2.f + vec3{0, 1.5f, 0});
}

// Smoke, fire and loose parts, at any time and in any mode.
void upkeep(Vehicle &c, float dt) {
  c.hitT += dt;
  for (float &t : c.sndT) t = std::max(0.f, t - dt);
  Rng &r = debris.r;
  if (gDents.puts - c.dentAt > DentPool::N * 2 / 5 && c.dent >= 0) {
    c.dent = gDents.put(c.d);
    c.dentAt = gDents.puts;
  }
  float sp = len(c.v);
  if (c.loose && sp > 9 && c.mode == VM_SIM)
    for (int p : {VP_HOOD, VP_BUMP_F, VP_BUMP_R, VP_TRUNK, VP_DOOR_FL, VP_DOOR_FR, VP_DOOR_RL, VP_DOOR_RR})
      if (c.loose >> p & 1) {
        if (p == VP_BUMP_F || p == VP_BUMP_R) {
          if (r.chance(.12f) && c.contact[0]) {
            vec3 m, h;
            partBox(c.kind, p, m, h);
            fx.sparks(c.at({m.x, .03f, r.r(-.6f, .6f)}), c.v * .8f, 2);
          }
        }
        if (r.chance((p == VP_HOOD ? sat((sp - 20) / 25) * 1.2f : .10f * sat(sp / 30)) * dt)) tearOff(c, p, p == VP_HOOD ? vec3{0, 6, 0} : vec3{0, 1, 0});
      }
  if (c.hitT >= .35f && c.hitT - dt < .35f && c.hitV > 6.5f && !c.wrecked && c.s().cls == VC_CAR) aftermath(c);
  if (c.stuck > 0) {
    c.stuck -= dt;
    if (c.wrecked) c.stuck = 0;
    c.lights = (c.lights & ~VL_HORN) | (c.stuck > 0 ? VL_HORN : 0);
  }
  if (c.health > .4f && !c.wrecked && c.fireT <= 0 && c.boil <= 0) return;
  bool nearby = len(c.p - hero.p) < 170;
  const VehSpec &s = c.s();
  bool rear = c.kind == VK_BUS;
  vec3 e = {s.half.x * (rear ? -.85f : .68f), s.cy + s.half.y * (rear ? .2f : s.cls == VC_CAR ? .2f : 0), 0};
  if (c.dent >= 0) e += latticeAt(s, c.d, e) * .7f;
  float wide = s.half.z * .5f;
  vec3 p = c.at(e), v = c.v * .35f;
  auto puff = [&](float rate, float size, float dark, float rise, float life) {
    if (nearby && r.chance(rate * dt))
      fx.smoke(p + c.right() * r.r(-wide, wide), v + vec3{r.r(-.3f, .5f), rise * r.r(.8f, 1.2f), r.r(-.3f, .3f)}, size * r.r(.8f, 1.25f), dark,
               life * r.r(.8f, 1.2f));
  };
  auto burnUp = [&](float rate, float size) {
    float up = clampf(size, .45f, 1);
    if (nearby && r.chance(rate * dt)) {
      vec3 q = p + c.right() * r.r(-wide, wide) * 1.3f + c.fwd() * r.r(-.5f, .5f);
      fx.fire(q, v + vec3{r.r(-.2f, .3f), r.r(1.3f, 2.5f) * up, r.r(-.2f, .2f)}, size * r.r(.8f, 1.3f), r.r(.42f, .8f) * up);
    }
  };
  if (c.boil > 0 && !c.wrecked) {
    c.boil = c.boil > dt ? c.boil - dt : -1;
    const float k = sat(c.boil / 9);
    const vec3 q = c.at({e.x + s.half.x * .16f, e.y + .06f, r.r(-wide, wide) * .7f});
    if (nearby && r.chance((4 + 14 * k) * dt))
      fx.smoke(q, v + vec3{r.r(-.3f, .4f), r.r(1.1f, 2.4f) * (.5f + .5f * k), r.r(-.3f, .3f)}, r.r(.45f, .95f), .05f, r.r(.9f, 1.7f));
    if (c.health > .4f && c.fireT <= 0) return;
  }  // a burst radiator
  c.lights &= ~VL_FIRE;
  if (c.wrecked) {
    c.fireT += dt;
    if (c.fireT < 16) {
      float k = 1 - c.fireT / 16;
      c.lights |= VL_FIRE;
      e.x = r.r(-.6f, .6f) * s.half.x;
      e.y = s.cy + s.half.y * .3f;
      p = c.at(e);
      burnUp(46 * k + 12, lerp(.5f, .9f, k));
      puff(12, 1.8f, .95f, 2.4f, 3.6f);
    } else if (c.fireT < 60)
      puff(4 * (1 - c.fireT / 60), 1.4f, .6f, 1.2f, 3);
    return;
  }
  if (c.health <= 0) {
    c.fireT += dt;
    c.burn = sat(c.fireT / 7.6f);
    c.lights |= VL_FIRE;
    burnUp(lerp(45, 65, c.burn), lerp(.42f, .95f, c.burn));
    puff(lerp(8, 20, c.burn), 1.3f, .95f, 2.2f, 2.8f);
    if (c.fireT > 7.2f) cars.explode(c.id, c.blame);
    return;
  }
  if (c.engine) {
    float k = 1 - c.health / .4f;
    puff(lerp(3, 17, k), lerp(.5f, 1.1f, k), lerp(.12f, .9f, sat(k * 1.3f - .2f)), 1.3f, 1.8f);
  }
}

void Garage::hurt(int i, vec3 p, vec3 dir, float amount, int by) {  // a bullet, a bat or a blast at p, going along dir
  if (i < 0 || !v[i].on || v[i].wrecked) return;
  Vehicle &c = v[i];
  float full = 0;
  c.health = std::max(0.f, c.health - amount);
  if (c.s().cls == VC_CAR) {
    vec3 l = c.local(p), m = qrot(qconj(c.q), dir);
    dent(c, -1, l, m, clampf(amount * .5f, .01f, .2f), full);
    if (l.y > c.s().cy) {
      int g = fabsf(l.z) > c.s().half.z * .7f ? (l.z > 0 ? VP_GLASS_RT : VP_GLASS_L) : l.x > c.s().seat.x ? VP_GLASS_F : VP_GLASS_R;
      if (r.chance(.6f)) tearOff(c, g, dir * 2.f);
    }
  }
  fx.sparks(p, dir * -3.f, 5);
  if (c.mode == VM_RAIL) c.mode = VM_SIM;
  c.blame = by;
}

void Garage::explode(int i, int by) {
  Vehicle &c = v[i];
  if (c.wrecked) return;
  c.wrecked = true;
  c.health = 0;
  c.burn = 1;
  c.fireT = 0;
  c.engine = false;
  c.siren = false;
  c.idle = 0;
  vec3 at = c.at({0, c.s().cy, 0});
  gEvents.push(EV_WRECKED, at, 0, i, by);
  gEvents.push(EV_EXPLODE, at, 1, i, by);
  fx.explode(at, c.s().mass > 4000 ? 1.6f : 1);
  noiseAt(SX_BOOM, at, 1.2f, debris.r.r(.9f, 1.05f));
  blastWave(at, 10, c.s().mass > 4000 ? 1.5f : 1, by);
  Rng &q = debris.r;
  if (c.s().cls == VC_CAR) {
    for (int p = 0; p < VP_N; p++)
      if ((p < VP_WHEEL_FL || p > VP_WHEEL_RR) && (p >= VP_GLASS_F || q.chance(.75f))) {
        vec3 m, h;
        partBox(c.kind, p, m, h);
        tearOff(c, p, c.dir(norm(m - vec3{0, .5f, 0}) * q.r(4, 9)) + vec3{0, q.r(3, 8), 0});
      }
    for (int w = 0; w < 4; w++)
      if (q.chance(.3f)) tearOff(c, VP_WHEEL_FL + w, c.right() * ((w & 1 ? 1 : -1) * q.r(4, 9)) + vec3{0, q.r(3, 7), 0});
    for (int n = 0; n < LN; n++) {
      vec3 o = norm(gHull[c.kind].rest[n] - vec3{0, c.s().cy * .6f, 0});
      c.dv[n] += (o * q.r(3, 11) + q.dir() * 4.f);
      c.d[n] = clampNode(gHull[c.kind], n, c.d[n] + (o * .10f + q.dir() * .09f));
    }
    c.soft = true;
    c.crushT = 0;
  }
  for (auto &o : v)
    if (o.on) {
      vec3 d = o.at({0, o.s().cy, 0}) - at;
      float l = len(d);
      if (o.id != i && l > 11) continue;
      if (o.mode != VM_SIM) {
        o.mode = VM_SIM;
        o.lane = -1;
      }
      o.idle = 0;
      if (o.id == i) {
        o.v += vec3{q.r(-1, 1), 6.5f, q.r(-1, 1)};
        o.w += q.dir() * 2.2f;
        continue;
      }
      float k = 1 - l / 11;
      k *= std::min(1.f, 1700 / o.s().mass);
      vec3 n = norm(d + vec3{0, l * .3f, 0});
      o.v += n * (11 * k);
      o.w += cross(vec3{0, 1, 0}, n) * (2.5f * k) + q.dir() * k;
      float full = 0;
      if (o.s().cls == VC_CAR) {
        vec3 m = qrot(qconj(o.q), flat(d) * (1 / std::max(.1f, len(flat(d))))), lp = o.local(at);
        lp = {clampf(lp.x, -o.s().half.x, o.s().half.x), o.s().cy, clampf(lp.z, -o.s().half.z, o.s().half.z)};
        dent(o, -1, lp, m, .30f * k, full);
        shed(o, 12 * k, n * 3.f);
      }
      if (!o.wrecked) {
        o.blame = by;
        o.health = std::max(0.f, o.health - .75f * k);
        if (o.health <= 0) o.fireT = std::max(o.fireT, q.r(4.6f, 6.6f));
      }
    }
}
