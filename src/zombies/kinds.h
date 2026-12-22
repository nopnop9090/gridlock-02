// GRIDLOCK '02 - what kinds of dead there are, in numbers
#pragma once

#include "../core/math.h"
#include "../core/random.h"
#include "body.h"
#include "zombies.h"

struct ZomSpec {
  const char *name;
  float walk, run;      // m/s: shambling about, and after somebody
  float hp;             // 1 is a chest hit of a plain gun
  float dmg;            // to health, one blow
  float bite;           // infection of a bite
  float reach;          // metres from middle to middle
  float every;          // seconds from blow to blow
  float mass;           // kg
  float scale, spread;  // size, and how far it varies
  float heat, share;    // from this night.heat on; how many of them among the others then
  int most;             // at the same time
  int xp;
  float headK, limb;    // how much more a head shot does; damage that takes a limb off
};
extern const ZomSpec ZOMS[ZK_N];
int zomBodyFor(int kind, Rng &r);             // one of the bodies that suit the kind
ZomDress zomDress(int body, Rng &r);          // and what it wore that day
