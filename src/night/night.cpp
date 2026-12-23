// GRIDLOCK '02 - see night.h
#include "night/night.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "ai/streets.h"
#include "audio/audio.h"
#include "destruction/destruction.h"
#include "game/snapshot.h"
#include "map/roads.h"
#include "missions/missions.h"
#include "night/atmosphere.h"
#include "night/clinics.h"
#include "night/depots.h"
#include "night/errands.h"
#include "night/progress.h"
#include "night/words.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "people/looks.h"
#include "places/beacons.h"
#include "places/places.h"
#include "player/player.h"
#include "player/player_step.h"
#include "police/police.h"
#include "render/fx.h"
#include "render/view.h"
#include "traffic/traffic.h"
#include "ui/dash.h"
#include "vehicles/garage.h"
#include "weapons/arsenal.h"
#include "world/events.h"
#include "zombies/zombies.h"

// ---- cars left standing where their drivers ran -------------------------------
// The traffic goes home, but a street without cars is no street. A handful always stand askew around the player, some with a door open and the hazard lights on;
// new ones are put down where nobody looks, and they go the same way in the morning.
namespace {
struct Leftover {
  int car = -1;
  uint32_t gen = 0;
  int look = 0;  // 0 dark, 1 hazard lights, 2 headlights on, 3 burning
  float at = 0;
};
std::vector<Leftover> leftovers;
Rng dice{1313};

Vehicle *of(const Leftover &q) { return q.car >= 0 && cars.v[q.car].on && cars.v[q.car].gen == q.gen ? &cars.v[q.car] : nullptr; }

int freeSlots() {
  int n = 0;
  for (auto &c : cars.v) n += !c.on;
  return n;
}

void abandon(int i) {  // the driver leaves it as it is
  Vehicle &c = cars.v[i];
  c.driver = DR_NONE;
  c.siren = false;
  c.in = VehCtl();
  c.in.hand = true;
  if (dice.chance(.6f)) c.door = dice.chance(.75f) ? 1.f : -1.f;
  leftovers.push_back({i, c.gen, dice.chance(.55f) ? 1 : dice.chance(.5f) ? 2 : 0, dice.r(0, 1)});
}

void strew() {
  if (leftovers.size() >= 17 || freeSlots() < 9) return;
  static std::vector<int> lane;
  lane.clear();
  gMap.around(hero.p, 125, lane);
  if (lane.empty()) return;
  const Lane &l = gMap.lane[lane[dice.i((int)lane.size())]];
  if (l.len < 24) return;
  vec3 d, p = gMap.at((int)(&l - gMap.lane.data()), dice.r(9, l.len - 9), &d);
  const float D = len(flat(p - hero.p));
  if (D < 32 || D > 135 || fabsf(p.y - hero.p.y) > 9 || !tileReady(p) || !unseen(p, 36)) return;
  p += vec3{-d.z, 0, d.x} * dice.r(-1.3f, 1.3f);
  for (auto &c : cars.v)
    if (c.on && len(flat(c.p - p)) < 6.5f) return;
  static const int K[] = {VK_SEDAN, VK_CAB, VK_CAB, VK_SEDAN, VK_SUV, VK_VAN, VK_COMPACT, VK_CAB, VK_POLICE, VK_VAN, VK_MUSCLE, VK_BUS};
  const int kind = K[dice.i(12)];
  const int i = cars.spawn(kind, onLand(p + vec3{0, .4f, 0}), atan2f(d.z, d.x) + dice.r(-.75f, .75f) * (kind == VK_BUS ? .5f : 1));
  if (i < 0) return;
  abandon(i);
  if (dice.chance(.10f) && kind != VK_BUS) leftovers.back().look = 3;
}

void leftoverStep(float dt, bool night_) {
  for (size_t k = 0; k < leftovers.size();) {
    Leftover &q = leftovers[k];
    Vehicle *c = of(q);
    const float D = c ? len(flat(c->p - hero.p)) : 0;
    if (!c || c->driver >= 0 || c->id == hero.veh || c->wrecked) {
      if (c && c->driver < 0 && c->id != hero.veh) traffic.stray.push_back({c->id, c->gen, gTime});
      q = leftovers.back();
      leftovers.pop_back();
      continue;
    }
    if (D > (night_ ? 165.f : 60.f) && unseen(c->p, 40)) {
      cars.remove(q.car);
      q = leftovers.back();
      leftovers.pop_back();
      continue;
    }
    if (D < 130) {
      if (night_ && q.look == 1) c->lights = fmodf(gTime * 1.15f + q.at, 1.f) < .5f ? VL_LEFT | VL_RIGHT : 0;
      if (night_ && q.look == 2) c->lights = VL_HEAD * (sinf(gTime * 5 + q.at * 40) > -.93f);
      if (q.look == 3 && night_ && D < 90 && dice.chance(11 * dt)) {
        const vec3 hood = c->at({c->s().half.x * .62f, c->s().cy + c->s().half.y * .35f, dice.r(-.4f, .4f)});
        fx.fire(hood, {dice.r(-.2f, .2f), dice.r(.8f, 1.8f), dice.r(-.2f, .2f)}, dice.r(.25f, .6f), dice.r(.35f, .7f));
        if (dice.chance(.30f)) fx.smoke(hood + vec3{0, .5f, 0}, {.3f, 1.6f, .1f}, .8f, .9f, 2.8f);
      }
      if (!night_ && c->lights) c->lights = 0;
    }
    k++;
  }
  static float t = 0;
  if (night_ && (t -= dt) < 0) {
    t = .12f;
    strew();
  }
}
}  // namespace

