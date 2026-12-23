// GRIDLOCK '02 - a talking machine
#pragma once
#include <cstdint>

#include "core/random.h"
#include "audio/synth.h"

// ---- a talking machine ------------------------------------------------------
// Phonemes in, cartoon speech out: one buzzing larynx, four gliding formants and a hiss for the consonants. The street shouts with it, and so do the radio
// announcers.
//   a fAther  A cAt  e bEd  i bEEt  I bIt  o bOAt  O bOUght  u bOOt  U bUt  E thE  r bIRd   w y l R m n N   b d g p t k   s z S(h) C(h) j f v T(h) D(th in the)
//   h   ' stresses the next vowel   : lengthens the last sound   space and comma pause
struct Mouth {
  static constexpr float SR = 44100;
  struct Ph {
    char c;
    float f1, f2, f3, v, n, nf, d;
  };  // three formants, voicing, amount and pitch of noise, seconds
  struct Voice {
    float f0 = 120, size = 1, rate = 1, breath = .04f, swing = 1;
  };
  Hiss nz;
  Rng r;
  explicit Mouth(uint32_t seed = 5) : nz(seed * 7919 + 1), r(seed) {}
  static const Ph *find(char c);
  struct Seg {
    float t0, t1;
    const Ph *p;
    float stress;
    bool burst, pause, breathy;
  };
  float say(Wave &w, float at, const char *s, const Voice &q, float amp, const float *tune = nullptr);
};
