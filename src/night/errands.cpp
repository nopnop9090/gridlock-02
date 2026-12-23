// GRIDLOCK '02 - see errands.h
#include "night/errands.h"

#include <algorithm>
#include <cmath>

#include "ai/streets.h"
#include "audio/audio.h"
#include "game/snapshot.h"
#include "map/roads.h"
#include "missions/missions.h"
#include "night/night.h"
#include "night/progress.h"
#include "night/words.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "places/beacons.h"
#include "render/fx.h"
#include "render/renderer.h"
#include "render/view.h"
#include "traffic/traffic.h"
#include "ui/dash.h"
#include "vehicles/garage.h"
#include "weapons/arsenal.h"
#include "world/events.h"
#include "zombies/zombies.h"

namespace {
struct Text {
  const char *task, *count, *meter;
  int want;
  float time;
  int cash, xp;
};
const Text TEXT[ER_N] = {{"PUT THEM DOWN BY THE HEAD", "HEADS", "", 8, 100, 120, 60},
                         {"FINISH THEM AT ARM'S LENGTH", "UP CLOSE", "", 7, 100, 140, 70},
                         {"BURN THEM", "BURNT", "", 12, 110, 160, 80},
                         {"RUN THEM OVER", "FLATTENED", "", 8, 110, 120, 60},
                         {"DO NOT GET BITTEN", "", "", 0, 50, 150, 75},
                         {"REACH THE RADIO VAN", "", "", 0, 100, 150, 70},
                         {"SWITCH THE GENERATOR ON", "", "GENERATOR", 0, 130, 220, 110},
                         {"SUPPLY DROP: FOLLOW THE RED SMOKE", "", "", 0, 110, 60, 60},
                         {"KEEP THE LAST BUS ALIVE", "", "BUS", 0, 60, 260, 130}};
}  // namespace

void Errands::init() {
  Mesh m;
  MB b(&m);
  b.st = S(0xc89a1e, M_PAINT, .5f);
  b.roundBox({0, .62f, 0}, {.72f, .42f, .42f}, .05f);
  b.st = S(0x22252a, M_METAL, .5f);
  for (float z : {-.36f, .36f}) {
    b.box({0, .12f, z}, {.85f, .05f, .05f});
    b.cyl({-.62f, .14f, z}, {-.62f, 1.2f, z}, .025f, .025f, 8);
    b.cyl({.62f, .14f, z}, {.62f, 1.2f, z}, .025f, .025f, 8);
    b.cyl({-.62f, 1.2f, z}, {.62f, 1.2f, z}, .025f, .025f, 8);
  }
  b.box({.2f, .66f, .43f}, {.34f, .24f, .02f});
  for (int i = 0; i < 6; i++) b.box({-.48f + i * .07f, .66f, .43f}, {.018f, .22f, .02f});
  b.cyl({-.55f, 1.02f, .1f}, {-.55f, 1.45f, .1f}, .05f, .05f, 10);
  // the mast with two lamps on it
  b.cyl({.5f, 1, 0}, {.5f, 3.7f, 0}, .035f, .028f, 8);
  b.box({.5f, 3.72f, 0}, {.04f, .04f, .62f});
  for (float z : {-.45f, .45f}) {
    b.st = S(0x22252a, M_METAL, .5f);
    b.box({.58f, 3.78f, z}, {.08f, .15f, .2f});
    b.st = S(0xf4f0dc, M_PLAIN, .2f);
    b.box({.665f, 3.78f, z}, {.008f, .12f, .17f});
  }
  generator.upload(m);
  m.clear();
  b.st = S(0x4a5a34, M_WOOD, .9f);
  b.box({0, .36f, 0}, {.62f, .34f, .42f});
  b.st = S(0x2f3a22, M_WOOD, .9f);
  for (float x : {-.5f, .5f}) b.box({x, .37f, 0}, {.06f, .37f, .45f});
  b.st = S(0xe9e2c8, M_PAINT, .8f);
  b.box({0, .36f, .425f}, {.22f, .12f, .006f});
  b.box({0, .706f, 0}, {.22f, .005f, .16f});
  crate.upload(m);
}

// Nobody owns the van or the bus any more: it goes when nobody looks, or every errand would cost the city a car for good.
static void leave(int car, uint32_t gen) {
  if (car >= 0 && cars.v[car].on && cars.v[car].gen == gen) traffic.stray.push_back({car, gen, gTime});
}

void Errands::clear() {
  if (cur >= 0) gDash.clearJob();
  leave(car, gen);
  for (auto &q : prop) q.t1 = std::min(q.t1, gTime + 20);
  cur = car = -1;
  pause = 16;
  done = 0;
}