// ---- may it begin -------------------------------------------------------------
std::string Night::blocked() const {
  if (hero.dead || hero.busted) return "NOT WHILE YOU ARE DOWN";
  if (missions.cur >= 0 || missions.talking()) return "FINISH THE JOB FIRST";
  if (hero.heat > 0) return "LOSE THE POLICE FIRST";
  if (places.busy() || places.dark() > 0) return "IN A MOMENT";
  if (phase == NP_DAWN) return "LET THE SUN COME UP FIRST";
  return "";
}

bool Night::ask(NightWhy why) {
  if (on()) return false;
  const std::string w = blocked();
  if (w.empty()) {
    begin(why);
    return true;
  }
  if (why == NW_HAND) {
    gDash.hint(w == "IN A MOMENT" ? "In a moment" : "Zombie time has to wait: " + std::string(1, (char)(w[0])) + [&] {
      std::string s = w.substr(1);
      for (char &c : s) c = (char)tolower(c);
      return s;
    }(), 3);
    snd.play(SX_CLICK, .6f, 0, .6f);
  }
  return false;
}

void Night::keys(const Input &in, float dt) {
  if (in.hit[K_MEDKIT] || (in.hit[K_HORN] && !hero.riding())) progress.medkit();
  if (!in.down[K_NIGHT])
    hold = 0;
  else if (hold >= 0 && !on()) {
    if (hold == 0) snd.play(SX_THREAT, .5f);
    if ((hold += dt / 1.2f) >= 1) {
      hold = -1;  // once for each time it is pressed
      ask(NW_HAND);
    }
  }
}

// ---- phases -------------------------------------------------------------------
void Night::go(NightPhase p) {
  phase = p;
  t = 0;
  lines = 0;
}

