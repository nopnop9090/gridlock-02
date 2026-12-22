// GRIDLOCK '02 - the player: fists, bat and guns

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "world/solids.h"
#include "world/world.h"
#include "world/events.h"
#include "people/skeleton.h"
#include "people/poses.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "render/fx.h"
#include "vehicles/car_solid.h"
#include "people/ragdoll.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "physics/debris.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "police/police.h"
#include "player/player.h"

// ---- fists, bat and guns ----------------------------------------------------
vec3 Player::chestOf(int i) const {
  const auto &n = life.npc[i];
  if (i < NPC_N && n.rag >= 0) return life.rag[n.rag].p[J_CHEST];
  if (i >= NPC_N && police.a[i - NPC_N].rag >= 0) return police.rag[police.a[i - NPC_N].rag].p[J_CHEST];
  return n.p + vec3{0, n.rag >= 0 ? .25f : 1.15f, 0};
}

// The person or vehicle nearest to a direction, preferring people. Returns false when there is nobody.
bool Player::pick(vec3 o, vec3 d, float range, float cone, int &npc, int &car) const {
  float best = 1e9f;
  npc = car = -1;
  for (int i = 0; i < NPC_ALL; i++) {
    if (!life.npc[i].on || life.npc[i].rag >= 0) continue;
    vec3 e = chestOf(i) - o;
    float l = len(e);
    if (l > range || l < .1f) continue;
    float c = dot(e / l, d);
    if (c < cone || !W.clear(o, chestOf(i))) continue;
    float s = l * .04f + (1 - c) * 4;
    if (s < best) {
      best = s;
      npc = i;
    }
  }
  if (npc < 0)
    for (auto &c : cars.v) {
      if (!c.on || c.id == hero.veh) continue;
      vec3 e = c.at({0, c.s().cy, 0}) - o;
      float l = len(e);
      if (l > range) continue;
      float q = dot(e / l, d);
      if (q < cone) continue;
      float s = l * .04f + (1 - q) * 4;
      if (s < best) {
        best = s;
        car = c.id;
      }
    }
  return npc >= 0 || car >= 0;
}

void Player::arms(const Input &in, float dt) {
  for (int k = 0; k < WC_N; k++)
    if (in.hit[K_1 + k]) {
      const int w = arsenal.inClass((WeaponClass)k, hero.weapon);
      if (w >= 0 && w != hero.weapon) hero.weapon = w, snd.play(isGun(w) ? SX_RELOAD : SX_CATCH, .5f);
    }
  fireT -= dt;
  holdT = std::max(0.f, holdT - dt);
  flashT = std::max(0.f, flashT - dt);
  kick = damp(kick, 0, 14, dt);
  const bool free = act == A_MOVE || act == A_AIR;
  vec3 eye = hero.p + vec3{0, 1.45f, 0};
  if (in.hit[K_Q]) {
    int n0 = lockNpc;
    if (!pick(eye, norm(flat(hero.look)), 42, .55f, lockNpc, lockCar)) pick(eye, yawDir(hero.yaw), 42, .2f, lockNpc, lockCar);
    if (lockNpc >= 0 && lockNpc == n0) pick(eye, yawDir(hero.yaw), 42, .55f, lockNpc, lockCar);
  }
  bool q = in.down[K_Q], mouse = in.down[K_AIM] || (in.down[K_FIRE] && gunOut());
  if (!q || (lockNpc >= 0 && (!life.npc[lockNpc].on || len(chestOf(lockNpc) - eye) > 55)) || (lockCar >= 0 && !cars.v[lockCar].on)) lockNpc = lockCar = -1;
  if (int a, b; lockNpc >= NPC_N && life.npc[lockNpc].rag >= 0 && pick(eye, aimDir, 42, .55f, a, b) && a >= NPC_N)
    lockNpc = a;  // one policeman down: on to the next
  bool fire = gunOut() && ((hero.weapon == WP_SMG ? in.down[K_KICK] || in.down[K_FIRE] : in.hit[K_KICK] || in.hit[K_FIRE]));
  aiming = free && (q || mouse || (gunOut() && (holdT > 0 || fire)));
  if (aiming) {
    vec3 at;
    if (lockNpc >= 0)
      at = chestOf(lockNpc);
    else if (lockCar >= 0)
      at = cars.v[lockCar].at({0, cars.v[lockCar].s().cy, 0});
    else if (mouse) {
      float t = W.ray(camEye + hero.look * 2.2f, hero.look, 120);
      int c = -1;
      t = carsRay(camEye + hero.look * 2.2f, hero.look, t, &c);
      at = camEye + hero.look * (t + 2.2f);
      if (dot(at - eye, hero.look) < 2) at = eye + hero.look * 20;
    } else {
      int n, c;
      vec3 f = q ? norm(flat(hero.look)) : yawDir(hero.yaw);
      at = eye + f * 30 - vec3{0, .1f, 0};
      if (fire && pick(eye, f, 30, .91f, n, c))
        at = n >= 0 ? chestOf(n) : cars.v[c].at({0, cars.v[c].s().cy, 0});
      else if (holdT > 0 && !q)
        at = aimAt;
    }
    aimAt = at;
    aimDir = norm(damp(aimDir, norm(at - eye), aimW < .1f ? 60 : 22, dt));
  }
  aimW = damp(aimW, aiming ? 1 : 0, aiming ? 16 : 9, dt);
  hero.aim = aimW;
  if (!gunOut() && aiming && lockNpc < 0 && !mouse && !q) aiming = false;
  if (fire && free && fireT <= 0) {
    if (arsenal.rounds(hero.weapon) <= 0) {
      snd.play(SX_CLICK, .5f);
      fireT = .35f;
    } else
      shoot();
  }
  bool hitK = !gunOut() && (in.hit[K_KICK] || in.hit[K_FIRE]), hitL = in.hit[K_HEEL];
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
    }
  } else if ((hitK || hitL) && (act == A_MOVE || (act == A_LAND && actT > .1f)) && ground) {
    queued = false;
    swing(hitL);
  }
}

