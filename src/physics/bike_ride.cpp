// GRIDLOCK '02 - two wheels: on the road and in quarter pipes

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "world/solids.h"
#include "world/world.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "render/fx.h"
#include "vehicles/bike_build.h"
#include "audio/synth.h"
#include "physics/bike.h"
#include "player/stunts.h"

// ---- both wheels (or one) on the road ---------------------------------------
void BikeSim::roll() {
  const float ax[2] = {s.axF, s.axR}, tr[2] = {g.susF, g.susR}, R = s.wheelR, k2 = -s.axF * s.axR * (bmx ? 1.15f : 1.f), h = s.cgY;
  float ct = cosf(b.th), st = sinf(b.th), sumN = 0, tq = 0, push = 0;
  vec3 f = F(), r = Rt();
  WheelHit w[2];
  bool on[2];
  float mu = 0;
  for (int i = 0; i < 2; i++) {
    float hy = R - BIKE_SAG * tr[i], X = ax[i] * ct - hy * st;
    vec3 hub = c.p + f * X;
    hub.y = c.p.y + ax[i] * st + hy * ct;
    w[i] = wheelProbe(hub, f, R);
    float comp = std::max(0.f, w[i].lift), share = (i ? s.axF : -s.axR) / L(), sag = BIKE_SAG * tr[i], cv = clampf((comp - b.comp[i]) / dt, -5, 5);
    on[i] = comp > 0;
    float N = on[i] ? std::max(0.f, share * (BG / sag * comp + (cv < 0 ? 2.0f : 1.0f) * sqrtf(BG / sag) * cv) +
                                        std::max(0.f, comp - tr[i]) * (cv < 0 ? 300 : 1500) * share)
                    : 0;
    b.comp[i] = comp;
    // the rider shifts his weight, so a bump alone never tips the bike over
    float arm = X + h * st;
    if (!b.man && c.driver >= 0) arm = i ? std::min(arm, -.10f) : std::max(arm, .10f);
    float rn = 1 + arm * arm / k2;
    if (comp > tr[i] + .03f) {
      float e = comp - tr[i] - .03f;
      c.p.y += e / rn;
      b.th += e * arm / k2 / rn;
      float vn = b.vy + b.thV * arm;
      if (vn < 0) {
        float dv = -vn / rn;
        b.vy += dv;
        b.thV += dv * arm / k2;
      }
      b.comp[i] = tr[i] + .03f;
    }
    sumN += N;
    tq += N * arm / k2;
    float nf = dot(w[i].n, f) * w[i].n.y, lo = std::min(N, BG * share * 1.2f);
    push += (lo + (N - lo) * .4f) * nf;
    mu = std::max(mu, bikeGrip(w[i].surf));
    c.contact[i ? 2 : 0] = on[i];
  }
  bool gr = on[0] || on[1];
  if (!gr) mu = 0;
  b.vy = std::min(b.vy + (sumN - BG) * dt, .5f * fabsf(b.s) + 1.2f);
  if ((b.landT += dt) < .22f && w[0].n.y > .97f && w[1].n.y > .97f && gr) b.vy = std::min(b.vy, .7f);  // the rider soaks up a landing
  // engine, brakes and drag
  const VehCtl &in = c.in;
  float sp = b.s, asp = fabsf(sp), a = 0, dec = 0;
  bool drive = on[1] && c.driver >= 0;
  if (drive && in.thr > 0) {
    a = std::min(s.power * 1000 / s.mass / std::max(asp, bmx ? 3.f : 5.f), t.accel) * in.thr * std::min(1.f, mu * 1.1f);
    if (sp > s.vmax) a = 0;
    if (b.man > 0) a *= .45f;
  } else if (drive && in.thr < 0 && sp > -1.6f)
    a = sp > .3f ? 0 : -2.5f;
  bool burn = !bmx && c.driver >= 0 && in.thr > .5f && (in.brk > .3f || in.hand) && asp < 2.2f && on[1];
  if (burn) {
    a = 0;
    sp = damp(sp, .4f, 6, dt);
  }
  dec += (bmx ? .18f : in.thr > 0 ? .1f : .9f) + (s.power * 1000 / s.mass / (s.vmax * s.vmax * s.vmax)) * asp * asp;
  if (!burn)
    dec += (in.thr < 0 && sp > .3f ? .5f * s.brake * BG : 0) +
           in.brk * s.brake * BG * mu *
               (b.man < 0   ? .55f
                : b.man > 0 ? .30f
                            : .92f) +
           (in.hand ? .42f * BG * mu : 0);
  if (c.driver < 0) dec += 2.5f;
  if (!gr) dec = 0;
  sp += (a + push) * dt;
  float cut = std::min(fabsf(sp), dec * dt);
  if (!(burn && fabsf(sp) < .5f)) sp -= sgn(sp) * cut;
  if (gr) b.slope = 0;
  bool still = fabsf(sp) < .30f && in.thr == 0 && fabsf(push) < 5;
  if (still) sp = 0, b.vl *= .8f;
  // lean first, then the turn follows
  float dir = sgn(sp), lock = tanf(t.steer), gl = BG * t.turn, lim = std::min(t.lean * std::min(1.f, .45f + .55f * mu), atanf(sp * sp * lock / (L() * gl)));
  float want = in.steer * lim * dir;
  if (in.hand && asp > 4) want *= .8f;
  if (c.driver < 0) want = 0;
  if (b.man) want *= .55f;
  want -= b.slip * .25f;
  b.lnV += (t.leanK * t.leanK * (want - b.ln) - 1.7f * t.leanK * b.lnV) * dt;
  b.ln += b.lnV * dt;
  float om = gl * tanf(b.ln) / std::max(asp, .6f) * dir, cap = asp * lock / L() * 1.1f;
  om = clampf(om, -cap, cap) * (1 + .22f * in.brk * sat(asp / 8 - .3f));
  if (!on[0] && !b.man) om *= .3f;
  if (!gr) om = b.yawV;
  // tyres: enough grip for any lean, unless the rear is locked or spinning; a slide settles at an angle that can be held
  bool lock2 = gr && asp > 3 && in.hand && !b.man;
  b.slid = lock2;
  if (lock2) {
    float k3 = in.steer * b.slip < 0 ? 1 - sat((fabsf(b.slip) - .45f) / .45f) : 1.f;
    om = om * k3 + (in.steer * 1.5f * sat(asp / 9) + b.ln * .4f) * k3;
  }
  if (burn) {
    om += in.steer * 2.3f;
    b.burn += dt;
  } else
    b.burn = 0;
  if (b.rev != 0) {
    float d = sgn(b.rev) * std::min(fabsf(b.rev), 8.5f * dt);
    b.rev -= d;
    om = d / dt;
  }
  b.yaw += om * dt;
  b.yawV = om;
  f = F();
  r = Rt();
  {
    float ca = cosf(om * dt), sa = sinf(om * dt), s2 = sp * ca + b.vl * sa, l2 = b.vl * ca - sp * sa;
    sp = s2;
    b.vl = l2;
  }
  b.slip = asp > 1.5f ? atan2f(b.vl, std::max(fabsf(sp), .1f)) : 0;
  if (gr) {
    float grip = b.rev != 0 ? .06f : lock2 ? .62f : fabsf(b.slip) > .25f ? .95f : 3.2f;
    float d = std::min(fabsf(b.vl), grip * s.grip * mu * BG * dt);
    b.vl -= sgn(b.vl) * d;
    if (!lock2 && b.rev == 0 && fabsf(b.slip) > .06f) {
      float al = b.slip * 3.4f * dt;
      b.yaw += al;
    }
  }
  if (gr && b.rev == 0 && c.driver >= 0 && fabsf(b.slip) > (bmx ? 1.0f : .72f) && len(vec2{sp, b.vl}) > (bmx ? 5.f : 9.f)) {
    c.v = f * sp + r * b.vl + vec3{0, b.vy, 0};
    float sl = b.slip;
    if (!lock2 && fabsf(sl) < 1.15f && !bmx && fabsf(sl) > .86f && len(c.v) > 14) {
      thrown(len(c.v), "High side!", {0, 3.4f, 0}, f * (sgn(sl) * -6.5f) + vec3{0, -sgn(sl) * 2, 0});
      return;
    }
    if (fabsf(sl) > 1.1f) {
      thrown(len(c.v) * .7f, "Low side!", {0, .3f, 0}, f * (sgn(sl) * 4.f));
      return;
    }
  }
  // wheelies and stoppies are a balancing act, like manuals on the board
  balance(sp, on);
  if (b.mode != BM_ROLL) return;
  if (!b.man) {
    float ac = (a - (gr && !still ? dec : 0) * dir);
    b.thV += (tq + ac * h / k2 * (bmx ? .10f : .16f)) * dt;
    if (on[1] && !on[0] && b.th > b.slope + .10f) b.thV -= (bmx ? 13.f : 8.f) * dt;
    if (on[0] && !on[1] && b.th < -.10f) b.thV += (bmx ? 13.f : 8.f) * dt;
  }
  if (!b.man && b.th > .8f) {
    b.thV -= (b.th - .8f) * 90 * dt;
    b.thV *= expf(-9 * dt);
  }
  b.thV *= expf(-(gr ? 1.6f : .1f) * dt);
  // the body moves about its centre of mass
  float cy = c.p.y + h * cosf(b.th) + b.vy * dt, st0 = sinf(b.th);
  b.th += clampf(b.thV, -12, 12) * dt;
  c.p.y = cy - h * cosf(b.th);
  c.p += f * (h * (sinf(b.th) - st0));
  b.th = clampf(b.th, -1.5f, 1.6f);
  b.s = sp;
  c.v = f * sp + r * b.vl + vec3{0, b.vy, 0};
  c.p += flat(c.v) * dt;
  b.bank = damp(b.bank, clampf(-dot((w[0].n + w[1].n) * .5f, r), -.6f, .6f) * -.55f * (gr ? 1.f : 0.f), 8, dt);
  if (bump(c.v)) return;
  b.s = dot(c.v, F());
  b.vl = dot(c.v, Rt());
  if (c.driver >= 0 && fabsf(b.th) > 1.45f) {
    fall(5, b.th > 0 ? "Looped it!" : "Over the bars!");
    return;
  }
  if (gr) {
    b.off = 0;
    Ground deep = W.ground(c.p.x, c.p.z, c.p.y + .5f);
    if (deep.y > c.p.y + .20f && !b.man) c.p.y = deep.y - .02f;
  } else if ((b.off += dt) > (b.vy > 1 ? .02f : .05f)) {
    toAir(false);
    return;
  }
  rollExtras(burn, lock2, w[1].surf, on);
  if (b.mode == BM_ROLL) quarterEntry(w);
}

