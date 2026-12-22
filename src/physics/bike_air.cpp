// GRIDLOCK '02 - two wheels: in the air, on pegs, along walls, on its own
#include "physics/bike_air.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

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
#include "vehicles/bike_build.h"
#include "audio/synth.h"
#include "physics/bike.h"
#include "player/stunts.h"

// ---- in the air -------------------------------------------------------------
void BikeSim::flips(float ang, float level) {  // W and S turn the bike over; let go and it settles at the nearest level it can reach
  if (!down(K_UP)) b.wOld = false;
  if (!down(K_DOWN)) b.sOld = false;
  int want = down(K_DOWN) && !b.sOld ? 1 : down(K_UP) && !b.wOld ? -1 : 0;
  if (b.railNear && b.airT < 1.2f && fabsf(b.thV) < 3) want = 0;
  if (want && b.airT > .06f)
    b.thV = damp(b.thV, want * t.flip, 9, dt);
  else {
    float goal = level + TAU * roundf((ang + b.thV * .20f - level) / TAU);
    b.thV = damp(b.thV, clampf((goal - ang) / std::max(.12f, std::min(b.tl, .9f) * .7f), -t.flip, t.flip), 8, dt);
  }
}

void BikeSim::airTricks() {
  if (!me || b.airT < .04f) return;
  auto pace = [&](float left, float full) { return TAU / full * clampf(left / TAU * full / std::max(.05f, b.tl - .04f), 1, 1.4f); };
  if (bmx) {  // spins hurry a little to be done before the wheels touch, and do not start when they cannot be
    if (b.barAsk > 0 && b.barGo - b.ex[BX_BARS] < 3 && b.ex[BX_POSE] < .5f && b.tl > .29f) {
      b.barAsk = 0;
      b.barGo += TAU;
      bikeCue(1);
      bikeSfx(c, SX_WHOOSH, .45f, 1.2f);
    }
    if (b.whipAsk > 0 && b.whipGo - b.ex[BX_WHIP] < 3 && b.ex[BX_POSE] < .5f && b.tl > .40f) {
      b.whipAsk = 0;
      b.whipGo += TAU;
      bikeCue(1);
      bikeSfx(c, SX_WHOOSH, .5f, .85f);
    }
    spinUp(b.ex[BX_BARS], b.barGo, pace(b.barGo - b.ex[BX_BARS], .36f), b.barN, "Barspin", 200);
    spinUp(b.ex[BX_WHIP], b.whipGo, pace(b.whipGo - b.ex[BX_WHIP], .50f), b.whipN, "Tailwhip", 300);
  }
  static const struct {
    int key, pose;
    const char *name;
    float pts;
    bool bmx, moto;
  } T[] = {{K_SHOVE, BZ_TABLE, "Tabletop", 200, true, false},   {K_SHOVE, BZ_TABLE, "Whip", 200, false, true},
           {K_TRE, BZ_SUPERMAN, "Superman", 350, true, true},   {K_HARD, BZ_CANCAN, "Can-Can", 220, true, true},
           {K_IMP, BZ_NOHAND, "No-Hander", 260, true, true},    {K_INDY, BZ_XUP, "X-Up", 200, true, false},
           {K_INDY, BZ_CLIFF, "Cliffhanger", 420, false, true}, {K_METHOD, BZ_NOFOOT, "No-Footer", 200, true, false},
           {K_METHOD, BZ_LAZY, "Lazyboy", 450, false, true},    {K_KICK, BZ_HEEL, "Heel Clicker", 300, false, true},
           {K_HEEL, BZ_NACNAC, "Nac-Nac", 250, false, true}};
  int now = 0;
  bool free = b.barGo - b.ex[BX_BARS] < .1f && b.whipGo - b.ex[BX_WHIP] < .1f && (b.tl > .13f || b.airT + b.tl > 1.1f);
  if (free)
    for (auto &q : T)
      if ((bmx ? q.bmx : q.moto) && down(q.key) && (!b.hold || b.hold == q.pose)) {
        now = q.pose;
        if (b.hold != now) {
          b.hold = now;
          b.holdT = 0;
          b.named = false;
          bikeCue(1);
          bikeSfx(c, SX_WHOOSH, .35f);
        }
        b.pose = now;
        b.holdT += dt;
        if (!b.named && b.holdT > .16f) {
          b.named = true;
          bikeTrick(q.name, q.pts);
        }
        if (b.named) bikeHold(220, dt);
        break;
      }
  if (!now) b.hold = 0;
  b.ex[BX_POSE] = clampf(b.ex[BX_POSE] + (now ? dt / .20f : -dt / .17f), 0, 1);
}

void BikeSim::spinUp(float &a, float goal, float rate, int &n, const char *name, float pts) {
  if (goal - a < .001f) return;
  float a0 = a;
  a = std::min(goal, a + rate * dt);
  if (floorf(a / TAU + .001f) > floorf(a0 / TAU + .001f)) {
    n++;
    static const char *M[] = {"", "Double ", "Triple ", "Quad "};
    bikeTrick(std::string(M[std::min(n - 1, 3)]) + name, pts * n);
    bikeSfx(c, SX_CATCH, .45f);
  }
}

