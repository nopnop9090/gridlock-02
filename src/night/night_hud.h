// GRIDLOCK '02 - zombie time on the screen: its clock, kills and streak, who stands behind him, the card at dawn
#pragma once

#include <string>
#include <vector>

#include "../core/math.h"

struct Snap;
struct View;

struct NightHud {
  void paint(const Snap &s, const View &v, float dt);  // over the picture: figures, arrows, the ring while the key is held, the card
  float top(float dt);          // the night clock, at the very top in the middle. Returns how far everything below has to move down
  // on the health bar: what a bite has taken. x, y: its left end; returns the height of the row with the medkits
  void bite(float x, float y, float w, float h);
  float kits(float xr, float y);
  float later(float xr, float y);  // ordinary time: how long until the next one

 private:
  float topA = 0, streakA = 0, kick = 0, holdA = 0, cardX = 0, laterA = 0;
  int kills = 0, streak = 0;
  float near_[5] = {};
  void arrows(const View &v, float dt);
  void figures(float dt);
  void ring(float dt);
  void card();
};
inline NightHud nightHud;
