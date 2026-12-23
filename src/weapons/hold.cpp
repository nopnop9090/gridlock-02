// GRIDLOCK '02 - how a body holds a weapon
#include "weapons/hold.h"

#include <algorithm>
#include <cmath>

#include "people/gait.h"
#include "people/poses.h"
#include "people/skinning.h"
#include "weapons/models.h"

// Where the curled fingers leave their hole, seen from the wrist: along the hand and towards the palm. The hand is drawn square to the palm, not on along
// the forearm, which matters with a bent wrist. The same in fistTo and weaponFrame, so that the weapon sits in the hand.
static const float FIST = .066f, PALM = .025f;
static vec3 handWay(vec3 forearm, vec3 palm) {
  const vec3 x = projPlane(forearm, palm);
  return len(x) > .15f ? norm(x) : norm(forearm);
}

bool twoHands(int w) {
  const WeaponHold h = WEAPON[w].hold;
  return h == WH_AXE || h == WH_SAW || h == WH_SHORT || h == WH_LONG || h == WH_HIP || h == WH_SHOULDER;
}

// Brings the fist of one hand to a point: q 1 right, 0 left. palm: the way it faces.
static void fistTo(BodyIn &b, int q, vec3 at, vec3 pole, vec3 palm, float w) {
  const vec3 sh = shoulderAt(b, q), pm = norm(palm);
  vec3 h = at - pm * PALM - handWay(at - sh, pm) * FIST;
  for (int i = 0; i < 12; i++) {  // the forearm turns as the wrist moves, and may be nearly square to the hand: by halves, or it never settles
    vec3 c = h;
    const vec3 el = ik2(sh, c, UARM, FARM, pole);
    h = lerp(h, at - pm * PALM - handWay(c - el, pm) * FIST, i < 2 ? 1.f : .45f);
  }
  reachTo(b, q, h, pole, w, pm * .112f);
}

bool weaponFrame(const Skel &k, int w, vec3 dir, vec3 up, mat4 &X) {
  const vec3 h = k.j[J_HAR], fd = norm(h - k.j[J_ELR]);
  vec3 pm = k.j[J_PMR] - h;
  if (len(pm) < .05f) pm = restPalm(fd, cross(norm(k.j[J_CHEST] - k.j[J_PELVIS]), norm(k.j[J_SHR] - k.j[J_SHL])), {0, 1, 0}, 1);
  pm = norm(pm);
  if (len(dir) > .1f) {
    const bool club = isMelee(w) && w != WP_CHAINSAW;  // built along z, the edge towards x
    const vec3 along = norm(dir), other = norm(projPlane(up, along)), o = h + handWay(fd, pm) * FIST + pm * PALM;
    X = club ? frame(other, cross(along, other), along, o) : frame(along, cross(other, along), other, o);
    return true;
  }
  vec3 x = projPlane(fd, pm);
  if (len(x) < .1f) return false;
  x = norm(x);
  const vec3 z = cross(-pm, x), o = h + x * FIST + pm * PALM;
  X = frame(x, cross(z, x), z, o);
  return true;
}

