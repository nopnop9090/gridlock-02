// GRIDLOCK '02 - wheels
#pragma once

#include "render/mesh.h"

// ---- wheels -----------------------------------------------------------------
enum WheelStyle { WS_COVER, WS_POLICE, WS_FIVE, WS_MULTI, WS_AERO, WS_MUSCLE, WS_EXOTIC, WS_SIX, WS_TRUCK, WS_LIMO, WS_BUS, WS_N };
void buildWheel(Mesh &o, float R_, float W, int st, int lod);
