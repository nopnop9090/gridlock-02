// GRIDLOCK '02 - damage, fire, explosions
#pragma once

#include "vehicles/vehicle.h"
#include "physics/hulls.h"

// ---- damage -----------------------------------------------------------------
void suffer(Shell &s, int by);
void upkeep(Vehicle &c, float dt);
