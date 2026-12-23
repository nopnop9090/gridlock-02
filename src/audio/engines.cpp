// GRIDLOCK '02 - engines
#include "audio/engines.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/math.h"
#include "core/random.h"
#include "vehicles/specs.h"
#include "audio/synth.h"

// ---- engines ----------------------------------------------------------------
const MotorSpec MOTOR[VK_N] = {
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0,     .13f,
     720,   5400,
     7.4f,  .46f,
     170,   640,
     620,   1700,
     118,   .8f,
     260,   .34f,
     .05f,  1900,
     .010f, 9.2f,
     .010f, 1.1f,
     1.00f},  // cab: a tired six
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0,     .06f,
     700,   5600,
     6.6f,  .40f,
     170,   700,
     640,   1900,
     132,   .6f,
     290,   .30f,
     .02f,  2100,
     .008f, 9.2f,
     .005f, 1.0f,
     .85f},
    {4, {0, .25f, .5f, .75f}, 0, .15f, 820, 6400, 5.2f, .50f, 230, 1100, 900, 2700, 176, .7f, 380, .50f, .05f, 2600, .014f, 11.3f, .008f, 1.5f, .92f},
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0x2A,  .12f,
     900,   8000,
     4.1f,  .56f,
     300,   2300,
     1300,  5600,
     205,   .6f,
     520,   .95f,
     .02f,  3000,
     .022f, 13.7f,
     .006f, 2.4f,
     .95f},  // sport: a flat six with a howl
    {8,     {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f},
     0x96,  .24f,
     760,   6200,
     9.6f,  .62f,
     210,   1050,
     760,   2900,
     82,    1.2f,
     210,   .55f,
     .03f,  1700,
     .008f, 8.1f,
     .030f, 2.0f,
     1.18f},  // muscle: left and right pipes fire out of step
    {8,     {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f},
     0x96,  .13f,
     650,   5400,
     8.2f,  .46f,
     160,   720,
     560,   1700,
     88,    1.0f,
     190,   .42f,
     .03f,  1700,
     .010f, 8.6f,
     .008f, 1.3f,
     .95f},
    {8,     {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f},
     0x96,  .06f,
     620,   5600,
     8.0f,  .36f,
     140,   560,
     480,   1300,
     96,    .8f,
     210,   .25f,
     .01f,  1700,
     .006f, 8.6f,
     .004f, 1.0f,
     .72f},
    {8,     {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f},
     0x96,  .15f,
     700,   6000,
     7.4f,  .52f,
     180,   960,
     680,   2300,
     104,   1.0f,
     240,   .50f,
     .03f,  1900,
     .012f, 9.2f,
     .010f, 1.6f,
     1.02f},
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0,     .18f,
     720,   4800,
     7.8f,  .44f,
     180,   640,
     640,   1700,
     108,   .9f,
     240,   .36f,
     .22f,  1700,
     .016f, 9.9f,
     .012f, 1.2f,
     1.00f},
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0,     .20f,
     620,   3400,
     11.5f, .50f,
     130,   520,
     420,   1300,
     66,    1.3f,
     150,   .38f,
     .85f,  1350,
     .024f, 14.1f,
     .010f, 1.5f,
     1.15f},
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0,     .14f,
     580,   2700,
     13.5f, .48f,
     115,   430,
     360,   1050,
     58,    1.5f,
     130,   .34f,
     .60f,  1150,
     .030f, 17.3f,
     .008f, 1.4f,
     1.40f},
    {4,   {0, .25f, .5f, .75f}, 0, .17f, 1250, 11500, 3.1f, .60f, 420, 3400, 1500, 7800, 250, .4f, 640, 1.0f, .03f, 3600, .030f, 7.9f, .010f, 2.8f,
     .92f},  // sport bike
    {2,  {0, .4375f}, 0,   .20f, 820,  5600, 8.8f,  .66f,  240,   1250, 900,  3100,
     74, 1.2f,        180, .40f, .16f, 2300, .006f, 11.2f, .045f, 2.6f, 1.45f},  // chopper: potato, potato
    {2, {0, .5f}, 0, .05f, 1300, 8200, 2.7f, .70f, 520, 2300, 1700, 4600, 310, .5f, 540, .50f, .30f, 3100, .040f, 5.3f, .020f, 2.6f, 1.00f},
    {0, {}, 0, 0, 0, 1, 1, 0, 100, 100, 100, 100, 100, 0, 100, 0, 0, 100, 0, 1, 0, 1, 0}};

