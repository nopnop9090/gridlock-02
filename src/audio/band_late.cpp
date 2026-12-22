// GRIDLOCK '02 - the stations of the radio: salsa, jazz, talk

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "audio/synth.h"
#include "audio/mouth.h"
#include "audio/studio.h"
#include "audio/band.h"

// ---- LA CANDELA: a salsa band, and on the other side of the record a dembow ----
void Band::salsa(int v, int b) {
  const bool alt = v % 4 == 2;
  K = alt ? 48 : 45;
  sw = 0;
  static const float A[2][4][4] = {{{0, 3, 7, 12}, {-2, 2, 5, 10}, {-4, 0, 3, 8}, {-5, -1, 2, 7}},
                                   {{0, 4, 7, 12}, {-3, 0, 4, 9}, {2, 5, 9, 14}, {-5, -1, 5, 7}}},
                     B[2][4][4] = {{{0, 3, 7, 12}, {5, 8, 12, 17}, {-5, -1, 2, 7}, {-5, -1, 5, 7}},
                                   {{0, 4, 7, 12}, {5, 9, 12, 17}, {7, 11, 14, 17}, {5, 9, 12, 17}}};
  const int q = b % 4;
  const bool three = b & 1, theme = in(b, 8, 16), song = in(b, 16, 32), coro = in(b, 32, 48) || in(b, 64, 72) || in(b, 76, 84),
             mambo = in(b, 48, 56) || in(b, 72, 84), solo = in(b, 56, 64), out_ = b >= 84, hot_ = coro || mambo || solo;
  const auto &P = theme || song ? A[alt] : B[alt];
  const float *h = P[q], *nx = P[(q + 1) % 4];
  auto e = [&](int i) { return T(i * 2.f); };
  // hand drums, bells and sticks; the clave decides everything
  if (b >= 4 && !out_) {
    static const float cg[8] = {.28f, .16f, .75f, .16f, .28f, .16f, .85f, .75f};
    static const int cd[8] = {D_MUTE, D_MUTE, D_SLAP, D_MUTE, D_MUTE, D_MUTE, D_CONGA, D_CONGA};
    for (int i = 0; i < 8; i++) hit(cd[i], e(i) + r.r(-.003f, .003f), cg[i] * .75f * r.r(.9f, 1.05f), -.35f);
    if (three && b % 4 == 3) {
      hit(D_TUMBA, e(3), .6f, -.45f);
      hit(D_TUMBA, e(4), .45f, -.45f);
    }
    line("x.x.x.x.x.x.x.x.", D_SHAKER, .20f, .5f);
    if (q == 0 || q == 2) hit(D_GUIRO, e(0), .24f, .6f);
    hit(D_GUIRO, e(4), .20f, .6f);
    hit(D_GUIRO, e(2), .14f, .6f, 1.7f);
    hit(D_GUIRO, e(3), .14f, .6f, 1.7f);
  }
  line(three ? "x.....x.....x..." : "....x...x.......", D_CLAVE, .22f, .25f);
  if (b >= 4) {
    if (!hot_ && !out_)
      line(three ? "x...x.x...x...x." : "x...x...x.x...x.", D_SHELL, .34f, .3f);
    else if (!out_) {
      line("x.......x.......", D_BELL, .42f, .3f);
      line("....x.x.....x.x.", D_BELL2, .24f, .3f);
      if (mambo) line(three ? "..x...x...x.x..." : "x...x.x...x...x.", D_BELL2, .20f, -.2f);
    }
  }
  if (b % 8 == 7 || b == 47) {
    for (int i = 0; i < 8; i++) hit(i < 4 ? D_TIMB1 : D_TIMB2, T(8 + i + 0.f), .35f + .05f * i, .35f);
  }
  if (b == 8 || b == 48 || b == 72 || b == 32) {
    hit(D_CRASH, 0, .5f, .3f);
    hit(D_TIMB2, 0, .7f, .35f);
  }
  // bass: waits for the 'and' of two and is always early for the next chord
  if (b >= 4 && !out_) {
    bass(B_UPRIGHT, e(3), S * 5.6f, fold(K + h[2]), .95f);
    bass(B_UPRIGHT, e(6), S * 9.4f, fold(K + nx[0]), 1);
    if (b == 4 || b % 8 == 0) bass(B_UPRIGHT, 0, S * 5, fold(K + h[0]), .9f);
  }
  // piano: the same broken chords all night, both hands in octaves
  if (!out_) {
    static const int8_t G2[] = {0, 2, 3, 5, 7}, G3[] = {1, 3, 5, 7}, TN[2][5] = {{2, 1, 2, 3, 1}, {2, 3, 2, 1, 0}};
    const int8_t *g = three ? G3 : G2;
    for (int i = 0; i < (three ? 4 : 5); i++) {
      const float *c = g[i] == 7 ? nx : h;
      float m = K + 12 + c[TN[three][i]], vel = (solo ? .55f : theme || mambo ? .50f : .62f) * r.r(.9f, 1.05f);
      piano(e(g[i]), S * 1.7f, m, vel, .15f);
      piano(e(g[i]), S * 1.7f, m + 12, vel, .25f);
      if (g[i] == 0 || g[i] == 7) piano(e(g[i]), S * 1.7f, K + 12 + c[1], vel * .7f, .2f);
    }
  }
  if (solo) {
    Rng z(v * 77 + b);
    float m = K + 24 + h[z.i(4)];
    static const float SC[2][7] = {{0, 2, 3, 5, 7, 8, 11}, {0, 2, 4, 5, 7, 9, 11}};
    int deg = z.i(7) + 7;
    for (int i = (int)z.i(2); i < 8; i += z.chance(.72f) ? 1 : 2) {
      deg = std::max(3, std::min(17, deg + (z.chance(.5f) ? 1 : -1) * (1 + z.i(2))));
      m = K + 12 + SC[alt][deg % 7] + 12 * (deg / 7);
      piano(e(i), S * 1.6f, m, .75f, .2f);
      if (q == 3) piano(e(i), S * 1.6f, m + 12, .7f, .3f);
    }
  }
  // the horns
  static const Riff TH[2][4] = {{{{0, 5, 12}, {6, 2, 15}, {8, 5, 19}, {14, 5, 17}},
                                 {{4, 2, 14}, {6, 2, 15}, {8, 6, 17}, {14, 6, 15}},
                                 {{6, 2, 12}, {8, 3, 15}, {12, 2, 14}, {14, 4, 11}},
                                 {{4, 2, 11}, {6, 2, 14}, {8, 7, 19}}},
                                {{{0, 4, 16}, {6, 2, 19}, {8, 5, 24}, {14, 5, 21}},
                                 {{4, 2, 19}, {6, 2, 16}, {8, 6, 21}, {14, 5, 21}},
                                 {{4, 2, 17}, {6, 2, 14}, {8, 5, 17}, {14, 4, 19}},
                                 {{4, 2, 17}, {6, 2, 14}, {8, 7, 11}}}},
                    MB_[2][4] = {{{{2, 1, 12}, {4, 1, 15}, {6, 3, 19}, {10, 1, 19}, {12, 1, 17}, {14, 4, 20}},
                                  {{6, 1, 17}, {8, 1, 20}, {10, 3, 24}, {14, 4, 23}},
                                  {{4, 1, 19}, {6, 1, 17}, {8, 1, 14}, {10, 4, 11}},
                                  {{0, 1.5f, 14}, {2, 1.5f, 17}, {6, 3, 14}, {12, 1, 11}, {14, 2, 12}}},
                                 {{{2, 1, 12}, {4, 1, 16}, {6, 3, 19}, {10, 1, 21}, {12, 1, 19}, {14, 4, 21}},
                                  {{6, 1, 21}, {8, 1, 24}, {10, 3, 21}, {14, 4, 23}},
                                  {{4, 1, 23}, {6, 1, 19}, {8, 1, 17}, {10, 4, 14}},
                                  {{0, 1.5f, 12}, {2, 1.5f, 17}, {6, 3, 21}, {12, 1, 19}, {14, 2, 16}}}};
  auto under = [&](float n, float at = 0) {
    const float *c = at >= 14 ? nx : h;
    float best = n - 12;
    for (int k = 0; k < 4; k++)
      for (int o = -1; o < 3; o++) {
        float x = c[k] + 12 * o;
        if (x <= n - 3 && x > best) best = x;
      }
    return best;
  };
  if (theme || mambo)
    for (auto &n : (theme ? TH : MB_)[alt][q]) brass(T(n.s), n.len * S * .82f, {K + 12 + n.n, K + 12 + under(n.n, n.s), K + n.n}, theme ? .55f : .72f, 0);
  // the singer and the choir: "can-de-la!"
  static const Riff LD[2][4] = {{{{4, 2, 12}, {6, 2, 12}, {8, 2, 15}, {10, 5, 14}},
                                 {{2, 2, 10}, {4, 2, 14}, {6, 6, 10}},
                                 {{4, 2, 8}, {6, 2, 12}, {8, 2, 15}, {10, 5, 12}},
                                 {{2, 2, 11}, {4, 2, 14}, {6, 8, 11}}},
                                {{{4, 2, 7}, {6, 2, 12}, {8, 2, 16}, {10, 5, 14}},
                                 {{2, 2, 12}, {4, 2, 9}, {6, 6, 12}},
                                 {{4, 2, 9}, {6, 2, 14}, {8, 2, 17}, {10, 5, 14}},
                                 {{2, 2, 11}, {4, 2, 14}, {6, 8, 7}}}};
  static const char *LV[] = {"da", "le", "ro", "mi", "ya", "ko", "ne", "la"};
  if (song) {
    int k = b * 3 + v;
    for (auto &n : LD[alt][q]) vox(T(n.s), n.len * S * 1.02f, K + 12 + n.n, 1.05f, LV[k++ % 8], 1.02f, 0, .05f);
  }
  if (coro && q < 2) {
    static const Riff CO[2][2] = {{{{4, 2, 12}, {6, 2, 12}, {8, 6, 15}}, {{2, 2, 12}, {4, 2, 17}, {6, 8, 15}}},
                                  {{{4, 2, 12}, {6, 2, 12}, {8, 6, 16}}, {{2, 2, 17}, {4, 2, 21}, {6, 8, 17}}}};
    int k = 0;
    static const char *CV[] = {"ka", "de", "la"};
    for (auto &n : CO[alt][q]) {
      gang(T(n.s), n.len * S * .95f, K + n.n, 1.0f, CV[k], 4);
      gang(T(n.s), n.len * S * .95f, K + under(n.n), .7f, CV[k++], 3);
    }
  } else if (coro && !mambo && in(b, 32, 48)) {
    static const Riff AD[2] = {{{0, 2, 19}, {2, 2, 23}, {4, 4, 26}, {10, 2, 23}, {12, 3, 20}}, {{2, 2, 19}, {4, 2, 17}, {6, 2, 14}, {8, 6, 11}}};
    for (auto &n : AD[q - 2]) wind(2, T(n.s), n.len * S * .9f, K + 12 + n.n + (alt && (n.n == 20 || n.n == 11)), .75f, -.2f);
  }
  if (out_) {
    static const Riff EN[4] = {{{0, 1, 12}, {2, 1, 12}, {6, 1, 15}, {8, 1, 14}, {12, 1, 12}},
                               {{0, 1, 11}, {4, 1, 14}, {6, 1, 17}, {8, 1, 19}},
                               {{0, 1, 12}, {2, 1, 12}, {6, 1, 15}, {8, 1, 14}, {12, 1, 12}},
                               {{0, 1.5f, 19}, {4, 3, 24}}};
    for (auto &n : EN[q]) {
      float m = n.n + (alt && n.n == 15 ? 1 : 0);
      brass(T(n.s), n.len * S, {K + 12 + m, K + m}, .8f);
      piano(T(n.s), S * 1.5f, K + 12 + m, .8f);
      piano(T(n.s), S * 1.5f, K + m, .8f);
      bass(B_UPRIGHT, T(n.s), S * 1.6f, fold(K + m), 1);
      hit(D_TIMB2, T(n.s), .5f, .3f);
    }
    if (q == 3) {
      hit(D_CRASH, T(4), .8f);
      gang(T(4), .3f, K + 12, 1, "ei");
    }
  }
}

