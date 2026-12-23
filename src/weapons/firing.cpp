// GRIDLOCK '02 - the player: choosing a weapon, aiming, pulling the trigger, reloading, throwing
#include <algorithm>
#include <cmath>

#include "audio/audio.h"
#include "audio/synth.h"
#include "core/keys.h"
#include "core/math.h"
#include "core/random.h"
#include "destruction/destruction.h"
#include "game/snapshot.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "people/poses.h"
#include "physics/debris.h"
#include "player/mode_cam.h"
#include "player/player.h"
#include "player/player_step.h"
#include "render/fx.h"
#include "skate/skater.h"
#include "vehicles/car_solid.h"
#include "vehicles/garage.h"
#include "weapons/hold.h"
#include "weapons/models.h"
#include "weapons/projectiles.h"
#include "world/events.h"
#include "world/world.h"
#include "zombies/zombies.h"

vec3 Player::muzzle() const {
  mat4 X;
  const int w = hero.weapon;
  const vec3 eye = hero.p + vec3{0, 1.45f, 0};
  const bool lies = len(arm.dir) > .1f;
  vec3 m = eye + aimDir * .4f;
  if (weaponFrame(sk, w, lies ? arm.dir : aimDir, lies ? arm.up : vec3{0, 1, 0}, X)) m = xform(X, WEAPON[w].muzzle);
  return W.clear(eye, m) ? m : eye;  // never fire from inside a wall
}

void Player::marked(bool head, bool ended) {
  if (hitT > .02f || head) hitHead = head;
  hitT = 0;
  if (ended) killT = 0;
}

float Player::slow() const {
  switch (hero.weapon) {
    case WP_MINIGUN:
      return spinV > .2f ? .68f : .80f;
    case WP_ROCKET:
      return .80f;
    case WP_FLAMER:
    case WP_ARC:
      return .84f;
    case WP_CHAINSAW:
    case WP_LAUNCHER:
      return .92f;
    default:
      return 1;
  }
}

void Player::disarm() {
  reloadT = tossT = -1;
  wantLoad = false;
  cock = busy = spinV = scope = 0;
  quick = blade = glassed = false;
  lockNpc = lockCar = lockZom = -1;
}

// ---- choosing --------------------------------------------------------------------
bool Player::choose(int w) {
  if (w < 0 || w >= WP_N || !hero.has[w] || w == hero.weapon || cock > 0 || tossT >= 0) return false;
  lastArm = hero.weapon;
  hero.weapon = w;
  reloadT = -1;
  wantLoad = false;
  drawT = isLong(w) ? .38f : .24f;
  sinceShot = 9;
  spinV = heatV = bloom = 0;
  switchT = 0;
  dry = spent = false;
  const int s = w == WP_CHAINSAW ? SX_SAW_REV : w == WP_ARC ? SX_ARC : isGun(w) ? (WEAPON[w].hold >= WH_LONG ? SX_BOLT : SX_RELOAD) : w == WP_GRENADE ? SX_PIN : SX_CATCH;
  snd.play(s, w == WP_ARC ? .25f : .5f, 0, w == WP_ARC ? .7f : 1);
  return true;
}

void Player::pickArm(const Input &in) {
  switchT += DT;
  for (int k = 0; k < WC_N; k++)
    if (in.hit[K_1 + k]) {
      const int w = arsenal.inClass((WeaponClass)k, hero.weapon);
      if (w >= 0 && !choose(w)) switchT = 0;
    }
  if (in.hit[K_NEXT]) choose(arsenal.next(hero.weapon, 1));
  if (in.hit[K_PREV]) choose(arsenal.next(hero.weapon, -1));
  if (in.hit[K_T] && hero.has[lastArm]) choose(lastArm);
  if (!hero.has[hero.weapon]) choose(WP_FISTS);
}

// ---- reloading --------------------------------------------------------------------
void Player::reload() {
  const int w = hero.weapon;
  if (reloadT >= 0 || !WEAPON[w].mag || hero.mag[w] >= arsenal.magSize(w) || hero.ammo[w] <= 0) return;
  wantLoad = WEAPON[w].load == WL_SINGLE && sinceShot < arsenal.rate(w);  // first the empty one out; it has been asked for, so it follows
  if (wantLoad) return;
  reloadT = 0;
  reloadD = arsenal.reloadTime(w);
  cues = 0;
  dry = hero.mag[w] == 0;
}

