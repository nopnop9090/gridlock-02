// GRIDLOCK '02 - skating: grinding, skitching, landing

#include <algorithm>
#include <cmath>
#include <string>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "world/solids.h"
#include "world/world.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "render/fx.h"
#include "ui/dash.h"
#include "vehicles/car_solid.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "physics/debris.h"
#include "police/police.h"
#include "skate/skater.h"

// ---- grinding ---------------------------------------------------------------
// If this jump is clearly aimed at an edge, bend the flight gently so the board comes down on it with some of it left to grind. Returns the time to contact.
float Skater::seekRail() {
  float sp = len(flat(vel));
  if (sp < 1.6f) return 9;
  vec3 f = flat(vel) / sp, acc;
  float bc = 1.7f, bt = 9;
  for (int i : W.railList(pos, 9)) {
    const Rail &q = W.rails[i];
    for (size_t k = 1; k < q.p.size(); k++) {
      vec3 a = q.p[k - 1], e = q.p[k] - a;
      float L = q.d[k] - q.d[k - 1];
      if (L < .01f) continue;
      vec3 d = e / L, m = pos - a;
      if (dot(m, m) > (L + 9) * (L + 9) || fabsf(dot(f, d)) < .80f * len(flat(d)) || !edgeOk((int)i, a.y)) continue;
      float vd = dot(vel, d), lo = std::min(.2f, L * .5f), hi = std::max(L - .35f, L * .5f);
      for (float t = .07f; t < 1; t += .07f) {
        if (vel.y - GRAV * t - vd * d.y > .3f) continue;
        vec3 P = pos + vel * t + vec3{0, -.5f * GRAV * t * t, 0};
        float u = clampf(dot(P - a, d), lo, hi), left = vd > 0 ? q.total - q.d[k - 1] - u : q.d[k - 1] + u;
        vec3 c = a + d * u, er = c - P;
        if (er.y > .8f || er.y < -1.3f || len(flat(er)) > reach(q, P - c, d, .8f)) continue;
        float w = 2 / (t * t), ah = w * len(flat(er)), ay = w * er.y;
        if (ah > 9 || ay > 4.5f || ay < -13) continue;
        float cost = ah / 9 + fabsf(ay) / 13 + t * .3f + (q.closed ? 0 : .7f * (1 - std::min(1.f, left / std::min(3.f, q.total * .75f))));
        if (cost < bc) {
          bc = cost;
          bt = t;
          acc = er * w;
        }
      }
    }
  }
  if (bt < 9) vel += acc * DT;
  return bt;
}

bool Skater::tryGrind() {
  float bc = 1e9f, bs = 0;
  int bi = -1;
  vec3 bd;
  for (int i : W.railList(pos, 9)) {
    const Rail &q = W.rails[i];
    for (size_t k = 1; k < q.p.size(); k++) {
      vec3 a = q.p[k - 1], e = q.p[k] - a;
      float L = q.d[k] - q.d[k - 1];
      if (L < .01f) continue;
      vec3 d = e / L;
      float t = dot(pos - a, d);
      if (t < -.25f || t > L + .1f || !edgeOk((int)i, a.y)) continue;
      t = clampf(t, 0, L);
      vec3 c = a + d * t;
      float dy = pos.y - c.y, dx = len(flat(pos - c)), al = fabsf(dot(vel, d));
      if (dy < -AIR_STEP || dy > .10f || dx > reach(q, pos - c, d, q.surf == SF_METAL ? .50f : .42f)) continue;
      if (vel.y - dot(vel, d) * d.y > .5f || al < (vert ? 3.2f : 1.3f) || al < (vert ? .62f * len(vel) : .57f * len(flat(vel)))) continue;
      float cost = dx + fabsf(dy) * .5f;
      if (cost < bc) {
        bc = cost;
        bi = (int)i;
        bs = q.d[k - 1] + t;
        bd = d;
      }
    }
  }
  if (bi < 0) return false;
  if (flip) {
    if (flipT < flipDur * .72f) return false;
    endFlip();
  }
  scoreSpin();
  gdir = dot(vel, bd) >= 0 ? 1.f : -1.f;
  float ry = atan2f(bd.z * gdir, bd.x * gdir), a = wrapPi(yaw - ry);
  if (fabsf(a) > PI / 2) {
    fakie();
    a = wrapPi(yaw - ry);
  }
  startGrind(bi, bs, a);
  return true;
}