void BikeSim::air() {
  for (float &q : b.comp) q *= expf(-12 * dt);
  if (b.vert) {
    vertAir();
    return;
  }
  b.airT += dt;
  b.noGrind = std::max(0.f, b.noGrind - dt);
  if (me ? fmodf(b.airT, .04f) < dt : fmodf(b.airT, .2f) < dt)
    predict();
  else
    b.tl = std::max(0.f, b.tl - dt);
  vec3 cgL{0, s.cgY, 0}, cg = c.p + qrot(rot(b.ln + b.bank), cgL);
  c.v.y -= BG * dt;
  cg += c.v * dt;
  float st = c.driver >= 0 ? c.in.steer : 0, ty = trackYaw(b, c.v), per = bmx ? PI : TAU, back = bmx ? 1 : 1.7f;
  if (b.railNear && c.v.y < 1.5f && fabsf(b.yawV) < 2 && b.airT < 1.2f) st = 0;  // steering towards a rail picks the grind instead of a spin
  if (st != 0 && b.airT > .05f)
    b.yawV = damp(b.yawV, st * t.spin, bmx ? 7 : 4, dt);
  else {
    float a = b.yaw + b.yawV * .20f, goal = ty + per * roundf((a - ty) / per);
    b.yawV = damp(b.yawV, clampf((goal - b.yaw) / std::max(.12f, std::min(b.tl, 1.f) * .8f), -t.spin * back, t.spin * back), 8, dt);
  }
  b.yaw += b.yawV * dt;
  b.turn += b.yawV * dt;
  flips(b.th, (fabsf(wrapPi(b.yaw - ty)) > PI / 2 ? -b.slope : b.slope) + (b.popped && bmx ? .42f * smooth(.38f, .05f, b.airT) : 0));
  b.th += b.thV * dt;
  float lt = st * (bmx ? .28f : .42f) * sat(b.tl * 2 - .3f);
  b.lnV += (40 * (lt - b.ln) - 9 * b.lnV) * dt;
  b.ln += b.lnV * dt;
  b.bank = damp(b.bank, 0, 5, dt);
  c.p = cg - qrot(rot(b.ln + b.bank), cgL);
  airTricks();
  if (bmx && b.airT > .05f && !b.noGrind && c.v.y < 2 && seekRail()) return;
  vec3 v0 = c.v, ah = c.p + norm(flat(c.v) + F() * .01f) * .45f;
  if (len(flat(c.v)) > 1.5f) {
    Ground up = W.ground(ah.x, ah.z, c.p.y + .48f);
    if (up.y > c.p.y + .02f && up.y > W.ground(c.p.x, c.p.z, c.p.y + .2f).y + .08f) {
      c.p.y += (up.y + .02f - c.p.y) * std::min(1.f, 24 * dt);
      c.v.y = std::max(c.v.y, .9f);
    }
  }  // the wheels just make it over an edge
  if (bump(c.v)) return;
  if (bmx && len(c.v - v0) > .3f && wallRide(v0)) return;
  if (c.p.y < W.ground(c.p.x, c.p.z, c.p.y + 1).y - .25f && b.airT > .1f) {
    Ground gg = W.ground(c.p.x, c.p.z, c.p.y + 1);
    c.p.y = gg.y;
  }
  // touchdown
  vec3 f = F();
  float lift = 0;
  WheelHit best{};
  bool touch = false;
  for (int i = 0; i < 2; i++) {
    float hy = s.wheelR - BIKE_SAG * (i ? g.susR : g.susF);
    vec3 hub = c.p + qrot(rot(b.ln + b.bank), {i ? s.axR : s.axF, hy, 0});
    WheelHit w = wheelProbe(hub, f, s.wheelR);
    if (w.lift > 0 && dot(c.v, w.n) < .5f) {
      if (!touch || w.lift > lift) {
        lift = w.lift;
        best = w;
      }
      touch = true;
    }
  }
  vec3 head = c.p + qrot(rot(b.ln + b.bank), {-.05f, 1.30f, 0});
  bool dome = c.driver >= 0 && head.y < W.ground(head.x, head.z, std::max(head.y, c.p.y) + .3f).y + .10f;
  if (dome) {
    thrown(std::max(4.f, -c.v.y), "On your head!", {0, 1, 0}, Rt() * b.thV * .5f);
    return;
  }
  if (touch && b.airT > .03f) touchdown(best, lift);
}

void BikeSim::touchdown(const WheelHit &w, float lift) {
  vec3 f = F();
  float sl = atan2f(-dot(w.n, f), w.n.y), e = wrapPi(b.th - sl), e2 = fabsf(b.ln), d = wrapPi(b.yaw - trackYaw(b, c.v)), sp = len(flat(c.v)),
        imp = std::max(0.f, -dot(c.v, w.n));
  bool fakie = fabsf(d) > PI / 2;
  float ds = sp < 1.5f ? 0 : fakie ? PI - fabsf(d) : fabsf(d);
  const char *why = nullptr;
  if (c.driver >= 0 && b.airT < .28f && !b.popped) {
    if (fabsf(e) > .9f) b.th = sl + sgn(e) * .9f, b.thV *= .2f;
  } else if (c.driver >= 0) {
    if (e < -.95f)
      why = "Over the bars!";
    else if (e > 1.15f)
      why = "Looped it!";
    else if (e2 > .95f)
      why = "Low side!";
    else if (ds > .95f && sp > 3)
      why = "Sideways!";
    else if (fakie && !bmx && sp > 3)
      why = "Backwards!";
    else if (b.ex[BX_POSE] > .62f && b.hold != BZ_XUP)
      why = "Hands on the bars!";
    else if (trickOpen())
      why = "Didn't catch it!";
    else if (imp > t.drop)
      why = "Too high!";
  }
  if (why) {
    b.vy = c.v.y;
    thrown(std::max(4.f, std::max(imp, sp * .5f)), why, {0, 1.2f, 0}, Rt() * (e < 0 ? -4.f : b.thV * .7f) + f * (sgn(b.ln) * e2 * 3));
    return;
  }
  c.p.y += std::min(lift, .25f) * .5f;
  b.mode = BM_ROLL;
  b.landT = 0;
  int flip = (int)roundf(fabsf(b.th - b.th0) / TAU);
  bool back = b.th > b.th0;
  b.th = wrapPi(b.th);
  b.s = dot(c.v, f);
  b.vl = dot(c.v, Rt());
  b.vy = c.v.y;
  b.comp[0] = b.comp[1] = 0;
  b.off = 0;
  b.thV *= .3f;
  b.lnV = 0;
  b.man = 0;
  if (fakie && sp > 1) {
    b.rev = b.turn >= 0 ? fmodf(TAU - d, TAU) : -fmodf(TAU + d, TAU);
  }
  bool clean = fabsf(e) < .5f && ds < .5f && imp < t.drop * .7f;
  landed(clean, imp, (int)roundf(fabsf(b.turn) / PI), flip, back, false);
  if (me && c.in.lean > .5f) b.manKey = false;
}

