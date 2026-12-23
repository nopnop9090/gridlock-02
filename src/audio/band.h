// GRIDLOCK '02 - the stations of the radio: hip hop, disco, rock
#pragma once
#include <vector>

#include "audio/mouth.h"
#include "audio/studio.h"

// ---- the stations -----------------------------------------------------------
// Every station plays its own band live: a full arrangement of about two minutes, then the announcer, then the next version in another key with other riffs.
// All tunes are original.
enum Station { ST_OFF, ST_CRATE, ST_MIRROR, ST_GUTTER, ST_CANDELA, ST_BLUE, ST_CHATTER, ST_TAPE, ST_N };

inline const char *ST_NAME[ST_N] = {"RADIO OFF",       "CRATE 93.7",     "MIRRORBALL 99.1", "GUTTER RADIO 101",
                                    "LA CANDELA 97.3", "BLUE HOUR 88.5", "CHATTER 770 AM",  "SKATE TAPE"};

inline const char *ST_STYLE[ST_N] = {"",        "OLD-SCHOOL HIP-HOP", "FUNK AND DISCO HOUSE", "PUNK AND SKA", "SALSA AND REGGAETON", "LATE-NIGHT JAZZ", "TALK",
                                     "BOOM BAP"};

struct Band : Studio {
  struct Form {
    float bpm;
    int bars, brk;
  };  // tempo, length of the tune and of the break after it
  static Form form(int st, int v);
  static float barLen(int st, int v) { return 240 / form(st, v).bpm; }
  struct Nt {
    float s, len;
    float n;
  };  // step, length in steps, pitch
  typedef std::vector<Nt> Riff;
  int K = 0;
  float kickT[8] = {};
  int kicks = 0;
  void kick(float t, float v) {
    hit(D_KICK, t, v);
    if (kicks < 8) kickT[kicks++] = t;
  }
  static float safe(float n, const float *h, int c, bool strict = false);
  static bool in(int b, int a, int e) { return b >= a && b < e; }
  void fill(int d1, int d2, int d3, int from, float v);

  // ---- CRATE: breaks, a lazy bass, horns, a DJ and somebody who rhymes ----
  void crate(int v, int b);
  void fit(float t, float dur, const char *s, Mouth::Voice q, float v);

  // ---- MIRRORBALL: four on the floor ----
  float sweepTo = 9000, lift = 1;  // lift: how loud the broadcast compressor lets this bar be; without it every break is pulled up and no chorus ever lands
  void mirror(int v, int b);
  void robot(float t, float dur, float m, float v, const char *vow);

  // ---- GUTTER: up-strokes in the verse, everything in the chorus ----
  void gutter(int v, int b);

  // ---- LA CANDELA: a salsa band, and on the other side of the record a dembow ----
  void salsa(int v, int b);
  static float fold(float m);
  void dembow(int v, int b);

  // ---- BLUE HOUR: brushes, a walking bass and a horn with a sock in it ----
  void blue(int v, int b);
  static float low(float m);

  // ---- CHATTER: a host who knows everything, callers who know better ----
  void chatter(int v, int b);

  // ---- between the tunes ----
  void jingle(int st, float t);
  void bell_(float t, float m, float v);
  void talk(int st, int v, int b);

  int bar(int st, int v, int b, std::vector<float> &o);
  void desk(int st, int v, bool brk, float *o, int n);
  static void tune(int st, double t, int &v, int &b, double &into);
};