void BikeSim::balance(float &sp, const bool *on) {
  bool key = c.in.lean > .5f && c.driver >= 0;
  if (!key) b.manKey = false;
  float asp = fabsf(sp);
  if (key && !b.manKey && !b.man && on[1] && sp > (bmx ? 1.5f : 2.5f) && b.rev == 0) {
    b.manKey = true;
    b.man = c.in.brk > .5f ? -1 : 1;
    b.mT = b.dist = 0;
    b.mBal = 0;
    b.mBalV = 0;
    b.wOld = down(K_UP);
    b.sOld = down(K_DOWN);
    if (me) {
      bikeCue(2);
      bikeTrick(bmx ? (b.man > 0 ? "Manual" : "Nose Manual") : b.man > 0 ? "Wheelie" : "Stoppie", bmx ? 80 : 100);
    }
  }
  if (!b.man) return;
  b.mT += dt;
  b.dist += asp * dt;
  b.wOld = b.wOld && down(K_UP);
  b.sOld = b.sOld && down(K_DOWN);
  float in_ = me ? (down(K_UP) && !b.wOld ? 1.f : 0) - (down(K_DOWN) && !b.sOld ? 1.f : 0) : -b.mBal * 2;
  if (bmx && me) in_ = -in_;
  if (b.man < 0)
    in_ = down(K_UP)                ? -1.f
          : down(K_DOWN) && !b.sOld ? 1.f
                                    : 0;  // gas lifts a motorcycle's front wheel and the brake drops it; on the BMX the rider leans back and forward
  float hard = .9f + b.mT * .16f, drift = sinf(b.mT * 2.1f + c.gen) * .5f + sinf(b.mT * 3.7f + 1) * .35f;
  b.mBalV = damp(b.mBalV, (b.mBal * 1.5f + drift * .55f) * hard, 6, dt);
  b.mBal += (b.mBalV + in_ * 2.2f) * dt;
  if (b.mT < .35f) b.mBal *= .97f;
  float target = b.man > 0 ? t.balance + b.mBal * .36f : -(bmx ? .48f : .56f) - b.mBal * .34f;
  b.thV += (62 * (target - b.th) - 14.5f * b.thV) * dt;
  if (b.man < 0 && !bmx) sp -= std::min(sp, 2.6f * dt);
  if (me) bikeHold(bmx ? 110 : 60 + asp * 7, dt);
  bool lost = b.mBal < -1, over = b.mBal > 1;
  if (over) {
    b.thV = b.man > 0 ? 3.5f : -3.5f;
    c.v = F() * sp + vec3{0, 1, 0};
    b.s = sp;
    thrown(3 + asp * .5f, b.man > 0 ? "Looped it!" : "Over the bars!", F() * (b.man > 0 ? -.5f : 1.f), Rt() * b.thV * 1.2f);
    return;
  }
  if (!key || lost || asp < (b.man < 0 ? .8f : bmx ? .8f : 1.8f) || (b.man > 0 ? !on[1] : !on[0])) {
    if (b.man > 0 && !on[1] && b.mT < .3f) return;
    if (me && !bmx && b.dist > 12) bikeTrick(fmt("%s %d ft", b.man > 0 ? "Wheelie" : "Stoppie", (int)(b.dist * 3.28f)), b.dist * 4);
    if (me && lost) bikeNote("Lost it");
    b.man = 0;
  }
}