void BikeSim::landed(bool clean, float imp, int halves, int flip, bool back, bool vert) {
  bikeSfx(c, SX_LAND, .25f + .5f * sat(imp / 9), bmx ? 1.f : .8f);
  if (imp > 3) fx.burst(c.p, c.v * .15f, (int)std::min(14.f, imp), .8f, {.7f, .66f, .6f}, .14f, .07f, 1, -.1f, .7f);
  if (imp > 6) bikeSfx(c, SX_THUD, .3f);
  if (b.airT > .9f) gEvents.push(EV_AIR, c.p, b.airT, c.id, c.driver);
  b.ex[BX_BARS] = b.ex[BX_WHIP] = b.barGo = b.whipGo = 0;
  b.hold = 0;
  if (!me) return;
  int deg = halves * 180;
  const char *fl = flip ? back ? "Backflip" : "Frontflip" : "";
  bool real = b.popped || b.airT > .45f;
  if (flip && vert)
    bikeTrick(std::string(flip > 1 ? "Double " : "") + (back ? "Flair" : "Front Flair"), 1100 * flip);
  else if (flip && halves >= 2)
    bikeTrick(fmt("%sCork %d", flip > 1 ? "Double " : "", deg), 900 * flip + 250 * halves);
  else if (flip)
    bikeTrick(std::string(flip > 2 ? "Triple " : flip > 1 ? "Double " : "") + fl, (bmx ? 700 : 900) * flip * flip);
  else if (b.barN && halves >= 2)
    bikeTrick("Truckdriver", 500);
  else if (b.whipN && halves >= 2)
    bikeTrick(fmt("%d Whip", deg), 250 * halves);
  else if (halves >= (vert ? 2 : 1) && real)
    bikeTrick(fmt("%d", deg), vert ? 180 * (halves - 1) : 100 * halves * (bmx ? 1.f : 2.5f));
  else if (vert && b.airT > .7f)
    bikeTrick("Air", 120);
  if (b.airT > 1.15f && !vert) bikeTrick(fmt("%.1f s Air", b.airT), b.airT * 160);
  if (vert || real || b.airT > .5f)
    bikeLand(clean);
  else
    bikeDown();
}

// ---- pegs on metal and stone ------------------------------------------------
bool BikeSim::findRail(vec3 at, float rad, float lo, float hi, RailAt &o) const {  // the nearest edge under the pegs
  float best = 1e9f;
  vec3 f = norm(flat(c.v));
  for (int i : W.railList(at, 2.f)) {
    const Rail &q = W.rails[i];
    if (i == b.lastRail && b.noGrind > 0) continue;
    for (size_t j = 1; j < q.p.size(); j++) {
      vec3 a = q.p[j - 1], e = q.p[j] - a;
      float Le = len(e);
      if (Le < .05f) continue;
      vec3 d = e / Le;
      float x = clampf(dot(at - a, d), 0, Le);
      vec3 p = a + d * x;
      float dy = at.y + s.wheelR - p.y, dx = len(flat(at - p));
      if (dy < lo || dy > hi || dx > rad || len(flat(d)) < .5f) continue;
      if (fabsf(dot(norm(flat(d)), f)) < .35f) continue;
      if (dx + fabsf(dy) < best) {
        best = dx + fabsf(dy);
        o = {i, q.d[j - 1] + x, p, d};
      }
    }
  }
  return best < 1e8f;
}

bool BikeSim::seekRail() {
  RailAt q;
  if (findRail(c.p, .46f, -.26f, .10f, q) && c.v.y < .6f) {
    grindOn(q);
    return true;
  }
  if (c.v.y < 1 && findRail(c.p, .95f, -.05f, 1.1f, q)) {
    vec3 off = flat(q.p - c.p);
    off = projPlane(off, norm(flat(q.d)));
    c.v += off * (9.f * dt);
    c.v.y -= 11 * dt;
  }
  return false;  // a little help lining up
}

