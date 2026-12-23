// GRIDLOCK '02 - what the keys mean to the window, pacing, the window itself
#include "game/window.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <utility>

#include "platform/app.h"
#include "platform/gl.h"
#include "platform/paint.h"
#include "platform/system.h"
#include "core/math.h"
#include "core/keys.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "render/paint.h"
#include "world/world.h"
#include "audio/audio.h"
#include "audio/ears.h"
#include "ui/ink.h"
#include "ui/ink_draw.h"
#include "save/saves.h"
#include "ui/front.h"
#include "game/game.h"

// ---- what the window needs besides the system's part of it, kept apart so that it can be tried without one ----
static int mapKey(int code) {
  static const std::pair<int, int> k[] = {
      {26, K_UP},     {82, K_UP},    {22, K_DOWN},   {81, K_DOWN},  {4, K_LEFT},   {80, K_LEFT},  {7, K_RIGHT},   {79, K_RIGHT}, {44, K_OLLIE},
      {13, K_KICK},   {14, K_HEEL},  {15, K_SHOVE},  {24, K_TRE},   {12, K_HARD},  {18, K_IMP},   {17, K_INDY},   {16, K_METHOD}, {29, K_REPLAY},
      {6, K_CAM},     {21, K_RESET}, {5, K_MUSIC},   {19, K_PAUSE}, {41, K_PAUSE}, {43, K_HELP},  {9, K_ENTER},   {10, K_BOARD}, {11, K_HORN},
      {8, K_ACT},     {20, K_Q},     {27, K_X},      {25, K_V},     {23, K_T},     {30, K_1},     {31, K_2},      {32, K_3},     {33, K_4},
      {34, K_5}, {35, K_6}, {36, K_7}, {37, K_8}, {38, K_MEDKIT}, {39, K_0}, {28, K_NIGHT}, {54, K_THROW},      {40, K_OK},    {88, K_OK},     {SRC_SHIFT, K_MANUAL},
      {SRC_CTRL, K_FIRE}, {SRC_LEFT, K_FIRE}, {SRC_RIGHT, K_AIM}};
  for (auto &q : k)
    if (q.first == code) return q.second;
  return -1;
}

// An action stays down as long as one of its sources is: letting go of the mouse does not stop the fire that CTRL holds.
void Held::set(int src, bool d, Input &in) {
  if (src < 0 || src >= SRC_N || on[src] == d) return;
  on[src] = d;
  const int k = mapKey(src);
  if (d) in.any = true;
  if (k < 0) return;
  bool any = false;
  for (int i = 0; i < SRC_N && !any; i++) any = on[i] && mapKey(i) == k;
  if (any && !in.down[k]) in.hit[k] = true;
  in.down[k] = any;
}

void Held::none(Input &in) {
  memset(on, 0, sizeof on);
  memset(in.down, 0, sizeof in.down);
  memset(in.hit, 0, sizeof in.hit);
  in.mx = in.my = 0;
}

void Pacer::screen(double h) {
  if (!(h >= 24 && h <= 500)) h = 60;
  if (fabs(h - hz) < .5) return;
  hz = h;
  each = h > 90 ? 2 : 1;
  good = bad = rest = 0;
  owe = 0;
}

float Pacer::step(double t) {
  double dt = last > 0 ? std::max(0., t - last) : 1 / hz;
  last = t;
  if (dt > .05) {
    owe = 0;
    return .05f;
  }
  const double P = 1 / hz, n = std::max(1., floor(dt / P + .5));
  off += (fabs(dt - n * P) / P - off) * .03;
  if (off > .22) return (float)dt;  // off: how far from the beat it usually is; a machine that keeps no beat gets the plain time
  owe += dt - n * P;
  if (fabs(owe) > 2 * P) {
    owe -= dt - n * P;
    return (float)dt;
  }
  const double fix = clampf((float)(owe * .05), (float)(-.05 * P), (float)(.05 * P));
  owe -= fix;
  return (float)(n * P + fix);
}

// ms: what the slower of processor and graphics needed for the picture.
void Pacer::cost(float ms) {
  if (hz <= 90) return;
  if (rest > 0) rest--;
  const double P = 1000 / hz;
  if (each == 1) {
    bad = ms > .95 * P ? bad + 3 : std::max(0, bad - 1);
    if (bad > 60) {
      each = 2;
      bad = good = 0;
      rest = 1800;
    }
  } else {
    good = ms < .7 * P ? good + 1 : 0;
    if (good > 120 && rest <= 0) {
      each = 1;
      good = bad = 0;
    }
  }
}