void Motor::reset(uint32_t seed) {
  *this = Motor();
  nz = Hiss(seed * 2654435761u | 1);
  Rng r(seed);
  for (float &t : tilt) t = r.r(-1, 1);
  ph = r.f();
}

// Adds n samples to o. r0..r1: revs per minute across the block, load: 0..1, g0..g1: loudness.
void Motor::run(const MotorSpec &m, float *o, int n, float r0, float r1, float load, float g0, float g1, float dop) {
  if (!m.cyl) return;
  const float SR = 44100, inv = 1.f / n;
  const float rev = clampf((r1 - m.idle) / (m.red - m.idle), 0, 1.15f), calm = sat(1 - rev * 4);
  walk = walk * .996f + nz() * .05f;
  wob += n / SR * (r1 / 120) * .5f;
  float shake = 1 + (walk * .5f + .35f * osc(wob)) * m.lope * (.25f + .75f * calm);
  const float a = 1 - expf(-TAU * lerp(m.shut, m.open, load) * (.75f + .5f * rev) / SR),
              sil = 1 - expf(-TAU * lerp(m.silOff, m.silOn, load * (.55f + .45f * rev)) / SR), kd = 1 - .0009f * (m.knockF / 1000),
              push = (.30f + .70f * load) * 34;
  const int len_ = std::min(CAP - 2, std::max(8, (int)(m.pipe * .001f * SR))), len2 = std::min(CAP - 2, (int)(len_ * 1.13f));
  box.set(m.body, 1.6f);
  air.set(m.intake * (1 + .5f * rev), 1.5f);
  tap.set(m.knockF, 1.1f);
  shell.set(m.knockF * 2.3f, 1.4f);
  const float inG = m.intakeG * load * load * (.3f + .7f * rev) * 1.4f, bg = m.bodyG * .55f, wh = m.whine * (.25f + .75f * load) * sat(rev * 2.5f),
              rs = m.rasp, irs = 1 / (.4f + .6f * rs), two = m.bank ? 1.f : 0.f, breath = (.05f + .13f * load) * (.4f + rev),
              kg = m.knock * (.65f + .35f * calm + .3f * load);
  for (int i = 0; i < n; i++) {
    float u = (i + 1) * inv, d = (r0 + (r1 - r0) * u) * shake * dop / 120 / SR;
    float x[2] = {carry[0], carry[1]};
    carry[0] = carry[1] = 0;
    ph += d;
    while (k < m.cyl ? ph >= m.at[k] : ph >= 1) {
      if (k >= m.cyl) {
        ph -= 1;
        k = 0;
        continue;
      }
      float late = d > 0 ? sat((ph - m.at[k]) / d) : 0, amp = push * (1 + m.uneven * tilt[k] + (.05f + .10f * calm) * nz());
      int b = m.bank >> k & 1;
      x[b] += amp * late;
      carry[b] += amp * (1 - late);
      env += amp * .03f;
      kn = std::min(4.f, kn + (.55f + .6f * fabsf(nz())));
      k++;
    }
    float y = 0, raw = 0;
    for (int b = 0; b <= (int)two; b++) {
      p1[b] += (x[b] - p1[b]) * a;
      p2[b] += (p1[b] - p2[b]) * a;
      float back = line[b][(w - (b ? len2 : len_)) & (CAP - 1)];
      ret[b] += (back - ret[b]) * .30f;
      float q = p2[b] - m.back * ret[b];
      line[b][w] = q;
      y += q;
      raw += p2[b];
    }
    w = (w + 1) & (CAP - 1);
    float noise = nz();
    env *= .9955f;
    y += noise * env * breath;
    dc += (y - dc) * .0045f;
    y -= dc;
    y = tanhf(y * rs) * irs;
    s1 += (y - s1) * sil;
    s2 += (s1 - s2) * sil;
    float z = s2 + box.bp(y) * bg + air.bp(raw - dc) * inG;
    if (kg > 0) {
      kn *= kd;
      float q = noise * kn;
      z += (tap.bp(q) + .5f * shell.bp(q)) * kg * .16f;
    }
    if (wh > 0) z += (osc(ph * m.teeth * 2) + .4f * osc(ph * m.teeth * 3.02f)) * wh;
    o[i] += z * (g0 + (g1 - g0) * u) * m.gain;
  }
}
