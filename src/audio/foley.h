// GRIDLOCK '02 - one-shots, rendered once
#pragma once
#include <initializer_list>
#include <vector>

#include "core/random.h"
#include "audio/synth.h"

struct Foley {
  static constexpr float SR = 44100;
  Hiss nz{777};
  Rng r{31};
  static Wave len(float s) { return Wave((size_t)(s * SR), 0.f); }
  static void level(Wave &w, float peak);
  void mode(Wave &w, float at, float f, float decay, float amp);
  void burst(Wave &w, float at, float f, float q, float decay, float amp, float attack = .0004f);
  void deck(Wave &w, float at, float amp, float p) {
    static const float f[] = {212, 431, 742, 1185, 1710, 2480}, a[] = {.55f, .60f, .5f, .34f, .22f, .12f}, d[] = {42, 52, 70, 95, 130, 180};
    for (int i = 0; i < 6; i++) mode(w, at, f[i] * p, d[i], a[i] * amp);
  }  // seven plies of maple, struck
  void ring(Wave &w, float at, float amp, float p, float sus) {
    static const float f[] = {612, 1130, 1874, 2790, 4120, 5630}, a[] = {.35f, .42f, .34f, .26f, .16f, .09f}, d[] = {13, 15, 19, 26, 34, 46};
    for (int i = 0; i < 6; i++) mode(w, at, f[i] * p, d[i] / sus, a[i] * amp);
  }

  // A person: glottal pulses with breath, pushed through four formants that glide between two or three vowels.
  struct Vowel {
    float f1, f2, f3;
  };
  enum { V_A, V_E, V_I, V_O, V_U, V_AE };
  void voice(Wave &w, float at, float dur, float f0, float f1, std::initializer_list<int> vow, float size, float amp, float breath, float hStart = 0);
  static void room(Wave &w, float amt);

  std::vector<Wave> make(int kind);
  void drop(Wave &w, float at, float f, float amp);
  void crowd(std::vector<Wave> &out, int v, bool happy);
};