// Seconds to hold a finished picture back so that it goes out on the right beat. Whether handing it over waits for the screen differs from system to system:
// if it does, flip tells where the beat is, and if not, an even distance to the last one has to do; the hair less lets a delay that crept in wear off.
double Pacer::wait(double t) {
  double e = (each > 1 || loose) && flip > 0 ? std::max(flip + (each - .45) / hz, due + (each - .002) / hz) : t;
  if (e < t || e - t > .1) e = t;
  due = e;
  return e - t;
}

// The picture was handed over from a to b. For a window that nobody sees, and on some systems always, the program is not held up then: it would draw hundreds
// a second and empty the battery. Half a second of that and the clock keeps the beat, until the screen does again.
void Pacer::shown(double a, double b) {
  if (loose) {
    slip = b - a > .0015 ? slip + 1 : 0;
    if (slip > 10) {
      loose = false;
      slip = 0;
    }
  } else {
    slip = b - flip < .7 / hz ? slip + 1 : std::max(0, slip - 1);
    if (slip > 30) {
      loose = true;
      slip = 0;
    }
  }
  flip = b;
}

bool Window::inside(float x, float y, float edge) const {
  float w, h;
  app::size(w, h);
  return x >= edge && y >= 0 && x < w - edge && y < h - edge;
}

// The player has gone elsewhere: nothing stays pressed, the pointer is free and the street waits.
void Window::away() {
  held.none(game.in);
  front.press = false;
  if (app::turning()) return;
  grab(false);
  if (ready && game.mode == Game::PLAY) {
    game.mode = Game::PAUSE;
    front.openPause();
  }
}

// The gas is W and ALT or CMD lies next to the handbrake: a shortcut that would end the game in the middle of it is asked for twice. The mouse and a logout
// are taken at their word.
bool Window::sure(bool byKey) {
  if (!ready || (game.mode != Game::PLAY && game.mode != Game::REPLAY) || !byKey) return true;
  if (game.mode == Game::REPLAY) game.endReplay();
  away();
  front.sel = (int)front.items().size() - 1;
  front.asked = true;
  return false;
}

void Window::leave() {
  static bool done = false;
  if (done) return;
  done = true;
  saves.quit();
  snd.stop();
  W.shut();
  app::close();
}

// Keys are taken by their place, so W A S D lie under the same fingers on every keyboard. What is printed on them differs: the system is asked, and the
// keycaps on the screen say Z Q S D in Paris. Letters the game has no type for stay as they are.
void Window::labels() {
  for (int i = 0; i < 26; i++) {
    const char c = app::keycap(4 + i);
    ink.label[i] = c ? c : (char)('A' + i);
  }
  if (const char c = app::keycap(54)) ink.label[26] = c;
}

// The picture in the task bar or the Dock: a cab-yellow plate with the name on it.
CGContextRef Window::plate(int N) {  // N: 512
  CGContextRef g = CGBitmapContextCreateRGBA(nullptr, N, N);
  Paint p{g, (float)N, (float)N};
  const CGRect r = CGRectMake(50, 50, 412, 412);
  CGContextSaveGState(g);
  CGContextSetShadow(g, CGSizeMake(0, -8), 14);
  p.col(rgb(0xfbb51c));
  CGContextAddRoundedRect(g, r, 92, 92);
  CGContextFillPath(g);
  CGContextRestoreGState(g);
  CGContextAddRoundedRect(g, r, 92, 92);
  CGContextClip(g);
  for (int i = 0; i < 18; i++)
    for (int j = 0; j < 2; j++) p.fill((i + j) % 2 ? 0xf7f0de : 0x14131a, 50 + i * 23.f, 92 + j * 23.f, 23.5f, 23.5f);
  p.text("GRID", F_IMPACT, 196, 256, 366, 0x14131a, 344);
  p.text("LOCK", F_IMPACT, 196, 256, 218, 0x14131a, 344);
  p.disc(0xe5361f, 386, 122, 84, 76);
  p.text("'02", F_MARK, 134, 382, 124, 0xffffff, 136, 0, 0x14131a, 13, .12f);
  return g;
}

void Window::icon() {
  CGContextRef g = plate(512);
  app::icon(CGBitmapContextGetData(g), 512);
  CGContextRelease(g);
}

