// GRIDLOCK '02 - weapon depots. What a rank opens can be bought here; ammunition and better parts too.
#pragma once

#include "../core/math.h"

struct Depots {
  int near_ = -1;
  void step(float dt);
  void open();
  void close();
  bool shut() const;
  static constexpr long VEST = 250;
  bool vest();             // buys armour
  bool buy(int w);         // the weapon
  bool ammo(int w);        // one box
  bool fill();             // everything he owns
  long fillPrice() const;
  bool better(int w, int up);

 private:
  bool pay(long c);
};
inline Depots depots;
