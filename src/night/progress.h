// GRIDLOCK '02 - what the player keeps from one zombie time to the next: rank, wounds, medkits
#pragma once

#include "../core/math.h"

struct Progress {
  static const int RANK_MAX = 12;
  int xp = 0, rank = 0;       // a new rank opens weapon classes, see WeaponSpec::rank
  float infection = 0;        // 0..1 from bites; caps health at 1 - .75 * infection until a clinic treats it
  int medkits = 0;            // at most MEDKITS, used with K_MEDKIT
  static const int MEDKITS = 3;
  float cap() const { return 1 - .75f * infection; }
  void earn(int points);      // may raise the rank and tells the player
  void bitten(float a);       // infection grows by a
  void step(float dt);
};
inline Progress progress;