void BikeSim::rollExtras(bool burn, bool lock2, int surf, const bool *on) {
  float asp = fabsf(b.s);
  if (bmx) {
    bool h = c.in.jump && c.driver >= 0;
    if (h)
      b.crouch = std::min(1.f, b.crouch + dt / .32f);
    else if (b.crouch > 0) {
      if (on[0] || on[1]) {
        hop(b.crouch);
        return;
      }
      b.crouch = 0;
    }
  }
  b.skidT += dt;
  vec3 rear = c.p + F() * s.axR + vec3{0, .06f, 0};
  bool skid = (lock2 && asp > 3) || (fabsf(b.slip) > .22f && asp > 3) || (c.in.brk > .9f && asp > 9 && !b.man);
  if (skid && b.skidT > .34f) {
    b.skidT = 0;
    bikeSfx(c, SX_SKID, bmx ? .12f : .30f, bmx ? 1.5f : 1.1f);
  }
  if (!bmx && bikeNear(c) && (burn || (skid && surf != SF_GRASS)))
    for (int n = fx.rate(6, burn ? 55 : 34, dt); n > 0; n--)
      fx.smoke(rear, F() * (burn ? -1.6f : b.s * .2f) + vec3{0, .7f, 0}, burn ? 1.1f : .7f, .12f, burn ? 1.8f : 1.1f);
  if (surf == SF_GRASS || surf == SF_DIRT) {
    if (asp > 4 && bikeNear(c))
      for (int n = fx.rate(7, asp * 1.2f, dt); n > 0; n--) fx.burst(rear, F() * -1.f + vec3{0, 1.2f, 0}, 1, .8f, {.30f, .22f, .14f}, .7f, .035f, 2, 9, .7f);
  }
  if (burn) {
    if (b.skidT > .3f) {
      b.skidT = 0;
      bikeSfx(c, SX_SKID, .28f, 1.25f);
    }
    if (me && b.burn > .5f) {
      if (b.burn - dt <= .5f) {
        bikeCue(2);
        bikeTrick("Burnout", 100);
      }
      bikeHold(90, dt);
    }
  }
  if (lock2 && fabsf(b.slip) > .18f) {
    b.slideD += len(vec2{b.s, b.vl}) * dt;
    if (me && b.slideD > 6) {
      if (!b.named) {
        b.named = true;
        bikeCue(2);
        bikeTrick("Powerslide", 80);
      }
      bikeHold(70, dt);
    }
  } else {
    if (me && b.named && b.slideD > 14) bikeTrick(fmt("Powerslide %d ft", (int)(b.slideD * 3.28f)), b.slideD * 5);
    b.slideD = 0;
    b.named = false;
  }
  if (!bmx && asp > 7 && fabsf(b.ln) > t.lean * .93f && bikeNear(c)) {
    for (int n = fx.rate(8, 40, dt); n > 0; n--) fx.sparks(c.at({-.25f, .1f, sgn(b.ln) * .3f}), c.v, 1);
    if ((b.scrape += dt) > .25f) {
      b.scrape = 0;
      bikeSfx(c, SX_SCRAPE, .10f, 1.3f);
    }
  }  // pegs touch down
}

