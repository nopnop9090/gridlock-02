// GRIDLOCK '02 - impulses between bodies
#pragma once
#include <vector>

#include "core/math.h"
#include "physics/hulls.h"

// ---- impulses ---------------------------------------------------------------
void resolve(std::vector<Hit> &hits, float dt);
bool gives(int kind, float v, float m, float *lim = nullptr);
void topple(int pi, vec3 at, vec3 n, float v, vec3 vc, int by);
void kickCones(vec3 p, vec3 v, int by);