float Band::fold(float m) {
  while (m > 40) m -= 12;
  while (m < 29) m += 12;
  return m;
}

void Band::dembow(int v, int b) {
  K = v % 4 == 1 ? 45 : 42;
  sw = 0;
  static const float P[2][4][4] = {{{0, 3, 7, 12}, {-4, 0, 3, 8}, {3, 7, 10, 15}, {-2, 2, 5, 10}},
                                   {{0, 3, 7, 12}, {5, 8, 12, 17}, {-4, 0, 3, 8}, {-5, -1, 2, 7}}};
  const auto &pr = P[v / 2 & 1];
  const float *h = pr[b % 4];
  const bool intro = b < 4, verse = in(b, 4, 12) || in(b, 20, 28), hook = in(b, 12, 20) || in(b, 32, 44), brk = in(b, 28, 32);
  const int q = b % 4;
  if (!intro && !(brk && b < 30)) {
    for (int i = 0; i < 16; i += 4) kick(T((float)i), .95f);
    line("...x..x....x..x.", D_SNARE, .55f);
    line("...x..x....x..x.", D_TIMB1, .30f, .2f);
  }
  if (b >= 2) line("x.x.x.x.x.x.x.x.", D_HAT, .26f, .2f);
  if (hook) line("..x...x...x...x.", D_SHAKER, .3f, -.3f);
  if (b % 8 == 7) line("..........xxxxxx", D_TIMB2, .5f, .3f);
  if (b >= 36 && hook)
    for (int s : {2, 5, 13}) brass(T((float)s), S * .8f, {K + 12 + h[1], K + 12 + h[2]}, .40f);
  if (b == 4 || b == 12 || b == 20 || b == 32) hit(D_CRASH, 0, .45f);
  if (!intro && !brk)
    for (auto &n : Riff{{0, 2.6f, 0}, {3, 2.6f, 0}, {6, 1.6f, 0}, {8, 2.6f, 0}, {11, 2.6f, 7}, {14, 1.6f, 12}}) {
      float m = h[0] + (n.n == 7 ? h[2] - h[0] : n.n);
      bass(B_SYNTH, T(n.s), n.len * S, K - 12 + m + (K - 12 + m < 28 ? 12 : 0), .95f);
    }
  for (int i = 0; i < 16; i += 2) {
    static const int8_t o[8] = {0, 2, 1, 2, 3, 2, 1, 2};
    float m = K + 24 + h[o[i / 2]];
    if (!(i & 1))
      synth(TR_KEYS, T((float)i), S * .8f, m, (hook ? .26f : .36f) * (i % 8 == 0 ? 1.2f : 1), i & 4 ? .4f : -.4f,
            {.003f, .16f, 500, 3600, 9, 1.4f, .008f, 0, 0, 0, 2});
  }
  if (hook || brk) strings(0, S * 16, {K + 12 + h[0], K + 12 + h[1], K + 12 + h[2]}, .26f, .10f);
  static const Riff ME[4] = {{{0, 3, 12}, {3, 3, 15}, {6, 2, 14}, {8, 3, 12}, {11, 4, 10}},
                             {{0, 3, 12}, {3, 3, 15}, {6, 2, 17}, {8, 7, 15}},
                             {{0, 3, 19}, {3, 3, 17}, {6, 2, 15}, {8, 3, 17}, {11, 4, 15}},
                             {{0, 3, 14}, {3, 3, 12}, {6, 2, 10}, {8, 7, 14}}};
  if (hook) {
    int k = b;
    static const char *VW[] = {"da", "le", "ma", "ya", "mu"};
    for (auto &n : ME[q]) {
      float m = n.n;
      if (q == 3 && (v / 2 & 1)) m = m == 12 ? 11 : m == 10 ? 7 : m;
      vox(T(n.s), n.len * S * .95f, K + 12 + m, .85f, VW[k++ % 5], 1.02f);
      synth(TR_LEAD, T(n.s), n.len * S * .9f, K + 24 + m, .30f, .2f, {.01f, .08f, 700, 3900, 2, 1.2f, .010f, .004f, 0, 0, 3});
    }
  }
  static const char *RP[] = {"d'ale k'on la k'aye mami, s'ube el v'olumen", "la n'oCe es l'arga, i la l'una nos m'ira",
                             "n'ueva y'ork no d'uerme, el b'ajo ret'umba",  "kand'ela en la r'adio, k'andela en la r'umba",
                             "m'ueve los p'ies, k'e la s'ala se pr'ende",   "d'esde el pu'ente se 've la siud'ad enSend'ida",
                             "s'uave, s'uave, ke n'adie se v'aya",          "b'aila komig'o, asta k'e salga el s'ol"};
  if (verse) fit(T(.5f), 14.5f * S, RP[(b + v) % 8], {v % 4 == 1 ? 138.f : 215.f, v % 4 == 1 ? 1 : 1.15f, 1, .05f, 1.4f}, .66f);
  if (hook && q == 3)
    for (int i : {8, 11, 14}) gang(T((float)i), .16f, K + 7, .7f, "ei", 4);
  if (brk && b == 31) riser(0, S * 16, .4f);
  if (b == 43) gang(T(8), .5f, K + 12 + h[0], .9f, "ei");
}

