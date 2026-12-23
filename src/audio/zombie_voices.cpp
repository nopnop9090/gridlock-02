// GRIDLOCK '02 - the throats, bones and flesh of the dead. One ruined larynx for all of them: it skips beats, slips into the octave below, leaks air and rattles
#include "audio/zombie_voices.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <utility>

#include "audio/foley.h"
#include "core/math.h"

namespace {
struct Key {  // a moment of an utterance: where the pitch, the mouth and the breath are by then
  float u, hz, open, round, loud;
};
struct Throat {
  float size = 1;    // above 1 a smaller head
  float rough = .5f; // how unevenly the folds beat
  float sub = .4f;   // the octave below
  float air = .3f, wet = 0, tear = 2.5f, tremble = 0;
};

struct Dead : Foley {
  explicit Dead(uint32_t seed) { nz = Hiss(seed * 977 + 13), r = Rng(seed * 31 + 7); }

  void utter(Wave &w, float at, float dur, const Throat &q, std::initializer_list<Key> keys, float amp) {
    const Key *k = keys.begin();
    const int nk = (int)keys.size();
    Svf F[4], N[2], low;
    low.set(4200 * std::min(1.5f, q.size), .6f);
    float ph = 0, period = 1, beat = 1, prev = 0, shake = 0, bubble = 0, bubF = 300, bubP = 0;
    int parity = 0;
    const size_t i0 = (size_t)(at * SR), n = (size_t)(dur * SR);
    float hz = k[0].hz, open = 0, rnd = 0, loud = 0;
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      const float u = (float)i / n, t = i / SR;
      if (i % 32 == 0) {
        int a = 0;
        while (a < nk - 2 && u > k[a + 1].u) a++;
        const float x = smooth(k[a].u, k[a + 1].u, u);
        hz = lerp(k[a].hz, k[a + 1].hz, x), open = lerp(k[a].open, k[a + 1].open, x), rnd = lerp(k[a].round, k[a + 1].round, x), loud = lerp(k[a].loud, k[a + 1].loud, x);
        shake += (r.r(-1, 1) - shake) * .05f;
        hz *= 1 + .10f * q.rough * shake * 4 + q.tremble * .06f * sinf(TAU * 6.3f * t);
        F[0].set((270 + 560 * open) * q.size * (1 - .12f * rnd), 5);
        F[1].set((1750 - 850 * rnd - 250 * open) * q.size, 7);
        F[2].set((2500 - 250 * rnd) * q.size, 8);
        F[3].set(3500 * q.size, 6);
        N[0].set((900 + 900 * open) * q.size, 1.2f);
        N[1].set(3100 * q.size, 1.6f);
      }
      ph += hz * period / SR;
      if (ph >= 1) {  // the next beat of the folds is late, weak, or missing
        ph -= 1;
        parity ^= 1;
        period = 1 / std::max(.35f, 1 + q.rough * r.r(-.32f, .38f));
        beat = (r.chance(q.rough * .10f) ? .12f : 1 - q.rough * .45f * r.f()) * (parity ? 1 : 1 - q.sub);
      }
      const float g = ph < .62f ? sinf(PI * ph / .62f) * ph / .62f * beat : 0, d = g - prev;  // opens slowly, snaps shut
      prev = g;
      const float hiss = nz(), src = d * SR / (std::max(40.f, hz) * 5.f) + hiss * q.air * (.03f + .22f * g);
      float y = F[0].bp(src) * 1.5f + F[1].bp(src) * .85f + F[2].bp(src) * .5f + F[3].bp(src) * .25f + src * .10f + (N[0].bp(hiss) + .5f * N[1].bp(hiss)) * q.air * (.07f + .25f * g);
      if (q.wet > 0) {  // bubbles come up through it
        if (bubble < .01f && r.chance(38.f * q.wet / SR)) bubble = r.r(.5f, 1.2f), bubF = r.r(170, 520);
        bubble *= 1 - 26.f / SR;
        bubF *= 1 + 5.f / SR;
        bubP += bubF / SR;
        y = y * (1 - .55f * q.wet * bubble) + osc(bubP) * bubble * q.wet * .7f;
      }
      const float env = smooth(0, .06f, t) * smooth(dur, dur - std::min(.18f, dur * .3f), t);
      w[i0 + i] += low.lp(tanhf(y * q.tear * loud)) * env * amp;
    }
  }
  void squelch(Wave &w, float at, float T, float amp, float f, int n) {  // wet things giving way
    for (int i = 0; i < n; i++) {
      const float t = at + T * powf(r.f(), 1.4f);
      burst(w, t, f * r.r(.6f, 2.4f), r.r(1.5f, 5), r.r(35, 95), amp * r.r(.25f, 1), r.r(.002f, .010f));
    }
    burst(w, at, f * .5f, .8f, 6 / T, amp * .5f, .012f);
  }
  void crack(Wave &w, float at, float amp, float p) {
    burst(w, at, 1900 * p, 2.2f, 160, amp, .0003f);
    mode(w, at, 640 * p, 90, amp * .5f);
    mode(w, at, 1480 * p, 130, amp * .35f);
  }
  void body(Wave &w, float at, float f, float decay, float amp) {
    const size_t i0 = (size_t)(at * SR);
    float ph = 0;
    for (size_t i = i0; i < w.size(); i++) {
      const float t = (i - i0) / SR, e = expf(-t * decay);
      if (e < .001f) break;
      ph += f * (.55f + .6f * expf(-t * 24)) / SR;
      w[i] += osc(ph) * e * amp * std::min(1.f, t * 900);
    }
  }
  static void dark(Wave &w, float f) {
    Svf s;
    s.set(f, .6f);
    for (float &v : w) v = s.lp(v);
  }
};
}  // namespace

