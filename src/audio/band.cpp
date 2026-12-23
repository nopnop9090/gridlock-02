// GRIDLOCK '02 - the stations of the radio: hip hop, disco, rock
#include "audio/band.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/math.h"
#include "audio/mouth.h"
#include "audio/studio.h"

Band::Form Band::form(int st, int v) {
  switch (st) {
    case ST_CRATE:
      return {v & 1 ? 91.f : 96.f, 48, 4};
    case ST_MIRROR:
      return {v & 1 ? 121.f : 124.f, 64, 4};
    case ST_GUTTER:
      return {v & 1 ? 176.f : 184.f, 96, 6};
    case ST_CANDELA:
      return v & 1 ? Form{94, 44, 4} : Form{190, 88, 6};
    case ST_BLUE:
      return {v & 1 ? 84.f : 76.f, 32, 3};
    default:
      return {75, 30, 2};
  }
}

// A tune written over one harmony may meet another: a note a semitone above something in the chord moves to the nearest chord note that is not. strict: nor a
// semitone below.
float Band::safe(float n, const float *h, int c, bool strict) {
  auto rub = [&](float x) {
    for (int i = 0; i < c; i++) {
      int k = ((int)(x - h[i]) % 12 + 12) % 12;
      if (k == 1 || (strict && k == 11)) return true;
    }
    return false;
  };
  if (!rub(n)) return n;
  for (int d : {-1, 1, -2, 2, -3, 3, -4, 4})
    for (int i = 0; i < c; i++)
      if (((int)(n + d - h[i]) % 12 + 12) % 12 == 0 && !rub(n + d)) return n + d;
  return n;
}

void Band::fill(int d1, int d2, int d3, int from, float v) {
  static const int o[] = {0, 0, 1, 1, 2, 2};
  int n = 16 - from;
  const int d[] = {d1, d2, d3};
  for (int i = 0; i < n; i++)
    if (i % 3 != 2 || n < 6) hit(d[o[std::min(5, i * 6 / n)]], T((float)(from + i)), v * (.75f + .25f * i / n), -.4f + .8f * i / n);
}

