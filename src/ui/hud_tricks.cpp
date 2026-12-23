// GRIDLOCK '02 - the HUD: tricks, jobs, lessons, bubbles
#include "night/night_hud.h"
#include "night/clinics.h"
#include "night/depots.h"
#include "night/night.h"
#include "night/progress.h"
#include "ui/hud_tricks.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/view.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "world/world.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "ui/dash.h"
#include "audio/mixer.h"
#include "audio/audio.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "skate/skater.h"
#include "player/player.h"
#include "player/player_step.h"
#include "replay/replay.h"
#include "replay/replay_edit.h"
#include "player/chase_cam.h"
#include "player/mode_cam.h"
#include "missions/missions.h"
#include "ui/ink.h"
#include "weapons/sights.h"
#include "ui/ink_draw.h"
#include "ui/key_sheet.h"
#include "ui/hud.h"
#include "weapons/sights.h"

// ---- tricks: score at the upper left, the running combo at the foot, shouts in between ----
float Hud::score(const Skater &k, const Snap &s, float dt, float y) {
  double was_ = shown;
  shown = chase(shown, (double)k.score, dt, 60);
  scoreT = shown != was_ || k.cb.on ? 0 : scoreT + dt;
  bool on = s.mode == PM_BOARD || (s.mode == PM_BIKE && scoreT < 8);
  scoreA = damp(scoreA, on ? 1.f : 0.f, 9, dt);
  if (scoreA < .02f) return y;
  Ink::Dim d(ink, scoreA);
  float x = 30 - 30 * (1 - scoreA);
  Fx f = ol(2, Ink::NIGHT, 1);
  f.track = .08f;
  ink.text(FN_CAPS, 14, x, y + 8, C(Ink::CAB), "SCORE", -1, f);
  float q = x + ink.width(FN_CAPS, 14, "SCORE", .08f) + 12;
  if (k.stance < 0 && s.mode == PM_BOARD) {
    float w = ink.width(FN_CAPS, 11.5f, "SWITCH", .06f) + 14;
    ink.box(q, y - 1, w, 18, 5, C(0x7ae0ff));
    Fx g;
    g.track = .06f;
    ink.text(FN_CAPS, 11.5f, q + 7, y + 8.5f, C(Ink::NIGHT), "SWITCH", -1, g);
  }
  std::string n = commas((long)(shown + .5));
  float kick = scoreT == 0 && shown != was_ ? 1.05f : 1;
  ink.text(FN_STEN, 45 * kick, x - 1, y + 42, C(0xffffff), n, -1, ol(3, Ink::NIGHT, 2.5f));
  float h = 72;
  if (k.best > 0) {
    ink.text(FN_BODY, 15, x, y + 77, C(Ink::PAPER), "Best combo", -1, ol(1.8f));
    ink.text(FN_CAPS, 15, x + ink.width(FN_BODY, 15, "Best combo") + 8, y + 77, C(Ink::CAB), commas(k.best), -1, ol(1.8f));
    h = 92;
  }
  take(x, y, std::max(190.f, ink.width(FN_STEN, 45, n)), h);
  return y + h + 10;
}

// The combo from yb upwards; returns the height it took.
float Hud::combo(const Skater &k, float yb, float dt) {
  const float X = ink.W * .5f, room = std::min(ink.W - 2 * 236, 780.f);
  int big = -1, prev = -1;
  float held = 0;
  for (int i = 0; i < (int)k.pops.size(); i++)
    if (k.pops[i].size >= 26) {
      prev = big;
      big = i;
    }
  float top = yb;
  if (k.cb.on) {
    int n = (int)k.cb.names.size(), i0 = n - 1;
    std::string line = n ? k.cb.names[n - 1] : "";
    while (i0 > 0 && ink.width(FN_BODY, 18, "...  +  " + k.cb.names[i0 - 1] + "  +  " + line) < room) line = k.cb.names[--i0] + "  +  " + line;
    if (i0 > 0) line = "...  +  " + line;
    if (k.cb.mult != mult) {
      mult = k.cb.mult;
      multKick = 1;
    }
    multKick = damp(multKick, 0, 7, dt);
    std::string base = commas((long)k.cb.base), m = fmt("x%d", k.cb.mult);
    float wb = ink.width(FN_STEN, 37, base), wm = n > 1 ? 16 + ink.width(FN_STEN, 37, m) : 0, x = X - (wb + wm) / 2,
          w = std::max(wb + wm, n > 1 ? ink.width(FN_BODY, 18, line) : 0.f);
    ink.shade(X - w * .5f - 34, yb - 82, w + 68, 86, 30, 26, C(Ink::NIGHT, .52f));
    ink.text(FN_STEN, 37, x, yb - 30, C(Ink::CAB), base, -1, ol(2.8f, Ink::NIGHT, 2));
    if (n > 1) {
      ink.text(FN_STEN, 37 + 13 * multKick, x + wb + 16, yb - 30, C(0xffffff), m, -1, ol(2.8f, Ink::NIGHT, 2));
      ink.text(FN_BODY, 18, X, yb - 65, C(Ink::PAPER), line, 0, ol(1.6f));
    }
    if (k.st == SK_GROUND && !k.manual) {
      float q = sat(k.cb.timer / COMBO_T);
      ink.box(X - 92, yb - 8, 184, 7, 3.5f, C(Ink::NIGHT, .8f));
      if (q > .03f) ink.box(X - 90 * q, yb - 6.5f, 180 * q, 4, 2, C(q < .35f ? Ink::STOP : Ink::GO));
    }
    top = yb - (n > 1 ? 84 : 58);
    take(X - w * .5f - 20, top, w + 40, yb - top);
  } else
    mult = 0;
  auto shout = [&](const Popup &p, float yy, float a, float z) {
    size_t q = p.s.rfind("  +");
    std::string n = p.s.substr(0, q), pt = q == std::string::npos ? "" : p.s.substr(q + 2);
    float w = ink.width(FN_MARK, z, n) + (pt.empty() ? 0 : 12 + ink.width(FN_STEN, z * .74f, pt));
    if (w > room) {
      z *= room / w;
      w = room;
    }
    Ink::Turn r(ink, X, yy, -.03f);
    ink.text(FN_MARK, z, X - w / 2, yy, C(0xfff4d6, a), n, -1, ol(3.4f, Ink::NIGHT, 2.5f));
    if (!pt.empty()) ink.text(FN_STEN, z * .74f, X - w / 2 + ink.width(FN_MARK, z, n) + 12, yy + 1, C(Ink::CAB, a), pt, -1, ol(2.8f, Ink::NIGHT, 2));
  };
  if (big >= 0 && k.bannerKind + 10 * (k.bannerT < .4f) != 13 && k.st != SK_BAIL) {
    auto &p = k.pops[big];
    float in = sat(p.t / .13f), out = sat((p.life - p.t) / .25f), y = top - 24;
    if (prev >= 0 && p.t < .12f) {
      float m = p.t / .12f;
      shout(k.pops[prev], y - 20 - 24 * m, .8f * (1 - m), 30);
    }
    held = in * out;
    shout(p, y, held, 37 * lerp(1.55f, 1, 1 - (1 - in) * (1 - in)));
    if (held > .05f) take(X - 150, y - 24, 300, 48);
  }
  return yb - top;
}

