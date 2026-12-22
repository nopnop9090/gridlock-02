// GRIDLOCK '02 - cameras on foot, in the water, at the wheel
#pragma once

#include "core/math.h"
#include "render/view.h"
#include "game/snapshot.h"

// ---- cameras on foot, in the water, at the wheel and at the end -------------
// Everything hangs on a pivot near the body or the roof of the car. The mouse turns the camera around it; left alone, it swings in behind by itself.
struct ModeCam {
  float climb = 0, tightT = 0, dodge = 0, dodgeTo = 0, hid = 0, yaw = 0, pitch = .14f, dist = 4, fov = 1.05f, freeT = 0, roll = 0, side = .34f, revT = 0,
        back = 0, over = 0, lift = 0, blend = 1, clock = 0;
  vec3 eye, piv, oldEye, oldAt, relEye, relAt;
  float oldFov = 1, seat = 0, seen = 0, spin = 0, hd0 = 0, clear = 0;
  bool init = false;
  bool through = false;
  int mode = 0, was = -1;  // mode: C key, 0 normal 1 far 2 close. lift: looking down on him when his back is to a wall. climb: looking over the car behind his.
                           // dodge: a step sideways when something slim hides him. over: seconds since it all ended
  void look(float mx, float my);
  static float room(vec3 o, vec3 d, float L);
  float parked(vec3 o, vec3 d, float L, int skip) const;
  View update(const Snap &s, float dt);
};

inline ModeCam mcam;
