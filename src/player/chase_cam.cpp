// GRIDLOCK '02 - the live camera
#include "player/chase_cam.h"

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "core/keys.h"
#include "render/view.h"
#include "ui/canvas.h"
#include "world/solids.h"
#include "world/world.h"
#include "people/skeleton.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "vehicles/car_solid.h"
#include "skate/skater.h"
#include "replay/recorder.h"
#include "replay/replay.h"
#include "replay/replay_edit.h"

// Is something slim (lamp post, trunk, phone booth) standing between two points?
bool ChaseCam::post(vec3 a, vec3 b) {
  vec3 e = flat(b - a);
  float L2 = dot(e, e) + 1e-4f;
  for (int si : W.list((a + b) * .5f, len(e) * .5f + 1)) {
    const Solid &s = W.sol[si];
    if (!s.thin || std::max(s.hx, s.hz) > .5f || s.yb < 1.5f) continue;
    vec3 c = flat(vec3{s.cx, 0, s.cz} - a);
    float k = sat(dot(c, e) / L2);
    if (k > .04f && len(c - e * k) < std::max(s.hx, s.hz) + .10f && lerp(a.y, b.y, k) < s.yb) return true;
  }
  return false;
}

// Slides the lens around trunks and posts instead of through them. b: the way it looks, rt: its right.
void ChaseCam::aside(vec3 &e, vec3 b, vec3 rt) {
  for (int ti : W.list(e, 1.2f)) {
    const Solid &t = W.sol[ti];
    float r = std::max(t.hx, t.hz) + .30f;
    if (!t.thin || r > .8f || t.yb < e.y || t.y0 > e.y) continue;
    vec3 c = flat(vec3{t.cx - e.x, 0, t.cz - e.z});
    float al = dot(c, b), la = dot(c, rt), half = sqrtf(std::max(0.f, r * r - al * al));
    if (fabsf(la) < half) e += rt * ((la > 0 ? -1.f : 1.f) * (half - fabsf(la)));
  }
}

// How far one can see from o towards d before a vehicle is in the way.
float ChaseCam::traffic(vec3 o, vec3 d, float L, float pad, int skip) {
  float t = L;
  for (auto &c : cars.v)
    if (c.on && c.id != skip && carNear(c, o + d * (L * .5f), L * .5f + 1)) t = std::min(t, carRay(c, o, d, t + pad) - pad);
  return t;
}

// How far along a..b (0..1) the first fence panel stands.
float ChaseCam::fence(vec3 a, vec3 b) {
  float best = 1;
  vec3 e = b - a;
  for (int si : W.list((a + b) * .5f, len(e) * .5f + 1)) {
    const Solid &s = W.sol[si];
    if (!s.thin || std::max(s.hx, s.hz) <= .5f || s.yb < 1.5f) continue;
    float ox = a.x - s.cx, oz = a.z - s.cz, u[2] = {ox * s.cs + oz * s.sn, -ox * s.sn + oz * s.cs},
          d[2] = {e.x * s.cs + e.z * s.sn, -e.x * s.sn + e.z * s.cs}, h[2] = {s.hx, s.hz}, t0 = 0, t1 = best;
    for (int i = 0; i < 2; i++) {
      float q = fabsf(d[i]) < 1e-5f ? 1e-5f : d[i], p0 = (-h[i] - u[i]) / q, p1 = (h[i] - u[i]) / q;
      t0 = std::max(t0, std::min(p0, p1));
      t1 = std::min(t1, std::max(p0, p1));
    }
    if (float y = a.y + e.y * t0; t0 > 0 && t0 < t1 && y < s.yb + .1f && y > s.y0 - .1f) best = t0;
  }
  return best;
}