float Hud::notes(const Skater &k, float y) {  // small remarks under the score
  for (auto &p : k.pops) {
    if (p.size >= 26 || p.s.empty() || k.bannerKind == 3) continue;
    float in = sat(p.t / .14f), a = in * sat((p.life - p.t) / .3f);
    in = 1 - (1 - in) * (1 - in);
    vec4 c = p.col;
    c.w *= a;
    ink.box(30, y - 1, 4, 22, 2, c);
    ink.text(FN_MARK, p.size * .95f, 44 - 26 * (1 - in), y + 10, c, p.s, -1, ol(2.4f, Ink::NIGHT, 1));
    take(30, y - 2, 40 + ink.width(FN_MARK, p.size, p.s), 26);
    y += 30;
  }
  return y;
}

void Hud::banner(const Skater &k, float y) {  // bank and bail: a word, then the sum
  if (k.bannerT >= 2.1f || k.banner.empty()) return;
  const float X = ink.W * .5f;
  float in = sat(k.bannerT / .13f), out = sat((2.1f - k.bannerT) / .35f), a = in * out;
  bool bail = k.bannerKind == 3, huge = k.bannerKind == 2;
  float z = bail ? 58 : huge ? 74 : 46;
  size_t cut = k.banner.find("  ");
  std::string word = bail || cut == std::string::npos ? k.banner : k.banner.substr(0, cut),
              sum = bail || cut == std::string::npos ? "" : k.banner.substr(cut + 2);
  if (bail)
    for (auto &p : k.pops)
      if (p.s == "COMBO LOST") sum = "Combo lost";
  if (word.empty()) {
    word = sum;
    sum.clear();
    z = 40;
  }
  z *= std::min(1.f, (ink.W - 2 * 236) / ink.width(FN_MARK, z, word)) * (lerp(1.7f, 1, 1 - (1 - in) * (1 - in)) + .06f * sinf(sat(k.bannerT / .3f) * PI));
  y += z * .55f;
  {
    Ink::Turn r(ink, X, y, -.045f);
    float w = ink.width(FN_MARK, z, word);
    if (huge) {
      ink.spray(X, y, w * .62f, C(Ink::STOP, .8f * a), .2f);
      ink.spray(X + w * .28f, y - z * .3f, w * .26f, C(Ink::CAB, .55f * a), .7f);
    }
    ink.text(FN_MARK, z, X, y, C(bail ? 0xff6a4c : huge ? 0xffdf4a : 0xfff4d6, a), word, 0, ol(huge ? 5.5f : 4.2f, Ink::NIGHT, 4));
  }
  take(X - 220, y - z * .6f, 440, z * 1.2f + 40);
  if (!sum.empty()) {
    float a2 = sat((k.bannerT - .10f) / .15f) * out;
    size_t e = sum.find(" = ");
    std::string l = e == std::string::npos ? "" : sum.substr(0, e + 3), r = e == std::string::npos ? sum : sum.substr(e + 3);
    Face rf = bail ? FN_BODY : FN_STEN;
    float wl = ink.width(FN_BODY, 21, l), wr = ink.width(rf, bail ? 23 : 30, r), x = X - (wl + wr) / 2, ys = y + z * .5f + 24;
    ink.text(FN_BODY, 21, x, ys, C(Ink::PAPER, a2), l, -1, ol(2));
    ink.text(rf, bail ? 23 : 30, x + wl, ys, C(bail ? Ink::PAPER : Ink::CAB, a2), r, -1, ol(2.6f, Ink::NIGHT, 1.5f));
  }
}

