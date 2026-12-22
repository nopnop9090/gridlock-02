// GRIDLOCK '02 - what breaks in the city besides cars: glass, walls, street furniture, barrels and barricades
#pragma once

#include "../core/math.h"
#include "../render/mesh.h"

struct Snap;
struct View;

struct Destruction {
  void init();
  void step(float dt);
  void draw(MB &b, const Snap &s, const View &v);
  // A bullet or blow that ended on the city (not on a car or somebody). sol: index into W.sol or -1. force: 1 is a pistol bullet, 10 a sledge hammer
  void hit(vec3 at, vec3 dir, float force, int sol, int by);
  void blast(vec3 p, float radius, float power, int by);
  void mend();  // the city is repaired: everything back as it was
};
inline Destruction wreckage;
