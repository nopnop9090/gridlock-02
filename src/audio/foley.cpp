// GRIDLOCK '02 - one-shots, rendered once
#include "audio/foley.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <utility>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "audio/synth.h"

void Foley::level(Wave &w, float peak) {
  float m = 1e-6f;
  for (float v : w) m = std::max(m, fabsf(v));
  for (float &v : w) v *= peak / m;
  size_t n = w.size(), f = std::min<size_t>(n / 4, 900);
  for (size_t i = 0; i < f; i++) w[n - 1 - i] *= (float)i / f;
}

void Foley::mode(Wave &w, float at, float f, float decay, float amp) {
  size_t i0 = (size_t)(at * SR);
  float ph = 0;
  for (size_t i = i0; i < w.size(); i++) {
    float t = (i - i0) / SR, e = expf(-t * decay);
    if (e < .001f) break;
    w[i] += osc(ph) * e * amp * std::min(1.f, t * 4000);
    ph += f / SR;
  }
}

void Foley::burst(Wave &w, float at, float f, float q, float decay, float amp, float attack) {
  Svf s;
  s.set(f, q);
  size_t i0 = (size_t)(at * SR);
  for (size_t i = i0; i < w.size(); i++) {
    float t = (i - i0) / SR, e = expf(-t * decay) * std::min(1.f, t / attack);
    if (t > attack && e < .001f) break;
    w[i] += s.bp(nz()) * e * amp * sqrtf(q + .5f) * 1.6f;
  }
}

void Foley::voice(Wave &w, float at, float dur, float f0, float f1, std::initializer_list<int> vow, float size, float amp, float breath, float hStart) {
  static const Vowel V[] = {{790, 1230, 2550}, {540, 1850, 2500}, {310, 2250, 3000}, {500, 900, 2450}, {340, 830, 2300}, {700, 1650, 2450}};
  const int *v = vow.begin();
  int nv = (int)vow.size();
  Svf F[4];
  float ph = r.f(), prev = 0, vib = r.r(4.5f, 6.2f), vp = r.f(), jit = 0;
  size_t i0 = (size_t)(at * SR), n = (size_t)(dur * SR);
  for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
    float u = (float)i / n, t = i / SR;
    if (i % 32 == 0) {
      float x = std::min(u * 1.7f, 1.f) * (nv - 1);
      int a = std::min((int)x, std::max(0, nv - 2)), b = std::min(a + 1, nv - 1);
      float k = smooth(0, 1, x - a);
      F[0].set(lerp(V[v[a]].f1, V[v[b]].f1, k) * size, 6);
      F[1].set(lerp(V[v[a]].f2, V[v[b]].f2, k) * size, 9);
      F[2].set(lerp(V[v[a]].f3, V[v[b]].f3, k) * size, 10);
      F[3].set(3500 * size, 8);
      jit = .97f * jit + .012f * nz();
    }
    float f = lerp(f0, f1, u) * (1 + .10f * sinf(PI * std::min(u * 1.4f, 1.f))) * (1 + .013f * osc(vp + t * vib) + jit);
    ph += f / SR;
    ph -= floorf(ph);
    float g = ph < .42f ? .5f - .5f * cosf(PI * ph / .42f) : ph < .60f ? cosf(PI * .5f * (ph - .42f) / .18f) : 0;
    float src = (g - prev) * SR / f * .16f;
    prev = g;
    float voiced = smooth(hStart * .5f, hStart + .02f, t);
    src = src * voiced + nz() * (breath + .5f * (1 - voiced) * (hStart > 0)) * (.4f + .6f * g);
    float e = smooth(0, .045f, t) * smooth(1, .62f, u);
    w[i0 + i] += (F[0].bp(src) + .62f * F[1].bp(src) + .34f * F[2].bp(src) + .20f * F[3].bp(src)) * e * amp;
  }
}

