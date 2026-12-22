// GRIDLOCK '02 - the mixer: voices and the board
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

#include "platform/audio.h"
#include "core/math.h"
#include "audio/synth.h"
#include "audio/tape.h"
#include "audio/horns.h"
#include "audio/sirens.h"
#include "audio/band.h"
#include "audio/radio.h"

// ---- everything the ear needs to know ---------------------------------------
// Filled once a picture from the Snap on screen (45g_ears) and handed to the audio thread whole.
struct Scene {
  // on the board: speed over the ground, which ground, grinding, flying
  float roll = 0, grind = 0, grindMetal = 1, air = 0;
  int under = 0;
  // things that stand somewhere: loudness and side
  float hydrant = 0, hydrantPan = 0, fountain = 0, fountainPan = 0, steam = 0, steamPan = 0, boom = 0, boomPan = 0, works = 0, worksPan = 0, subway = 0,
        crowdPan = 0;
  struct Chat {
    uint32_t key = 0;
    bool high = false;
    float gain = 0, pan = 0;
  } chat[2];
  // the air: traffic hum, murmur, park, river, weather
  float hum = 1, crowd = 0, birds = 0, pigeons = 0, gulls = 0, leaves = 0, water = 0, crickets = 0, wind = 0, fall = 0, rain = 0, roof = 0, wet = 0, day = 1,
        core = 1;
  RideIn ride[7];
  SirenIn siren[3];
  float rotor = 0, rotorPan = 0, rotorDop = 1, rotorNear = 0, fire = 0,
        firePan = 0;  // the police helicopter: loudness, side, doppler, 1 when it hangs right overhead; the nearest burning car
  float wall[6] = {60, 60, 60, 60, 60, 60}, street = .8f;  // metres to the facades around the listener; how much of the sky line is closed
  float inside = 0, radio = 0, radioPan = 0, radioDull = 0,
        theme = 0;  // inside: 1 in a shut car. radio: how loud the car's set is from here. theme: the tape as music of the title, from no place at all
  float dread = 0, faint = 0;                 // zombie time: how near it is; how close the hero is to the end
  float slow = 1, tape = 1, master = .85f;  // pitch of the world in slow motion, speed of the music
};

struct Post {
  Scene s[3];
  std::atomic<int> mid{1};
  int back = 0, front = 2;
  Scene &put() { return s[back]; }
  void send() { back = mid.exchange(back | 4, std::memory_order_acq_rel) & 3; }
  const Scene &get() {
    if (mid.load(std::memory_order_relaxed) & 4) front = mid.exchange(front, std::memory_order_acq_rel) & 3;
    return s[front];
  }
};  // three copies: the writer and the reader each own one, the freshest waits in the middle

