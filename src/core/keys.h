// GRIDLOCK '02 - the keys of the keyboard as the game names them
#pragma once

// Controls, indexed by game key. `hit` is true for exactly one simulation tick. A key means different things on foot, on a board and at the wheel.
enum Key {
  K_UP,
  K_DOWN,
  K_LEFT,
  K_RIGHT,
  K_OLLIE,
  K_KICK,
  K_HEEL,
  K_SHOVE,
  K_TRE,
  K_HARD,
  K_IMP,
  K_INDY,
  K_METHOD,
  K_MANUAL,  // W S A D  SPACE  J K L U I O  N M  SHIFT
  K_REPLAY,
  K_CAM,
  K_RESET,
  K_MUSIC,
  K_PAUSE,
  K_FULL,
  K_HELP,  // Z C R B P/ESC cmd-F TAB
  K_ENTER,
  K_BOARD,
  K_HORN,
  K_ACT,
  K_Q,
  K_X,
  K_V,
  K_T,
  K_1,
  K_2,
  K_3,
  K_4,
  K_5,
  K_6,
  K_7,
  K_8,
  K_0,
  K_NIGHT,    // held: zombie time
  K_MEDKIT,   // 9 wherever he is; on foot H as well
  K_THROW,
  K_NEXT,
  K_PREV,  // the mouse wheel, one hit per notch
  K_OK,
  K_FIRE,
  K_AIM,
  K_COUNT
};  // F G H E Q X V T 1-9 0, Y 6-key block see window.cpp, RETURN, left mouse (or ctrl), right mouse

struct Input {
  bool down[K_COUNT] = {}, hit[K_COUNT] = {}, rel[K_COUNT] = {};
  bool any = false;
  float mx = 0, my = 0;
};  // mx, my: mouse travel since the last tick, points

inline float gTime = 0;  // world time in seconds; drives water, signs and signals (rewinds during replay)