// ---- the job: task and hints at the left, figures at the top, titles and talk in the middle ----
float Hud::task(float y, float dt) {
  if (gDash.task != taskSeen) {
    if (!gDash.task.empty()) taskT = 0;
    taskSeen = gDash.task;
  }
  taskT += dt;
  taskA = damp(taskA, gDash.task.empty() ? 0.f : 1.f, 9, dt);
  if (gDash.task.empty() || taskA < .02f) return y;
  const auto l = set(18, gDash.task, 262);
  float w = 0;
  for (auto &q : l) w = std::max(w, lineW(q, 18));
  const float h = 16 + l.size() * 22.f, x = 28 - 30 * (1 - taskA), W_ = w + 58;
  Ink::Dim d(ink, taskA);
  ink.plate(x, y, W_, h, .80f, 7);
  ink.stripes(x, y, 9, h, 0, 11, C(Ink::CAB), C(Ink::NIGHT), 0);
  if (taskT < 1.4f && fmodf(taskT, .28f) < .14f) ink.box(x, y, W_, h, 7, C(Ink::CAB, .28f));
  ink.icon(IC_FLAG, x + 28, y + h * .5f, 20, C(Ink::CAB));
  for (size_t i = 0; i < l.size(); i++) lay(l[i], x + 46, y + 19 + i * 22, 18, C(Ink::PAPER));
  take(x, y, W_, h);
  return y + h + 9;
}

// A line of advice with the keys drawn in it. done: ticks it off.
float Hud::tip(float y, float dt, const std::string &s, float left, bool done) {
  if (s != tipSeen && !s.empty()) {
    tipSeen = s;
    tipIn = 0;
    tipSet = set(18, s, 268);
  }
  tipIn += dt;
  bool on = !s.empty() && left > 0;
  tipA = damp(tipA, on ? 1.f : 0.f, 10, dt);
  if (tipA < .02f || tipSet.empty()) return y;
  float w = 0;
  for (auto &l : tipSet) w = std::max(w, lineW(l, 18));
  const float h = 14 + tipSet.size() * 26.f, x = 28 - 30 * (1 - tipA), W_ = w + 30 + (done ? 26 : 0);
  Ink::Dim d(ink, tipA);
  ink.plate(x, y, W_, h, .84f, 7);
  ink.box(x, y + 5, 3.5f, h - 10, 1.7f, C(done ? Ink::GO : Ink::CAB));
  for (size_t i = 0; i < tipSet.size(); i++) lay(tipSet[i], x + 16, y + 20 + i * 26, 18, C(done ? Ink::GO : Ink::PAPER));
  if (done) {
    vec2 c{x + W_ - 22, y + h * .5f};
    ink.line(c + vec2{-6, 0}, c + vec2{-1, 5}, 3.2f, C(Ink::GO));
    ink.line(c + vec2{-2, 5}, c + vec2{8, -6}, 3.2f, C(Ink::GO));
  }
  take(x, y, W_, h);
  return y + h + 9;
}

void Hud::say(const std::string &s, int icon) {
  toast = s;
  toastIcon = icon;
  toastT = 0;
}

