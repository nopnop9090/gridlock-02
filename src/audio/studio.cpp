// GRIDLOCK '02 - the instruments
#include "audio/studio.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <utility>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "audio/synth.h"
#include "audio/mouth.h"

// ---- the studio -------------------------------------------------------------
// Instruments, effects and a mixing desk for the radio stations. It runs on the radio's own thread and is asked for one bar at a time: players put notes on six
// tracks, the desk treats and mixes them, and whatever still rings carries over into the next bar.
static float saw(float &p, float inc) {  // saw wave whose corner is rounded off, so high notes stay clean
  p += inc;
  if (p >= 1) p -= 1;
  float y = 2 * p - 1;
  if (p < inc) {
    float t = p / inc;
    y -= t + t - t * t - 1;
  } else if (p > 1 - inc) {
    float t = (p - 1) / inc;
    y -= t * t + t + t + 1;
  }
  return y;
}

void Verb::set(float size, float k, float d) {
  len = size;
  keep = k;
  damp = d;
}

void Verb::run(float in, float &l, float &r) {
  static const int D[8] = {1123, 1327, 1559, 1801, 2053, 2311, 2617, 2903};
  float y[8], s = 0;
  for (int i = 0; i < 8; i++) {
    y[i] = line[i][(at - (int)(D[i] * len)) & 4095];
    lp[i] += (y[i] - lp[i]) * (1 - damp);
    s += lp[i];
  }
  s *= .25f;
  for (int i = 0; i < 8; i++) line[i][at] = (lp[i] - s) * keep + in * (i & 1 ? .35f : -.35f) + 1e-18f;
  at = (at + 1) & 4095;
  l += (y[0] + y[2] - y[5] + y[7]) * .5f;
  r += (y[1] - y[3] + y[4] + y[6]) * .5f;
}

float Tap::get(float d) const {
  float p = at - d;
  int i = (int)floorf(p);
  float f = p - i;
  return b[i & 65535] + (b[(i + 1) & 65535] - b[i & 65535]) * f;
}

void Tap::put(float x) {
  b[at & 65535] = x;
  at++;
  if (at >= 65536 * 16) at -= 65536 * 16;
}

float Amp::run(float x, float g) {
  if (!on) {
    on = true;
    hp.set(110, .7f);
    c1.set(3500, .7f);
    c2.set(4400, .8f);
    pk.set(2100, 1.1f);
    dip.set(430, .9f);
  }
  x = hp.hp(x) * g;
  float y = 0;
  for (int k = 0; k < 2; k++) {
    float q = k ? x : (x + last) * .5f;
    q = tanhf(q + .18f) - .178f;
    y += tanhf(q * 3.2f);
  }
  last = x;
  y *= .5f;
  dc += (y - dc) * .002f;
  y -= dc;
  y = c2.lp(c1.lp(y));
  return y + pk.bp(y) * .25f - dip.bp(y) * .35f;
}

void Studio::wipe() {
  for (int k = 0; k < TRACKS; k++) {
    std::fill(L[k].begin(), L[k].end(), 0.f);
    std::fill(R[k].begin(), R[k].end(), 0.f);
  }
  verb = Verb();
  echoL = Tap();
  echoR = Tap();
  cho = Tap();
  ampL = Amp();
  ampR = Amp();
  duck = 1;
  agc = 1;
  rms = .1f;
  lim = 1;
}

void Studio::shift(int n) {
  for (int k = 0; k < TRACKS; k++)
    for (auto *v : {&L[k], &R[k]}) {
      memmove(v->data(), v->data() + n, (CAP - n) * sizeof(float));
      std::fill(v->end() - n, v->end(), 0.f);
    }
}

Studio::Out Studio::out(int tr, float t, float dur, float v, float pan) {
  int i = std::max(0, std::min(CAP - 1, (int)(t * SR))), n = std::max(0, std::min(CAP - i, (int)(dur * SR)));
  float p = (pan + 1) * PI / 4;
  return {&L[tr][i], &R[tr][i], n, v * cosf(p) * 1.4142f, v * sinf(p) * 1.4142f};
}