struct Mixer {
  static constexpr float SR = 44100;
  enum { CH = 32, VN = 56, QN = 256, RIDES = 7, ECHO = 65536, LINES = 8, HALL = 8192 };
  struct Ev {
    int sfx, var;
    float vol, pan, pitch, dull;
    int wait;
    bool near;
  };
  struct Voice {
    const float *d = nullptr;
    int n = 0, wait = 0;
    float pos = 0, step = 1, gl = 0, gr = 0, last = 0, a = 1, lp = 0, echo = 0;
    bool near = false;
  };  // near: at the listener's own place, never muffled by the car around him
  Ev ring[QN];
  std::atomic<uint32_t> head{0}, tail{0};
  Post post;
  Radio radio;
  std::atomic<bool> music{true};
  std::atomic<int> station{0};
  AudioOut *unit = nullptr;
  std::vector<Wave> bank[SX_N];
  std::atomic<bool> up[SX_N] = {}, songUp{false}, talkUp{false};
  Wave song, babble[4];
  // state owned by the audio thread
  Scene in;
  Voice vs[VN];
  Hiss nz{12345};
  int turn[SX_N] = {};
  float g[12] = {}, surf[6] = {1}, sSpeed = 0, sPan = 0, sTape = 1, sCut = .3f, dist[2] = {}, next[2] = {.4f, .4f}, wheel = 0, grit[2] = {}, slip = 0, popL = 0,
        popR = 0, punch = 0, duck = 1, duck0 = 1, lfo[6] = {}, hornT = 6, lim = 1, brown = 0, pink = 0;
  double pos = 0;
  Svf fr[6], fg[9], fw[6], fc[6], fm[3], fair;
  float drift[6] = {}, chat[6] = {}, hall[LINES][HALL] = {}, hallLp[LINES] = {}, hallAt[LINES] = {}, hallT = 0;
  int hallW = 0;
  Svf rumble[2], groan, breath;
  float dron[4] = {}, pulse = 0;
  Ride ride[RIDES];
  Siren siren[3];
  struct Amb {
    float dread = 0, faint = 0;
    float hum = 0, crowd = 0, crowdPan = 0, leaves = 0, water = 0, crickets = 0, wind = 0, fall = 0, rain = 0, roof = 0, steam = 0, steamPan = 0, inside = 0,
          street = .5f, sub = 0, heli = 0, hydPan = 0, founPan = 0, radio = 0, radioPan = 0, radioDull = 0;
  } am;
  float talk[2] = {}, talkPan[2] = {};
  uint32_t talkKey[2] = {};
  double talkPos[2] = {}, babPos = 0;
  Svf fa[16], fb[8], fh[3], ff[3];
  float gust = 0, gustT = 0, bug[3] = {}, bugT[3] = {}, bugG[3] = {}, roll2 = 0, subT = 20, subE = 0, rail = 0, heliT = 70, heliE = 0, heliP = 0, blade = 0,
        tailR = 0, turb = 0, rotG = 0, rotP = 0, rotD = 1, rotN = 0, fireG = 0, fireP = 0, spark = 0, themeG = 0, birdT[3] = {2, 3, 4}, workT = 3, barkT = 25,
        ferryT = 30, thunT = 20, farT = 12, farE = 0, farP = 0, inL[2] = {}, inR[2] = {}, tuneE = 0, tuneP = 0, rl1[2] = {}, rr1[2] = {}, mGain = 0,
        was[2] = {}, gone[2] = {};
  int heard = 0, workKind = 0;
  std::vector<float> echo = std::vector<float>(ECHO, 0.f);
  uint32_t ew = 0;
  float eTap[6] = {9000, 9000, 9000, 9000, 9000, 9000}, eGain[6] = {}, eLp = 0;

  float uni() { return .5f + .5f * nz(); }
  void spawn(int t, float vol, float pan, float pitch, int wait = 0, int var = -1, float dull = 0, bool near = false);
  // Sound of urethane on each surface: three noise bands (Hz, gain), loose grit, and the seams that go by underneath.
  struct Ground6 {
    float f0, a0, f1, a1, f2, a2, grit, seam, hit, tone;
  };
  static const Ground6 &under(int i);

  void render(float *L, float *Rr, int n);
  // Controls move once per chunk; every gain is ramped across it so nothing steps.
  float wl[CH], wr[CH], nl[CH], nr[CH], send[CH],
      ech[CH];  // the world outside, the listener's own place, what goes to the reverb and to the echo between the houses
  void add(const float *x, int n, float g0, float g1, float pan, float rev, float *l, float *r);
  void chunk(float *L, float *Rr, int n);

  // ---- the skateboard ----
  template <class E>
  void board(int n, E &ease);