// ---- CRATE: breaks, a lazy bass, horns, a DJ and somebody who rhymes --------
void Band::crate(int v, int b) {
  const bool alt = v & 1;
  K = oneOf({38, 36, 40, 33}, v % 4);
  sw = .20f;
  const int c = b % 2, q = b % 4;
  const bool verse = in(b, 4, 16) || in(b, 24, 36), hook = in(b, 16, 24) || in(b, 40, 48), brk = in(b, 36, 40), last = b == 47;
  lift = hook ? 1.06f : brk || b < 4 ? .85f : .96f;
  // drums
  static const char *KP[2][2] = {{"x..x...x..x...x.", "x..x..x...x..x.."}, {"x..x...x..x.....", "x..x..x.x.....x."}},
                    *SP[2] = {"....x..g.g..x..g", "....x.gg.g..x.gx"}, *HP[2] = {"x.x.x.x.x.x.x.o.", "xxx.x.xxx.x.xxo."};
  const char *k = KP[alt][c];
  const bool stop = b == 15 || b == 35;
  if (stop) k = "x..x..x.........";
  {
    for (int i = 0; i < 16; i++)
      if (k[i] == 'x') kick(T((float)i) + .002f, i ? .84f : 1);
    line(stop ? "....x...x.x.xxxx" : SP[q == 3], D_SNARE, .80f, 0, -1);
    line(HP[b / 8 & 1], D_HAT, .40f, .18f, D_OPEN);
  }
  if (b == 0 || b == 4 || b == 16 || b == 24 || b == 40) hit(D_CRASH, 0, .45f, -.2f);
  if (hook) line("....x.......x...", D_CLAP, .42f, .1f);
  if (hook || brk) line("..x...x...x...x.", D_TAMB, .22f, -.4f);
  if (brk) {
    line("x..x..x...x.x...", D_CONGA, .5f, -.4f);
    line("..x..x..xx...x.x", D_SLAP, .34f, -.35f);
    line("......xx......x.", D_TUMBA, .5f, -.45f);
  }
  // bass
  static const Riff BA[2][2] = {{{{0, 2, 0}, {3, 1, 0}, {6, 1, 3}, {7, 2, 5}, {10, 1, 7}, {11, 2, 10}, {14, 1, 12}},
                                 {{0, 2, -7}, {3, 1, -7}, {6, 2, -3}, {8, 1, 0}, {10, 2, 3}, {13, 1, 2}, {14, 2, -1}}},
                                {{{0, 3, 0}, {3, 1, 0}, {7, 2, 3}, {10, 3, 0}, {14, 2, -2}}, {{0, 3, -4}, {6, 2, -4}, {8, 3, -5}, {12, 1, -5}, {14, 2, -1}}}};
  if (b >= 2 && !stop)
    for (auto &n : BA[alt][c]) bass(B_FINGER, T(n.s), n.len * S * .9f, K + n.n, .8f);
  if (stop) bass(B_FINGER, 0, S * 5, K - 5, .9f);
  // electric piano: the ninth chord and its answer
  static const float CH[2][2][4] = {{{15, 19, 22, 26}, {15, 19, 21, 26}}, {{15, 19, 22, 26}, {15, 19, 22, 24}}};
  const float *h = CH[alt][c];
  auto comp = [&](float s, float len_, float g) {
    for (int i = 0; i < 4; i++) rhodes(T(s) + i * .005f, len_ * S, K + h[i], g, -.25f + i * .15f);
  };
  if (b >= 2 && !stop) {
    comp(0, 5, .36f);
    comp(6, 2, .26f);
    if (c && alt)
      for (int i = 0; i < 4; i++) rhodes(T(8), 5 * S, K + oneOf({11, 17, 19, 22}, i), .30f, -.25f + i * .15f);
    else
      comp(c ? 10 : 11, 3, .30f);
  }
  if (stop)
    for (int i = 0; i < 4; i++) rhodes(0, S * 6, K + 14 + oneOf({0, 5, 9, 12}, i), .34f, 0);
  // guitar: the pick hardly leaves the strings
  if (hook || (verse && b % 8 > 3)) {
    const char *g = "..x..xx...x.xx.x";
    for (int i = 0; i < 16; i++)
      if (g[i] == 'x')
        strum(T((float)i), .055f, {K + h[1] + 12, K + h[2] + 12, K + h[3] + 12}, i == 6 || i == 12 ? .55f : .30f, .55f, .95f, i == 6 || i == 12 ? .5f : .09f,
              i & 1, .003f);
  }
  // horns answer in the hook
  static const Riff HA[2][4] = {{{{0, 1, 7}, {2, 1, 7}, {3, 3, 10}, {8, 1, 12}, {10, 1, 10}, {11, 3, 7}},
                                 {{0, 1, 5}, {2, 1, 7}, {3, 2, 9}, {6, 5, 5}},
                                 {{0, 1, 7}, {2, 1, 7}, {3, 3, 10}, {8, 1, 12}, {10, 1, 14}, {11, 3, 15}},
                                 {{0, 1, 14}, {2, 1, 12}, {3, 2, 9}, {6, 6, 12}}},
                                {{{0, 3, 12}, {4, 1, 10}, {6, 2, 7}, {10, 1, 3}, {11, 3, 5}},
                                 {{0, 6, 3}, {8, 2, 7}, {11, 3, 5}},
                                 {{0, 3, 12}, {4, 1, 10}, {6, 2, 7}, {10, 1, 10}, {11, 3, 12}},
                                 {{0, 4, 15}, {6, 2, 12}, {8, 6, 14}}}};
  if (hook)
    for (auto &n : HA[alt][q]) {
      float m = n.len > 1 ? safe(n.n, h, 4) : n.n;
      brass(T(n.s), n.len * S * .85f, {K + 24 + m, K + 12 + m}, .50f, n.len > 4 ? .05f : 0);
    }
  if (hook)
    for (int i : {4, 12}) gang(T((float)i), .22f, K + 24 + safe(i == 4 ? 0.f : -2.f, h, 4), .85f, i == 4 ? "ei" : "ou");
  if ((verse && b % 4 == 3) || brk) {
    static const Riff FL = {{0, 2, 19}, {3, 1, 17}, {4, 3, 15}, {8, 1, 12}, {10, 2, 15}, {13, 3, 14}};
    for (auto &n : FL) wind(3, T(n.s), n.len * S * .9f, K + 24 + safe(n.n, h, 4), .34f, .3f);
  }
  // the DJ
  if (b == 1 || b == 3 || b == 38) {
    scratch(T(8), S * 3, .5f, 3);
    scratch(T(12), S * 3.6f, .55f, 4, 330);
  }
  if (b == 39 || b == 15 || b == 35) scratch(T(10), S * 5.5f, .5f, 6, 280);
  if (brk) {
    scratch(T(2), S * 2, .4f, 2);
    scratch(T(6), S * 2, .42f, 3, 300);
  }
  // the rhymes: a line a bar, squeezed to fit
  static const char *RAP[] = {
      "w'Ok DU bl'ak wIT DU m'Ap In mai p'akIt",   "b'its In mai h'edfonz, n'obUdi st'apIt",     "st'im frUm DU str'it, En DU k'Abz Ar y'elo",
      "kr'eit In DU tr'UNk, En DU b'eis so m'elo", "'eit ou kl'ak En DU s'Un gouz d'aun",        "l'audIst r'eidio 'Ol UkR'os t'aun",
      "k'ikflIp, k'Rbsaid, w'aC mi r'oul",         "l'ait hUz C'einjd, let DU g'ud taimz r'oul", "fr'eS p'eint dr'aiIN, 'on DU r'oul daun g'eit",
      "b'Akspin, h'edspin, DU fl'or kant w'eit",   "tu d'alUr sl'ais, En U s'oudU tu g'ou",      "s'aund sIstUm h'evi, En DU b'eis lain l'ou",
      "r'uftap s'UmUr, w'OtUr t'auUr vy'u",        "D'Is b'it Iz m'ain, En It bil'ONz tu y'u",   "n'ou h'Uri, n'ou w'Uri, let DU r'ekUrd sp'In",
      "n'ak 'on DU w'Indou, let DU m'yuzIk 'In"};
  if (verse && !stop) {
    const char *s = RAP[(b - 4 + v * 3) % 16];
    fit(T(.5f), 14.5f * S, s, {v % 3 == 1 ? 205.f : 122.f, v % 3 == 1 ? 1.15f : .98f, 1, .06f, 1.5f}, .62f);
  }
  if (last) {
    gang(T(12), .5f, K + 24, .9f, "ou", 6);
  }
}