// ---- drums ------------------------------------------------------------------
void Studio::metal(Wave &w, float f, float d, float hp, float mixN) {
  static const float q[] = {2.0f, 3.0f, 4.16f, 5.43f, 6.79f, 8.21f};
  Svf a, b;
  a.set(hp, .7f);
  b.set(hp * 1.1f, .7f);
  for (size_t i = 0; i < w.size(); i++) {
    float t = i / SR, m = 0;
    for (float k : q) m += osc(t * f * k) > 0 ? 1.f : -1.f;
    w[i] += b.hp(a.hp(m * .17f * (1 - mixN) + nz() * mixN)) * expf(-t * d) * std::min(1.f, t * 2500);
  }
}

void Studio::skin(Wave &w, float f, float bend, float d, float a, float bd) {
  float ph = 0;
  for (size_t i = 0; i < w.size(); i++) {
    float t = i / SR;
    ph += f * (1 + bend * expf(-t * bd)) / SR;
    w[i] += osc(ph) * expf(-t * d) * a * std::min(1.f, t * 1500);
  }
}

void Studio::fizz(Wave &w, float f, float q, float d, float a, float att, bool hp) {
  Svf s;
  s.set(f, q);
  for (size_t i = 0; i < w.size(); i++) {
    float t = i / SR, x = nz();
    w[i] += (hp ? s.hp(x) : s.bp(x)) * expf(-t * d) * a * std::min(1.f, t * att);
  }
}