void Skater::startGrind(int bi, float bs, float a) {
  const Rail &q = W.rails[bi];
  vec3 d, c = q.at(bs, &d);
  beginRec();
  rail = bi;
  gs = bs;
  gv = std::max(2.6f, fabsf(dot(vel, d)));
  gT = tired * .6f;
  bare = 0;
  bal = r.r(-.06f, .06f);
  balV = 0;
  st = SK_GRIND;
  vert = false;
  grab = 0;
  flipBuf = nullptr;
  snapO = pos - c;
  charging = false;
  crouch = 0;
  bool slide = fabsf(a) > .72f;
  static const char *nm[] = {"50-50 Grind", "5-0 Grind", "Nosegrind", "Boardslide", "Lipslide", "Noseslide"};
  static const float pt[] = {100, 150, 150, 160, 220, 180};
  gType = slide ? (wantMod < 0 ? 4 : wantMod > 0 ? 5 : 3) : (wantMod < 0 ? 1 : wantMod > 0 ? 2 : 0);
  gYaw = slide ? sgn(a) * PI / 2 : 0;
  visY += seat(gType);
  const bool again = cb.on && cb.rail == bi;
  trick(nm[gType], pt[gType] * (again ? .5f : 1), !again || !cb.mult);
  cb.rail = bi;
  airTricks++;
  event(2);
  bool mt = q.surf == SF_METAL;
  snd.play(mt ? SX_CLANK : SX_SCRAPE, .7f, 0, r.r(.9f, 1.1f));
  landT = 0;
  landAmt = .4f;
  if (q.name && std::find(spots.begin(), spots.end(), q.name) == spots.end()) {
    spots.push_back(q.name);
    cb.base += 250;
    popup(std::string("New spot: ") + q.name + "  +250", {.45f, 1, .75f, 1}, 22, 2.2f);
  }
}

bool Skater::nextRail(vec3 end, vec3 d) {  // two barriers set end to end are ground as one
  for (int i : W.railList(pos, 9)) {
    const Rail &q = W.rails[i];
    if ((int)i == rail || q.closed) continue;
    for (int e = 0; e < 2; e++) {
      vec3 qd, p = q.at(e ? q.total : 0, &qd);
      if (e) qd = -qd;
      if (dot(qd, d) > .93f && len(p - end) < .5f && fabsf(p.y - end.y) < .12f) {
        snapO += end - p;
        rail = cb.rail = (int)i;
        gdir = e ? -1.f : 1.f;
        gs = e ? q.total : 0;
        snd.play(q.surf == SF_METAL ? SX_CLANK : SX_SCRAPE, .4f);
        return true;
      }
    }
  }
  return false;
}

void Skater::leaveRail(float hop, float side) {
  visY -= seat(gType);
  vec3 d, p = W.rails[rail].at(gs, &d);
  d = d * gdir;
  vel = d * gv + norm(cross(d, vec3{0, 1, 0})) * side;
  vel.y = std::max(vel.y, vel.y * .3f) + hop;
  pos = p + snapO + vec3{0, .02f, 0} + flat(d) * .03f;
  lastRail = rail;
  noGrind = hop > 2 ? .22f : .45f;
  rail = -1;
  n = up = {0, 1, 0};
  event(5);
  float c = crouch;
  toAir(hop > 2);
  crouch = c * .5f;
  align = true;
}

void Skater::popOut(float hop) {
  leaveRail(hop, steer * 1.9f);
  event(0);
  pitchV = 1;
  snd.play(SX_POP, .7f);
}

