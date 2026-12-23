// GRIDLOCK '02 - street clinics: wounds, bites, medkits. They do not ask where it comes from.
#pragma once

#include "../core/math.h"

struct Clinics {
  int near_ = -1;      // the one he stands at, -1 for none
  void step(float dt);
  void open();
  void close();
  bool shut() const;

  // ---- the counter ----
  enum Good { WOUNDS, BITE, KIT, TONIC, GOODS };
  static const char *title(int g);
  static const char *about(int g);
  long price(int g) const;                // 0: nothing to do
  const char *why(int g) const;           // why it cannot be had just now, "" when it can
  bool buy(int g);
};
inline Clinics clinics;