void Player::reloading(float dt) {
  busy = damp(busy, reloadT >= 0 ? 1 : 0, reloadT >= 0 ? 13 : 9, dt);
  if (busy < .004f) busy = 0;
  if (reloadT < 0) return;
  const int w = hero.weapon;
  reloadT += dt;
  const float u = reloadT / reloadD;
  auto cue = [&](int bit, float at, int sfx, float vol = .5f, float pitch = 1) {
    if (u < at || (cues & 1 << bit)) return false;
    cues |= 1 << bit;
    if (sfx >= 0) snd.play(sfx, vol, 0, pitch * r.r(.97f, 1.03f));
    return true;
  };
  const int mag = arsenal.magSize(w);
  auto load = [&](int n) {
    n = std::min(n, std::min(mag - hero.mag[w], hero.ammo[w]));
    hero.mag[w] += n;
    hero.ammo[w] -= n;
  };
  const vec3 g = sk.j[J_HAR];
  switch (WEAPON[w].load) {
    case WL_CLIP:
      cue(0, .15f, SX_CLIP_OUT);
      if (cue(1, .33f, -1) && w != WP_ARC) brass.toss(w == WP_PISTOL ? Brass::MAG_S : w == WP_AUTOSHOT ? Brass::DRUM : Brass::MAG_L, g - vec3{0, .12f, 0}, hero.v * .5f + vec3{0, -.6f, 0});
      if (cue(2, .73f, SX_CLIP_IN, .6f)) load(mag);
      if (dry) cue(3, .87f, w == WP_PISTOL ? SX_CLICK : SX_BOLT, .5f, w == WP_PISTOL ? .8f : 1.15f);
      break;
    case WL_CYLINDER:
      cue(0, .06f, SX_CYLINDER);
      if (cue(1, .20f, -1))
        for (int i = 0; i < (w == WP_LAUNCHER ? 3 : 6); i++) brass.toss(w == WP_LAUNCHER ? Brass::CASE_40 : Brass::CASE_L, g + r.dir() * .03f, hero.v * .5f + vec3{0, -.3f, 0});
      cue(2, .46f, SX_SHELL, .45f);
      cue(3, .57f, SX_SHELL, .45f, 1.05f);
      cue(4, .68f, SX_SHELL, .45f, .96f);
      if (cue(5, .86f, SX_CLIP_IN, .6f)) load(mag);
      break;
    case WL_SINGLE:
      if (cue(0, .55f, SX_SHELL, .5f)) load(1);
      break;
    case WL_BELT:
      cue(0, .10f, SX_CLIP_OUT, .6f, .7f);
      cue(1, .48f, SX_CLIP_IN, .7f, .7f);
      cue(2, .62f, SX_CYLINDER, .5f, .7f);
      if (cue(3, .84f, SX_BOLT, .7f, .8f)) load(mag);
      break;
    case WL_TUBE:
      cue(0, .30f, SX_CLIP_OUT, .5f, .6f);
      cue(1, .58f, SX_SHELL, .6f, .6f);
      if (cue(2, .80f, SX_CLIP_IN, .7f, .75f)) load(mag);
      break;
    default:
      cue(0, .10f, SX_CLIP_OUT, .5f, .8f);
      cue(1, .45f, w == WP_CHAINSAW ? SX_STROKE : SX_SPRAY, .3f, 1.1f);
      if (cue(2, .82f, SX_CLIP_IN, .6f, .8f)) load(mag);
      break;
  }
  if (u < 1) return;
  reloadT = -1;
  if (WEAPON[w].load == WL_SINGLE) {
    if (hero.mag[w] < mag && hero.ammo[w] > 0)
      reloadT = 0, cues = 0;
    else if (dry)
      sinceShot = .2f, dry = false, snd.play(w == WP_HUNTING ? SX_BOLT : SX_PUMP, .6f);  // one into the chamber
  }
}

