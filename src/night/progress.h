// GRIDLOCK '02 - what the player keeps from one zombie time to the next: rank, wounds, medkits
#pragma once

#include <algorithm>
#include <string>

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

  // ---- for the books ----
  int dead = 0, heads = 0, bestStreak = 0, bestNight = 0, lost = 0, jobs = 0;  // laid to rest in all, by the head, longest streak, most in one night
  // xp needed for a rank, from nothing. The first evening opens one or two, the last one takes about ten
  static int need(int rank) { return 60 * rank + 55 * rank * rank; }
  float share() const { return rank >= RANK_MAX ? 1.f : sat((float)(xp - need(rank)) / (need(rank + 1) - need(rank))); }
  static const char *title(int rank);
  static std::string opens(int rank);  // what a rank puts on the shelves, "" for nothing

  // ---- medkit ----
  float use = -1;                          // seconds into using one, below 0 when he is not
  static constexpr float USE = 1.5f, HEAL = .5f, CURE = .15f;
  bool medkit();                           // K_MEDKIT
  float heal(float a) {                    // up to the cap; returns what it did
    extern float healHero(float a);
    return healHero(a);
  }
  float coughT = 12, tonic = 0;            // tonic: seconds left of a stamina tonic
};
inline Progress progress;
