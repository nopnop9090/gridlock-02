// GRIDLOCK '02 - the body and its clothes
#pragma once

#include "core/math.h"
#include "render/mesh.h"
#include "people/skeleton.h"

// ---- skinning ---------------------------------------------------------------
mat4 frame(vec3 x, vec3 y, vec3 z, vec3 p, float s = 1);
inline int lodFor(float dist) { return dist < 12 ? 0 : dist < 34 ? 1 : 2; }  // which level of detail suits a person this far from the camera
void drawPerson(MB &m, const Skel &s, const Look &L, int lod);