float Hud::topCentre(const Snap &s, float dt) {
  const float X = ink.W * .5f;
  float y = 20 + nightHud.top(dt);
  static const char *BM[] = {"CHASE CAMERA", "WIDE CAMERA", "LOW CAMERA"}, *CM[] = {"NORMAL CAMERA", "FAR CAMERA", "HOOD CAMERA"},
                    *FM[] = {"NORMAL CAMERA", "FAR CAMERA", "SHOULDER CAMERA"};
  if (!seeded) {
    camSeen[0] = cam.mode;
    camSeen[1] = mcam.mode;
    musicSeen = snd.music;
    station = gDash.station;
    seeded = true;
  }
  if (cam.mode != camSeen[0] || mcam.mode != camSeen[1]) {
    camSeen[0] = cam.mode;
    camSeen[1] = mcam.mode;
    say(s.mode == PM_BOARD ? BM[cam.mode % 3] : s.mode == PM_CAR ? CM[mcam.mode % 3] : FM[mcam.mode % 3], IC_TAPE);
  }
  if (snd.music != musicSeen) {
    musicSeen = snd.music;
    say(musicSeen ? "MUSIC ON" : "MUSIC OFF", IC_RADIO);
  }
  {
    const bool dial = (hero.mode == PM_CAR || hero.mode == PM_BIKE) && hero.veh >= 0 && cars.v[hero.veh].s().cls != VC_BICYCLE;
    gDash.station = dial ? snd.stationName() : "";
    gDash.song = dial ? snd.stationStyle() : "";
  }
  if (gDash.station != station || gDash.song != song) {
    bool st = gDash.station != station;
    station = gDash.station;
    song = gDash.song;
    if (!station.empty() && (st || !song.empty())) tuneT = 0;
  }
  tuneT += dt;
  toastT += dt;
  // timer, counter, meter
  {
    struct Chip {
      int k;
      float w;
    };
    std::vector<Chip> c;
    std::string tm = gDash.timer >= 0 ? fmt("%d:%02d", (int)ceilf(gDash.timer) / 60, (int)ceilf(gDash.timer) % 60) : "",
                ct = gDash.countMax > 0 ? fmt("%d/%d", gDash.count, gDash.countMax) : fmt("%d", gDash.count);
    if (!tm.empty()) c.push_back({0, digitW(FN_STEN, 31) * 3 + ink.width(FN_STEN, 31, ":") + (gDash.timer > 599 ? digitW(FN_STEN, 31) : 0) + 26});
    if (!gDash.countName.empty()) c.push_back({1, ink.width(FN_CAPS, 14, gDash.countName) + 10 + ink.width(FN_STEN, 25, ct) + 28});
    if (gDash.meter >= 0) c.push_back({2, std::max(130.f, ink.width(FN_CAPS, 12.5f, gDash.meterName)) + 28});
    const float room = ink.W - 2 * 362;
    size_t i = 0;
    while (i < c.size()) {
      size_t e = i;
      float w = -8;
      while (e < c.size() && (e == i || w + c[e].w + 8 <= room)) w += c[e++].w + 8;
      float x = X - w * .5f;
      for (; i < e; i++) {
        const Chip &q = c[i];
        ink.plate(x, y, q.w, 38, .82f, 7);
        take(x, y, q.w, 38);
        if (q.k == 0) {
          bool hot = gDash.timer < 10.01f;
          float z = 31 * (hot ? 1 + .12f * (1 - fmodf(gDash.timer, 1.f)) * (gDash.timer > 0) : 1);
          ink.text(FN_STEN, z, x + q.w * .5f, y + 19.5f, C(hot ? Ink::STOP : 0xffffff), tm, 0);
        }
        if (q.k == 1) {
          ink.text(FN_CAPS, 14, x + 14, y + 19.5f, C(Ink::CAB), gDash.countName);
          ink.text(FN_STEN, 25, x + q.w - 14, y + 19.5f, C(0xffffff), ct, 1);
        }
        if (q.k == 2) {
          ink.text(FN_CAPS, 12.5f, x + 14, y + 11.5f, C(Ink::CAB), gDash.meterName);
          segments(x + 14, y + 21.5f, q.w - 28 - 4, 9, gDash.meter, 14, C(gDash.meter < .25f ? Ink::STOP : Ink::GO), C(0x3a3741));
        }
        x += q.w + 8;
      }
      y += 46;
    }
  }
  if (tuneT < 4 && !station.empty()) {
    float a = sat(tuneT * 5) * sat((4 - tuneT) * 2), w = std::max(ink.width(FN_MARK, 23, station), ink.width(FN_BODY, 15, song)) + 66,
          h = song.empty() ? 36.f : 50.f;
    Ink::Dim d(ink, a);
    ink.plate(X - w * .5f, y, w, h, .82f, 8);
    ink.icon(IC_RADIO, X - w * .5f + 25, y + h * .5f, 27, C(Ink::CAB));
    ink.text(FN_MARK, 23, X - w * .5f + 48, y + (song.empty() ? 18.f : 17.f), C(0xffffff), station);
    if (!song.empty()) ink.text(FN_BODY, 15, X - w * .5f + 48, y + 37, C(Ink::PAPER, .85f), song);
    take(X - w * .5f, y, w, h);
    y += h + 8;
  }
  if (toastT < 1.6f) {
    float a = sat(toastT * 9) * sat((1.6f - toastT) * 4), w = ink.width(FN_CAPS, 15, toast, .06f) + 56;
    Ink::Dim d(ink, a);
    Fx f;
    f.track = .06f;
    ink.plate(X - w * .5f, y, w, 30, .80f, 8);
    ink.icon(toastIcon, X - w * .5f + 21, y + 15, 18, C(Ink::CAB));
    ink.text(FN_CAPS, 15, X - w * .5f + 38, y + 15.5f, C(Ink::PAPER), toast, -1, f);
    take(X - w * .5f, y, w, 30);
    y += 38;
  }
  if (wantT < 2.4f && !hero.busted && !hero.dead) {
    float a = sat(wantT * 8) * sat((2.4f - wantT) * 3);
    bool r = fmodf(t, .36f) < .18f;
    Ink::Dim d(ink, a);
    float w = ink.width(FN_STEN, 44, "WANTED"), z = 44 * lerp(1.5f, 1, sat(wantT * 7));
    y += 28;
    ink.spray(X - w * .42f, y, 60, C(r ? 0xff2d1c : 0x2a55e0, .75f), .3f);
    ink.spray(X + w * .42f, y, 60, C(r ? 0x2a55e0 : 0xff2d1c, .75f), .8f);
    ink.text(FN_STEN, z, X, y, C(0xffffff), "WANTED", 0, ol(3.6f, Ink::NIGHT, 3));
    take(X - w * .5f, y - 26, w, 52);
    y += 32;
  } else if (clearT < 2.2f) {
    float a = sat(clearT * 6) * sat((2.2f - clearT) * 3);
    Ink::Dim d(ink, a);
    y += 20;
    ink.text(FN_STEN, 30, X, y, C(Ink::GO), "YOU LOST THEM", 0, ol(3, Ink::NIGHT, 2));
    take(X - 110, y - 18, 220, 36);
    y += 24;
  }
  return y;
}

void Hud::title(float dt) {  // MISSION PASSED / $500
  if (gDash.big.empty()) {
    gDash.bigT = 0;
    return;
  }
  auto &b = gDash.big.front();
  float q = gDash.bigT, a = sat(q * 7) * sat((b.dur - q) * 3);
  gDash.bigT += dt;
  if (q >= b.dur) {
    gDash.big.pop_front();
    gDash.bigT = 0;
    return;
  }
  const float X = ink.W * .5f, y = ink.H * .37f, room = ink.W * .82f;
  float z = 86, w = ink.width(FN_STEN, z, b.a);
  if (w > room) {
    z *= room / w;
    w = room;
  }
  z *= lerp(1.6f, 1, smooth(0, .16f, q));
  Ink::Dim d(ink, a);
  Ink::Turn r(ink, X, y, -.03f);
  Fx f = ol(6, Ink::NIGHT, 5);
  f.wear = 1.1f;
  ink.shade(X - w * .5f - 60, y - z * .7f, w + 120, z * 1.5f, 60, 50, C(Ink::NIGHT, .42f));
  ink.text(FN_STEN, z, X, y, C(b.col), b.a, 0, f);
  if (!b.b.empty()) {
    float in = smooth(.12f, .42f, q), z2 = 28, w2 = ink.width(FN_CAPS, z2, b.b);
    if (w2 > room) {
      z2 *= room / w2;
      w2 = room;
    }
    float yy = y + 74;
    ink.brush(X - w2 * .5f - 44, yy - 31, w2 + 88, 62, C(Ink::PAPER), .45f, .97f * in);
    ink.text(FN_CAPS, z2, X, yy, C(Ink::NIGHT, smooth(.25f, .4f, q)), b.b, 0);
  }
  take(X - w * .5f, y - 60, w, 170);
}

