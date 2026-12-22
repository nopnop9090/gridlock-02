// GRIDLOCK '02 - the booths against the house walls that sell to those who are still about: clinics and depots
#pragma once

#include <string>
#include <vector>

#include "../core/math.h"
#include "../render/gpu_mesh.h"
#include "../render/view.h"

struct Snap;

struct Stand {
  const char *name;
  vec3 p;     // on the pavement, the middle of the booth
  float yaw;  // the way its front looks
};
inline vec3 frontOf(const Stand &s) { return s.p + yawDir(s.yaw) * 1.75f; }

// found with the script command "stand x z"
inline const Stand CLINIC[] = {
    {"TIMES SQUARE CLINIC", {485.00f, .14f, 217.28f}, PI / 2},   {"HELL'S KITCHEN CLINIC", {-75.78f, .14f, 166.00f}, PI},
    {"WEST FIFTIES CLINIC", {-60.00f, .14f, -694.72f}, PI / 2},  {"PARK SOUTH CLINIC", {560.00f, .14f, -597.28f}, -PI / 2},
    {"MIDTOWN EAST CLINIC", {1307.78f, .14f, -420.00f}, 0},      {"TURTLE BAY CLINIC", {1580.00f, .14f, 86.72f}, -PI / 2},
    {"GARMENT CLINIC", {550.00f, .14f, 694.72f}, -PI / 2},       {"EAST RIVER CLINIC", {1801.00f, .14f, 901.28f}, PI / 2},
    {"ELEVENTH AVENUE CLINIC", {-297.00f, .14f, 293.28f}, PI / 2}, {"MURRAY HILL CLINIC", {1100.00f, .14f, 618.72f}, -PI / 2},
    {"ZOO GATE CLINIC", {840.00f, .14f, -977.28f}, -PI / 2},     {"PALISADE CLINIC", {-1572.80f, 40.14f, 99.80f}, 0}};
inline const int CLINIC_N = sizeof CLINIC / sizeof *CLINIC;
// The first one is a table under an awning, see places.cpp. The names are painted in this order, see paintNight
inline const Stand DEPOT[] = {
    {"SAL'S SURPLUS", {-78.6f, .14f, 41.6f}, 0},                 {"BRONKOWSKI ARMY & NAVY", {804.22f, .14f, 420.00f}, PI},
    {"MOTOR POOL 14", {251.78f, .14f, 880.00f}, 0},              {"PIER 86 STORES", {-422.78f, .14f, 420.00f}, PI},
    {"THE BRIDGE ARSENAL", {-251.78f, .14f, -799.00f}, PI},      {"EAST SIDE GUN & BAGEL", {1420.00f, .14f, -846.72f}, PI / 2},
    {"PALISADE PAWN", {-1600.70f, 40.14f, -427.20f}, -PI / 2},   {"TURTLE BAY LOCKSMITH", {1508.22f, .14f, 420.00f}, PI}};
inline const int DEPOT_N = sizeof DEPOT / sizeof *DEPOT;

struct Stands {
  void init();   // meshes and solids, once
  void step(float dt);
  void draw(const Snap &s, const View &v);
  static bool find(vec3 near_, vec3 &p, float &yaw);  // a free place against a wall, for whoever sets up a new one

 private:
  GpuMesh body[2], sign[1 + 8], shutter, cross;
};
inline Stands stands;