void Player::swing(bool leg) {
  static const Clip *seq[] = {&CL_JAB, &CL_CROSS, &CL_HOOK};
  static const float at[] = {.08f, .125f, .19f};
  if (act != A_HIT) combo = 0;
  int n, c;
  if (lockNpc >= 0)
    n = lockNpc;
  else
    pick(hero.p + vec3{0, 1.3f, 0}, yawDir(hero.yaw), 2.6f, .1f, n, c);
  lungeV = 1.0f;
  if (n >= 0) {
    vec3 d = flat(life.npc[n].p - hero.p);
    float l = len(d);
    if (l < 3 && l > .05f) {
      hero.yaw = atan2f(d.z, d.x);
      lungeV = clampf((l - (leg ? 1.0f : .75f)) * 7, 0, 5);
    }
  }
  if (leg) {
    clip = &CL_KICK;
    clipHit = .20f;
  } else if (hero.weapon == WP_BAT) {
    clip = &CL_BAT;
    clipHit = .24f;
  } else {
    clip = seq[combo % 3];
    clipHit = at[combo % 3];
    combo++;
  }
  go(A_HIT, clip->len(), .07f);
  struck = false;
  snd.play(SX_SWING, .4f, 0, leg ? .8f : hero.weapon == WP_BAT ? .7f : 1.1f);
}

void Player::blow() {  // the moment a fist, boot or bat arrives
  bool bat = clip == &CL_BAT, leg = clip == &CL_KICK;
  vec3 f = yawDir(hero.yaw), o = hero.p + vec3{0, leg ? .95f : 1.3f, 0};
  float reach = bat ? 1.55f : leg ? 1.25f : 1.05f;
  int bi = -1;
  float bd = reach + .2f;
  for (int i = 0; i < NPC_ALL; i++) {
    auto &n = life.npc[i];
    if (!n.on) continue;
    vec3 d = n.p - hero.p;
    float l = len(flat(d));
    if (l < bd && fabsf(d.y) < 1.2f && dot(norm(flat(d)), f) > .3f) {
      bd = l;
      bi = i;
    }
  }
  if (bi >= 0) {
    bool down = life.npc[bi].rag >= 0;
    vec3 at = down ? chestOf(bi) : life.npc[bi].p + vec3{0, leg ? 1.0f : 1.4f, 0};
    float k = bat ? 5.5f : leg ? 4.4f : clip == &CL_HOOK ? 4.2f : 1.6f;
    life.hit(bi, at, f * k + vec3{0, k * .22f, 0}, bat ? .5f : leg ? .3f : .15f);
    gEvents.push(EV_PUNCH, at, k, bi, 0);
    gEvents.push(EV_PED_HIT, at, k, bi, 0);
    snd.play(SX_PUNCH, .8f, 0, bat ? .8f : 1);
    shake = std::max(shake, .10f);
    return;
  }
  int c = -1;
  float t = carsRay(o, f, reach, &c);
  if (c >= 0) {
    cars.hurt(c, o + f * t, f, bat ? .03f : .008f, 0);
    snd.play(SX_THUD, .7f, 0, bat ? 1.2f : 1);
    gEvents.push(EV_PUNCH, o + f * t, 1, -1, 0);
    shake = std::max(shake, .08f);
    return;
  }
  if (W.ray(o, f, reach, true) < reach) {
    snd.play(SX_THUD, .4f, 0, 1.4f);
    gEvents.push(EV_PUNCH, o, .5f, -1, 0);
  }
}