float Hud::talk(float yb, float dt) {  // subtitles, from yb upwards; returns the height
  if (gDash.line.empty()) {
    gDash.lineT = 0;
    return 0;
  }
  auto &l = gDash.line.front();
  float q = gDash.lineT, a = sat(q * 9) * sat((l.dur - q) * 7);
  gDash.lineT += dt;
  if (q >= l.dur) {
    gDash.line.pop_front();
    gDash.lineT = 0;
    return 0;
  }
  const float X = ink.W * .5f, z = 22, room = std::min(ink.W - 2 * 240, 760.f), ww = l.who.empty() ? 0 : ink.width(FN_CAPS, z * .92f, l.who + ":") + 9;
  auto v = ink.even(FN_BODY, z, l.text, room - ww);
  if (v.empty()) return 0;
  float h = v.size() * 27.f + 8, wide = 0;
  for (size_t i = 0; i < v.size(); i++) wide = std::max(wide, ink.width(FN_BODY, z, v[i]) + (i ? 0 : ww));
  ink.shade(X - wide * .5f - 26, yb - h - 4, wide + 52, h + 8, 18, 16, C(Ink::NIGHT, .55f * a));
  for (size_t i = 0; i < v.size(); i++) {
    float w = ink.width(FN_BODY, z, v[i]) + (i ? 0 : ww), x = X - w * .5f, y = yb - h + 17 + i * 27;
    if (!i && ww > 0) {
      ink.text(FN_CAPS, z * .92f, x, y, C(Ink::CAB, a), l.who + ":", -1, ol(2));
      x += ww;
    }
    ink.text(FN_BODY, z, x, y, C(0xffffff, a), v[i], -1, ol(2));
  }
  take(X - wide * .5f, yb - h, wide, h);
  return h + 6;
}

// ---- first steps on the board, one at a time; each line goes away as soon as it has been done ----
std::string Hud::coach(const Skater &k, const Snap &s, float dt, bool &done) {
  static const char *H1[] = {"Press W to push", "Hold SPACE to crouch, let go to ollie", "Press J in the air for a kickflip",
                             "Land an ollie on a rail or ledge to grind it"};
  const int N = 4;
  if (len(s.vel) > 3) did |= 1;
  if (k.st == SK_AIR && k.popped) did |= 2;
  if (k.flip) did |= 4;
  if (k.st == SK_GRIND) did |= 8;
  done = false;
  if (hint >= N || s.mode != PM_BOARD) return "";
  if (hintT > 22 && hintDone <= 0) {
    hintT = 0;
    if (++hint >= N) return "";
  }  // he has read it by now
  if (hintDone > 0 || (did >> hint & 1)) {
    hintDone += dt;
    if (hintDone > .9f || hintT < .3f) {
      hintDone = 0;
      hintT = 0;
      hint++;
      while (hint < N && (did >> hint & 1)) hint++;
      if (hint >= N) return "";
    }
  }
  bool away = k.cb.on || k.st == SK_BAIL || k.bannerT < 2;
  if (!away) hintT += dt;
  done = hintDone > 0;
  return away || hintT < .6f ? "" : H1[hint];
}

// ---- and a few things worth knowing, each told twice at most and never again once it has been done ----
std::string Hud::teach(const Skater &k, const Snap &s, float dt, bool &done) {
  const bool foot = s.mode == PM_FOOT, wall = foot && !book[L_WALL].done && len(player.hv) < .5f && [] {
    Player::Ledge l;
    return player.findLedge(yawDir(hero.yaw), .7f, 2.35f, l);
  }();
  wallT = wall ? wallT + dt : 0;
  if (!hero.riding())
    heard.clear();
  else if (modeT > 1.5f) {
    if (!heard.empty() && station != heard) book[L_RADIO].done = true;
    heard = station;
  }
  if (hero.riding()) book[L_CAR].done = true;
  if (hero.aim > .6f && gun()) book[L_GUN].done = true;
  if (foot && (player.act == Player::A_CLIMB || player.act == Player::A_FENCE || player.act == Player::A_VAULT)) book[L_WALL].done = true;
  if (k.manual) book[L_MANUAL].done = true;
  if (foot && book[L_SWIM].told) book[L_SWIM].done = true;
  const bool on[L_N] = {s.mode == PM_SWIM && modeT > 2.5f,
                        hero.hp < .45f && !hero.riding(),
                        hero.stars() > 0 && s.mode == PM_CAR && wantT > 14,
                        foot && gun(),
                        wallT > .5f,
                        foot && modeT > 7 && player.nearVeh < 0,
                        !heard.empty() && modeT > 7,
                        s.mode == PM_BIKE && modeT > 16,
                        s.mode == PM_BOARD && hint > 3 && modeT > 9,
                        playT > 75 && gDash.task.empty() && !hero.heat,
                        night.hunting() && night.t > 1,
                        night.on() && progress.infection > .02f,
                        progress.medkits > 0 && hero.hp < .55f,
                        night.phase == NP_DAY && night.lived && night.t > 12 && gDash.task.empty(),
                        night.phase == NP_DAY && playT > 40 && gDash.task.empty() && !hero.heat};
  if (progress.use >= 0) book[L_KIT].done = true;
  if (night.nights > 0) book[L_DARK].done = book[L_NIGHT].done = true;
  if (depots.near_ >= 0 || clinics.near_ >= 0) book[L_SHOPS].done = night.lived;
  quiet -= dt;
  done = false;
  if (lesson < 0) {
    if (quiet < 0)
      for (int k = 0; k < L_N && lesson < 0; k++)
        if (const int i = (k + L_DARK) % L_N; on[i] && !book[i].done && book[i].told < 2 && playT - book[i].at > 150) {
          lesson = i;
          lessonT = 0;
          book[i].told++;
          book[i].at = playT;
        }
    if (lesson < 0) return "";
  }
  Lesson &q = book[lesson];
  lessonT = q.done ? std::max(7.f, lessonT) + dt : lessonT + dt;
  done = q.done;
  if (lessonT > (done ? 7.9f : 7.f) || (!done && !on[lesson] && lessonT > 1.5f)) {
    lesson = -1;
    quiet = 20;
  }
  return q.s;
}

