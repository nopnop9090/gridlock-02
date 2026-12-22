// GRIDLOCK '02 - menus, options, title and credits
#pragma once
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "platform/gl.h"
#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/view.h"
#include "game/snapshot.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "ui/ink.h"
#include "ui/key_sheet.h"
#include "ui/tally.h"

struct Front {
  enum Page { HOME, KEYS, OPTIONS, STATS, CHART, DEPOT_, CLINIC_ } page = HOME;
  int sel = 0, opt = 0, tab = GU_FOOT;
  float t = 0, pageT = 0;
  bool quit = false, title = true, direct = false, asked = false;
  Tally tally;  // asked: QUIT in the middle of a game wants a second press. direct: the map was opened from the game and closes back into it
  bool shake = true, invert = false;
  int gain = 2, sky = 0;
  float startHour = 17.1f;  // options
  vec2 mouse{-1, -1};
  bool moved = false, press = false, click = false;
  float wheel = 0;  // from the window, in canvas units
  static float gainOf(int i) {
    static const float g[] = {.5f, .75f, 1, 1.4f, 2};
    return g[i];
  }
  void tick_(float p = 1.6f) { snd.play(SX_CLICK, .30f, 0, p); }
  void point(float x, float y);

  // ---- a flight over the city ----
  struct Leg {
    vec3 e0, e1, a0, a1;
    float fov, hour, len;
  };
  int leg = -1;
  float legT = 0;
  vec3 focus{-33, 0, -1};
  static const std::vector<Leg> &legs();
  View fly(float dt);
  void leave();

  // ---- what the options do ----
  void apply(float dt);
  static int dayPart(float h) {
    h = fmodf(h + 24, 24.f);
    return h < 5 ? 6 : h < 7.5f ? 0 : h < 11 ? 1 : h < 14 ? 2 : h < 17.6f ? 3 : h < 19.6f ? 4 : h < 23 ? 5 : 6;
  }
  void option(int i, int d);
  inline static const int OPT_N = 9;
  std::string optValue(int i) const;

  // ---- handling. Returns what the game should do ----
  enum Act { NOTHING, RESUME };
  struct Spot {
    float x, y, w, h;
    int id;
  };
  std::vector<Spot> spots;  // spots: what the mouse can hit, as drawn last
  std::vector<std::pair<const char *, int>> items() const;
  std::string note(int id) const;
  void go(Page p);
  void openPause();
  void openMap(bool fromGame);
  void enter(Page p);    // the counter of a shop, from the game and back into it
  bool called = false;   // enter() has been called: the game stands still from the next frame on
  int over() const;
  Act steer(Input &in, float dt);
  float valueX = 0;

  // ---- how it looks ----
  static vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
  static void foot(const std::vector<KeyRow> &r);
  void logo(float x, float y, float z, float in);
  void column(float x, float y, float a);
  void header(const char *s, float x, float y);
  void draw(const Snap &s, float dt);
  void keys(float x, float y, float w, float h);
  void options(float x, float y, float w);
  static std::string miles(double m) { return m * 6.2137e-4 < 10 ? fmt("%.2f mi", m * 6.2137e-4) : fmt("%.1f mi", m * 6.2137e-4); }
  std::vector<std::pair<const char *, std::string>> figures() const;
  void summary(float x, float y, float w);
  void stats(float x, float y, float w);

  // ---- the end of the story: names, numbers and what is left, rolling past on the right while the game goes on ----
  void credits(float t);

  void loading(float k, GLuint fb, int pw, int ph);

  // ---- everything flat, once per frame ----
  void paint(bool play, bool tape, const Snap &s, const View &v, float dt, GLuint fb, int pw, int ph);
};

inline Front front;
