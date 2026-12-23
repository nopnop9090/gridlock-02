// GRIDLOCK '02 - the mixer: voices and the board
#include "audio/mixer.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "core/math.h"
#include "audio/synth.h"
#include "audio/radio.h"

// Start a one-shot. If every voice is busy the one nearest its end is replaced and its last sample fades out instead of clicking.
void Mixer::spawn(int t, float vol, float pan, float pitch, int wait, int var, float dull, bool near) {
  if (t < 0 || t >= SX_N || vol < .004f || !up[t].load(std::memory_order_acquire) || bank[t].empty()) return;
  const Wave &w = bank[t][var >= 0 ? var % bank[t].size() : (turn[t] = (turn[t] + 1 + (nz() > .3f)) % (int)bank[t].size())];
  Voice *b = &vs[0];
  float best = 1e9f;
  for (auto &v : vs) {
    float left = v.d ? (v.n - v.pos) / v.step : -1;
    if (left < best) {
      best = left;
      b = &v;
    }
  }
  if (b->d) {
    popL += b->last * b->gl;
    popR += b->last * b->gr;
  }
  static const float loudEcho[] = {1.f, .8f, .55f, .30f, .25f};
  if (vol > .3f)
    punch = std::max(punch, sat(vol * (t == SX_BOOM || t == SX_BLAST     ? 1.3f
                                       : t == SX_CRASH                   ? .9f
                                       : isShotSound(t)                  ? .55f
                                       : t == SX_THUNDER || t == SX_BAIL ? .5f
                                                                         : 0)));  // the rest of the world steps back for a moment
  *b = Voice();
  b->d = w.data();
  b->n = (int)w.size() - 1;
  b->step = clampf(pitch, .2f, 3);
  b->wait = wait;
  b->gl = vol * (pan > 0 ? 1 - .75f * pan : 1);
  b->gr = vol * (pan < 0 ? 1 + .75f * pan : 1);
  b->a = 1 - .95f * sqrtf(sat(dull));
  b->near = near;
  b->echo = t == SX_BOOM || t == SX_BLAST                                        ? loudEcho[0]
            : isShotSound(t)                                                     ? loudEcho[1]
            : t == SX_CRASH || t == SX_BACKFIRE                                  ? loudEcho[2]
            : t == SX_SCREAM || t == SX_WHISTLE || t == SX_GLASS || t == SX_RICO ? loudEcho[3]
            : t >= SX_Z_SCREECH && t <= SX_Z_HERALD                              ? loudEcho[3]
                                                                                 : 0;
}

const Mixer::Ground6 &Mixer::under(int i) {
  static const Ground6 t[6] = {{165, .62f, 700, .80f, 2300, .40f, .55f, 0, 0, 1},
                               {120, .66f, 480, .46f, 1800, .13f, .12f, 1.52f, 1.35f, 1},
                               {140, .66f, 640, .60f, 2200, .26f, .30f, .285f, .62f, 1.35f},
                               {96, 1.35f, 290, .80f, 1300, .10f, .06f, 1.22f, .45f, .72f},
                               {240, .50f, 1250, .60f, 4100, .34f, .15f, 0, 0, 1},
                               {150, .60f, 820, .80f, 2500, .42f, .60f, .215f, .36f, 1.2f}};
  return t[i];
}

void Mixer::render(float *L, float *Rr, int n) {
  in = post.get();
  uint32_t tl = tail.load(std::memory_order_relaxed), hd = head.load(std::memory_order_acquire);
  for (; tl != hd; tl++) {
    const Ev &e = ring[tl % QN];
    spawn(e.sfx, e.vol, e.pan, e.pitch, e.wait, e.var, e.dull, e.near);
  }
  tail.store(tl, std::memory_order_release);
  for (int i = 0; i < n; i += CH) chunk(L + i, Rr + i, std::min<int>(CH, n - i));
  radio.clock.store(radio.clock.load(std::memory_order_relaxed) + n / (double)SR, std::memory_order_relaxed);
}

