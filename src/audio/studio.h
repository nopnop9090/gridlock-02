// GRIDLOCK '02 - the instruments
#pragma once
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <vector>

#include "core/random.h"
#include "audio/synth.h"
#include "audio/mouth.h"

// ---- the studio -------------------------------------------------------------
inline float hzOf(float midi) { return 440 * powf(2, (midi - 69) / 12); }

struct Verb {  // eight crossing delay lines
  float line[8][4096] = {}, lp[8] = {};
  int at = 0;
  float len = 1, keep = .8f, damp = .4f;
  void set(float size, float k, float d);
  void run(float in, float &l, float &r);
};

struct Tap {
  std::vector<float> b;
  int at = 0;
  Tap() : b(65536, 0.f) {}
  float get(float d) const;
  void put(float x);
};

struct Amp {  // a hot valve amplifier and its loudspeaker
  Svf hp, c1, c2, pk, dip;
  float last = 0, dc = 0;
  bool on = false;
  float run(float x, float g);
};

enum Drum {
  D_KICK,
  D_SNARE,
  D_GHOST,
  D_HAT,
  D_OPEN,
  D_RIDE,
  D_CRASH,
  D_TOM1,
  D_TOM2,
  D_TOM3,
  D_CLAP,
  D_RIM,
  D_SHAKER,
  D_TAMB,
  D_CONGA,
  D_TUMBA,
  D_SLAP,
  D_MUTE,
  D_BELL,
  D_BELL2,
  D_CLAVE,
  D_GUIRO,
  D_TIMB1,
  D_TIMB2,
  D_SHELL,
  D_TAP,
  D_SWISH,
  DRUMS
};

enum Track { TR_DRUM, TR_BASS, TR_KEYS, TR_GTR, TR_LEAD, TR_VOX, TRACKS };
enum Kitty { KIT_FUNK, KIT_CLUB, KIT_ROCK, KIT_LATIN, KIT_JAZZ, KIT_DEM };

struct Studio {
  static constexpr float SR = 44100;
  enum { CAP = 44100 * 9 };
  std::vector<float> L[TRACKS], R[TRACKS];
  Hiss nz{5};
  Rng r{1};
  Wave kit[DRUMS];
  Mouth mouth{3};
  float S = .1f, sw = 0;
  int kitNow = -1, hot = CAP;  // S: length of a sixteenth, sw: how late the off-beats come. hot: how much of the tracks may hold sound
  Verb verb;
  Tap echoL, echoR, cho;
  Amp ampL, ampR;
  Svf f1, f2, f3, f4, f5, f6;
  float duck = 1, lfo = 0, agc = 1, rms = .1f, lim = 1, ap[2][4] = {};
  Svf tilt[4];
  Studio() {
    for (auto &v : L) v.assign(CAP, 0.f);
    for (auto &v : R) v.assign(CAP, 0.f);
  }
  void wipe();
  void shift(int n);
  float T(float step) const {
    int s = (int)floorf(step);
    return (step + ((s & 1) ? sw : 0)) * S;
  }  // when a sixteenth falls, in seconds from the start of the bar
  struct Out {
    float *l, *r;
    int n;
    float a, b;
  };
  Out out(int tr, float t, float dur, float v, float pan);

  // ---- drums ----
  void metal(Wave &w, float f, float d, float hp, float mixN);
  void skin(Wave &w, float f, float bend, float d, float a, float bd = 40);
  void fizz(Wave &w, float f, float q, float d, float a, float att = 3000, bool hp = false);
  void drums(int style);
  void hit(int d, float t, float v, float pan = 0, float pitch = 1, float cut = 9);
  void line(const char *s, int d, float v, float pan = 0, int open = -1, int from = 0, float human = .004f);

  // ---- strings ----
  // A plucked string: a burst of noise runs round a delay line and loses its edge on every lap. T60: seconds to fade, bright 0..1, pos: where it is picked.
  template <class F>
  void string_(float t, float dur, float m, float v, float T60, float bright, float pos, F &&sink) {
    float f = hzOf(m), damp_ = .5f * (1 - .85f * bright), P = SR / f - damp_, g = powf(10, -3 * P / SR / T60);
    int N = (int)P;
    float fr = P - N;
    float buf[2048] = {};
    if (N < 4 || N > 2000) return;
    float lp = 0, k = .15f + .8f * bright * (.5f + .5f * v), pr = 0;
    std::vector<float> e(N + 1);
    for (float &x : e) {
      lp += (nz() - lp) * k;
      x = lp;
    }
    int d = std::max(1, (int)(N * pos));
    for (int i = 0; i <= N; i++) buf[i] = (e[i] - (i >= d ? e[i - d] : 0) * .8f) * v / sqrtf(k);
    int w = N + 1, n = (int)(dur * SR), rel = 900;
    int i0 = std::max(0, (int)(t * SR));
    for (int i = 0; i < n + rel && i0 + i < CAP; i++) {
      float a = buf[(w - N) & 2047], b = buf[(w - N - 1) & 2047], x = a + (b - a) * fr, y = (x * (1 - damp_) + pr * damp_) * (i < n ? g : g * .985f);
      pr = x;
      buf[w & 2047] = y;
      w++;
      sink(i0 + i, y * (i < n ? 1 : (float)(n + rel - i) / rel) * std::min(1.f, i / 24.f));
    }
  }
  void guitar(float t, float dur, float m, float v, float pan, float bright = .75f, float T60 = 1.6f);
  void strum(float t, float dur, std::initializer_list<float> ms, float v, float pan, float bright, float T60, bool up = false, float gap = .006f);
  void power(float t, float dur, float root, float v, bool mute = false, bool third = false);

  // ---- basses ----
  enum BassKind { B_FINGER, B_PICK, B_DISCO, B_UPRIGHT, B_SYNTH };
  void bass(int kind, float t, float dur, float m, float v);

  // ---- keys ----
  void partial(const Out &o, float f, float decay, float a, float rel, float dur);
  void piano(float t, float dur, float m, float v, float pan = 0);
  void rhodes(float t, float dur, float m, float v, float pan = 0, int tr = TR_KEYS);
  void vibes(float t, float dur, float m, float v, float pan = 0);
  void organ(float t, float dur, float m, float v, float pan = 0);

  // ---- bowed, blown and sung ----
  struct Syn {
    float a = .01f, rel = .1f, cut0 = 400, cut1 = 3000, fall = 4, q = .8f, det = .006f, vib = 0, scoop = 0, drop = 0;
    int n = 3;
  };  // attack, release, filter at the start and at its height, how fast it closes again, detune, vibrato, slide in from below and off at the end
  void synth(int tr, float t, float dur, float m, float v, float pan, const Syn &s);
  void brass(float t, float dur, std::initializer_list<float> ms, float v, float drop = 0);
  void strings(float t, float dur, std::initializer_list<float> ms, float v, float a = .18f);
  void wind(int kind, float t, float dur, float m, float v, float pan = 0, float slide = 0);
  void vox(float t, float dur, float m, float v, const char *vow, float size, float pan = 0, float breath = .05f, int tr = TR_VOX);
  void gang(float t, float dur, float m, float v, const char *vow, int n = 5);
  void say(float t, const char *s, const Mouth::Voice &q, float v, const float *tune = nullptr);
  void scratch(float t, float dur, float v, int strokes, float base = 240);
  void riser(float t, float dur, float v, bool down = false);
};
