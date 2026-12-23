// GRIDLOCK '02 - skating: one tick on the ground, in the air, on a rail
#include "skate/skater_step.h"

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/view.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "map/jersey.h"
#include "world/solids.h"
#include "world/world.h"
#include "people/skeleton.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"
#include "render/fx.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "physics/impulses.h"
#include "skate/skater.h"

// ---- per-state updates ------------------------------------------------------
void Skater::ground_(const Input &in) {
  Ground g = W.ground(pos.x, pos.z, pos.y + STEP_UP);
  n = g.n;
  vec3 F = fwd();
  vel += projPlane(vec3{0, -GRAV, 0}, n) * DT;
  float s = dot(vel, F);
  if (s < -.25f) {
    fakie();
    F = -F;
    s = -s;
  }
  if (n.y < .985f && s < 2.2f) {
    vec3 dn = norm(flat(n));
    float d = wrapPi(atan2f(dn.z, dn.x) - yaw);
    if (fabsf(d) > PI / 2) d = wrapPi(d + PI);
    yaw += d * sat((1 - n.y) * 6) * 3.f * DT * (1 - std::max(0.f, s) / 2.2f);
  }
  towOff += DT;
  towBuf = in.hit[K_ACT] && tow < 0 ? .5f : towBuf - DT;
  towCan = tow < 0 && towOff > .5f ? bumper() : -1;
  if (towCan >= 0 && (towBuf > 0 || (in.down[K_ACT] && towOff > 1)))
    grabOn(towCan);
  else if (tow >= 0)
    towed(in);
  const bool held = tow >= 0;
  if (held) {
    F = fwd();
    s = len(vel);
  }
  bool brake = in.down[K_DOWN] && !manual;
  float rate = lerp(3.0f, 1.65f, sat(s / 9)) * (manual ? .6f : brake ? 1.35f : 1.f);
  if (!held) yaw += steer * rate * DT;
  F = fwd();
  bool wantPush = in.down[K_UP] && !charging && !manual && !held;
  if (wantPush && s < PUSH_MAX && n.y > .8f) {
    if (pushT < 0 || pushT > .78f) pushT = pushT < 0 ? .10f : 0;
    float w = pushT > .18f && pushT < .48f ? 1.f : 0;
    if (pushT >= .18f && pushT - DT < .18f) snd.play(SX_PUSH, .35f, 0, r.r(.9f, 1.1f));
    s += (1.6f + 13.f * w) * (1 - s / PUSH_MAX) * DT;
  }
  if (pushT >= 0) {
    pushT += DT;
    if (pushT > .78f && !wantPush) pushT = -1;
  }
  float drag = .16f + .0055f * s * s + (manual ? .25f : 0) + (wet > .5f ? .6f : 0);
  if (brake) {
    drag += 8.5f;
    brakeT = .1f;
    pushT = -1;
  }
  brakeT -= DT;
  if (!held) {
    s = fabsf(s) > drag * DT ? s - sgn(s) * drag * DT : 0;
    vel = F * s;
  }
  // charge and pop
  if (in.down[K_OLLIE]) {
    charging = true;
    crouch = std::min(1.f, crouch + DT / .38f);
    pushT = -1;
  }
  flipBufT -= DT;
  const FlipDef *fl = flipBufT > 0 ? flipBuf : nullptr;
  flipBuf = nullptr;
  for (auto &f : FLIPS)
    if (in.hit[f.k]) fl = &f;
  if (fl) {
    pop(std::max(crouch, .62f));
    startFlip(*fl);
    return;
  }
  if (charging && !in.down[K_OLLIE]) {
    pop(crouch);
    return;
  }
  if (popBufT > 0) {
    pop(.4f);
    return;
  }
  // manual
  if (!in.down[K_MANUAL]) manDead = false;
  if (in.down[K_MANUAL] && !manDead && !held && s > 1.2f) {
    if (!manual) {
      manual = true;
      mBalV = 0;
      mT = tired * .6f;
      bare = 0;
      mBal = r.r(-.06f, .06f);
      manW = in.down[K_UP];
      manS = in.down[K_DOWN];
      if (manNew) {
        beginRec();
        trick("Manual", 80);
        event(2);
        manNew = false;
      }
    }
  } else if (manual) {
    manual = false;
    if (cb.on) {
      cb.timer = COMBO_T;
      saveRec(false);
    }
  }
  if (manual) {
    manW = manW && in.down[K_UP];
    manS = manS && in.down[K_DOWN];
    mT += DT;
    tired += DT;
    float in_ = (in.down[K_UP] && !manW ? 1.f : 0) - (in.down[K_DOWN] && !manS ? 1.f : 0);
    mBalV = damp(mBalV, wobble(mBal, mT, 3.1f), 6, DT);
    mBal += (mBalV + in_ * 2.1f) * DT;
    if (cb.on) {
      cb.base += 110 * stale() * DT;
      cb.timer = COMBO_T;
    }
    if (fabsf(mBal) > 1) {
      manual = false;
      manDead = true;
      vel *= .7f;
      popup("Lost the manual", {1, .7f, .3f, 1}, 20, 1);
      if (cb.on) {
        cb.timer = .4f;
        saveRec(false);
      }
    }
  }
  // move: roll over curbs, bump up single low steps, slide along or bounce off walls (pushing against one turns the board around), slam when too fast
  vec3 p = pos + vel * DT, dir = norm(flat(vel)), a = p + dir * .27f, wn;
  float step = STEP_UP;
  Ground hi = W.ground(a.x, a.z, pos.y + BUMP_UP);
  if (s > 1.4f && n.y > .985f && hi.y > pos.y + STEP_UP) {
    vec3 b = p + dir * .62f;
    if (W.ground(b.x, b.z, pos.y + .6f).y < hi.y + .05f) step = BUMP_UP;
  }
  vec3 away;
  for (int i = 0; i < 2 && walls(p, .22f, step, 1.5f, wn, deckOf(g.id)); i++) {
    away += wn;
    float vn = dot(vel, wn);
    if (vn < -SLAM) {
      pos = p;
      bail("Slammed!");
      return;
    }
    if (vn < 0) {
      vel -= wn * (vn * 1.22f);
      if (vn < -.8f) snd.play(SX_CURB, .4f);
      vec3 t = flat(vel);
      float d = wrapPi(atan2f(t.z, t.x) - yaw);
      if (len(t) > .4f && fabsf(d) < 1.4f)
        yaw += d * .25f;
      else if (wantPush && vn < -.4f)
        yaw += d < 0 ? -.2f : .2f;
    }
  }
  press = damp(press, away, 8, DT);
  if (wantPush && s < 1.8f && len(flat(vel)) < .4f && len(away) > .3f && len(press) > .02f) {  // out of a corner, or off along a single wall
    float d = wrapPi(atan2f(press.z, press.x) - yaw);
    if (dot(norm(press), norm(away)) > .95f) d -= sgn(d) * std::min(fabsf(d), .95f);
    yaw += clampf(d * 3, -3.2f, 3.2f) * DT;
  }
  Ground g2 = W.ground(p.x, p.z, pos.y + step);
  float yb = pos.y + vel.y * DT - .5f * GRAV * DT * DT, drop = pos.y - g2.y;
  bool flatish = n.y > .985f && g2.n.y > .985f, lip = deckOf(g.id) >= 0 && g2.id != g.id && vel.y > 2.0f;
  if (lip || (g2.y < yb - .045f && !(flatish && drop < .19f))) {
    vec3 nn = n;
    pos = lip ? vec3{pos.x, std::max(pos.y, yb), pos.z} : vec3{p.x, std::max(yb, g2.y), p.z};
    beginRec();
    toAir(false);
    if (launchVert(nn, g.id)) {
      event(0);
      snd.play(SX_CLANK, .3f);
    } else if (vel.y > 1)
      snd.play(SX_CURB, .4f, 0, .8f);
    return;
  }
  float pop_ = pos.y + vel.y * DT - g2.y;
  if (fabsf(pop_) > .03f) {
    visY += pop_;
    snd.play(SX_CURB, .25f + .3f * sat(s / 6));
    if (pop_ < 0) vel *= pop_ < -STEP_UP ? .84f : .95f;
  }
  pos = {p.x, g2.y, p.z};
  if (dot(g2.n, n) < .9999f) {
    float sp = dot(vel, fwd());
    vec3 h = flat(vel);
    if (deckOf(g.id) >= 0 && g2.id != g.id && n.y < .8f && g2.n.y > .985f && sp > .3f) {
      float l = len(h);
      yaw = l > .05f ? atan2f(h.z, h.x) : yaw;
      sp = std::max(l, std::min(sp, 1.6f));
    }  // tipping over the lip keeps the real direction of travel
    n = g2.n;
    vel = held ? projPlane(vel, n) : fwd() * sp;
  }
  up = norm(damp(up, n, 22, DT));
  safeT += DT;
  if (safeT > .25f && n.y > .99f && s > .5f && g2.surf != SF_WOOD) {
    safeT = 0;
    trail.push_back({pos, yaw});
    if (trail.size() > 16) trail.erase(trail.begin());
  }
}