void Player::shoot() {
  bool smg = hero.weapon == WP_SMG;
  if (hero.mag[hero.weapon] > 0) hero.mag[hero.weapon]--; else hero.ammo[hero.weapon]--;
  fireT = smg ? .085f : .20f;
  holdT = 1.1f;
  kick = 1;
  flashT = .045f;
  vec3 m = muzzle(), d = norm(aimAt - m);
  if (dot(d, aimDir) < .5f) d = aimDir;
  float sp = (smg ? .022f : .007f) * (len(hv) > 1 ? 1.8f : 1);
  d = norm(d + r.dir() * sp);
  snd.play(smg ? SX_SMG : SX_SHOT, .8f, 0, r.r(.96f, 1.04f));
  fx.flash(m, d);
  gEvents.push(EV_SHOT, m, 1, -1, 0);
  shake = std::max(shake, smg ? .05f : .09f);
  bullet(m, d, 90, smg ? .22f : .35f, 0, -1);
}

// What a bullet of his finds on a car besides sheet metal: a tyre, or the tank behind the back wheels, which does not take many.
void Player::softSpot(int i, vec3 at, vec3 d) {
  Vehicle &c = cars.v[i];
  const VehSpec &s = c.s();
  if (s.cls != VC_CAR || c.wrecked) return;
  for (int w = 0; w < 4; w++) {
    const vec3 h = c.at(wheelHub(c.kind, w, .4f, nullptr)) - at;
    if (len(h - d * clampf(dot(h, d), 0, .5f)) < s.wheelR * .95f) {
      police.puncture(i, w);
      return;
    }
  }
  const vec3 l = c.local(at);
  if (l.x > s.axR - s.wheelR * .8f || l.y > s.cy + .12f) return;
  c.health = std::max(0.f, c.health - .28f);
  fx.sparks(at, d * -5.f, 14);
  fx.fire(at, d * -1.f + vec3{0, 1.2f, 0}, .5f, .5f);
  if (c.health <= 0) c.fireT = std::max(c.fireT, 4.6f);
}

// One bullet from anybody's gun. by is a DriverKind (0 the player), self the pedestrian who fired it, or -1. Returns how far it went.
// Goes past people on the shooter's own side, who know to keep out of the line of fire.
float Player::bullet(vec3 o, vec3 d, float range, float dmg, int by, int self) {
  int sol = -1, car = -1, npc = -1;
  float t = W.sight(o, d, range, true);
  t = std::min(t, W.ray(o, d, t, true, &sol));
  int c = -1;
  float u = carsRay(o, d, t, &c);
  if (c >= 0) {
    t = u;
    car = c;
  }
  auto person = [&](vec3 p, float h) {
    float a = d.x * d.x + d.z * d.z, x = o.x - p.x, z = o.z - p.z, b = x * d.x + z * d.z, q = b * b - a * (x * x + z * z - .27f * .27f);
    if (a < 1e-6f || q < 0) return 1e9f;
    float s = (-b - sqrtf(q)) / a, y = o.y + d.y * s;
    return s > 0 && y > p.y && y < p.y + h ? s : 1e9f;
  };
  for (int i = 0; i < NPC_ALL; i++)
    if (life.npc[i].on && i != self && !(i >= NPC_N && (by == DR_COP || by == DR_GANG) && (police.a[i - NPC_N].role == AR_THUG) == (by == DR_GANG))) {
      float s = person(life.npc[i].p, life.npc[i].rag >= 0 ? .45f : 1.8f);
      if (s < t) {
        t = s;
        npc = i;
        car = -1;
      }
    }
  bool me = by != 0 && hero.mode != PM_CAR && person(hero.p, hero.mode == PM_RAGDOLL ? .5f : 1.8f) < t;
  if (me) {
    t = person(hero.p, 1.8f);
    if (t > 1e8f) t = 1;
    hero.hurt(dmg * .3f);
    shake = std::max(shake, .25f);
  }
  vec3 at = o + d * t;
  float L = std::max(1.f, t);
  fx.add(o + d * .6f, d * 260, std::min(L / 260, .3f), .0045f, .003f, {8, 6, 3}, .9f, Fx::SPARK, 0);
  if (me) return t;
  if (npc >= 0) {
    life.hit(npc, at, d * (2.5f + dmg * 8) + vec3{0, .6f, 0}, dmg);
    gEvents.push(EV_PED_HIT, at, 6, npc, by);
    noiseAt(SX_PUNCH, at, .5f, .8f);
  } else if (car >= 0) {
    cars.hurt(car, at, d, dmg * .09f, by);
    if (by == 0) softSpot(car, at, d);
    fx.sparks(at, d * -3, 7);
    noiseAt(SX_RICO, at, .35f, r.r(.9f, 1.2f));
  } else if (t < range - .1f) {
    bool hard = sol >= 0 && W.sol[sol].surf == SF_METAL;
    if (hard)
      fx.sparks(at, d * -4, 9);
    else
      fx.burst(at - d * .05f, d * -.8f, 6, .8f, {.62f, .58f, .52f}, .35f, .06f, Fx::VAPOUR, .2f, .6f);
    noiseAt(SX_RICO, at, .26f, r.r(.9f, 1.3f));
  }
  return t;
}