// ---- BLUE HOUR: brushes, a walking bass and a horn with a sock in it --------
void Band::blue(int v, int b) {
  struct C {
    float root;
    int8_t t[4];
  };
  static const C DM = {0, {15, 19, 22, 26}}, BM = {-3, {15, 19, 21, 24}}, BB = {-4, {12, 15, 19, 26}}, A7 = {-5, {17, 23, 27, 32}},
                 FM = {3, {18, 22, 25, 29}}, B13 = {-4, {18, 22, 24, 29}}, EB = {1, {17, 20, 24, 27}}, A9 = {-5, {17, 20, 23, 26}},
                 GM = {5, {20, 24, 27, 31}}, C13 = {-2, {20, 24, 26, 31}}, FJ = {3, {19, 22, 26, 29}}, EM = {2, {17, 20, 24, 26}};
  static const C *CH[2][8][2] = {{{&DM, &DM}, {&BM, &BM}, {&BB, &BB}, {&A7, &A7}, {&DM, &DM}, {&FM, &B13}, {&EB, &EB}, {&A9, &A9}},
                                 {{&GM, &GM}, {&C13, &C13}, {&FJ, &FJ}, {&DM, &DM}, {&EM, &EM}, {&A9, &A9}, {&DM, &DM}, {&A7, &A7}}};
  K = oneOf({38, 36, 41, 39}, v % 4);
  const int part = b / 8, q = b % 8, B_ = part == 2;
  const bool end = b == 31;
  const C *c0 = end ? &DM : CH[B_][q][0], *c1 = end ? &DM : CH[B_][q][1], *n0 = CH[(b + 1) / 8 % 4 == 2][(b + 1) % 8][0];
  const float beat = S * 4;
  auto W = [&](float x) {
    float i = floorf(x), f = x - i;
    return (i + (f < .5f ? f * 1.333f : .667f + (f - .5f) * .667f)) * beat + r.r(-.006f, .006f);
  };
  for (int i = 0; i < 4; i++) {
    hit(D_SWISH, W((float)i) - .03f, i & 1 ? .34f : .22f, i & 1 ? .35f : -.35f, 1, beat);
    hit(D_RIDE, W((float)i), i & 1 ? .20f : .15f, .4f);
    if (i & 1) {
      hit(D_RIDE, W(i + .5f), .12f, .4f);
      hit(D_HAT, W((float)i), .16f, -.2f);
      hit(D_TAP, W((float)i), .28f);
    } else if (r.chance(.25f))
      hit(D_TAP, W(i + .5f), .14f);
    hit(D_KICK, W((float)i), i ? .10f : .20f);
  }
  if (q == 7) {
    hit(D_TAP, W(3.5f), .35f);
    hit(D_TAP, W(3), .3f);
  }
  if (b % 16 == 0) hit(D_CRASH, 0, .16f, .5f);
  // bass: two to the bar at first, then it goes for a walk
  const bool walk = part >= 1;
  if (!walk) {
    bass(B_UPRIGHT, W(0), beat * 1.9f, low(K + c0->root), .9f);
    bass(B_UPRIGHT, W(2), beat * 1.5f, low(K + (c1 != c0 ? c1->root : c0->root + 7)), .8f);
    if (q & 1) bass(B_UPRIGHT, W(3.5f), beat * .4f, low(K + n0->root) - 1, .55f);
  } else {
    float a = low(K + c0->root), z = low(K + n0->root), t3 = (float)c0->t[0] - c0->root - 12, f5 = 7;
    if (c0 == &BM || c0 == &EM) f5 = 6, t3 = 3;
    float w[4] = {a, a + t3, a + f5, z + (z > a ? -1 : 1)};
    if (c1 != c0) {
      w[2] = low(K + c1->root);
      w[1] = a + f5;
    }
    if (b & 1 && c1 == c0) std::swap(w[1], w[2]);
    for (int i = 0; i < 4; i++) bass(B_UPRIGHT, W((float)i), beat * .93f, w[i], i ? .82f : .95f);
    if (r.chance(.3f)) bass(B_UPRIGHT, W(1.5f), beat * .3f, w[1], .4f);
  }
  // the tune, relative to D
  static const Riff AT[8] = {{{0, 1.5f, 31}, {1.5f, .5f, 34}, {2, 1.9f, 38}},
                             {{0, 1, 36}, {1, .5f, 34}, {1.5f, .5f, 31}, {2, 1.9f, 33}},
                             {{0, 1.5f, 31}, {1.5f, .5f, 27}, {2, 1.8f, 26}},
                             {{1, .5f, 27}, {1.5f, .5f, 29}, {2, 1, 32}, {3, .9f, 31}},
                             {{0, 1.5f, 27}, {1.5f, .5f, 31}, {2, 1.9f, 36}},
                             {{0, 1, 34}, {1, .5f, 37}, {1.5f, .5f, 34}, {2, 1, 32}, {3, .9f, 29}},
                             {{0, .5f, 32}, {.5f, 2.9f, 36}},
                             {{0, 2, 31}, {3, .5f, 29}, {3.5f, .5f, 26}}},
                    BT[8] = {{{0, 1.5f, 32}, {1.5f, .5f, 36}, {2, 1.9f, 39}},
                             {{0, 1, 38}, {1, .5f, 36}, {1.5f, .5f, 34}, {2, 1.9f, 31}},
                             {{0, 1.5f, 34}, {1.5f, .5f, 38}, {2, 1.9f, 41}},
                             {{0, 1, 39}, {1, .5f, 38}, {1.5f, .5f, 36}, {2, 1.8f, 31}},
                             {{0, 1.5f, 32}, {1.5f, .5f, 36}, {2, 1.9f, 41}},
                             {{0, 1, 39}, {1, .5f, 38}, {1.5f, .5f, 35}, {2, 1, 32}, {3, .9f, 31}},
                             {{0, 3.2f, 36}},
                             {{2, .9f, 31}, {3, .9f, 35}}};
  // electric piano, never on the beat for long
  const int who = v & 1 ? (B_ ? 0 : 1) : (B_ ? 1 : 0);
  const bool solo = v % 3 == 2 && part < 2;
  const Riff &tune = B_ ? BT[q] : AT[q];
  auto rub = [&](float m) {
    if (!solo)
      for (auto &n : tune) {
        float d = fabsf(m - n.n + (who == 1 ? 12 : 0));
        if (d == 1 || d == 13) return true;
      }
    return false;
  };
  auto comp = [&](float x, float len_, const C *c, float g) {
    if (c == c0 && c1 != c0 && x < 2) len_ = std::min(len_, 1.95f - x);
    for (int i = 0; i < 4; i++)
      if (!rub(c->t[i])) rhodes(W(x) + i * .009f, len_ * beat, K + c->t[i], g, -.4f + i * .2f);
  };
  switch ((b * 5 + v) % 4) {
    case 0:
      comp(0, 1.4f, c0, .34f);
      comp(1.5f, c1 != c0 ? .4f : 2.2f, c0, .26f);
      break;
    case 1:
      comp(.5f, 1.4f, c0, .30f);
      comp(2.5f, 1.3f, c1, .28f);
      break;
    case 2:
      comp(0, 3.6f, c0, .30f);
      break;
    default:
      comp(1, .4f, c0, .24f);
      comp(1.5f, 1, c0, .28f);
      comp(3.5f, .9f, n0, .25f);
  }
  if (c1 != c0) comp(2, 1.6f, c1, .28f);
  if (!solo) {
    if (!(q == 7 && b == 31))
      for (auto &n : tune) {
        const float m = K + n.n - (who == 1 ? 12 : 0), late = part && n.len >= 1 && r.chance(.4f) ? .16f * beat : 0;
        if (late > 0 || (n.s > 0 && n.len > 1.6f && r.chance(.5f))) wind(who, W(n.s) + late - .085f, .08f, m - 1, .5f, who ? .15f : -.12f);
        wind(who, W(n.s) + .015f + late, n.len * beat * .96f - late, m, .80f * (n.s == floorf(n.s) ? 1 : .88f), who ? .15f : -.12f);
      }
    else
      wind(who, W(0), beat * 3.6f, K + 24 + (who ? -12 : 0) + 12, .7f);
  }
  // the vibraphone fills the gaps, or takes a chorus
  if (solo) {
    Rng z(v * 131 + b);
    int k = z.i(4);
    for (float x = z.chance(.3f) ? .5f : 0; x < 4; x += z.chance(.75f) ? .5f : 1) {
      const C *c = x < 2 ? c0 : c1;
      k = std::max(0, std::min(7, k + (z.chance(.55f) ? 1 : -1) * (1 + (z.chance(.2f) ? 1 : 0))));
      float m = K + 12 + c->t[k % 4] + 12 * (k / 4);
      vibes(W(x), beat * .8f, m, .5f * z.r(.7f, 1), .2f);
    }
  } else if (q == 3 || q == 7) {
    for (int i = 0; i < 4; i++) vibes(W(2 + i * .5f), beat, K + 24 + c1->t[i], .26f, .35f);
  }
}