// ---- quarter pipes: the wheels follow the curve -----------------------------
void BikeSim::quarterEntry(const WheelHit *w) {
  int qi = -1;
  for (int i = 0; i < 2; i++)
    if (w[i].id >= 0 && W.sol[w[i].id].t == SOL_QUARTER) qi = w[i].id;
  if (qi < 0) {
    b.vq = -1;
    return;
  }
  const Solid &q = W.sol[qi];
  float u, v;
  q.local(c.p.x, c.p.z, u, v);
  if (fabsf(v) > q.hz || u > q.hx || u < -q.hx - s.axF - .15f) return;
  if (c.p.y > q.yb - .15f) return;
  b.mode = BM_QUARTER;
  b.vq = qi;
  b.man = 0;
  b.vp = c.p;
  b.vp.y = quarterTop(q, c.p);
  b.s = b.s / std::max(.4f, cosf(b.th));
  b.vl = 0;
  b.rev = 0;
  ease();
  b.blend = .45f;
}

float BikeSim::quarterTop(const Solid &q, vec3 p) {
  float u, v;
  q.local(p.x, p.z, u, v);
  return u < -q.hx ? q.ya : q.top(u);
}

// Walks along the surface from p; past the coping it carries on straight. d is updated to the final direction.
vec3 BikeSim::along(const Solid &q, vec3 p, vec3 &d, float dist) const {
  const int N = 6;
  float h = dist / N;
  for (int i = 0; i < N; i++) {
    float u, v, sl = 0;
    q.local(p.x, p.z, u, v);
    if (u > q.hx) {
      p += d * h;
      continue;
    }
    if (u > -q.hx) q.top(u, &sl);
    vec3 n = norm(vec3{-sl * q.cs, 1, -sl * q.sn});
    vec3 e = projPlane(d, n);
    if (len(e) > .01f) d = norm(e);
    p += d * h;
    q.local(p.x, p.z, u, v);
    if (u <= q.hx) p.y = u < -q.hx ? q.ya : q.top(u);
  }
  return p;
}