void Foley::room(Wave &w, float amt) {
  static const int D[] = {1013, 1637, 2309, 3221};
  for (int k = 0; k < 4; k++)
    for (size_t i = w.size() - 1; i >= (size_t)D[k]; i--) w[i] += w[i - D[k]] * amt * (1 - k * .18f);
}

std::vector<Wave> Foley::make(int kind) {
  std::vector<Wave> out;
  auto add = [&](Wave w, float pk) {
    level(w, pk);
    out.push_back(std::move(w));
  };
  switch (kind) {
    case SX_POP:
      for (int v = 0; v < 3; v++) {
        Wave w = len(.26f);
        burst(w, 0, 4300 + v * 400, .6f, 420, 1.9f, .0002f);
        burst(w, .0005f, 1900, .8f, 210, .9f);
        deck(w, 0, 1.0f, 1.55f + v * .05f);
        mode(w, 0, 131, 42, .55f);
        burst(w, .028f + v * .004f, 900, .8f, 60, .07f, .01f);
        add(w, .95f);
      }
      break;
    case SX_LAND:
      for (int v = 0; v < 3; v++) {
        Wave w = len(.36f);
        float g = .014f + v * .006f;
        for (int k = 0; k < 2; k++) {
          float a = k * g, m = k ? .8f : 1;
          mode(w, a, 88 + k * 9, 26, .85f * m);
          mode(w, a, 146, 34, .5f * m);
          burst(w, a, 2300 + k * 500, .6f, 190, 1.5f * m, .0002f);
          burst(w, a, 620, .8f, 80, .35f * m);
          deck(w, a, .42f * m, .86f + k * .07f);
        }
        for (int k = 0; k < 4; k++) mode(w, .05f + k * .021f + v * .003f, 3100 + k * 270, 120, .035f / (1 + k));
        add(w, .95f);
      }
      break;
    case SX_CATCH:
      for (int v = 0; v < 2; v++) {
        Wave w = len(.12f);
        burst(w, 0, 1100, .7f, 210, .6f);
        burst(w, .017f + v * .006f, 1300, .7f, 230, .45f);
        deck(w, 0, .28f, 1.1f);
        deck(w, .017f + v * .006f, .2f, 1.25f);
        add(w, .8f);
      }
      break;
    case SX_PUSH:
      for (int v = 0; v < 3; v++) {
        Wave w = len(.24f);
        Svf a, b;
        float d = 0;
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR, u = t / .22f, e = smooth(0, .10f, u) * smooth(1, .35f, u);
          if (i % 32 == 0) {
            a.set(900 + 1300 * u + v * 90, .8f);
            b.set(3600, .7f);
          }
          if (nz() > .93f) d = nz();
          d *= .90f;
          float x = nz() * .55f + d * 1.6f;
          w[i] = (a.bp(x) + .35f * b.bp(x)) * e;
        }
        mode(w, .004f, 95, 60, .16f);
        add(w, .7f);
      }
      break;
    case SX_CLANK:
      for (int v = 0; v < 3; v++) {
        Wave w = len(.62f);
        burst(w, 0, 4200, .6f, 420, .8f, .0002f);
        ring(w, 0, 1, 1 + v * .06f, 1.1f);
        ring(w, .023f + v * .006f, .55f, 1.09f - v * .04f, .8f);
        mode(w, 0, 118, 30, .5f);
        deck(w, 0, .3f, .95f);
        add(w, .9f);
      }
      break;
    case SX_SCRAPE:
      for (int v = 0; v < 2; v++) {
        Wave w = len(.40f);
        Svf a, b;
        float d = 0;
        a.set(820 + v * 120, .9f);
        b.set(2300, .8f);
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR;
          if (nz() > .90f) d = nz();
          d *= .86f;
          float x = nz() * .5f + d * 1.7f;
          w[i] = (a.bp(x) + .5f * b.bp(x)) * expf(-t * 11) * std::min(1.f, t * 900);
        }
        mode(w, 0, 150, 40, .5f);
        deck(w, 0, .35f, .8f);
        add(w, .9f);
      }
      break;
    case SX_BAIL:
      for (int v = 0; v < 2; v++) {
        Wave w = len(1.25f);
        auto thud = [&](float a, float m) {
          mode(w, a, 62, 17, m);
          mode(w, a, 101, 26, .6f * m);
          burst(w, a, 420, .6f, 48, .55f * m, .002f);
        };
        thud(0, 1);
        thud(.17f + v * .03f, .55f);
        burst(w, .05f, 1100, .6f, 6, .16f, .03f);
        float a = .11f, g = .13f;
        for (int k = 0; k < 7; k++) {
          deck(w, a, .55f * powf(.76f, (float)k), r.r(.85f, 1.25f));
          burst(w, a, 2600, .8f, 260, .35f * powf(.74f, (float)k));
          if (k == 1 || k == 3) ring(w, a, .16f, 1.2f, .6f);
          a += g;
          g *= r.r(.72f, .9f);
        }
        add(w, .95f);
      }
      break;
    case SX_SPLASH: {
      Wave w = len(1.3f);
      Svf a, b;
      for (size_t i = 0; i < w.size(); i++) {
        float t = i / SR;
        if (i % 32 == 0) {
          a.set(420 + 2900 * expf(-t * 4.2f), .55f);
          b.set(5200, .6f);
        }
        float x = nz();
        w[i] = a.bp(x) * expf(-t * 4.6f) * std::min(1.f, t * 120) + b.bp(x) * .30f * expf(-t * 3.2f) * smooth(.03f, .16f, t);
      }
      mode(w, .01f, 74, 14, .55f);
      for (int k = 0; k < 34; k++) drop(w, r.r(.08f, 1.05f), r.r(420, 1900), r.r(.03f, .12f));
      add(w, .9f);
    } break;
    case SX_CHEER:
      for (int v = 0; v < 2; v++) crowd(out, v, true);
      break;
    case SX_OOH:
      for (int v = 0; v < 2; v++) crowd(out, v, false);
      break;
    case SX_SHOUT:
      for (float h : {1.f, 1.62f}) {
        float z = h > 1 ? 1.17f : 1;
        Wave w = len(.42f);
        voice(w, 0, .34f, 205 * h, 168 * h, {V_E, V_E, V_I}, z, 1, .10f, .035f);
        add(w, .8f);
        w = len(.40f);
        voice(w, 0, .33f, 190 * h, 150 * h, {V_I, V_O, V_O}, .97f * z, 1, .06f);
        add(w, .8f);
        w = len(.55f);
        voice(w, 0, .46f, 185 * h, 225 * h, {V_U, V_O, V_A}, 1.02f * z, 1, .08f);
        add(w, .8f);
        w = len(.45f);
        voice(w, 0, .36f, 240 * h, 160 * h, {V_A, V_A, V_U}, z, 1, .12f);
        add(w, .8f);
      }
      for (auto &q : out) room(q, .12f);
      break;         // "hey!", "yo!", "whoa!", "ow!" by low voices, then by high ones
    case SX_HORN: {  // seven drivers: who taps, who taps twice, who leans on it
      struct Toot {
        float f[3], cut, on[6];
      };
      static const Toot h[] = {{{408, 512}, 1900, {0, .16f, .25f, .70f}},
                               {{349, 440}, 1900, {0, .60f}},
                               {{466, 554}, 2100, {0, .17f}},
                               {{311, 392}, 1700, {0, 1.25f}},
                               {{370, 466}, 1900, {0, .10f, .19f, .30f, .40f, .62f}},
                               {{147, 185, 220}, 1300, {0, .85f}},
                               {{494, 0}, 2300, {0, .12f, .24f, .38f}}};
      for (auto &q : h) {
        Wave w = len(1.6f);
        Svf s;
        s.set(q.cut, .8f);
        float ph[3] = {};
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR, e = 0, x = 0;
          for (int k = 0; k < 6; k += 2)
            if (q.on[k + 1] > 0) e += smooth(q.on[k], q.on[k] + .015f, t) * smooth(q.on[k + 1], q.on[k + 1] - .03f, t);
          for (int k = 0; k < 3; k++)
            if (q.f[k] > 0) {
              ph[k] += q.f[k] * (.96f + .04f * e) / SR;
              x += tanhf(2.6f * osc(ph[k]) + .8f * osc(ph[k] * 2 + .1f));
            }
          w[i] = s.lp(x) * e;
        }
        room(w, .30f);
        add(w, .8f);
      }
    } break;
    case SX_WHOOSH:
      for (int v = 0; v < 2; v++) {
        Wave w = len(.34f);
        Svf s;
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR / .32f;
          if (i % 32 == 0) s.set(380 + 1500 * sinf(PI * std::min(1.f, t)) + v * 80, 1.1f);
          float h = .5f + .5f * osc(t * 2 + .1f);
          w[i] = s.bp(nz()) * powf(std::max(0.f, sinf(PI * std::min(1.f, t))), 1.6f) * (.45f + .55f * h);
        }
        add(w, .6f);
      }
      break;
    case SX_TAPE: {
      Wave w = len(.62f);
      burst(w, 0, 1500, .6f, 170, .8f);
      mode(w, 0, 146, 34, .8f);
      mode(w, 0, 820, 90, .3f);
      burst(w, .115f, 2300, .6f, 220, .6f);
      mode(w, .115f, 236, 50, .5f);
      mode(w, .115f, 1240, 120, .25f);
      Svf s;
      float ph = 0;
      for (size_t i = 0; i < w.size(); i++) {
        float t = i / SR, e = smooth(.10f, .2f, t) * smooth(.6f, .34f, t);
        ph += (240 + 900 * smooth(.1f, .5f, t)) / SR;
        if (i % 64 == 0) s.set(1700 + 1500 * t, 2);
        w[i] += (osc(ph) * .05f + osc(ph * 2.01f) * .03f + s.bp(nz()) * .12f) * e;
      }
      add(w, .85f);
    } break;
    case SX_FLUTTER:
      for (int v = 0; v < 2; v++) {
        Wave w = len(1.7f);
        for (int b = 0; b < 7; b++) {
          float at = r.r(0, .22f), rate = r.r(8.5f, 11.5f), f = r.r(520, 980), lv = r.r(.5f, 1);
          Svf s, h;
          s.set(f, .9f);
          h.set(f * 3.4f, 1.2f);
          size_t i0 = (size_t)(at * SR);
          for (size_t i = i0; i < w.size(); i++) {
            float t = (i - i0) / SR, q = t * rate * (1 - .10f * t), u = q - floorf(q), e = u < .35f ? sinf(PI * u / .35f) : 0;
            if (e <= 0) {
              s.bp(0);
              h.bp(0);
              continue;
            }
            float x = nz();
            w[i] += (s.bp(x) + .45f * h.bp(x)) * e * e * lv * expf(-t * 2.4f);
          }
        }
        add(w, .8f);
      }
      break;
    case SX_BANK: {
      static const float nt[] = {659.26f, 830.61f, 987.77f, 1318.5f};
      Wave w = len(1.1f);
      for (int k = 0; k < 4; k++) {
        float a = k * .062f, m = k == 3 ? 1 : .62f, d = k == 3 ? 4.2f : 11;
        mode(w, a, nt[k], d, .5f * m);
        mode(w, a, nt[k] * 2.0f, d * 1.8f, .20f * m);
        mode(w, a, nt[k] * 4.07f, d * 5, .16f * m);
        burst(w, a, 6200, 1, 420, .07f * m);
      }
      for (size_t i = w.size() - 1; i > 6615; i--) w[i] += w[i - 6615] * .24f;
      add(w, .7f);
    } break;
    case SX_CURB:
      for (int v = 0; v < 3; v++) {
        Wave w = len(.20f);
        mode(w, 0, 108 + v * 9, 30, .9f);
        burst(w, 0, 1700, .7f, 260, .7f);
        deck(w, 0, .38f, .92f + v * .05f);
        burst(w, .022f + v * .004f, 1500, .7f, 240, .4f);
        mode(w, .022f + v * .004f, 122, 38, .45f);
        add(w, .85f);
      }
      break;
    case SX_JOINT:
      for (int v = 0; v < 4; v++) {
        Wave w = len(.10f);
        mode(w, 0, 122 + v * 11, 52, .9f);
        mode(w, 0, 268 + v * 17, 85, .38f);
        burst(w, 0, 1900 + v * 320, .7f, 330, 1.5f, .0002f);
        add(w, .8f);
      }
      break;
    case SX_DROP:
      for (int v = 0; v < 6; v++) {
        Wave w = len(.09f);
        drop(w, 0, 620 + v * 260, 1);
        add(w, .6f);
      }
      break;
  }
  return out;
}

