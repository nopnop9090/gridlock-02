#include "platform/app.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <vector>

#include "platform/gl.h"
#include "platform/system.h"

#if defined(_WIN32)
// Laptops with two graphics chips give a game the fast one when they see these.
extern "C" {
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif

namespace app {
static SDL_Window *win = nullptr;
static SDL_GLContext ctx = nullptr;
static bool grabbed = false, polling = false;
static double turned = -1;  // when a change to or from full screen began, -1: none on the way
static std::function<void()> redraw;

static bool SDLCALL watch(void *, SDL_Event *e) {
  if (e->type == SDL_EVENT_WINDOW_EXPOSED && polling && redraw && SDL_IsMainThread()) redraw();
  return true;
}

void open(const char *title, int minW, int minH, bool hidden) {
  SDL_SetAppMetadata(title, "2.0", "gridlock02");
  SDL_SetHint(SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "0");
  SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, hidden ? "1" : "0");
  SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "0");  // a click that only brings the window back does nothing else
  if (!SDL_Init(SDL_INIT_VIDEO)) sys::fatal(std::string("The window system cannot be reached: ") + SDL_GetError());
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);  // the game draws into pictures of its own; the shaders write finished sRGB values, so nothing may convert them
  SDL_Rect r = {0, 0, 1280, 800};
  const SDL_DisplayID d = SDL_GetPrimaryDisplay();
  SDL_GetDisplayUsableBounds(d, &r);
  float k = 1;  // where the system counts in pixels a dense screen needs a larger window
#if !defined(__APPLE__)
  k = std::max(1.f, SDL_GetDisplayContentScale(d));
#endif
  const double w = std::min(1440. * k, r.w * .92), h = std::min(w * .5625, r.h * .9);
  win = SDL_CreateWindow(title, (int)(h / .5625), (int)h,
                         SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (hidden ? SDL_WINDOW_HIDDEN : 0));
  ctx = win ? SDL_GL_CreateContext(win) : nullptr;
  const char *lost = ctx ? gl::load([](const char *n) { return (void *)SDL_GL_GetProcAddress(n); }) : nullptr;
  if (!ctx || lost)
    sys::fatal(std::string("This game needs OpenGL 4.1, which this computer does not offer.\nA newer graphics driver may help.\n\n(") +
               (lost ? std::string("missing: ") + lost : std::string(SDL_GetError())) + ")");
  SDL_SetWindowMinimumSize(win, (int)(minW * k), (int)(minH * k));
  SDL_SetWindowPosition(win, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
  SDL_GL_SetSwapInterval(hidden ? 0 : 1);
  if (!hidden) raise();
  SDL_AddEventWatch(watch, nullptr);
}
void close() {
  if (!win) return;
  SDL_RemoveEventWatch(watch, nullptr);
  grab(false);
  if (ctx) SDL_GL_DestroyContext(ctx);
  SDL_DestroyWindow(win);
  ctx = nullptr;
  win = nullptr;
  SDL_Quit();
}

// Keys held down that make another one the system's business.
static bool system(SDL_Keymod m) {
#if defined(__APPLE__)
  return (m & SDL_KMOD_GUI) != 0;
#else
  return (m & (SDL_KMOD_GUI | SDL_KMOD_LALT)) != 0;
#endif
}
static bool wantsFull(const SDL_KeyboardEvent &k) {
  if (k.repeat) return false;
  if (k.scancode == SDL_SCANCODE_F11) return true;
#if defined(__APPLE__)
  return (k.mod & SDL_KMOD_GUI) && k.key == SDLK_F;
#else
  return (k.mod & SDL_KMOD_ALT) && k.scancode == SDL_SCANCODE_RETURN;
#endif
}
static SDL_Keymod held = SDL_KMOD_NONE;  // as of the event being read; the system's own answer may be ahead of it when a picture took long
static double asked = -1;                  // when a shortcut last wanted to close the window, -1 once a key was let go since
static bool take(const SDL_Event &s, Event &e) {
  switch (s.type) {
    case SDL_EVENT_QUIT:
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
      e.what = CLOSE;
      e.byKey = system(held);
      if (!e.byKey) return true;
      if (asked >= 0 && sys::now() - asked < 2) return false;  // ALT F4 held a moment too long asks again and again
      asked = sys::now();
      return true;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP: {
      const SDL_KeyboardEvent &k = s.key;
      const SDL_Scancode c = k.scancode;
      held = k.mod;
      if (!k.down) asked = -1;
      if (asked >= 0) asked = sys::now();
      if (c >= SDL_SCANCODE_LCTRL && c <= SDL_SCANCODE_RGUI) {
        e.what = MODS;
        e.shift = (held & SDL_KMOD_SHIFT) != 0;
        e.ctrl = (held & SDL_KMOD_CTRL) != 0;
        return true;
      }
      if (k.down && wantsFull(k)) {
        setFull(!full());
        return false;
      }
      e.what = k.down ? KEY_DOWN : KEY_UP;
      e.code = (int)c;
      e.again = k.repeat;
      e.cmd = system(k.mod);
      return true;
    }
    case SDL_EVENT_MOUSE_MOTION:
      e.what = MOVED;
      e.x = s.motion.x;
      e.y = s.motion.y;
      e.dx = s.motion.xrel;
      e.dy = s.motion.yrel;
      return true;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
      if (s.button.button != SDL_BUTTON_LEFT && s.button.button != SDL_BUTTON_RIGHT) return false;
      e.what = s.button.button == SDL_BUTTON_LEFT ? (s.button.down ? LEFT_DOWN : LEFT_UP) : s.button.down ? RIGHT_DOWN : RIGHT_UP;
      e.x = s.button.x;
      e.y = s.button.y;
      return true;
    case SDL_EVENT_MOUSE_WHEEL:
      e.what = WHEEL;
      e.x = s.wheel.mouse_x;
      e.y = s.wheel.mouse_y;
      e.dy = s.wheel.y;
      return true;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
      held = SDL_KMOD_NONE;
      e.what = AWAY;
      return true;
    case SDL_EVENT_KEYMAP_CHANGED:
      e.what = LAYOUT;
      return true;
    case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
    case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
      turned = -1;
      return false;
  }
  return false;
}
bool poll(Event &e) {
  SDL_Event s;
  for (;;) {
    polling = true;
    const bool any = SDL_PollEvent(&s);
    polling = false;
    if (!any) return false;
    e = Event();
    if (take(s, e)) return true;
  }
}