std::vector<Wave> zombieVoice(int sfx) {
  std::vector<Wave> out;
  Dead d(sfx);
  Rng &r = d.r;
  auto add = [&](Wave w, float pk) {
    Foley::level(w, pk);
    out.push_back(std::move(w));
  };
  switch (sfx) {
    case SX_Z_GROAN:
      for (int v = 0; v < 9; v++) {
        const float T = r.r(1.3f, 2.7f), f = r.r(66, 104);
        Wave w = Foley::len(T + .25f);
        Throat q{r.r(.88f, 1.04f), r.r(.45f, .85f), r.r(.3f, .7f), r.r(.25f, .6f), v % 4 == 3 ? .5f : 0.f, r.r(1.8f, 3.f), r.r(0, .6f)};
        if (v % 3 == 0) d.utter(w, 0, T, q, {{0, f, .15f, .9f, .4f}, {.35f, f * 1.22f, .65f, .7f, 1}, {.75f, f * 1.05f, .5f, .9f, .8f}, {1, f * .68f, .1f, 1, .3f}}, 1);
        else if (v % 3 == 1) d.utter(w, 0, T, q, {{0, f * .8f, .4f, .3f, .5f}, {.5f, f * .92f, .55f, .5f, .9f}, {.7f, f * 1.3f, .8f, .4f, 1}, {1, f * .75f, .3f, .6f, .3f}}, 1);
        else {  // in two goes, as if there had been a word once
          d.utter(w, 0, T * .42f, q, {{0, f * 1.1f, .3f, 1, .5f}, {.5f, f * 1.2f, .7f, .6f, 1}, {1, f * .9f, .3f, .9f, .4f}}, .8f);
          d.utter(w, T * .47f, T * .53f, q, {{0, f * .95f, .5f, .7f, .6f}, {.4f, f * 1.05f, .8f, .4f, 1}, {1, f * .62f, .2f, .9f, .2f}}, 1);
        }
        Foley::room(w, .10f);
        add(std::move(w), .62f);
      }
      break;
    case SX_Z_GROWL:
      for (int v = 0; v < 7; v++) {
        const float T = r.r(.7f, 1.3f), f = r.r(74, 118);
        Wave w = Foley::len(T + .15f);
        d.utter(w, 0, T, {r.r(.9f, 1.05f), .95f, .75f, .5f, v % 3 ? .15f : .5f, 4.2f, 0}, {{0, f * .8f, .3f, .2f, .5f}, {.3f, f, .5f, 0, 1}, {.7f, f * (v % 2 ? 1.5f : .9f), .8f, .1f, 1}, {1, f * .7f, .4f, .2f, .5f}}, 1);
        add(std::move(w), .72f);
      }
      break;
    case SX_Z_SCREECH:
      for (int v = 0; v < 6; v++) {
        const float T = r.r(.6f, 1.15f), f = r.r(300, 430);
        Wave w = Foley::len(T + .3f);
        d.utter(w, 0, T, {1.12f, .55f, .45f, .7f, 0, 4.5f, 1}, {{0, f * .55f, .4f, .2f, .6f}, {.18f, f * 1.15f, 1, 0, 1}, {.6f, f * 1.3f, .9f, 0, 1}, {1, f * .5f, .4f, .3f, .4f}}, 1);
        d.utter(w, .02f, T * .9f, {.95f, .9f, .8f, .3f, 0, 3, 0}, {{0, f * .27f, .4f, .2f, .5f}, {1, f * .33f, .8f, 0, .8f}}, .35f);
        Foley::room(w, .16f);
        add(std::move(w), .74f);
      }
      break;
    case SX_Z_SCREAM:  // the one that calls the others: two voices a hair apart, going up until it hurts
      for (int v = 0; v < 3; v++) {
        const float T = 2.0f, f = 520 + 50.f * v;
        Wave w = Foley::len(T + .8f);
        d.utter(w, 0, T, {1.25f, .30f, .25f, .8f, 0, 5, 1.2f}, {{0, f * .5f, .3f, .2f, .3f}, {.15f, f, 1, 0, 1}, {.55f, f * 1.45f, 1, 0, 1}, {.85f, f * 1.62f, .9f, 0, 1}, {1, f * .6f, .5f, .3f, .3f}}, 1);
        d.utter(w, .03f, T, {1.18f, .45f, .5f, .5f, 0, 5, 1.6f}, {{0, f * .53f, .3f, .2f, .3f}, {.15f, f * 1.06f, 1, 0, 1}, {.55f, f * 1.51f, 1, 0, 1}, {.85f, f * 1.70f, .9f, 0, 1}, {1, f * .5f, .5f, .3f, .3f}}, .8f);
        Foley::room(w, .28f);
        add(std::move(w), .92f);
      }
      break;
    case SX_Z_GURGLE:
      for (int v = 0; v < 6; v++) {
        const float T = r.r(1.f, 2.1f), f = r.r(58, 92);
        Wave w = Foley::len(T + .15f);
        d.utter(w, 0, T, {.86f, .9f, .6f, .55f, 1, 2.2f, 0}, {{0, f, .2f, 1, .5f}, {.4f, f * 1.2f, .6f, .8f, 1}, {1, f * .7f, .2f, 1, .3f}}, 1);
        d.squelch(w, 0, T, .12f, 420, 14);
        add(std::move(w), .68f);
      }
      break;
    case SX_Z_ROAR:
      for (int v = 0; v < 4; v++) {
        const float T = r.r(1.4f, 2.2f), f = r.r(48, 62);
        Wave w = Foley::len(T + .5f);
        d.utter(w, 0, T, {.70f, .85f, .8f, .6f, .2f, 5.5f, 0}, {{0, f * .8f, .3f, .7f, .5f}, {.2f, f * 1.5f, 1, .3f, 1}, {.6f, f * 1.7f, .9f, .2f, 1}, {1, f * .8f, .4f, .8f, .4f}}, 1);
        d.utter(w, .05f, T * .9f, {.55f, .7f, .6f, .2f, 0, 3, 0}, {{0, f * .5f, .3f, .9f, .6f}, {1, f * .55f, .5f, .8f, .8f}}, .5f);
        Foley::room(w, .22f);
        add(std::move(w), .92f);
      }
      break;
    case SX_Z_HOWL:  // far away, more than one
      for (int v = 0; v < 3; v++) {
        Wave w = Foley::len(5.2f);
        for (int k = 0; k < 4; k++) {
          const float f = r.r(150, 290), T = r.r(2.2f, 3.6f);
          d.utter(w, r.r(0, 1.3f), T, {r.r(.95f, 1.1f), .22f, .3f, .3f, 0, 1.6f, .8f}, {{0, f * .7f, .2f, 1, .3f}, {.3f, f * 1.25f, .5f, .9f, 1}, {.7f, f * 1.18f, .45f, 1, .9f}, {1, f * .75f, .1f, 1, .2f}}, r.r(.4f, 1));
        }
        Dead::dark(w, 1500);
        Foley::room(w, .4f);
        Foley::room(w, .4f);
        add(std::move(w), .6f);
      }
      break;
    case SX_Z_MURMUR:  // a crowd of them, from where they are too many to tell apart
      for (int v = 0; v < 3; v++) {
        Wave w = Foley::len(4.6f);
        for (int k = 0; k < 11; k++) {
          const float f = r.r(62, 128), T = r.r(1.2f, 2.4f);
          d.utter(w, r.r(0, 4.5f - T), T, {r.r(.85f, 1.15f), .7f, .5f, .5f, k % 4 ? 0.f : .6f, 1.6f, .2f}, {{0, f, .2f, .9f, .3f}, {.5f, f * r.r(.9f, 1.25f), .5f, .7f, 1}, {1, f * .75f, .2f, 1, .2f}}, r.r(.3f, .8f));
        }
        Dead::dark(w, 1900);
        Foley::room(w, .25f);
        for (size_t i = 0; i < w.size(); i++) w[i] *= smooth(0, .7f, i / Foley::SR) * smooth(4.6f, 3.8f, i / Foley::SR);
        add(std::move(w), .55f);
      }
      break;
    case SX_Z_HERALD:  // a sermon without words: three throats in one, and it breathes in to speak
      for (int v = 0; v < 4; v++) {
        Wave w = Foley::len(4.4f);
        float t = .1f;
        const float f = 58 + 4.f * v;
        while (t < 3.2f) {
          const float T = r.r(.22f, .62f), a = r.f(), b = r.f(), g = r.r(.9f, 1.2f);
          for (int k = 0; k < 3; k++) {
            static const float P[] = {1, 1.498f, 2.03f}, Z[] = {.78f, .92f, 1.2f}, G[] = {1, .45f, .28f};
            d.utter(w, t + k * .013f, T, {Z[k], .35f, .55f, k == 2 ? 1.2f : .4f, 0, 2.2f, 0}, {{0, f * P[k] * g, a, b, .5f}, {.4f, f * P[k] * g * 1.04f, b, a, 1}, {1, f * P[k] * g * .9f, a * .4f, .8f, .4f}}, G[k]);
          }
          t += T + (r.chance(.3f) ? r.r(.15f, .3f) : .03f);
        }
        if (v % 2) std::reverse(w.begin(), w.end());
        Foley::room(w, .35f);
        add(std::move(w), .85f);
      }
      break;
    case SX_Z_DIE:
      for (int v = 0; v < 7; v++) {
        const float T = r.r(.5f, 1.1f), f = r.r(90, 150);
        Wave w = Foley::len(T + .15f);
        d.utter(w, 0, T, {r.r(.9f, 1.05f), .8f, .6f, .7f, v % 2 ? .8f : .2f, 3, 0}, {{0, f * 1.4f, .8f, .2f, 1}, {.3f, f, .6f, .5f, .8f}, {1, f * .4f, .1f, 1, .15f}}, 1);
        add(std::move(w), .6f);
      }
      break;
    case SX_Z_BITE:
      for (int v = 0; v < 5; v++) {
        Wave w = Foley::len(.55f);
        d.crack(w, .03f, .8f, .8f);
        d.squelch(w, .03f, .35f, 1, 620, 16);
        d.crack(w, r.r(.12f, .22f), .4f, 1.1f);
        Dead::dark(w, 5200);
        add(std::move(w), .7f);
      }
      break;
    case SX_Z_FLESH:
      for (int v = 0; v < 7; v++) {
        Wave w = Foley::len(.32f);
        d.body(w, 0, r.r(95, 135), 26, .9f);
        d.burst(w, 0, r.r(650, 1100), .9f, 60, .9f, .0008f);
        d.squelch(w, .008f, .12f, .6f, 900, 7);
        add(std::move(w), .72f);
      }
      break;
    case SX_Z_RIP:
      for (int v = 0; v < 5; v++) {
        Wave w = Foley::len(.6f);
        const int n = 22;
        for (int i = 0; i < n; i++) d.burst(w, .16f * powf((float)i / n, 1.3f), r.r(1100, 2600), 2.5f, 150, .3f + .5f * i / n, .0006f);  // sinews, one after the other
        d.crack(w, .15f, 1, .7f);
        d.body(w, .16f, 90, 18, .7f);
        d.squelch(w, .17f, .3f, .8f, 560, 14);
        add(std::move(w), .8f);
      }
      break;
    case SX_Z_BONE:
      for (int v = 0; v < 6; v++) {
        Wave w = Foley::len(.35f);
        d.body(w, 0, 105, 24, .6f);
        for (int i = 0, n = 2 + r.i(3); i < n; i++) d.crack(w, i * r.r(.012f, .034f), 1 - .22f * i, r.r(.6f, 1.2f));
        add(std::move(w), .75f);
      }
      break;
    case SX_Z_POP:
      for (int v = 0; v < 3; v++) {
        Wave w = Foley::len(1.3f);
        d.body(w, 0, 74, 9, 1.2f);
        d.burst(w, 0, 420, .7f, 18, 1.4f, .001f);
        d.squelch(w, .02f, .4f, 1, 480, 30);
        for (int i = 0; i < 26; i++) d.burst(w, r.r(.25f, 1.1f), r.r(500, 1700), 3, 90, r.r(.08f, .3f), .002f);  // what comes down again
        add(std::move(w), .92f);
      }
      break;
    case SX_Z_ARMOR:
      for (int v = 0; v < 5; v++) {
        Wave w = Foley::len(.3f);
        const float p = r.r(.85f, 1.2f);
        d.mode(w, 0, 930 * p, 34, .6f);
        d.mode(w, 0, 1610 * p, 46, .4f);
        d.mode(w, 0, 2870 * p, 60, .25f);
        d.burst(w, 0, 3200, 1.2f, 120, .7f, .0003f);
        d.body(w, 0, 150, 40, .5f);
        add(std::move(w), .7f);
      }
      break;
    case SX_Z_HAMMER:  // fists on whatever keeps them out
      for (int v = 0; v < 6; v++) {
        Wave w = Foley::len(.45f);
        const float p = r.r(.8f, 1.2f);
        d.body(w, 0, 82 * p, 17, 1);
        d.mode(w, 0, 212 * p, 30, .5f);
        d.mode(w, .002f, 390 * p, 42, .3f);
        d.burst(w, 0, 700, .8f, 70, .5f, .0008f);
        if (v % 2) d.burst(w, .05f, 2400, 3, 60, .14f, .001f), d.mode(w, .06f, 1240 * p, 40, .08f);
        Foley::room(w, .1f);
        add(std::move(w), .8f);
      }
      break;
    case SX_Z_SHUFFLE:
      for (int v = 0; v < 6; v++) {
        const float T = r.r(.28f, .5f);
        Wave w = Foley::len(T + .1f);
        Svf a;
        a.set(r.r(900, 1700), .8f);
        for (size_t i = 0; i < (size_t)(T * Foley::SR); i++) {
          const float u = i / (T * Foley::SR);
          w[i] += a.bp(d.nz()) * sinf(PI * powf(u, .6f)) * (.7f + .3f * sinf(u * 90 + v));
        }
        d.burst(w, T * .85f, 260, 1, 60, .8f, .002f);
        add(std::move(w), .5f);
      }
      break;
    case SX_Z_LID:
      for (int v = 0; v < 4; v++) {
        Wave w = Foley::len(1.5f);
        float t = 0, gap = .19f, a = 1;
        for (int i = 0; i < 9; i++, t += gap, gap *= .74f, a *= .74f) {
          static const float M[] = {318, 547, 893, 1290, 1984, 2710};
          for (int k = 0; k < 6; k++) d.mode(w, t, M[k] * (1 + .004f * i), 7 + 3.f * k, a * .4f / (1 + .5f * k));
          d.burst(w, t, 1700, .9f, 90, a * .5f, .0004f);
        }
        add(std::move(w), .72f);
      }
      break;
    case SX_Z_EARTH:
      for (int v = 0; v < 3; v++) {
        Wave w = Foley::len(1.4f);
        d.body(w, 0, 60, 7, 1);
        for (int i = 0; i < 60; i++) d.burst(w, 1.1f * powf(r.f(), 1.6f), r.r(250, 1500), 1.2f, r.r(40, 110), r.r(.08f, .5f), .002f);
        Dead::dark(w, 2600);
        add(std::move(w), .72f);
      }
      break;
    default: break;
  }
  return out;
}