void Studio::drums(int style) {
  if (kitNow == style) return;
  kitNow = style;
  nz = Hiss(900 + style);
  static const float LEN[DRUMS] = {.45f, .42f, .2f,  .10f, .45f, 1.3f, 2.4f, .5f,  .55f, .65f, .35f, .14f, .13f, .22f,
                                   .38f, .45f, .22f, .16f, .30f, .24f, .12f, .42f, .4f,  .4f,  .11f, .22f, .5f};
  const bool club = style == KIT_CLUB || style == KIT_DEM, rock = style == KIT_ROCK, jazz = style == KIT_JAZZ;
  for (int k = 0; k < DRUMS; k++) {
    Wave w((size_t)(LEN[k] * SR), 0.f);
    switch (k) {
      case D_KICK:
        skin(w, club ? 48 : jazz ? 66 : rock ? 58 : 55, club ? 3.4f : 1.8f, club ? 7.5f : jazz ? 13 : rock ? 11 : 13, 1, club ? 48 : 42);
        fizz(w, rock ? 3300 : club ? 2600 : 1900, .7f, 210, rock ? 1.1f : jazz ? .15f : .6f);
        if (!club) skin(w, 118, .4f, 26, .35f);
        for (float &x : w) x = tanhf(x * (jazz ? 1.2f : 2));
        break;
      case D_SNARE:
      case D_GHOST: {
        bool g = k == D_GHOST;
        skin(w, rock ? 188 : club ? 210 : 197, .6f, g ? 40 : 24, .7f, 90);
        skin(w, 331, .3f, 36, .35f);
        fizz(w, rock ? 2300 : 2700, .5f, g ? 38 : rock ? 15 : 19, 1.0f);
        fizz(w, 5200, .6f, g ? 50 : 24, .7f, 3000, true);
        fizz(w, 950, .7f, 30, .35f);
        for (float &x : w) x = tanhf(x * (g ? 1 : 1.7f));
      } break;
      case D_HAT:
        metal(w, 540, rock ? 48 : 70, 7600, .55f);
        break;
      case D_OPEN:
        metal(w, 540, rock ? 7 : 11, 7000, .55f);
        break;
      case D_RIDE:
        metal(w, 410, 3.4f, 5200, .22f);
        skin(w, 3150, 0, 9, .16f);
        skin(w, 4720, 0, 12, .10f);
        fizz(w, 6900, 1, 90, .5f);
        break;
      case D_CRASH:
        metal(w, 460, 2.0f, 4300, .72f);
        break;
      case D_TOM1:
        skin(w, 176, .5f, 9, 1, 26);
        fizz(w, 1600, .7f, 90, .4f);
        break;
      case D_TOM2:
        skin(w, 128, .5f, 8, 1, 24);
        fizz(w, 1400, .7f, 90, .4f);
        break;
      case D_TOM3:
        skin(w, 88, .5f, 7, 1, 22);
        fizz(w, 1100, .7f, 80, .4f);
        break;
      case D_CLAP: {
        Svf s, h;
        s.set(1350, 1.1f);
        h.set(2700, .8f);
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR, e = expf(-t * 17) * .35f;
          for (float d : {0.f, .011f, .023f})
            if (t >= d) e += expf(-(t - d) * 190) * .8f;
          float x = nz();
          w[i] = (s.bp(x) * 1.6f + h.bp(x) * .7f) * e;
        }
      } break;
      case D_RIM:
        skin(w, 1690, 0, 90, .7f);
        skin(w, 540, .1f, 60, .5f);
        fizz(w, 3300, .8f, 300, .6f);
        break;
      case D_SHAKER:
        fizz(w, 6500, 1.1f, 34, 1, 55);
        break;
      case D_TAMB:
        metal(w, 890, 24, 7800, .4f);
        fizz(w, 9000, 1, 30, .4f, 200);
        break;
      case D_CONGA:
        skin(w, 221, .10f, 12, 1);
        skin(w, 548, 0, 30, .22f);
        fizz(w, 1300, .8f, 130, .3f);
        break;
      case D_TUMBA:
        skin(w, 158, .10f, 10, 1);
        skin(w, 402, 0, 26, .22f);
        fizz(w, 1000, .8f, 120, .25f);
        break;
      case D_SLAP:
        skin(w, 262, .15f, 34, .6f);
        fizz(w, 2300, .8f, 80, 1.2f);
        skin(w, 910, 0, 60, .4f);
        break;
      case D_MUTE:
        skin(w, 205, .12f, 60, .8f);
        fizz(w, 900, .8f, 140, .5f);
        break;
      case D_BELL:
      case D_BELL2: {
        float f = k == D_BELL ? 545 : 738;
        Svf s;
        s.set(f * 3, .7f);
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR, e = expf(-t * 15) * .6f + expf(-t * 70);
          w[i] = (tanhf(3 * osc(t * f)) + tanhf(3 * osc(t * f * 1.483f))) * .3f * e;
          w[i] += s.bp(w[i]);
        }
      } break;
      case D_CLAVE:
        skin(w, 2480, 0, 44, 1);
        skin(w, 5010, 0, 80, .15f);
        break;
      case D_GUIRO: {
        Svf s;
        s.set(3700, 1.4f);
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR, u = t / .36f, rate = 46 + 60 * u, g = t * rate;
          g -= floorf(g);
          w[i] = s.bp(nz()) * expf(-g * 5) * sinf(PI * std::min(1.f, u)) * (.5f + u);
        }
      } break;
      case D_TIMB1:
        skin(w, 392, .08f, 13, .8f);
        skin(w, 951, 0, 18, .5f);
        fizz(w, 3200, .8f, 60, .5f);
        break;
      case D_TIMB2:
        skin(w, 294, .08f, 12, .8f);
        skin(w, 716, 0, 17, .5f);
        fizz(w, 2600, .8f, 60, .5f);
        break;
      case D_SHELL:
        skin(w, 1230, 0, 75, .5f);
        skin(w, 2270, 0, 95, .4f);
        fizz(w, 4200, 1, 200, .5f);
        break;
      case D_TAP:
        fizz(w, 2600, .5f, 40, .8f, 700);
        skin(w, 205, .1f, 45, .25f);
        break;
      case D_SWISH: {
        Svf s;
        for (size_t i = 0; i < w.size(); i++) {
          float u = i / (float)w.size();
          if (i % 32 == 0) s.set(2300 + 1900 * sinf(PI * u), .6f);
          w[i] = s.bp(nz()) * powf(sinf(PI * u), 1.4f);
        }
      } break;
    }
    float m = 1e-6f;
    for (float x : w) m = std::max(m, fabsf(x));
    for (float &x : w) x /= m;
    size_t f = std::min<size_t>(w.size() / 4, 700);
    for (size_t i = 0; i < f; i++) w[w.size() - 1 - i] *= (float)i / f;
    kit[k] = std::move(w);
  }
}

