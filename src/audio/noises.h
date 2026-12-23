// GRIDLOCK '02 - the noises of the city
#pragma once
#include <cmath>
#include <vector>

#include "core/random.h"
#include "audio/synth.h"
#include "audio/foley.h"
#include "audio/mouth.h"
#include "audio/zombie_voices.h"

struct Noises : Foley {
  enum { VOX = 10 };  // shouts per kind of voice: low ones first, then high ones
  static void drive(Wave &w, float g) {
    for (float &v : w) v = tanhf(v * g);
  }
  void crumple(Wave &w, float at, float T, int n, float amp, float p);
  void tinkle(Wave &w, float at, float T, int n, float amp);
  void clatter(Wave &w, float at, float amp, float p, int n = 6);
  void roar(Wave &w, float at, float f0, float f1, float close, float decay, float amp, float rough = 0);
  void sweep(Wave &w, float at, float d, float f0, float f1, float bend, float amp, float hiss = 0);
  void whoosh(Wave &w, float at, float d, float f0, float f1, float amp);
  void bell(Wave &w, float at, float f, float d, float a) {
    static const float q[] = {1, 2.01f, 2.98f, 4.2f, 5.43f}, g[] = {1, .5f, .36f, .22f, .12f};
    for (int i = 0; i < 5; i++) mode(w, at, f * q[i], d * (1 + i * .7f), a * g[i]);
  }
  void sing(Wave &w, float at, const char *s, float hz, float size, float amp, float rate = 1, float swing = 1) {
    Mouth m(r.next() & 0xffff);
    m.say(w, at, s, {hz, size, rate, .05f, swing}, amp);
  }

  std::vector<Wave> city(int kind);
  std::vector<Wave> dark(int kind);      // zombie time, night_sounds.cpp
  std::vector<Wave> breakage(int kind);  // breakage.cpp
  std::vector<Wave> arms(int kind);      // weapon_sounds.cpp
  void jingle(std::vector<Wave> &out, bool won);
  static float noteHz(int m) { return 440 * powf(2, (m - 69) / 12.f); }
  std::vector<Wave> get(int kind) {
    if (kind >= SX_Z_GROAN && kind <= SX_Z_EARTH) return zombieVoice(kind);
    std::vector<Wave> o = kind >= SX_MAGNUM ? arms(kind) : breakage(kind);
    if (o.empty()) o = dark(kind);
    if (o.empty()) o = city(kind);
    return o.empty() ? make(kind) : o;
  }
};
