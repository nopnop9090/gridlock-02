// GRIDLOCK '02 - what the weapons look like, made of steel, walnut and plastic, with the parts that move
#pragma once

#include "core/math.h"
#include "render/gpu_mesh.h"
#include "weapons/arsenal.h"

struct ArmS;

// A gun is built along +x with z up and the fist round the grip at the origin; +y is its left side. Clubs and blades are built along +z, the thumb side of the
// fist, with the edge towards +x.
struct Armory {
  enum { PARTS = 3 };
  GpuMesh body[WP_N], part[WP_N][PARTS];
  bool made = false;
  void make();  // once, with a GL context; done by itself when something is drawn
  void draw(int w, const mat4 &X, const ArmS &a);  // with its parts where they are at that moment
  void show(int w, const mat4 &X);                 // lying in a shop or on the ground, middle at the origin of X, along its x, on its side in the x-z plane
  static float length(int w);                      // metres from end to end, for shelves

  static vec3 magAt(int w);                          // where the magazine goes in
  static float magSlip(int w, float u, bool &seen);  // how far the magazine hangs below its place u 0..1 through reloading
};
inline Armory armory;

// Small deterministic pieces: spent cases and dropped magazines. Everything about them follows from how they were thrown, so replays need no more than that.
struct Brass {
  enum Kind { CASE_S, CASE_L, SHELL_12, MAG_S, MAG_L, CASE_40, DRUM, N_KIND };
  struct Bit {
    vec3 p, v, ax;
    float t = -1e9f, y = 0, spin = 0, hit = 0;
    int kind = 0;
  };
  enum { MAX = 220 };
  Bit bit[MAX];
  int at = 0;
  GpuMesh mesh[N_KIND];
  void toss(int kind, vec3 p, vec3 v);
  void draw(float t, vec3 eye);
  static bool where(const Bit &b, float t, vec3 &p, float &turn);  // false when it is not there
};
inline Brass brass;
