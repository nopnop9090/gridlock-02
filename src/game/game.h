// GRIDLOCK '02 - the game loop
#pragma once
#include <cmath>
#include <functional>

#include "platform/gl.h"
#include "core/math.h"
#include "core/keys.h"
#include "render/view.h"
#include "game/snapshot.h"
#include "replay/replay.h"

struct Game {
  enum Mode { TITLE, PLAY, REPLAY, PAUSE } mode = TITLE;
  Input in;
  double acc = 0;
  Snap prev, cur, shown;
  float liveTime = 0;
  int variant = 0;
  Moment clip;
  float hour0 = 0, rain0 = 0, wet0 = 0, fog0 = 0;
  Env env0;
  bool again = false;  // the weather to come back to; again: the same moment is shown once more
  void init(const std::function<void(float)> &show = [](float) {});
  void warm(GLuint fb, int pw, int ph, float scale, const std::function<void(float)> &show = [](float) {});
  // A number that is none spreads to everything it touches. A car or a passer-by who has caught one is gone; the player is put back where he was well a moment
  // ago.
  static bool fine(vec3 p) { return fabsf(p.x) + fabsf(p.y) + fabsf(p.z) < 2e4f; }  // false for NaN as well
  void sane();
  void nobodys();
  void tick(bool control);
  void mix();
  float wantRep = 0;
  void startReplay();
  void endReplay();
  void menu(float dt);
  View advance(float dt, bool fixed = false);
  void frame(float dt, GLuint fb, int pw, int ph, float scale);
  void draw(const View &v, float dt, GLuint fb, int pw, int ph, float scale);
};

inline Game game;