void Skater::air_(const Input &in) {
  airT += DT;
  vel.y -= GRAV * DT;
  airTop = std::max(airTop, pos.y);
  noGrind = std::max(0.f, noGrind - DT);
  if (vert) vertPath(in.down[K_DOWN]);
  wantMod = in.down[K_UP] ? 1 : in.down[K_DOWN] ? -1 : 0;
  float rt = vert ? 9 : seekRail();
  // spin with A / D; let go and the board lines itself up for the landing
  spinV = damp(spinV, steer * SPIN_RATE, 11, DT);
  yaw += spinV * DT;
  spin += spinV * DT;
  bool idle_ = fabsf(steer) < .3f;
  if (!idle_)
    align = false;
  else if ((align || tl < .45f) && len(vel) > .8f) {
    float d = wrapPi(aimYaw - yaw);
    if (fabsf(d) > PI * (align ? .55f : .5f)) d = wrapPi(d + PI);
    d *= 1 - expf(-6.5f * DT);
    yaw += d;
    if (!align) spin += d;
  }
  // flips and grabs
  flipBufT -= DT;
  popBufT -= DT;
  if (in.down[K_OLLIE])
    charging = true;
  else if (charging) {
    charging = false;
    popBufT = .16f;
  }
  if (!grab)
    for (auto &f : FLIPS)
      if (in.hit[f.k]) flipKey(f);
  if (flip) {
    flipT += DT * clampf((flipDur - flipT) / std::max(tl - .03f, .05f), 1, 1.35f);
    if (flipT >= flipDur) endFlip();
  }
  catchT += DT;
  int gk = in.down[K_INDY] ? 1 : in.down[K_METHOD] ? 2 : 0;
  if (gk && !flip && airT > .06f && (tl > .16f || grab)) {
    if (!grab) {
      grab = gk;
      grabT = 0;
    }
    grabT += DT;
    if (!grabScored && grabT > .12f) {
      grabScored = true;
      trick(grab == 1 ? "Indy Grab" : "Method", grab == 1 ? 120.f : 160.f);
      airTricks++;
    }
    if (grabScored) cb.base += 260 * DT;
    if (tl < .10f) grab = 0;
  } else
    grab = 0;
  // move
  vec3 p = pos + vel * DT, wn;
  int qi = vert ? vertQ : quarterAt(p);
  for (int i = 0; i < 2 && walls(p, .20f, AIR_STEP, 1.4f, wn, deckOf(qi)); i++) {
    float vn = dot(vel, wn);
    if (vn < -SLAM) {
      pos = p;
      bail("Slammed!");
      return;
    }
    if (vn < 0) vel -= wn * (vn * 1.15f);
  }
  pos = p;
  if (airT > .07f && tryGrind()) return;
  // time to touch down and the surface there
  tl = 1.2f;
  vec3 ln{0, 1, 0}, q = pos, v = vel;
  for (int i = 0; i < 24; i++) {
    v.y -= GRAV * .05f;
    q += v * .05f;
    Ground g = W.ground(q.x, q.z, q.y + .35f);
    if (q.y <= g.y) {
      tl = (i + .5f) * .05f;
      ln = g.n;
      break;
    }
  }
  if (rt < tl) {
    tl = rt;
    ln = {0, 1, 0};
  }
  aimYaw = yawOn(projPlane(v, ln), ln);
  up = norm(lerp(up, ln, vert ? 1 - expf(-9 * DT) : sat(DT / std::max(tl, .05f) * 1.6f)));
  Ground g = W.ground(pos.x, pos.z, pos.y + AIR_STEP + .01f);
  if (pos.y <= g.y + .002f) {
    if (vel.y <= 0 || dot(vel, g.n) < 0)
      land(g);
    else
      setY(g.y);
  }
  if (pos.y < -12) bail("Lost");
}

