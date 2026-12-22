// GRIDLOCK '02 - the mixer: city, weather, traffic, music

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "audio/synth.h"
#include "audio/horns.h"
#include "audio/sirens.h"
#include "audio/mixer.h"

// ---- the city, the weather, the park, the river -----------------------------
// Two blades slapping the air a dozen times a second, a tail rotor that buzzes and a turbine that whines. Far away only the slap is left.
void Mixer::copter(float *x, int n) {
  const float d = rotD, near = rotN;
  fh[0].set(290 * d, .9f);
  fh[1].set(850 * d, .7f);
  fh[2].set(700 * d, .8f);
  for (int i = 0; i < n; i++) {
    blade += 12.4f * d / SR;
    blade -= floorf(blade);
    tailR += 87 * d / SR;
    tailR -= floorf(tailR);
    turb += 2140 * d / SR;
    turb -= floorf(turb);
    const float w = nz(), e = expf(-blade * 8.5f) * sat(blade * 40), a = expf(-(blade < .5f ? blade + .5f : blade - .5f) * 7);
    x[i] = (osc(blade * 6.2f) * .85f + fh[0].bp(w) * 1.5f) * e + fh[1].bp(w) * (.06f + .55f * e + .20f * a) * (.35f + .65f * near) +
           fh[2].bp(tailR < .5f ? tailR : tailR - 1) * .20f * (.3f + .7f * near) + (osc(turb) + .5f * osc(turb * 2.01f)) * .012f * near;
  }
}

// ---- things that happen by chance: distant horns, birds, trains, trouble ----
void Mixer::chance(float dt) {
  const float c = in.core * in.master;
  auto far = [&](int s, float v, float p, float dull, float spread = .9f) { spawn(s, v, nz() * spread, p * in.slow, 0, -1, dull); };
  if ((hornT -= dt * (.4f + in.hum) * (.4f + .7f * in.day)) < 0) {
    hornT = 11 + 21 * uni();
    if (c > .1f) {
      float v = (.020f + .035f * uni()) * c * 1.3f;
      far(SX_HORN, v, .78f + .3f * uni(), .25f);
      if (uni() < .25f) spawn(SX_HORN, v * .8f, nz() * .9f, .8f + .3f * uni(), (int)(SR * (.5f + uni())), -1, .3f);
    }
  }
  if ((farT -= dt * (1.8f - in.day)) < 0) {
    farT = 50 + 70 * uni();
    farE = 17;
  }
  if ((heliT -= dt) < 0) {
    heliT = 130 + 160 * uni();
    if (in.day > .3f && in.rain < .3f) {
      heliE = 22;
      heliP = nz() > 0 ? 1 : -1;
    }
  }
  if (in.birds > .01f && (birdT[0] -= dt * in.birds) < 0) {
    birdT[0] = .5f + 3.2f * uni();
    far(SX_BIRD, (.05f + .09f * uni()) * sqrtf(in.birds), .85f + .3f * uni(), .1f);
  }
  if (in.pigeons > .01f && (birdT[1] -= dt * in.pigeons) < 0) {
    birdT[1] = 1.5f + 5 * uni();
    far(SX_PIGEON, .10f * sqrtf(in.pigeons), .9f + .2f * uni(), 0, .6f);
  }
  if (in.gulls > .01f && (birdT[2] -= dt * in.gulls) < 0) {
    birdT[2] = 2 + 7 * uni();
    far(SX_GULL, (.05f + .10f * uni()) * sqrtf(in.gulls), .9f + .22f * uni(), .15f);
  }
  if (in.gulls > .15f && (ferryT -= dt) < 0) {
    ferryT = 70 + 90 * uni();
    spawn(SX_FERRY, .16f * sqrtf(in.gulls), -.3f, (.94f + .1f * uni()) * in.slow, 0, -1, .3f);
  }
  if (in.day < .5f && in.core < .7f && (barkT -= dt) < 0) {
    barkT = 14 + 30 * uni();
    far(SX_BARK, .07f, .8f + .4f * uni(), .5f);
  }
  if (in.rain > .55f && (thunT -= dt) < 0) {
    thunT = 25 + 45 * uni();
    far(SX_THUNDER, (.25f + .35f * uni()) * in.rain, .8f + .3f * uni(), .2f, .4f);
  }
  if (in.works > .01f && (workT -= dt) < 0) {
    if (uni() < .35f) workKind = (int)(uni() * 2.99f);
    workT = workKind == 0 ? 2.7f + 2 * uni() * (uni() < .4f ? 4 : 0) : 2.2f + 3 * uni();
    spawn(workKind == 0   ? SX_JACKHAMMER
          : workKind == 1 ? SX_HAMMER
                          : SX_SAW,
          .30f * in.works, clampf(in.worksPan + nz() * .1f, -1, 1), (.94f + .1f * uni()) * in.slow, 0, -1, .55f - .4f * in.works);
  }
  // a train under the pavement: it swells, clatters over the joints and is gone
  if ((subT -= dt) < 0) {
    subT = 38 + 50 * uni();
  }
  float k = 13 - (subT > 13 ? 13 : subT);
  subE = subT < 13 ? sinf(PI * k / 13) * sinf(PI * k / 13) : 0;
  if (subE * in.subway > .05f && (rail -= dt) < 0) {
    float v = .22f * subE * in.subway;
    rail = .92f;
    for (float t : {0.f, .10f, .34f, .44f}) spawn(SX_JOINT, v * (t > .3f ? .7f : 1), 0, .55f * in.slow, (int)(t * SR), -1, .6f);
  }
}

