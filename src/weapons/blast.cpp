// GRIDLOCK '02 - see blast.h
#include "blast.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "../destruction/destruction.h"
#include "../zombies/zombies.h"
#include "audio/audio.h"
#include "audio/synth.h"
#include "core/random.h"
#include "game/snapshot.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "physics/debris.h"
#include "player/player.h"
#include "player/player_step.h"
#include "render/fx.h"
#include "vehicles/car_solid.h"
#include "vehicles/garage.h"
#include "weapons/projectiles.h"
#include "world/events.h"
#include "world/world.h"

// How much of it arrives: all in the open, a third behind something solid.
static float open(vec3 p, vec3 q) { return W.clear(p + vec3{0, .35f, 0}, q) || W.clear(p + vec3{0, 1.3f, 0}, q) ? 1.f : .3f; }

void blastWave(vec3 p, float radius, float power, int by) {
  zombies.blast(p, radius, power, by);
  wreckage.blast(p, radius, power, by);
  zombies.noise(p, 60 + 70 * power);
  shots.wave(p, power);
  const float d = len(p - hero.p);
  player.shake = std::max(player.shake, std::min(1.1f, .4f + .6f * power) * sat(1 - d / (28 + 26 * power)));
}

static void cars_(vec3 p, float radius, float power, int by, Rng &r) {
  for (auto &c : cars.v) {
    if (!c.on || !carNear(c, p, radius)) continue;
    const vec3 m = c.at({0, c.s().cy, 0});
    vec3 l = c.local(p);
    const vec3 h = c.s().half;
    l = {clampf(l.x, -h.x, h.x), clampf(l.y, c.s().cy - h.y, c.s().cy + h.y), clampf(l.z, -h.z, h.z)};
    const vec3 at = c.at(l);  // the nearest part of it
    const float d = len(at - p);
    if (d > radius) continue;
    const float k = (1 - d / radius) * power * (W.clear(p + vec3{0, .5f, 0}, m + vec3{0, .3f, 0}) ? 1 : .35f), light = std::min(1.f, 1600 / c.s().mass);
    const vec3 n = norm(m - p + vec3{0, .6f + .2f * d, 0});
    if (c.mode != VM_SIM) {
      c.mode = VM_SIM;
      c.lane = -1;
    }
    c.idle = 0;
    c.v += n * (9.5f * std::min(1.6f, k) * light);
    c.w += cross(vec3{0, 1, 0}, n) * (2.4f * k * light) + r.dir() * (1.1f * k);
    if (c.wrecked) continue;
    if (k > .95f && c.health < .75f && d < 1.6f)
      c.fireT = 7.1f, c.health = 0, c.blame = by;  // right under it: goes up with the next tick or two
    else
      cars.hurt(c.id, at, norm(at - p + vec3{0, .01f, 0}), .72f * k, by);
    if (c.health <= 0) c.fireT = std::max(c.fireT, r.r(4.2f, 6.4f));
  }
}

void blast(vec3 p, float radius, float power, int by, float fire) {
  static Rng r(4711);
  static int deep = 0;
  if (deep > 3) return;  // a chain that long has made its point
  deep++;
  if (hero.mode != PM_CAR && !hero.dead) {
    const vec3 q = hero.p + vec3{0, .9f, 0}, d = q - p;
    const float l = len(d);
    if (l < radius) {
      const float k = (1 - l / radius) * open(p, q) * power;
      hero.hurt(k * 1.05f);
      if (k > .22f) player.thrown(norm(d + vec3{0, .2f, 0}) * (3.5f + 8.5f * std::min(k, 1.5f)) + vec3{0, 2.6f * k, 0}, r.dir() * 5);
    }
  } else if (hero.riding() && len(hero.p - p) < radius * .6f)
    hero.hurt((1 - len(hero.p - p) / (radius * .6f)) * .5f * power);
  for (int i = 0; i < NPC_ALL; i++) {
    if (!life.npc[i].on) continue;
    const vec3 q = player.chestOf(i), d = q - p;
    const float l = len(d);
    if (l > radius) continue;
    const float k = (1 - l / radius) * open(p, q) * power;
    life.hit(i, q - vec3{0, .3f, 0}, norm(d) * (3 + 11 * k) + vec3{0, 2 + 4 * k, 0}, k * 1.7f);
  }
  cars_(p, radius, power, by, r);
  gEvents.push(EV_EXPLODE, p, power, WHO_BLAST, by);
  const bool big = power >= 1;
  fx.explode(p + vec3{0, .3f, 0}, big ? .62f + .38f * power : .38f + .4f * power);
  noiseAt(big ? SX_BOOM : SX_BLAST, p, 1.2f, r.r(.92f, 1.06f) * (big ? 1.f : 1.12f - .15f * power));
  if (big) noiseAt(SX_BLAST, p, .8f, r.r(.7f, .8f));
  blastWave(p, radius, power, by);
  if (fire > 0) shots.ignite(p, radius * .45f, fire, by, true);
  deep--;
}
