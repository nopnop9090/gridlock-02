// GRIDLOCK '02 - what breaks in the city besides cars: glass, walls, street furniture, barrels and barricades
#pragma once

#include "../core/math.h"
#include "../render/mesh.h"

struct Snap;
struct View;
struct SkinHit;

// What can be put up in the street: made of many parts that hold each other up, see works.h
enum WorkKind { WK_BARRICADE, WK_CRATES, WK_SANDBAGS, WK_JERSEY, WK_FENCE, WK_TENT, WK_TOWER, WK_BARRELS, WK_PROPANE, WK_TRUCK, WK_AMBULANCE, WK_CHECKPOINT, WK_N };

struct Destruction {
  void init();
  void step(float dt);
  void draw(MB &b, const Snap &s, const View &v);
  // A bullet or blow that ended on the city (not on a car or somebody). sol: index into W.sol or -1. force: 1 is a pistol bullet, 10 a sledge hammer
  void hit(vec3 at, vec3 dir, float force, int sol, int by);
  void blast(vec3 p, float radius, float power, int by);
  void flew(vec3 o, vec3 d, float t);                      // any bullet that went from o along d for t metres: street lamps can be shot out
  void mend();  // the city is repaired: everything back as it was
  int build(int kind, vec3 p, float yaw);                  // a WorkKind on the ground at p; returns its number or -1. Gone again at mend()
  bool surface(vec3 o, vec3 d, float range, SkinHit &h);   // the visible surface of the houses, streets and props along a ray, with its material
  void crash(vec3 at, vec3 v, float speed, int by);        // a car has run into the city at `at`

 private:
  float tidyUntil = -1;
  void falling(float dt);
};
inline Destruction wreckage;