void Night::begin(NightWhy why) {
  if (on()) return;
  go(NP_DUSK);
  total = left = LENGTH[length] * 60.f;
  kills = streak = best = heads = xp = bonus = 0;
  std::fill(std::begin(byKind), std::end(byKind), 0);
  cash = 0;
  card = streakT = 0;
  lost = false;
  rankWas = progress.rank;
  heat = std::min(.72f, .075f * nights);
  from = fmodf(gEnv.hour + 24, 24.f);
  way = fmodf(23.6f - from + 24, 24.f);
  if (way > 19) way = 0;  // it is past midnight already: dark enough
  surgeT = 38;
  sirenT = .4f;
  warned = 99;
  if (!lived && !progress.medkits) {  // the first time he has one on him, and learns what it is for
    progress.medkits = 1;
    gDash.hint("There is a medkit in your jacket. You do not remember putting it there. Press H to use it", 7);
  }
  lived = true;
  police.clear();
  errands.clear();
  atmosphere.start();
  gDash.big.clear();
  gDash.pinOn = false;
  snd.play(SX_ALERT, .8f);
  snd.play(SX_POWERDOWN, .9f);
  life.alarm(hero.p, 130, L_NIGHTFALL, 30);
  gDash.say("IT IS DARK", fmt("%d MINUTES UNTIL MORNING.  DO NOT SAY ITS NAME.", LENGTH[length]), 0xe5382a, 5);
  if (why == NW_TIMER) gDash.talk("RADIO", W_RADIO_BEGIN[r.i(W_RADIO_BEGIN_N)], 5);
}

void Night::end(NightWhy why) {
  if (!on()) return;
  errands.clear();
  lost = why == NW_DEATH;
  progress.dead += kills;
  progress.heads += heads;
  progress.bestStreak = std::max(progress.bestStreak, best);
  progress.bestNight = std::max(progress.bestNight, kills);
  streak = 0;
  left = 0;
  rearm();
  if (lost) {  // normal time is back when he opens his eyes
    progress.lost++;
    worn = true;
    gDash.big.clear();
    zombies.clear();
    wreckage.mend();
    go(NP_DAY);
    dark = dread = 0;
    gEnv.hour = 7.3f;
    card = .001f;
    atmosphere.stop();
    hush(0);
    return;
  }
  nights++;
  bonus = 150 + 75 * std::min(nights, 12) + 3 * kills;
  hero.cash += bonus;
  cash += bonus;
  xp += 60 + 10 * std::min(nights, 12);
  progress.earn(60 + 10 * std::min(nights, 12));
  go(NP_DAWN);
  gDash.big.clear();
  from = fmodf(gEnv.hour + 24, 24.f);
  way = fmodf(6.9f - from + 24, 24.f);
  zombies.crumble();
  snd.play(SX_DAWN, .9f);
}

void Night::died() {
  if (!on()) return;
  end(NW_DEATH);
}

void Night::clear() {
  if (phase != NP_DAY) {
    zombies.clear();
    wreckage.mend();
  }
  for (auto &q : leftovers)
    if (of(q)) cars.remove(q.car);
  leftovers.clear();
  errands.clear();
  go(NP_DAY);
  left = dark = dread = heat = card = 0;
  life.hush = 0;
  police.off = false;
  atmosphere.stop();
}

void Night::jump(int p) {
  p = std::max(0, std::min(4, p));
  if (p == NP_DAY) {
    if (on()) end(NW_SCRIPT);
    go(NP_DAY);
    gEnv.hour = 6.9f;
    card = .001f;
    return;
  }
  if (p == NP_DAWN) return end(NW_SCRIPT);
  if (!on()) begin(NW_SCRIPT);
  if (p == NP_DUSK) return;
  gEnv.hour = 23.6f;
  dark = 1;
  go((NightPhase)p);
  left = p == NP_HUNT ? total : total * .25f;
}

// ---- the clock on the wall runs ahead -----------------------------------------
void Night::clock() {
  if (phase == NP_DUSK)
    gEnv.hour = fmodf(from + way * smooth(0, DUSK - 1.5f, t), 24.f);
  else if (hunting())
    gEnv.hour = fmodf(23.6f + 3.8f * sat(1 - left / total), 24.f);
  else if (phase == NP_DAWN)
    gEnv.hour = fmodf(from + way * smooth(.8f, DAWN - .5f, t), 24.f);
}