  // ---- water, steam and people that stand somewhere ----
  template <class E>
  void dark(int n, E &ease);
  template <class E>
  void places(int n, E &ease) {
    const float dt = n / SR, inv = 1.f / n;
    float h0 = ease(g[4], in.hydrant, 8), f0 = ease(g[5], in.fountain, 8), s0 = ease(am.steam, in.steam, 6);
    ease(am.hydPan, in.hydrantPan, 8);
    ease(am.founPan, in.fountainPan, 8);
    ease(am.steamPan, in.steamPan, 8);
    if (uni() < (g[4] * 85 + g[5] * 120) * dt) {
      bool h = uni() * (g[4] + g[5]) < g[4];
      spawn(SX_DROP, (h ? .10f * g[4] : .17f * g[5]) * uni(), clampf(nz() * .5f + (h ? am.hydPan : am.founPan), -1, 1), .6f + 1.1f * uni());
    }
    if (g[4] + g[5] > .004f) {
      fw[0].set(1250, .5f);
      fw[1].set(1500, .5f);
      fw[2].set(3900, .6f);
      fw[3].set(4300, .6f);
      fw[4].set(230, .8f);
      fw[5].set(720, .7f);
      const float k5 = .8f + .2f * osc(lfo[0]), hl = 1 - .6f * std::max(0.f, am.hydPan), hr = 1 + .6f * std::min(0.f, am.hydPan),
                  fl = 1 - .6f * std::max(0.f, am.founPan), fr_ = 1 + .6f * std::min(0.f, am.founPan);
      for (int i = 0; i < n; i++) {
        float u = (i + 1) * inv, w = nz(), w2 = nz(), h = h0 + (g[4] - h0) * u, f = (f0 + (g[5] - f0) * u) * k5, a = fw[0].bp(w), b = fw[1].bp(w2),
              c = fw[2].bp(w2), d = fw[3].bp(w), lo = fw[4].bp(w), md = fw[5].bp(w2);
        wl[i] += (a * .34f + c * .26f + lo * .32f) * h * .55f * hl + (md * .20f + a * .16f + c * .05f) * f * .5f * fl;
        wr[i] += (b * .34f + d * .26f + lo * .32f) * h * .55f * hr + (md * .20f + b * .16f + d * .05f) * f * .5f * fr_;
      }
    }
    if (am.steam > .002f) {
      fa[0].set(3300, .6f);
      fa[1].set(6900, .7f);
      float x[CH];
      for (int i = 0; i < n; i++) {
        float w = nz();
        x[i] = fa[0].bp(w) + .6f * fa[1].bp(w);
      }
      add(x, n, s0 * .10f, am.steam * .10f, am.steamPan, .1f, wl, wr);
    }
    // a burning car: flames fluttering, and seams and tyres that pop
    const float fg0 = ease(fireG, in.fire, 5);
    ease(fireP, in.firePan, 8);
    if (fireG > .002f) {
      ff[0].set(210, .8f);
      ff[1].set(2300 + 1400 * uni(), 1.2f);
      ff[2].set(780, .7f);
      float x[CH];
      for (int i = 0; i < n; i++) {
        const float w = nz();
        if (uni() < .0011f) spark = .5f + 1.5f * uni() * uni();
        spark *= .984f;
        pink += (w - pink) * .22f;
        x[i] = ff[0].bp(pink) * (1.0f + .7f * osc(lfo[3] * 7 + osc(lfo[2] * 5) * .4f)) + ff[2].bp(w) * .10f + ff[1].bp(w * spark) * 1.1f;
      }
      add(x, n, fg0 * .42f, fireG * .42f, fireP, .15f, wl, wr);
    }
    // two people talking nearby: the same babble, each from another place in it
    for (int k = 0; k < 2; k++) {
      const auto &c = in.chat[k];
      bool same = c.key == talkKey[k];
      float a = ease(talk[k], same ? c.gain : 0, same ? 8 : 25);
      if (!same && talk[k] < .002f) {
        talkKey[k] = c.key;
        talkPan[k] = c.pan;
        talkPos[k] = (c.key * 7919 % 44100) * 4.0;
      }
      ease(talkPan[k], c.pan, 8);
      const Wave &b = babble[2 + (c.high ? 1 : 0)];
      if (talk[k] > .001f && talkUp.load(std::memory_order_acquire) && b.size() > 9) {
        float x[CH];
        for (int i = 0; i < n; i++) {
          int p = (int)talkPos[k];
          float f = (float)(talkPos[k] - p);
          x[i] = b[p % b.size()] + (b[(p + 1) % b.size()] - b[p % b.size()]) * f;
          talkPos[k] += in.slow;
          if (talkPos[k] >= b.size()) talkPos[k] -= b.size();
        }
        add(x, n, a, talk[k], talkPan[k], .15f, wl, wr);
      }
    }
  }