// Somewhere near that he cannot see from here, on a lane or on a pavement.
bool Errands::spot(vec3 &q, float &yaw, bool road, float lo, float hi) {
  static std::vector<int> lane;
  lane.clear();
  if (road) gMap.around(hero.p, hi, lane);
  for (int t = 0; t < 40; t++) {
    vec3 d;
    if (road) {
      if (lane.empty()) return false;
      const int l = lane[r.i((int)lane.size())];
      if (gMap.lane[l].len < 24) continue;
      q = gMap.at(l, r.r(10, gMap.lane[l].len - 10), &d);
    } else {
      const float a = r.r(0, TAU), dist = r.r(lo, hi);
      const vec3 mid = hero.p + yawDir(a) * dist;
      int pick = -1, n = 0;
      life.net.near(mid, 40, [&](int i) {
        const auto &l = life.net.link[i];
        if ((l.kind == WalkNet::SIDE || l.kind == WalkNet::TOWN) && l.len > 10 && r.i(++n) == 0) pick = i;
      });
      if (pick < 0) continue;
      const auto &l = life.net.link[pick];
      d = l.d;
      q = l.p + l.d * r.r(4, l.len - 4);
    }
    const float D = len(flat(q - hero.p));
    if (D < lo || D > hi || fabsf(q.y - hero.p.y) > 7 || !tileReady(q)) continue;
    q = onLand(q + vec3{0, .4f, 0});
    if (!road && W.ray(q + vec3{-1, .5f, 0}, {1, 0, 0}, 2) < 2) continue;  // something stands there
    bool used = false;
    for (auto &c : cars.v) used |= c.on && len(flat(c.p - q)) < 7;
    if (used) continue;
    yaw = atan2f(d.z, d.x);
    return true;
  }
  return false;
}

bool Errands::begin(int k) {
  const Text &q = TEXT[k];
  float yaw = 0;
  car = -1;
  if (k == ER_VAN || k == ER_BUS) {
    if (!spot(p, yaw, true, k == ER_BUS ? 45.f : 110.f, k == ER_BUS ? 130.f : 210.f)) return false;
    car = cars.spawn(k == ER_BUS ? VK_BUS : VK_VAN, p, yaw);
    if (car < 0) return false;
    gen = cars.v[car].gen;
    cars.v[car].in.hand = true;
    cars.v[car].lights = VL_LEFT | VL_RIGHT;
  } else if (k == ER_GENERATOR || k == ER_DROP) {
    if (!spot(p, yaw, false, 80, 170)) return false;
    prop[1] = prop[0];
    prop[0] = {k == ER_DROP ? 2 : 1, p, yaw, gTime, 1e9f, 1e9f};
  }
  cur = last = k;
  count = 0;
  want = q.want;
  left = q.time;
  meter = k == ER_BUS ? 1.f : 0.f;
  honk = 2;
  snd.play(SX_TASK, .7f);
  if (k == ER_VAN) gDash.talk("RADIO", W_RADIO_NIGHT[r.i(W_RADIO_NIGHT_N)], 5);
  if (k == ER_CLEAN) progress.biteT = 99;
  return true;
}

void Errands::finish(bool won) {
  const Text &q = TEXT[cur];
  if (won) {
    const float k = 1 + .25f * std::min(done, 4);  // each one after the first pays a little more
    const int c = (int)(q.cash * k), x = (int)(q.xp * k);
    hero.cash += c;
    night.cash += c;
    night.xp += x;
    progress.jobs++;
    progress.earn(x);
    done++;
    gDash.say("DONE", fmt("$%d   +%d", c, x), 0x9fe04a, 2.6f);
    snd.play(SX_TILL, .5f);
  } else {
    gDash.hint(cur == ER_BUS ? "The last bus has gone dark" : "Too late. Something else will come up", 3.5f);
    snd.play(SX_POWERDOWN, .35f);
  }
  if (car >= 0 && cars.v[car].on && cars.v[car].gen == gen) cars.v[car].lights = 0;
  leave(car, gen);
  if (cur == ER_GENERATOR && won) prop[0].lit = gTime;
  if (cur == ER_DROP) prop[0].t1 = gTime + (won ? .1f : 6.f);
  gDash.clearJob();
  cur = car = -1;
  pause = r.r(14, 26);
}