// People first, then the law, then everything on wheels. In the morning the other way round.
void Night::hush(float dt) {
  const float want = phase == NP_DUSK ? smooth(1, 9, t) : hunting() ? 1.f : phase == NP_DAWN ? 1 - smooth(6, 11, t) : 0.f;
  const bool was = life.hush > .95f;
  life.hush = want;
  if (was && want <= .95f) life.poolAt = {1e6f, 0, 1e6f};
  if ((int)(gTime * 2) != (int)((gTime - dt) * 2)) life.poll();
  police.off = on() || (phase == NP_DAWN && t < 8);
  leftoverStep(dt, on());
  if (phase == NP_DAWN && t < 6.5f) traffic.ease = 0;  // nobody drives before the street is clear
  if (!on()) return;
  traffic.ease = 0;
  // drivers near him stop where they are and run
  static int k = 0;
  for (int n = 0; n < 6; n++) {
    Traffic::Agent &a = traffic.ag[k = (k + 1) % Traffic::AG];
    if (!a.on) continue;
    const float D = len(flat(a.p - hero.p));
    const bool his = a.car >= 0 && a.car == hero.veh;
    if (his) continue;
    if (unseen(a.p, 30)) {
      if (a.car >= 0) {
        const int c = a.car;
        traffic.release(c);
        cars.remove(c);
      } else
        a.on = false;
    } else if (a.car >= 0 && t > 1.6f && D < 95 && leftovers.size() < 20) {
      const int c = a.car;
      traffic.release(c);
      if (!cars.v[c].on) continue;
      const vec3 side = cars.v[c].right();
      const float push = dice.r(-1.6f, 1.6f);
      cars.v[c].v *= .5f;
      cars.v[c].w += vec3{0, dice.r(-.5f, .5f), 0} * std::min(1.f, len(cars.v[c].v) * .2f);
      cars.v[c].v += side * push * std::min(1.f, len(cars.v[c].v) * .3f);
      abandon(c);
      const float s = cars.v[c].s().door.z < 0 ? -1.f : 1.f;
      if (life.count < 44 && D < 60) {
        const int who = life.stepOut(onLand(cars.v[c].p + side * (s * (cars.v[c].s().half.z + .5f)) + vec3{0, .4f, 0}), cars.v[c].yaw(), citizenLook(dice), 1);
        if (who >= 0) life.flee(who, cars.v[c].p, 25);
      }
    } else if (hunting() && a.car < 0)
      a.on = false;
  }
}