void Studio::hit(int d, float t, float v, float pan, float pitch, float cut) {
  const Wave &w = kit[d];
  Out o = out(TR_DRUM, t, std::min(cut, w.size() / SR / pitch), v, pan);
  float p = 0;
  for (int i = 0; i < o.n; i++, p += pitch) {
    int k = (int)p;
    if (k + 1 >= (int)w.size()) break;
    float x = w[k] + (w[k + 1] - w[k]) * (p - k), e = std::min(1.f, (o.n - i) / 120.f);
    o.l[i] += x * o.a * e;
    o.r[i] += x * o.b * e;
  }
}

// A line of sixteenths: x hit, X accent, g ghost, o the open version, any other character rests.
void Studio::line(const char *s, int d, float v, float pan, int open, int from, float human) {
  for (int i = 0; s[i]; i++)
    if (strchr("xXgo", s[i]))
      hit(s[i] == 'o' && open >= 0 ? open : d, T((float)(i + from)) + .004f + r.r(-human, human),
          v *
              (s[i] == 'X'   ? 1.25f
               : s[i] == 'g' ? .28f
                             : 1) *
              r.r(.88f, 1.06f),
          pan, r.r(.985f, 1.015f));
}

// ---- strings ----------------------------------------------------------------
void Studio::guitar(float t, float dur, float m, float v, float pan, float bright, float T60) {
  float p = (pan + 1) * PI / 4, a = cosf(p) * 1.41f, b = sinf(p) * 1.41f;
  string_(t, dur, m, v, T60, bright, .17f, [&](int i, float x) {
    L[TR_GTR][i] += x * a;
    R[TR_GTR][i] += x * b;
  });
}

void Studio::strum(float t, float dur, std::initializer_list<float> ms, float v, float pan, float bright, float T60, bool up, float gap) {
  int n = (int)ms.size(), k = 0;
  for (float m : ms) {
    guitar(t + (up ? n - 1 - k : k) * gap, dur, m, v * r.r(.85f, 1.05f), pan, bright, T60);
    k++;
  }
}

// Fifths into both amplifiers, played twice for width. mute: the heel of the hand on the strings.
void Studio::power(float t, float dur, float root, float v, bool mute, bool third) {
  for (int side = 0; side < 2; side++) {
    float tt = t + (side ? r.r(.002f, .010f) : 0), det = side ? .05f : -.04f;
    std::vector<float> &b = side ? R[TR_GTR] : L[TR_GTR];
    for (float iv : {0.f, 7.f, 12.f, 16.f}) {
      if (iv == 16 && !third) continue;
      string_(tt + iv * .0003f, dur, root + iv + det, v * (iv == 0 ? 1 : .8f), mute ? .22f : 4.5f, mute ? .35f : .85f, .13f,
              [&](int i, float x) { b[i] += x; });
    }
  }
}

