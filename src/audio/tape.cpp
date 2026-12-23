// GRIDLOCK '02 - the beat on the boom box
#include "audio/tape.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "audio/synth.h"

void Tape::put(Wave &o, const Wave &s, float t, float g, float pitch, float from, float len) {
  long i0 = (long)(t * SR), N = (long)o.size();
  float p = from * SR;
  long n = (long)(len * SR);
  for (long i = 0; i < n; i++, p += pitch) {
    size_t k = (size_t)p;
    if (k + 1 >= s.size()) break;
    float f = p - k, e = std::min(1.f, i / 60.f) * std::min(1.f, (n - i) / 180.f);
    o[(i0 + i) % N] += (s[k] + (s[k + 1] - s[k]) * f) * g * e;
  }
}

Wave Tape::drum(int k) {  // 0 kick 1 snare 2 closed hat 3 open hat 4 shaker 5 ghost snare
  Wave w((size_t)(SR * (k == 0 ? .42f : k == 1 ? .40f : k == 3 ? .34f : .16f)));
  Svf a, b, c;
  float ph = 0;
  if (k == 0) a.set(2600, .7f, SR);
  if (k == 1 || k == 5) {
    a.set(1900, .6f, SR);
    b.set(4300, .8f, SR);
    c.set(900, .7f, SR);
  }
  if (k == 2 || k == 3) {
    a.set(8200, .8f, SR);
    b.set(6300, .8f, SR);
  }
  if (k == 4) a.set(6400, 1.1f, SR);
  for (size_t i = 0; i < w.size(); i++) {
    float t = i / SR, x = nz(), o = 0;
    if (k == 0) {
      ph += (47 + 88 * expf(-t * 30) + 190 * expf(-t * 230)) / SR;
      o = tanhf(1.9f * osc(ph) * expf(-t * 7.2f)) * .95f + a.lp(x) * expf(-t * 420) * .55f;
    }
    if (k == 1 || k == 5) {
      float g = k == 5 ? .5f : 1, clap = 0;
      for (float d : {0.f, .009f, .019f})
        if (t >= d) clap += expf(-(t - d) * 170);
      o = osc(184 * t + .9f * (1 - expf(-t * 60)) * .3f) * expf(-t * 26) * .62f + osc(329 * t) * expf(-t * 40) * .30f +
          (a.bp(x) * .9f + b.hp(x) * .42f) * (expf(-t * 19) * .75f + clap * .28f) * g + c.bp(x) * expf(-t * 9) * .12f;
      o = tanhf(o * 1.5f);
    }
    if (k == 2 || k == 3) {
      float m = 0;
      static const float q[] = {2.0f, 3.0f, 4.16f, 5.43f, 6.79f, 8.21f};
      for (float f : q) m += osc(t * 545 * f) > 0 ? 1.f : -1.f;
      o = b.hp(a.hp(m * .16f + x * .5f)) * expf(-t * (k == 2 ? 62 : 11));
    }
    if (k == 4) o = a.bp(x) * smooth(0, .022f, t) * expf(-t * 38);
    w[i] = o;
  }
  return w;
}

// One bar of "record": electric piano, strings and a little top line, played by a band that never existed.
Wave Tape::record(const float *ch, const float *top) {
  Wave w((size_t)(SR * STEP * 16.5f));
  Svf lo, hi;
  lo.set(4400, .7f, SR);
  hi.set(170, .7f, SR);
  auto key = [&](float at, float m, float g, float d) {
    float f = hz(m), a = r.f(), c = 0;
    size_t i0 = (size_t)(at * STEP * SR);
    for (size_t i = i0; i < w.size(); i++) {
      float t = (i - i0) / SR, e = expf(-t * d);
      a += f / SR;
      c += f * 14 / SR;
      w[i] += osc(a + .20f * e * osc(a) + .035f * expf(-t * 18) * osc(c)) * e * std::min(1.f, t * 260) * g * (1 + .16f * osc(t * 4.7f));
    }
  };
  for (int i = 0; i < 4; i++) {
    key(.12f * i, ch[i], .20f, 1.5f);
    key(6 + .1f * i, ch[i], .13f, 2.6f);
    key(11 + .1f * i, ch[i], .16f, 2.2f);
  }
  static const float at[] = {2, 4, 7, 9, 13};
  for (int i = 0; i < 5; i++)
    if (top[i] > 0) {
      key(at[i], top[i], .15f, 3.2f);
      key(at[i], top[i] + 12, .05f, 6);
    }
  float ph[8];
  for (auto &p : ph) p = r.f();
  for (size_t i = 0; i < w.size(); i++) {
    float t = i / SR, s = 0;
    for (int k = 0; k < 4; k++)
      for (int d = 0; d < 2; d++) {
        float &p = ph[k * 2 + d];
        p += hz(ch[k] + 12) * (d ? 1.0045f : .9965f) / SR;
        p -= floorf(p);
        s += p * 2 - 1;
      }
    w[i] += s * .017f * smooth(0, .5f, t);
    w[i] = hi.hp(lo.lp(tanhf(w[i] * 1.5f)));
  }
  return w;
}