float Band::low(float m) {
  while (m > 46) m -= 12;
  while (m < 31) m += 12;
  return m;
}

// ---- CHATTER: a host who knows everything, callers who know better ----------
void Band::chatter(int v, int b) {
  static const char *HOST[] = {"y'ou ar 'on DU 'Er, 'ei Em s'evUn s'evUnti",
                               "l'et mi t'el yu s'UmTIN UbaUt p'IjUnz",
                               "n'obUdi p'arks In DIs t'aun, DeI jUst g'iv Up",
                               "aI h'Ad U b'eigUl t'udei, 'End aI w'ept",
                               "DU br'IJ Iz k'lozd, DU t'UnUl Iz k'lozd, st'ei h'oum",
                               "w'Uts yOr p'oint, k'OlUr, w'i hAv ten s'ekUndz",
                               "DU r'ent Iz t'u h'ai, 'End so Iz mai s'IstUr",
                               "aI sei: m'or hidrUnts, l'es bUroukrUsi",
                               "k'Olz! aI w'ont k'Olz! nU wUn Iz l'IsUnIN"},
                    *CALL[] = {"h'ai, l'oN taim l'IsUnUr, f'Rst taim k'OlUr",
                               "D'e tuk mai k'ar, 'End D'en Dei tuk mai sp'at",
                               "d'id yu s'i DU g'ai 'on DU skeitbOrd, UnbEl'ivUbUl",
                               "D'er Iz st'im k'UmIN 'aut Ov mai str'it",
                               "aI w'Ont mai m'UNi b'Ak frUm DU h'at d'Og m'An",
                               "'Its DU sk'eitUrz, 'Its Olweiz DU sk'eitUrz",
                               "'ei, aI d'raiv U k'Ab, d'ont t'Ok t'u mi UbaUt tr'AfIk",
                               "h'Elou? 'Am aI 'on? h'Elou?"};
  const float L_ = 3.2f;
  const int n = b + v * 30;
  const bool caller = b % 3 == 1;
  if (b == 0) {
    jingle(ST_CHATTER, .1f);
    say(2.1f, "C'AtUr s'evUn s'evUnti", {118, .96f, 1, .03f, 1.4f}, .9f);
    return;
  }
  if (caller) {
    Rng z(n * 7 + 1);
    float f = z.chance(.5f) ? z.r(190, 260) : z.r(105, 160);
    hit(D_RIM, .05f, .25f);
    say(.25f, CALL[(n / 3) % 8], {f, f > 180 ? 1.16f : .97f + z.r(-.05f, .08f), 1.08f, .08f, 1.7f}, .72f);
  } else
    say(.1f, HOST[(n * 5 + b / 3) % 9], {112, .94f, 1.12f, .03f, 1.6f}, .95f);
  if (b % 6 == 5)
    for (int i = 0; i < 5; i++) vox(L_ - 1.3f + i * .17f, .10f, 48 - i, .5f, "ha", .95f);  // he laughs at his own jokes
}

