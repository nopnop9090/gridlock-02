// The window and what comes in through it, the same on every system (SDL underneath). It knows nothing of the game: what a key or a click means is decided by
// whoever takes the events.
#pragma once
#include <cstdint>
#include <functional>
#include <string>

// The program itself; main() or its cousin on Windows calls it.
int gridlock(int argc, char **argv);

namespace app {
enum What {
  KEY_DOWN,  // code: the key's place, as USB keyboards number it (4 is where A lies on an American one). again: it repeats by being held. cmd: together with
             // a key that makes it the system's business
  KEY_UP,
  MODS,  // shift, ctrl: whether they are down now
  MOVED,
  LEFT_DOWN,
  LEFT_UP,
  RIGHT_DOWN,
  RIGHT_UP,
  WHEEL,    // dy: up is positive
  CLOSE,    // the player wants out. byKey: by a shortcut, which may have been a slip of the finger
  AWAY,     // he has gone to another window
  LAYOUT,   // another keyboard layout
  OTHER
};
struct Event {
  What what = OTHER;
  int code = 0;
  bool again = false, cmd = false, shift = false, ctrl = false, byKey = false;
  float x = 0, y = 0, dx = 0, dy = 0;  // points from the window's upper left corner; travel
};

void open(const char *title, int minW, int minH, bool hidden = false);  // ends the program with a message when there is no OpenGL 4.1
void close();
bool poll(Event &e);

void swap();
bool active();  // in front and with the keyboard
bool seen();    // some of it is visible, as far as the system tells
bool full();
void setFull(bool on);
bool turning();                     // on the way to or from full screen, when the system may take the keys away for a moment
void grab(bool on);                 // looking around with the mouse: the pointer is hidden and held, and only its travel is told
void pointer(float &x, float &y);   // where it is now, points
void size(float &w, float &h);      // points
void pixels(int &w, int &h);        // the same in the pixels of the screen
double beat();                      // pictures a second of the screen the window is on, 0 when unknown
char keycap(int code);              // what the layout prints on a letter key: a capital letter or a sign, 0 when it is nothing the game can write
void raise();                       // to the front
void icon(const uint8_t *rgba, int n);              // n x n, colours multiplied by alpha
void onRedraw(std::function<void()> f);             // called while the system holds the program inside poll(), as Windows does as long as the frame is dragged
}  // namespace app