void swap() { SDL_GL_SwapWindow(win); }
bool active() { return (SDL_GetWindowFlags(win) & SDL_WINDOW_INPUT_FOCUS) != 0; }
bool seen() { return !(SDL_GetWindowFlags(win) & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED)); }
bool full() { return (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN) != 0; }
void setFull(bool on) {
  turned = sys::now();
  if (!SDL_SetWindowFullscreen(win, on)) turned = -1;
}
bool turning() { return turned >= 0 && sys::now() - turned < 2; }
void grab(bool on) {
  if (on == grabbed) return;
  grabbed = on;
  SDL_SetWindowRelativeMouseMode(win, on);
}
void pointer(float &x, float &y) {
  int wx = 0, wy = 0;
  if (SDL_GetMouseFocus() == win) {
    SDL_GetMouseState(&x, &y);
    return;
  }
  SDL_GetGlobalMouseState(&x, &y);
  SDL_GetWindowPosition(win, &wx, &wy);
  x -= wx;
  y -= wy;
}
void size(float &w, float &h) {
  int a = 1, b = 1;
  SDL_GetWindowSize(win, &a, &b);
  w = (float)std::max(1, a);
  h = (float)std::max(1, b);
}
void pixels(int &w, int &h) {
  SDL_GetWindowSizeInPixels(win, &w, &h);
  w = std::max(1, w);
  h = std::max(1, h);
}
double beat() {
  const SDL_DisplayMode *m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(win));
  return m ? m->refresh_rate : 0;
}
char keycap(int code) {
  const SDL_Keycode k = SDL_GetKeyFromScancode((SDL_Scancode)code, SDL_KMOD_NONE, false);
  if (k >= 'a' && k <= 'z') return (char)(k - 32);
  return k > 32 && k < 127 ? (char)k : 0;
}
void raise() { SDL_RaiseWindow(win); }
void icon(const uint8_t *px, int n) {
#if defined(__APPLE__)
  const int to = n;
#else
  const int to = 128;  // more than any title bar shows, and small enough for every X server
#endif
  std::vector<uint8_t> q((size_t)to * to * 4);
  const int k = n / to;
  for (int y = 0; y < to; y++)
    for (int x = 0; x < to; x++) {
      int s[4] = {};
      for (int j = 0; j < k * k; j++)
        for (int c = 0; c < 4; c++) s[c] += px[((size_t)(y * k + j / k) * n + x * k + j % k) * 4 + c];
      uint8_t *o = &q[((size_t)y * to + x) * 4];
      for (int c = 0; c < 3; c++) o[c] = (uint8_t)(s[3] ? std::min(255, s[c] * 255 / s[3]) : 0);
      o[3] = (uint8_t)(s[3] / (k * k));
    }
  if (SDL_Surface *f = SDL_CreateSurfaceFrom(to, to, SDL_PIXELFORMAT_RGBA32, q.data(), to * 4)) {
    SDL_SetWindowIcon(win, f);
    SDL_DestroySurface(f);
  }
}
void onRedraw(std::function<void()> f) { redraw = std::move(f); }
}  // namespace app