void holdWeapon(BodyIn &b, const HoldIn &h, vec3 &dir, vec3 &up) {
  const WeaponSpec &s = WEAPON[h.w];
  const vec3 U{0, 1, 0}, F = h.F, rt = cross(F, U), d = norm(h.dir), f0 = norm(flat(d)), dr = cross(f0, U), du = norm(cross(dr, d));
  const float a = smooth(0, 1, h.aim), run = sat((h.speed - 3.f) / 3) * (1 - a), sway = sinf(h.phase * 2) * run;
  dir = up = {0, 0, 0};

  if (s.hold == WH_THROW || h.toss >= 0 || h.cock > 0) {  // drawn back behind the ear, then over the top
    const float c = h.toss >= 0 ? 1.f : h.cock, g = h.toss >= 0 ? h.toss : 0;
    if (c > .001f) {
      const float w = smooth(0, 1, c) * (h.toss >= 0 ? smooth(1, .7f, g) : 1);
      b.shR = norm(lerp(b.shR, projPlane(dr * 1.f + f0 * (h.toss >= 0 ? lerp(-.75f, .7f, smooth(0, .35f, g)) : -.75f), b.spine), w));
      b.hipR = norm(lerp(b.hipR, projPlane(dr + f0 * lerp(-.45f, .25f, smooth(0, .35f, g)), b.up), w));
      b.spine = norm(b.spine + f0 * (w * lerp(-.14f, .24f, smooth(0, .3f, g))));
      const vec3 sr = shoulderAt(b, 1), sl = shoulderAt(b, 0);
      const float th = lerp(2.2f, -.55f, smooth(0, .42f, g));  // angle of the arm: behind and up, over, forward and down
      const float L = lerp(.36f, .53f, smooth(0, .2f, g));
      const vec3 to = sr + (f0 * cosf(th) + U * sinf(th)) * L + dr * (.13f * (1 - g));
      fistTo(b, 1, to, dr * .8f - U * .2f - f0 * .3f, f0 * .7f - U * .6f, w);
      const vec3 l0 = sl + d * .44f + U * .02f, l1 = sl - U * .30f - f0 * .05f - dr * .12f;  // the other arm points, then pulls back
      fistTo(b, 0, lerp(l0, l1, smooth(0, .35f, g)), -dr * .6f - U * .6f, -U, w * .9f);
      if (h.toss < 0) b.look = norm(lerp(b.look, d, w));
      return;
    }
    if (s.hold == WH_THROW) {
      gripAlong(b, 1, norm(F * .55f + U * .75f));
      if (h.aim > .02f) {  // held ready by the shoulder, so that one sees what he is about to do
        b.look = norm(lerp(b.look, d, a));
        fistTo(b, 1, shoulderAt(b, 1) + f0 * .22f + dr * .12f - U * .06f, dr * .7f - U * .8f, -dr + U * .2f, a);
      }
      return;
    }
  }

  switch (s.hold) {
    case WH_CLUB:
      gripAlong(b, 1, norm(F + U * -.35f));
      return;
    case WH_BLADE:
      gripAlong(b, 1, norm(F * .9f - U * .55f));
      dir = {0, 0, 0};
      return;
    case WH_AXE: {  // over the right shoulder
      const vec3 sr = shoulderAt(b, 1), t = norm(U * .62f - F * .72f + rt * .10f);
      const vec3 at = sr + F * .20f - U * (.20f + .015f * sway) + rt * .015f;
      fistTo(b, 1, at, rt * .5f - U * .8f - F * .2f, -rt * .8f + F * .2f, 1);
      dir = t;
      up = norm(projPlane(U * 1.f + F * .3f, t));
      return;
    }
    case WH_PISTOL: {
      if (h.aim <= .02f && h.busy <= .02f) {
        gripAlong(b, 1, norm(F + U * -.9f));
        return;
      }
      const float big = h.w == WP_MAGNUM ? 1.7f : 1.f;
      aimPose(b, d, false, a, h.kick * big);
      dir = norm(d + du * (.16f * h.kick * big));
      up = du;
      if (h.busy > .02f) {  // brought in to the chest, muzzle up; the left hand takes the old one away and brings the new one
        const vec3 g = b.pelvis + b.spine * .40f + F * .30f + rt * .10f, D = norm(F * .85f + U * .42f - rt * .18f);
        fistTo(b, 1, g, -U * .8f + rt * .7f, -rt, h.busy);
        dir = norm(lerp(h.aim > .02f ? dir : norm(F - U * .9f), D, h.busy));
        up = norm(projPlane(U - rt * .35f, dir));
        const vec3 y = cross(up, dir);
        auto P = [&](vec3 q) { return g + dir * q.x + y * q.y + up * q.z; };
        bool seen;
        const float u = std::max(0.f, h.reload), slip = Armory::magSlip(h.w, u, seen);
        const vec3 mag = P(Armory::magAt(h.w) - vec3{0, 0, slip + .02f}), pouch = b.pelvis - rt * .20f + F * .08f - U * .02f, near_ = P({.02f, .035f, -.01f});
        vec3 to;
        if (h.w == WP_MAGNUM)
          to = lerp(P({.045f, .055f, .07f}), pouch, smooth(.20f, .36f, u) * smooth(.62f, .48f, u));
        else
          to = lerp(mag, pouch, smooth(.34f, .42f, u) * smooth(.54f, .46f, u));
        to = lerp(to, u > .86f && h.w == WP_PISTOL ? P({-.02f, .02f, .10f}) : near_, std::max(smooth(.10f, 0, u), smooth(.82f, .92f, u)));
        fistTo(b, 0, to, -U * .7f - rt * .7f, up * .6f + rt * .5f, h.busy);
        b.look = norm(lerp(b.look, F * 1.f - U * .55f, h.busy * .7f));
      } else
        reachTo(b, 1, b.haR, b.elbR, 1, -dr * .112f);
      if (h.aim < .98f && h.busy < .02f) {  // on the way up the muzzle follows the arm
        const vec3 fd = norm(b.haR - shoulderAt(b, 1));
        dir = norm(lerp(norm(F * .6f + fd * .8f), dir, a));
      }
      return;
    }
    default:
      break;
  }

  // ---- both hands. G: the grip, D: along the barrel, V: its upper side; first carried, then aimed, then mixed ----
  vec3 G0, D0, V0 = U, G1, D1 = d, V1 = du;
  const vec3 pel = b.pelvis, sp = b.spine;
  const bool shorty = s.hold == WH_SHORT;
  if (a > 0) {  // left shoulder forward, weight over the front foot
    const float tw = s.hold == WH_HIP || s.hold == WH_SAW ? -.40f : s.hold == WH_SHOULDER ? -.25f : -.48f;
    b.shR = norm(lerp(b.shR, projPlane(dr + f0 * tw, b.spine), a));
    b.hipR = norm(lerp(b.hipR, projPlane(dr + f0 * (tw * .5f), b.up), a * .7f));
    if (s.hold == WH_HIP) {
      b.pelvis -= U * (.045f * a);
      b.spine = norm(b.spine - f0 * (.05f * a + .05f * h.kick));
    } else
      b.spine = norm(b.spine + f0 * (.07f * a) - f0 * (.05f * h.kick * a));
    b.look = norm(lerp(b.look, d, a));
  }
  const vec3 sr = shoulderAt(b, 1);
  switch (s.hold) {
    case WH_SHOULDER:
      G0 = sr + F * .13f - U * (.045f - .012f * sway) - rt * .012f;
      D0 = norm(F + U * (.22f + .03f * sway) - rt * .06f);
      G1 = sr + d * .135f - du * .035f - dr * .014f;
      break;
    case WH_HIP:
      G0 = pel + rt * .23f + F * .04f + U * (.10f + .02f * sway);
      D0 = norm(F * .86f - rt * .34f - U * .30f);
      G1 = b.pelvis + dr * .21f + f0 * .06f + U * .20f;
      if (h.w != WP_MINIGUN) G0 += U * .10f - F * .02f, G1 += U * .06f - f0 * .02f;
      break;
    case WH_SAW:
      G0 = pel + rt * .20f + F * .05f + U * (.11f + .02f * sway);
      D0 = norm(F * .80f - rt * .46f - U * .22f);
      G1 = b.pelvis + dr * .17f + f0 * (.12f + .02f * sinf(h.clock * 60) * h.work) + U * (.27f + .006f * sinf(h.clock * 83) * h.work);
      D1 = norm(f0 + U * clampf(d.y, -.6f, .5f) - dr * .10f);
      V1 = norm(cross(cross(D1, U), D1));
      break;
    default: {  // rifles, shotguns, the short ones: muzzle low to the left, butt by the elbow
      const float in = shorty ? .04f : 0;
      G0 = pel + F * (.12f + in) + rt * (.17f - in) + sp * (.21f + .02f * sway);
      D0 = norm(F * (.42f + .2f * run) - rt * .78f - U * (.34f - .5f * run));
      G1 = sr + d * (shorty ? .27f : .215f) - dr * .050f + du * .012f;
      if (h.w == WP_NAILGUN) G1 = sr + d * .37f - dr * .10f + du * .02f;
      if (h.w == WP_SMG) D0 = norm(F * .5f - rt * .75f - U * .28f);
      break;
    }
  }
  V0 = norm(projPlane(U, D0));
  // recoil: back, and the muzzle climbs
  const float heavy = s.hold == WH_HIP ? .35f : shorty ? .7f : 1.f;
  G1 = G1 - d * (.055f * h.kick * heavy) + du * (.012f * h.kick * heavy);
  D1 = norm(D1 + du * (.085f * h.kick * heavy));
  vec3 G = lerp(G0, G1, a), D = norm(lerp(D0, D1, a)), V = norm(projPlane(lerp(V0, V1, a), D));
  // breathing
  G += U * (.004f * sinf(h.clock * 1.7f));
  if (h.busy > .01f && s.hold != WH_SHOULDER) {  // tilted up and in, so that he sees what he does
    const float w = smooth(0, 1, h.busy);
    const bool hip = s.hold == WH_HIP || s.hold == WH_SAW;
    const vec3 Gr = hip ? pel + rt * .20f + F * .08f + sp * .18f : pel + F * .17f + rt * .15f + sp * .31f, Dr = hip ? norm(F * .9f - rt * .32f - U * .05f) : norm(F * .80f - rt * .42f + U * .34f);
    G = lerp(G, Gr, w);
    D = norm(lerp(D, Dr, w));
    V = norm(projPlane(U - rt * (hip ? .1f : .45f), D));
    b.look = norm(lerp(b.look, F * .9f - U * .6f - rt * .15f, w * .7f));
  }
  const vec3 Y = cross(V, D);  // its left side
  fistTo(b, 1, G, -U * .75f + rt * (s.hold == WH_SHOULDER ? .8f : .6f) - F * .25f, Y, 1);
  auto P = [&](vec3 q) { return G + D * q.x + Y * q.y + V * q.z; };
  // the left hand: under the forend and with the pump, as far out as the arm allows
  const vec3 sl = shoulderAt(b, 0);
  const bool onTop = h.w == WP_MINIGUN || h.w == WP_CHAINSAW, post = h.w == WP_LAUNCHER || h.w == WP_ROCKET || h.w == WP_FLAMER || h.w == WP_ARC || h.w == WP_NAILGUN;
  const float pump = h.w == WP_SHOTGUN ? .085f * h.work : 0;
  vec3 fore = s.fore - vec3{pump, 0, 0};
  for (int i = 0; i < 9 && !post && len(P(fore) - sl) > .555f; i++) fore.x -= .022f;
  vec3 L = P(fore), palmL = onTop ? V * -1.f : post ? Y * -1.f : V * .9f - Y * .3f;
  if (h.w == WP_NAILGUN) palmL = V * .9f + D * .2f;
  if (h.busy > .01f && h.reload >= 0) {
    const float u = h.reload;
    bool seen;
    const float slip = Armory::magSlip(h.w, u, seen);
    const vec3 mag = P(Armory::magAt(h.w) - vec3{.05f * slip, 0, slip}), pouch = pel - rt * .19f + F * .10f;
    vec3 to;
    switch (s.load) {
      case WL_SINGLE:
        to = lerp(pouch, mag, smooth(.18f, .55f, u) * smooth(1, .86f, u));
        break;
      case WL_CLIP: {
        to = lerp(mag, pouch, smooth(.34f, .42f, u) * smooth(.54f, .46f, u));
        const vec3 bolt = P({.10f, .03f, .085f});
        to = lerp(to, bolt, smooth(.80f, .86f, u) * smooth(.96f, .92f, u));
        break;
      }
      default:  // cylinder, belt, tube and tank: there, away for the new one, there again
        to = lerp(mag, pouch, smooth(.26f, .40f, u) * smooth(.66f, .52f, u));
        break;
    }
    const float w = s.load == WL_SINGLE ? h.busy : h.busy * smooth(0, .10f, u) * smooth(1, .93f, u);
    L = lerp(L, to, w);
    palmL = norm(lerp(palmL, V * .8f - Y * .5f, w));
  }
  fistTo(b, 0, L, onTop ? -rt * 1.f + F * .3f - U * .1f : -U * .9f - rt * .5f, palmL, 1);
  dir = D;
  up = V;
}

