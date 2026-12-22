// GRIDLOCK '02 - one explosion for everything that explodes: people, the dead, cars, props, walls, ears and eyes
#pragma once

#include "../core/math.h"

// power 1 is a car going up. by: DriverKind (0 the player). fire: seconds of burning ground left behind, 0 for none.
void blast(vec3 p, float radius, float power, int by, float fire = 0);
