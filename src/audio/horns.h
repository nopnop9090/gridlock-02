// GRIDLOCK '02 - horns, and what a vehicle sounds like as a whole
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "core/math.h"
#include "vehicles/specs.h"
#include "audio/synth.h"
#include "audio/engines.h"

struct HornSpec {
  float f[4];
  float cut, attack, level;
};

// ---- horns, one chord per kind of vehicle: up to four reeds, brightness, and how quickly it speaks ----
extern const HornSpec HORN[VK_N];

// What the audio thread is told about one vehicle, every frame.
struct RideIn {
  uint32_t key = 0;
  int kind = 0;
  bool own = false, engine = false;
  float rpm = 0, load = 0, speed = 0, slip = 0, scrape = 0, pedal = 0, spray = 0, soft = 0, deck = 0;
  bool horn = false, beep = false;
  float gain = 0, pan = 0, dop = 1, dull = 0;
};  // key: which vehicle, 0 = none. soft: wheels on grass or earth, deck: on the steel of the bridge. dull: 0 clear .. 1 behind walls

// One vehicle as heard. Everything is smoothed here, since news arrives once a picture and the ear hears every step.
struct Ride {
  RideIn in;
  uint32_t key = 0;
  Motor motor;
  Svf t1, t2, wd, sk, sn, hf, sc[3], tw;
  Hiss nz{9};
  float rpm = 0, load = 0, speed = 0, slip = 0, scrape = 0, gain = 0, pan = 0, dop = 1, dull = 0, run = 0, hornE = 0, hornT = 0, boost = 0, whis = 0,
        sq[3] = {}, wob = 0, hp[4] = {}, beepT = 0, beepP = 0, tick = 0, tock = 0, seam = 0, chain = 0, lp1 = 0, lp2 = 0, popT = 0, wasLoad = 0, grain = 0,
        soft = 0, deck = 0, spray = 0, last = 0, held = 0;
  int pops = 0;
  bool stopped = true;
  struct Cue {
    int sfx;
    float vol, pitch;
  };  // one-shots it wants played: shifts, backfires, air brakes
  // Renders n samples into o (mono, before distance) and returns whether anything sounded.
  template <class F>
  bool run_(float *o, int n, F &&cue) {
    const float SR = 44100, dt = n / SR;
    if (in.key != key) {
      gain *= expf(-90 * dt);
      if (gain < .002f) {
        key = in.key;
        float p = in.pan;
        RideIn q = in;
        Hiss z = nz;
        *this = Ride();
        in = q;
        key = q.key;
        nz = z;
        pan = p;
        dop = q.dop;
        dull = q.dull;
        rpm = q.rpm;
        load = q.load;
        speed = q.speed;
        soft = q.soft;
        deck = q.deck;
        spray = q.spray;
        run = q.engine;
        stopped = q.speed < 1;
        motor.reset(q.key);
      }
    }
    if (!key) return false;
    auto e = [&](float &v, float t, float r) {
      float a = v;
      v += (t - v) * (1 - expf(-r * dt));
      return a;
    };
    const RideIn t = in.key == key ? in : RideIn{key, in.kind};
    const int kind = std::max(0, std::min((int)VK_N - 1, t.kind));
    const MotorSpec &m = MOTOR[kind];
    const bool two = VEH[kind].cls != VC_CAR, heavy = kind == VK_TRUCK || kind == VK_BUS;
    e(gain, in.key == key ? t.gain : 0, 14);
    e(dop, t.dop, 12);
    float r0 = e(rpm, t.engine ? std::max(t.rpm, m.idle * .92f) : 0, t.own ? 26 : 12), run0 = e(run, t.engine ? 1.f : 0.f, 9),
          h0 = e(hornE, t.horn ? 1.f : 0.f, t.horn ? HORN[kind].attack : 60);
    e(load, t.engine ? t.load : 0, t.own ? 22 : 7);
    e(speed, t.speed, 12);
    e(slip, t.slip, t.slip > slip ? 26 : 13);
    e(scrape, t.scrape, t.scrape > scrape ? 40 : 12);
    e(pan, t.pan, 14);
    e(dull, t.dull, 9);
    e(soft, t.soft, 9);
    e(deck, t.deck, 6);
    e(spray, t.spray, 3);
    if (gain < .0008f && t.gain < .0008f) return false;
    memset(o, 0, sizeof(float) * n);
    if (m.cyl && run > .002f)
      motor.run(m, o, n, std::max(200.f, r0), std::max(200.f, rpm), load, run0 * .34f * (1 + 1.3f * (1 - sat(load * 1.3f))),
                run * .34f * (1 + 1.3f * (1 - sat(load * 1.3f))), dop);
    const float rev = m.cyl ? sat((rpm - m.idle) / (m.red - m.idle)) : 0;
    // lifting off at high revs: unburnt fuel goes bang in the pipe. Lorries sigh instead.
    if (t.engine && wasLoad > .72f && load < .5f && rev > .5f) {
      wasLoad = 0;
      if (kind == VK_MUSCLE || kind == VK_SPORT || kind == VK_SPORTBIKE || kind == VK_CHOPPER) {
        pops = 1 + (int)(3 * fabsf(nz()));
        popT = .07f;
      } else if (heavy)
        cue(Cue{SX_AIRBRAKE, .10f, 1.7f});
    } else if (load > .8f)
      wasLoad = load;
    if (pops > 0 && (popT -= dt) < 0) {
      pops--;
      popT = .06f + .16f * fabsf(nz());
      cue(Cue{SX_BACKFIRE, (.18f + .22f * fabsf(nz())) * (t.own ? 1.f : .8f), .9f + .3f * fabsf(nz())});
    }
    if (speed > 5)
      stopped = false;
    else if (!stopped && speed < .5f) {
      stopped = true;
      if (heavy) cue(Cue{SX_AIRBRAKE, .34f, kind == VK_BUS ? .92f : 1.08f});
    }
    // turbo
    if (heavy) {
      e(boost, load * smooth(.1f, .7f, rev), load > boost ? 1.6f : 4);
      const float f = (1400 + 5200 * boost) * dop;
      tw.set(f, 7);
      if (boost > .02f)
        for (int i = 0; i < n; i++) {
          whis += f / SR;
          whis -= floorf(whis);
          o[i] += (osc(whis) * .020f + tw.bp(nz()) * .05f) * boost;
        }
    }
    // tyres on the road, water thrown up by them, air around the body
    const float sp = speed * dop, tr = powf(sat(speed / 38), 1.25f) * (heavy ? 1.5f : two ? .6f : 1), wn = powf(sat(speed / 50), 2) * (two ? 1.7f : 1);
    if (tr > .0005f) {
      t1.set((heavy ? 260 : 420) + sp * 9 - soft * 160, .9f);
      t2.set(1300 + sp * 34 - soft * 700, .7f);
      wd.set(500 + sp * 22, .5f);
      const float a = tr * (.46f + soft * .5f), b = tr * (.20f + .55f * spray + soft * .12f), c = wn * .20f, dk = deck * tr * .20f, dp = 38.f + speed * 7.1f;
      for (int i = 0; i < n; i++) {
        float x = nz(), y = nz();
        chain += dp / SR;
        chain -= floorf(chain);
        o[i] += t1.bp(x) * a + t2.bp(y) * b + wd.bp(x) * c + (osc(chain) + .6f * osc(chain * 2) + .3f * osc(chain * 5)) * dk * (.8f + .2f * y);
      }
    }
    // tyres sliding: three notes that fight each other. In the wet they only hiss.
    if (slip > .004f) {
      const float dry = (1 - .8f * spray) * (1 - soft),
                  base = (heavy                ? 470
                          : two                ? 930
                          : kind == VK_COMPACT ? 860
                                               : 730) *
                         (.92f + .16f * slip) * dop,
                  lv = slip * (.4f + .6f * sat(speed / 9 + .3f));
      wob = wob * .97f + nz() * .12f;
      sk.set(base * 1.75f, .8f);
      sn.set(2100 + 900 * slip - 900 * soft, .6f);
      for (int i = 0; i < n; i++) {
        float x = nz(), f = base * (1 + .035f * wob + .004f * x) / SR;
        sq[0] += f;
        sq[1] += f * 1.062f;
        sq[2] += f * 1.51f;
        for (float &q : sq) q -= floorf(q);
        float s = tanhf(2.2f * (osc(sq[0]) + .8f * osc(sq[1]) + .45f * osc(sq[2])));
        o[i] += (sk.bp(s + .4f * x) * .30f * dry + s * .05f * dry + sn.bp(x) * (.16f + .22f * spray + .3f * soft)) * lv;
      }
    }
    if (scrape > .004f) {
      sc[0].set(560, 3);
      sc[1].set(1480 + 500 * scrape, 4);
      sc[2].set(3350, 3);
      for (int i = 0; i < n; i++) {
        float x = nz();
        if (nz() > .985f) grain = nz() * 2.4f;
        grain *= .90f;
        float y = x * .45f + grain;
        o[i] += (sc[0].bp(y) * .8f + sc[1].bp(y) * .75f + sc[2].bp(x * .5f + grain) * .4f) * scrape * .62f;
      }
    }
    // seams between the plates of the bridge go by under both axles
    if (deck > .5f && speed > 3) {
      seam += speed * dt;
      float wb = VEH[kind].axF - VEH[kind].axR;
      if (last < 15 && seam >= 15) cue(Cue{SX_JOINT, .10f + .012f * speed, .55f});
      if (seam >= 15 + wb) {
        cue(Cue{SX_JOINT, .09f + .011f * speed, .52f});
        seam -= 15;
      }
      last = seam;
    }
    if (hornE > .001f || h0 > .001f) {  // a cab always taps twice before it leans on it
      const HornSpec &q = HORN[kind];
      if (hornT == 0)
        for (float &p : hp) p = 0;
      hornT += dt;
      float tap = kind == VK_CAB ? smooth(.13f, .11f, hornT) + smooth(.20f, .22f, hornT) : 1;
      hf.set(q.cut * dop, .8f);
      int c = 0;
      for (float f : q.f) c += f > 0;
      for (int i = 0; i < n; i++) {
        float x = 0, u = (float)i / n, ev = (h0 + (hornE - h0) * u) * tap;
        for (int k = 0; k < c; k++) {
          hp[k] += q.f[k] * dop * (1 - .04f * (1 - ev)) / SR;
          hp[k] -= floorf(hp[k]);
          x += tanhf(2.7f * osc(hp[k]) + 1.1f * osc(hp[k] * 2 + .13f));
        }
        o[i] += (hf.lp(x) + .10f * x) * ev * q.level * .16f / sqrtf((float)c);
      }
    } else
      hornT = 0;
    if (t.beep && kind >= VK_VAN && kind <= VK_BUS) {
      beepT += dt;
      if (beepT > 1) beepT -= 1;
      float on = beepT < .5f ? .10f : 0;
      for (int i = 0; i < n; i++) {
        held += (on - held) * .004f;
        beepP += 1080 * dop / SR;
        beepP -= floorf(beepP);
        o[i] += tanhf(2.5f * osc(beepP)) * held;
      }
    } else if (held > 1e-5f)
      for (int i = 0; i < n; i++) {
        held *= .995f;
        beepP += 1080 / SR;
        beepP -= floorf(beepP);
        o[i] += tanhf(2.5f * osc(beepP)) * held;
      }
    if (kind == VK_BMX && speed > .4f) {
      float hz = t.pedal > .1f ? 5 + speed * 3.3f : speed * 17;
      tick += hz * dt;
      if (tick > 1) {
        tick -= floorf(tick);
        tock = 1;
      }
      float a = t.pedal > .1f ? .45f : .90f;
      hf.set(t.pedal > .1f ? 2400 : 4300, 3);
      sk.set(1500, 4);
      for (int i = 0; i < n; i++) {
        tock *= t.pedal > .1f ? .985f : .93f;
        float x = nz() * tock;
        o[i] += (hf.bp(x) + .5f * sk.bp(x)) * a;
      }
    }  // freewheel ticking, or the chain taking the strain
    return true;
  }
};