void Window::event(const app::Event &e) {
  using namespace app;
  if (e.what == CLOSE) {
    quit |= sure(e.byKey);
    return;
  }
  if (e.what == AWAY) {
    away();
    return;
  }
  if (e.what == LAYOUT) {
    labels();
    return;
  }
  touched = sys::now();
  if (!ready) return;
  Input &in = game.in;
  const bool known = e.code > 0 && e.code < SRC_SHIFT;
  if (e.what == KEY_DOWN) {
    if (known && !e.again && !e.cmd) held.set(e.code, true, in);
    return;
  }
  if (e.what == KEY_UP) {
    if (known) held.set(e.code, false, in);
    return;
  }
  if (e.what == MODS) {
    held.set(SRC_SHIFT, e.shift, in);
    held.set(SRC_CTRL, e.ctrl, in);
    return;
  }
  if (e.what == LEFT_UP) held.set(SRC_LEFT, false, in);
  if (e.what == RIGHT_UP) held.set(SRC_RIGHT, false, in);
  if (e.what == MOVED && grabbed) {
    in.mx += e.dx;
    in.my += e.dy;
    return;
  }
  if (!active()) return;
  if (game.mode == Game::TITLE || game.mode == Game::PAUSE) {
    float w, h;
    size(w, h);
    if (e.what == WHEEL)
      front.wheel += e.dy;
    else
      front.point(e.x / w, e.y / h);
    if (e.what == LEFT_DOWN) front.press = inside(e.x, e.y, 0);
    if (e.what == LEFT_UP) {
      front.click = front.press;
      front.press = false;
    }
    return;
  }  // the menus and the map follow the pointer
  if (e.what == LEFT_DOWN && !grabbed) {
    if (game.mode == Game::PLAY && inside(e.x, e.y, full() ? 0.f : 6.f)) grab(true);
  } else if (e.what == LEFT_DOWN)
    held.set(SRC_LEFT, true, in);
  if (e.what == RIGHT_DOWN && grabbed) held.set(SRC_RIGHT, true, in);
  if (e.what == WHEEL && grabbed && e.dy != 0) in.hit[e.dy > 0 ? K_PREV : K_NEXT] = true;
}  // the first click only takes hold of the mouse; the rim is for changing the window's size

// Follows the size of the window, the sharpness of its screen and the screen's beat.
void Window::place() {
  static double looked = -9;
  int w, h;
  app::pixels(w, h);
  if (w == pw && h == ph && sys::now() - looked < 1) return;
  looked = sys::now();
  pw = w;
  ph = h;
  scale = std::min(1.f, 1700.f / pw);
  pace.screen(app::beat());
  R.budget = (float)std::min(13.5, 1000 / pace.hz * (pace.hz > 90 ? 1.62 : .82));
}

void Window::show() {
  double t = sys::now();
  const double due = t + pace.wait(t);
  if (due > t) {
    glFlush();
    if (t = sys::now(); t < due) sys::nap(due - t);
    t = sys::now();
  }
  app::swap();
  pace.shown(t, sys::now());
}  // the graphics chip gets its work before the wait, so that the picture is finished when its turn comes

void Window::picture() {
  if (busy || !ready) return;
  busy = true;
  const double t0 = sys::now();
  const float dt = pace.step(t0);
  place();
  game.frame(dt, 0, pw, ph, scale * R.scale);
  pace.cost(std::max((float)(sys::now() - t0) * 1000, R.gpuMs));
  show();
  busy = false;
}

void Window::loading(float k) {
  pump();
  place();
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  front.loading(k, 0, pw, ph);
  app::swap();
  if (quit) {
    leave();
    exit(0);
  }
}

void Window::run() {
  app::open("Gridlock '02", 640, 360);
  icon();
  labels();
  saves.open(sys::saveFolder());
  game.init([this](float k) { loading(k); });
  game.warm(0, pw, ph, scale, [this](float k) { loading(.95f + .05f * k); });
  game.in = Input();
  held.none(game.in);
  ready = true;
  picture();
  snd.start();
  app::onRedraw([this] { picture(); });  // while the window is being resized the system may not come back to the loop below
  while (!quit && !front.quit) {
    pump();
    const bool m0 = menus;
    menus = game.mode == Game::TITLE || game.mode == Game::PAUSE;
    if (menus)
      grab(false);
    else if (m0) {
      front.press = false;
      float x, y;
      app::pointer(x, y);
      if (app::active() && inside(x, y, 0)) grab(true);
    }  // back in the street the mouse looks around again
    const bool here = app::active(), see = app::seen();
    ears.away = !here || (hidden > 0 && sys::now() - hidden > 1);
    if (!here) away();
    R.dozing = !see || !here ||
               (game.mode == Game::PAUSE &&
                sys::now() - touched >
                    15);  // in the background and behind a locked screen there is no sound, and a menu that nobody touches needs no sixty pictures a second
    if (see) {
      hidden = 0;
      if (R.dozing) sys::nap(.04);
      picture();
    } else {
      const double t = sys::now();
      if (hidden == 0) hidden = t;
      if (t - hidden > 1) away();
      sys::nap(.05);
      static int n = 0;
      if (++n % 10 == 0) picture();
    }  // nobody can see the window: two pictures a second keep the title in step
  }
  leave();
}