void BikeSim::grindOn(const RailAt &q) {
  float along = dot(c.v, q.d);
  vec3 dd = q.d * sgn(along), rr{-dd.z, 0, dd.x};
  float a = wrapPi(b.yaw - atan2f(dd.z, dd.x));
  if (fabsf(a) > PI / 2) a = wrapPi(a + PI);
  const Rail &rl = W.rails[q.i];
  float off = dot(c.p - q.p, rr);
  b.gSide = rl.side ? (rl.side * sgn(along) > 0 ? -1.f : 1.f) : off >= 0 ? 1.f : -1.f;  // which side the bike hangs on
  b.mode = BM_GRIND;
  b.rail = q.i;
  b.gs = q.s;
  b.gv = std::max(2.8f, fabsf(along));
  b.gT = 0;
  b.bal = 0;
  b.balV = 0;
  b.snap = c.p;
  ease();
  int st = (int)c.in.steer;
  bool fw = down(K_UP) && !b.wOld, bk = down(K_DOWN);
  b.gType = fabsf(a) > .8f ? 5 : bk ? 1 : fw ? 2 : st && st * b.gSide < 0 ? 3 : st ? 4 : 0;
  static const char *N[] = {"Double Peg", "Icepick", "Toothpick", "Feeble", "Smith", "Sprocket Slide"};
  static const float P[] = {120, 220, 260, 200, 220, 240};
  if (me) {
    bikeCue(2);
    landedTurns();
    const bool again = bikeAgain(q.i);
    bikeTrick(N[b.gType], P[b.gType] * (again ? .5f : 1), !again);
  }
  bikeSfx(c, SX_CLANK, .6f, .9f);
  fx.sparks(q.p, c.v, 8);
  b.ex[BX_BARS] = b.ex[BX_WHIP] = b.barGo = b.whipGo = 0;
  b.hold = 0;
}

void BikeSim::landedTurns() {
  int h = (int)roundf(fabsf(b.turn) / PI);
  if (h >= 1 && b.airT > .2f) bikeTrick(fmt("%d In", h * 180), 90 * h);
  b.turn = 0;
}

void BikeSim::grind() {
  const Rail &q = W.rails[b.rail];
  vec3 d, p;
  if (q.p.size() > 1) p = q.at(b.gs, &d);
  if (q.p.size() < 2 || len(p - c.p) > 4) {
    offRail(0, {0, 0, 0}, false);
    return;
  }  // its street was unloaded, or something knocked the thing over
  float dir = 1;
  if (dot(d, yawDir(b.railYaw)) < 0 && b.gT > 0) dir = -1;
  if (b.gT <= 0) dir = sgn(dot(c.v, d));
  d = d * dir;
  b.railYaw = atan2f(d.z, d.x);
  b.gT += dt;
  b.gv += (-BG * d.y * .8f - .55f) * dt;
  b.gs += dir * b.gv * dt;
  vec3 rr = norm(cross(flat(d), vec3{0, 1, 0}));
  float hard = .8f + b.gT * .30f, drift = sinf(b.gT * 2.7f + c.gen + b.rail) * .5f + sinf(b.gT * 4.3f) * .3f;
  b.balV = damp(b.balV, (b.bal * 1.6f + drift * .5f) * hard, 6, dt);
  b.bal += (b.balV + (b.gT > .15f ? c.in.steer * 2.3f : 0)) * dt;
  if (me) bikeHold(140, dt);
  b.scrape += dt;
  bool metal = q.surf == SF_METAL;
  if (metal && bikeNear(c))
    for (int n = fx.rate(9, 46, dt); n > 0; n--) fx.sparks(p + rr * (b.gSide * .04f), d * (-b.gv * .3f), 1);
  static const float Y[] = {0, .06f, -.05f, -.22f, .20f, 1.35f}, T[] = {0, .52f, -.46f, .10f, -.10f, 0}, H[] = {-.225f, -.225f, -.225f, -.18f, -.18f, .02f};
  int g_ = b.gType;
  float out = b.gType == 5 ? 0 : .115f;
  b.yaw = atan2f(d.z, d.x) + Y[g_] * b.gSide;
  b.th = damp(b.th, asinf(clampf(d.y, -1, 1)) + T[g_], 12, dt);
  b.ln = b.bal * .38f + (g_ == 5 ? 0 : -b.gSide * .06f);
  b.bank = 0;
  b.lnV = b.thV = b.yawV = 0;
  b.s = b.gv;
  b.vl = 0;
  float px = g_ == 1 || g_ == 3 ? s.axR : g_ == 2 || g_ == 4 ? s.axF : 0;
  vec3 want = p + rr * (b.gSide * out);
  pose();
  vec3 peg = qrot(rot(b.ln), {px, s.wheelR + H[g_] + .225f, 0});
  want = want - peg + vec3{0, .02f, 0};
  if (g_ != 0 && g_ != 5) want += d * (px * cosf(b.th));
  float e = sat(b.gT / .10f);
  c.p = lerp(b.snap + d * (b.gv * b.gT), want, e);
  c.v = d * b.gv;
  c.contact[0] = c.contact[2] = false;
  if (c.in.jump)
    b.crouch = std::min(1.f, b.crouch + dt / .30f);
  else if (b.crouch > 0) {
    float ch = b.crouch;
    b.crouch = 0;
    offRail(2.6f + 2.4f * ch, rr * (c.in.steer * 1.6f + b.gSide * .5f), true);
    return;
  }
  if (fabsf(b.bal) > 1) {
    offRail(1.0f, rr * (sgn(b.bal) * 1.6f), false);
    if (b.gv > 7) {
      fall(b.gv * .6f, "Lost the grind!");
    }
    return;
  }
  if ((!q.closed && (b.gs <= 0 || b.gs >= q.total)) || b.gv < .9f) {
    offRail(1.3f, rr * (b.gSide * .4f), false);
    return;
  }
  vec3 v0 = c.v, n;
  bool jam;
  float hit = walls(n, jam);
  if (hit > 3 && dot(n, d) < -.5f) {
    if (hit > t.wall) {
      thrown(hit, "Slammed!", {0, 2, 0}, rr * -4.f);
      return;
    }
    c.v = v0 * .2f;
    offRail(1, rr * b.gSide, false);
  }
}

void BikeSim::offRail(float up, vec3 side, bool pop) {
  if (me) bikeCue(5);
  b.lastRail = b.rail;
  b.noGrind = pop ? .25f : .5f;
  b.rail = -1;
  c.v = c.v + side + vec3{0, up, 0};
  b.th = clampf(b.th, -.4f, .5f);
  b.s = dot(c.v, F());
  toAir(pop);
  ease();
  if (pop) bikeSfx(c, SX_POP, .5f, .85f);
}