// ---- the arm that throws ------------------------------------------------------------
void Player::throwing(const Input &in, float dt, bool free) {
  if (tossT >= 0) {
    const float was = tossT;
    tossT += dt / .52f;
    if (was < .24f && tossT >= .24f) letFly();
    if (tossT >= 1) {
      tossT = -1;
      cock = 0;
      quick = false;
      if (isThrown(hero.weapon) && hero.ammo[hero.weapon] <= 0) {
        const int o = hero.weapon == WP_GRENADE ? WP_MOLOTOV : WP_GRENADE;
        const int next = hero.has[lastArm] && lastArm != hero.weapon ? lastArm : hero.has[o] && hero.ammo[o] > 0 ? o : (int)WP_FISTS;
        choose(next);
        switchT = 9;
      }
    }
    return;
  }
  const bool own = isThrown(hero.weapon);
  if (cock <= 0) {
    if (!free || hero.dead || (reloadT >= 0 && !in.hit[K_THROW])) return;  // the other key does not wait for a magazine
    bool go_ = own && drawT <= 0 && (in.hit[K_KICK] || in.hit[K_FIRE]) && hero.ammo[hero.weapon] > 0;
    if (go_) quick = false, tossArm = hero.weapon;
    if (!go_ && in.hit[K_THROW]) {
      auto has = [](int w) { return hero.has[w] && hero.ammo[w] > 0; };
      if (own && has(hero.weapon)) tossArm = hero.weapon;
      if (!has(tossArm)) tossArm = tossArm == WP_GRENADE ? WP_MOLOTOV : WP_GRENADE;
      go_ = has(tossArm);
      quick = go_ && tossArm != hero.weapon;
      if (!go_) snd.play(SX_CLICK, .3f, 0, .7f);
    }
    if (!go_) return;
    cock = .001f;
    fuseT = 0;
    snd.play(tossArm == WP_GRENADE ? SX_PIN : SX_FLAME, tossArm == WP_GRENADE ? .55f : .3f);
    return;
  }
  cock = std::min(1.f, cock + dt / .24f);
  const bool hold = quick || in.down[K_THROW] ? in.down[K_THROW] : in.down[K_KICK] || in.down[K_FIRE];
  if (tossArm == WP_GRENADE && cock >= 1) {  // the lever has gone: it cooks
    if (fuseT <= 0) snd.play(SX_CLICK, .5f, 0, 1.5f);
    const float was = fuseT;
    fuseT += dt;
    if (floorf(fuseT / .5f) > floorf(was / .5f)) snd.play(SX_CLICK, .25f, 0, 1.8f);
    if (fuseT > 3.25f) {  // too long
      cock = 0;
      quick = false;
      hero.ammo[WP_GRENADE]--;
      shots.launch(PJ_GRENADE, sk.j[J_HAR], {0, 0, 0}, 0, 0, arsenal.damage(WP_GRENADE) / WEAPON[WP_GRENADE].damage);
      return;
    }
  }
  if (cock >= 1 && !hold) tossT = 0;
}

// How hard and how high: aimed, so that it comes down where he looks; else a good lob.
vec3 tossSpeed(vec3 from, vec3 at, float most) {
  const vec3 d = at - from;
  const float x = std::max(1.f, len(flat(d))), y = d.y, g = 9.8f;
  float v = most;
  const float need = sqrtf(std::max(1.f, g * (y + sqrtf(y * y + x * x))));  // the least that gets there
  v = std::min(most, std::max(need * 1.04f, 9.f));
  const float q = v * v * v * v - g * (g * x * x + 2 * y * v * v), tn = q > 0 ? (v * v - sqrtf(q)) / (g * x) : 1.f;  // the lower of both ways
  const float a = atanf(tn);
  return norm(flat(d)) * (v * cosf(a)) + vec3{0, v * sinf(a), 0};
}

void Player::letFly() {
  const int w = tossArm;
  if (hero.ammo[w] <= 0) return;
  hero.ammo[w]--;
  const vec3 p = sk.j[J_HAR] + aimDir * .1f, eye = hero.p + vec3{0, 1.45f, 0};
  const vec3 from = W.clear(eye, p) ? p : eye;
  vec3 v = tossSpeed(from, aimAt, sqrtf(WEAPON[w].range * 9.8f) * (1 + .1f * hero.up[w].v[UP_HANDS])) + flat(hero.v) * .35f;
  const float k = arsenal.damage(w) / WEAPON[w].damage;
  shots.launch(w == WP_GRENADE ? PJ_GRENADE : PJ_MOLOTOV, from, v, std::max(.15f, 3.3f - fuseT), 0, k);
  snd.play(SX_SWING, .5f, 0, .8f);
  gEvents.push(EV_SHOT, from, .3f, -1, 0);
}

