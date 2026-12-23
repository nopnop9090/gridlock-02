// GRIDLOCK '02 - moments worth a replay
#pragma once
#include <cstdint>
#include <deque>
#include <string>

#include "core/math.h"
#include "core/random.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"
#include "skate/skater.h"
#include "replay/replay.h"

// ---- moments worth a replay -------------------------------------------------
// Watches the player, his car and the news of every tick for jumps, crashes, drifts, near misses, falls, explosions and arrests that went wrong. Things that
// follow each other closely become one moment with several beats; Z shows the best recent one. Style at the wheel scores through the skateboard's combo and
// pays cash.
struct Moments {
  std::deque<Moment> kept;
  Moment now;
  bool open = false;
  int ids = 0, seen = -1;
  long last = 0;
  float cueT = 0;  // now: the one still going on; last: the tick of its newest beat; seen: the last one a hint was given for
  struct Air {
    bool on = false;
    long t0 = 0, topT = 0, land = -1;
    vec3 p0;
    float y0 = 0, top = 0, roll = 0, flip = 0, turn = 0, off = 0, down = 0;
    int veh = -1;
    bool hurt = false;
  } air;
  struct Slide {
    bool on = false;
    long t0 = 0, best = 0;
    float dist = 0, ang = 0, turn = 0, rest = 0;
  } slide;
  struct Pass {
    uint32_t gen = 0;
    float gap = 9;
    long t = 0;
    float rel = 0;
    bool on = false, face = false;
  } pass[VEH_MAX];
  struct Drop {
    bool on = false;
    long t0 = 0;
    float top = 0, y = 0;
  } fall;
  float hitT = 9, health[VEH_MAX] = {}, roll = 0;
  uint32_t hits[8] = {};
  int nhit = 0, misses = 0;
  float missT = 9;
  PMode mode = PM_BOARD;
  long trickT = -1;
  bool trickBail = false;
  TrickRec seenRec;

  static std::string money(long v) { return "$" + commas(v); }
  static std::string a_(int kind);
  void close();
  void beat(const Beat &q, float worth, const std::string &title, const std::string &tag = "", bool bad = false);
  Beat *lastOf(int kind, long since);
  static void pay(long cash, const std::string &a, const std::string &b, unsigned col = 0xffc020);
  static void style(const std::string &name, float pts);

  static float gapOf(const Vehicle &a, const Vehicle &b);

  void news(float dt);
  void flight(float dt);
  void drift(float dt);
  void near(float dt);
  void drop();
  void tricks();
  void step(float dt);
  const Moment *best() const;
  Moment ride();
};

inline Moments moments;

// Once per tick, before anything moves. Keeps the combo clock and the messages running while the player is off the board, and the replay's clock true in every
// mode.
inline void stuntWatch(float dt) { moments.step(dt); }