// ---- people talking ---------------------------------------------------------
void Hud::bubbles(const Snap &s, const View &v) {
  struct B {
    float x, y, z, w, a, d;
    const char *s;
  };
  std::vector<B> b;
  for (int i = 0; i < NPC_ALL; i++) {
    const auto &n = life.npc[i];
    if (!n.say || n.sayT <= 0) continue;
    float d = len(n.p - v.eye);
    if (d > 17) continue;
    float x, y;
    if (!project(s.npc[i].p + vec3{0, 2.08f, 0}, x, y)) continue;
    float z = clampf(132 / d, 15, 20), w = ink.width(FN_BODY, z, n.say) + z * 1.4f;
    if (x < 20 || x > ink.W - 20 || y < 70 || y > ink.H - 60) continue;
    b.push_back({clampf(x, w * .5f + 10, ink.W - w * .5f - 10), y, z, w, sat(n.sayT * 4) * sat((17 - d) * .4f), d, n.say});
  }
  std::sort(b.begin(), b.end(), [](const B &p, const B &q) { return p.d < q.d; });
  std::vector<Box> held = was;
  int shown_ = 0;
  for (auto &q : b) {
    if (shown_ >= 3) break;
    float h = q.z * 1.7f, x = q.x - q.w * .5f, y = q.y - h;
    bool hit = false;
    for (auto &o : held) hit |= x < o.x + o.w + 4 && o.x < x + q.w + 4 && y < o.y + o.h + 4 && o.y < y + h + 12;
    if (hit) continue;
    vec3 to = v.eye;
    float L;
    {
      vec3 td{0, 0, 0};
      int k = 0;
      for (int i = 0; i < NPC_N; i++)
        if (life.npc[i].say == q.s && fabsf(len(life.npc[i].p - v.eye) - q.d) < .01f) k = i;
      td = s.npc[k].p + vec3{0, 1.6f, 0} - to;
      L = len(td);
      if (::W.ray(to, td / L, L) < L - .5f) continue;
    }
    held.push_back({x, y, q.w, h + 8});
    shown_++;
    Ink::Dim d(ink, q.a);
    ink.shade(x, y + 2, q.w, h, h * .4f, 5, C(0, .35f));
    ink.poly({{q.x - 7, q.y - 2}, {q.x + 7, q.y - 2}, {q.x - 1, q.y + 9}}, C(0xfffdf4));
    ink.box(x, y, q.w, h, h * .4f, C(0xfffdf4));
    ink.text(FN_BODY, q.z, q.x, y + h * .52f, C(0x17141f), q.s, 0);
  }
}

