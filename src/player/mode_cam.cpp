// GRIDLOCK '02 - cameras on foot, in the water, at the wheel
#include "player/mode_cam.h"

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "core/keys.h"
#include "render/view.h"
#include "map/jersey.h"
#include "world/solids.h"
#include "world/world.h"
#include "people/skeleton.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "vehicles/car_solid.h"
#include "player/player.h"
#include "player/player_step.h"
#include "replay/replay.h"
#include "replay/replay_edit.h"
#include "player/chase_cam.h"

void ModeCam::look(float mx, float my) {
  if (mx == 0 && my == 0) return;
  float k = (player.aimW > .5f ? .6f : 1) * lerp(1, .32f, player.scope);
  yaw = wrapPi(yaw + mx * .0032f * k);
  pitch = clampf(pitch + my * .0028f * k, player.aimW > .5f ? -1.15f : std::min(-.75f, pitch), 1.25f);
  freeT = 1.6f;
}

// How far the camera may stand from o towards d: feelers to the four sides keep the near plane out of walls, and samples along the way out of quays.
float ModeCam::room(vec3 o, vec3 d, float L) {
  vec3 r = norm(cross(d, vec3{0, 1, 0})), u = cross(r, d), e = o + d * L;
  float m = L;
  for (int i = 1; i <= 8; i++) {
    vec3 a = o + d * (L * i / 8);
    if (terrainY(a.x, a.z) > a.y + 1.1f) {
      m = L * (i - 1) / 8;
      break;
    }
  }
  for (vec3 q : {vec3{0, 0, 0}, r * .20f, r * -.20f, u * .16f, u * -.16f}) {
    vec3 a = e + q - o;
    float l = len(a);
    m = std::min(m, (W.ray(o, a / l, l + .22f) - .22f) / l * L);
  }
  float f = ChaseCam::fence(o, e);
  if (f < 1) m = std::min(m, f * L - .25f);
  return std::max(m, .10f);
}

float ModeCam::parked(vec3 o, vec3 d, float L, int skip) const {
  float t = L;
  for (auto &c : cars.v)
    if (c.on && c.id != skip && dot(c.v, c.v) < 4 && carNear(c, o + d * (L * .5f), L * .5f + 1)) t = std::min(t, carRay(c, o, d, t + .3f) - .3f);
  return std::max(t, .2f);
}

