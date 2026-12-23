// GRIDLOCK '02 - see progress.h
#include "night/progress.h"

#include <algorithm>
#include <cmath>

#include "audio/audio.h"
#include "game/snapshot.h"
#include "night/night.h"
#include "render/fx.h"
#include "world/events.h"
#include "ui/dash.h"
#include "weapons/arsenal.h"
#include "world/world.h"

const char *Progress::title(int rank) {
  static const char *N[RANK_MAX + 1] = {"PEDESTRIAN", "COMMUTER",   "LOCAL",      "REGULAR", "DOORMAN",  "SUPER",       "FOREMAN",
                                        "DISPATCHER", "UNION MAN",  "BLOCK CAPTAIN", "FIXER",  "COMMISSIONER", "LAST ONE ON THE BLOCK"};
  return N[std::max(0, std::min(RANK_MAX, rank))];
}

std::string Progress::opens(int rank) {
  std::string o;
  for (int w = 1; w < WP_N; w++)
    if (WEAPON[w].rank == rank) o += (o.empty() ? "" : ", ") + std::string(WEAPON[w].name);
  return o;
}

void Progress::earn(int points) {
  xp = std::min(xp + std::max(0, points), 999999);
  const int was = rank;
  while (rank < RANK_MAX && xp >= need(rank + 1)) rank++;
  if (rank == was) return;
  snd.play(SX_RANKUP, .8f);
  const std::string o = opens(rank);
  if (night.hunting())  // no banner across the picture while they come at him
    gDash.hint(fmt("RANK %d: ", rank) + title(rank) + (o.empty() ? "" : ". New at the depot: " + o), 5);
  else if (night.phase != NP_DAWN)  // then the card tells it
    gDash.say(fmt("RANK %d", rank), std::string(title(rank)) + (o.empty() ? "" : ".  NEW AT THE DEPOT: " + o), 0x9fe04a, 3.6f);
}

void Progress::bitten(float a) {
  const bool first = infection <= 0;
  infection = sat(infection + a);
  hero.hp = std::min(hero.hp, std::max(.02f, cap()));
  coughT = std::min(coughT, 4.f);
  biteT = 0;
  if (first && a > 0) gDash.hint(std::string("You have been bitten. A clinic can treat the infection, a medkit slows it: press ") + std::string(hero.mode == PM_FOOT ? "H" : "9"), 6);
}

bool Progress::medkit() {
  if (use >= 0 || hero.dead || hero.busted || hero.mode == PM_RAGDOLL || hero.mode == PM_SWIM) return false;
  if (medkits <= 0) {
    gDash.hint("No medkit. Clinics sell them", 2.5f);
    snd.play(SX_CLICK, .6f, 0, .7f);
    return false;
  }
  if (hero.hp > cap() - .01f && infection < .005f) {
    gDash.hint("You are fine. As these things go", 2.5f);
    return false;
  }
  use = 0;
  snd.play(SX_MEDKIT, .8f);
  return true;
}

void Progress::step(float dt) {
  biteT += dt;
  // it works its way in while the dark lasts, and only then
  if (infection > 0 && night.on()) infection = std::min(1.f, infection + dt * (.00055f + .0011f * infection));
  hero.hp = std::min(hero.hp, std::max(.05f, cap()));
  if (tonic > 0) {
    tonic -= dt;
    hero.stamina = 1;
  }
  if (infection > .12f && !hero.dead && (coughT -= dt) < 0) {
    coughT = lerp(26, 8, infection) * (.7f + .6f * (float)(gEvents.last.size() % 7) / 7);
    snd.play(SX_COUGH, .35f + .4f * infection, 0, .95f + .1f * infection);
  }
  if (use < 0) return;
  if (hero.dead || hero.mode == PM_RAGDOLL) {
    use = -1;
    return;
  }
  const float was = use;
  use += dt;
  if (was < USE * .7f && use >= USE * .7f) {
    medkits--;
    infection = std::max(0.f, infection - CURE);
    hero.hp = std::min(cap(), hero.hp + HEAL);
    fx.burst(hero.p + vec3{0, 1.1f, 0}, {0, .8f, 0}, 9, .5f, {.45f, 1.5f, .75f}, .5f, .09f, Fx::SPARK, -.4f, .7f);
  }
  if (use >= USE) use = -1;
}