int Skater::scoreSpin() {
  float deg = fabsf(spin) * 180 / PI;
  int k = (int)((deg + 60) / 180) * 180;
  if (k >= 180) {
    static const float pt[] = {0, 100, 350, 800, 1400, 2200, 3200};
    bool fs = (spin < 0) == (stance > 0);
    trick(fmt("%s %d", fs ? "Frontside" : "Backside", k), pt[std::min(6, k / 180)]);
    airTricks++;
  }
  spin = 0;
  return k;
}

void Skater::land(const Ground &g) {
  vec3 nn = g.n;
  float vn = dot(vel, nn);
  vec3 tv = vel - nn * vn;
  float imp = -vn, before = cb.base;
  const char *why = nullptr;
  if (flip) {
    if (flipT < flipDur * .78f)
      why = "Didn't catch it!";
    else
      endFlip();
  }
  float ts = len(tv), off = 0;
  bool fak = false;
  if (ts > 1.3f) {
    float c = clampf(dot(norm(projPlane(yawDir(yaw), nn)), tv) / ts, -1, 1);
    fak = c < 0;
    off = acosf(fabsf(c));
  }
  if (!why && off > 1.10f) why = "Sideways landing!";
  if (!why && imp > 11.8f) why = "Too much air!";
  setY(g.y);
  if (why) {
    bail(why);
    return;
  }
  grab = 0;
  int sp = scoreSpin();
  if (fak) fakie();
  if (ts > 1.3f) yaw += wrapPi(yawOn(tv, nn) - yaw);
  bool sketchy = off > .60f, named = false;
  auto in = [](vec3 p, vec3 a, vec3 b) { return p.x >= a.x && p.x <= b.x && p.y >= a.y && p.y <= b.y && p.z >= a.z && p.z <= b.z; };
  for (auto &q : GAPS)
    if (in(takeoff, q.a0, q.a1) && in(pos, q.b0, q.b1)) {
      trick(q.name, (float)q.pts);
      airTricks++;
      named = true;
    }
  if (const float drop = takeoff.y - pos.y, far_ = len(flat(pos - takeoff)); !named && !vert && !hops && g.n.y > .9f) {
    if (drop > 1.8f) trick(drop > 3.4f ? "Leap of Faith" : "Big Drop", drop > 3.4f ? 600.f : 250.f), airTricks++;
    if (popped && far_ > 9) trick(far_ > 13 ? "Airmail" : "Long Haul", far_ > 13 ? 500.f : 200.f), airTricks++;
  }  // no name, still worth something
  if (over >= 0 && !hops) {
    trick(std::string("Over a ") + VEH[over].name, over == VK_BUS || over == VK_TRUCK ? 1000.f : over == VK_LIMO || over == VK_VAN ? 500.f : 300.f);
    airTricks++;
  }
  over = -1;
  if (airTricks == 0) {
    float over = vert ? airTop - W.sol[vertQ].yb : 0;
    if (over > .9f)
      trick("Big Air", 120);
    else if (over > .25f)
      trick("Lip Air", 50);
    else if (popped && airT > .3f)
      trick(airT > 1.25f ? "Big Ollie" : "Ollie", airT > 1.25f ? 120.f : 25.f);
  }
  if (cb.on) {
    cb.timer = std::max(.35f, COMBO_T - .18f * bare++);
    if (sketchy) /* hopping from trick to trick gets tighter; a grind or manual resets it */ {
      cb.base *= .8f;
      popup("Sketchy", {1, .7f, .3f, 1}, 20, 1);
    } else if (off < .16f && (sp >= 360 || cb.base - before >= 400)) {
      cb.base += 50;
      popup("Clean landing  +50", {.55f, 1, .7f, 1}, 20, 1);
    }
  }
  n = up = nn;
  st = SK_GROUND;
  vel = norm(projPlane(yawDir(yaw), nn)) * (ts * (sketchy ? .72f : .985f));
  landT = 0;
  landAmt = sat(imp / 7);
  snd.play(SX_LAND, .35f + .5f * landAmt, 0, r.r(.95f, 1.05f));
  shake = std::max(shake, landAmt * .12f);
  event(3);
  if (cb.on) saveRec(false);
  vert = false;
  lastRail = -1;
  noGrind = 0;
  fx.burst(pos + vec3{0, .03f, 0}, vel * .15f, (int)(8 * landAmt) + 2, .7f, {.7f, .66f, .6f}, .12f, .06f, 1, -.1f, .7f);
  if (g.surf == SF_WOOD) snd.play(SX_CURB, .4f, 0, .7f);
}