void BikeSim::quarter() {
  const Solid &q = W.sol[b.vq];
  float u, v, sl = 0;
  q.local(b.vp.x, b.vp.z, u, v);
  if (u > -q.hx) q.top(std::min(u, q.hx), &sl);
  vec3 o{q.cs, 0, q.sn}, n = norm(vec3{-sl * q.cs, 1, -sl * q.sn}), d = F();
  const VehCtl &in = c.in;
  d = norm(d + vec3{0, -dot(d, n) / std::max(n.y, .05f), 0});
  float asp = fabsf(b.s), steer = in.steer * lerp(1.f, .75f, sat(asp / 9));
  b.ln = damp(b.ln, steer * .45f * sat(asp / 3), 7, dt);
  float om = steer * std::min(3.4f, asp * tanf(t.steer) / L());
  vec3 rt = cross(d, n);
  om += dot(vec3{0, -1, 0}, rt) * 2.1f * sat(asp / 2) * sgn(b.s);
  d = norm(d + rt * (om * dt));
  b.yaw = atan2f(d.z, d.x);
  b.yawV = om;  // gravity swings the nose downhill
  float a = -BG * d.y + (in.thr > 0 && b.s < s.vmax ? std::min(s.power * 1000 / s.mass / std::max(asp, 3.f), t.accel) * in.thr * .9f : 0);
  b.s += a * dt;
  b.s -= sgn(b.s) * std::min(fabsf(b.s), (.15f + in.brk * s.brake * BG * .8f) * dt);
  vec3 e = d * sgn(b.s);
  vec3 p1 = along(q, b.vp, e, fabsf(b.s) * dt);
  vec3 vel = (p1 - b.vp) / dt;
  b.vp = p1;
  q.local(b.vp.x, b.vp.z, u, v);
  c.v = vel;
  if (fabsf(v) > q.hz) {
    c.p = b.vp;
    b.vy = vel.y;
    b.s = dot(vel, F());
    toAir(false);
    return;
  }
  if (u < -q.hx - s.axF - .2f) {
    b.mode = BM_ROLL;
    c.p = b.vp;
    b.th = 0;
    b.thV = 0;
    b.vy = 0;
    b.comp[0] = BIKE_SAG * g.susF;
    b.comp[1] = BIKE_SAG * g.susR;
    b.vq = -1;
    if (b.s < -.5f) b.rev = PI * (in.steer < 0 ? -1.f : 1.f);
    return;
  }
  if (bmx) {
    if (in.jump)
      b.crouch = std::min(1.f, b.crouch + dt / .32f);
    else if (b.crouch > 0 && dot(vel, o) > .5f && u > -q.hx * .2f) {
      float rise = 2 * BG * std::max(0.f, q.yb - b.vp.y), e2 = len(vel) * len(vel) - rise;
      if (e2 > 0) {
        float s2 = sqrtf(e2) + 1.9f * b.crouch;
        b.s = sqrtf(s2 * s2 + rise) * sgn(b.s);
      }
      b.crouch = 0;
      bikeSfx(c, SX_POP, .4f, .8f);
    } else if (!in.jump)
      b.crouch = 0;
  }
  if (u >= q.hx - .015f || b.vp.y > q.yb - .01f) {
    lip(q, vel, o);
    return;
  }
  vec3 df = d, dr = -d;
  vec3 pf = along(q, b.vp, df, s.axF), pr = along(q, b.vp, dr, -s.axR), ch = norm(pf - pr);
  c.p = pr + ch * -s.axR;
  b.th = asinf(clampf(ch.y, -1, 1));
  b.yaw = len(flat(ch)) > .05f ? atan2f(ch.z, ch.x) : b.yaw;
  float side = dot(norm(projPlane(n, ch)), Rt());
  b.bank = damp(b.bank, asinf(clampf(side, -1, 1)) * .9f, 10, dt);
  for (int i = 0; i < 2; i++) b.comp[i] = damp(b.comp[i], (i ? g.susR : g.susF) * std::min(.95f, BIKE_SAG + asp * asp / q.R * .012f), 14, dt);
  c.contact[0] = c.contact[2] = true;
  if (bump(c.v)) return;
}

