// GRIDLOCK '02 - what just happened, for everybody who listens
#pragma once
#include <vector>

#include "core/math.h"

// ---- what just happened -----------------------------------------------------
// Systems tell each other things through this list. Events raised during one tick can be read by everyone until the end of the next.
enum EvType {
  EV_CRASH,
  EV_PED_HIT,
  EV_PED_SCARED,
  EV_SHOT,
  EV_PUNCH,
  EV_JACK,
  EV_ENTER,
  EV_EXIT,
  EV_HORN,
  EV_PROP,
  EV_WRECKED,
  EV_EXPLODE,
  EV_TRICK,
  EV_BAIL,
  EV_WASTED,
  EV_BUSTED,
  EV_SPLASH,
  EV_NEARMISS,
  EV_AIR,
  EV_CASH,
  EV_COP_HIT
};

struct Event {
  int type;
  vec3 p;
  float mag;
  int who, by;
};  // who: vehicle, pedestrian or prop index; by: 0 the player, -1 nobody in particular, else a DriverKind. mag: closing speed, points, seconds or dollars as
    // fits the type

struct EventBus {
  std::vector<Event> now, last;
  void push(int t, vec3 p, float mag = 0, int who = -1, int by = -1) {
    if (now.size() < 256) now.push_back({t, p, mag, who, by});
  }
  void flip() {
    last.swap(now);
    now.clear();
  }
};  // read `last`

inline EventBus gEvents;

void lanternLights(vec3 eye);
