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
#include "destruction/destruction.h"
#include "weapons/hold.h"
#include "weapons/projectiles.h"
#include "zombies/zombies.h"

// ---- fists, bat and guns ----------------------------------------------------
vec3 Player::chestOf(int i) const {
  const auto &n = life.npc[i];
  if (i < NPC_N && n.rag >= 0) return life.rag[n.rag].p[J_CHEST];
  if (i >= NPC_N && police.a[i - NPC_N].rag >= 0) return police.rag[police.a[i - NPC_N].rag].p[J_CHEST];
  return n.p + vec3{0, n.rag >= 0 ? .25f : 1.15f, 0};
}

// The person, one of the dead or a vehicle nearest to a direction, in this order of interest. Returns false when there is nobody.
bool Player::pick(vec3 o, vec3 d, float range, float cone, int &npc, int &car, int &zom) const {
  float best = 1e9f;
  npc = car = zom = -1;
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
  if (const int z = zombies.nearest(o, range, d, cone); z >= 0) {
    const vec3 e = zombies.at(z) - o;
    const float l = len(e), s = l * .04f + (1 - dot(e / std::max(l, .01f), d)) * 4 - .5f;
    if (s < best && W.clear(o, zombies.at(z))) {
      zom = z;
      npc = -1;
      return true;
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

void Player::swing(bool leg) {
  static const Clip *seq[] = {&CL_JAB, &CL_CROSS, &CL_HOOK};
  static const float at[] = {.08f, .125f, .19f};
  if (act != A_HIT) combo = 0;
  int n = -1, c = -1, z = -1;
  if (lockNpc >= 0)
    n = lockNpc;
  else if (lockZom >= 0)
    z = lockZom;
  else
    pick(hero.p + vec3{0, 1.3f, 0}, yawDir(hero.yaw), 2.6f, .1f, n, c, z);
  lungeV = 1.0f;
  const int w = hero.weapon;
  blade = !leg && (w == WP_AXE || w == WP_MACHETE);
  if (n >= 0 || z >= 0) {
    vec3 d = flat((n >= 0 ? life.npc[n].p : zombies.at(z)) - hero.p);
    float l = len(d);
    if (l < 3.2f && l > .05f) {
      hero.yaw = atan2f(d.z, d.x);
      lungeV = clampf((l - (leg ? 1.0f : blade ? 1.15f : .75f)) * 7, 0, 5);
    }
  }
  float D = 0;
  if (leg) {
    clip = &CL_KICK;
    clipHit = .20f;
  } else if (blade) {
    clip = &CL_BAT;  // legs and hips; the arms follow the weapon, see weapons/hold
    D = arsenal.rate(w);
    clipHit = D * swingHit(w);
    combo++;
  } else if (w == WP_BAT) {
    clip = &CL_BAT;
    clipHit = .24f;
  } else {
    clip = seq[combo % 3];
    clipHit = at[combo % 3];
    combo++;
  }
  go(A_HIT, D > 0 ? D : clip->len(), .07f);
  struck = false;
  snd.play(SX_SWING, .4f, 0, leg ? .8f : w == WP_AXE ? .55f : w == WP_MACHETE ? 1.35f : w == WP_BAT ? .7f : 1.1f);
}

// Everything an edge or a boot goes through on its way: several people at once, the dead, a car, the furniture. Returns how many bodies.
int Player::sweep(vec3 o, vec3 f, float reach, float arc, float dmg, float push, float force, int most, int w) {
  int hits = 0;
  const float low = cosf(std::min(arc, 1.5f));
  for (int i = 0; i < NPC_ALL && hits < most; i++) {
    auto &n = life.npc[i];
    if (!n.on) continue;
    const vec3 d = n.p - hero.p;
    const float l = len(flat(d));
    if (l > reach + .25f || fabsf(d.y) > 1.2f || (l > .35f && dot(norm(flat(d)), f) < low)) continue;
    const bool down = n.rag >= 0;
    const vec3 at = down ? chestOf(i) : n.p + vec3{0, std::min(1.45f, o.y - n.p.y + .1f), 0};
    if (!W.clear(o, at)) continue;
    life.hit(i, at, f * push + vec3{0, push * .22f, 0}, dmg);
    gEvents.push(EV_PUNCH, at, push, i, 0);
    gEvents.push(EV_PED_HIT, at, push, i, 0);
    marked(false, false);
    hits++;
  }
  int dead[16];
  const int n = deadNear(o, f, reach + .3f, arc, dead, std::min(16, most - hits));
  for (int i = 0; i < n; i++) {
    const vec3 at = zombies.at(dead[i]), to = norm(at - o);
    const ZomHit z = zombies.ray(o, to, reach + .6f);
    const bool own = z.i == dead[i];
    const bool ended = zombies.hit(dead[i], own ? z.part : r.chance(.3f) ? ZP_HEAD : ZP_CHEST, own ? z.p : at, f * push + vec3{0, push * .2f, 0}, dmg, w, 0);
    marked(own && z.part == ZP_HEAD, ended);
    hits++;
  }
  if (hits) return hits;
  int c = -1;
  float t = carsRay(o, f, reach, &c);
  if (c >= 0) {
    const vec3 at = o + f * t;
    cars.hurt(c, at, f, .006f + .01f * force, 0);
    snd.play(SX_THUD, .7f, 0, force > 2 ? 1.2f : 1);
    gEvents.push(EV_PUNCH, at, 1, -1, 0);
    return -1;
  }
  int sol = -1;
  t = W.ray(o, f, reach, true, &sol);
  if (t >= reach) {  // lower things: bins, hydrants, barricades
    const vec3 d = norm(f - vec3{0, .55f, 0});
    if (const float u = W.ray(o, d, reach + .3f, true, &sol); u < reach + .3f) {
      wreckage.hit(o + d * u, d, force, sol, 0);
      return -2;
    }
    return 0;
  }
  wreckage.hit(o + f * t, f, force, sol, 0);
  return -2;
}

void Player::blow() {  // the moment a fist, boot, bat or edge arrives
  const bool leg = clip == &CL_KICK, bat = !leg && hero.weapon == WP_BAT;
  const int w = leg ? (int)WP_FISTS : hero.weapon;
  const vec3 f = yawDir(hero.yaw), o = hero.p + vec3{0, leg ? .95f : 1.3f, 0};
  const float reach = leg ? 1.25f : isMelee(w) ? WEAPON[w].reach : WEAPON[WP_FISTS].reach, arc = leg ? 1.25f : WEAPON[isMelee(w) ? w : WP_FISTS].arc;
  const float push = w == WP_AXE ? 6.2f : blade ? 3.6f : bat ? 5.5f : leg ? 4.4f : clip == &CL_HOOK ? 4.2f : 1.6f;
  const float dmg = leg ? .3f : isMelee(w) ? arsenal.damage(w) : .15f;
  const float force = leg ? 1.2f : isMelee(w) ? WEAPON[w].force : .4f;
  const int n = sweep(o, f, reach, arc, dmg, push, force, blade || bat ? 5 : 1, w);
  if (n > 0) {
    if (blade)
      snd.play(SX_CHOP, .8f, 0, w == WP_AXE ? .85f : 1.15f);
    else
      snd.play(SX_PUNCH, .8f, 0, bat ? .8f : 1);
    shake = std::max(shake, w == WP_AXE ? .16f : .10f);
  } else if (n == -1)
    shake = std::max(shake, .08f);
  else if (n == -2) {
    snd.play(SX_THUD, .4f, 0, 1.4f);
    if (blade) {
      snd.play(SX_RICO, .25f, 0, .7f);
      fx.sparks(o + f * reach * .8f, f * -2.f, 5);
    }
    gEvents.push(EV_PUNCH, o, .5f, -1, 0);
    shake = std::max(shake, .06f);
  }
  zombies.noise(hero.p, WEAPON[w].noise);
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
// Goes past people on the shooter's own side, who know to keep out of the line of fire. w: what it came from, -1 for an ordinary bullet; pierce: how many
// bodies it goes through before it stays in one.
float Player::bullet(vec3 o, vec3 d, float range, float dmg, int by, int self, int w, int pierce) {
  int pass[8], n = 0;
  float gone = 0;
  const float force = w >= 0 ? WEAPON[w].force : dmg * 3;
  const vec3 o0 = o;
  Struck h;
  for (;;) {
    h = strike(o, d, range - gone, by, self, pass, n);
    if (h.hero) {
      hero.hurt(dmg * .3f);
      shake = std::max(shake, .25f);
      break;
    }
    if (h.npc >= 0) {
      const float k = dmg * (h.head && by == 0 ? 1.8f : 1.f);
      life.hit(h.npc, h.p, d * (2.5f + k * 8) + vec3{0, .6f, 0}, k);
      gEvents.push(EV_PED_HIT, h.p, 6, h.npc, by);
      noiseAt(SX_PUNCH, h.p, .5f, .8f);
      if (by == 0) marked(h.head, false);
    } else if (h.zom >= 0) {
      const bool ended = zombies.hit(h.zom, h.part, h.p, d * (1.2f + 3.2f * dmg), dmg, w, by);
      noiseAt(SX_PUNCH, h.p, .4f, .7f);
      if (by == 0) marked(h.head, ended);
    }
    if ((h.npc < 0 && h.zom < 0) || n >= pierce || n >= 8) break;
    pass[n++] = h.npc >= 0 ? h.npc : 1000 + h.zom;
    dmg *= .75f;
    gone += h.t + .02f;
    o = h.p + d * .02f;
    if (gone >= range) break;
  }
  const float t = gone + h.t, L = std::max(1.f, t);
  if (w != WP_FISTS) fx.add(o0 + d * .6f, d * 260, std::min(L / 260, .3f), .0045f, .003f, {8, 6, 3}, .9f, Fx::SPARK, 0);
  const vec3 at = h.p;
  if (h.car >= 0) {
    cars.hurt(h.car, at, d, dmg * .09f, by);
    if (by == 0) softSpot(h.car, at, d);
    fx.sparks(at, d * -3, 7);
    noiseAt(SX_RICO, at, .35f, r.r(.9f, 1.2f));
  } else if (h.land) {
    const bool hard = h.sol >= 0 && W.sol[h.sol].surf == SF_METAL;
    if (hard)
      fx.sparks(at, d * -4, 9);
    else
      fx.burst(at - d * .05f, d * -.8f, 6, .8f, {.62f, .58f, .52f}, .35f, .06f, Fx::VAPOUR, .2f, .6f);
    noiseAt(SX_RICO, at, .26f, r.r(.9f, 1.3f));
    wreckage.hit(at, d, force, h.sol, by);
  }
  return t;
}
