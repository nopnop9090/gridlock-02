// GRIDLOCK '02 - one explosion for everything that explodes: people, the dead, cars, props, walls, ears and eyes
#pragma once

#include "../core/math.h"

// power 1 is a car going up. by: DriverKind (0 the player). fire: seconds of burning ground left behind, 0 for none.
// Walls and cars shield whoever stands behind them. Safe to call out of zombies, wreckage or cars: what explodes in answer comes a moment later.
void blast(vec3 p, float radius, float power, int by, float fire = 0);
// Only what a burning car leaves to do when it goes up (Garage::explode sees to people and cars): the dead, the city, the ring of dust, the shaking.
void blastWave(vec3 p, float radius, float power, int by);

inline const int WHO_BLAST = -2;  // Event::who of an EV_EXPLODE whose harm has been done already: take fright, but do not take damage
