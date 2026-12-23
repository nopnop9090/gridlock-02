// GRIDLOCK '02 - where everything lies
#pragma once

#include "core/math.h"
#include "map/layout.h"

// ---- what lies about --------------------------------------------------------
enum PickKind { PU_TAPE, PU_FOOD, PU_ARMOR, PU_BAT, PU_PISTOL, PU_SMG, PU_BRIBE, PU_CASH, PU_N };
inline const unsigned PICK_COL[PU_N] = {0xff5fa2, 0x5fe07a, 0x4aa8ff, 0xffa24a, 0xffa24a, 0xff6a3a, 0xffd84a, 0x7af08a};

struct Pick {
  int kind;
  vec3 p;
  long price;
};  // price 0: free, comes back after a while. p.y: highest ground

// ---- where everything is ----------------------------------------------------
extern const Pick PICKS[31];
inline const int PICK_N = sizeof PICKS / sizeof *PICKS;

struct Booth {
  const char *name;
  vec3 p;
  float yaw;
};  // yaw: the way its front looks

inline const Booth SPRAY[] = {{"NO QUESTIONS AUTO PAINT", {-298.6f, CURB, -52}, 0},
                              {"NO QUESTIONS, SOUTH", {312, CURB, 649.5f}, PI / 2},
                              {"NO QUESTIONS, NEW JERSEY", {-1724.4f, NJ_Y, 177}, 0}};

inline const int SPRAY_N = 3;
inline const Booth STALL[] = {{"SAL'S SURPLUS", {-78.6f, CURB, 41.6f}, 0}};
inline const Booth SAFE{"HOME", {54.6f, 1, -11.2f}, PI / 2}, WANTED{"ADOPTION LIST", {-1221, NJ_LOW, 604}, 0}, MOTORS{"MURRAY'S MOTORS", {-77, 1, 31.5f}, PI};

extern const vec3 TAPES[60];
inline const int TAPE_N = sizeof TAPES / sizeof *TAPES;

// Plywood ramps somebody left where the ground ends, all of one size: p on the ground under the middle, yaw the way up.
inline const vec3 RAMP_SIZE{5.5f, 2.3f, 3};  // half length, height at the lip, half width

inline const struct Plywood {
  vec3 p;
  float yaw;
} RAMPS[] = {{{-1277, 2, -984}, 0},      {{-1384, 40, -548}, 0}, {{1908, CURB, 380}, 0},  {{-694, CURB, 8}, PI},
             {{-1738, 40, 441}, PI / 2}, {{606, .9f, -1020}, 0}, {{-1263.6f, 2, 590}, 0}, {{-1182, 2, 694.4f}, PI / 2}};

// Unique jumps: take-off within r of p while heading along yaw; d: metres to fly. wet: coming down in the river counts.
struct Jump {
  const char *name;
  vec3 p;
  float r, yaw, d;
  bool wet;
};

extern const Jump JUMPS[20];
inline const int JUMP_N = sizeof JUMPS / sizeof *JUMPS;