  // ---- the city, the weather, the park, the river ----
  template <class E>
  void air(int n, E &ease) {
    const float inv = 1.f / n, dt = n / SR;
    Amb &a = am;
    const float hum0 = ease(a.hum, in.hum, .8f), cr0 = ease(a.crowd, in.crowd, 2.5f), lv0 = ease(a.leaves, in.leaves, 1.2f),
                wa0 = ease(a.water, in.water, 1.2f), ck0 = ease(a.crickets, in.crickets, .8f), wi0 = ease(a.wind, in.wind, 2), fa0 = ease(a.fall, in.fall, 7),
                ra0 = ease(a.rain, in.rain, 1), ro0 = ease(a.roof, in.roof, 5);
    ease(a.crowdPan, in.crowdPan, 3);
    gustT -= dt;
    if (gustT < 0) {
      gustT = 1.5f + 5 * uni();
      gust = uni();
    }
    roll2 += (gust - roll2) * (1 - expf(-.9f * dt));
    const float wash = (.45f + .55f * in.day) * (.7f + .3f * osc(lfo[1]) * osc(lfo[2] * .5f)), swl = .5f + .5f * osc(lfo[4]),
                swr = .5f + .5f * osc(lfo[5] + .3f), gs = .35f + .9f * roll2;
    fc[0].set(105, .7f);
    fc[1].set(430, .6f);
    fc[2].set(900, .8f);
    fc[3].set(170, .7f);
    fc[4].set(720, .6f);
    fc[5].set(300 + 240 * swl, .9f);
    const float bed = (.085f + .020f * in.rain) * (.55f + .45f * in.core);
    const float whole = am.sub;
    ease(am.sub, subE * in.subway, 3);
    fa[2].set(72, 1.4f);
    fa[3].set(190, .8f);
    const bool sub = whole + am.sub > .002f, rn = a.rain > .002f, rf = a.roof > .002f, lf = a.leaves > .002f, wt = a.water > .002f,
               wd = a.wind + a.fall > .002f, ck = a.crickets > .002f;
    if (rn) {
      fa[4].set(1300, .5f);
      fa[5].set(6200, .5f);
      fa[6].set(6900, .5f);
    }
    if (rf) {
      fa[7].set(310, .9f);
      fa[8].set(980, 1.2f);
    }
    if (lf) {
      fa[9].set(3900 + 900 * roll2, .7f);
      fa[10].set(5200, .7f);
    }
    if (wt) {
      fa[11].set(240 + 160 * roll2, .8f);
      fa[12].set(900, .6f);
    }
    if (wd) {
      fa[13].set(230 + 260 * roll2 + 700 * a.fall, .9f);
      fa[14].set(420 + 200 * roll2 + 1500 * a.fall, .8f);
    }
    if (ck) {
      for (int k = 0; k < 3; k++) {
        static const float rate[] = {1.7f, 2.35f, 1.12f};
        bugT[k] += dt * rate[k] * (1 + .10f * osc(lfo[k]));
        bugT[k] -= floorf(bugT[k]);
        bugG[k] += ((osc(lfo[4 - k] * (1.3f + k) + k * .4f) > -.35f ? 1.f : 0.f) - bugG[k]) * (1 - expf(-3 * dt));
      }
    }
    const float lap = powf(.5f + .5f * osc(lfo[2]), 2) * .7f + powf(.5f + .5f * osc(lfo[3] * .6f + .2f), 3) * .6f;
    if (wt && uni() < a.water * 5 * lap * dt) spawn(SX_DROP, .12f * a.water * uni(), nz() * .8f, .28f + .3f * uni());
    for (int i = 0; i < n; i++) {
      float u = (i + 1) * inv, w = nz(), w2 = nz(), l = 0, r = 0;
      auto R2 = [&](float p, float q) { return p + (q - p) * u; };
      pink += (w - pink) * .22f;
      brown = brown * .991f + w * .05f;
      // the hum: a low rumble, a wash of far traffic, cars going by on the avenues
      float h = R2(hum0, a.hum), lo = fc[0].lp(brown) * bed * h, f1 = fc[1].bp(pink) * .020f * wash * h, f2 = fc[2].bp(w2) * .0035f * wash * h,
            cx = fc[5].bp(pink) * (.012f + .020f * in.day) * h;
      l += lo + f1 + f2 + cx * swl;
      r += lo + f1 - f2 + cx * swr;
      if (sub) {
        float s = (fa[2].bp(brown) * .40f + fa[3].bp(brown) * .16f) * R2(whole, am.sub);
        l += s;
        r += s;
      }
      if (rn) {
        float q = R2(ra0, a.rain), m = fa[4].bp(pink) * .16f;
        l += (m + fa[5].bp(w) * .085f) * q;
        r += (m + fa[6].bp(w2) * .085f) * q;
      }
      if (rf) {
        if (uni() < .010f * a.roof) roofHit = nz() * 2;
        roofHit *= .86f;
        float x = (fa[7].bp(roofHit + w * .12f) * .62f + fa[8].bp(roofHit + w * .06f) * .25f) * R2(ro0, a.roof);
        nl[i] += x;
        nr[i] += x * .92f;
      }
      if (lf) {
        float q = R2(lv0, a.leaves) * gs * .036f;
        l += fa[9].bp(w) * q;
        r += fa[10].bp(w2) * q;
      }
      if (wt) {
        float q = R2(wa0, a.water) * (.4f + lap);
        float x = fa[11].bp(brown * 2 + w * .2f) * .075f * q, y = fa[12].bp(w2) * .034f * q;
        l += x + y;
        r += x - y;
      }
      if (wd) {
        float q = (R2(wi0, a.wind) * gs * .16f + R2(fa0, a.fall) * .36f);
        l += fa[13].bp(w) * q;
        r += fa[14].bp(w2) * q * .9f;
      }
      if (ck) {
        static const float hz[] = {4350, 3870, 4790}, side[] = {-.5f, .6f, .1f};
        const float q = R2(ck0, a.crickets) * .030f;
        for (int k = 0; k < 3; k++) {
          bug[k] += hz[k] / SR;
          bug[k] -= floorf(bug[k]);
          const float c = bugT[k] * 9, e = bugT[k] < .34f ? sinf(PI * (c - floorf(c))) : 0, s = osc(bug[k]) * e * e * bugG[k] * q * (k == 2 ? .6f : 1);
          l += s * (1 - side[k]);
          r += s * (1 + side[k]);
        }
      }  // three of them, each with a pulse and rests of his own
      wl[i] += l;
      wr[i] += r;
    }
    // the crowd's murmur, wide
    if (a.crowd > .002f && talkUp.load(std::memory_order_acquire) && babble[0].size() > 9) {
      const Wave &p = babble[0], &q = babble[1];
      const size_t N = std::min(p.size(), q.size());
      const float pl = 1 - .5f * std::max(0.f, a.crowdPan), pr = 1 + .5f * std::min(0.f, a.crowdPan);
      for (int i = 0; i < n; i++) {
        size_t k = (size_t)babPos;
        float f = (float)(babPos - k), v = (cr0 + (a.crowd - cr0) * (i + 1) * inv), x = p[k] + (p[(k + 1) % N] - p[k]) * f,
              y = q[k] + (q[(k + 1) % N] - q[k]) * f;
        wl[i] += x * v * pl;
        wr[i] += y * v * pr;
        send[i] += (x + y) * v * .10f;
        babPos += in.slow;
        if (babPos >= N) babPos -= N;
      }
    }
    // a helicopter crosses now and then; the one of the police stays
    if (heliE > 0) heliE -= dt;
    const float hu = heliE / 22, by = heliE > 0 ? powf(sinf(PI * sat(hu)), 2) * .055f * in.core : 0, rg0 = rotG;
    const bool law = in.rotor > by;
    rotG += ((law ? in.rotor : by) - rotG) * (1 - expf(-5 * dt));
    if (rotG > .0008f) {
      ease(rotP, law ? in.rotorPan : clampf((hu - .5f) * 1.6f * heliP, -.9f, .9f), 5);
      ease(rotD, law ? in.rotorDop : in.slow, 5);
      ease(rotN, law ? in.rotorNear : .1f, 3);
      float x[CH];
      copter(x, n);
      add(x, n, rg0, rotG, rotP, .16f, wl, wr);
    }
    // and a siren somewhere across town
    if (farE > 0) {
      farE -= dt;
      float u = farE / 17, s = powf(sinf(PI * sat(u)), 2) * .012f * in.core;
      float x[CH];
      for (int i = 0; i < n; i++) {
        farP += (780 + 330 * osc(farE * .17f)) * in.slow / SR;
        farP -= floorf(farP);
        x[i] = osc(farP) + .25f * osc(farP * 2);
      }
      add(x, n, s, s, -.35f, 2.2f, wl, wr);
    }
  }
  float roofHit = 0;
  void copter(float *x, int n);