// ---- the chainsaw --------------------------------------------------------------------
void Player::saw(float dt, bool on) {
  const int w = WP_CHAINSAW;
  if (hero.mag[w] <= 0) on = false;
  spinV = damp(spinV, on ? 1.f : 0.f, on ? 9 : 5, dt);
  arm.turn = fmodf(arm.turn + dt * (6 + 60 * spinV), TAU * 64);
  if ((hum -= dt) <= 0 && hero.mag[w] > 0 && drawT <= .1f) {
    const float pitch = lerp(1, .97f + .08f * sinf(clock * 3), spinV);
    snd.play(spinV > .4f ? SX_SAW_REV : SX_SAW_IDLE, spinV > .4f ? .55f : .28f, 0, pitch * r.r(.98f, 1.02f));
    hum = spinV > .4f ? .20f : .26f;
    if (r.chance(.4f)) fx.smoke(sk.j[J_HAR] + aimDir * .2f, vec3{r.r(-.3f, .3f), .8f, r.r(-.3f, .3f)}, .3f + .3f * spinV, .35f, .9f);
    zombies.noise(hero.p, spinV > .4f ? WEAPON[w].noise : 14);
  }
  if (!on || spinV < .6f) return;
  heatV += dt * 1.6f;  // fuel
  if (heatV >= 1) heatV = 0, hero.mag[w]--;
  if (fireT > 0) return;
  fireT = WEAPON[w].rate;
  const vec3 f = norm(flat(aimDir)), o = hero.p + vec3{0, 1.15f, 0};
  const int n = sweep(o, f, WEAPON[w].reach, WEAPON[w].arc, arsenal.damage(w) * WEAPON[w].rate, 1.1f, WEAPON[w].force, 4, w);
  const vec3 tip = o + f * 1.15f;
  if (n > 0) {
    if (r.chance(.5f)) snd.play(SX_CHOP, .45f, 0, r.r(1.1f, 1.5f));
    shake = std::max(shake, .14f);
    kick = std::max(kick, .5f);
  } else if (n < 0) {
    fx.sparks(tip, vec3{r.r(-1, 1), 2.5f, r.r(-1, 1)} - f * 2.f, 14);
    fx.shine(tip, {1.6f, 1.f, .4f}, 3, .10f);
    snd.play(SX_RICO, .25f, 0, r.r(.6f, .8f));
    shake = std::max(shake, .12f);
  }
}

// ---- recoil ------------------------------------------------------------------------------
void Player::recoil(float dt) {  // the view climbs at once and comes back when he lets go
  const float up = climb * (1 - expf(-34 * dt));
  climb -= up;
  climbed += up;
  mcam.pitch = clampf(mcam.pitch - up, -1.2f, 1.25f);
  const float dy = drift * (1 - expf(-34 * dt));
  drift -= dy;
  mcam.yaw = wrapPi(mcam.yaw + dy);
  if (sinceShot > .10f && climbed > 1e-5f) {
    const float back = climbed * (1 - expf(-7.5f * dt));
    climbed -= back;
    mcam.pitch = clampf(mcam.pitch + back * .82f, -1.2f, 1.25f);
  }
}

void Player::eject(int kind) {
  mat4 X;
  if (!weaponFrame(sk, hero.weapon, len(arm.dir) > .1f ? arm.dir : aimDir, len(arm.dir) > .1f ? arm.up : vec3{0, 1, 0}, X)) return;
  const float x = hero.weapon == WP_MINIGUN ? .06f : hero.weapon == WP_PISTOL ? .05f : .07f;
  brass.toss(kind, xform(X, {x, -.025f, hero.weapon == WP_MINIGUN ? -.10f : .085f}), xdir(X, {r.r(-.5f, .2f), -r.r(1.5f, 2.6f), r.r(1.2f, 2.4f)}) + hero.v);
}

