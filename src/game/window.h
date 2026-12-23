// GRIDLOCK '02 - what the keys mean to the window, pacing, the window itself
#pragma once

#include "platform/app.h"
#include "platform/paint.h"
#include "core/keys.h"

// ---- what the window needs besides the system's part of it, kept apart so that it can be tried without one ----
// Everything that can be held down: places on the keyboard as USB numbers them, 0-127, then shift, control and the two mouse buttons.
enum { SRC_SHIFT = 128, SRC_CTRL, SRC_LEFT, SRC_RIGHT, SRC_N };

struct Held {
  bool on[SRC_N] = {};
  void set(int src, bool d, Input &in);
  void none(Input &in);
};

// The time between two pictures as the game should see it, and how often to show one. The clock is read at odd moments, but pictures appear on the beat of the
// screen, so a step close to a whole number of beats becomes one; what was cut off is paid back little by little, so the game never runs fast or slow. A screen
// with more than 90 beats a second gets a picture on every beat only while the work fits with room to spare: an even 60 looks better than a 120 that stumbles.
struct Pacer {
  double hz = 60, last = 0, owe = 0, flip = 0, off = 0, due = 0;
  int each = 1, good = 0, bad = 0, rest = 0, slip = 0;
  bool loose = false;
  void screen(double h);
  float step(double t);
  void cost(float ms);
  double wait(double t);
  void shown(double a, double b);
};

struct Window {
  Held held;
  Pacer pace;
  bool quit = false, ready = false, grabbed = false, busy = false, menus = true;
  int pw = 1, ph = 1;
  float scale = 1;
  double hidden = 0, touched = 0;  // busy: a picture is being made. hidden: since when nobody sees the window
  void grab(bool on) {
    grabbed = on;
    app::grab(on);
  }
  bool inside(float x, float y, float edge) const;
  void away();
  bool sure(bool byKey);
  void leave();

  static void labels();
  static CGContextRef plate(int N);
  static void icon();
  // Hands everything that has happened since the last picture to the game.
  void pump() {
    for (app::Event e; app::poll(e);) event(e);
  }
  void event(const app::Event &e);
  void place();
  void show();
  void picture();
  void loading(float k);
  void run();
};

inline Window window;