// ---- between the tunes ------------------------------------------------------
// The station's four notes, sung in three parts.
void Band::jingle(int st, float t) {
  static const float N[ST_N][5] = {{}, {0, 3, 5, 7, 12}, {0, 7, 5, 9, 12}, {0, 4, 7, 4, 12}, {0, 3, 8, 7, 12}, {0, 2, 7, 11, 14}, {0, 5, 4, 7, 5}, {}};
  static const char *V[5] = {"da", "la", "wi", "du", "ya"};
  const float *n = N[st], g = st == ST_BLUE ? .34f : .20f;
  for (int i = 0; i < 5; i++) {
    float d = i == 4 ? g * 4 : g * .95f, b = (st == ST_BLUE ? 53 : 57) + n[i];
    for (float iv : {0.f, i & 1 ? 3.f : 4.f, 7.f}) vox(t + i * g, d, b + iv, .55f, V[i], iv > 0 ? 1.12f : 1, -.4f + iv * .11f, .06f);
    bell_(t + i * g, b + 24, .16f);
  }
}

void Band::bell_(float t, float m, float v) {
  Out o = out(TR_LEAD, t, 1.1f, v, .1f);
  partial(o, hzOf(m), 4, .6f, .2f, .9f);
  partial(o, hzOf(m) * 2.76f, 9, .3f, .2f, .9f);
  partial(o, hzOf(m) * 5.4f, 16, .16f, .2f, .9f);
}

