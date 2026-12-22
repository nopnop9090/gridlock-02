// GRIDLOCK '02 - the blocks of the city and what is special about them
#pragma once
#include <functional>
#include <vector>

#include "core/math.h"

// ---- blocks -----------------------------------------------------------------
// Block (i, n) lies between avenues i and i+1 and between street n+1 (north) and street n (south).
enum Special {
  BK_CITY,
  BK_SKATE,
  BK_TIMES,
  BK_EMPIRE,
  BK_HERALD,
  BK_GARDEN,
  BK_POST,
  BK_BRYANT,
  BK_ROCK,
  BK_MOMA,
  BK_PATRICK,
  BK_CENTRAL,
  BK_CHRYSLER,
  BK_CITICORP,
  BK_PLAZA,
  BK_CARNEGIE,
  BK_PORTAUTH,
  BK_JAVITS,
  BK_LEVER,
  BK_CIRCLE,
  BK_PARK,
  BK_HELMSLEY
};

enum District { DS_HELLS, DS_THEATER, DS_GARMENT, DS_MIDTOWN, DS_EAST, DS_TURTLE, DS_UPPER, DS_PIERS, DS_PARK, DS_JERSEY, DS_BRIDGE, DS_RIVER };

inline const char *DS_NAME[] = {"HELL'S KITCHEN", "THEATER DISTRICT", "GARMENT DISTRICT",     "MIDTOWN",       "MIDTOWN EAST", "TURTLE BAY", "UPPER SIDE",
                                "HUDSON PIERS",   "CENTRAL PARK",     "PALISADE HEIGHTS, NJ", "HUDSON BRIDGE", "HUDSON RIVER"};

typedef std::vector<vec2> Poly;  // convex, counter-clockwise seen from above with x right and z down the page (interior on the left of each edge in x,-z)

struct Block {
  int id, i, n;
  float x0, x1, z0, z1;
  std::vector<Poly> pad;
  int special;
};  // x0..z1: kerb rectangle. pad: its kerb outline, split in two where Broadway passes

float polyArea(const Poly &p);
Poly clipPoly(const Poly &p, vec2 o, vec2 n);
Poly insetPoly(const Poly &p, const std::function<float(vec2)> &d);
int specialAt(int i, int n);
int districtAt(vec3 p);
