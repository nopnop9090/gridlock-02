// GRIDLOCK '02 - the counters of a depot and of a clinic, as pages of the menu while the street stands still
#pragma once

#include "../core/keys.h"

struct ShopPages {
  void enter(bool depot);
  // Returns true when he has had enough. at: what the mouse is over, see ids below
  bool steer(bool depot, const Input &in, int at, bool moved, bool click, int classKey);
  void draw(bool depot, float t, float dt);
  enum { ID = 300, ID_VEST = 340, ID_FILL = 341, ID_WEAPON = 350, ID_DO = 370, ID_GOOD = 390, ID_BACK = 399 };

 private:
  int col = 0, cls = 1, gun = 0, act = 0, good = 0;
  float nope = 0, done = 0;
  double cash = 0;
  int shelf[8] = {}, shelfN = 0;
  void fill();
  bool press(int id);
  void depotPage(float t, float dt);
  void clinicPage(float t);
  void purse(float dt);
};
inline ShopPages shopPages;