View ModeCam::update(const Snap &s, float dt) {
  const VehS *vs = (s.mode == PM_CAR || s.mode == PM_BIKE) && s.veh >= 0 && s.veh_[s.veh].kind >= 0 ? &s.veh_[s.veh] : nullptr;
  const bool ended = hero.dead || hero.busted;
  clock += dt;
  freeT -= dt;
  over = ended ? over + dt : 0;
  const float sp = len(flat(s.vel)), big = vs ? VEH[vs->kind].half.x : 0, tall = vs ? VEH[vs->kind].half.y : 0;
  const bool bike = vs && VEH[vs->kind].cls != VC_CAR;
  vec3 o = vs                     ? vs->p + vec3{0, VEH[vs->kind].cy + tall * .55f + (bike ? .55f : .25f), 0}
           : s.mode == PM_RAGDOLL ? lerp(s.sk.j[J_PELVIS] + vec3{0, .55f, 0}, s.sk.j[J_HEAD] + vec3{0, .1f, 0}, .5f)
           : s.mode == PM_SWIM    ? s.pos + vec3{0, 1.75f, 0}
                                  : s.pos + vec3{0, 1.52f, 0};
  const int kind = (vs ? 1 + mode : s.mode == PM_ENTER ? 0 : 10 + mode) + (ended ? 100 : 0);
  const float gap = gTime - seen;
  seen = gTime;
  if (!init || len(o - piv) > 8 + sp * dt * 2) {
    piv = o;
    init = true;
    if (gap < .2f || len(cam.eye - o) > 14) {
      blend = 1;
      yaw = s.heading;
      pitch = .15f;
      lift = 0;
      dist = 3.5f;
    } else
      blend = 0, relEye = cam.eye - o, relAt = {0, 0, 0}, oldFov = cam.fov;
    was = kind;
  }
  if (gap > .2f && blend >= 1 && len(cam.eye - o) < 14) {
    piv = o;
    blend = 0;
    relEye = cam.eye - o;
    relAt = {0, 0, 0};
    oldFov = cam.fov;
    was = kind;
  }
  if (kind != was) {
    blend = 0;
    relEye = oldEye - piv;
    relAt = oldAt - piv;
    oldFov = fov;
    was = kind;
  }  // coming from the skate camera, or from another of these
  const float fall = 2 * std::max(0.f, -s.vel.y - 6);
  piv = vs ? vec3{damp(piv.x, o.x, 34, dt), damp(piv.y, o.y, 13 + fall, dt), damp(piv.z, o.z, 34, dt)}
           : vec3{damp(piv.x, o.x, 20, dt), damp(piv.y, o.y, 11 + fall, dt), damp(piv.z, o.z, 20, dt)};
  replay.back += dt;
  View v;
  v.fade = (1 - player.black()) * smooth(0, .2f, replay.back + .02f);
  vec3 F = yawDir(s.heading);
  float D, wantFov = 1.05f, wantSide = 0, wantRoll = 0, vy = yaw;
  bool hood = false;
  if (vs) {
    seat += dt;
    if (seat < 4 && freeT < 0 && sp <= 1.2f && !ended)
      yaw = wrapPi(yaw + clampf(wrapPi(s.heading - yaw) * (1 - expf(-2.6f * dt)), -2.4f * dt, 2.4f * dt) *
                             smooth(0, .5f, seat));  // just got in: round to the back of it
    const float up = qrot(vs->q, {0, 1, 0}).y, fw = dot(s.vel, F);
    spin = damp(spin, fabsf(wrapPi(s.heading - hd0)) / std::max(dt, 1e-3f), 6, dt);
    hd0 = s.heading;
    const bool tumble = up < .55f || spin > 3.2f;
    revT = fw < -2.2f && !tumble ? revT + dt : fw > .5f || sp < .3f ? 0 : revT;
    back = damp(back, revT > .8f ? 1 : 0, 5, dt);
    if (freeT < 0 && sp > (tumble ? 4.f : 1.2f) && !ended) {
      float a = revT > .8f ? s.heading + PI
                           : lerpAng(s.heading, atan2f(s.vel.z, s.vel.x),
                                     tumble   ? 1.f
                                     : sp > 4 ? .5f
                                              : 0.f),
            d = wrapPi(a - yaw), q = 3.0f * dt;
      yaw = wrapPi(yaw + clampf(d * (1 - expf(-(tumble ? 1.8f : 2.2f + sp * .10f) * dt)), -q, q));
      pitch = damp(pitch, bike ? .15f : .13f + big * .012f, 2, dt);
    }
    D = (bike ? 3.3f : 3.0f + big * 1.25f) * (mode == 1 ? 1.65f : 1);
    if (big > 3.5f) D += (big - 3.5f) * .6f;
    wantFov = 1.02f + .30f * smooth(8, 48, sp);
    D *= 1 - .10f * smooth(8, 48, sp);
    if (bike) wantRoll = vs->lean * .38f;
    vy = yaw;
    if (player.lookBack) vy = s.heading + (revT > .8f ? 0 : PI);
    hood = mode == 2 && !ended;
  } else {
    seat = back = revT = 0;
    const bool aim = player.aiming && s.mode == PM_FOOT;
    D = mode == 1 ? 5.4f : mode == 2 ? 2.3f : 3.5f;
    wantSide = mode == 1 ? .1f : .32f;
    if (sp > 5 && s.mode == PM_FOOT) {
      D += .35f;
      wantFov = 1.12f;
    }
    if (s.mode == PM_SWIM) {
      D += .6f;
      if (freeT < 0 && !ended) pitch = damp(pitch, .30f, 1.5f, dt);
    }
    if (s.mode == PM_RAGDOLL) {
      D = std::max(D, 4.2f);
      wantSide = 0;
    }
    if (s.mode == PM_ENTER) {
      D = 4.6f;
      wantSide = 0;
    }
    if (aim) {
      const bool gun = isAimed(hero.weapon);
      D = gun ? (isLong(hero.weapon) ? 2.05f : 1.9f) : 2.9f;
      wantSide = .52f;
      wantFov = !gun ? 1.0f : player.steady ? std::max(.6f, WEAPON[hero.weapon].zoom) : .90f;
      if (player.scope > .5f) {  // through the glass: from his eye, not from behind him
        D = .02f;
        wantSide = 0;
        wantFov = WEAPON[hero.weapon].zoom;
      }
      yaw = wrapPi(yaw + player.turn * 2.0f * dt);
      if (player.lockNpc >= 0 || player.lockCar >= 0 || player.lockZom >= 0) {
        vec3 d = player.aimAt - piv;
        yaw = lerpAng(yaw, atan2f(d.z, d.x) - .10f, 1 - expf(-7 * dt));
        pitch = damp(pitch, clampf(.10f - d.y / std::max(1.f, len(flat(d))), -.5f, .7f), 6, dt);
        freeT = -1;
      }
    } else if (freeT < 0 && !ended && sp > .5f && s.mode != PM_RAGDOLL) {
      float d = wrapPi(atan2f(s.vel.z, s.vel.x) - yaw);
      yaw = wrapPi(yaw + sinf(d) * smooth(-.97f, -.3f, cosf(d)) * 1.45f * sat(sp / 3.5f) * dt);
      pitch = damp(pitch, .15f, .8f, dt);
    }
    vy = yaw;
    if (player.lookBack) vy = s.heading + PI;
    vec3 rt{-sinf(vy), 0, cosf(vy)};
    vec3 hip = piv - vec3{0, .75f, 0};
    if (!aim && wantSide > .2f && parked(hip, rt, 1.6f, -1) < 1.5f && parked(hip, rt * -1.f, 1.6f, -1) > 1.5f)
      wantSide = -.75f;  // beside a car it looks over the other shoulder. Walking towards the camera leaves it alone, walking across it brings it round
  }
  if (ended) {
    yaw = wrapPi(yaw + .22f * dt);
    pitch = damp(pitch, hero.busted ? .22f : .62f, .9f, dt);
    D = (vs ? 5 + big * 1.6f : hero.busted ? 3.4f : 3.6f) + over * .45f;
    wantSide = 0;
    wantFov = .95f;
    vy = yaw;
    v.sat = lerp(1.04f, .12f, smooth(.1f, 1.6f, over));
    hood = false;
  }
  fov = damp(fov, wantFov, !vs && (player.aiming || player.scope > .1f) ? 13 : 4, dt);
  side = damp(side, wantSide, 6, dt);
  roll = damp(roll, wantRoll, 5, dt);
  vec3 at;
  if (hood) {  // on the bonnet, or over the bars; looks out of the back with V
    const VehSpec &q = VEH[vs->kind];
    float x = bike ? .30f : q.half.x * .30f, y = bike ? q.seat.y + .78f : bodyTop(vs->kind, x) + .24f;
    if (!bike && bodyTop(vs->kind, q.half.x * .9f) > q.cy + q.half.y * .6f) {
      x = q.half.x + .08f;
      y = q.cy + q.half.y * .45f;
    }
    float sg = player.lookBack ? -1.f : 1.f;
    if (sg < 0 && !bike) x = -q.half.x * .82f, y = std::max(y, bodyTop(vs->kind, x) + .3f);
    eye = vs->p + qrot(vs->q, {x, y, 0});
    vec3 f = qrot(vs->q, {sg, 0, 0});
    float a = freeT > 0 ? wrapPi(yaw - s.heading) : 0;
    f = qrot(qaxis({0, 1, 0}, -a), f);
    at = eye + f * 6 - vec3{0, freeT > 0 ? pitch * 3 : .35f, 0};
    v.up = norm(lerp(vec3{0, 1, 0}, qrot(vs->q, {0, 1, 0}), .85f));
    if (freeT < 0) yaw = s.heading;
    dist = 2;
  } else {
    {
      vec3 q = piv - yawDir(vy + dodgeTo) * dist + vec3{0, dist * sinf(pitch), 0};
      hid = ChaseCam::post(piv, q) && freeT < 0 ? hid + dt : 0;
      if (hid > (sp > 6 ? .45f : .2f)) {
        hid = 0;
        for (float a : {.15f, -.15f, .28f, -.28f, .42f, -.42f, .6f, -.6f})
          if (vec3 e = piv - yawDir(vy + a) * dist + vec3{0, dist * sinf(pitch), 0}; !ChaseCam::post(piv, e) && room(piv, norm(e - piv), dist) > dist * .8f) {
            dodgeTo = a;
            clear = 0;
            break;
          }
      } else if (dodgeTo != 0 && ((clear += dt) > .7f || freeT > 0) && !ChaseCam::post(piv, piv - yawDir(vy) * dist + vec3{0, dist * sinf(pitch), 0}))
        dodgeTo = 0;
      dodge = damp(dodge, dodgeTo, 3.5f, dt);
      vy += dodge;
    }
    auto away = [&](float p) { return vec3{-cosf(vy) * cosf(p), sinf(p), -sinf(vy) * cosf(p)}; };
    vec3 d = away(pitch), rt{-sinf(vy), 0, cosf(vy)}, p0 = piv;
    if (fabsf(side) > .02f) {
      vec3 q = rt * sgn(side);
      float l = fabsf(side);
      p0 += q * std::max(0.f, std::min(l, W.ray(piv, q, l + .3f) - .3f));
    }
    float R = room(p0, d, D);
    if (!vs) {
      lift = player.scope > .5f ? 0 : damp(lift, smooth(1.7f, .5f, R) * std::max(0.f, 1.05f - pitch), 6, dt);  // the glass is not a camera squeezed in
      if (lift > .02f) {
        d = away(pitch + lift);
        R = room(p0, d, D);
      }
    }
    if (s.mode == PM_SWIM && R < 1.8f && freeT < 0)
      for (int i = 1; i < 14; i++) {
        float a = (i + 1) / 2 * (i & 1 ? .45f : -.45f);
        if (room(piv, qrot(qaxis({0, 1, 0}, -a), d), D) < D * .6f) continue;
        yaw = wrapPi(yaw + sgn(a) * (R < .8f ? 5.f : 2.f) * dt);
        break;
      }  // under a quay wall it turns to where there is room
    if (!vs)
      R = std::min(R, parked(p0, d, D, s.mode == PM_ENTER ? player.target : -1));
    else {  // looks over a parapet or whatever drives behind him, or keeps in front of it when it is as tall as a bus. The second, lower line keeps the whole
            // car in sight above a bonnet
      auto open = [&](float p) {
        vec3 q = away(p);
        float t = ChaseCam::traffic(p0, q, D, .5f, s.veh);
        if (t > .8f) t = std::min(t, ChaseCam::traffic(p0 - vec3{0, .5f, 0}, q, D, .5f, s.veh));
        return std::min(room(p0, q, D), t);
      };
      float want = 0, r0 = open(pitch);
      const bool sunk = ChaseCam::traffic(p0, d, D, .1f, s.veh) < .25f;
      tightT = r0 < D * .75f ? tightT + dt : 0;
      if (sunk)
        want = 1.05f;
      else if (r0 < D * .75f && (tightT > .12f || climb > .05f)) {
        float most = r0;
        for (float a = .08f; a < .9f && pitch + a < 1.25f; a += .08f) {
          float r = open(pitch + a);
          if (r > most + .25f) most = r, want = a;
          if (r > D * .9f) break;
        }
      }
      climb = damp(climb, want, want > climb ? 6.f : 1.5f, dt);
      if (climb > .01f) d = away(pitch + climb);
      const float free_ = room(p0, d, D), seen_ = open(pitch + climb);
      if (seen_ < free_ * .55f)
        through = true;
      else if (seen_ > free_ * .8f)
        through = false;
      R = sunk || through ? free_ : seen_;  // sunk: a bus stands on top of him, only from high up is there anything to see. through: no way around the car
                                            // behind, so it stays where it is and that car is drawn thin
    }
    dist = R < dist ? damp(dist, R, 26, dt) : damp(dist, R, 3.5f, dt);
    float L = std::min(dist, R);
    if (!vs && player.scope > .5f) L = dist = 0;
    eye = p0 + d * L;
    float land = terrainY(eye.x, eye.z), g = std::max(W.ground(eye.x, eye.z, eye.y + .5f).y, land > piv.y + .9f && !vs ? -1e9f : land) + .24f,
          w = waterY(eye.x, eye.z) + .22f;
    ChaseCam::aside(eye, flat(d) * -1.f, rt);
    eye.y = std::max(eye.y, std::max(g, w));
    at = p0 + vec3{0, vs ? .12f + tall * .1f : .06f, 0} - d * .5f;
    if (!vs && player.scope > .5f) at = eye - d * 10.f;  // the glass looks where the camera is turned, without the lift that keeps his head out of the middle
    v.roll = roll;
  }
  oldEye = eye;
  oldAt = at;
  v.eye = eye;
  v.at = at;
  v.fov = fov;
  if (blend < 1) {
    blend = std::min(1.f, blend + dt / .55f);
    float w = smooth(0, 1, blend);
    v.eye = lerp(piv + relEye, eye, w);
    v.at = lerp(piv + relAt, at, w);
    v.fov = lerp(oldFov, fov, w);
    vec3 e = v.eye - piv;
    float l = len(e);
    if (l > .3f && !hood) v.eye = piv + e * (std::min(l, std::max(.3f, W.ray(piv, e / l, l + .2f) - .2f)) / l);
    oldEye = v.eye;
    oldAt = v.at;
  }
  float k = s.shake * s.shake * .5f + s.shake * .12f + (vs ? .004f * smooth(26, 55, sp) : 0);
  if (k > .0005f) {
    vec3 j{sinf(clock * 61) + sinf(clock * 37.f), sinf(clock * 53 + 1) + sinf(clock * 31.f), sinf(clock * 47 + 2)};
    v.eye += j * (k * .13f);
    v.at += vec3{j.z, j.x, j.y} * (k * .10f);
    v.roll += sinf(clock * 43) * k * .06f;
  }
  if (ended) v.dof = .4f, v.focus = len(piv - v.eye);
  player.camEye = v.eye;
  v.keep = piv;
  v.low = vs && !bike ? .3f + tall * .7f : .5f;
  v.live = !hood;
  return v;
}