void Skater::grind_(const Input &in) {
  const Rail &q = W.rails[rail];
  vec3 d;
  if (q.p.size() < 2 || len(q.at(gs) + snapO - pos) > 3) {
    rail = -1;
    event(5);
    toAir(false);
    return;
  }  // a car has knocked it over
  gT += DT;
  tired += DT;
  q.at(gs, &d);
  d = d * gdir;
  gv += -GRAV * d.y * DT - (q.surf == SF_METAL ? .45f : 1.0f) * DT;
  gs += gv * gdir * DT;
  snapO = damp(snapO, {0, 0, 0}, 16, DT);
  pos = q.at(gs, &d) + snapO;
  d = d * gdir;
  vel = d * gv;
  yaw += wrapPi(atan2f(d.z, d.x) + gYaw - yaw) * (1 - expf(-16 * DT));
  n = up = norm(cross(cross(d, vec3{0, 1, 0}), d));
  cb.base += (gType >= 3 ? 190 : 150) * stale() * DT;
  cb.timer = COMBO_T;
  balV = damp(balV, wobble(bal, gT, (float)rail), 6, DT);
  bal += (balV + steer * 2.4f) * DT;
  if (fabsf(bal) > 1) {
    vel += norm(cross(d, vec3{0, 1, 0})) * sgn(bal) * 2.f;
    bail("Lost balance!");
    return;
  }
  if (!q.closed && (gs <= 0 || gs >= q.total) && !nextRail(q.at(gs), d)) {
    if (W.ray(pos + vec3{0, .5f, 0}, norm(flat(d)), 1.6f, true) < 1.5f) gv = std::min(gv, SLAM * .85f);
    leaveRail(1.1f, 0);
    return;
  }
  if (gv < .6f) {
    leaveRail(.8f, 1.2f * sgn(bal));
    return;
  }
  for (auto &f : FLIPS)
    if (in.hit[f.k]) {
      popOut(4.5f);
      startFlip(f);
      return;
    }
  if (in.down[K_OLLIE]) {
    charging = true;
    crouch = std::min(1.f, crouch + DT / .3f);
  } else if (charging)
    popOut(lerp(3.6f, 5.0f, crouch));
}

