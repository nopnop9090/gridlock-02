// GRIDLOCK '02 - the colours of the day
#pragma once

#include "core/math.h"

// Colours of sky and light by the height of the sun, in linear HDR units; blended between rows.
enum Pal {
  PA_HOR,
  PA_HOR2,
  PA_MID,
  PA_MID2,
  PA_ZEN,
  PA_GLOW,
  PA_HAZE,
  PA_HAZE2,
  PA_UP,
  PA_DOWN,
  PA_SIDE,
  PA_BACK,
  PA_CLOUD,
  PA_CLOUD2,
  PA_RIM,
  PA_SUN,
  PA_N
};  // horizon on the sun's side and opposite, the same further up, zenith, glow around the sun, haze likewise, ambient light from above, below, the sun's side
    // and behind, clouds lit, shaded and rimmed, sunlight

struct SkyKey {
  float e, exp;
  vec3 c[PA_N];
};  // e: degrees above the horizon; exp: exposure

extern const SkyKey SKY[8];

struct Light {
  vec3 p, c;
  float r;
  vec3 d;
  float cone;
};  // point light when cone is 0, else a spot along d with cos half-angle cone

struct FrameU {
  mat4 sh[4];
  vec4 pal[18], pud[16], rip[8];
  vec4 sunT, sunC, sky, moon, envA, envB, grid, fog, rainP;
  mat4 rainM;
  vec4 dmg{0, 0, 0, 0};  // grid of damage points: corner x, z, cells per metre, how many points. See destruction/damage.h
  vec4 doom, it, sign;
};  // the shaders' Frame block, std140