void Band::talk(int st, int v, int b) {
  static const char *W1[ST_N][3] = {
      {},
      {"y'ou, D'Is Iz kr'eit n'ainti TR'i", "kr'eit d'IgIN, Ol n'ait l'ON, 'ou y'e:", "n'ainti TR'i s'evUn, k'ip It sp'InIN"},
      {"m'IrUrb'Ol! n'ainti n'ain w'Un!", "DU l'aits Ar 'on, 'End yu Ar d'AnsIN", "st'ei 'on DU fl'or, wIT m'IrUrb'Ol"},
      {"g'UtUr r'eidio! t'Rn It 'Up!", "l'aud, f'Ast, 'End 'aut Ov t'un, g'UtUr r'eidio", "w'an 'ou w'Un, kOl y'or m'Um"},
      {"l'a k'ande:la! n'ob'enta i s'iete tr'es!", "k'e k'alor, k'e s'abor, l'a k'ande:la", "p'ara t'oda la s'iud'ad, l'a k'ande:la"},
      {"D'Is Iz DU bl'u 'aur", "It Iz l'eit, 'End yu Ar st'Il Uw'eik", "'eiti 'eit f'aiv, bl'u 'aur"},
      {"w'i Ar b'Ak In U m'omUnt", "DU w'eDUr, r'ein, m'eibi", "s'evUn s'evUnti, C'AtUr"},
      {}};
  static const Mouth::Voice VO[ST_N] = {{},
                                        {112, .95f, 1.05f, .05f, 1.7f},
                                        {248, 1.17f, 1.12f, .05f, 1.9f},
                                        {168, 1.02f, 1.3f, .14f, 2.0f},
                                        {128, .96f, 1.18f, .04f, 2.0f},
                                        {164, 1.12f, .76f, .16f, .8f},
                                        {112, .94f, 1.12f, .03f, 1.6f},
                                        {}};
  const int n = form(st, v).brk;
  const float bl = barLen(st, v);
  static const float LEAD[ST_N] = {0, .3f, .3f, .2f, .2f, .9f, .1f, 0};
  // a bed of drums and bass under the voice
  if (st == ST_CRATE) {
    K = 38;
    sw = .2f;
    line("x..x...x..x.....", D_KICK, .8f);
    line("....x.......x...", D_SNARE, .6f);
    line("x.x.x.x.x.x.x.x.", D_HAT, .3f);
    for (auto &q : Riff{{0, 3, 0}, {3, 2, 0}, {7, 2, -2}, {10, 3, 3}}) bass(B_FINGER, T(q.s), q.len * S * .9f, K + q.n, .6f);
  }
  if (st == ST_MIRROR) {
    K = 45;
    for (int i = 0; i < 16; i += 4) kick(T((float)i), .8f);
    line("..x...x...x...x.", D_OPEN, .3f);
    for (int i = 0; i < 16; i += 2) bass(B_DISCO, T((float)i), S * 1.4f, K - 12 + (i & 2 ? 12 : 0) + (b & 1 ? 3 : 0), .6f);
  }
  if (st == ST_GUTTER) {
    K = 45;
    line("x.....x.x.x.....", D_KICK, .7f);
    line("....x.......x...", D_SNARE, .6f);
    line("x.x.x.x.x.x.x.x.", D_HAT, .3f);
    for (int i = 0; i < 16; i += 2) power(T((float)i), S * 1.6f, K - (b & 1 ? 5 : 0), .5f, true);
  }
  if (st == ST_CANDELA) {
    K = 45;
    sw = 0;
    if (v & 1) {
      for (int i = 0; i < 16; i += 4) kick(T((float)i), .7f);
      line("...x..x....x..x.", D_SNARE, .45f);
    } else {
      line("....x.......x.x.", D_CONGA, .6f, -.3f);
      line("..x.x...x.x.x...", D_SHELL, .3f, .3f);
      bass(B_UPRIGHT, T(6), S * 5, 40, .8f);
      bass(B_UPRIGHT, T(12), S * 8, 33, .8f);
    }
  }
  if (st == ST_BLUE) {
    K = 38;
    const float beat = S * 4;
    for (int i = 0; i < 4; i++) hit(D_SWISH, i * beat, .25f, i & 1 ? .3f : -.3f, 1, beat);
    for (int i = 0; i < 4; i++)
      rhodes(i * .02f, beat * 3.6f, K + (float)(b & 1 ? oneOf({17, 20, 23, 26}, i) : oneOf({15, 19, 22, 26}, i)), .28f, -.3f + i * .2f);
    bass(B_UPRIGHT, 0, beat * 3, b & 1 ? 33 : 38, .7f);
  }
  const float d = n * bl;
  if (b == 0) {
    say(LEAD[st], W1[st][v % 3], VO[st], .95f);
    if (st != ST_BLUE) riser(0, std::min(1.4f, bl), .35f, true);
  }
  float jt = d - (st == ST_BLUE ? 3.4f : 2.3f), mid = st == ST_BLUE ? 99 : d * .42f;
  int jb = std::min(n - 1, (int)(jt / bl)), mb_ = (int)(mid / bl);
  if (b == jb) jingle(st, jt - jb * bl);
  if (b == mb_ && st != ST_CHATTER) say(mid - mb_ * bl, W1[st][(v + 1) % 3], VO[st], .8f);
}