// ---- skitching: a hand on somebody's bumper ---------------------------------
// The car whose rear is within reach and not much faster or slower than the board.
int Skater::bumper() const {
  int b = -1;
  float bd = 9;
  for (auto &c : cars.v) {
    if (!c.on || c.wrecked || c.driver == DR_NONE || c.driver == DR_PLAYER || c.s().cls != VC_CAR || fabsf(c.p.x - pos.x) > 9 || fabsf(c.p.z - pos.z) > 9 ||
        c.up().y < .85f || c.speed() < -.5f)
      continue;
    vec3 l = c.local(pos), h = c.s().half;
    float gap = -h.x - l.x, off = std::max(0.f, fabsf(l.z) - h.z);
    if (gap < -.4f || gap > 2.6f || off > .8f || fabsf(l.y) > .7f || len(flat(c.v - vel)) > 6.5f || dot(fwd(), c.fwd()) < .3f) continue;
    float d = gap + off * 2;
    if (d < bd) {
      bd = d;
      b = c.id;
    }
  }
  return b;
}

const char *Skater::towName(int kind) {
  switch (kind) {
    case VK_CAB:
      return "Taxi Skitch";
    case VK_BUS:
      return "Bus Skitch";
    case VK_TRUCK:
    case VK_VAN:
      return "Truck Skitch";
    case VK_LIMO:
      return "Limo Skitch";
    case VK_POLICE:
      return "Cop Car Skitch";
    default:
      return "Skitch";
  }
}

void Skater::grabOn(int i) {
  const Vehicle &c = cars.v[i];
  beginRec();
  tow = i;
  towGen = c.gen;
  towT = towV = towA = towD = towBuf = 0;
  towN = 0;
  towU = clampf(c.local(pos).z, -c.s().half.z, c.s().half.z);
  towYaw = c.yaw();
  if (dot(yawDir(yaw), c.fwd()) < 0) fakie();
  pushT = -1;
  bare = 0;
  trick(towName(c.kind), c.kind == VK_POLICE ? 400.f : c.kind == VK_BUS || c.kind == VK_LIMO ? 200.f : 150.f);
  event(2);
  snd.play(SX_CLANK, .5f, 0, .8f);
}

// Coming down on a roof or a bonnet: the board takes off again.
void Skater::hop(Vehicle &c, vec3 cv) {
  vel.y = std::max(vel.y, cv.y + clampf((cv.y - vel.y) * .5f, 2.7f, 3.8f));
  airTop = pos.y;
  if (!vert) vel += projPlane(flat(cv), yawDir(yaw)) * .3f;
  if (++hops <= 3) {
    trick(hops == 1 ? "Car Hop" : hops == 2 ? "Double Hop" : "Triple Hop", 120.f * hops);
    airTricks++;
  }
  event(0);
  snd.play(SX_CLANK, .5f, 0, .55f);
  shake = std::max(shake, .12f);
  if (hops == 1) cars.hurt(c.id, pos, {0, -1, 0}, .02f, DR_PLAYER);
}

void Skater::letGo(const char *why) {
  if (tow < 0) return;
  tow = -1;
  towOff = 0;
  event(5);
  if (cb.on) {
    cb.timer = why ? .5f : COMBO_T;
    saveRec(false);
  }
  snd.play(SX_CATCH, .4f);
  if (why) popup(why, {1, .7f, .3f, 1}, 20, 1.2f);
}

