// GRIDLOCK '02 - what is kept
// What a player would hate to lose, in one small text file a person can
// read. The text is put together between two pictures, which takes
// microseconds, and a thread of its own takes it to the disk: first
// under another name, then moved into place, so that there is always a
// whole one. Whatever a file says, every number is brought back into its
// range on the way in, and what makes no sense is left out.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "vehicles/specs.h"
#include "game/snapshot.h"
#include "places/where.h"
#include "missions/missions.h"
#include "missions/side_jobs.h"
#include "ui/hud.h"

struct SaveData {
  uint64_t jobs = 0, guns = 1, kept = 0, tapes = 0, jumps = 0, races = 0, spots = 0, list = 0, known = 0;
  long cash = 40, earned = 0, score = 0, combo = 0;  // sets of small numbers, a bit for each. list: what Lorraine still wants; known: lessons he needs no more
  int weapon = 0, ammo[WP_N] = {}, mag[WP_N] = {}, up[WP_N] = {}, pick = 0, bought = 0, stolen = 0, crashes = 0, wrecks = 0, busts = 0, wipes = 0, told[Hud::L_N] = {}, coach[3] = {};
  std::vector<std::pair<int, unsigned>> rides;
  std::vector<std::string>
      skated;  // rides: kind and colour of what is his; skated: rails and ledges that have counted as new; coach: how far the first steps on the board are
  float armor = 0, hour = 17.1f, lap = 0, air = 0, top = 0, pin[2] = {};
  double secs = 0, way[4] = {};
  bool gone = false, asked = false, pinned = false;  // gone: the Vesper at the barricade has been taken; asked: Murray has rung about his cars
  bool music = true, shake = true, invert = false, mute = false;
  int gain = 2, sky = 0, view[2] = {};  // the options, which outlive a game. mute: car radios stay off; view: the cameras
  // zombie time
  int xp = 0, kits = 0, nights = 0, books[6] = {}, every = 3, length = 1, gore = 2;  // books: see Progress
  float ill = 0, next = -1;
  bool lived = false, worn = false;
  bool begun() const { return jobs || secs >= 1; }
  // Every line of the file: written, read and compared through this one list, what matters most first.
  template <class V>
  void each(V &v) {
    v.set("jobs", jobs, DEF_N);
    v.num("cash", cash, 0, 999999999);
    v.num("seconds", secs, 0, 1e9);
    v.cars("rides", rides);
    v.num("ride", pick, 0, 31);
    v.num("murray", bought, 0, STOCK_N);
    v.num("vesper_gone", gone, 0, 1);
    v.num("murray_rang", asked, 0, 1);
    v.set("guns", guns, WP_N);
    v.set("bought_guns", kept, WP_N);
    v.row("ammo", ammo, WP_N, 0, 9999);
    v.row("loaded", mag, WP_N, 0, 999);
    v.row("upgrades", up, WP_N, 0, 63);
    v.num("weapon", weapon, 0, WP_N - 1);
    v.num("armor", armor, 0, 1);
    v.set("tapes", tapes, TAPE_N);
    v.set("jumps", jumps, JUMP_N);
    v.set("races", races, RACE_N);
    v.set("spots", spots, SPOT_N);
    v.num("lap", lap, 0, 3600);
    v.set("wanted", list, VK_N);
    v.num("hour", hour, 0, 23.999);
    v.num("score", score, 0, 1e12);
    v.num("combo", combo, 0, 1e12);
    v.num("earned", earned, 0, 1e12);
    v.row("meters", way, 4, 0, 1e10);
    v.num("air", air, 0, 999);
    v.num("top", top, 0, 999);
    v.num("stolen", stolen, 0, 9999999);
    v.num("crashes", crashes, 0, 9999999);
    v.num("wrecks", wrecks, 0, 9999999);
    v.num("busted", busts, 0, 9999999);
    v.num("wiped_out", wipes, 0, 9999999);
    v.names("skated", skated);
    v.set("lessons", known, Hud::L_N);
    v.row("told", told, Hud::L_N, 0, 9);
    v.row("coach", coach, 3, 0, 99);
    v.num("xp", xp, 0, 999999);
    v.num("nights", nights, 0, 99999);
    v.row("night_books", books, 6, 0, 9999999);
    v.num("medkits", kits, 0, 3);
    v.num("infection", ill, 0, 1);
    v.num("next_night", next, -1, 3600);
    v.num("lived_a_night", lived, 0, 1);
    v.num("worn", worn, 0, 1);
    v.num("night_every", every, 0, 7);
    v.num("night_length", length, 0, 4);
    v.num("gore", gore, 0, 2);
    v.num("pinned", pinned, 0, 1);
    v.row("pin", pin, 2, -9999, 9999);
    v.num("music", music, 0, 1);
    v.num("shake", shake, 0, 1);
    v.num("invert", invert, 0, 1);
    v.num("mouse", gain, 0, 4);
    v.num("weather", sky, 0, 3);
    v.num("radio_off", mute, 0, 1);
    v.row("camera", view, 2, 0, 2);
  }
  void mend();
};

struct SaveOut {
  std::string s;
  void put(const char *k, const std::string &v);
  static std::string say(double v) { return fmt(v == floor(v) && fabs(v) < 1e15 ? "%.0f" : "%.7g", v); }
  static std::string say(float v) { return fmt("%.6g", v); }
  static std::string say(long v) { return std::to_string(v); }
  static std::string say(int v) { return std::to_string(v); }
  static std::string say(bool v) { return v ? "1" : "0"; }
  void set(const char *k, uint64_t &v, int n);
  template <class T>
  void num(const char *k, T &v, double, double) {
    put(k, " " + say(v));
  }
  template <class T>
  void row(const char *k, T *v, int n, double, double) {
    std::string o;
    for (int i = 0; i < n; i++) o += " " + say(v[i]);
    put(k, o);
  }
  void cars(const char *k, std::vector<std::pair<int, unsigned>> &v);
  void names(const char *k, std::vector<std::string> &v) {
    for (auto &q : v) put(k, " " + q);
  }
};

// One line of the file. Only the field with its name looks at it.
struct SaveIn {
  std::string key;
  const char *p;
  bool hit = false;
  bool mine(const char *k) { return key == k && (hit = true); }
  bool next(double &v);
  void set(const char *k, uint64_t &v, int n);
  template <class T>
  static T into(double q, double lo, double hi) {  // a long has only 32 bits on Windows
    return (T)std::max(lo, std::min(std::min(hi, (double)std::numeric_limits<T>::max()), q));
  }
  template <class T>
  void num(const char *k, T &v, double lo, double hi) {
    double q;
    if (mine(k) && next(q)) v = into<T>(q, lo, hi);
  }
  template <class T>
  void row(const char *k, T *v, int n, double lo, double hi) {
    if (!mine(k)) return;
    double q;
    for (int i = 0; i < n && next(q); i++) v[i] = into<T>(q, lo, hi);
  }
  void cars(const char *k, std::vector<std::pair<int, unsigned>> &v);
  void names(const char *k, std::vector<std::string> &v);
};