// Writes bar b of version v and mixes it. Returns the number of stereo frames put into o.
int Band::bar(int st, int v, int b, std::vector<float> &o) {
  const Form f = form(st, v);
  const bool brk = b >= f.bars;
  const float bl = barLen(st, v);
  S = bl / 16;
  r = Rng((uint32_t)(st * 100003 + v * 1009 + b));
  nz = Hiss(r.next() | 1);
  kicks = 0;
  sweepTo = 9000;
  lift = 1;
  sw = 0;
  drums(st == ST_CRATE ? KIT_FUNK : st == ST_MIRROR ? KIT_CLUB : st == ST_GUTTER ? KIT_ROCK : st == ST_CANDELA ? (v & 1 ? KIT_DEM : KIT_LATIN) : KIT_JAZZ);
  if (brk)
    talk(st, v, b - f.bars);
  else
    switch (st) {
      case ST_CRATE:
        crate(v, b);
        break;
      case ST_MIRROR:
        mirror(v, b);
        break;
      case ST_GUTTER:
        gutter(v, b);
        break;
      case ST_CANDELA:
        if (v & 1)
          dembow(v, b);
        else
          salsa(v, b);
        break;
      case ST_BLUE:
        blue(v, b);
        break;
      default:
        chatter(v, b);
    }
  int n = (int)((b + 1) * (double)bl * SR) - (int)(b * (double)bl * SR);
  o.resize(n * 2);
  desk(st, v, brk, o.data(), n);
  shift(n);
  return n;
}

