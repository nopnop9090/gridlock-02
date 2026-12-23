// GRIDLOCK '02 - the live camera
#pragma once

#include "core/math.h"
#include "render/view.h"
#include "game/snapshot.h"
#include "skate/skater.h"

struct ChaseCam {
  float yaw = 0, yawV = 0, dist = 4.4f, height = 1.7f, fov = 1.05f;
  vec3 tgt, eye;
  int mode = 0;
  bool init = false;
  float titleT = 0, blend = 0, boom = 9, lift = 0, dodge = 0, dodgeTo = 0, hid = 0, clear = 0;
  void snapTo(const Snap &s) {
    yaw = s.heading;
    init = false;
  }
  static bool post(vec3 a, vec3 b);
  static void aside(vec3 &e, vec3 b, vec3 rt);
  static float traffic(vec3 o, vec3 d, float L, float pad, int skip = -1);
  static float fence(vec3 a, vec3 b);
  View update(const Snap &s, const Skater &k, float dt, bool title);
};

// ---- the live camera --------------------------------------------------------
inline ChaseCam cam;
