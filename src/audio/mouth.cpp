// GRIDLOCK '02 - a talking machine
#include "audio/mouth.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "audio/synth.h"

const Mouth::Ph *Mouth::find(char c) {
  static const Ph t[] = {{'a', 730, 1090, 2440, 1, 0, 0, .11f},
                         {'A', 690, 1690, 2410, 1, 0, 0, .11f},
                         {'e', 540, 1840, 2480, 1, 0, 0, .09f},
                         {'i', 280, 2280, 3000, 1, 0, 0, .10f},
                         {'I', 390, 1990, 2550, 1, 0, 0, .07f},
                         {'o', 520, 880, 2410, 1, 0, 0, .11f},
                         {'O', 590, 850, 2420, 1, 0, 0, .12f},
                         {'u', 310, 870, 2240, 1, 0, 0, .10f},
                         {'U', 640, 1190, 2390, 1, 0, 0, .08f},
                         {'E', 500, 1450, 2400, 1, 0, 0, .06f},
                         {'r', 480, 1330, 1680, 1, 0, 0, .10f},
                         {'w', 300, 650, 2150, .8f, 0, 0, .06f},
                         {'y', 280, 2250, 2950, .8f, 0, 0, .05f},
                         {'l', 360, 1080, 2650, .6f, 0, 0, .055f},
                         {'R', 330, 1060, 1450, .7f, 0, 0, .06f},
                         {'m', 250, 1000, 2200, .34f, 0, 0, .065f},
                         {'n', 260, 1700, 2500, .34f, 0, 0, .06f},
                         {'N', 270, 2100, 2700, .34f, 0, 0, .07f},
                         {'b', 250, 800, 2200, .16f, 0, 0, .05f},
                         {'d', 260, 1750, 2600, .16f, 0, 0, .045f},
                         {'g', 260, 1900, 2300, .16f, 0, 0, .05f},
                         {'p', 300, 800, 2200, 0, 0, 0, .055f},
                         {'t', 300, 1750, 2600, 0, 0, 0, .05f},
                         {'k', 300, 1900, 2300, 0, 0, 0, .055f},
                         {'s', 320, 1700, 2600, 0, .55f, 6100, .085f},
                         {'z', 300, 1700, 2600, .30f, .35f, 5800, .07f},
                         {'S', 320, 1900, 2500, 0, .60f, 2900, .09f},
                         {'f', 320, 1100, 2300, 0, .22f, 4200, .075f},
                         {'D', 320, 1400, 2500, .35f, .10f, 4800, .045f},
                         {'v', 280, 1100, 2300, .35f, .12f, 4000, .055f},
                         {'T', 320, 1400, 2500, 0, .18f, 5200, .07f},
                         {'h', 0, 0, 0, 0, .0f, 0, .05f}};
  for (auto &q : t)
    if (q.c == c) return &q;
  return nullptr;
}