// ---- basses -----------------------------------------------------------------
void Studio::bass(int kind, float t, float dur, float m, float v) {
  if (kind == B_UPRIGHT || kind == B_FINGER || kind == B_PICK) {
    const float T60 = kind == B_UPRIGHT ? 1.5f : 3.2f, br = kind == B_PICK ? .8f : kind == B_FINGER ? .42f : .22f;
    Svf s;
    s.set(kind == B_PICK ? 2600 : kind == B_FINGER ? 1100 : 760, .8f);
    string_(t, dur, m, v * 1.5f, T60, br, kind == B_UPRIGHT ? .32f : .2f, [&](int i, float x) {
      x = s.lp(x);
      L[TR_BASS][i] += x;
      R[TR_BASS][i] += x;
    });
  }
  Out o = out(TR_BASS, t, dur + .03f, v, 0);
  float ph = 0, p2 = r.f(), f = hzOf(m) / SR;
  Svf s;
  for (int i = 0; i < o.n; i++) {
    float q = i / SR, rel = smooth(dur + .03f, dur, q) * std::min(1.f, q * 350), x = 0;
    ph += f * (kind == B_UPRIGHT ? 1 - .02f * expf(-q * 30) : 1);
    if (ph > 1e4f) ph -= 1e4f;
    if (kind == B_DISCO || kind == B_SYNTH) {
      if (i % 16 == 0) s.set(kind == B_DISCO ? 260 + 1900 * v * expf(-q * 13) : 150 + 1100 * expf(-q * 6), kind == B_DISCO ? 1.1f : 1.4f);
      float w = saw(p2, f);
      x = tanhf(s.lp(w + .4f * osc(ph)) * 1.4f) * .62f + osc(ph) * .34f;
      if (kind == B_DISCO && q < .012f) x += nz() * .10f * (1 - q / .012f);
    } else
      x = (osc(ph) * .60f + .22f * osc(ph * 2) * expf(-q * 4)) * expf(-q * (kind == B_UPRIGHT ? 2.2f : 1.0f)) * (kind == B_UPRIGHT ? 1.05f : .8f);
    o.l[i] += x * rel * o.a;
    o.r[i] += x * rel * o.b;
  }
}

// ---- keys -------------------------------------------------------------------
void Studio::partial(const Out &o, float f, float decay, float a, float rel, float dur) {
  if (f > 17000) return;
  const float w = TAU * f / SR, q = expf(-decay / SR), c = 2 * q * cosf(w), q2 = q * q;
  float y1 = 0, y2 = -sinf(w) * a / q, end = dur * SR;
  for (int i = 0; i < o.n; i++) {
    float y = c * y1 - q2 * y2;
    y2 = y1;
    y1 = y;
    float e = i < end ? 1 : std::max(0.f, 1 - (i - end) / (rel * SR));
    o.l[i] += y * e * o.a;
    o.r[i] += y * e * o.b;
  }
}

void Studio::piano(float t, float dur, float m, float v, float pan) {
  Out o = out(TR_KEYS, t, dur + .09f, v, pan);
  float f = hzOf(m), B = .00035f * powf(2, (m - 60) / 14), d0 = .7f + powf(2, (m - 60) / 16) * .55f;
  for (int k = 1; k <= 9; k++) {
    float a = powf(k, -1.15f) * expf(-(k - 1) * .20f * (1.35f - v)) * (k == 7 ? .4f : 1);
    partial(o, f * k * sqrtf(1 + B * k * k), d0 * (1 + .35f * k), a * .36f, .09f, dur);
  }
  Svf s;
  s.set(1900, .8f);
  for (int i = 0; i < std::min(o.n, 1400); i++) {
    float x = s.bp(nz()) * expf(-i * .0045f) * .16f * v;
    o.l[i] += x * o.a;
    o.r[i] += x * o.b;
  }
}