void Mixer::add(const float *x, int n, float g0, float g1, float pan, float rev, float *l, float *r) {
  const float a = pan > 0 ? 1 - .75f * pan : 1, b = pan < 0 ? 1 + .75f * pan : 1, d = (g1 - g0) / n;
  for (int i = 0; i < n; i++) {
    float s = x[i] * (g0 + d * (i + 1));
    l[i] += s * a;
    r[i] += s * b;
    send[i] += s * rev;
  }
}

void Mixer::chunk(float *L, float *Rr, int n) {
  const float dt = n / SR, inv = 1.f / n;
  auto ease = [&](float &v, float t, float rate) {
    float o = v;
    v += (t - v) * (1 - expf(-rate * dt));
    if (fabsf(v) < 1e-5f && t == 0) v = 0;
    return o;
  };
  memset(wl, 0, sizeof wl);
  memset(wr, 0, sizeof wr);
  memset(nl, 0, sizeof nl);
  memset(nr, 0, sizeof nr);
  memset(send, 0, sizeof send);
  memset(ech, 0, sizeof ech);
  for (int i = 0; i < 6; i++) {
    static const float q[] = {.031f, .083f, .21f, .57f, .047f, .13f};
    lfo[i] += q[i] * dt;
    lfo[i] -= floorf(lfo[i]);
  }
  punch = std::max(0.f, punch - dt * .75f);
  duck0 = duck;
  duck += (1 - .55f * punch - duck) * (1 - expf(-(1 - .55f * punch < duck ? 60 : 6) * dt));
  air(n, ease);
  for (int i = 0; i < n; i++) {
    const float u = duck0 + (duck - duck0) * (i + 1) * inv;
    wl[i] *= u;
    wr[i] *= u;
  }
  board(n, ease);
  places(n, ease);
  dark(n, ease);
  chance(dt);
  vehicles(n);
  tunes(n, ease);
  shots(n);

  // the car around the listener keeps the world out
  ease(am.inside, in.inside, 7);
  if (am.inside > .002f) {
    const float a = 1 - expf(-TAU * lerp(15000, 1500, sqrtf(am.inside)) / SR), k = 1 - .38f * am.inside;
    for (int i = 0; i < n; i++) {
      inL[0] += (wl[i] - inL[0]) * a;
      inL[1] += (inL[0] - inL[1]) * a;
      inR[0] += (wr[i] - inR[0]) * a;
      inR[1] += (inR[0] - inR[1]) * a;
      wl[i] = lerp(wl[i], inL[1], std::min(1.f, am.inside * 8)) * k;
      wr[i] = lerp(wr[i], inR[1], std::min(1.f, am.inside * 8)) * k;
    }
  }
  // echo off real facades: one tap each for the walls around, at the time sound takes there and back
  ease(am.street, in.street, 3);
  float te[6], ge[6];
  for (int k = 0; k < 6; k++) {
    float d = in.wall[k];
    te[k] = clampf(d * 2 / 340 * SR * (1.0f + .07f * k), 900, ECHO - 600);
    ge[k] = d < 85 ? .55f * smooth(85, 60, d) / (1 + d * .035f) : 0;
    if (fabsf(te[k] - eTap[k]) > 500) {
      eGain[k] = std::max(0.f, eGain[k] - 6 * dt);
      if (eGain[k] <= 0) eTap[k] = te[k];
    } else {
      eGain[k] += (ge[k] - eGain[k]) * (1 - expf(-3 * dt));
      eTap[k] += (te[k] - eTap[k]) * .02f;
    }
  }  // a wall that jumps away fades out first
  float eSum = 0;
  for (float q : eGain) eSum += q;
  const float fb_ = .32f / std::max(1.f, eSum * 1.45f), mv0 = g[7], mv1 = (ease(g[7], in.master, 12), g[7]);
  float wetL[CH], wetR[CH];
  for (int i = 0; i < n; i++) {
    float el = 0, er = 0;
    for (int k = 0; k < 6; k++) {
      float p = (float)(ew & (ECHO - 1)) - eTap[k] + ECHO;
      int a = (int)p;
      float f = p - a, y = echo[a & (ECHO - 1)] + (echo[(a + 1) & (ECHO - 1)] - echo[a & (ECHO - 1)]) * f;
      y *= eGain[k];
      (k & 1 ? er : el) += y;
      (k & 1 ? el : er) += y * .45f;
    }
    eLp += (ech[i] + (el + er) * fb_ - eLp) * .55f;
    echo[ew++ & (ECHO - 1)] = eLp + 1e-18f;
    wetL[i] = el;
    wetR[i] = er;
  }
  // street reverb: eight damped lines bouncing between the facades. Their lengths breathe a little, so that no note of a horn or a siren finds a line that
  // sings along with it
  static const float D[LINES] = {1187, 1559, 1949, 2381, 2833, 3319, 3907, 4447};
  const float t60 = .45f + .65f * am.street, wetG = .30f + .30f * am.street;
  float keep[LINES], step[LINES];
  hallT += dt * .21f;
  hallT -= floorf(hallT);
  for (int k = 0; k < LINES; k++) {
    keep[k] = powf(10, -3 * D[k] / SR / t60);
    step[k] = (D[k] + 14 * osc(hallT * (1 + (k & 3)) + k * .27f) - hallAt[k]) * inv;
    if (hallAt[k] == 0) {
      hallAt[k] = D[k];
      step[k] = 0;
    }
  }
  for (int i = 0; i < n; i++) {
    float y[LINES], sum = 0;
    const float x = (send[i] + (wetL[i] + wetR[i]) * .25f) * .354f;
    for (int k = 0; k < LINES; k++) {
      hallAt[k] += step[k];
      const float p = hallW + HALL - hallAt[k];
      const int a = (int)p;
      const float f = p - a, *h = hall[k];
      y[k] = h[a & (HALL - 1)] + (h[(a + 1) & (HALL - 1)] - h[a & (HALL - 1)]) * f;
      hallLp[k] += (y[k] - hallLp[k]) * .55f;
      sum += hallLp[k];
    }
    sum *= .25f;
    static const int8_t sg[LINES] = {1, -1, 1, 1, -1, 1, -1, -1};
    for (int k = 0; k < LINES; k++) hall[k][hallW] = (hallLp[k] - sum) * keep[k] + x * sg[k] + 1e-18f;
    hallW = (hallW + 1) & (HALL - 1);
    wetL[i] += (y[0] - y[2] + y[4] + y[6]) * wetG;
    wetR[i] += (y[1] + y[3] - y[5] + y[7]) * wetG;
  }
  for (int i = 0; i < n; i++) {
    wl[i] += wetL[i];
    wr[i] += wetR[i];
  }
  for (Svf &q : rumble) q.set(34, .75f);
  for (int i = 0; i < n; i++) {
    const float u = (i + 1) * inv;
    float l = rumble[0].hp(wl[i] + nl[i]), r = rumble[1].hp(wr[i] + nr[i]);  // nothing below 34 Hz: no speaker plays it, it only makes the limiter work
    // master: ride the peaks down, then a soft ceiling just under -1 dB
    float m = (mv0 + (mv1 - mv0) * u) * 1.25f;
    l *= m;
    r *= m;
    float pk = std::max(fabsf(l), fabsf(r)) * lim;
    if (pk > .72f)
      lim *= 1 - .06f * std::min(1.f, pk - .72f);
    else
      lim += (1 - lim) * .00006f;
    auto ceil = [](float x) {
      float a = fabsf(x);
      return a < .70f ? x : (x < 0 ? -1.f : 1.f) * (.70f + .19f * tanhf((a - .70f) / .19f));
    };
    L[i] = ceil(l * lim);
    Rr[i] = ceil(r * lim);
  }
}

