// GRIDLOCK '02 - zombie time: when it comes, how it runs, when it ends. The reason is THE BIJAN. Nobody says more than that.
#pragma once

#include "../core/math.h"

struct Snap;
struct View;

// Ordinary time is DAY, whatever the clock says: dusk alone brings nobody. Zombie time is started by hand or by the timer, and it brings its own darkness.
enum NightPhase { NP_DAY, NP_DUSK, NP_HUNT, NP_FRENZY, NP_DAWN };
enum NightWhy { NW_HAND, NW_TIMER, NW_TIME_UP, NW_DEATH, NW_SCRIPT };

struct Night {
  NightPhase phase = NP_DAY;
  float t = 0;         // seconds in this phase
  float left = 0;      // seconds of zombie time left, 0 in ordinary time
  float dark = 0;      // 0..1 how far the blackness has come, for sky, lamps and picture
  float dread = 0;     // 0..1 how near THE BIJAN is; swells and ebbs, drives picture, sound and the horde
  float heat = 0;      // 0..1 how hard it is by now: grows during a night and from one night to the next
  int nights = 0;      // survived so far
  int kills = 0;       // tonight
  bool on() const { return phase == NP_DUSK || phase == NP_HUNT || phase == NP_FRENZY; }
  bool hunting() const { return phase == NP_HUNT || phase == NP_FRENZY; }  // the dead are about
  void begin(NightWhy why);
  void end(NightWhy why);
  void step(float dt);  // once per tick, only while the game is played
  // A zombie has died by the player's doing. kind: ZomKind, weapon: Weapon or -1 (car, fire, wreck), head: killed by a hit to the head
  void killed(int kind, vec3 p, int weapon, bool head);
};
inline Night night;