void Studio::rhodes(float t, float dur, float m, float v, float pan, int tr) {
  Out o = out(tr, t, dur + .12f, v, pan);
  float f = hzOf(m) / SR, a = r.f(), c = 0, e = 1, et = 1;
  const float de = expf(-(1.1f + (m - 48) * .02f) / SR), dt = expf(-14 / SR);
  for (int i = 0; i < o.n; i++) {
    a += f;
    c += f * 14;
    if (a > 1e4f) a -= 1e4f;
    if (c > 1e4f) c -= 1e4f;
    e *= de;
    et *= dt;
    float q = i / SR, x = osc(a + (.10f + .22f * v) * e * osc(a) + .06f * v * et * osc(c)) * e * std::min(1.f, q * 300) * smooth(dur + .12f, dur, q) * .5f;
    o.l[i] += x * o.a;
    o.r[i] += x * o.b;
  }
}

void Studio::vibes(float t, float dur, float m, float v, float pan) {
  Out o = out(TR_LEAD, t, dur + .4f, v, pan);
  float f = hzOf(m);
  partial(o, f, 1.7f, .55f, .4f, dur);
  partial(o, f * 4, 5, .16f * v, .4f, dur);
  partial(o, f * 10.1f, 24, .07f * v, .2f, dur);
}

void Studio::organ(float t, float dur, float m, float v, float pan) {
  Out o = out(TR_KEYS, t, dur + .012f, v, pan);
  float f = hzOf(m) / SR, p = r.f();
  for (int i = 0; i < o.n; i++) {
    float q = i / SR;
    p += f * (1 + .0035f * osc(q * 6.6f));
    if (p > 1e4f) p -= 1e4f;
    float x = (osc(p) + .8f * osc(p * 1.5f) + .6f * osc(p * 2) + .35f * osc(p * 3) + .3f * osc(p * 4) + .14f * osc(p * 8)) * .20f * std::min(1.f, q * 500) *
              smooth(dur + .012f, dur, q);
    if (q < .006f) x += nz() * .12f * (1 - q / .006f);
    o.l[i] += x * o.a;
    o.r[i] += x * o.b;
  }
}

// ---- bowed, blown and sung --------------------------------------------------
void Studio::synth(int tr, float t, float dur, float m, float v, float pan, const Syn &s) {
  Out o = out(tr, t, dur + s.rel, v, pan);
  float f = hzOf(m) / SR, p[5];
  for (float &x : p) x = r.f();
  Svf F, G;
  const float g = .5f / sqrtf((float)s.n), wide = s.n > 1 ? .5f : 0;
  float bend = 1;
  for (int i = 0; i < o.n; i++) {
    float q = i / SR;
    if (i % 32 == 0) {
      float e = smooth(0, s.a, q), k = expf(-std::max(0.f, q - s.a) * s.fall);
      F.set(s.cut0 + (s.cut1 - s.cut0) * e * (.35f + .65f * k), s.q);
      G.set(s.cut0 + (s.cut1 - s.cut0) * e * (.35f + .65f * k), s.q);
      bend = 1 - s.scoop * expf(-q * 26) - s.drop * smooth(dur * .7f, dur + s.rel, q) + (s.vib > 0 ? s.vib * smooth(.15f, .5f, q) * osc(q * 5.5f) : 0);
    }
    float x = 0, y = 0;
    for (int k = 0; k < s.n; k++) {
      float w = saw(p[k], f * bend * (1 + s.det * (k - (s.n - 1) * .5f)));
      (k & 1 ? y : x) += w;
    }
    float e = smooth(0, s.a, q) * smooth(dur + s.rel, dur, q) * g, l = F.lp(x + y * (1 - wide)), h = G.lp(y + x * (1 - wide));
    o.l[i] += l * e * o.a;
    o.r[i] += h * e * o.b;
  }
}

void Studio::brass(float t, float dur, std::initializer_list<float> ms, float v, float drop) {
  int k = 0;
  for (float m : ms) {
    synth(TR_LEAD, t + r.r(0, .010f), dur, m, v, -.35f + .35f * k,
          {.028f, .07f, 420, 1700 + 2600 * v, 3.2f, .9f, .005f, dur > .5f ? .005f : 0, .035f, drop, 2});
    k++;
  }
}