void Tape::build() {
  size_t N = (size_t)(SR * STEP * 16 * BARS);
  Wave keys(N), bass(N), drums(N), duck(N, 1.f);
  Wave D[6];
  for (int k = 0; k < 6; k++) D[k] = drum(k);
  enum { EM, AM, CM, FS, B7, BM, DS };
  static const float ch[][4] = {{55, 59, 62, 66}, {55, 59, 60, 64}, {55, 59, 62, 64}, {57, 60, 64, 66}, {57, 63, 67, 72}, {57, 59, 62, 66}, {55, 60, 64, 69}},
                     top[][5] = {{71, 74, 76, 74, 71}, {0, 76, 74, 71, 72}, {79, 0, 76, 74, 0}, {72, 0, 76, 0, 72},
                                 {75, 0, 72, 71, 0},   {0, 74, 78, 76, 74}, {76, 0, 74, 0, 69}};
  Wave rec[7];
  for (int k = 0; k < 7; k++) rec[k] = record(ch[k], top[k]);
  static const int root[] = {28, 33, 36, 30, 35, 35, 26},
                   prog[BARS] = {EM, EM, AM, CM, EM, EM, AM, FS, EM, EM, AM, CM, EM, EM, FS, B7, CM, BM, AM, DS, CM, BM, FS, B7,
                                 AM, DS, CM, BM, AM, DS, FS, B7, EM, EM, AM, CM, EM, EM, FS, B7, CM, BM, AM, DS, CM, AM, FS, B7};
  auto T = [&](int bar, float step) {
    int s = (int)step;
    return (bar * 16 + step + ((s & 1) ? .17f : 0.f)) * STEP;
  };  // off-beat sixteenths lean late
  for (int b = 0; b < BARS; b++) {
    const int part = b / 8;
    bool B = part == 2 || part == 5, thin = part == 3, half = b == 3 || b == 11;
    int c = prog[b], v = b % 4;  // two verses, a chorus, a breather, a verse with a new tune, a chorus
    // chops: the same bar of record, re-triggered from different places; a new hit always chokes the last one
    struct Chop {
      float at, from;
      int rec;
    };
    std::vector<Chop> cp;
    if (thin)
      cp = {{0, 0, c}, {8, 7, c}};
    else if (part == 4 && v == 2)
      cp = {{0, 0, c}, {3, 0, c}, {6, 4, c}, {10, 7, c}, {12, 11, c}};
    else if (B)
      cp = {{0, 0, c}, {4, 4, c}, {7, 6, c}, {10, 7, c}, {13, 13, c}};
    else if (v == 1)
      cp = {{0, 6, c}, {3, 0, c}, {6, 9, c}, {10, 11, c}, {14, 2, c}};
    else if (half)
      cp = {{0, 0, c}, {6, 6, c}, {8, 0, B7}, {11, 11, B7}};
    else
      cp = {{0, 0, c}, {6, 0, c}, {8, 7, c}, {11, 11, c}};
    if (b == 7) cp = {{0, 0, FS}, {6, 6, FS}, {8, 0, B7}};
    if (b == 15 || b == 39) cp = {{0, 0, B7}, {3, 0, B7}, {6, 0, B7}};
    for (size_t i = 0; i < cp.size(); i++) {
      float t0 = T(b, cp[i].at), t1 = i + 1 < cp.size() ? T(b, cp[i + 1].at) : T(b + 1, 0);
      put(keys, rec[cp[i].rec], t0, .95f, 1, cp[i].from * STEP, t1 - t0);
    }
    // bass: sits with the kick, walks into the next chord
    int nx = root[prog[(b + 1) % BARS]], rt = root[c];
    struct Nt {
      float at, len;
      int m;
    };
    std::vector<Nt> bs = thin     ? std::vector<Nt>{{0, 7, rt}, {10, 5, rt + (v & 1 ? 7 : 12)}}
                         : B      ? std::vector<Nt>{{0, 3, rt}, {3, 2, rt + 12}, {6, 3, rt + 7}, {10, 3, rt}, {14, 2, nx + (nx > rt ? -1 : 1)}}
                         : v == 1 ? std::vector<Nt>{{0, 5, rt}, {7, 2, rt}, {10, 3, rt + 10}, {13, 3, rt + 7}}
                         : half   ? std::vector<Nt>{{0, 5, rt}, {6, 2, rt}, {8, 4, 35}, {13, 3, 30}}
                                  : std::vector<Nt>{{0, 5, rt}, {6, 3, rt}, {10, 3, rt + (v == 2 ? 7 : 12)}, {14, 2, nx + (nx > rt ? -2 : 2)}};
    if (b == 7 || b == 15 || b == 39) bs = {{0, 5, root[prog[b]]}, {6, 2, root[prog[b]]}, {8, 5, 35}};
    for (auto &q : bs) {
      float t0 = T(b, q.at), L = q.len * STEP * .94f, f = hz((float)q.m), ph = 0;
      Svf s;
      s.set(420, .8f, SR);
      long i0 = (long)(t0 * SR), n = (long)(L * SR);
      for (long i = 0; i < n; i++) {
        float t = i / SR, ff = f * (1 - .06f * expf(-t * 55));
        ph += ff / SR;
        float x = osc(ph) + .34f * osc(ph * 2) + .16f * osc(ph * 3);
        bass[(i0 + i) % N] += s.lp(tanhf(x * 1.3f)) * .50f * std::min(1.f, i / 90.f) * std::min(1.f, (n - i) / 260.f) * (.72f + .28f * expf(-t * 5));
      }
    }
    // drums
    const char *K = B        ? (v & 1 ? "x..x...x..x...x." : "x..x...x..x.....")
                    : v == 1 ? "x......x.xx....."
                    : v == 3 ? "x.x....x..x..x.."
                             : "x......x..x.....",
               *S = "....x..g.g..x..g",
               *H = B       ? "s.s.s.s.s.s.s.s."
                    : v & 1 ? "x.x.xxx.x.x.x.o."
                            : "x.x.x.xxx.x.x.x.";
    if (b == 7) {
      K = "x......x........";
      S = "....x..g.gx.xxgx";
      H = "x.x.x.x.........";
    }
    if (thin) {
      K = b < 28 ? "" : "x.......x.......";
      S = b < 28 ? "" : b == 31 ? "....x..x....xxxx" : "....x.......x...";
      H = "s.s.s.s.s.s.s.s.";
    }
    if (b == 15 || b == 39) {
      K = "x..x..x.........";
      S = "....x......gx.xx";
      H = "x.x.x.x...o.....";
    }
    if (b == 23 || b == 47) {
      K = "x......x..x.....";
      S = "....x..g........";
      H = "x.x.x.x.x.......";
    }
    for (int s = 0; s < 16; s++) {
      float hu = r.r(-.0025f, .0025f), t = T(b, (float)s) + .003f + hu;
      const bool on = !thin || b > 27;
      if (on && K[s] == 'x') {
        put(drums, D[0], t, s ? .86f : 1);
        long i0 = (long)(t * SR);
        for (long i = 0; i < (long)(SR * .30f); i++) {
          float &d = duck[(i0 + i) % N], q = i / SR;
          d = std::min(d, 1 - .46f * expf(-q * 11) * std::min(1.f, i / 40.f));
        }
      }
      if (on && S[s] == 'x') put(drums, D[1], t + .006f, b % 8 == 7 && s > 8 ? .45f + .07f * (s - 9) : .84f, r.r(.985f, 1.015f));
      if (on && S[s] == 'g') put(drums, D[5], t + .004f, r.r(.12f, .20f), 1.12f);
      if (H[s] == 'x') put(drums, D[2], t, (s % 4 == 0 ? .62f : s & 1 ? .30f : .46f) * r.r(.85f, 1.1f));
      if (H[s] == 'o') put(drums, D[3], t, .42f, 1, 0, STEP * 1.9f);
      if (H[s] == 's') {
        put(drums, D[4], t, .50f * r.r(.8f, 1));
        if (s % 4 == 2) put(drums, D[2], t, .36f);
      }
    }
    // vibraphone answers the second time round and tops the last chorus; the verse in between belongs to somebody who whistles
    static const int8_t mel[16][16] = {{0, 0, 71, 0, 74, 0, 76, 0, 0, 0, 79, 0, 76, 0, 0, 0},  {0},
                                       {0, 0, 76, 0, 0, 74, 0, 72, 0, 0, 71, 0, 0, 0, 69, 0},  {71, 0, 0, 0, 67, 0, 0, 0, 66, 0, 0, 0, 63, 0, 0, 0},
                                       {0, 0, 71, 0, 74, 0, 76, 0, 0, 0, 83, 0, 81, 0, 79, 0}, {0, 0, 0, 0, 0, 0, 76, 0, 74, 0, 71, 0, 0, 0, 0, 0},
                                       {72, 0, 0, 76, 0, 0, 78, 0, 0, 0, 76, 0, 72, 0, 0, 0},  {71, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                       {79, 0, 0, 76, 0, 0, 74, 0, 0, 0, 71, 0, 0, 0, 0, 0},   {74, 0, 0, 78, 0, 0, 74, 0, 0, 0, 69, 0, 0, 0, 0, 0},
                                       {72, 0, 0, 76, 0, 0, 79, 0, 0, 0, 76, 0, 0, 0, 0, 0},   {74, 0, 0, 0, 0, 0, 72, 0, 69, 0, 0, 0, 67, 0, 0, 0},
                                       {71, 0, 0, 74, 0, 0, 79, 0, 83, 0, 0, 0, 0, 0, 0, 0},   {81, 0, 0, 0, 79, 0, 76, 0, 0, 0, 72, 0, 0, 0, 0, 0},
                                       {76, 0, 0, 0, 72, 0, 0, 0, 69, 0, 0, 0, 0, 0, 0, 0},    {71, 0, 0, 0, 0, 0, 75, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
    static const int8_t whis[8][16] = {{71, 0, 0, 74, 0, 0, 76, 0, 0, 0, 0, 0, 74, 0, 71, 0}, {67, 0, 0, 0, 69, 0, 71, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                       {72, 0, 0, 71, 0, 0, 69, 0, 64, 0, 0, 0, 67, 0, 0, 0}, {71, 0, 0, 74, 0, 0, 79, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                       {78, 0, 0, 76, 0, 0, 74, 0, 71, 0, 0, 0, 74, 0, 0, 0}, {0, 0, 76, 0, 0, 0, 0, 0, 0, 0, 71, 0, 0, 74, 0, 0},
                                       {72, 0, 0, 0, 69, 0, 76, 0, 0, 0, 72, 0, 0, 0, 0, 0},  {71, 0, 0, 0, 75, 0, 0, 0, 79, 0, 0, 0, 75, 0, 0, 0}};
    if (part == 4)
      for (int s = 0; s < 16; s++)
        if (int m = whis[b - 32][s]) {
          int e = s + 1;
          while (e < 16 && !whis[b - 32][e]) e++;
          const float d = std::min(6.f, (float)(e - s)) * STEP * .96f, f = hz(m + 12.f);
          float ph = 0, br = 0;
          long i0 = (long)(T(b, (float)s) * SR);
          for (long i = 0; i < (long)((d + .06f) * SR); i++) {
            float t = i / SR;
            ph += f * (1 - .05f * expf(-t * 38) + .008f * osc(t * 5.4f) * smooth(.14f, .35f, t)) / SR;
            if (ph > 64) ph -= 64;
            br += (nz() - br) * .4f;
            keys[(i0 + i) % N] += (osc(ph) + .07f * osc(ph * 2) + .10f * br) * .15f * smooth(0, .035f, t) * smooth(d + .06f, d - .03f, t);
          }
        }
    if (part == 1 || part == 5)
      for (int s = 0; s < 16; s++)
        if (int m = mel[b % 8 + (part == 5) * 8][s]) {
          float f = hz((float)m), t0 = T(b, (float)s);
          long i0 = (long)(t0 * SR);
          for (long i = 0; i < (long)(SR * 1.1f); i++) {
            float t = i / SR;
            keys[(i0 + i) % N] +=
                (osc(f * t) * expf(-t * 3.4f) + .30f * osc(f * 4 * t) * expf(-t * 13)) * .17f * std::min(1.f, t * 500) * (1 + .25f * osc(t * 5.6f));
          }
        }
    if (b % 8 == 7)
      for (int k = 0; k < 4; k++) {
        float t0 = T(b, 12 + k), ph = 0;
        Svf s;
        long i0 = (long)(t0 * SR), n = (long)(STEP * .8f * SR);
        for (long i = 0; i < n; i++) {
          float u = (float)i / n, w = k & 1 ? 1 - u : u, f = 220 + 900 * w * w;
          ph += f / SR;
          if (i % 32 == 0) s.set(700 + 2300 * w, 2.5f, SR);
          keys[(i0 + i) % N] += s.bp(nz() * .8f + (ph - floorf(ph)) - .5f) * .34f * sinf(PI * u);
        }
      }  // scratch into the next section
  }
  // glue: duck the melody under the kick, saturate, twelve bits, dust
  out.resize(N);
  float crk = 0, dust = 0, hp = 0, px = 0;
  for (size_t i = 0; i < N; i++) {
    float d = duck[i];
    float x = keys[i] * .84f * d + bass[i] * .74f * (.35f + .65f * d) + drums[i] * .80f;
    if (nz() > .99990f) crk = nz() * .30f;
    if (nz() > .9991f) dust = nz() * .05f;
    crk *= .80f;
    dust *= .6f;
    x = tanhf((x + crk + dust + nz() * .0035f) * .92f);
    x = roundf(x * 2048) / 2048;
    hp += (x - hp) * .006f;
    px = x - hp;
    out[i] = px * .92f;
  }
}
