// GRIDLOCK '02 - replays: shots and camera moves
#pragma once
#include <algorithm>
#include <deque>
#include <string>
#include <utility>
#include <vector>

#include "core/math.h"
#include "render/view.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"
#include "skate/skater.h"
#include "replay/recorder.h"

// ---- something worth seeing again -------------------------------------------
enum BeatKind { BT_LEAP, BT_HIT, BT_MISS, BT_SLIDE, BT_BOOM, BT_THROWN, BT_FALL, BT_SPLASH, BT_RIDE };

struct Beat {
  int kind;
  long a, t, b;
  float mag = 0;
  vec3 p;
  int veh = -1, with = -1;
};  // a..b: recorded ticks it lasts, t: the instant that matters; p: where; veh: the vehicle it is about, -1 the player with whatever he rides; with: the other
    // vehicle

struct Moment {
  int id = 0;
  float worth = 0;
  std::string title, tag;
  bool bad = false, trick = false;
  TrickRec rec;
  std::vector<Beat> beat;
  long t1 = 0;
};  // trick: scored by the skateboard's combo, rec says when; tag: what it was worth, in words

// Values planned every few ticks and read back through a cubic B-spline, so camera moves never show a corner.
struct Curve {
  inline static const int STEP = 6;
  double t0 = 0;
  std::vector<vec3> v;
  vec3 k(int i) const { return v[std::max(0, std::min(i, (int)v.size() - 1))]; }
  vec3 at(double t) const;
  void soften(int r, int passes);
};

// Whom the cameras follow: the player and whatever he rides, one vehicle, or a place.
struct Star {
  int veh = -1;
  vec3 at, dir{1, 0, 0};
  float k = 1;
  int sub = -3;
};  // veh: -1 the player, -2 a place; sub: whoever draws the eye away from that place

struct Body {
  vec3 c, v;
  float k, rest;
  int veh;
};  // middle, speed, size (1: a man on a board), height of the middle above the ground at rest, vehicle slot or -1

Body bodyAt(const Star &w, long i);

// Somebody's recorded path, smoothed: middle of the body, direction of travel, ground below and size.
struct Motion {
  Star who;
  Curve body, dir, floor, size, calm;
  double a = 0, b = 0;  // calm: the path as a helicopter would fly it
  void build(double a_, double b_, const Star &w);
  vec3 dirAt(double t) const { return norm(dir.at(t)); }
  float k(double t) const { return size.at(t).x; }
};

enum ShotT {
  SH_LEAD,
  SH_ORBIT,
  SH_KERB,
  SH_DOLLY,
  SH_FOLLOW,
  SH_CRANE,
  SH_LONG,
  SH_HELI,
  SH_TOP,
  SH_NOSE,
  SH_WHEEL,
  SH_CABIN
};  // the last three are bolted to a vehicle

struct Ramp {
  double a, b;
  float s, in = 18, out = 20;
};  // time runs at speed s between two ticks, easing in before and out after

struct Shot {
  ShotT type;
  int who = 0;
  double a, b;
  float speed = 1, side = 1, pace = 1, a0 = 0, a1 = 0, w = 0, fov = 1, tall = 3, dof = 0, shake = 0;
  vec3 fix, dir;
  Curve eye, aim;
  std::vector<Ramp> ramp;
  bool flash = false, whip = false;
  int v = 0;
};

struct Replay {
  bool on = false;
  TrickRec rec;
  std::string tag;
  std::vector<Shot> shots;
  size_t cur = 0;
  double t = 0;
  float shotT = 0, total = 0, jolt = 9, joltK = 1, back = 9;
  int variant = 0, shown = -1;
  Snap snap;
  vec3 eye, at;
  float seed = 0;
  long started = -1;
  bool film = false;  // film: action rather than skate video, so less tape and more lens
  std::vector<Ramp> slow;
  std::deque<Motion> cast;
  std::vector<std::pair<long, float>> bump;
  bool wide = false;
  float worn[12][9] = {};  // worn: how often each move was used on this moment already, so that asking again shows it anew

  // ---- time ----
  static float rate(double q, const std::vector<Ramp> &r, float pace = 1);
  static float playLen(double a, double b, const std::vector<Ramp> &r, float pace = 1);
  float playLen(double a, double b) const { return playLen(a, b, slow); }

  // ---- planning a camera move ----
  static bool bolted(ShotT t) { return t >= SH_NOSE; }
  static void mount(const Shot &s, const VehS &o, vec3 &e, vec3 &a);
  vec3 eyeAt(const Shot &s, double q) const;
  vec3 aimAt(const Shot &s, double q) const;
  vec3 ideal(const Shot &s, double q) const;
  void bake(Shot &s) const;
  static bool boxed(const VehS &o, vec3 e, vec3 p, float pad);
  static bool screened(vec3 e, vec3 p, long i, int self);
  static bool stuck(vec3 e, long i, int self);
  float judge(const Shot &s) const;
  float lens(const Shot &s, double q, vec3 e) const;
  void add(int who, std::vector<ShotT> types, double a, double b, double key, const std::vector<Ramp> &ramp, float pace = 1, bool flash = false);

  // ---- the edit ----
  int actor(double a, double b, const Star &w);
  bool start(const Moment &m, int var = 0);
  static bool jump(long i) { return len(flat(recd.head(i).pos - recd.head(i - 1).pos)) > .7f + len(recd.head(i).vel) / 60; }  // a respawn
  bool editTrick(const TrickRec &tr);
  bool editBeats(const Moment &m);

  bool step(float dt, float &sdt);
  View view();
};