// ---- the trigger -----------------------------------------------------------------------------
void Player::shoot() {
  const int w = hero.weapon;
  const WeaponSpec &q = WEAPON[w];
  if (q.shot != WS_FLAME && q.shot != WS_ARC)
    hero.mag[w]--;
  else if ((heatV += q.rate * (q.shot == WS_FLAME ? 9 : 6)) >= 1)  // fuel and charge go by the second
    heatV -= 1, hero.mag[w]--;
  const bool first = sinceShot > .4f;
  fireT = arsenal.rate(w);
  sinceShot = tapT = 0;
  spent = true;
  holdT = 1.1f;
  kick = q.shot == WS_FLAME || q.shot == WS_ARC ? .15f : 1;
  const vec3 m = muzzle();
  vec3 d = norm(aimAt - m);
  if (dot(d, aimDir) < .5f) d = aimDir;
  const float loose = arsenal.spread(w) * (len(hv) > 1 ? 1.7f : 1) * (steady ? .75f : 1.15f) * (sneaking ? .8f : 1) * (1 + bloom) + (w == WP_HUNTING && scope < .5f ? .02f : 0);
  auto astray = [&](float k) { return norm(d + r.dir() * (k * sqrtf(r.f()))); };
  const float dmg = arsenal.damage(w);
  auto bang = [&](float vol) { snd.play(q.sfx, vol, 0, r.r(.96f, 1.04f)); };
  auto flame = [&](int n) {
    flashT = .045f;
    for (int i = 0; i < n; i++) fx.flash(m + d * (.12f * i), d);
  };
  climb += arsenal.recoil(w) * PI / 180 * r.r(.85f, 1.15f) * (sneaking ? .8f : 1);
  drift += arsenal.recoil(w) * PI / 180 * r.r(-.35f, .35f);
  switch (q.shot) {
    case WS_BULLET: {
      bang(w == WP_MINIGUN ? .62f : .85f);
      flame(w == WP_SHOTGUN || w == WP_HUNTING || w == WP_MAGNUM ? 3 : w == WP_AUTOSHOT ? 2 : 1);
      if (q.recoil > 1.5f) fx.smoke(m, d * 2.2f + vec3{0, .3f, 0}, .5f, .15f, .9f);
      if (w == WP_MINIGUN && r.chance(.3f)) fx.smoke(m, d * .5f + vec3{0, .8f, 0}, .4f, .2f, .8f);
      shake = std::max(shake, std::min(.26f, .035f + .05f * q.recoil));
      for (int i = 0; i < q.pellets; i++) bullet(m, astray(loose), q.range, dmg, 0, -1, w, q.pierce);
      if (w == WP_PISTOL || w == WP_SMG)
        eject(Brass::CASE_S);
      else if (w == WP_RIFLE || w == WP_MINIGUN)
        eject(Brass::CASE_L);
      else if (w == WP_AUTOSHOT)
        eject(Brass::SHELL_12);
      break;
    }
    case WS_NAIL: {
      bang(.6f);
      shots.launch(PJ_NAIL, m, astray(loose) * 72.f, q.range / 72, 0, dmg);
      shake = std::max(shake, .03f);
      break;
    }
    case WS_SHELL: {
      bang(.9f);
      flame(1);
      fx.smoke(m, d * 2.f, .8f, .1f, 1.2f);
      const float x = len(flat(aimAt - m));
      vec3 v = tossSpeed(m, aimAt, 34);  // a flat arc when it is near
      if (x < 25) v = norm(d + vec3{0, .02f + x * .004f, 0}) * 34.f;
      shots.launch(PJ_SHELL, m, norm(v + r.dir() * (loose * 34)) * len(v), 3.2f, 0, dmg / q.damage);
      shake = std::max(shake, .22f);
      break;
    }
    case WS_ROCKET: {
      bang(1);
      flame(2);
      shots.launch(PJ_ROCKET, m, astray(loose) * 26.f, 4.5f, 0, dmg / q.damage);
      shake = std::max(shake, .34f);
      const vec3 b = m - d * 1.3f;  // and out behind
      for (int i = 0; i < 9; i++) fx.fire(b, d * -r.r(4, 11) + r.dir() * 1.2f, r.r(.3f, .7f), r.r(.12f, .3f));
      for (int i = 0; i < 7; i++) fx.smoke(b - d * r.r(0, 1.f), d * -r.r(1.5f, 5) + r.dir() * .8f, r.r(.9f, 1.8f), .25f, r.r(1.2f, 2.4f));
      for (int i = 0; i < NPC_ALL; i++)
        if (life.npc[i].on) {
          const vec3 e = chestOf(i) - b;
          if (len(e) < 3.4f && dot(norm(e), d) < -.7f) life.hit(i, chestOf(i), d * -6.f + vec3{0, 2, 0}, .5f), shots.burning(i, 0, 2);
        }
      int z[4];
      for (int i = 0, n = deadNear(b, d * -1.f, 3.4f, .7f, z, 4); i < n; i++) zombies.hit(z[i], ZP_CHEST, zombies.at(z[i]), d * -6.f + vec3{0, 2, 0}, .9f, w, 0);
      break;
    }
    case WS_FLAME: {
      if (first) snd.play(SX_FWOOM, .5f, 0, 1.35f);
      if ((hum -= q.rate) <= 0) snd.play(SX_FLAME, .7f, 0, r.r(.95f, 1.08f)), hum = .24f;
      const vec3 v = astray(loose) * r.r(15.5f, 19.f) + hero.v;
      shots.spray(m, v, dmg, 0);
      fx.fire(m + d * .1f, v * .8f, .34f, .32f);
      fx.fire(m + d * .3f, v * .9f + r.dir() * .7f, r.r(.45f, .7f), r.r(.4f, .55f));
      shake = std::max(shake, .035f);
      break;
    }
    case WS_ARC: {
      if ((hum -= q.rate) <= 0) bang(.6f), hum = .15f;
      flashT = .05f;
      shots.arc(m, d, q.range, dmg * q.rate, 4 + hero.up[w].v[UP_POWER], 0);
      shake = std::max(shake, .05f);
      break;
    }
    default:
      break;
  }
  bloom = std::min(1.8f, bloom + (q.automatic ? .16f : .5f));
  gEvents.push(EV_SHOT, m, q.noise > 30 ? 1.f : .4f, -1, 0);
  zombies.noise(m, q.noise);
  arm.turn += w == WP_MAGNUM || w == WP_LAUNCHER ? 0 : w == WP_AUTOSHOT ? TAU / 12 : 0;
}

