// GRIDLOCK '02 - the beat on the boom box
#pragma once
#include <cmath>

#include "core/random.h"
#include "audio/synth.h"

struct Tape {
  static constexpr float SR = 29400, BPM = 90, STEP = 60 / BPM / 4;
  inline static const int BARS = 48;
  Hiss nz{99};
  Rng r{7};
  Wave out;
  static float hz(float midi) { return 440 * powf(2, (midi - 69) / 12); }
  static void put(Wave &o, const Wave &s, float t, float g, float pitch = 1, float from = 0, float len = 9);
  Wave drum(int k);
  Wave record(const float *ch, const float *top);
  void build();
};
