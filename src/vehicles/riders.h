// GRIDLOCK '02 - people in and on vehicles
#pragma once

#include "core/math.h"
#include "render/mesh.h"
#include "render/gpu_mesh.h"
#include "render/view.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "people/skeleton.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"

// ---- people in and on vehicles ----------------------------------------------
Skel bikeSkel(const VehS &o, const Look &L, float effort);

// Joints of whoever drives or rides o; passengerSkel for anyone else on board.
inline Skel riderSkel(const VehS &o, const Look &L, float effort) { return VEH[o.kind].cls == VC_CAR ? driverSkel(o) : bikeSkel(o, L, effort); }

struct HelmetArt {
  GpuMesh shell[2];
  void init();
};

// ---- helmets, and the riders of traffic -------------------------------------
inline HelmetArt helmetArt;

inline void drawHelmet(const Skel &s, vec3 col, bool far) {
  vec3 up = norm(s.j[J_HEAD] - s.j[J_NECK]), f = norm(s.j[J_LOOK] - s.j[J_HEAD]);
  R.inst(&helmetArt.shell[far], mTrans(s.j[J_HEAD] + up * .010f) * mQuat(qbasis(norm(projPlane(f, up) + up * .02f), up)), {col.x, col.y, col.z, 1});
}

Look driverLook(const VehS &o);
void drawRiders(MB &b, const Snap &s, const View &v);
