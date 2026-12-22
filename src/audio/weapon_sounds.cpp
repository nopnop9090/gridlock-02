// GRIDLOCK '02 - what the weapons sound like: a near punch, the mechanism, and the street answering
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "core/math.h"
#include "audio/noises.h"
#include "audio/synth.h"

// The shot as the houses give it back: a few dull copies, further apart and darker each time.
static void street(Noises &q, Wave &w, float amp, float dark, std::initializer_list<float> at) {
  float a = amp;
  for (float t : at) {
    q.roar(w, t, dark, 160, 7, 5.5f, a, .3f);
    a *= .68f;
  }
}

// Fades both ends so that grains of T seconds, started every T / 2, add up to one even sound.
static void grain(Wave &w) {
  const size_t n = w.size();
  for (size_t i = 0; i < n; i++) {
    const float s = sinf(PI * (i + .5f) / n);
    w[i] *= s * s;
  }
}

std::vector<Wave> Noises::arms(int kind) {
  std::vector<Wave> out;
  auto add = [&](Wave w, float pk) {
    level(w, pk);
    out.push_back(std::move(w));
  };
  auto click = [&](Wave &w, float t, float f, float a) {  // two bits of steel
    burst(w, t, f, .9f, 230, a);
    mode(w, t, f * .42f, 110, a * .4f);
    mode(w, t, f * .93f, 160, a * .3f);
  };
  switch (kind) {
    case SX_MAGNUM:
      for (int v = 0; v < 3; v++) {
        Wave w = len(1.7f);
        burst(w, 0, 2700 + v * 200, .4f, 62, 2.6f, .0001f);
        burst(w, .001f, 800, .5f, 27, 2.1f, .0003f);
        sweep(w, 0, .16f, 190, 52, .5f, 1.3f);
        roar(w, .003f, 4600, 260, 11, 5.5f, 1.4f);
        drive(w, 2.5f);
        street(*this, w, .5f, 1500, {.13f + v * .01f, .27f, .49f});
        add(w, 1);
      }
      break;
    case SX_SHOTGUN:
    case SX_AUTOSHOT:
      for (int v = 0; v < 3; v++) {
        const bool a = kind == SX_AUTOSHOT;
        Wave w = len(a ? .8f : 1.6f);
        burst(w, 0, 1900 + v * 160, .3f, a ? 70 : 48, 2.6f, .0001f);
        burst(w, .001f, 520, .5f, a ? 30 : 20, 2.3f, .0004f);
        sweep(w, 0, a ? .11f : .19f, 150, 42, .5f, 1.5f);
        roar(w, .002f, 3900, 240, a ? 14 : 9, a ? 8 : 5, 1.6f, .2f);
        drive(w, 2.6f);
        if (!a) street(*this, w, .5f, 1200, {.11f, .24f + v * .015f, .46f});
        add(w, 1);
      }
      break;
    case SX_RIFLE:
      for (int v = 0; v < 4; v++) {
        Wave w = len(.75f);
        burst(w, 0, 4300 + v * 330, .4f, 92, 2.6f, .0001f);
        burst(w, .0006f, 1250, .5f, 48, 1.8f, .0002f);
        sweep(w, 0, .08f, 210, 70, .5f, 1.1f);
        roar(w, .002f, 5600, 420, 17, 9.5f, 1.1f);
        drive(w, 2.4f);
        mode(w, .036f, 2450, 150, .08f);
        street(*this, w, .26f, 1700, {.10f + v * .008f, .21f});
        add(w, .97f);
      }
      break;
    case SX_HUNTING:
      for (int v = 0; v < 2; v++) {
        Wave w = len(2.6f);
        burst(w, 0, 5200, .3f, 80, 3, .00006f);
        burst(w, .0007f, 1000, .5f, 26, 2.2f, .0002f);
        sweep(w, 0, .15f, 170, 46, .5f, 1.3f);
        roar(w, .002f, 6200, 260, 8, 3.8f, 1.5f);
        drive(w, 2.6f);
        street(*this, w, .62f, 1700, {.17f, .36f + v * .02f, .62f, 1.02f});
        add(w, 1);
      }
      break;
    case SX_MINIGUN:
      for (int v = 0; v < 4; v++) {
        Wave w = len(.30f);
        burst(w, 0, 3300 + v * 420, .4f, 120, 2.2f, .0001f);
        burst(w, .0005f, 980, .5f, 60, 1.7f, .0002f);
        sweep(w, 0, .05f, 180, 80, .5f, 1.1f);
        roar(w, .002f, 4000, 500, 24, 19, .8f);
        drive(w, 2.2f);
        add(w, .85f);
      }
      break;
    case SX_THUMP:
      for (int v = 0; v < 2; v++) {
        Wave w = len(.7f);
        sweep(w, 0, .15f, 260, 62, .6f, 1.5f);
        burst(w, 0, 620, .6f, 42, 1.6f, .0006f);
        burst(w, .001f, 2600, .6f, 120, .6f);
        roar(w, .01f, 1600, 220, 10, 9, .6f);
        mode(w, .05f, 1450 + v * 90, 38, .14f);
        drive(w, 1.7f);
        add(w, .9f);
      }
      break;
    case SX_ROCKET: {
      Wave w = len(2.4f);
      burst(w, 0, 1300, .4f, 26, 2.2f, .0004f);
      sweep(w, 0, .2f, 140, 44, .5f, 1.4f);
      roar(w, .03f, 6800, 700, 1.5f, 1.7f, 1.7f, .7f);
      whoosh(w, .02f, 1.7f, 700, 2900, .8f);
      drive(w, 1.9f);
      add(w, 1);
      break;
    }
    case SX_NAIL:
      for (int v = 0; v < 3; v++) {
        Wave w = len(.30f);
        burst(w, 0, 2500 + v * 150, .7f, 120, 1.5f, .0002f);
        mode(w, 0, 310 + v * 14, 60, .9f);
        mode(w, .001f, 3100 + v * 210, 60, .35f);
        whoosh(w, .012f, .12f, 5200, 3000, .7f);
        burst(w, .055f, 1400, .8f, 160, .5f);
        drive(w, 1.4f);
        add(w, .7f);
      }
      break;
    case SX_BLAST:
      for (int v = 0; v < 2; v++) {
        Wave w = len(3.1f);
        float ph = 0;
        for (size_t i = 0; i < w.size(); i++) {
          const float t = i / SR;
          ph += (34 + 90 * expf(-t * 11) + 210 * expf(-t * 80)) / SR;
          w[i] = osc(ph) * expf(-t * 3.2f) * 1.6f * std::min(1.f, t * 1500);
        }
        burst(w, 0, 3600, .3f, 46, 3, .0001f);
        roar(w, 0, 6400, 150, 5.5f, 2.3f, 2.4f, .4f);
        drive(w, 2.2f);
        street(*this, w, .55f, 900, {.19f, .41f + v * .03f, .74f});
        for (int k = 0; k < 3; k++) clatter(w, .42f + k * .27f + v * .06f, .10f, 1.1f + .25f * k, 6);
        for (int k = 0; k < 26; k++) burst(w, .3f + r.f() * 1.6f, r.r(900, 3400), 1, 170, r.r(.02f, .09f));
        room(w, .14f);
        add(w, 1);
      }
      break;
    case SX_FWOOM: {
      Wave w = len(1.5f);
      whoosh(w, 0, .5f, 160, 900, 2.0f);
      roar(w, .10f, 2100, 260, 2.6f, 2.6f, 1.8f, .9f);
      sweep(w, 0, .3f, 58, 92, 1, .9f);
      drive(w, 1.5f);
      add(w, .9f);
      break;
    }
    case SX_ARC:  // mains hum torn to pieces: 60 Hz gates bursts of crackle
      for (int v = 0; v < 4; v++) {
        Wave w = len(.26f);
        Svf s, u;
        s.set(3400 + v * 500, .8f);
        u.set(7200, .7f);
        float ph = r.f(), gate = 0, hum = r.f();
        for (size_t i = 0; i < w.size(); i++) {
          const float t = i / SR;
          hum += 120 / SR;
          if (r.f() < .0052f) gate = r.r(.5f, 1.4f);
          gate *= .9972f;
          ph += (1900 + 900 * sinf(t * 700 + v)) / SR;
          const float x = nz();
          w[i] = (s.bp(x) * 1.5f + u.bp(x) * .9f + osc(ph) * .22f) * gate + (osc(hum) + .6f * osc(hum * 3) + .3f * osc(hum * 7)) * .22f;
        }
        for (int k = 0; k < 5; k++) burst(w, r.f() * .2f, r.r(4000, 9000), .5f, 420, r.r(.6f, 1.6f), .00005f);
        for (size_t i = 0; i < w.size(); i++) w[i] *= smooth(0, .006f, i / SR) * smooth(.26f, .12f, i / SR);
        drive(w, 1.6f);
        add(w, .72f);
      }
      break;
    case SX_FLAME:
      for (int v = 0; v < 4; v++) {
        Wave w = len(.56f);
        Svf s, u;
        s.set(420 + 60 * v, .7f);
        u.set(1500 + 170 * v, .8f);
        float m = 1, b = 0;
        for (size_t i = 0; i < w.size(); i++) {
          if (i % 64 == 0) m += (r.r(.45f, 1.55f) - m) * .10f;
          b = b * .55f + nz() * .45f;
          w[i] = (s.bp(b) * 2.6f + u.bp(b) * 1.1f + b * .12f) * m;
        }
        drive(w, 1.5f);
        grain(w);
        add(w, .8f);
      }
      break;
    case SX_SAW_IDLE:
    case SX_SAW_REV:  // a small two-stroke: pulses with a rattle, and under load the teeth
      for (int v = 0; v < 3; v++) {
        const bool rev = kind == SX_SAW_REV;
        Wave w = len(rev ? .42f : .56f);
        Svf s, u;
        s.set(rev ? 900 : 520, 1.4f);
        u.set(rev ? 2600 : 1700, 1.1f);
        float ph = r.f(), wob = r.f();
        const float hz = rev ? 148 + v * 3 : 44 + v;
        for (size_t i = 0; i < w.size(); i++) {
          const float t = i / SR;
          ph += hz * (1 + .03f * osc(wob + t * 9)) / SR;
          const float c = ph - floorf(ph), pop = expf(-c * (rev ? 5 : 9)) * (1 - .25f * osc(floorf(ph) * .37f));
          const float x = pop * (1 + .8f * nz()) - .3f;
          w[i] = s.bp(x) * 1.6f + u.bp(x) * (rev ? 1.2f : .7f) + osc(ph) * .35f * pop + (rev ? .16f * nz() * (.6f + .4f * osc(ph * 4)) : 0);
        }
        drive(w, rev ? 2.4f : 1.8f);
        grain(w);
        add(w, rev ? .8f : .6f);
      }
      break;
    case SX_SPIN:
      for (int v = 0; v < 2; v++) {
        Wave w = len(.42f);
        float ph = r.f();
        Svf s;
        s.set(2400, 1.3f);
        for (size_t i = 0; i < w.size(); i++) {
          ph += 236 / SR;
          w[i] = osc(ph) * .5f + osc(ph * 2.01f + .2f) * .3f + osc(ph * 5.03f) * .16f + s.bp(nz()) * .35f * (.7f + .3f * osc(ph * .5f));
        }
        grain(w);
        add(w, .5f);
      }
      break;
    case SX_PUMP: {
      Wave w = len(.52f);
      whoosh(w, 0, .10f, 1200, 2400, .5f);
      click(w, .09f, 1700, 1);
      mode(w, .09f, 240, 60, .7f);
      whoosh(w, .17f, .10f, 2200, 1300, .5f);
      click(w, .27f, 2300, 1.1f);
      mode(w, .27f, 190, 55, .8f);
      drive(w, 1.4f);
      add(w, .8f);
      break;
    }
    case SX_SHELL:
      for (int v = 0; v < 3; v++) {
        Wave w = len(.24f);
        burst(w, 0, 1500 + v * 130, .9f, 170, .6f);
        whoosh(w, .01f, .08f, 1500, 2600, .4f);
        click(w, .085f, 2500 + v * 160, .9f);
        mode(w, .085f, 330, 70, .4f);
        add(w, .55f);
      }
      break;
    case SX_CLIP_OUT: {
      Wave w = len(.40f);
      click(w, 0, 2900, .8f);
      whoosh(w, .02f, .12f, 1700, 1000, .5f);
      burst(w, .13f, 900, .8f, 110, .5f);
      add(w, .6f);
      break;
    }
    case SX_CLIP_IN: {
      Wave w = len(.36f);
      burst(w, 0, 1300, .8f, 140, .5f);
      click(w, .07f, 2100, 1.1f);
      mode(w, .07f, 220, 50, .8f);
      drive(w, 1.3f);
      add(w, .72f);
      break;
    }
    case SX_BOLT: {
      Wave w = len(.62f);
      click(w, 0, 3000, .7f);
      whoosh(w, .05f, .10f, 2100, 3400, .5f);
      click(w, .16f, 1900, .9f);
      whoosh(w, .24f, .09f, 3200, 1900, .5f);
      click(w, .34f, 2400, 1.1f);
      mode(w, .34f, 260, 60, .6f);
      click(w, .43f, 3300, .5f);
      add(w, .72f);
      break;
    }
    case SX_CYLINDER: {
      Wave w = len(.7f);
      click(w, 0, 2500, .9f);
      float t = .10f, g = .024f;
      for (int k = 0; k < 13 && t < .6f; k++) {
        burst(w, t, 4300, 1, 320, .5f - .02f * k);
        mode(w, t, 2900, 220, .2f);
        t += g;
        g *= 1.09f;
      }
      add(w, .55f);
      break;
    }
    case SX_PIN: {
      Wave w = len(.55f);
      click(w, 0, 3900, .6f);
      mode(w, .05f, 3150, 13, .5f);
      mode(w, .05f, 4730, 17, .35f);
      burst(w, .05f, 5200, 1, 200, .4f);
      add(w, .45f);
      break;
    }
    case SX_BOUNCE:
      for (int v = 0; v < 3; v++) {
        Wave w = len(.30f);
        burst(w, 0, 1500 + 200 * v, .8f, 130, .9f);
        mode(w, 0, 640 + 70 * v, 46, .7f);
        mode(w, 0, 1720 + 160 * v, 58, .4f);
        mode(w, 0, 180, 60, .4f);
        add(w, .65f);
      }
      break;
    case SX_CASING:
      for (int v = 0; v < 4; v++) {
        Wave w = len(.62f);
        float t = 0, g = r.r(.10f, .15f), a = 1;
        for (int k = 0; k < 5; k++) {
          const float f = r.r(4300, 5900);
          mode(w, t, f, 42, a * .7f);
          mode(w, t, f * 1.52f, 60, a * .3f);
          burst(w, t, 6400, 1, 420, a * .4f);
          t += g;
          g *= .62f;
          a *= .6f;
        }
        add(w, .3f);
      }
      break;
    case SX_CHOP:
      for (int v = 0; v < 4; v++) {
        Wave w = len(.34f);
        burst(w, 0, 1500 + v * 180, .6f, 85, 1.4f, .0004f);
        burst(w, .004f, 480, .6f, 48, 1.3f, .001f);
        mode(w, 0, 92 + v * 8, 30, 1.1f);
        whoosh(w, .012f, .13f, 900, 420, 1.1f);
        for (int k = 0; k < 7; k++) burst(w, .01f + r.f() * .10f, r.r(700, 2100), 1.2f, 160, r.r(.2f, .6f));
        drive(w, 1.6f);
        add(w, .9f);
      }
      break;
    case SX_HITMARK: {
      Wave w = len(.09f);
      mode(w, 0, 1650, 70, .8f);
      mode(w, 0, 2480, 90, .5f);
      burst(w, 0, 4200, 1, 330, .4f);
      add(w, .4f);
      break;
    }
    default:
      break;
  }
  return out;
}