// ---- zombie time: something very large, very low, and the blood in his ears ----
template <class E>
void Mixer::dark(int n, E &ease) {
  const float d0 = am.dread, f0 = am.faint;
  ease(am.dread, in.dread, 1.2f);
  ease(am.faint, in.faint, 2);
  if (am.dread < .003f && am.faint < .003f) return;
  const float inv = 1.f / n, slowly = .5f + .5f * osc(lfo[1]), other = .5f + .5f * osc(lfo[4] + .3f);
  // three tones that never quite agree; the nearer it is the further they slide apart
  const float hz[4] = {41.2f - 2.5f * am.dread * slowly, 41.2f + 1.3f + 2 * am.dread, 61.4f - 4 * am.dread * other, 123.1f + 5 * am.dread * slowly};
  groan.set(150 + 420 * am.dread * other, 2.2f);
  breath.set(320 + 700 * am.dread * slowly, 1.4f);
  const float beat = (1.05f + .75f * am.faint) / SR;
  for (int i = 0; i < n; i++) {
    const float u = (i + 1) * inv, d = d0 + (am.dread - d0) * u, f = f0 + (am.faint - f0) * u;
    float x = 0;
    for (int k = 0; k < 4; k++) {
      dron[k] += hz[k] / SR;
      if (dron[k] > 1) dron[k] -= 1;
      const float y = osc(dron[k]);
      x += k < 3 ? tanhf(y * (1.3f + 1.5f * d)) * .34f : y * .10f * d;
    }
    const float air = groan.bp(nz()) * .5f, b2 = breath.bp(nz()) * (.06f + .20f * d * other);
    x = (x + air * .35f * d) * d * d * .30f;
    wl[i] += x + b2 * d * .10f * (1 - other);
    wr[i] += x + b2 * d * .10f * other;
    if (f > .002f) {
      pulse += beat;
      if (pulse > 1) pulse -= 1;
      auto thump = [&](float at) {
        const float q = (pulse - at) / (beat * SR);
        return q < 0 || q > .4f ? 0.f : expf(-q * 17) * osc(q * 47 + .9f * (1 - expf(-q * 30))) * std::min(1.f, q * 200);
      };
      const float y = (thump(0) + .7f * thump(.24f)) * f * .62f;
      wl[i] += y;
      wr[i] += y;
    }
  }
}