// ---- riding along a wall ----------------------------------------------------
bool BikeSim::wallRide(vec3 v0) {
  vec3 n = norm(c.v - v0);
  n = flat(n);
  if (len(n) < .7f || !down(K_OLLIE) || b.vert || b.airT < .08f) return false;
  n = norm(n);
  vec3 al = projPlane(v0, n);
  al = flat(al);
  float sp = len(al);
  if (sp < 3.2f || c.p.y < W.ground(c.p.x, c.p.z, c.p.y).y + .35f) return false;
  vec3 p = c.p + vec3{0, .6f, 0};
  if (W.ray(p, -n, 1.6f, true) > 1.5f) return false;
  b.mode = BM_WALL;
  b.wn = n;
  b.wallT = 0;
  b.yaw = atan2f(al.z, al.x);
  c.v = norm(al) * sp + vec3{0, std::max(v0.y, 1.4f), 0};
  ease();
  bikeCue(2);
  bikeTrick("Wall Ride", 300);
  bikeSfx(c, SX_CURB, .6f);
  return true;
}

void BikeSim::wall() {
  b.wallT += dt;
  c.v.y -= BG * .42f * dt;
  vec3 n = b.wn, p = c.p + n * .4f + vec3{0, .25f, 0};
  float d = W.ray(p, -n, 1.4f, true);
  c.p += c.v * dt;
  bikeHold(260, dt);
  quat q = qbasis(norm(c.v + vec3{0, .4f, 0}), norm(n + vec3{0, .35f, 0}));
  b.blend = std::min(1.f, b.blend + dt * 7);
  c.q = qlerp(b.q0, q, smooth(0, 1, b.blend));
  Ground gr = W.ground(c.p.x, c.p.z, c.p.y + .1f);
  if (d < 1.3f) c.p += -n * (std::min(d - .42f, .06f));
  bool go = !down(K_OLLIE);
  if (go || d > 1.3f || b.wallT > 1.1f || c.p.y < gr.y + .1f) {
    vec3 out = n * (go ? 3.0f : 1.6f) + vec3{0, go ? 3.2f : .6f, 0};
    c.v += out;
    b.yaw = atan2f(c.v.z, c.v.x);
    b.th = 0;
    b.ln = 0;
    b.thV = b.lnV = 0;
    b.noGrind = 0;
    toAir(go);
    ease();
    if (go) bikeSfx(c, SX_POP, .5f, .85f);
  }
}

// ---- on its own: a rigid body on a dozen contact points ---------------------
void BikeSim::tumble() {
  if (b.sleep > .6f) {
    c.v = c.w = {0, 0, 0};
    return;
  }
  const vec3 I{.10f, .42f, .40f};
  const float R = s.wheelR;
  const vec3 P[] = {{s.axF, 0, 0},
                    {s.axF + R, R, 0},
                    {s.axF, 2 * R, 0},
                    {s.axR, 0, 0},
                    {s.axR - R, R, 0},
                    {s.axR, 2 * R, 0},
                    {g.grip.x, g.grip.y, g.grip.z + .05f},
                    {g.grip.x, g.grip.y, -g.grip.z - .05f},
                    {-.15f, bmx ? .28f : g.foot.y, bmx ? .20f : s.half.z * .75f},
                    {-.15f, bmx ? .28f : g.foot.y, bmx ? -.20f : -s.half.z * .75f},
                    {s.seat.x - .2f, s.seat.y, 0},
                    {.1f, s.seat.y + .05f, 0},
                    {0, .12f, 0}};
  c.v.y -= BG * dt;
  c.v *= expf(-.05f * dt);
  c.w *= expf(-.35f * dt);
  float cy = s.cgY * .9f;
  vec3 cg = c.at({0, cy, 0}) + c.v * dt;
  float wl = len(c.w);
  if (wl > 14) c.w *= 14 / wl;
  c.q = qnorm(qmul(qaxis(norm(c.w + vec3{0, 1e-6f, 0}), len(c.w) * dt), c.q));
  int touch = 0;
  float worst = 0;
  auto invI = [&](vec3 x) {
    vec3 l = qrot(qconj(c.q), x);
    return qrot(c.q, vec3{l.x / I.x, l.y / I.y, l.z / I.z});
  };
  for (int it = 0; it < 2; it++)
    for (const vec3 &q : P) {
      vec3 r = qrot(c.q, q - vec3{0, cy, 0}), p = cg + r;
      Ground gr = W.ground(p.x, p.z, std::max(p.y, cg.y) + .25f);
      float pen = gr.y - p.y;
      if (pen <= 0) continue;
      touch++;
      cg.y += pen * (it ? .3f : .5f);
      vec3 n = gr.n, vr = c.v + cross(c.w, r);
      float vn = dot(vr, n);
      if (vn < 0) {
        worst = std::max(worst, -vn);
        float rn = 1 + dot(cross(invI(cross(r, n)), r), n), j = -vn * (vn < -2 ? 1.22f : 1.f) / rn;
        vec3 J = n * j, vt = vr - n * vn;
        float tl = len(vt);
        if (tl > .01f) {
          vec3 td = vt / tl;
          float rt = 1 + dot(cross(invI(cross(r, td)), r), td);
          J -= td * std::min(tl / rt, j * .55f + BG * dt * .16f);
        }
        c.v += J;
        c.w += invI(cross(r, J));
      }
    }
  for (float x : {0.f, s.axF, s.axR}) {
    vec3 p = cg + qrot(c.q, {x, x != 0 ? R - cy : 0, 0}) - vec3{0, .3f, 0}, p0 = p, n;
    if (!W.collide(p, x != 0 ? R * .9f : .34f, .25f, .7f, n)) continue;
    cg.x += p.x - p0.x;
    cg.z += p.z - p0.z;
    float vn = dot(c.v, n);
    if (vn < 0) {
      c.v -= n * (vn * 1.3f);
      c.w = c.w * .8f + cross(vec3{0, 1, 0}, n) * (vn * -.4f);
      worst = std::max(worst, -vn);
    }
  }
  vec3 ba = cg - qrot(c.q, {0, cy, 0});
  float top = std::max(W.ground(cg.x, cg.z, cg.y + .8f).y, W.ground(ba.x, ba.z, ba.y + .8f).y);
  bool stuck = top > cg.y - .05f;
  if (stuck) {
    cg.y += std::min(top - cg.y + .05f, 4 * dt);
    c.v.y = std::max(c.v.y, 0.f);
  }  // never left inside something
  c.p = cg - qrot(c.q, {0, cy, 0});
  b.scrape += dt;
  float sp = len(c.v);
  if (worst > 2.2f && b.scrape > .12f) {
    b.scrape = 0;
    bikeSfx(c, worst > 5 ? SX_CRASH : SX_CLANK, sat(worst / 10) * .6f + .1f, bmx ? 1.4f : 1);
  }
  if (touch && sp > 3 && !bmx && bikeNear(c))
    for (int i = fx.rate(10, sp * 5, dt); i > 0; i--) fx.sparks(cg - vec3{0, .3f, 0}, c.v, 1);
  b.still = sp < .5f ? b.still + dt : 0;
  if (touch && sp < 1.5f && b.still < 3 && c.dir({0, 1, 0}).y < -.45f) {
    c.w += c.dir({1, 0, 0}) * ((c.dir({0, 0, 1}).y < 0 ? -1.f : 1.f) * (bmx ? 60 : 26) * dt);
    b.sleep = 0;
    return;
  }  // bars and saddle are no place to come to rest, unless it is wedged there
  if (b.still > 3 || (touch && !stuck && sp < .5f && len(c.w) < .8f)) {
    b.sleep += dt;
    c.v *= .92f;
    c.w *= .90f;
  } else
    b.sleep = 0;
  if (c.p.y < W.ground(c.p.x, c.p.z, cg.y + .3f).y - 1.2f) {
    c.p.y = W.ground(c.p.x, c.p.z, 200).y + .3f;
    c.v = c.w = {0, 0, 0};
  }
}

