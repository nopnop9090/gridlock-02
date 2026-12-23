// GRIDLOCK '02 - a computer driver
// The crowd: who is about at this hour, where they are going, what they
// stop for, and what they make of the player. Pigeons and dogs. Traffic and
// the police follow at the end.
#pragma once
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "vehicles/vehicle.h"

struct Pilot {
  enum Way {
    GO,
    RAM,
    BESIDE,
    AHEAD,
    BEHIND
  };  // what to do with the goal when it is near: stop there, run into it, keep level with it, get in front of it and slow it down, or sit on its tail
  static constexpr float H = 4;  // metres between points of the path
  std::vector<vec3> path;
  size_t at = 0;
  float again = 0, stuck = 0, back = 0;
  void reset() {
    *this = Pilot();
  }  // again: seconds until it may look for another way; stuck: seconds without getting anywhere; back: seconds of reversing left
  std::vector<float> lim, lo, hi;
  vec3 to, from;
  int way = GO, prey = -1, jams = 0, shape = 0;
  float side = 1, off = 0, frac = 0, hold = 99, think = 0, swerve = 0, vt = 0, stop = 1e9f, gone = 0, wall = 0;
  bool direct = false, warp = true, arrived = false, shut = false;
  vec3 fork;
  uint32_t gen =
      0;  // lim: speed each point can be taken at; lo, hi: room to the left (negative) and right of it. prey: vehicle being hunted, never dodged. side: which
          // side of it to keep, +1 its right. off: how far it swerves off its line now. hold: speed allowed by what is in front. stop: distance to a red light.
          // shut: a wall or something parked is in the way, and wall: for how many seconds. warp: may reappear elsewhere when hopelessly stuck out of sight

  // ---- what the vehicle can do ----
  struct Can {
    float lat, brk, wb, half, wide;
    bool two;
  };
  static Can can(const Vehicle &c, bool rude);
  static float wheel(const Vehicle &c, float k);

  // ---- finding the way ----
  // Turns a rough line with room on both sides into points H apart that take the bends as wide as the room allows, and works out how fast each can be driven.
  struct Knot {
    vec3 p, n;
    float lo, hi, o;
  };
  void lay(std::vector<Knot> &k, const Can &q, float top, bool rude);
  void plan(const Vehicle &c, vec3 goal, float top, bool rude);

  // ---- watching the road ----
  struct Block {
    float s, lat, half, w;
    bool man;
  };  // s metres ahead something will be lat to the right of the line, half wide each way, going w m/s the same way
  vec3 line(const Vehicle &c, float s, vec3 &n) const;
  float walls(const Vehicle &c, const Can &q, float o, float e0, float D, float far) const;
  void look(const Vehicle &c, const Can &q, bool rude, float v);

  VehCtl drive(const Vehicle &c, vec3 goal, vec3 goalV, float top, bool rude, float dt);
  bool rescue(const Vehicle &c);
};