void Band::fit(float t, float dur, const char *s, Mouth::Voice q, float v) {
  float d = 0;
  bool st = false;
  for (const char *p = s; *p; p++) {
    if (*p == '\'')
      st = true;
    else if (*p == ' ')
      d += .028f;
    else if (*p == ',')
      d += .20f;
    else if (*p == ':')
      d += .09f;
    else if (*p == 'C' || *p == 'j')
      d += .1f;
    else if (const Mouth::Ph *h = Mouth::find(*p)) {
      d += h->d * (st ? 1.35f : 1);
      if (h->v == 1) st = false;
    }
  }
  q.rate = clampf(d / dur, .6f, 1.9f);
  say(t, s, q, v);
}

// ---- MIRRORBALL: four on the floor ------------------------------------------
void Band::mirror(int v, int b) {
  static const float P[3][4][5] = {{{-4, 12, 15, 19, 22}, {-5, 10, 14, 17, 19}, {-7, 8, 12, 15, 19}, {0, 10, 14, 15, 19}},
                                   {{0, 10, 14, 15, 19}, {-4, 12, 15, 19, 22}, {5, 8, 12, 15, 19}, {7, 11, 15, 17, 20}},
                                   {{0, 10, 15, 17, 19}, {5, 8, 12, 15, 19}, {-4, 12, 15, 19, 22}, {-2, 12, 14, 17, 20}}};
  K = oneOf({45, 38, 43, 40}, v % 4);
  sw = .10f;
  const float *h = P[v % 3][b % 4], *nx = P[v % 3][(b + 1) % 4];
  const int q = b % 8;
  const bool intro = b < 8, brk = in(b, 24, 32), full = in(b, 32, 48) || b >= 56, thin = in(b, 48, 56), groove = in(b, 8, 24) || full || thin;
  const bool noKick = in(b, 24, 28) || b == 31;
  if (!noKick)
    for (int i = 0; i < 16; i += 4) kick(T((float)i), 1);
  if (b >= 4 && !in(b, 24, 28)) line("..x...x...x...x.", D_OPEN, .34f, .1f);
  if (groove) {
    line("....x.......x...", D_CLAP, .62f);
    line("xxxxxxxxxxxxxxxx", D_SHAKER, .16f, -.35f);
  }
  if (full) {
    line("x.xxx.xxx.xxx.xx", D_HAT, .20f, .3f);
    line("x..x..x...x..x..", D_CONGA, .22f, -.5f);
    line(".....x.x.....x.x", D_SLAP, .16f, -.5f);
  }
  if (b % 8 == 0 && b) hit(D_CRASH, 0, .4f);
  if (b == 30 || b == 31) {
    for (int i = 0; i < 16; i += b == 30 ? 2 : 1) hit(D_SNARE, T((float)i), .25f + .022f * i + (b == 31) * .15f);
  }
  if (q == 7 && groove) line("..............xx", D_SNARE, .5f);
  if (groove || in(b, 28, 31)) {
    const float rt = low(K + h[0]), to = low(K + nx[0]);
    const char *g = full && b & 2 ? "x..xx.o.x..xxoo." : thin ? "..o...o...o...o." : "x.o.x.o.x.oxx.o.";
    for (int i = 0; i < 14; i++)
      if (g[i] != '.') bass(B_DISCO, T((float)i), S * (g[i + 1] == '.' ? 1.5f : .85f), rt + (g[i] == 'o' ? 12 : 0), i % 4 == 0 ? .8f : .7f);
    bass(B_DISCO, T(14), S * .9f, rt + (b & 1 ? 7 : 10), .7f);
    bass(B_DISCO, T(15), S * .9f, to + (to > rt ? -1 : 1), .7f);
  }
  // guitar: sixteen strokes a bar, most of them muffled
  if (!in(b, 0, 2)) {
    const char *g = b & 1 ? "X.gx.gXg.xgX.gxg" : "X.gx.gX.gx.gXgxg";
    for (int i = 0; i < 16; i++)
      if (g[i] != '.')
        strum(T((float)i), g[i] == 'g' ? .035f : .07f, {K + h[2] + 12, K + h[3] + 12, K + h[4] + 12},
              g[i] == 'X'   ? .62f
              : g[i] == 'x' ? .46f
                            : .20f,
              -.5f, .98f, g[i] == 'g' ? .05f : .4f, i & 1, .0025f);
  }
  // electric piano and strings
  if (b >= 2) {
    for (int i = 1; i < 5; i++) {
      rhodes(T(0), S * 3, K + h[i], .28f, .3f - i * .1f);
      rhodes(T(3), S * 2, K + h[i], .20f, .3f - i * .1f);
      rhodes(T(10), S * 4, K + h[i], .25f, .3f - i * .1f);
    }
  }
  static const float TOP[3][4][2] = {
      {{31, 27}, {29, 26}, {27, 29}, {31, 26}}, {{26, 31}, {27, 24}, {29, 34}, {32, 35}}, {{31, 34}, {36, 34}, {31, 27}, {29, 26}}};
  if (brk) {
    const float *t = TOP[v % 3][b % 4];
    strings(T(0), S * 8, {K + t[0], K + t[0] + 12}, .42f, .25f);
    strings(T(8), S * 8, {K + t[1], K + t[1] + 12}, .42f, .05f);
  }
  if (brk || full)
    for (int i = 1; i < 5; i++) {
      bool rub = false;
      for (int j = 1; j < 5; j++) rub |= h[i] + 12 - h[j] == 1 || h[j] - h[i] == 1;
      if (!rub) strings(T(0), S * (b & 1 ? 13.5f : 16), {K + h[i] + 12}, .16f);
    }
  // the robot sings the hook
  static const Riff RO[2][4] = {{{{0, 3, 12}, {3, 3, 15}, {6, 2, 17}, {8, 6, 19}},
                                 {{0, 3, 17}, {3, 3, 15}, {6, 6, 12}},
                                 {{0, 3, 12}, {3, 3, 15}, {6, 2, 17}, {8, 4, 20}, {13, 3, 19}},
                                 {{0, 3, 17}, {3, 3, 15}, {6, 3, 10}, {9, 6, 12}}},
                                {{{2, 2, 19}, {4, 4, 19}, {10, 2, 17}, {12, 3, 15}},
                                 {{0, 4, 15}, {6, 2, 12}, {8, 5, 15}},
                                 {{2, 2, 20}, {4, 4, 19}, {10, 2, 17}, {12, 3, 15}},
                                 {{0, 3, 14}, {4, 3, 15}, {8, 7, 14}}}};
  static const char *VW[] = {"wo", "la", "ye", "du", "wa", "li"};
  if (full) {
    int k = b;
    for (auto &n : RO[v & 1][b % 4]) {
      float m = K + 12 + (n.len > 2 ? safe(n.n, h, 5, true) : n.n);
      robot(T(n.s), n.len * S * .92f, m, .75f, VW[k++ % 6]);
    }
  }
  if (in(b, 40, 48) || b >= 56) {
    static const Riff HB[2] = {{{3, 1, 0}, {6, 1, 0}, {11, 2, 0}}, {{3, 1, 0}, {6, 1, 0}, {10, 1, 0}, {12, 1, 0}, {14, 2, 1}}};
    for (auto &n : HB[b & 1]) {
      const float *c = n.n > 0 ? nx : h;
      brass(T(n.s), n.len * S * .8f, {K + c[2] + 12, K + c[4] + 12}, .42f, n.len > 1 ? .04f : 0);
    }
  }
  if (b == 30) riser(0, S * 32, .55f);
  if (b == 24 || b == 48) riser(0, S * 24, .35f, true);
  if (b == 63) {
    hit(D_CRASH, T(12), .4f);
  }
  lift = in(b, 24, 28) ? .55f : brk ? .62f : intro || thin ? .82f : full ? 1.06f : 1;
  sweepTo = intro ? 350 * powf(24, b / 8.f) : brk ? lerp(1200, 9000, (b - 24) / 7.f) : thin ? 9000 * powf(.12f, (b - 47) / 9.f) : 9000;
}

