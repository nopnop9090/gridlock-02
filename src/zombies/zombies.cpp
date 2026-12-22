// GRIDLOCK '02 - see zombies.h
#include "zombies.h"

void Zombies::init() {}
void Zombies::clear() {}
void Zombies::crumble() {}
void Zombies::step(float) {}
void Zombies::draw(MB &, const Snap &, const View &) {}
ZomHit Zombies::ray(vec3, vec3, float) const { return {}; }
bool Zombies::hit(int, ZomPart, vec3, vec3, float, int, int) { return false; }
void Zombies::blast(vec3, float, float, int) {}
void Zombies::burn(vec3, float, float, int) {}
void Zombies::shock(int, float) {}
int Zombies::nearest(vec3, float, vec3, float) const { return -1; }
vec3 Zombies::at(int) const { return {}; }
bool Zombies::alive(int) const { return false; }
void Zombies::noise(vec3, float) {}
int Zombies::count() const { return 0; }