void Studio::strings(float t, float dur, std::initializer_list<float> ms, float v, float a) {
  int k = 0;
  for (float m : ms) {
    synth(TR_KEYS, t, dur, m, v, -.5f + k * .33f, {a, .28f, 700, 3400, .2f, .7f, .009f, .003f, 0, 0, 3});
    k++;
  }
}

// A single horn: buzz through a narrow bell with breath in it. kind 0: muted trumpet, 1: tenor saxophone, 2: open trumpet, 3: flute.
void Studio::wind(int kind, float t, float dur, float m, float v, float pan, float slide) {
  static const float F1[] = {1650, 560, 1350, 900}, F2[] = {2700, 1450, 2600, 2700}, Q1[] = {3.2f, 1.6f, 1.2f, .8f}, BR[] = {.10f, .22f, .06f, .30f};
  Out o = out(TR_LEAD, t, dur + .07f, v, pan);
  float f = hzOf(m) / SR, p = r.f(), p2 = 0, vr = r.r(4.8f, 5.6f), nl = 0;
  Svf a, b, c, n;
  a.set(F1[kind] * powf(2, (m - 66) / 40), Q1[kind]);
  b.set(F2[kind], 2);
  n.set(kind == 3 ? 3200 : 2300, .8f);
  for (int i = 0; i < o.n; i++) {
    float q = i / SR, e = smooth(0, kind == 1 ? .045f : .03f, q) * smooth(dur + .07f, dur - .01f, q) * (.82f + .18f * smooth(.08f, .4f, q));
    if (i % 32 == 0) c.set(1100 + (kind == 0 ? 3400 : 2700) * e * v, .8f);
    float g = f * (1 + (.0065f * smooth(.22f, .55f, q)) * osc(q * vr) - .045f * expf(-q * 34) + slide * expf(-q * 14));
    nl = nl * .9f + nz() * .1f;
    float x;
    if (kind == 3) {
      p += g;
      if (p > 1e4f) p -= 1e4f;
      x = osc(p) * .8f + .16f * osc(p * 2) + .06f * osc(p * 3);
    } else {
      float w = saw(p, g);
      p2 += g;
      if (p2 > 1e4f) p2 -= 1e4f;
      w = tanhf(1.6f * w + (kind == 1 ? .5f * osc(p2 * .5f) * v * .3f : 0));
      x = c.lp(a.bp(w) * 1.5f + b.bp(w) * .5f + w * (kind == 0 ? .10f : .42f));
    }
    x += n.bp(nz()) * BR[kind] * (.35f + .9f * expf(-q * 16));
    o.l[i] += x * e * o.a * .55f;
    o.r[i] += x * e * o.b * .55f;
  }
}

// A sung vowel gliding into another, or a consonant opening into it. size: 1 a man, 1.17 a woman.
void Studio::vox(float t, float dur, float m, float v, const char *vow, float size, float pan, float breath, int tr) {
  const Mouth::Ph *a = Mouth::find(vow[0]), *b = Mouth::find(vow[1] ? vow[1] : vow[0]);
  if (!a || !b) return;
  Out o = out(tr, t, dur + .06f, v, pan);
  if (a->f1 <= 0) a = b;
  const bool glide = a->v < 1;
  const float puff = a->v == 0 || vow[0] == 'h' ? 1.f : 0;
  Svf F[4];
  float f = hzOf(m) * (1 + r.r(-.004f, .004f)), ph = r.f(), prev = 0, vr = r.r(4.9f, 6), vp = r.f(), jit = 0;
  for (int i = 0; i < o.n; i++) {
    float q = i / SR, u = glide ? smooth(.015f, .10f, q) : smooth(.15f, .75f, q / dur);
    if (i % 64 == 0) {
      F[0].set(lerp(a->f1, b->f1, u) * size, 6);
      F[1].set(lerp(a->f2, b->f2, u) * size, 9);
      F[2].set(lerp(a->f3, b->f3, u) * size, 10);
      F[3].set(3500 * size, 8);
      jit = .95f * jit + .004f * nz();
    }
    ph += f * (1 + .010f * smooth(.12f, .45f, q) * osc(vp + q * vr) - .06f * expf(-q * 24) + jit * .4f) / SR;
    ph -= floorf(ph);
    float g = ph < .42f   ? .5f - .5f * cosf(PI * ph / .42f)
              : ph < .60f ? cosf(PI * .5f * (ph - .42f) / .18f)
                          : 0,
          s = (g - prev) * SR / f * .16f + nz() * (breath * (.4f + .6f * g) + puff * .8f * expf(-q * 70));
    prev = g;
    float x = (glide ? lerp(std::max(.25f, a->v), 1, u) : 1) * (F[0].bp(s) + .62f * F[1].bp(s) + .34f * F[2].bp(s) + .2f * F[3].bp(s)) * smooth(0, .03f, q) *
              smooth(dur + .06f, dur - .02f, q);
    o.l[i] += x * o.a;
    o.r[i] += x * o.b;
  }
}