  // ---- things that happen by chance: distant horns, birds, trains, trouble ----
  void chance(float dt);

  // ---- traffic, sirens ----
  void vehicles(int n);

  // ---- boom box and car radio ----
  template <class E>
  void tunes(int n, E &ease) {
    const float inv = 1.f / n;
    ease(sPan, in.boomPan, 9);
    ease(sTape, in.tape, 7);
    ease(sCut, lerp(.16f, .72f, sat(in.boom)), 6);
    const int SN = songUp.load(std::memory_order_acquire) ? (int)song.size() : 0, st = station.load(std::memory_order_relaxed);
    const float dk = 1.9f * (1 - .7f * (1 - duck));
    const float b0 = ease(g[6], music ? in.boom : 0.f, 5);
    const float th0 = ease(themeG, in.theme, 1.6f);
    const bool box = (g[6] > 0 || themeG > .001f) && SN > 4;
    // turning the dial: a burst of static and a whistle that slides away
    if (st != heard) {
      heard = st;
      if (in.radio > .02f) tuneE = 1;
      mGain = 0;
      gone[0] += was[0];
      gone[1] += was[1];
    }
    const float r0 = ease(am.radio, st == ST_OFF ? 0 : in.radio, 7), t0 = tuneE;
    tuneE = std::max(0.f, tuneE - n / SR / .6f);
    ease(am.radioPan, in.radioPan, 8);
    ease(am.radioDull, in.radioDull, 6);
    const bool set = am.radio > .001f || r0 > .001f;
    float bl[CH], br[CH];
    if (box || (set && st == ST_TAPE)) {
      fm[0].set((themeG > .01f || (st == ST_TAPE && set) ? .72f : sCut) * 14000 + 700, .6f);
      fm[1].set(95, .7f);
      fm[2].set(2600, .8f);
      for (int i = 0; i < n; i++) {
        int p = (int)pos;
        float f = (float)(pos - p), a = song[p], b = song[(p + 1) % SN];
        pos += Tape::SR / SR * sTape;
        if (pos >= SN) pos -= SN;
        float m = fm[1].hp(fm[0].lp(a + (b - a) * f));
        bl[i] = m + fm[2].bp(m) * .30f;
      }
    }
    if (box)
      for (int i = 0; i < n; i++) {
        float m = bl[i] * (b0 + (g[6] - b0) * (i + 1) * inv) * .225f * dk;
        wl[i] += m * (1 - .6f * std::max(0.f, sPan));
        wr[i] += m * (1 + .6f * std::min(0.f, sPan));
        send[i] += m * .16f;
      }
    if (box && themeG > .001f)
      for (int i = 0; i < n; i++) {
        const float m = bl[i] * (th0 + (themeG - th0) * (i + 1) * inv) * .36f * dk;
        nl[i] += m;
        nr[i] += m;
        send[i] += m * .10f;
      }
    if (!set) {
      if (st == ST_OFF) am.radio = 0;
      was[0] = was[1] = 0;
      return;
    }
    if (st == ST_TAPE) {
      if (!SN) return;
      memcpy(br, bl, sizeof(float) * n);
    } else
      radio.read(bl, br, n, sTape);
    const float a = 1 - expf(-TAU * 16000 * powf(.018f, am.radioDull) / SR), pl = 1 - .7f * std::max(0.f, am.radioPan),
                pr = 1 + .7f * std::min(0.f, am.radioPan), wide = 1 - sat(am.radioDull * 3);
    fb[1].set(75, .7f);
    fb[2].set(75, .7f);
    fb[3].set(3400, .7f);
    const bool out = in.radioDull > .01f;
    for (int i = 0; i < n; i++) {
      mGain += (1 - mGain) * .0004f;
      float v = (r0 + (am.radio - r0) * (i + 1) * inv) * (st == ST_TAPE ? .42f : .50f) * dk, l = was[0] = bl[i] * mGain, r = was[1] = br[i] * mGain;
      l += gone[0];
      r += gone[1];
      gone[0] *= .985f;
      gone[1] *= .985f;
      if (t0 > 0) {
        float e = t0 + (tuneE - t0) * (i + 1) * inv;
        e = sinf(PI * sat(e));
        tuneP += (400 + 2600 * e * e) / SR;
        tuneP -= floorf(tuneP);
        float s = (fb[3].bp(nz()) * .5f + .10f * osc(tuneP)) * e;
        l = l * (1 - e) + s;
        r = r * (1 - e) + s;
      }
      l = fb[1].hp(l);
      r = fb[2].hp(r);
      if (wide < 1) {
        float m = (l + r) * .5f;
        l = m + (l - m) * wide;
        r = m + (r - m) * wide;
      }
      rl1[0] += (l - rl1[0]) * a;
      rl1[1] += (rl1[0] - rl1[1]) * a;
      rr1[0] += (r - rr1[0]) * a;
      rr1[1] += (rr1[0] - rr1[1]) * a;
      l = rl1[1] * v * pl;
      r = rr1[1] * v * pr;
      if (out) {
        wl[i] += l;
        wr[i] += r;
        send[i] += (l + r) * .1f;
      } else {
        nl[i] += l;
        nr[i] += r;
      }
    }
  }

  // ---- one-shots ----
  void shots(int n);
};
