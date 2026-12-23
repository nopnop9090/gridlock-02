// GRIDLOCK '02 - heads, hair, hats, hands, shoes
#pragma once

#include "core/math.h"
#include "render/mesh.h"

// ---- rigid parts ------------------------------------------------------------
// Heads, hair, hats, hands and shoes are modelled once in their own frame (x forward, y up, z right) and stamped with a palette;
// a template vertex stores (palette slot, shade) in its colour.
enum Slot { C_SKIN, C_LIP, C_GOAT, C_BEARD, C_WHITE, C_IRIS, C_HAIR, C_HAT, C_HAT2, C_SHOE, C_SOLE, C_TRIM, C_LACE, C_TIP, C_N };

void stamp(MB &m, const Mesh &t, const mat4 &X, const Finish *pal);
float curve(const float (*t)[2], int n, float x);
const Mesh &headMesh(int q, bool fem);
const Mesh &hairMesh(int type, bool hat, bool lo);
const Mesh &hatMesh(int type, int q);
const Mesh &handMesh(int grip, int q);
const Mesh &shoeMesh(int type, int q);