// ---- one tick -----------------------------------------------------------------
void Night::step(float dt) {
  t += dt;
  if (card > 0 && (card += dt) > CARD) card = 0;
  const float want = phase == NP_DUSK ? smooth(.5f, DUSK - 1, t) : hunting() ? 1.f : phase == NP_DAWN ? 1 - smooth(1.5f, 9, t) : 0.f;
  dark = want;
  clock();
  hush(dt);
  switch (phase) {
    case NP_DAY: {
      heat = 0;
      dread = 0;
      if (!EVERY[every]) break;
      const float was = next;
      if (next > 0) next = std::max(0.f, next - dt);
      if (was > 60 && next <= 60) {
        gDash.talk("RADIO", W_RADIO_SOON[r.i(W_RADIO_SOON_N)], 5.5f);
        noiseAt(SX_WAIL, hero.p + vec3{260, 60, -200}, .9f);
      }
      if (was > 10 && next <= 10) snd.play(SX_ALERT, .5f);
      if (next > 0 || hero.dead) break;
      if (blocked().empty())
        begin(NW_TIMER);
      else if ((waitT -= dt) < 0) {  // it is patient
        waitT = 25;
        gDash.hint("The dark is waiting for you to finish", 4);
      }
    } break;
    case NP_DUSK:
      dread = .30f * smooth(4, DUSK, t);
      if ((sirenT -= dt) < 0) {
        sirenT = 7.5f;
        noiseAt(SX_WAIL, hero.p + vec3{dice.r(-150, 150), 40, dice.r(-150, 150)}, 1.5f);
      }
      if (lines == 0 && t > 5) {
        lines = 1;
        life.alarm(hero.p, 90, L_NIGHTFALL, 30);
        depots.close();
        clinics.close();
      }
      if (t >= DUSK) go(NP_HUNT);
      break;
    case NP_HUNT:
    case NP_FRENZY: {
      if (!hero.dead) left -= dt;
      const float u = sat(1 - left / total);
      heat = std::min(1.f, .072f * std::min(nights, 10) + .01f + .15f * u + (phase == NP_FRENZY ? .08f : 0));
      if (fixHeat >= 0) heat = fixHeat;
      // it comes nearer and goes away again, never by the clock
      swell += dt * (.115f + .10f * heat);
      if ((surgeT -= dt) < 0) {
        surgeT = r.r(42, 85) * (1.2f - .5f * heat);
        surge = 1;
        snd.play(SX_WHISPER, .8f, r.r(-.7f, .7f));
        if (lines < 3 || r.chance(.4f)) gDash.talk("", W_SENSE[r.i(W_SENSE_N)], 3.4f);
        lines++;
      }
      surge = std::max(0.f, surge - dt / 13);
      const float base = phase == NP_FRENZY ? .72f : .28f + .20f * heat;
      dread = sat(base + .13f * sinf(swell * TAU * .35f) + .07f * sinf(swell * TAU * .83f + 1) + .34f * smooth(0, .35f, surge) * smooth(0, .3f, 1.05f - surge));
      if (phase == NP_FRENZY && (sirenT -= dt) < 0) {
        sirenT = r.r(20, 34);
        noiseAt(SX_WAIL, hero.p + vec3{r.r(-400, 400), 50, r.r(-400, 400)}, 1.1f, .84f);
      }
      if ((streakT -= dt) < 0) streak = 0;
      errands.step(dt);
      if (phase == NP_HUNT && left < total * .25f) {
        go(NP_FRENZY);
        sirenT = 2;
        surge = 1;
        snd.play(SX_ALERT, .9f, 0, .84f);
        gDash.say("IT LEANS IN", "THEY FEEL IT TOO.  HOLD OUT UNTIL IT IS LIGHT.", 0xe5382a, 3.6f);
        snd.play(SX_WHISPER, 1);
      }
      if (left <= 0) end(NW_TIME_UP);
    } break;
    case NP_DAWN: {
      dread = std::max(0.f, dread - dt * .4f);
      const float was = t - dt;
      if (was < 3.2f && t >= 3.2f) card = .001f;
      if (was < 5 && t >= 5) {  // the picture tears once more, and the city is whole again
        atmosphere.tear(.55f, .9f);
        wreckage.mend();
      }
      if (was < 7.5f && t >= 7.5f) {
        depots.open();
        clinics.open();
        if (nights <= 2) gDash.talk("RADIO", W_RADIO_DAWN[r.i(W_RADIO_DAWN_N)], 5.5f);
      }
      if (t >= DAWN) go(NP_DAY);
    } break;
  }
  if (fix >= 0 && on()) dread = fix;
  atmosphere.step(dt);
}

// ---- rewards ------------------------------------------------------------------
void Night::killed(int kind, vec3 p, int weapon, bool head) {
  struct Worth {
    int xp, cash;
  };
  static_assert(sizeof byKind / sizeof *byKind == ZK_N, "one for each");
  static const Worth W_[ZK_N] = {{8, 6}, {11, 9}, {6, 5}, {15, 14}, {18, 16}, {24, 22}, {70, 70}, {15, 14}, {140, 180}};
  if (!on()) return;
  const Worth &q = W_[std::max(0, std::min((int)ZK_N - 1, kind))];
  kills++;
  byKind[&q - W_]++;
  streak++;
  best = std::max(best, streak);
  streakT = STREAK;
  heads += head;
  const bool close = weapon >= 0 && isMelee(weapon);
  const float k = times() * (head ? 1.5f : 1.f) * (close ? 1.3f : 1.f);
  const int x = std::max(1, (int)(q.xp * k + .5f)), c = (int)(q.cash * k + .5f);
  xp += x;
  cash += c;
  hero.cash += c;
  progress.earn(x);
  errands.killed(kind, weapon, head);
  atmosphere.pop(p, head ? fmt("+%d  HEAD", x) : fmt("+%d", x), head);
  if (streak % 10 == 0 && streak <= 50) snd.play(SX_RANKUP, .35f, 0, 1.2f + streak * .01f);
}