View ChaseCam::update(const Snap &s, const Skater &k, float dt, bool title) {
  float sp = len(flat(s.vel));
  bool bail = s.flags & SNF_BAIL;
  vec3 o = bail ? s.sk.j[J_PELVIS] + vec3{0, .3f, 0} : s.pos + vec3{0, .95f, 0};
  if (init && len(o - tgt) > 3) init = false;
  if (!init) {
    yaw = s.heading;
    yawV = lift = dodge = dodgeTo = 0;
    boom = 9;
  }
  // heading: a damped spring towards the direction of travel, held still over the lip of a quarter pipe
  float want = sp > 1.2f && !bail ? atan2f(s.vel.z, s.vel.x) : s.heading,
        w = bail || k.vert   ? 0
            : k.st == SK_AIR ? 3.f
                             : lerp(4.4f, 6.4f, sat(sp / 6)),
        dd = wrapPi(want - yaw);
  if (fabsf(dd) > 2.6f && fabsf(yawV) > .1f) dd = fabsf(dd) * sgn(yawV);
  if (w > 0)
    yawV += (w * w * clampf(dd, mode == 1 ? -.7f : -.9f, mode == 1 ? .7f : .9f) - 2 * w * yawV) * dt;
  else
    yawV = damp(yawV, 0, 6, dt);
  yaw = wrapPi(yaw + yawV * dt);
  vec3 ld = flat(s.vel) * .10f;
  float ll = len(ld);
  if (ll > .01f) ld = ld * (std::max(0.f, std::min(ll, W.ray(o, ld / ll, ll + .3f) - .3f)) / ll);
  vec3 q = o + ld;
  tgt =
      init ? vec3{damp(tgt.x, q.x, 14, dt), damp(tgt.y, q.y, k.st == SK_AIR ? 6.f + std::max(0.f, -s.vel.y) * 1.5f : 9.f, dt), damp(tgt.z, q.z, 14, dt)} : q;
  float D = mode == 0   ? 4.1f + sp * .11f
            : mode == 1 ? 6.4f + sp * .12f
                        : 2.9f,
        H = (mode == 0   ? 1.12f
             : mode == 1 ? 2.2f
                         : -.35f) +
            (k.st == SK_AIR ? .22f : 0);
  if (bail) H = std::max(H, .7f);
  {
    vec3 q2 = o - yawDir(yaw + dodge) * D;
    H = std::min(H, std::min(W.ray(o, {0, 1, 0}, 5), W.ray({q2.x, o.y, q2.z}, {0, 1, 0}, 5)) - .45f);
  }  // duck under scaffolds
  dist = init ? damp(dist, D, 4, dt) : D;
  height = init ? damp(height, H, 4, dt) : H;
  // step sideways when something slim hides the skater for more than a moment
  vec3 hip = s.sk.j[J_PELVIS] + vec3{0, .12f, 0};
  auto room = [&](vec3 e) {
    float L = len(e - o), m = L, f = fence(o, e);
    vec3 rt = rightOf(norm(flat(e - o)));
    for (float x : {0.f, .3f, -.3f}) {
      vec3 g = e + rt * x - o;
      float l = len(g);
      m = std::min(m, (std::min(W.ray(o, g / l, l + .35f), traffic(o, g / l, l + .35f, 0)) - .35f) / l * L);
    }
    return f < 1 ? std::min(m, f * L - .3f) : m;
  };
  auto cut = [&](vec3 e) {
    if (post(o, e) || room(e) < 1.8f) return true;
    vec3 d = e - hip;
    float L = len(d);
    return bail && W.ray(hip, d / L, L) < L - .1f;
  };
  auto place = [&](float off) { return tgt - yawDir(yaw + off) * dist + vec3{0, height + lift, 0}; };
  if (room(place(dodge)) < 2.3f || fabsf(dodge) > .9f) dodge = wrapPi(dodge - yawV * dt);  // boxed in: stay put while he turns
  hid = cut(place(dodge)) ? hid + dt : 0;
  if (hid > (room(place(dodge)) < 1.4f ? .02f : .10f)) {
    bool ok = false;
    for (float a : {.14f, -.14f, .26f, -.26f, .40f, -.40f, .58f, -.58f, .8f, -.8f}) {
      vec3 e = place(a), d = e - o;
      float L = len(d);
      if (!cut(e) && W.ray(o, d / L, L) >= L - .1f) {
        dodgeTo = a;
        ok = true;
        break;
      }
    }
    float best = 9;
    if (!ok)
      for (float a = -2.5f; a < 2.6f; a += .25f)
        if (vec3 e = place(a); fabsf(a - dodge) + .5f * fabsf(a) < best && !post(o, e) && room(e) > 2.3f) {
          best = fabsf(a - dodge) + .5f * fabsf(a);
          dodgeTo = a;
        }  // back against a wall: look along it
    clear = 0;
  } else if (!cut(place(0)) && (fabsf(dodge) > .9f || !cut(place(dodge * .5f)))) {
    clear += dt;
    if (clear > .35f) dodgeTo = 0;
  }
  dodge = damp(dodge, dodgeTo, std::max(fabsf(dodge), fabsf(dodgeTo)) > .9f ? 7.f : dodgeTo != 0 ? 5.f : 2.2f, dt);
  // rise over cars, barriers and ramp decks, then shorten the boom in front of real walls
  vec3 b = yawDir(yaw + dodge), rt = rightOf(b), e0 = tgt - b * dist + vec3{0, height, 0};
  float need = 0;
  for (float u : {.3f, .45f, .6f, .75f, .9f, 1.f, 1.08f}) {
    vec3 p = lerp(o, e0, u);
    need = std::max(need, o.y + (std::max(W.ground(p.x, p.z, o.y + 1.1f).y, carsGround(p, o.y + 1.1f, nullptr)) + .24f - o.y) / std::min(u, 1.f) - e0.y);
  }
  need = std::min(need, 2.3f);
  lift = init ? damp(lift, need, need > lift ? 9.f : 2.5f, dt) : need;
  vec3 e = e0 + vec3{0, lift, 0}, d = e - o;
  float L = len(d), lim = std::max(room(e), .30f);
  boom = !init ? lim : lim < boom ? damp(boom, lim, 26, dt) : damp(boom, lim, boom < 2 ? 7.f : 3.2f, dt);
  boom = std::min(boom, lim + .12f);
  if (boom < L) e = o + d * (boom / L) + vec3{0, 1.05f * (1 - boom / L) * (1 - boom / L), 0};
  e.y = std::max(e.y, W.ground(e.x, e.z, std::min(e.y + .4f, o.y + 1.1f)).y + .28f);
  init = true;
  aside(e, b, rt);
  {
    vec3 q = e - vec3{0, .35f, 0}, no;
    if (W.collide(q, .42f, 0, .7f, no)) e.x = q.x, e.z = q.z;
  }  // not with the lens along a wall
  fov = damp(fov, (mode == 2 ? 1.36f : 1.0f) + sp * .021f, 4, dt);
  vec3 a = tgt + b * 1.2f + vec3{0, -.05f, 0};
  float n = gTime * 41, sh = k.shake > .01f ? k.shake * .09f : 0;
  if (k.st == SK_GROUND) sh += .004f * sat((sp - 5) / 4);
  e += vec3{sinf(n), sinf(n * 1.3f + 1), sinf(n * 1.1f + 2)} * sh;
  View v;
  v.roll = -clampf(yawV, -2, 2) * .012f * sat(sp / 5);
  titleT += dt;
  blend = damp(blend, title ? 1 : 0, title ? 60 : 3.2f, dt);
  if (blend > .002f) {  // title: low three-quarter view, skater on the right third, lettering room on the left
    float q = .52f + sinf(titleT * .13f) * .10f, asp = ui.W / ui.H;
    vec3 c = s.pos + vec3{0, .98f, 0}, te = c + vec3{cosf(q), 0, -sinf(q)} * 3.7f + vec3{0, -.42f + .10f * sinf(titleT * .17f), 0}, tf = norm(c - te);
    vec3 ta = c - rightOf(norm(flat(tf))) * (3.7f * tanf(.5f) * asp * .40f) + vec3{0, .10f, 0};
    float m = smooth(0, 1, blend);
    e = lerp(e, te, m);
    a = lerp(a, ta, m);
    fov = lerp(fov, 1.f, m);
  }
  replay.back += dt;
  eye = e;
  v.eye = e;
  v.at = a;
  v.fov = fov;
  v.fade = k.fade * smooth(0, .2f, replay.back + .02f);
  v.focus = 5;
  v.keep = o;
  v.live = blend < .5f;
  return v;
}
