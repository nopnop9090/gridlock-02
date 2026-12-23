// GRIDLOCK '02 - noises, wreckage and broken parts
#pragma once
#include <algorithm>

#include "core/math.h"
#include "core/random.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"
#include "audio/audio.h"
#include "physics/hulls.h"

// ---- noises, wreckage and broken parts --------------------------------------
inline void noiseAt(int sfx, vec3 p, float vol, float pitch = 1) { snd.at(sfx, p, std::min(vol, 1.2f), pitch); }

void partBox(int kind, int part, vec3 &c, vec3 &h);
bool hasPart(int kind, int part);

// Loose pieces on the road: torn-off car parts and knocked-down street furniture.
struct Debris {
  struct Bit {
    bool on = false, still = false;
    int mesh = -1, dent = -1;
    long dentAt = 0;
    vec3 col, c, v, w, h, off;
    quat q;
    float m = 10, t = 0, rest = 0;
  };
  Bit b[DEB_N];
  Rng r{606};  // c: middle, h: half size, off: from the mesh's origin to its middle
  void add(int mesh, vec3 origin, quat q, vec3 off, vec3 h, float m, vec3 v, vec3 w, vec3 col, int dent);
  void prop(int id, vec3 v, vec3 hitAt);
  void step(float dt);
  void kick(const Shell &s);
  void write(Snap &s) const;
};

inline Debris debris;

void tearOff(Vehicle &c, int part, vec3 kick);