void Band::robot(float t, float dur, float m, float v, const char *vow) {
  for (float d : {0.f, 12.f, -12.f}) {
    vox(t, dur, m + d, v * (d == 0 ? .7f : .26f), vow, 1.05f, d == 0 ? 0 : d > 0 ? .4f : -.4f, .02f);
    synth(TR_VOX, t, dur, m + d, v * .10f, 0, {.008f, .03f, 500, 2600, 1, 2, .004f, 0, 0, 0, 2});
  }
}

// ---- GUTTER: up-strokes in the verse, everything in the chorus --------------
void Band::gutter(int v, int b) {
  const bool alt = v & 1;
  K = alt ? 40 : 45;
  sw = 0;
  static const float VS[2][4] = {{0, 0, 5, 7}, {0, -3, 5, 7}}, CS[2][4] = {{0, -5, -3, 5}, {0, 5, -3, 7}}, BR[4] = {-3, 5, 0, -5};
  const int q = b % 4;
  const bool intro = b < 8, verse = in(b, 8, 24) || in(b, 52, 60), pre = in(b, 24, 28) || in(b, 60, 64), chorus = in(b, 28, 44) || in(b, 64, 80) || b >= 88,
             brass_ = in(b, 44, 52), solo = in(b, 80, 88), last = b == 95;
  float rt = verse ? VS[alt][q] : pre ? (float)oneOf({-3, -3, 5, 7}, q) : solo ? BR[q] : CS[alt][q];
  const bool minor = rt == -3;
  const float root = K + rt, th = minor ? 3 : 4;
  auto wide_ = [](float r0) { return r0 > 51 ? r0 - 12 : r0 < 40 ? r0 + 12 : r0; };
  if (verse) {
    for (int i = 0; i < 4; i++) {
      float t = T(i * 4 + 2.f);
      strum(t, .052f, {root + 12 + (rt > 3 ? -12.f : 0) + 7, root + 12 + th, root + 24 + (rt > 3 ? -5.f : 0)}, .85f, .45f, .97f, .30f, true, .002f);
      for (float n : {0.f, th, 7.f}) organ(t, .075f, root + 12 + n + (rt > 3 ? -12 : 0), .30f, -.45f);
    }
    static const float W[2][4] = {{0, 4, 7, 9}, {0, 7, 4, 2}};
    for (int i = 0; i < 4; i++) {
      float n = W[b & 1][i];
      if (minor && (n == 4 || n == 9)) n -= 1;
      float m = wide_(root) - 12 + n;
      if (i == 3 && VS[alt][(b + 1) % 4] != rt) {
        float to = wide_(K + VS[alt][(b + 1) % 4]) - 12;
        m = to + (to > wide_(root) - 12 ? -1 : 1);
      }
      bass(B_PICK, T(i * 4.f), S * 3.6f, m, .75f);
    }
    line("x.......x.......", D_KICK, .9f);
    line("....x.......x...", b % 16 >= 8 || b > 50 ? D_SNARE : D_RIM, .75f);
    line("x.o.x.o.x.o.x.o.", D_HAT, .30f, .2f, D_OPEN);
    if (q == 3) line("............xxxx", D_SNARE, .5f);
    // a snotty voice with two lines to sing, answered by the horns
    static const Riff VO[2][4] = {
        {{{0, 3, 4}, {4, 3, 4}, {8, 2, 2}, {10, 5, 4}},
         {{0, 3, 7}, {4, 3, 4}, {8, 6, 2}},
         {{0, 3, 5}, {4, 3, 5}, {8, 2, 4}, {10, 5, 2}},
         {{0, 3, 2}, {4, 3, -1}, {8, 6, 2}}},
        {{{2, 3, 7}, {6, 3, 7}, {10, 5, 4}}, {{2, 3, 4}, {6, 3, 2}, {10, 5, 0}}, {{2, 3, 5}, {6, 3, 5}, {10, 5, 9}}, {{0, 4, 7}, {6, 8, 2}}}};
    static const char *VW[] = {"ya", "na", "we", "lo", "ni", "da", "wU", "ye"};
    if (b % 16 < 8 || b > 50) {
      int k = b * 3;
      for (auto &n : VO[alt][q]) vox(T(n.s), n.len * S * .95f, K + 12 + n.n, .95f, VW[k++ % 8], 1.05f, 0, .09f);
    } else if (q < 3) {
      static const Riff HO[3] = {
          {{2, 1, 12}, {4, 1, 16}, {6, 3, 19}, {12, 2, 16}}, {{2, 1, 12}, {4, 1, 16}, {6, 6, 19}}, {{0, 2, 17}, {4, 2, 21}, {8, 6, 17}}};
      for (auto &n : HO[q])
        brass(T(n.s), n.len * S * .8f, {K + 12 + n.n - (alt && q == 1 ? n.n == 16 ? 4 : 3 : 0), K + n.n - (alt && q == 1 ? n.n == 16 ? 4 : 3 : 0)}, .55f);
    }
  } else if (pre) {
    for (int i = 0; i < 8; i++) {
      power(T(i * 2.f), S * 1.7f, wide_(root), i == 0 || i == 3 || i == 6 ? 1 : .8f, !(i == 0 || i == 6));
      bass(B_PICK, T(i * 2.f), S * 1.8f, wide_(root) - 12, .8f);
    }
    line("x...x...x...x...", D_KICK, .9f);
    line(q == 3 ? "xxxxxxxxxxxxxxxx" : "....x.......x...", D_SNARE, .7f);
    if (q == 3)
      riser(0, S * 16, .3f);
    else
      line("x.x.x.x.x.x.x.x.", D_HAT, .4f, .2f);
    if (q >= 2) gang(T(0), S * 14, K + 12 + (q == 2 ? 9 : 11), .7f, "ae");
  } else {
    const bool half = solo;
    if (half) {
      power(0, S * 15.5f, wide_(root), 1, false, !minor);
      bass(B_PICK, 0, S * 15, wide_(root) - 12, .85f);
      line("x.........x.....", D_KICK, 1);
      line("........x.......", D_SNARE, 1);
      line("x...x...x...x...", D_RIDE, .5f, .3f);
      if (q == 3) fill(D_TOM1, D_TOM2, D_TOM3, 8, .8f);
    } else {
      static const char *PG[2] = {"x.x.x.xxx.x.x.x.", "x.xxx.x.x.xxx.x."};
      const char *g = PG[b & 1];
      const int e = last ? 8 : 16;
      for (int i = 0; i < e; i++)
        if (g[i] == 'x') power(T((float)i), S * (g[i + 1] == '.' ? 1.95f : .95f), wide_(root), i % 4 == 0 ? 1 : .85f);
      for (int i = 0; i < e; i += 2) bass(B_PICK, T((float)i), S * 1.9f, wide_(root) - 12 + (i == 14 && b & 1 ? 7 : 0), .85f);
      line(q == 3 ? "x.....x.x.x....." : "x.......x.x.....", D_KICK, 1);
      line("....x.......x...", D_SNARE, 1);
      line("x.x.x.x.x.x.x.x.", chorus ? D_RIDE : D_HAT, chorus ? .55f : .45f, .25f);
      if (chorus) line("x...x...x...x...", D_OPEN, .34f, .25f);
      if (b % 8 == 7) fill(D_SNARE, D_TOM1, D_TOM3, 10, .8f);
    }
    if (b % 8 == 0) hit(D_CRASH, 0, .7f, -.3f);
    if (chorus && q == 2) hit(D_CRASH, 0, .4f, .4f);
    // everybody sings
    static const Riff WH[2][4] = {
        {{{0, 7, 16}, {8, 3, 14}, {12, 3, 12}}, {{0, 11, 14}, {12, 3, 11}}, {{0, 7, 12}, {8, 7, 16}}, {{0, 7, 17}, {8, 3, 16}, {12, 3, 14}}},
        {{{0, 3, 12}, {4, 3, 14}, {8, 7, 16}}, {{0, 7, 17}, {8, 7, 14}}, {{0, 3, 16}, {4, 3, 14}, {8, 7, 12}}, {{0, 7, 14}, {8, 7, 11}}}};
    if (chorus)
      for (auto &n : WH[alt][q])
        if (!last || n.s < 8) gang(T(n.s), n.len * S, K + n.n, 1.15f, "wo");
    static const Riff HR[4] = {{{0, 1.6f, 12}, {2, 1.6f, 16}, {4, 3, 19}, {8, 1.6f, 19}, {10, 1.6f, 17}, {12, 3, 16}},
                               {{0, 3, 14}, {4, 1.6f, 11}, {6, 6, 14}},
                               {{0, 1.6f, 12}, {2, 1.6f, 15.f}, {4, 3, 21}, {8, 1.6f, 19}, {10, 1.6f, 16}, {12, 3, 12}},
                               {{0, 3, 17}, {4, 1.6f, 14}, {6, 6, 17}, {14, 1.6f, 14}}};
    if (intro || brass_)
      for (auto &n : HR[q]) {
        float m = K + 12 + n.n + (n.n == 15 ? 1 : 0);
        if (alt && q == 1) m += n.n == 11 ? 1 : 3;
        if (alt && q == 3) m += n.n == 17 ? 2 : 0;
        brass(T(n.s), n.len * S * .85f, {m, m - 12}, .8f);
      }
    if (solo) {
      static const Riff SO[4] = {{{0, 3, 21}, {3, 1, 19}, {4, 4, 16}, {8, 2, 14}, {10, 2, 16}, {12, 4, 9}},
                                 {{0, 2, 9}, {2, 2, 12}, {4, 4, 14}, {8, 2, 17}, {10, 2, 16}, {12, 4, 14}},
                                 {{0, 1, 16}, {1, 1, 19}, {2, 2, 21}, {4, 4, 24}, {8, 2, 21}, {10, 2, 19}, {12, 4, 16}},
                                 {{0, 2, 11}, {2, 2, 14}, {4, 2, 16}, {6, 2, 19}, {8, 7, 23}}};
      for (auto &n : SO[q])
        for (int s = 0; s < 2; s++) {
          std::vector<float> &t = s ? R[TR_GTR] : L[TR_GTR];
          string_(T(n.s), n.len * S * .98f, K + 12 + n.n, 1.5f, 5, .9f, .12f, [&](int i, float x) { t[i] += x; });
        }
    }
  }
  if (last) {
    power(T(8), S * 26, K, 1.2f, false, true);
    bass(B_PICK, T(8), S * 24, K - 12, .9f);
    hit(D_CRASH, T(8), .9f);
    hit(D_KICK, T(8), 1);
    gang(T(8), S * 8, K + 12, 1, "ei");
  }
}
