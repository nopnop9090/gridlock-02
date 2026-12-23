// GRIDLOCK '02 - who walks the streets and what they wear
#pragma once

#include "core/math.h"
#include "core/random.h"
#include "people/skeleton.h"

// ---- pedestrians ------------------------------------------------------------
Skel walkSkel(vec3 p, float yaw, float phase, float speed, float react, float cheer, bool sit, const Look &L, int seed);

// Wardrobe: a character type first, then colours and extras that suit it.
enum Role { RL_ANY, RL_COP, RL_WORKER, RL_TOURIST, RL_COOK, RL_NURSE, RL_DOORMAN, RL_COURIER, RL_CLERK, RL_N };

Look roleLook(int role, Rng &r);
Look randomLook(Rng &r);
Look citizenLook(Rng &r);
Look skaterLook();