// ---- blows ---------------------------------------------------------------------------
float swingHit(int w) { return w == WP_AXE ? .40f : .34f; }

void swingWeapon(BodyIn &b, int w, int turn, float u, vec3 F, vec3 &dir, vec3 &up) {
  const vec3 U{0, 1, 0}, rt = cross(F, U);
  if (w == WP_AXE) {  // from over the shoulder down to the knee; every other one comes in from the side
    const bool flatOne = turn & 1;
    const float go = smooth(.22f, .46f, u), back = smooth(.66f, 1, u), wind = smooth(0, .2f, u);
    b.spine = norm(b.spine + F * (.42f * go * (1 - back)) - F * (.16f * wind * (1 - go)));
    b.pelvis -= U * (.09f * go * (1 - back));
    const vec3 sr = shoulderAt(b, 1), mid = (sr + shoulderAt(b, 0)) * .5f;
    vec3 h0 = sr + U * .20f - F * .05f - rt * .06f, h1 = mid + F * .46f - U * .16f, t0 = norm(U * .35f - F * 1.f + rt * .1f), t1 = norm(F * 1.f - U * .42f), side = rt;
    if (flatOne) {
      h0 = sr + rt * .14f - U * .02f - F * .10f;
      h1 = mid + F * .42f - rt * .20f - U * .14f;
      t0 = norm(rt * .8f - F * .65f + U * .25f);
      t1 = norm(-rt * .75f + F * .75f - U * .12f);
      side = U * -1.f;
    }
    const float an = acosf(clampf(dot(t0, t1), -1, 1)) * go;
    vec3 axis = norm(cross(t0, t1));
    if (len(cross(t0, t1)) < .05f || (!flatOne && dot(axis, rt) > 0)) axis = side * -1.f;
    vec3 t = qrot(qaxis(axis, an), t0), h = lerp(h0, h1, go) + U * (flatOne ? 0 : .10f * sinf(PI * go));
    const vec3 cut = norm(cross(axis, t));  // the way the edge moves
    const vec3 rest = norm(U * .62f - F * .72f + rt * .10f), hr = sr + F * .20f - U * .20f;
    t = norm(lerp(t, rest, back));
    h = lerp(h, hr, back);
    fistTo(b, 1, h, rt * .6f - U * .7f, projPlane(-rt + F * .2f, t), 1);
    fistTo(b, 0, h - t * .17f, -rt * .6f - U * .7f, projPlane(rt + F * .2f, t), 1 - back);
    dir = t;
    up = norm(projPlane(lerp(cut, U + F * .3f, back), t));
    return;
  }
  // machete: one hand, across and back again
  const bool rev = turn & 1;
  const float go = smooth(.12f, .52f, u), back = smooth(.68f, 1, u);
  b.shR = norm(projPlane(b.shR + F * (rev ? lerp(.5f, -.35f, go) : lerp(-.6f, .55f, go)) * (1 - back), b.spine));
  b.spine = norm(b.spine + F * (.14f * go * (1 - back)));
  const vec3 sr = shoulderAt(b, 1);
  const float A0 = rev ? 1.15f : -1.75f, A1 = rev ? -1.35f : 1.30f, q = lerp(A0, A1, go);  // about the vertical: 0 straight ahead, + to the left
  const float lift = rev ? lerp(-.12f, .22f, go) : lerp(.42f, -.22f, go);
  const vec3 out_ = F * cosf(q * .62f) - rt * sinf(q * .62f), t = norm(F * cosf(q) - rt * sinf(q) + U * lift);
  vec3 h = sr + out_ * lerp(.30f, .44f, sinf(PI * go)) + U * (lift * .4f - .10f) - rt * .05f;
  const vec3 cut = norm(cross(U, t)) * (rev ? -1.f : 1.f);  // towards the left on the way out
  const vec3 hr = b.haR;
  h = lerp(h, hr, back);
  fistTo(b, 1, h, rt * .5f - U * .8f, projPlane(norm(cross(cut, t)) * (rev ? 1.f : -1.f), t), 1);
  dir = norm(lerp(t, norm(F * .9f - U * .55f), back));
  up = norm(projPlane(cut, dir));
}