// ---- the skateboard ---------------------------------------------------------
template <class E>
void Mixer::board(int n, E &ease) {
  const float dt = n / SR, inv = 1.f / n, gate = in.roll > .05f ? 1.f : 0.f;
  if (gate > 0) ease(sSpeed, in.roll, 26);
  float v = sSpeed;
  const int id = in.under;
  Ground6 G{};
  for (int i = 0; i < 6; i++) {
    ease(surf[i], i == id ? 1 : 0, 34);
    const Ground6 &q = under(i);
    float w = surf[i];
    G.f0 += q.f0 * w;
    G.a0 += q.a0 * w;
    G.f1 += q.f1 * w;
    G.a1 += q.a1 * w;
    G.f2 += q.f2 * w;
    G.a2 += q.a2 * w;
    G.grit += q.grit * w;
  }
  const Ground6 &now = under(id);
  float o[4], tg[4] = {gate * powf(sat(v / 9), .85f), in.grind * in.grindMetal, in.grind * (1 - in.grindMetal), in.air};
  static const float rt[4] = {30, 45, 45, 14};
  for (int i = 0; i < 4; i++) o[i] = ease(g[i], tg[i], rt[i]);
  if (g[0] + g[1] + g[2] + g[3] <= 0) return;
  if (g[0] > 0) {
    float k = .78f + .035f * v;
    fr[0].set(G.f0 * (.9f + .02f * v), 1.5f);
    fr[1].set(G.f1 * k, .85f);
    fr[2].set(G.f2 * k, .75f);
    fr[3].set(1850 * k, 2.6f);
    fr[4].set(3300 * k, 2.2f);
    fr[5].set(5600, 3);
  }
  if (g[1] > 0) {
    static const float f[] = {587, 1162, 1931, 2874, 4210, 6350}, q[] = {9, 17, 21, 19, 13, 9};
    for (int i = 0; i < 6; i++) {
      drift[i] = clampf(drift[i] * .992f + nz() * .10f, -1, 1);
      chat[i] = damp(chat[i], .35f + .65f * uni(), 40, dt);
      fg[i].set(f[i] * (1 + .035f * drift[i]) * (.93f + .09f * in.grind), q[i]);
    }
  }
  if (g[2] > 0) {
    fg[6].set(480 + 260 * in.grind, .9f);
    fg[7].set(1350 + 300 * in.grind, 1.1f);
    fg[8].set(3100, .8f);
  }
  fair.set(300 + 620 * g[3], .8f);
  // seams under the front and back trucks: ka-clack, at the spacing drawn on the ground
  if (g[0] > .01f)
    for (int k = 0; k < 2; k++) {
      dist[k] = now.seam > 0 ? dist[k] + v * dt : 0;
      if (now.seam > 0 && dist[k] > next[k]) {
        dist[k] = std::min(dist[k] - next[k], .1f);
        float jt = id == 2 || id == 5 ? .5f : .04f;
        next[k] = now.seam * (1 + jt * nz());
        if (k == 0 && id != 2 && id != 5) dist[1] = next[1] - .43f;
        float am_ = now.hit * (.16f + .84f * sat(v / 8)) * (k ? .8f : 1) * (.8f + .2f * nz());
        spawn(SX_JOINT, am_ * .46f, 0, now.tone * (.94f + .10f * uni()) * in.slow, (int)(uni() * n), -1, 0, true);
      }
    }
  const float rot = v / .173f / SR;
  for (int i = 0; i < n; i++) {
    float u = (i + 1) * inv, w = nz(), w2 = nz(), mono = 0;
    auto G2 = [&](int k) { return o[k] + (g[k] - o[k]) * u; };
    pink += (w - pink) * .22f;
    if (g[0] > 0) {
      float a = G2(0);
      wheel += rot;
      if (wheel > 1) wheel -= 1;
      if (uni() < .0045f + .0030f * v) grit[0] = nz();
      if (nz() > .985f) grit[1] = nz() * .6f;
      float gx = grit[0] + grit[1];
      grit[0] *= .55f;
      grit[1] *= .5f;
      float am_ = 1 + .16f * osc(wheel) + .07f * osc(wheel * 3 + .3f);
      float x = (fr[0].bp(w) * G.a0 * 1.9f + fr[1].bp(w2) * G.a1 + fr[2].bp(w) * G.a2 * .8f + (fr[3].bp(gx) * 1.5f + fr[4].bp(gx)) * G.grit * 1.7f) * am_;
      float hs = fr[5].bp(w2) * .035f * a;
      mono += (x * .46f + hs) * a;
    }
    if (g[1] > 0) {
      slip = .985f * slip + .015f * w2;
      float x = (w * .55f + (nz() > .97f ? nz() * 2.2f : 0)) * (1 + 5 * slip), y = 0;
      static const float a[] = {.62f, .85f, .95f, .80f, .60f, .45f};
      for (int k = 0; k < 6; k++) y += fg[k].bp(x) * a[k] * chat[k];
      mono += (y * 1.15f + (w - pink) * .05f) * G2(1) * 1.0f;
    }
    if (g[2] > 0) {
      slip = .985f * slip + .015f * w2;
      if (nz() > .93f) grit[1] = nz() * 1.4f;
      grit[1] *= .72f;
      float x = (w * .6f + grit[1] * 1.3f) * (1 + 6 * slip);
      mono += (fg[6].bp(x) * 1.25f + fg[7].bp(x) * .75f + fg[8].bp(x) * .22f) * G2(2) * .30f;
    }
    if (g[3] > 0) mono += fair.bp(w2) * G2(3) * .05f;
    send[i] += mono * .22f;
    nl[i] += mono;
    nr[i] += mono;
  }
}