// ---- one frame --------------------------------------------------------------
void Hud::live(const Skater &k, const Snap &s, const View &v, float dt) {
  t += dt;
  playT += dt;
  vec3 f = norm(v.at - v.eye);
  VP = mPersp(v.fov, ink.W / ink.H, R.nearZ, R.farZ) * mLook(v.eye, v.at, qrot(qaxis(f, v.roll), v.up));
  const float H = ink.H, X = ink.W * .5f;
  helpA = damp(helpA, help ? 1.f : 0.f, 14, dt);
  was.swap(busy);
  busy.clear();
  int g = guide(s.mode, s.veh);
  if (g != guideWas) {
    modeT = 0;
    guideWas = g;
  }
  modeT += dt;
  stillT = len(s.vel) > .4f ? 0 : stillT + dt;
  // while people talk to him there is only the picture, the bars of a film and the words
  sceneA = damp(sceneA, missions.talking() ? 1.f : 0.f, missions.talking() ? 12 : 7, dt);
  if (sceneA > .01f) {
    const float b = H * .085f * sceneA;
    ink.box(0, 0, ink.W, b, 0, C(0));
    ink.box(0, H - b, ink.W, b, 0, C(0));
    if (missions.talking()) {
      talk(H - b - 10, dt);
      const char *m = "Next";
      float x = ink.W - 40 - ink.width(FN_BODY, 17, m);
      Ink::Dim d(ink, sat(sceneA * 2 - 1));
      ink.text(FN_BODY, 17, x, H - b * .5f, C(Ink::PAPER), m);
      ink.key(x - 7 - ink.keyW("SPACE", 13), H - b * .5f, "SPACE", 13);
      return;
    }
  }
  bubbles(s, v);
  bool over = hero.dead || hero.busted;
  Ink::Dim all(ink, over ? sat(1 - hero.deadT * 2.5f) : 1);
  corner(dt);
  dial(s, dt);
  float yc;
  {
    Ink::Dim calm(ink, 1 - helpA);
    place(s, dt);
    yc = topCentre(s, dt);
  }
  // left column. Advice waits while a big title needs the room
  {
    float y = score(k, s, dt, 24);
    Ink::Dim calm(ink, 1 - helpA);
    y = task(y, dt);
    const bool wait = !gDash.big.empty() && y > 122;
    bool done = false;
    std::string line;
    float left = 1;
    if (wait)
      line.clear();
    else if (gDash.tipT > 0) {
      gDash.tipT -= dt;
      line = gDash.tip;
      left = gDash.tipT;
    } else {
      line = coach(k, s, dt, done);
      if (line.empty() && !over) line = teach(k, s, dt, done);
    }
    y = tip(y, dt, line, left, done);
    float age = (float)(k.tick - k.last.t1) / 120;
    if (age > .15f && k.last.valid && k.last.t1 != promptOf) {
      promptOf = k.last.t1;
      prompts++;
    }
    if (gDash.tipT > 0 && !gDash.tip.compare(0, 3, "Z: ")) hushed = k.last.t1;
    bool show = k.last.valid && hushed != k.last.t1 && age > .15f && age < (prompts > 6 && k.last.pts < 500 ? 0.f : 9.f) &&
                (k.st == SK_GROUND || k.st == SK_BAIL) && !over && !wait;
    promptT = damp(promptT, show ? 1.f : 0.f, 10, dt);
    if (promptT > .02f) {
      const char *m = k.last.bail ? "Watch the slam" : "Watch it again";
      float x = 28 - 40 * (1 - promptT), w = 58 + ink.width(FN_BODY, 18, m);
      Ink::Dim d(ink, promptT);
      ink.plate(x, y, w, 34, .80f, 8);
      ink.key(x + 12, y + 17, "Z", 15, fmodf(t, 1.f) < .5f ? Ink::PAPER : Ink::CAB);
      ink.text(FN_BODY, 18, x + 46, y + 17.5f, C(0xffffff), m);
      take(x, y, w, 34);
      y += 43;
    }
    notes(k, y + 2);
  }
  // from the foot of the screen upwards
  float yb = H - 14;
  bool strips = (playT < 240 || modeT < 20 || stillT > 6) && !over;
  stripA = damp(stripA, strips ? 1.f : 0.f, 6, dt);
  const float side = 28 + 168 + 14, dialSide = dialA > .5f ? side + (s.mode == PM_CAR ? 58 : 0) : 28;
  float x0 = side, x1 = ink.W - dialSide;
  if (stripA > .02f) {
    Ink::Dim d(ink, stripA);
    std::vector<KeyRow> row = keySheet(g).brief;
    if (g == GU_FOOT && hero.weapon)
      for (size_t i = 0; i < row.size(); i++)
        if (!strcmp(row[i].d, "Punch")) {
          row[i].d = gun() ? "Fire" : "Swing";
          if (gun()) row.insert(row.begin() + (long)i + 1, {"Q", "Aim"});
          break;
        }
    if (g == GU_CAR && s.veh >= 0 && cars.v[s.veh].kind == VK_POLICE)
      for (auto &r : row)
        if (!strcmp(r.d, "Horn")) r.d = "Siren";
    strip((x0 + x1) * .5f, yb - 15 + 20 * (1 - stripA), x1 - x0, row);
    yb -= 38 * stripA;
  }
  {
    Ink::Dim calm(ink, 1 - helpA);
    if (const float h = classRow(yb); h > 0) {
      take(ink.W * .5f - 320, yb - h, 640, h);
      yb -= h;
    }
    yb -= talk(yb, dt);
    int nv = missions.pull >= 0 && missions.reach(missions.pull) ? missions.pull : player.nearVeh;
    bool ride = nv >= 0 && nv < VEH_MAX && cars.v[nv].on && (s.mode == PM_FOOT || s.mode == PM_BOARD || s.mode == PM_SWIM) && !over;
    if (ride) {
      rideName = cars.v[nv].s().name;
      stealing = cars.v[nv].driver > 0;
    }
    rideA = damp(rideA, ride ? 1.f : 0.f, 12, dt);
    if (rideA > .02f) {
      Ink::Dim d(ink, rideA);
      std::string m = std::string(stealing ? "Steal the " : "Take the ") + rideName;
      float w = ink.width(FN_BODY, 19, m) + 58;
      ink.plate(X - w * .5f, yb - 36, w, 34, .82f, 8);
      ink.key(X - w * .5f + 12, yb - 19, "F", 15.5f, Ink::CAB);
      ink.text(FN_BODY, 19, X - w * .5f + 46, yb - 18.5f, C(0xffffff), m);
      take(X - w * .5f, yb - 36, w, 34);
      yb -= 42 * rideA;
    }
    around(k, s);
    combo(k, yb - 4, dt);
    if (gDash.big.empty()) banner(k, yc + 14);
    title(dt);
  }
  sheet(g, helpA);
  if (replay.back < .32f) {
    float b = H * .085f * (1 - smooth(0, .3f, replay.back));
    ink.box(0, 0, ink.W, b, 0, C(0));
    ink.box(0, H - b, ink.W, b, 0, C(0));
  }  // the replay's bars slide away
}

