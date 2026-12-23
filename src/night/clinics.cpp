// GRIDLOCK '02 - see clinics.h
#include "night/clinics.h"

#include <algorithm>
#include <cmath>

#include "audio/audio.h"
#include "game/snapshot.h"
#include "night/night.h"
#include "night/progress.h"
#include "night/stands.h"
#include "places/beacons.h"
#include "places/places.h"
#include "ui/dash.h"
#include "ui/front.h"

bool Clinics::shut() const { return night.on() || (night.phase == NP_DAWN && night.t < 7.5f); }

void Clinics::open() {
  for (auto &q : CLINIC)
    if (len2(q.p - hero.p) < 120 * 120) snd.at(SX_ROLLDOWN, q.p + vec3{0, 1, 0}, .7f, 1.15f);
}
void Clinics::close() {
  for (auto &q : CLINIC)
    if (len2(q.p - hero.p) < 160 * 160) snd.at(SX_ROLLDOWN, q.p + vec3{0, 1, 0}, 1);
}

void Clinics::step(float) {
  near_ = -1;
  const bool closed = shut();
  for (int i = 0; i < CLINIC_N; i++) {
    const Stand &q = CLINIC[i];
    gDash.blip(q.p, closed ? 0x3d6b55 : 0x35e08a, BI_CLINIC, false, q.name);
    if (len2(flat(q.p - hero.p)) > 90 * 90 || hero.dead) continue;
    const vec3 at = frontOf(q);
    if (!closed) beacons.add(at, .7f, 0x35e08a, false);
    if (hero.veh >= 0 || !near2(at, hero.p, 1.7f)) continue;
    if (closed) {
      gDash.hint("Closed until it is light", .2f);
      continue;
    }
    near_ = i;
    gDash.hint(progress.infection > 0 ? "E: clinic. Have that bite looked at" : "E: clinic", .2f);
    if (gKeys.act) {
      gKeys.act = false;
      snd.play(SX_SHOPBELL, .7f);
      front.enter(Front::CLINIC_);
    }
  }
}

const char *Clinics::title(int g) {
  static const char *N[GOODS] = {"TREAT WOUNDS", "CURE THE INFECTION", "MEDKIT", "STAMINA TONIC"};
  return N[g];
}
const char *Clinics::about(int g) {
  static const char *N[GOODS] = {"Stitches, plaster, a look that says nothing.", "Two injections. It hurts. It should.",
                                 "To take along. Half your health, and it slows a bite.", "Three minutes of legs that do not tire."};
  return N[g];
}

long Clinics::price(int g) const {
  switch (g) {
    case WOUNDS: {
      const float miss = progress.cap() - hero.hp;
      if (miss < .01f) return 0;
      if (night.worn) return std::min(10L, hero.cash);  // after a lost night: whatever he has left
      return std::max(10L, std::lround(miss * 24) * 5L);
    }
    case BITE:
      if (progress.infection < .005f) return 0;
      return night.worn ? std::min(15L, std::max(0L, hero.cash)) : 25 + std::lround(progress.infection * 40) * 5L;
    case KIT:
      return 80;
    default:
      return 45;
  }
}

const char *Clinics::why(int g) const {
  if (g == WOUNDS && hero.hp > progress.cap() - .01f) return progress.infection > .01f ? "THE BITE COMES FIRST" : "NOT A SCRATCH";
  if (g == BITE && progress.infection < .005f) return "CLEAN";
  if (g == KIT && progress.medkits >= Progress::MEDKITS) return "YOU CARRY THREE";
  if (g == TONIC && progress.tonic > 60) return "ONE AT A TIME";
  if (hero.cash < price(g)) return "NOT ENOUGH MONEY";
  return "";
}

bool Clinics::buy(int g) {
  if (*why(g)) {
    snd.play(SX_CLICK, .6f, 0, .6f);
    return false;
  }
  const long c = price(g);
  hero.cash -= c;
  places.spent += c;
  snd.play(SX_TILL, .6f);
  switch (g) {
    case WOUNDS:
      hero.hp = progress.cap();
      if (progress.infection < .005f) night.worn = false;
      snd.play(SX_MEDKIT, .5f);
      break;
    case BITE:
      progress.infection = 0;
      progress.coughT = 20;
      if (hero.hp > .99f) night.worn = false;
      snd.play(SX_MEDKIT, .5f, 0, .9f);
      break;
    case KIT:
      progress.medkits++;
      break;
    default:
      progress.tonic = 180;
      hero.stamina = 1;
  }
  return true;
}