void Errands::step(float dt) {
  if (missions.cur >= 0 || hero.dead) return;
  if (cur < 0) {
    if ((pause -= dt) > 0 || night.left < 45) return;
    pause = 4;
    for (int t = 0; t < 12; t++) {  // now something to fight, now something to go to
      const bool fight = last < 0 ? r.chance(.5f) : last > ER_CLEAN;
      const int k = fight ? r.i(ER_CLEAN + 1) : ER_VAN + r.i(ER_N - ER_VAN);
      if (k == last) continue;
      if (k == ER_FIRE && !arsenal.owned(WP_MOLOTOV) && !arsenal.owned(WP_FLAMER)) continue;
      if (k == ER_HEADS && hero.weapon == WP_FISTS) continue;
      if (k == ER_CAR && hero.veh < 0) continue;
      if (begin(k)) break;
    }
    return;
  }
  const Text &q = TEXT[cur];
  left -= dt;
  const float D = len(flat(p - hero.p));
  const bool there = cur >= ER_VAN;
  Vehicle *c = car >= 0 && cars.v[car].on && cars.v[car].gen == gen ? &cars.v[car] : nullptr;
  if (c) {
    if (c->id != hero.veh) c->lights = fmodf(gTime * 1.2f, 1.f) < .5f ? VL_LEFT | VL_RIGHT | VL_HEAD : VL_HEAD;
    p = c->p;
  } else if (cur == ER_VAN || cur == ER_BUS)
    return finish(false);
  gDash.task = q.task;
  gDash.timer = std::max(0.f, left);
  if (want) {
    gDash.countName = q.count;
    gDash.count = count;
    gDash.countMax = want;
  }
  if (there) {
    gDash.goalOn = true;
    gDash.goal = p;
    beacons.add(onLand(p + vec3{0, .4f, 0}), cur == ER_BUS ? 3.f : 1.6f, cur == ER_DROP ? 0xff4a3a : 0xffc030);
  }
  switch (cur) {
    case ER_CLEAN:
      if (progress.biteT < 1) {
        left = q.time;  // from the start
        progress.biteT = 99;
        gDash.hint("Bitten. The clock starts again", 2.5f);
        if (++count >= 3) return finish(false);
      }
      if (left <= 0) return finish(true);
      break;
    case ER_VAN:
      if (D < 7) {
        gDash.talk("RADIO", W_RADIO_NIGHT[r.i(W_RADIO_NIGHT_N)], 5);
        return finish(true);
      }
      break;
    case ER_GENERATOR: {
      gDash.meter = meter;
      gDash.meterName = q.meter;
      const bool at = D < 2.6f && hero.veh < 0;
      if (at) {
        if (meter < .02f) gDash.hint("Stay with it until it runs. They will hear it", .3f);
        meter += dt / 14;
        if ((grain -= dt) < 0) {
          grain = lerp(1.5f, .93f, meter);
          noiseAt(SX_GENERATOR, p + vec3{0, 1, 0}, .5f + .4f * meter, .6f + .4f * meter);
          fx.smoke(p + vec3{-.4f, 1.5f, 0}, {-.2f, .9f, 0}, .25f, .7f, 1.4f);
          zombies.noise(p, 45);
        }
      } else
        meter = std::max(0.f, meter - dt / 40);
      if (meter >= 1) return finish(true);
    } break;
    case ER_DROP:
      if ((grain -= dt) < 0) {
        grain = .11f;
        fx.burst(p + vec3{0, .75f, 0}, {.25f, 1.5f, .1f}, 1, .3f, {.95f, .10f, .06f}, .42f, 1.1f, Fx::VAPOUR, -.25f, 5);
      }
      if (D < 2 && hero.veh < 0) {
        progress.medkits = std::min(+Progress::MEDKITS, progress.medkits + 1);
        bool any = false;
        for (int w = 1; w < WP_N; w++)
          if (hero.has[w] && !isMelee(w)) any |= arsenal.box(w);
        gDash.hint(any ? "A medkit, and ammunition for everything you carry" : "A medkit", 4);
        snd.play(SX_RELOAD, .7f);
        return finish(true);
      }
      break;
    case ER_BUS: {
      gDash.meter = meter;
      gDash.meterName = q.meter;
      int near_ = 0;
      for (int i = 0; i < 2; i++) near_ += zombies.nearest(c->at({(i ? 3.5f : -3.5f), 1, 0}), 5) >= 0;
      meter -= dt * near_ * .035f;
      if ((honk -= dt) < 0) {
        honk = 6;
        noiseAt(SX_HORN, c->p + vec3{0, 1.5f, 0}, .7f, .8f);
        zombies.noise(c->p, 80);
      }
      if (meter <= 0) return finish(false);
      if (left <= 0) return finish(true);
    } break;
    default:
      break;
  }
  if (cur >= 0 && left <= 0) finish(false);
}

void Errands::killed(int, int weapon, bool head) {
  if (cur < 0 || cur > ER_CAR) return;
  const bool yes = cur == ER_HEADS ? head : cur == ER_CLOSE ? weapon >= 0 && isMelee(weapon) : cur == ER_FIRE ? weapon == WP_MOLOTOV || weapon == WP_FLAMER : weapon < 0;
  if (yes && ++count >= want) finish(true);
}

void Errands::draw(MB &, const Snap &s, const View &v) {
  for (auto &q : prop)
    if (q.what && s.t >= q.t0 && s.t < q.t1 && len2(q.p - v.eye) < 170 * 170) {
      R.inst(q.what == 1 ? &generator : &crate, mAt(q.p, q.yaw));
      if (q.what == 1 && s.t > q.lit) {
        const vec3 f = yawDir(q.yaw);
        const float k = s.t - q.lit < 1.2f ? (sinf(s.t * 61) > 0 ? 1.f : .1f) : 1;
        R.light(q.p + vec3{0, 3.7f, 0} + f * .8f, vec3{5.2f, 4.9f, 4.0f} * k, 26);
      }
      if (q.what == 2) R.light(q.p + vec3{0, 1.1f, 0}, vec3{2.6f, .22f, .12f} * (.8f + .2f * sinf(s.t * 23)), 9);
    }
}