// Says s into w from `at` seconds on and returns when it ends. tune: a midi note for every vowel in turn, to sing instead (a negative one holds the note
// before).
float Mouth::say(Wave &w, float at, const char *s, const Voice &q, float amp, const float *tune) {
  std::vector<Seg> g;
  float t = 0, stress = 0;
  auto add = [&](char c, float d, bool burst = false) {
    const Ph *p = find(c);
    if (!p) return;
    float D = (d > 0 ? d : p->d) / q.rate * (stress > 0 ? 1.35f : 1) * r.r(.93f, 1.08f);
    g.push_back({t, t + D, p, stress, burst, false, c == 'h'});
    t += D;
    if (p->v == 1) stress = 0;
  };
  for (; *s; s++) {
    char c = *s;
    if (c == '\'') {
      stress = 1;
      continue;
    }
    if (c == ':') {
      if (!g.empty()) {
        g.back().t1 += .09f / q.rate;
        t += .09f / q.rate;
      }
      continue;
    }
    if (c == ' ' || c == ',') {
      float D = (c == ' ' ? .028f : .20f) / q.rate;
      if (!g.empty()) g.push_back({t, t + D, g.back().p, 0, false, c == ',', false}), g.back().pause = true;
      t += D;
      continue;
    }
    if (c == 'C') {
      add('t', .04f, true);
      add('S', .06f);
    } else if (c == 'j') {
      add('d', .035f);
      add('S', .04f);
      g.back().breathy = false;
    } else
      add(c, 0, strchr("ptkbdg", c) != nullptr);
  }
  if (g.empty()) return at;
  const float dur = t, tc = 1 - expf(-64 / SR / .017f);
  Svf F[4], N, B;
  float f1 = g[0].p->f1, f2 = g[0].p->f2, f3 = g[0].p->f3, v = 0, n = 0, h = 0, ph = r.f(), prev = 0, acc = 0, jit = 0, note = 0, vib = 0, pulse = 0,
        lim = q.breath;
  size_t i0 = (size_t)(at * SR), k = 0, vow = 0;
  bool was = false;
  if (f1 <= 0) f1 = 500, f2 = 1500, f3 = 2500;
  float tv = 0, tn = 0, th = 0, f = q.f0;
  for (size_t i = 0; i < (size_t)((dur + .05f) * SR) && i0 + i < w.size(); i++) {
    float T = i / SR;
    if (i % 64 == 0) {
      while (k + 1 < g.size() && T >= g[k].t1) {
        if (g[k].burst && !g[k].pause) pulse = g[k].p->v > 0 ? .5f : 1;
        k++;
      }
      const Seg &a = g[k];
      bool over = T >= dur;
      const Ph *p = a.p, *aim = p;
      for (size_t j = k; aim->f1 <= 0 && j < g.size(); j++) aim = g[j].p;
      if (aim->f1 > 0) {
        f1 += (aim->f1 - f1) * tc;
        f2 += (aim->f2 - f2) * tc;
        f3 += (aim->f3 - f3) * tc;
      }
      tv = over || a.pause ? 0 : p->v;
      tn = over || a.pause ? 0 : p->n;
      th = !over && a.breathy ? .5f : 0;
      bool vw = p->v == 1 && !a.pause;
      if (vw && !was) {
        acc = std::max(acc, a.stress);
        if (tune) {
          float m = tune[vow];
          if (m >= 0) note = 440 * powf(2, (m - 69) / 12);
        }
        vow++;
        vib = 0;
      }
      was = vw;
      vib += 64 / SR;
      acc *= .9965f;
      jit = .96f * jit + .010f * nz();
      float u = T / dur;
      f = tune ? note * (1 + .013f * smooth(.12f, .4f, vib) * osc(T * 5.4f) + jit * .25f - .05f * expf(-vib * 28))
               : q.f0 * (1.10f - .26f * u + .24f * acc * q.swing + .05f * q.swing * osc(T * 1.7f + q.f0) + jit);
      N.set(p->nf > 0 ? p->nf : p->f2 * 1.3f, 1.6f);
      F[0].set(f1 * q.size, 6);
      F[1].set(f2 * q.size, 9);
      F[2].set(f3 * q.size, 10);
      F[3].set(3500 * q.size, 8);
      B.set(p->f2 < 1000 ? 900 : p->c == 'k' || p->c == 'g' ? 2000 : 4200, 1.1f);
    }
    v += (tv - v) * .0035f;
    n += (tn - n) * .0035f;
    h += (th - h) * .004f;
    pulse *= .9985f;
    ph += f / SR;
    ph -= floorf(ph);
    float gl = ph < .42f ? .5f - .5f * cosf(PI * ph / .42f) : ph < .60f ? cosf(PI * .5f * (ph - .42f) / .18f) : 0, x = nz();
    float src = (gl - prev) * SR / std::max(60.f, f) * .16f * v + x * (h + lim * v) * (.4f + .6f * gl);
    prev = gl;
    w[i0 + i] +=
        (F[0].bp(src) + .62f * F[1].bp(src) + .36f * F[2].bp(src) + .20f * F[3].bp(src) + N.bp(x) * n * .55f + B.bp(x) * (pulse > .2f ? pulse : 0) * .5f) *
        amp;
  }
  return at + dur;
}