// ---- everything the drawing needs that is not physics -----------------------
void BikeSim::dress() {
  float asp = fabsf(b.s), still = c.driver >= 0 && asp < .9f && b.mode == BM_ROLL ? 1.f : 0;
  bool air_ = b.mode == BM_AIR;
  auto &e = b.ex;
  e[BX_KICK] = damp(e[BX_KICK], b.mode == BM_TUMBLE ? 0 : c.driver < 0 ? 1.f : still * -1.f, 9, dt);
  e[BX_CROUCH] = damp(e[BX_CROUCH], air_ ? .12f + .5f * sat(1 - b.tl * 3) : std::max(b.crouch, sat((b.comp[1] / g.susR - .45f) * 1.3f) * .6f), 14, dt);
  e[BX_BACK] = damp(e[BX_BACK], b.man > 0 ? 1.f : b.man < 0 ? -.8f : c.in.brk > .5f && asp > 3 ? .25f : 0, 8, dt);
  bool pedal = bmx && b.mode == BM_ROLL && c.in.thr > 0 && c.driver >= 0 && !b.man && b.crouch <= 0;
  e[BX_RISE] = damp(e[BX_RISE],
                    bmx                                      ? (pedal && asp > 8.5f           ? .85f
                                                                : b.mode != BM_ROLL || !pedal ? (asp > 1.2f || b.mode != BM_ROLL ? 1.f : 0)
                                                                : asp < 4                     ? 1.f
                                                                                              : .45f)
                    : air_                                   ? .8f
                    : b.mode == BM_ROLL && fabsf(b.vy) > .7f ? .5f
                                                             : 0,
                    7, dt);
  e[BX_TUCK] = damp(e[BX_TUCK], bmx || b.man ? 0 : sat((asp - 16) / 18) * (c.in.brk > 0 ? 0 : 1.f), 3, dt);
  if (bmx) {
    float level = PI * roundf(b.crank / PI);
    if (pedal)
      b.crank += std::max(3.5f, asp / s.wheelR / 2.5f) * dt;
    else
      b.crank = damp(b.crank, level, 9, dt);
    e[BX_CRANK] = b.crank;
  }
  if (b.pose == BZ_TABLE)
    e[BX_TABLE] = smooth(0, 1, e[BX_POSE]) * (b.yawV < -.5f || c.in.steer < 0 ? -1.f : 1.f);
  else
    e[BX_TABLE] = damp(e[BX_TABLE], 0, 12, dt);
  if (b.pose == BZ_XUP) e[BX_BARS] = smooth(0, 1, e[BX_POSE]) * 2.5f;
  if (!air_) {
    e[BX_POSE] = std::max(0.f, e[BX_POSE] - dt / .15f);
    if (b.pose == BZ_XUP && e[BX_POSE] <= 0) e[BX_BARS] = 0;
  }
  if (e[BX_POSE] <= 0) b.pose = b.barGo - e[BX_BARS] > .1f ? BZ_BARSPIN : b.whipGo - e[BX_WHIP] > .1f ? BZ_WHIP : 0;
  float vis = c.driver < 0 ? .28f
              : asp > .8f  ? atanf(b.yawV * L() / std::max(asp, 1.2f) * sgn(b.s)) - b.lnV * .05f * sat(asp / 6) - b.slip * .5f
                           : c.in.steer * .45f;
  if (air_ || b.mode == BM_GRIND) vis = c.in.steer * .15f;
  c.steer = damp(c.steer, clampf(vis, -t.steer, t.steer), 14, dt);
  c.lean = b.ln + b.bank;
  b.cam = lerpAng(b.cam,
                  len(flat(c.v)) > 2 && b.mode != BM_TUMBLE ? atan2f(c.v.z, c.v.x) + (b.mode == BM_ROLL && b.s < 0 && !b.rev ? PI : 0)
                  : b.mode == BM_ROLL                       ? b.yaw
                                                            : b.cam,
                  1 - expf(-(b.vert ? 1.f : 7.f) * dt));
  bool burn = b.burn > 0;
  c.spin[0] += b.s / s.wheelR * dt;
  c.spin[2] += (burn ? 45.f : b.slid ? 0 : b.s / s.wheelR + (air_ && !bmx ? c.in.thr * 20 : 0)) * dt;
  c.spin[1] = c.spin[0];
  c.spin[3] = c.spin[2];
  c.susp[0] = c.susp[1] = sat(b.comp[0] / g.susF);
  c.susp[2] = c.susp[3] = sat(b.comp[1] / g.susR);
  c.slip[2] = burn ? 1 : fabsf(b.slip);
  c.thr = std::max(0.f, c.in.thr);
  if (!bmx) {
    static const float GR[] = {.24f, .40f, .56f, .72f, .87f, 1.02f};
    int n = k == 2 ? 1 : k == 1 ? 5 : 6;
    float f = k == 2 ? sat(asp / s.vmax) : asp / s.vmax;
    int gear = 0;
    while (gear + 1 < n && f > GR[gear + 6 - n] * .92f) gear++;
    if (gear + 1 != c.gear) {
      if (gear + 1 > c.gear && me) bikeSfx(c, SX_SHIFT, .16f, 1.2f);
      c.gear = gear + 1;
    }
    float hi = k == 0   ? 11500.f
               : k == 1 ? 5600.f
                        : 8200.f,
          lo = k == 1 ? 850.f : 1300.f,
          want = burn   ? hi * .85f
                 : air_ ? lo + (hi - lo) * (.35f + .6f * c.thr)
                        : lo + (hi - lo) * std::min(1.f, k == 2 ? .35f * c.thr + f * .6f : f / GR[gear + 6 - n]);
    c.rpm = damp(c.rpm, c.engine ? want : 0, 9, dt);
  }
  c.lights = (c.in.brk > .1f || (c.in.hand && !bmx) ? VL_BRAKE : 0) | ((gEnv.lamps() || (c.engine && !bmx)) && c.driver >= 0 && !bmx ? VL_HEAD : 0) |
             (c.in.horn ? VL_HORN : 0);
}

