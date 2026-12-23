// GRIDLOCK '02 - sirens
#pragma once
#include <cstdint>

#include "audio/synth.h"

struct SirenIn {
  uint32_t key = 0;
  float gain = 0, pan = 0, dop = 1, dull = 0;
  bool near = false;
};  // near: the driver is close to somebody and switches from the slow wail to the yelp

struct Siren {
  SirenIn in;
  uint32_t key = 0;
  float gain = 0, pan = 0, dop = 1, dull = 0, t = 0, ph = 0, mixN = 0, hold = 0, blip = 0, lp1 = 0;
  Svf a, b;
  bool yelp = false;
  Hiss nz{77};
  bool run(float *o, int n);
};