void Foley::drop(Wave &w, float at, float f, float amp) {
  size_t i0 = (size_t)(at * SR);
  float ph = 0;
  for (size_t i = i0; i < w.size(); i++) {
    float t = (i - i0) / SR, e = expf(-t * 62) * std::min(1.f, t * 700);
    if (t > .01f && e < .002f) break;
    ph += f * (1 + t * 14) / SR;
    w[i] += osc(ph) * e * amp;
  }
}  // a bubble: short sine that glides up

void Foley::crowd(std::vector<Wave> &out, int v, bool happy) {
  Wave w = len(happy ? 2.5f : 1.5f);
  int n = happy ? 13 : 9;
  for (int i = 0; i < n; i++) {
    bool high = i % 3 == 1;
    float sz = high ? r.r(1.10f, 1.22f) : r.r(.92f, 1.05f), f = high ? r.r(270, 390) : r.r(135, 215), at = r.r(0, .30f), lv = r.r(.55f, 1);
    if (!happy)
      voice(w, at * .5f, r.r(.75f, 1.15f), f * 1.12f, f * .74f, {V_O, V_O, V_U}, sz, lv, .10f);
    else if (i % 4 == 0)
      voice(w, at, r.r(1.0f, 1.7f), f * 1.7f, f * 2.15f, {V_U, V_U}, sz, lv * .9f, .05f);
    else if (i % 4 == 1)
      voice(w, at, r.r(.8f, 1.4f), f * 1.45f, f * 1.15f, {V_I, V_E, V_AE}, sz, lv, .12f);
    else if (i % 4 == 2)
      voice(w, at, r.r(.9f, 1.5f), f * 1.5f, f * 1.3f, {V_O, V_O, V_O}, sz, lv, .12f);
    else {
      voice(w, at, .38f, f * 1.5f, f * 1.3f, {V_E, V_AE}, sz, lv, .14f, .03f);
      voice(w, at + .52f, .55f, f * 1.6f, f * 1.25f, {V_E, V_AE}, sz, lv, .14f, .03f);
    }
  }
  if (happy) {
    for (int c = 0; c < 9; c++) {
      float t = r.r(.08f, .5f), gap = r.r(.19f, .27f), f = r.r(950, 2100), lv = r.r(.5f, 1.1f);
      while (t < 2.25f) {
        burst(w, t, f, 1.3f, 150, lv * .55f * smooth(2.4f, 1.3f, t), .0008f);
        t += gap * r.r(.93f, 1.07f);
      }
    }
    for (int k = 0; k < 1 + v; k++) {
      float a = .35f + k * .55f, ph = 0;
      for (size_t i = 0; i < SR * .62f; i++) {
        float t = i / SR, u = t / .62f, f = 1750 + 950 * smooth(0, .35f, u) - 520 * smooth(.5f, 1, u);
        ph += f / SR;
        w[(size_t)(a * SR) + i] += (osc(ph) + .12f * nz()) * smooth(0, .05f, u) * smooth(1, .8f, u) * .20f;
      }
    }
  }
  room(w, .20f);
  level(w, .8f);
  out.push_back(std::move(w));
}