// The mixing desk: levels, effects and the broadcast compressor of each station.
void Band::desk(int st, int v, bool brk, float *o, int n) {
  struct Lv {
    float t[TRACKS], room, size, keep, damp, trim, wide;
  };  // trim: so that every station seems equally loud (measured, -15.5 LUFS). wide: how much is added to the difference between left and right
  static const Lv LV[ST_N] = {{},
                              {{.62f, .62f, .60f, .50f, .55f, .62f}, .16f, .5f, .55f, .5f, 1.0f, 1.6f},
                              {{.60f, .52f, .52f, .42f, .60f, .62f}, .24f, .8f, .72f, .4f, 1.09f, 1.3f},
                              {{.66f, .60f, .55f, .52f, .55f, .62f}, .14f, .6f, .62f, .45f, .78f, 0},
                              {{.62f, .72f, .60f, .5f, .55f, .62f}, .20f, .8f, .72f, .35f, 1.04f, 1.1f},
                              {{.60f, .66f, .62f, .5f, .74f, .55f}, .30f, 1, .80f, .45f, .96f, 1.3f},
                              {{.5f, .5f, .5f, .5f, .4f, 1.0f}, .05f, .4f, .4f, .6f, .93f, 0},
                              {}};
  const Lv &q = LV[st];
  verb.set(q.size, q.keep, q.damp);
  const float dl = 3 * S * SR;
  f3.set(11000, .7f);
  f4.set(11000, .7f);
  tilt[0].set(3400, .6f);
  tilt[1].set(3400, .6f);
  tilt[2].set(75, .7f);
  tilt[3].set(75, .7f);
  const bool swept = st == ST_MIRROR;
  float cut = swept ? sweepTo : 9000;
  int kk = 0;
  float kt = 99;
  for (int i = 0; i < n; i++) {
    float dr = L[TR_DRUM][i], dR = R[TR_DRUM][i], bs = (L[TR_BASS][i] + R[TR_BASS][i]) * .5f, kl = L[TR_KEYS][i], kr = R[TR_KEYS][i], gl = L[TR_GTR][i],
          gr = R[TR_GTR][i], ll = L[TR_LEAD][i], lr = R[TR_LEAD][i], vl = L[TR_VOX][i], vr = R[TR_VOX][i];
    float t = i / SR;
    kt += 1 / SR;
    while (kk < kicks && t >= kickT[kk]) {
      kt = 0;
      kk++;
    }
    float pump = 1 - (swept                       ? .62f
                      : st == ST_CRATE            ? .22f
                      : st == ST_CANDELA && v & 1 ? .35f
                                                  : 0) *
                         expf(-kt * (swept ? 7.5f : 12)) * std::min(1.f, kt * 300);
    lfo += 1 / SR;
    if (lfo > 1000) lfo -= 1000;
    if (st == ST_CRATE) {
      if (i % 32 == 0) {
        float w = .5f + .5f * osc(t / (S * 8));
        f1.set(520 + 1700 * w, 2.6f);
        f2.set(520 + 1700 * w, 2.6f);
      }
      gl = f1.bp(gl) * 2.2f + gl * .25f;
      gr = f2.bp(gr) * 2.2f + gr * .25f;
      dr = tanhf(dr * 1.7f) * .8f;
      dR = tanhf(dR * 1.7f) * .8f;
    }
    if (st == ST_GUTTER) {
      gl = ampL.run(gl, 15) * .52f;
      gr = ampR.run(gr, 15) * .52f;
    }
    if (swept || st == ST_BLUE) {
      float g = .35f + .45f * (.5f + .5f * osc(lfo * (st == ST_BLUE ? .11f : .31f)));
      for (int c = 0; c < 2; c++) {
        float &x = c ? kr : kl, y = x;
        for (float &a : ap[c]) {
          float z = y - g * a;
          float w = a + g * z;
          a = z;
          y = w;
        }
        x = x * .7f + y * .6f;
      }
    }  // a slow phaser on the electric piano
    dr *= q.t[TR_DRUM];
    dR *= q.t[TR_DRUM];
    bs *= q.t[TR_BASS];
    kl *= q.t[TR_KEYS];
    kr *= q.t[TR_KEYS];
    gl *= q.t[TR_GTR];
    gr *= q.t[TR_GTR];
    ll *= q.t[TR_LEAD];
    lr *= q.t[TR_LEAD];
    vl *= q.t[TR_VOX];
    vr *= q.t[TR_VOX];
    if (st == ST_CHATTER) {
      float x = tanhf((vl + vr) * .8f);
      if (i == 0) {
        f1.set(320, .8f);
        f2.set(3100, .8f);
      }
      x = f2.lp(f1.hp(x)) + .004f * nz() + .0012f * osc(lfo * 120);
      vl = vr = x;
    }
    float under = brk && st != ST_CHATTER ? .42f : 1, mu = pump * under, bl_ = bs * mu + kl * mu + gl * mu + ll * mu,
          br_ = bs * mu + kr * mu + gr * mu + lr * mu;
    if (swept) {
      if (i % 32 == 0) {
        f5.set(cut, 1.3f);
        f6.set(cut, 1.3f);
      }
      if (cut < 8800) {
        bl_ = f5.lp(bl_);
        br_ = f6.lp(br_);
      }
    }
    float send = (kl + kr + ll + lr) * .5f * mu + (vl + vr) * .6f + (dr + dR) * .16f + (gl + gr) * .12f * (st != ST_GUTTER), eL = echoL.get(dl),
          eR = echoR.get(dl);
    echoL.put((ll + vl) * .30f + eR * .34f);
    echoR.put((lr + vr) * .30f + eL * .34f);
    float ek = st == ST_GUTTER || st == ST_CHATTER ? .12f : .38f, wl = 0, wr = 0;
    verb.run(send * q.room, wl, wr);
    float x = dr + bl_ + vl + eL * ek + wl, y = dR + br_ + vr + eR * ek + wr;
    const float side = (x - y) * .5f * q.wide;
    x += side;
    y -= side;
    // broadcast sound: everything ridden to the same loudness, then a soft ceiling
    float e2 = (x * x + y * y) * .5f;
    rms += (e2 - rms) * (e2 > rms ? .00012f : .00003f);
    if (i % 32 == 0) {
      float want = clampf(.20f * lift / sqrtf(rms + 1e-5f), .30f, 3.2f);
      agc += (want - agc) * .004f;
    }
    x *= agc;
    y *= agc;
    x += .55f * tilt[0].hp(x) - .28f * tilt[2].lp(x);
    y += .55f * tilt[1].hp(y) - .28f * tilt[3].lp(y);
    float pk = std::max(fabsf(x), fabsf(y)) * lim;
    if (pk > .82f)
      lim *= 1 - .05f * std::min(1.f, pk - .82f);
    else
      lim += (1 - lim) * .0001f;
    o[i * 2] = tanhf(f3.lp(x * lim) * 1.05f) * .90f * q.trim;
    o[i * 2 + 1] = tanhf(f4.lp(y * lim) * 1.05f) * .90f * q.trim;
  }
}

// Where station st is at time t (seconds since the world began): which version of the tune, which bar and how far into it.
void Band::tune(int st, double t, int &v, int &b, double &into) {
  double all = 0;
  for (int i = 0; i < 4; i++) {
    Form f = form(st, i);
    all += (f.bars + f.brk) * (double)barLen(st, i);
  }
  t = fmod(t, all * 3);
  if (t < 0) t += all * 3;
  v = 0;
  for (;;) {
    Form f = form(st, v);
    double d = (f.bars + f.brk) * (double)barLen(st, v);
    if (t < d) {
      b = (int)(t / barLen(st, v));
      into = t - b * (double)barLen(st, v);
      return;
    }
    t -= d;
    v++;
  }
}
