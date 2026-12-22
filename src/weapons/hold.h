// GRIDLOCK '02 - how a body holds a weapon: carried, aimed, reloaded, swung and thrown
#pragma once

#include "core/math.h"
#include "people/skeleton.h"
#include "weapons/arsenal.h"

struct HoldIn {
  int w = 0;
  float aim = 0;                // 0 carried .. 1 aimed
  vec3 dir{1, 0, 0}, F{1, 0, 0};  // where he aims; where he faces
  float kick = 0, work = 0;     // recoil and the pump, 1 .. 0
  float reload = -1, busy = 0;  // through a reload 0..1; busy: the weapon has come down for it
  float phase = 0, speed = 0, clock = 0;
  float cock = 0, toss = -1;    // the throwing arm drawn back 0..1; since it let go, 0..1
};
// Puts both hands where they belong. dir and up: how the weapon lies, for Snap::arm; dir stays 0 for what simply sticks out of the fist.
void holdWeapon(BodyIn &b, const HoldIn &h, vec3 &dir, vec3 &up);
// One blow with axe or machete, u 0..1 through it; turn: the how-manieth in a row. The body is already in a swinging pose.
void swingWeapon(BodyIn &b, int w, int turn, float u, vec3 F, vec3 &dir, vec3 &up);
float swingHit(int w);   // when in it the edge arrives
bool twoHands(int w);    // nothing else can be carried under an arm

// The weapon's own frame in the world, given the skeleton that holds it. False when there is nothing to hold.
bool weaponFrame(const Skel &k, int w, vec3 dir, vec3 up, mat4 &X);
