// GRIDLOCK '02 - reading and writing the file
#include "save/saves.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <thread>

#include "platform/system.h"
#include "core/math.h"
#include "core/random.h"
#include "render/view.h"
#include "ui/dash.h"
#include "missions/cast.h"
#include "missions/missions.h"
#include "ui/ink.h"
#include "ui/ink_draw.h"
#include "ui/hud.h"
#include "ui/hud_tricks.h"
#include "save/save_data.h"

std::string Saves::text(SaveData d) {
  SaveOut o;
  o.s = fmt("GRIDLOCK 02 SAVE %d\n# Written by the game while it runs. Lines it does not know are skipped; without this file it starts from the beginning.\n",
            VERSION);
  d.each(o);
  return o.s + "end\n";
}

// False when this is no save at all.
bool Saves::parse(const std::string &s, SaveData &d) {
  int known = 0;
  bool end = false;
  for (size_t i = s.compare(0, 3, "\xef\xbb\xbf") ? 0 : 3; i < s.size() && !end;) {
    const size_t e = s.find_first_of("\r\n", i);
    const bool cut = e == std::string::npos;
    const std::string l = s.substr(i, cut ? e : e - i);
    i = cut ? s.size() : e + 1;
    const size_t a = l.find_first_not_of(" \t");
    if (a == std::string::npos || l[a] == '#') continue;
    const size_t b = std::min(l.size(), l.find_first_of(" \t", a));
    SaveIn in{l.substr(a, b - a), l.c_str() + b};
    if (in.key == "end")
      end = true;
    else if (!cut) {
      d.each(in);
      known += in.hit;
    }
  }  // a last line without an end may be half a number
  d.mend();
  return known >= 3;
}

// At the start: looks for a game to go on with and takes over its options. A file that is no save is put aside, and of one that does not come back word for
// word (damaged, edited, from another version) there is a copy.
void Saves::open(const std::string &d) {
  off = false;
  dir = d;
  held = SaveData();
  const std::string f = dir + "/save.txt", aside = dir + "/save.bad.txt";
  std::string s;
  if (const sys::Look got = dir.empty() ? sys::NOTHING : sys::read(f, s, 1 << 18)) {
    const bool ok = got == sys::READ;
    SaveData q;
    const bool blank = ok && s.find_first_not_of(" \t\r\n") == std::string::npos;
    if (!ok || (!blank && !parse(s, q)))
      sys::move(f, aside);
    else if (!blank) {
      held = q;
      if (text(q) != s) sys::write(dir, "save.bad.txt", s);
    }
  }
  ours = !held.begun();
  on = lost = told = false;
  due = -1;
  t = 0;
  last = text(held);
  lastIdle.clear();
  options();
}

void Saves::resume() {
  apply(held);
  start(true);
}

void Saves::start(bool o) {
  on = true;
  ours = o;
  seen = marks();
  hour = -1;
  due = -1;
  t = 0;
}

// Hands a new text to the pen unless nothing has changed; false while the pen is still busy. Time that passes is no change.
bool Saves::put(bool loud_) {
  if (busy) return false;
  const SaveData d = take();
  SaveData i = d;
  i.secs = 0;
  i.hour = 0;
  const std::string s = text(d), idle = text(i);
  if (s == last || (!loud_ && idle == lastIdle)) return true;
  if (pen.joinable()) pen.join();
  last = s;
  lastIdle = idle;
  loud = loud_;
  held = d;
  ours = busy = true;
  writes++;
  pen = std::thread([this, s, to = dir] {
    result = sys::write(to, "save.txt", s) ? 1 : 2;
    busy = false;
  });
  return true;
}

// Once a picture while he plays: anything worth telling is written half a second later, the rest once a minute.
void Saves::step(float dt) {
  if (off) return;
  if (!on) start(ours);
  markT += dt;
  if (const int r = result.exchange(0)) {
    lost = r == 2;
    if (!lost) {
      if (loud) markT = 0;
    } else {
      last.clear();
      lastIdle.clear();
      if (!told) gDash.say("NOT SAVED", "Your progress is not being kept.", 0xff5a4a, 6);
      told = true;
    }
  }
  const float h = hour < 0 ? 0 : fabsf(gEnv.hour - hour);
  hour = gEnv.hour;
  if (const auto m = marks(); m != seen || (h > .5f && h < 23.5f)) {
    seen = m;
    due = .5f;
  }
  if (due > 0) {
    if ((due -= dt) <= 0) due = put(true) ? -1 : .05f;
  } else if ((t += dt) > 60)
    t = put(false) ? 0 : 59;
}

// The last word, on every way out. A new game that has hardly begun leaves the old one alone.
void Saves::quit() {
  if (off) return;
  if (pen.joinable()) pen.join();
  if (result.exchange(0) == 2) last.clear();
  SaveData d = held;
  if (on && (ours || take().secs > 60)) d = take();
  keep(d);
  const std::string s = text(d);
  if (s != last && sys::write(dir, "save.txt", s)) last = s;
  off = true;
}

// ---- what the player sees of it ---------------------------------------------
std::string Saves::line(const SaveData &d) {
  int m = 0;
  while (m < DEF_N && d.jobs >> m & 1) m++;
  const int s = (int)d.secs, n = __builtin_popcountll(d.jobs);
  return (m == DEF_N ? std::string("All jobs done") : fmt("Job %d of %d: ", n + 1, DEF_N) + DEF[m].name) + ",  $" + commas(d.cash) +
         (s < 3600 ? fmt(",  %d min", std::max(1, s / 60)) : fmt(",  %d h %d min", s / 3600, s / 60 % 60));
}

void Saves::mark() const {  // a small tape under the bars at the upper right
  if (markT > 1.9f || missions.talking()) return;
  Ink::Dim d(ink, .85f * sat(markT * 6) * sat((1.9f - markT) * 2.5f));
  const float x = ink.W - 28, y = hud.cornerY + 14, w = ink.width(FN_CAPS, 12.5f, "SAVED", .06f);
  Ink::Fx f = Hud::ol(1.8f);
  f.track = .06f;
  ink.text(FN_CAPS, 12.5f, x, y, Ink::C(Ink::PAPER), "SAVED", 1, f);
  ink.icon(IC_TAPE, x - w - 14, y, 16, Ink::C(Ink::PAPER), Hud::ol(1.6f));
  hud.take(x - w - 24, y - 9, w + 24, 18);
}