void Player::arms(const Input &in, float dt) {
  pickArm(in);
  fireT -= dt;
  drawT = std::max(0.f, drawT - dt);
  sinceShot += dt;
  hitT += dt;
  killT += dt;
  holdT = std::max(0.f, holdT - dt);
  flashT = std::max(0.f, flashT - dt);
  kick = damp(kick, 0, WEAPON[hero.weapon].recoil > 2 ? 7.5f : 14, dt);
  bloom = damp(bloom, 0, 3.6f, dt);
  const int w = hero.weapon;
  const WeaponSpec &spec = WEAPON[w];
  const bool free = act == A_MOVE || act == A_AIR, gun_ = isAimed(w) || quick;
  vec3 eye = hero.p + vec3{0, 1.45f, 0};
  const float far_ = std::max(42.f, std::min(70.f, spec.range));
  if (in.hit[K_Q]) {
    int n0 = lockNpc;
    if (!pick(eye, norm(flat(hero.look)), far_, .55f, lockNpc, lockCar, lockZom)) pick(eye, yawDir(hero.yaw), far_, .2f, lockNpc, lockCar, lockZom);
    if (lockNpc >= 0 && lockNpc == n0) pick(eye, yawDir(hero.yaw), far_, .55f, lockNpc, lockCar, lockZom);
  }
  if (lockZom >= 0 && (!zombies.alive(lockZom) || len(zombies.at(lockZom) - eye) > far_ + 12)) {  // down: on to the next of them
    const int z = in.down[K_Q] ? zombies.nearest(eye, far_, aimDir, .3f) : -1;
    lockZom = z >= 0 && zombies.alive(z) ? z : -1;
  }
  bool q = in.down[K_Q], mouse = in.down[K_AIM] || (in.down[K_FIRE] && gun_);
  if (!q) lockNpc = lockCar = lockZom = -1;
  if (lockNpc >= 0 && (!life.npc[lockNpc].on || len(chestOf(lockNpc) - eye) > far_ + 12)) lockNpc = -1;
  if (lockCar >= 0 && !cars.v[lockCar].on) lockCar = -1;
  if (int a, b, z; lockNpc >= NPC_N && life.npc[lockNpc].rag >= 0 && pick(eye, aimDir, 42, .55f, a, b, z) && a >= NPC_N)
    lockNpc = a;  // one policeman down: on to the next
  const bool pull = in.down[K_KICK] || in.down[K_FIRE], tap = in.hit[K_KICK] || in.hit[K_FIRE];
  tapT = tap ? .16f : tapT - dt;  // pressed a moment too early counts
  const bool fire = isGun(w) && tossT < 0 && cock <= 0 && (spec.automatic ? pull : tapT > 0);
  const bool sawing = w == WP_CHAINSAW && pull && free;
  steady = in.down[K_AIM] || q;
  aiming = free && (q || mouse || cock > 0 || tossT >= 0 || sawing || (gunOut() && (holdT > 0 || fire)));
  if (aiming) {
    vec3 at;
    if (lockNpc >= 0)
      at = chestOf(lockNpc);
    else if (lockZom >= 0)
      at = zombies.at(lockZom);
    else if (lockCar >= 0)
      at = cars.v[lockCar].at({0, cars.v[lockCar].s().cy, 0});
    else if (mouse || in.down[K_THROW]) {
      const float skip = scope > .5f ? .3f : 2.2f, most = std::max(120.f, spec.range);
      const vec3 o = camEye + hero.look * skip;
      float t = W.ray(o, hero.look, most);
      int c = -1;
      t = carsRay(o, hero.look, t, &c);
      if (const ZomHit z = zombies.ray(o, hero.look, t); z.i >= 0) t = std::min(t, z.t);
      at = o + hero.look * t;
      if (isThrown(held()) || w == WP_LAUNCHER) {  // onto the street, not into the sky behind it
        const float down = W.sight(o, hero.look, 90, true);
        if (down < t) at = o + hero.look * down;
        if (len(at - eye) > 60) at = eye + norm(at - eye) * 40.f;
      }
      if (dot(at - eye, hero.look) < 2) at = eye + hero.look * 20;
    } else {
      int n, c, z;
      vec3 f = q ? norm(flat(hero.look)) : yawDir(hero.yaw);
      at = eye + f * (cock > 0 || tossT >= 0 ? 16.f : 30.f) - vec3{0, .1f, 0};
      if ((fire || cock > 0) && pick(eye, f, std::min(30.f, spec.range), .91f, n, c, z))
        at = n >= 0 ? chestOf(n) : z >= 0 ? zombies.at(z) : cars.v[c].at({0, cars.v[c].s().cy, 0});
      else if (holdT > 0 && !q)
        at = aimAt;
    }
    aimAt = at;
    aimDir = norm(damp(aimDir, norm(at - eye), aimW < .1f ? 60 : scope > .5f ? 60 : 22, dt));
  }
  aimW = damp(aimW, aiming ? 1 : 0, aiming ? 16 : 9, dt);
  hero.aim = aimW;
  scope = damp(scope, w == WP_HUNTING && in.down[K_AIM] && aimW > .8f && reloadT < 0 && sinceShot > .45f && ground ? 1 : 0, 14, dt);
  if ((scope > .5f) != glassed) {  // the eye sits lower than the camera: it is turned so that the glass shows what the cross hairs did
    glassed = !glassed;
    const vec3 e = aimAt - eye;
    if (glassed) glassTilt = clampf(atan2f(-e.y, std::max(1.f, len(flat(e)))) - mcam.pitch, -.6f, .6f);
    mcam.pitch = clampf(mcam.pitch + (glassed ? glassTilt : -glassTilt), -1.15f, 1.25f);
  }
  if (!isAimed(w) && !quick && aiming && lockNpc < 0 && lockZom < 0 && !mouse && !q && cock <= 0 && tossT < 0) aiming = false;

  throwing(in, dt, free);
  if (in.hit[K_RESET] || (wantLoad && sinceShot >= arsenal.rate(w))) wantLoad = false, reload();
  if (w == WP_CHAINSAW) saw(dt, sawing && reloadT < 0 && drawT <= 0 && !quick);
  if (w == WP_MINIGUN) {  // it has to run first
    const bool turn_ = free && reloadT < 0 && (pull || in.down[K_AIM]) && hero.mag[w] > 0;
    spinV += clampf((turn_ ? 1.f : 0.f) - spinV, -dt / 1.5f, dt / .62f);
    arm.turn = wrapPi(arm.turn + spinV * 34 * dt);
    if (spinV > .06f && (hum -= dt) <= 0) snd.play(SX_SPIN, .20f + .25f * spinV, 0, .35f + .65f * spinV), hum = .20f / (.5f + .5f * spinV);
  } else if (w == WP_FLAMER || w == WP_MOLOTOV || quick)
    arm.turn = fmodf(clock * 3, TAU * 40);
  else if (w == WP_MAGNUM || w == WP_LAUNCHER) {  // one chamber on with every shot
    const float want = (hero.mag[w] % 6) * -TAU / 6;
    arm.turn = wrapPi(arm.turn + wrapPi(want - arm.turn) * (1 - expf(-22 * dt)));
  }
  const bool ready = spec.shot != WS_BULLET || w != WP_MINIGUN || spinV > .93f;
  if (fire && free && drawT <= 0 && ready) {
    if (reloadT >= 0) {
      if (spec.load == WL_SINGLE && hero.mag[w] > 0 && tap) reloadT = -1;  // enough of that
    } else if (fireT <= 0) {
      if (hero.mag[w] > 0)
        shoot();
      else if (hero.ammo[w] > 0)
        reload();
      else if (tap || sinceShot > .5f) {
        snd.play(SX_CLICK, .5f);
        sinceShot = .1f;
        fireT = .35f;
      }
    }
  }
  if (WEAPON[w].mag && hero.mag[w] <= 0 && hero.ammo[w] > 0 && sinceShot > .22f && fireT <= 0 && drawT <= 0 && free && cock <= 0 && tossT < 0) reload();
  if (cock > 0 || tossT >= 0) reloadT = -1;
  if (spent && (w == WP_SHOTGUN || w == WP_HUNTING)) {  // the empty one comes out while he works it
    const float at = w == WP_SHOTGUN ? .30f : .42f, was = sinceShot - dt;
    if (was < at - .08f && sinceShot >= at - .08f) snd.play(w == WP_SHOTGUN ? SX_PUMP : SX_BOLT, .6f);
    if (was < at + .12f && sinceShot >= at + .12f) eject(w == WP_SHOTGUN ? Brass::SHELL_12 : Brass::CASE_L), spent = false;
  }
  reloading(dt);
  recoil(dt);

  // the parts that move
  const float s = sinceShot;
  arm.reload = reloadT >= 0 ? sat(reloadT / reloadD) : -1;
  arm.work = w == WP_SHOTGUN   ? smooth(.24f, .40f, s) * smooth(.66f, .48f, s)
             : w == WP_HUNTING ? smooth(.36f, .66f, s) * smooth(1.10f, .80f, s)
             : w == WP_CHAINSAW ? spinV
                               : sat(1 - s / .085f);
  arm.glow = w == WP_ROCKET ? (hero.mag[w] > 0 || (reloadT >= 0 && reloadT / reloadD > .45f) ? 1.f : 0.f)
             : w == WP_ARC  ? damp(arm.glow, s < .16f ? 1.f : pull && hero.mag[w] > 0 ? .4f : 0.f, s < .16f ? 14 : 2.5f, dt)
                            : 0;

  bool hitK = isMelee(w) && w != WP_CHAINSAW && !quick && cock <= 0 && tossT < 0 && (in.hit[K_KICK] || in.hit[K_FIRE]), hitL = in.hit[K_HEEL] && cock <= 0 && tossT < 0;
  if (act == A_HIT) {
    if (hitK) queued = true;
    if (!struck && actT > clipHit) {
      struck = true;
      blow();
    }
    if (actT > actD * .72f && queued && clip != &CL_KICK) {
      queued = false;
      swing(false);
    } else if (actT > actD) {
      go(A_MOVE, 0, .18f);
      combo = 0;
      blade = false;
    }
  } else if ((hitK || hitL) && (act == A_MOVE || (act == A_LAND && actT > .1f)) && ground && drawT <= .1f) {
    queued = false;
    swing(hitL);
  }
}