void BikeSim::lip(const Solid &q, vec3 vel, vec3 o) {
  c.p = b.vp;
  c.v = vel;
  if (vel.y < 1.7f || down(K_DOWN)) {
    c.v = o * std::max(1.5f, dot(vel, o)) + vec3{0, std::max(vel.y * .9f, 2.4f), 0};
    b.th = std::min(b.th, 1.0f);
    toAir(true);
    ease();
    return;
  }
  float al = dot(vel, vec3{-q.sn, 0, q.cs});
  float side = c.in.steer != 0 ? sgn(c.in.steer) : fabsf(al) > .5f ? sgn(al) : 1.f;
  toAir(false);
  b.vert = true;
  b.airT = 0;
  b.vu = q.hx - .30f;
  b.psi = 0;
  b.psiV = side * .5f;
  b.chi = 0;
  b.slope = side;
  ease();
  if (me) bikeCue(0);
  bikeSfx(c, SX_CLANK, .3f);
}

void BikeSim::vertAir() {
  const Solid &q = W.sol[b.vq];
  vec3 o{q.cs, 0, q.sn}, sd{-q.sn, 0, q.cs};
  float u, v;
  b.airT += dt;
  c.v.y -= BG * dt;
  q.local(b.vp.x, b.vp.z, u, v);
  if (fabsf(v) > q.hz + .3f) {
    b.vert = false;
    b.yaw = trackYaw(b, c.v);
    b.th = -.3f;
    ease();
    return;
  }
  float dy = b.vp.y - q.top(b.vu), kk = c.v.y * c.v.y + 2 * BG * dy;
  b.tl = kk > 0 ? (c.v.y + sqrtf(kk)) / BG : 0;
  float now = dot(c.v, o);
  c.v += o * (damp(now, clampf((b.vu - u) / std::max(b.tl, .10f), -2.2f, 2.2f), 14, dt) - now);
  b.vp += c.v * dt;
  float st = c.in.steer;
  if (st != 0)
    b.psiV = damp(b.psiV, st * 7.6f, 6, dt);
  else {
    float a = b.psi + b.psiV * .22f, goal = PI * (2 * roundf((a - PI * b.slope) / TAU) + b.slope);
    b.psiV = damp(b.psiV, clampf((goal - b.psi) / std::max(.10f, b.tl * .85f), -8, 8), 9, dt);
  }
  b.psi += b.psiV * dt;
  flips(b.chi, 0);
  b.chi += b.thV * dt;
  b.turn = b.psi;
  vec3 U = norm(o * -1.f + vec3{0, .18f, 0}), E = norm(projPlane({0, 1, 0}, U)), S = norm(projPlane(sd, U)), f = E * cosf(b.psi) + S * sinf(b.psi);
  quat qv = qbasis(f, U);
  vec3 cg = b.vp + qrot(qv, {0, s.cgY, 0});
  qv = qmul(qv, qaxis({0, 0, 1}, b.chi));
  b.blend = std::min(1.f, b.blend + dt * 4);
  c.q = b.blend < 1 ? qlerp(b.q0, qv, smooth(0, 1, b.blend)) : qv;
  c.p = cg - qrot(c.q, {0, s.cgY, 0});
  airTricks();
  if (b.vp.y <= quarterTop(q, b.vp) + .01f && c.v.y < 0) {
    float imp = -c.v.y, e1 = fabsf(wrapPi(b.psi - PI)), e0 = fabsf(wrapPi(b.psi)), e2 = fabsf(wrapPi(b.chi));
    b.vert = false;
    b.vp.y = quarterTop(q, b.vp);
    if (std::min(e1, e0) > .95f || e2 > .95f || b.ex[BX_POSE] > .6f || trickOpen()) {
      b.yaw = atan2f(-o.z, -o.x);
      b.th = -1;
      thrown(imp, e2 > .95f ? "Under-rotated!" : "Hung up!", {0, 1, 0}, Rt() * (b.thV * .6f));
      return;
    }
    float clean = std::min(e1, e0) + e2;
    vec3 dn = o * -1.f;
    bool fakie = e0 < e1;
    b.yaw = atan2f(dn.z, dn.x) + (fakie ? PI : 0) + wrapPi(b.psi - (fakie ? 0 : PI)) * .6f;
    b.s = std::max(2.f, len(c.v)) * (clean > .5f ? .8f : .97f) * (fakie ? -1.f : 1.f);
    b.mode = BM_QUARTER;
    ease();
    b.blend = .3f;
    float n = roundf(fabsf(b.psi) / PI);
    landed(clean < .5f, imp * .4f, (int)n, (int)roundf(fabsf(b.chi) / TAU), b.chi > 0, true);
    b.th = -.9f;
    b.thV = 0;
    b.ln = 0;
  }
}
