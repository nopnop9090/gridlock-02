// GRIDLOCK '02 - cars against people, tricks on two wheels
#pragma once
#include <string>

#include "skate/skater.h"
#include "skate/skater_step.h"
#include "replay/recorder.h"

// ---- tricks on two wheels ---------------------------------------------------
// The bikes score through the skateboard's combo, so the same popups, banners, multipliers and Z replays work for both. The replay finds its way by TrickRec,
// counted in recorded ticks.
inline void stuntTick() { sk8.tick = recd.count + 1; }

// a small message that scores nothing
inline void bikeNote(const char *s) { sk8.popup(s, {1, .7f, .3f, 1}, 20, 1); }

// marks the replay: 0 take-off, 1 trick, 2 grind or wheelie, 3 landing, 5 end of a grind. See TrickRec
void bikeCue(int ev);

// Motorcycles and the BMX. On the ground a bike is a sprung body on two rolling wheels that steers by leaning; in the air it is heading, pitch and lean about
// its centre of mass; quarter pipes, rails and walls have their own ways of moving; once it has thrown its rider it is a rigid body like any other.

// Scoring lives with the other tricks in the stunts module, player/stunts.
// adds a trick to the running combo; one that is not fresh adds no multiplier
void bikeTrick(const std::string &name, float pts, bool fresh = true);

inline bool bikeAgain(int rail) {
  bool a = sk8.cb.on && sk8.cb.rail == rail;
  sk8.cb.rail = rail;
  return a;
}  // the same edge twice in one combo

void bikeDown();

// keeps the combo alive and growing: wheelies, grinds, burnouts
void bikeHold(float ptsPerSec, float dt);

void bikeLand(bool clean);
void bikeBail(const char *why);
void stuntStep(float dt);