// Knocked out or arrested: over everything, the black included.
void Hud::ending() {
  if (!(hero.dead || hero.busted)) return;
  const float q = hero.deadT, X = ink.W * .5f, y = ink.H * .245f, a = sat((q - .35f) * 6) * sat((3.85f - q) * 5);
  if (a < .01f) return;
  Ink::Dim d(ink, a);
  float z = 138 * lerp(1.5f, 1, smooth(.35f, .55f, q)) * (1 + .02f * q);
  if (hero.busted) {
    bool r = fmodf(q, .5f) < .25f;
    float w = ink.width(FN_STEN, 138, "BUSTED");
    ink.box(0, y - 74, ink.W, 148, 0, C(Ink::NIGHT, .72f));
    ink.stripes(0, y - 86, ink.W, 14, 0, 28, C(Ink::PAPER), C(0x2247c4), q * .6f);
    ink.stripes(0, y + 72, ink.W, 14, 0, 28, C(Ink::PAPER), C(0x2247c4), -q * .6f);
    ink.spray(X - w * .5f - 30, y, 150, C(r ? 0xff2d1c : 0x2a55e0, .85f), .3f);
    ink.spray(X + w * .5f + 30, y, 150, C(r ? 0x2a55e0 : 0xff2d1c, .85f), .8f);
    Fx f = ol(7, Ink::NIGHT, 6);
    f.wear = 1.6f;
    ink.text(FN_STEN, z, X, y, C(0xffffff), "BUSTED", 0, f);
  } else {
    Ink::Turn r(ink, X, y, -.05f);
    float w = ink.width(FN_STEN, 138, "WIPED OUT");
    ink.brush(X - w * .5f - 70, y - 92, w + 140, 184, C(Ink::STOP), .52f, .98f * smooth(.3f, .7f, q));
    ink.spray(X + w * .44f, y - 60, 110, C(Ink::CAB, .7f), .6f);
    Fx f = ol(7, Ink::NIGHT, 6);
    f.wear = 2.2f;
    ink.text(FN_STEN, z, X, y, C(Ink::PAPER), "WIPED OUT", 0, f);
  }
  const auto &r = player.refuge(hero.p, hero.busted);
  std::string n = std::string("NEXT STOP:  ") + r.name;
  float b = sat((q - 1.1f) * 4);
  ink.text(FN_CAPS, 22, X, y + 128, C(Ink::PAPER, b), n, 0, ol(2.4f));
}

void Hud::tape(const Replay &r, float dt) {  // camcorder overlay
  t += dt;
  helpA = damp(helpA, help ? 1.f : 0.f, 14, dt);
  const float W_ = ink.W, H = ink.H, b = H * .085f * smooth(0, .28f, r.total), a = smooth(.12f, .4f, r.total), x = 40, my = H - b * .5f;
  ink.box(0, 0, W_, b, 0, C(0));
  ink.box(0, H - b, W_, b, 0, C(0));
  Ink::Dim dm(ink, a);
  const vec4 w = C(0xf4f4ee, .92f);
  const Fx o = ol(2, 0x101010, 1);
  const Shot &s = r.shots[r.cur];
  float sp = std::max(.05f, s.speed);
  bool slow = sp < .67f;
  float yt = b + 28, xs = x + ink.width(FN_TAPE, 22, slow ? "SLOW" : "PLAY") + 12;
  ink.text(FN_TAPE, 22, x, yt, w, slow ? "SLOW" : "PLAY", -1, o);
  if (slow) {
    ink.box(xs, yt - 8, 4.5f, 16, 0, w);
    xs += 9;
  }
  ink.poly({{xs, yt - 8}, {xs + 14, yt}, {xs, yt + 8}}, w);
  ink.text(FN_TAPE, 22, W_ - x, yt, w, slow ? fmt("1/%d", (int)roundf(1 / sp)) : "SP", 1, o);
  int sec = 1187 + (int)(r.t / 120), m = (int)(fmodf(gEnv.hour + 24, 24.f) * 60), hh = m / 60 % 12;
  ink.text(FN_TAPE, 22, x, H - b - 47, w, fmt("%s %d:%02d", m >= 720 ? "PM" : "AM", hh ? hh : 12, m % 60), -1, o);
  ink.text(FN_TAPE, 22, x, H - b - 20, w, "OCT 12 2002", -1, o);
  ink.text(FN_TAPE, 22, W_ - x, H - b - 20, w, fmt("0:%02d:%02d:%02d", sec / 60 % 60, sec % 60, (int)(fmod(r.t, 120) / 4)), 1, o);
  // caption bar: what it was, how to leave
  static const char *back[] = {"Walk on", "Skate on", "Drive on", "Ride on", "Back", "Swim on", "Back"};
  const char *go_ = back[std::max(0, std::min(6, r.snap.mode))];
  std::string pts = !r.tag.empty() ? r.tag : r.rec.bail ? "SLAM" : r.rec.pts > 0 ? commas(r.rec.pts) + " PTS" : "REPLAY";
  ink.text(FN_STEN, 24, x, my, C(r.rec.bail ? 0xff6a4c : Ink::CAB), pts);
  float q = W_ - x;
  for (auto &e : {KeyRow{"Z", "New angles"}, KeyRow{"SPACE", go_}}) {
    q -= ink.width(FN_BODY, 17, e.d);
    ink.text(FN_BODY, 17, q, my, C(Ink::PAPER), e.d);
    q -= 7 + ink.keyW(e.k, 13);
    ink.key(q, my, e.k, 13);
    q -= 20;
  }
  float x0 = x + ink.width(FN_STEN, 24, pts) + 24, x1 = q - 4, z = 29, fw = ink.width(FN_MARK, z, r.rec.title), side = std::max(x0, W_ - x1);
  bool mid = fw < W_ - 2 * side;
  float room = mid ? W_ - 2 * side : x1 - x0;
  if (!r.rec.title.empty()) ink.fit(FN_MARK, z, mid ? W_ * .5f : (x0 + x1) * .5f, my, C(0xfff4d6), r.rec.title, room, 0);
  sheet(GU_TAPE, helpA);
}