void Studio::gang(float t, float dur, float m, float v, const char *vow, int n) {
  for (int i = 0; i < n; i++)
    vox(t + r.r(0, .022f), dur * r.r(.9f, 1.05f),
        m +
            (i == 3   ? 12
             : i == 4 ? -12
                      : 0) +
            r.r(-.18f, .18f),
        v * r.r(.7f, 1) / sqrtf((float)n), vow, r.r(.92f, 1.08f) * (i == 3 ? 1.15f : 1), -.7f + 1.4f * i / std::max(1, n - 1), .10f);
}

void Studio::say(float t, const char *s, const Mouth::Voice &q, float v, const float *tune) {
  Wave w((size_t)(8.6f * SR), 0.f);
  float e = mouth.say(w, 0, s, q, v, tune);
  size_t i0 = (size_t)(std::max(0.f, t) * SR), n = std::min((size_t)((e + .1f) * SR), w.size());
  for (size_t i = 0; i < n && i0 + i < CAP; i++) {
    L[TR_VOX][i0 + i] += w[i];
    R[TR_VOX][i0 + i] += w[i];
  }
}

// Noise and a buzz swept back and forth under the hand of a DJ.
void Studio::scratch(float t, float dur, float v, int strokes, float base) {
  Out o = out(TR_LEAD, t, dur, v, .15f);
  float ph = 0;
  Svf s, h;
  for (int i = 0; i < o.n; i++) {
    float u = (float)i / o.n * strokes, k = u - floorf(u), w = sinf(PI * k), dir = (int)u & 1 ? .8f : 1.15f, f = base + 1500 * w * dir;
    ph += f / SR;
    ph -= floorf(ph);
    if (i % 32 == 0) {
      s.set(600 + 3000 * w * dir, 2.2f);
      h.set(3800 * dir, 1);
    }
    float x = nz(), e = smooth(0, .08f, k) * smooth(1, .86f, k);
    x = s.bp(x * .8f + (ph - .5f) * 1.3f) + .3f * h.bp(x) * w;
    o.l[i] += x * e * o.a;
    o.r[i] += x * e * o.b;
  }
}

void Studio::riser(float t, float dur, float v, bool down) {
  Out o = out(TR_LEAD, t, dur, v, 0);
  Svf s, q;
  for (int i = 0; i < o.n; i++) {
    float u = (float)i / o.n;
    if (down) u = 1 - u;
    if (i % 32 == 0) {
      s.set(500 + 7500 * u * u, 1.5f);
      q.set(560 + 7900 * u * u, 1.5f);
    }
    float e = u * u * smooth(1, .985f, down ? 0 : u) * std::min(1.f, i / 200.f);
    o.l[i] += s.bp(nz()) * e * o.a;
    o.r[i] += q.bp(nz()) * e * o.b;
  }
}
