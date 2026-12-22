// GRIDLOCK '02 - see blast.h
#include "blast.h"

#include "../destruction/destruction.h"
#include "../zombies/zombies.h"

void blast(vec3 p, float radius, float power, int by, float) {
  zombies.blast(p, radius, power, by);
  wreckage.blast(p, radius, power, by);
}