void BikeSim::run() {
  if (b.gen != c.gen) {
    b = Bike();
    b.gen = c.gen;
    b.yaw = b.cam = c.yaw();
    b.s = dot(c.v, F());
    b.lastV = c.v;
    b.lastP = c.p;
    b.lastQ = c.q;
    b.comp[0] = BIKE_SAG * g.susF;
    b.comp[1] = BIKE_SAG * g.susR;
    b.crank = PI;
  }
  if (len(c.p - b.lastP) > 2 || fabsf(c.q.x * b.lastQ.x + c.q.y * b.lastQ.y + c.q.z * b.lastQ.z + c.q.w * b.lastQ.w) < .9995f) {
    b.yaw = c.yaw();
    if (b.mode != BM_TUMBLE) {
      b.mode = BM_ROLL;
      b.th = 0;
      b.ln = 0;
      b.thV = b.lnV = 0;
      b.man = 0;
      b.vert = false;
      b.rail = -1;
      b.off = 0;
    }
  }  // somebody moved it
  vec3 dv = c.v - b.lastV;
  if (len(dv) > .01f || len(c.w - b.lastW) > 2) {
    if (b.mode == BM_TUMBLE)
      b.sleep = 0;
    else {
      b.s += dot(dv, F());
      b.vl += dot(dv, Rt());
      b.vy += dv.y;
      if (bikeThrows(c, dv) || len(c.w - b.lastW) > 4) thrown(len(dv), "Knocked off!", {0, 1, 0}, len(c.w) > .5f ? c.w : F() * (sgn(dot(dv, Rt())) * 4));
    }
  }  // somebody hit it
  if (b.mode == BM_TUMBLE && c.driver >= 0) {
    b.fling = {0, 0, 0};
    b.over = -1;
    if (b.sleep > .1f || len(c.v) < 2) {
      b.yaw = c.yaw();
      b.mode = BM_ROLL;
      b.th = b.ln = b.thV = b.lnV = b.bank = b.s = b.vl = b.vy = 0;
      const float lie = W.ground(c.p.x, c.p.z, c.p.y + 1).y;
      c.p.y = clampf(c.p.y, lie, lie + .18f);
      c.v = c.w = {0, 0, 0};
      b.comp[0] = BIKE_SAG * g.susF;
      b.comp[1] = BIKE_SAG * g.susR;
      ease();
    }
  }  // picked up again
  if (c.driver < 0 && b.mode != BM_TUMBLE) {
    b.rest += dt;
    if (b.rest > .30f && (len(c.v) > 2.2f || b.mode != BM_ROLL)) {
      c.w = F() * 1.5f;
      b.mode = BM_TUMBLE;
      b.sleep = 0;
    }
  } else
    b.rest = 0;
  bool asleep = c.driver < 0 && b.mode == BM_ROLL && fabsf(b.s) < .05f && fabsf(b.vy) < .05f && b.off <= 0 && b.restill > .6f;
  if (c.driver < 0 && b.mode == BM_ROLL && fabsf(b.s) < .05f)
    b.restill += dt;
  else
    b.restill = 0;
  b.barAsk = hit(K_KICK) ? .22f : b.barAsk - dt;
  b.whipAsk = hit(K_HEEL) ? .22f : b.whipAsk - dt;  // a tap just before take-off still counts
  if (!asleep) switch (b.mode) {
      case BM_ROLL:
        roll();
        break;
      case BM_QUARTER:
        quarter();
        break;
      case BM_AIR:
        air();
        break;
      case BM_GRIND:
        grind();
        break;
      case BM_WALL:
        wall();
        break;
      default:
        tumble();
    }
  if (b.mode != BM_TUMBLE) {
    if (!(b.mode == BM_AIR && b.vert) && b.mode != BM_WALL) pose();
    c.w = {0, -b.yawV, 0};
  }
  dress();
  water();
  if (!(fabsf(c.p.x) < 1e5f && fabsf(c.p.y) < 1e5f && fabsf(c.p.z) < 1e5f && fabsf(c.q.w) <= 1.01f && fabsf(b.s) < 1e4f)) {
    const vec3 at = b.lastP;
    b = Bike();
    b.gen = c.gen;
    c.p = at;
    c.v = c.w = {0, 0, 0};
    c.q = quat();
  }
  b.lastP = c.p;
  b.lastV = c.v;
  b.lastW = c.w;
  b.lastQ = c.q;
}

