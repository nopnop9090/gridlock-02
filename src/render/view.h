// GRIDLOCK '02 - one camera, and the light and weather it looks through
#pragma once
#include <cmath>
#include <cstdint>

#include "core/math.h"

struct View {
  vec3 eye, at;
  float fov = 1.0f, roll = 0;
  vec3 up{0, 1, 0};
  float dof = 0, focus = 6, vhs = 0, fade = 1, sat = 1.04f;
  vec3 keep;
  float low = 0;
  bool live = false;
};  // live: the camera behind the player. What moves in between it and keep, or the point low metres below, is drawn thin

struct Puddle {
  float x, z, r, sq;
};

struct PartV {
  float px, py, pz, s;
  uint8_t c[4];
  float qx, qy, k, pad;
};

// Time of day and weather. hour runs 0..24; everything that changes with it reads it here.
struct Env {
  float hour = 17.1f, rain = 0, wet = 0, fog = 0, rate = .5f;  // rate: game minutes per real second
  // Zombie time, written by src/night and kept by the recorder like the weather. dark: how far the blackness has come; dread: how near it is; glitch: the
  // picture tears; crawl: share of the video boards that show the name; it: where in the sky, wide: how large (metres), 0 when it is not there
  float dark = 0, dread = 0, glitch = 0, crawl = 0, wide = 0;
  vec3 it;
  float night() const {
    float h = fmodf(hour + 24, 24.f);
    return h > 12 ? smooth(18.6f, 20.4f, h) : 1 - smooth(5.2f, 6.8f, h);
  }
  bool lamps() const { return night() > .25f; }
  static vec3 orb(float hour, float dec);
};

inline Env gEnv;
