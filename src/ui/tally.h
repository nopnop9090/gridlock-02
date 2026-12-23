// GRIDLOCK '02 - figures of a whole career
// The title over a flight through the city, the pause menu with its
// pages, the options and the count of what the player has been up to.
// Everything works from the keyboard and with the mouse.
#pragma once
#include <cstdint>

#include "core/math.h"

struct Tally {  // since the game was started
  double way[4] = {};
  int stolen = 0, crashes = 0, wrecks = 0, busts = 0, wipes = 0;
  float air = 0, top = 0;
  long earned = 0, cashWas = 40;
  double secs = 0;
  float airT = 0;
  vec3 last;
  bool seeded = false;
  float hitT = 9;
  int takenVeh = -1;
  uint32_t takenGen = 0;  // way: metres on foot, on the board, at the wheel, on two wheels
  void step(float dt);
};
