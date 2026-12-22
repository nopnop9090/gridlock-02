// GRIDLOCK '02 - what every key does
// Everything over the picture while the game runs. Crate stencil for
// figures and titles, marker pen for tricks, road-sign letters for
// places, taxi yellow for what matters. Each corner lays itself out from
// top to bottom or bottom to top, so nothing lands on anything else.
#pragma once
#include <vector>

// ---- what every key does, by what the player is doing -----------------------
enum Guide { GU_FOOT, GU_BOARD, GU_BMX, GU_MOTO, GU_CAR, GU_SWIM, GU_TAPE, GU_N };

struct KeyRow {
  const char *k, *d;
};

struct KeyGroup {
  const char *name;
  std::vector<KeyRow> row;
};

struct KeySheet {
  const char *name;
  int icon;
  std::vector<KeyRow> brief;
  std::vector<KeyGroup> all;
};  // brief: the strip at the foot of the screen, most important first

const KeySheet &keySheet(int g);