// The car does the work. A and D swing across its tail, every bend throws outwards, and past the corner of the bumper the hand slips.
void Skater::towed(const Input &in) {
  const Vehicle &c = cars.v[tow];
  const vec3 h = c.s().half;
  if (!c.on || c.gen != towGen || c.wrecked || c.up().y < .8f || c.speed() < -.8f) {
    letGo("Lost the bumper");
    return;
  }
  if (in.hit[K_ACT] || in.down[K_DOWN]) {
    letGo();
    return;
  }
  const float lim = h.z + .42f, v = len(flat(c.v)), rate = wrapPi(c.yaw() - towYaw) / DT;
  towYaw = c.yaw();
  towT += DT;
  towV += (steer * 4.8f + towU / lim * 1.5f * sat(v / 8) + sinf(towT * 1.9f + (float)(towGen & 7)) * .9f * sat(v / 10) - clampf(rate * v, -9, 9) * .62f -
           towV * 2.4f) *
          DT;
  towU += towV * DT;
  if (v < 1.5f) towU = clampf(towU, -h.z, h.z);
  bal = clampf(towU / lim, -1.05f, 1.05f);
  if (fabsf(bal) > 1) {
    vel += c.right() * towV;
    letGo("Lost the bumper");
    return;
  }
  vec3 goal = c.at({-h.x - .80f, 0, towU}), er = flat(goal - pos);
  float l = len(er);
  if (l > 3.2f || (towT > 1.2f && l > 1.7f)) {
    letGo("Lost the bumper");
    return;
  }
  towA = damp(towA, l < .7f ? 1.f : .25f, 10, DT);
  vec3 vw = flat(c.v) + er * (std::min(l * 7, 5.5f) / std::max(l, .01f));
  vel = damp(vel, vw, 16, DT);
  if (len(flat(vel)) > 1)
    yaw += wrapPi(atan2f(vel.z, vel.x) - yaw) * (1 - expf(-9 * DT));
  else
    yaw += wrapPi(c.yaw() - yaw) * (1 - expf(-3 * DT));
  float y = bodyTop(c.kind, -h.x * .98f);
  towP = c.at({-h.x + .05f, std::min(y - .17f, .95f), clampf(towU, -h.z + .16f, h.z - .16f)});
  towD += v * DT;
  if (v > 2) {
    if (!cb.on) {
      beginRec();
      trick(towName(c.kind), 100);
      event(2);
    }
    cb.base += (30 + 9 * std::min(v, 16.f)) / (1 + towT * .07f) * DT;
    cb.timer = COMBO_T;
    tired = 0;
  }
  if (towT >= 3 && towT - DT < 3 && (c.driver == DR_COP || c.kind == VK_POLICE)) {
    police.crime(1, 1, pos, true);
    gDash.talk("RADIO", "Unit nine, you have a skateboarder. No, ON you.");
  }
  if (const float nag = 9 + (towGen % 5); towT >= nag && towT - DT < nag && c.driver == DR_CIVIL && c.kind != VK_POLICE) {
    static const char *say[] = {"Hey! HEY! This look like a ski lift to you?!",
                                "There's a kid on my bumper. There's a KID on my BUMPER!",
                                "I'm chargin' you for the ride, pal!",
                                "Get off! That's a lease!",
                                "What am I, a tow truck?!",
                                "My insurance does not cover you!"};
    gDash.talk(c.kind == VK_CAB ? "CABBIE" : c.kind == VK_BUS ? "BUS DRIVER" : "DRIVER", say[towGen % 6]);
    noiseAt(SX_HORN, c.p + vec3{0, 1, 0}, .6f, 1);
  }
  static const struct {
    float d;
    const char *n;
    float p;
  } MILE[] = {{120, "Free Ride", 200}, {300, "Crosstown Express", 500}, {700, "Rush Hour Royalty", 1200}};
  if (towN < 3 && towD > MILE[towN].d) {
    trick(MILE[towN].n, MILE[towN].p);
    towN++;
  }
}