// ---- traffic, sirens --------------------------------------------------------
void Mixer::vehicles(int n) {
  for (int k = 0; k < RIDES; k++) {
    Ride &q = ride[k];
    q.in = in.ride[k];
    float g0 = q.gain, x[CH];
    const bool own = q.in.own;
    const float slow = in.slow, pan = own ? 0 : q.pan, gain = q.gain;
    if (!q.run_(x, n, [&](const Ride::Cue &c) {
          if (c.sfx == SX_JOINT && !own && gain < .30f) return;
          spawn(c.sfx, c.vol * std::min(1.f, gain * 1.2f), pan, c.pitch * slow, 0, -1, q.dull, own);
        }))
      continue;
    const float a = 1 - .955f * sqrtf(sat(q.dull));
    if (q.dull > .004f)
      for (int i = 0; i < n; i++) {
        q.lp1 += (x[i] - q.lp1) * a;
        q.lp2 += (q.lp1 - q.lp2) * a;
        x[i] = q.lp2;
      }
    else {
      q.lp1 = q.lp2 = x[n - 1];
    }
    add(x, n, g0, q.gain, pan, own ? .08f : .20f, own ? nl : wl, own ? nr : wr);
    if (q.hornE > .01f)
      for (int i = 0; i < n; i++) ech[i] += x[i] * q.gain * .25f * q.hornE;
  }
  for (int k = 0; k < 3; k++) {
    Siren &s = siren[k];
    s.in = in.siren[k];
    float x[CH];
    if (!s.run(x, n)) continue;
    const float a = 1 - .955f * sqrtf(sat(s.dull));
    for (int i = 0; i < n; i++) {
      s.lp1 += (x[i] - s.lp1) * a;
      x[i] = s.lp1;
      ech[i] += x[i] * .30f;
    }
    add(x, n, 1, 1, s.pan, .30f, wl, wr);
  }
}

// ---- one-shots --------------------------------------------------------------
void Mixer::shots(int n) {
  for (int i = 0; i < n; i++) {
    float dl = popL, dr = popR;
    popL *= .985f;
    popR *= .985f;
    float ol = 0, orr = 0, ec = 0;
    for (auto &q : vs)
      if (q.d) {
        if (q.wait > 0) {
          q.wait--;
          continue;
        }
        int p = (int)q.pos;
        if (p >= q.n) {
          q.d = nullptr;
          continue;
        }
        float f = q.pos - p, s = q.d[p] + (q.d[p + 1] - q.d[p]) * f;
        q.lp += (s - q.lp) * q.a;
        s = q.lp;
        q.last = s;
        q.pos += q.step;
        ec += s * (q.gl + q.gr) * q.echo;
        if (q.near) {
          dl += s * q.gl;
          dr += s * q.gr;
        } else {
          ol += s * q.gl;
          orr += s * q.gr;
        }
      }
    dl *= .62f;
    dr *= .62f;
    ol *= .62f;
    orr *= .62f;
    nl[i] += dl;
    nr[i] += dr;
    wl[i] += ol;
    wr[i] += orr;
    ech[i] += ec * .62f;
    float m = dl + dr + ol + orr;
    send[i] += m * .20f;
  }
}