void BikeSim::water() {
  float wy = waterY(c.p.x, c.p.z);
  if (c.p.y > wy - .15f) return;
  if (c.driver >= 0) {
    fx.splash({c.p.x, wy, c.p.z}, 3);
    bikeSfx(c, SX_SPLASH, .8f);
    gEvents.push(EV_SPLASH, c.p, len(c.v), c.id, c.driver);
    thrown(len(c.v), "Splash!", {0, 0, 0}, {.5f, 0, .5f});
  }
  c.engine = false;
  c.v *= expf(-2.5f * dt);
  c.w *= expf(-2 * dt);
  if (c.p.y < wy - 6) c.v = {0, 0, 0};
}

int bikeFlags(const Vehicle &c) {  // Snap::flags for whoever rides it
  const Bike &b = gBikes[c.id];
  if (b.gen != c.gen) return SNF_GROUND;
  int f = b.mode == BM_ROLL || b.mode == BM_QUARTER ? SNF_GROUND : 0;
  if (b.mode == BM_GRIND) f |= SNF_GRIND | (b.rail >= 0 && W.rails[b.rail].surf == SF_METAL ? SNF_METAL : 0);
  if (b.mode == BM_WALL) f |= SNF_GRIND;
  if (b.man) f |= SNF_MANUAL;
  if (b.mode == BM_TUMBLE) f |= SNF_BAIL;
  if (c.in.brk > .1f) f |= SNF_BRAKE;
  return f;
}

void bikeWrite(const Vehicle &c, VehS &o) {
  Bike &b = gBikes[c.id];
  if (c.mode == VM_SIM && b.gen == c.gen) {
    for (int i = 0; i < BX_N; i++) o.ex[i] = b.ex[i];
    o.pose = (int16_t)b.pose;
    return;
  }
  const VehSpec &s = c.s();
  o.susp[0] = o.susp[1] = o.susp[2] = o.susp[3] = BIKE_SAG;
  if (c.mode == VM_PARKED) {
    o.ex[BX_KICK] = 1;
    o.steer = .30f;
    return;
  }
  float yaw = c.yaw(), sp = len(c.v);
  if (b.gen != c.gen) {
    b = Bike();
    b.gen = c.gen;
    b.railYaw = yaw;
  }
  float om = clampf(wrapPi(yaw - b.railYaw) * 120, -3, 3);
  b.railYaw = yaw;
  b.railLean = damp(b.railLean, atanf(sp * om / BG) * .9f, 5, 1 / 120.f);
  b.yaw = yaw;
  b.s = sp;
  b.lastP = c.p;
  b.lastQ = c.q;
  b.lastV = c.v;
  o.lean = b.railLean;  // on rails: the lean follows from how fast the lane turns
  o.q = qmul(c.q, qaxis({1, 0, 0}, b.railLean));
  o.steer = atanf(om * (s.axF - s.axR) / std::max(sp, 2.f));
  if (s.cls == VC_BICYCLE) {
    o.ex[BX_CRANK] = c.spin[2] / 2.5f;
    o.ex[BX_RISE] = sp > 6 ? .4f : 0;
  } else
    o.ex[BX_TUCK] = sat((sp - 18) / 18);
  o.ex[BX_KICK] = -sat(1.2f - sp);
}

// The whole snapshot entry of a bike, for whoever needs its rider before the garage writes its own.
VehS bikeSnap(const Vehicle &c) {
  VehS o;
  o.p = c.p;
  o.q = c.q;
  o.col = c.col;
  o.steer = c.steer;
  o.spinF = c.spin[0];
  o.spinR = c.spin[2];
  for (int k = 0; k < 4; k++) o.susp[k] = c.susp[k];
  o.lean = c.lean;
  o.rpm = c.rpm;
  o.kind = (int16_t)c.kind;
  o.gen = c.gen;
  o.broken = c.broken;
  o.lights = c.lights;
  o.driver = (int8_t)c.driver;
  bikeWrite(c, o);
  return o;
}