void Skater::step(const Input &in) {
  tick++;
  float want = (in.down[K_RIGHT] ? 1.f : 0) - (in.down[K_LEFT] ? 1.f : 0);
  steer = damp(steer, want, 13, DT);
  landT += DT;
  bannerT += DT;
  lastBankT += DT;
  visY = damp(visY, 0, 16, DT);
  shake = damp(shake, 0, 5, DT);
  fade = std::min(1.f, fade + DT * 3.2f);
  pitchV = damp(pitchV, 0, 7.5f, DT);
  for (auto &p : pops) p.t += DT;
  while (!pops.empty() && pops[0].t > pops[0].life) pops.erase(pops.begin());
  resetT += DT;
  if (in.hit[K_RESET]) {
    vec3 p = pos;
    float y = yaw;
    if (resetT < 2.5f && sidewalk(p, y))
      respawn(p, y);
    else
      respawnNear();
    resetT = 0;
    return;
  }                     // R: back a second; twice: to the street
  if (st == SK_BAIL) {  // the recording follows the tumble; any skate key gets up early
    bailT += DT;
    ragdoll();
    if (bailT < 1.3f && last.bail) last.t1 = tick;
    if (bailT > .9f && bailT < 1.9f)
      for (int k = K_UP; k <= K_MANUAL; k++)
        if (in.hit[k]) bailT = 1.9f;
    if (bailT > 1.9f) fade = std::max(0.f, fade - DT * 8);
    if (bailT > 2.2f) respawnNear();
    return;
  }
  if (st == SK_GROUND)
    ground_(in);
  else if (st == SK_AIR)
    air_(in);
  else if (st == SK_GRIND)
    grind_(in);
  if (st == SK_BAIL) return;
  if (st == SK_GROUND && cb.on && !manual) {
    cb.timer -= DT * (charging ? .45f : 1);
    if (cb.timer <= 0) bank();
  }
  // puddles, and the fountain
  wet = 0;
  for (auto &q : R.pud) {
    if (q.r < .1f) continue;
    float dx = pos.x - q.x, dz = (pos.z - q.z) / q.sq;
    if (dx * dx + dz * dz < q.r * q.r * .8f && pos.y < .2f && st == SK_GROUND) wet = 1;
  }
  vec3 fd = flat(pos - W.fountain);
  if (len(fd) < W.fountainR - .55f && pos.y < W.fountainY && len(fd) < 8 && st != SK_GRIND) {
    snd.play(SX_SPLASH, 1);
    fx.burst({pos.x, W.fountainY, pos.z}, {0, 2.6f, 0}, 160, 2.3f, {.86f, .93f, 1}, .6f, .04f, 0, 9.8f, 1.1f);
    bail("Went for a swim!");
    return;
  }
  if (const float wy = waterY(pos.x, pos.z); pos.y < wy - .25f) {
    snd.play(SX_SPLASH, 1);
    fx.splash({pos.x, wy, pos.z}, std::min(3.f, 1 + len(vel) * .12f));
    vel *= .5f;
    bail("Went for a swim!");
    return;
  }
  kickCones(pos, vel, DR_PLAYER);
  animate();
  look = norm(damp(look, norm(flat(vel) + yawDir(yaw) * .5f) + vec3{0, st == SK_AIR ? -.35f : -.10f, 0}, 9, DT));
}

void Skater::write(Snap &s) const {
  s.sk = sk;
  s.boardP = bpos;
  s.boardQ = bq;
  s.pos = pos;
  s.vel = vel;
  s.up = up;
  s.heading = yaw;
  int f = 0;
  if (st == SK_GROUND) f |= SNF_GROUND;
  if (st == SK_GRIND) {
    f |= SNF_GRIND;
    if (W.rails[rail].surf == SF_METAL) f |= SNF_METAL;
  }
  if (wet > .5f) f |= SNF_WET;
  if (st == SK_BAIL) f |= SNF_BAIL;
  if (manual) f |= SNF_MANUAL;
  if (landT < .02f) f |= SNF_LAND;
  if (brakeT > 0) f |= SNF_BRAKE;
  s.flags = f;
}
