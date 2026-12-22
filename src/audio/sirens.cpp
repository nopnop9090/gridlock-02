// GRIDLOCK '02 - sirens
#include "audio/sirens.h"

#include <cmath>

#include "core/math.h"
#include "audio/synth.h"

bool Siren::run(float *o, int n) {
  const float SR = 44100, dt = n / SR;
  auto e = [&](float &v, float g, float r) { v += (g - v) * (1 - expf(-r * dt)); };
  float g0 = gain;
  if (in.key != key) {
    e(gain, 0, 40);
    if (gain < .002f) {
      key = in.key;
      gain = 0;
      pan = in.pan;
      dop = in.dop;
      dull = in.dull;
      t = (key % 17) * .31f;
    }
  } else
    e(gain, in.key ? in.gain : 0, 6);
  if (!key || (gain < .0004f && in.gain < .0004f)) return false;
  e(pan, in.pan, 10);
  e(dop, in.dop, 12);
  e(dull, in.dull, 8);
  hold -= dt;
  if (in.near != yelp && hold < 0) {
    yelp = in.near;
    hold = 2.6f;
    t = 0;
  }
  blip -= dt;
  if (blip < -14 - (int)(key % 9)) blip = .34f;
  a.set(1250 * dop, .7f);
  b.set(2700 * dop, 1.1f);
  for (int i = 0; i < n; i++) {
    float u = (float)i / n;
    t += 1 / SR;
    float per = yelp ? .34f : 4.8f, x = t / per;
    x -= floorf(x);
    float s = yelp ? (x < .55f ? smooth(0, .55f, x) : 1 - smooth(.55f, 1, x)) : (x < .38f ? smooth(-.1f, .38f, x) : 1 - smooth(.38f, 1.05f, x)),
          f = (blip > 0 ? 390 : 620 + 860 * s) * dop;
    ph += f / SR;
    ph -= floorf(ph);
    float w = tanhf(3.2f * osc(ph) + (blip > 0 ? 2.f : .8f) * osc(ph * 2 + .1f));
    o[i] = (a.bp(w) * .9f + b.bp(w) * .35f + w * .12f) * (g0 + (gain - g0) * u);
  }
  return true;
}
