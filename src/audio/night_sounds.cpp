// GRIDLOCK '02 - the sounds of zombie time that are not the dead themselves
#include <algorithm>
#include <cmath>

#include "audio/noises.h"

std::vector<Wave> Noises::dark(int kind) {
  std::vector<Wave> out;
  auto add = [&](Wave w, float pk) {
    level(w, pk);
    out.push_back(std::move(w));
  };
  const float SR_ = 44100;
  // a tone with a few overtones, a soft start and a soft end
  auto pipe = [&](Wave &w, float at, float d, float hz, float amp, float edge, float shake = 0) {
    float ph = 0;
    const int i0 = (int)(at * SR_), n = (int)(d * SR_);
    for (int i = 0; i < n && i0 + i < (int)w.size(); i++) {
      const float t = i / SR_, e = std::min(1.f, t * 60) * std::min(1.f, (d - t) * 18);
      ph += hz * (1 + shake * osc(t * 5.3f)) / SR_;
      w[i0 + i] += amp * e * tanhf(edge * (osc(ph) + .4f * osc(ph * 2) + .22f * osc(ph * 3)));
    }
  };
  switch (kind) {
    case SX_ALERT: {  // a horn nobody has serviced since the cold war: three notes down, twice
      Wave w = len(3.4f);
      for (int k = 0; k < 2; k++)
        for (int i = 0; i < 3; i++) {
          static const int N[3] = {58, 54, 47};
          const float at = k * 1.45f + i * .40f, d = i == 2 ? .62f : .36f;
          pipe(w, at, d, noteHz(N[i]), .6f, 2.2f, .003f);
          pipe(w, at, d, noteHz(N[i]) * 1.007f, .35f, 3.f, .004f);
          burst(w, at, 900, .6f, 30, .3f);
        }
      room(w, .35f);
      add(std::move(w), .55f);
    } break;
    case SX_POWERDOWN: {
      Wave w = len(3.2f);
      float ph = 0;
      for (int i = 0; i < (int)w.size(); i++) {
        const float t = i / SR_, f = 118 * expf(-t * 1.05f) + 14;
        ph += f / SR_;
        w[i] += tanhf(2.4f * (osc(ph) + .5f * osc(ph * 2.01f) + .3f * osc(ph * 4.02f))) * expf(-t * .9f) * std::min(1.f, t * 40) * .6f;
      }
      for (int i = 0; i < 7; i++) {
        const float at = .05f + i * .33f + r.r(0, .1f);
        mode(w, at, 74 + i * 3.f, 16, .8f);
        burst(w, at, 1900, .7f, 70, .35f);
      }
      room(w, .4f);
      add(std::move(w), .7f);
    } break;
    case SX_DAWN: {  // the first chord that means well
      Wave w = len(6);
      static const int N[6] = {41, 53, 60, 64, 69, 76};
      for (int k = 0; k < 6; k++)
        for (float de : {-.0022f, .0019f}) {
          float ph = 0;
          const float hz = noteHz(N[k]) * (1 + de), in = .5f + k * .16f;
          for (int i = 0; i < (int)w.size(); i++) {
            const float t = i / SR_, e = smooth(0, in + .6f, t) * smooth(6, 3.2f, t);
            ph += hz / SR_;
            w[i] += e * (osc(ph) + .28f * osc(ph * 2) + .10f * osc(ph * 3)) * (.16f - .012f * k);
          }
        }
      bell(w, .1f, noteHz(77), 1.6f, .12f);
      bell(w, .7f, noteHz(81), 1.6f, .10f);
      room(w, .5f);
      add(std::move(w), .5f);
    } break;
    case SX_RANKUP: {
      Wave w = len(1.7f);
      static const int N[4] = {57, 64, 69, 76};
      for (int i = 0; i < 4; i++) {
        pipe(w, i * .085f, i == 3 ? .7f : .2f, noteHz(N[i]), .4f, 1.4f, i == 3 ? .004f : 0);
        bell(w, i * .085f, noteHz(N[i] + 12), 5, .25f);
      }
      mode(w, 0, 62, 12, .8f);
      room(w, .35f);
      add(std::move(w), .5f);
    } break;
    case SX_TILL: {
      Wave w = len(1.1f);
      for (float at : {0.f, .055f}) burst(w, at, 2600, .8f, 90, .5f);
      bell(w, .10f, 2350, 5, .5f);
      deck(w, .20f, .5f, .7f);
      for (int i = 0; i < 9; i++) mode(w, .24f + i * .021f + r.r(0, .01f), r.r(3900, 7600), 60, .12f);
      room(w, .2f);
      add(std::move(w), .5f);
    } break;
    case SX_TASK: {
      Wave w = len(.8f);
      pipe(w, 0, .10f, noteHz(69), .4f, 1.6f);
      pipe(w, .12f, .22f, noteHz(74), .4f, 1.6f);
      burst(w, 0, 1700, .5f, 25, .15f);
      burst(w, .36f, 1700, .5f, 40, .2f);
      add(std::move(w), .4f);
    } break;
    case SX_STATIC:
      for (int v = 0; v < 3; v++) {
        Wave w = len(.55f + v * .2f);
        Svf q;
        float hold = 0, gate = 0;
        for (int i = 0; i < (int)w.size(); i++) {
          const float t = i / SR_;
          if (i % (260 + 170 * v) == 0) {
            q.set(r.r(700, 5200), .9f);
            gate = r.chance(.72f) ? r.r(.3f, 1) : 0;
          }
          if (i % 23 == 0) hold = nz();
          w[i] = (q.bp(nz()) * .8f + hold * .25f) * gate * std::min(1.f, t * 200) * smooth((float)w.size() / SR_, .7f * w.size() / SR_, t);
        }
        add(std::move(w), .4f);
      }
      break;
    case SX_WHISPER:  // too many mouths, and no language
      for (int v = 0; v < 4; v++) {
        Wave w = len(3.2f);
        for (int m = 0; m < 6; m++) {
          float at = r.r(0, .7f);
          while (at < 2.6f) {
            const float d = r.r(.07f, .22f), amp = r.r(.2f, 1) * smooth(0, .8f, at) * smooth(3.1f, 1.7f, at);
            static const float F[5][2] = {{650, 1700}, {420, 2300}, {330, 2700}, {520, 1100}, {2900, 5600}};
            const float *f = F[r.i(5)];
            Svf a, b;
            a.set(f[0] * r.r(.9f, 1.15f), 6);
            b.set(f[1] * r.r(.9f, 1.15f), 7);
            const int i0 = (int)(at * SR_), n = (int)(d * SR_);
            for (int i = 0; i < n && i0 + i < (int)w.size(); i++) {
              const float x = nz();
              w[i0 + i] += (a.bp(x) + .8f * b.bp(x)) * powf(sinf(PI * i / n), 1.4f) * amp * .4f;
            }
            at += d * r.r(.8f, 1.7f);
          }
        }
        if (v & 1) std::reverse(w.begin(), w.end());
        room(w, .6f);
        add(std::move(w), .34f);
      }
      break;
    case SX_THREAT: {
      Wave w = len(3.6f);
      float ph = 0, p2 = 0;
      for (int i = 0; i < (int)w.size(); i++) {
        const float t = i / SR_, e = smooth(0, .12f, t) * expf(-t * 1.0f);
        ph += (39 - 7 * sat(t / 3)) / SR_;
        p2 += (55.3f - 9 * sat(t / 3)) / SR_;
        w[i] = e * tanhf(3.4f * (osc(ph) + .8f * osc(p2) + .35f * osc(ph * 3.02f) * (1 + nz() * .5f)));
      }
      roar(w, 0, 1400, 90, .4f, 2.2f, .35f, .3f);
      room(w, .6f);
      add(std::move(w), .8f);
    } break;
    case SX_WAIL: {  // up and down again, a motor behind it
      Wave w = len(9);
      float ph = 0, q = 0;
      for (int i = 0; i < (int)w.size(); i++) {
        const float t = i / SR_, up = smooth(0, 3.2f, t) * (1 - .82f * smooth(5.4f, 9, t)), f = 130 + 300 * up;
        ph += f / SR_;
        q += f * 1.2f / SR_;
        w[i] = tanhf(1.8f * (osc(ph) + .75f * osc(q) + .3f * osc(ph * 2))) * smooth(0, 1, t) * smooth(9, 6.8f, t) * (.8f + .2f * osc(t * .8f));
      }
      for (int k = 0; k < 2; k++) room(w, .6f);
      add(std::move(w), .5f);
    } break;
    case SX_MEDKIT: {
      Wave w = len(1.6f);
      burst(w, 0, 2900, .8f, 80, .5f);  // the lid
      burst(w, .06f, 1500, .6f, 60, .5f);
      for (int k = 0; k < 3; k++) {  // tape off the roll
        const float at = .32f + k * .2f;
        for (int i = 0; i < 16; i++) burst(w, at + i * .008f, 3200 + i * 90.f, 1.2f, 260, .16f);
      }
      burst(w, 1.05f, 5200, .5f, 5, .32f, .02f);  // and something that hisses and stings
      add(std::move(w), .42f);
    } break;
    case SX_COUGH:
      for (int v = 0; v < 3; v++) {
        Wave w = len(1.2f);
        for (int k = 0; k < 2 + v % 2; k++) {
          const float at = .02f + k * (.30f + .04f * v);
          burst(w, at, 620 + 60 * v, .9f, 13, .9f, .006f);
          burst(w, at, 1550, 1, 22, .5f, .004f);
          voice(w, at + .01f, .16f, 118 - 6.f * v, 84, {V_AE, V_O}, 1, .4f, .9f);
        }
        room(w, .12f);
        add(std::move(w), .5f);
      }
      break;
    case SX_SHOPBELL: {
      Wave w = len(1.3f);
      for (float at : {0.f, .11f, .19f}) bell(w, at, 1870 + at * 300, 6, .4f - at);
      add(std::move(w), .35f);
    } break;
    case SX_ROLLDOWN: {  // a steel curtain comes down all in one go
      Wave w = len(2);
      for (float at = 0; at < 1.1f; at += .021f + .016f * (1 - at)) {
        burst(w, at, r.r(1100, 2600), .8f, 60, .4f + .5f * at);
        mode(w, at, r.r(300, 520), 55, .2f);
      }
      for (int i = 0; i < 6; i++) mode(w, 1.14f, 90 + i * 131.f, 14 + i * 4.f, .9f / (1 + i * .5f));
      burst(w, 1.14f, 1400, .4f, 18, 1.2f);
      room(w, .4f);
      add(std::move(w), .7f);
    } break;
    case SX_GENERATOR: {
      Wave w = len(1);
      for (int i = 0; i < 26; i++) {
        mode(w, i * .037f, 71 + (i & 1) * 9, 42, .7f);
        burst(w, i * .037f, 410, .8f, 90, .25f);
      }
      for (int i = 0; i < (int)w.size(); i++) w[i] *= smooth(0, .08f, i / SR_) * smooth(1, .9f, i / SR_);
      add(std::move(w), .45f);
    } break;
    default: break;
  }
  return out;
}
