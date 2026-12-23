// GRIDLOCK '02 - where the big things lie: bridge, ramps, cliff
// Midtown on its real grid: 34th to 60th Street, 12th Avenue to 1st, with
// Broadway cutting across it, the Hudson, the bridge and the Palisades.
// x runs east, z runs south, y up, metres. 47th Street is z = 0. The files here
// hold the numbers everything else agrees on: where roads, lanes, signals,
// blocks, land and water are. No geometry is made here.
#pragma once
#include <cmath>
#include <functional>
#include <vector>

#include "core/math.h"

inline const int AV_N = 14, ST_LO = 33, ST_HI = 60;  // avenues 12..1 (index 0..13), streets by their number
inline const float AV_P = 176, ST_P = 76, AV_X0 = -440, CURB = .14f, WALK_AV = 5, WALK_ST = 5.5f;
inline const float WATER_Y = -2.2f, SHORE_W = -478, SHORE_E = 1908, NJ_SHORE = -1270, NJ_TOP = -1375, NJ_Y = 40, NJ_LOW = 2, RIVERBED = -9;
inline const float MAP_X0 = -1860, MAP_X1 = 1990, MAP_Z0 = -1410, MAP_Z1 = 1120;  // the player is turned back here
enum Av { A12, A11, A10, A9, A8, A7, A6, A5, AMAD, APARK, ALEX, A3, A2, A1 };

inline const char *AV_NAME[AV_N] = {"12 AV", "11 AV",      "10 AV",   "9 AV",         "8 AV", "7 AV", "AV OF THE AMERICAS",
                                    "5 AV",  "MADISON AV", "PARK AV", "LEXINGTON AV", "3 AV", "2 AV", "1 AV"};

inline float avX(int i) { return AV_X0 + AV_P * i; }                            // centre line of an avenue
inline float stZ(int n) { return (47 - n) * ST_P; }                             // centre line of a street
inline float avHW(int i) { return i == A12 ? 13.f : i == APARK ? 11.f : 8.f; }  // half width of the roadway, kerb to centre
inline float stHW(int n) { return n == 34 || n == 42 || n == 57 || n == 59 ? 9.f : 6.f; }

inline int avDir(int i) {
  return i == A12 || i == APARK ? 0 : i == A10 || i == A8 || i == A6 || i == AMAD || i == A3 || i == A1 ? 1 : -1;
}                                                                                                        // 1 uptown (-z), -1 downtown (+z), 0 both

inline int stDir(int n) { return stHW(n) > 7 || n <= ST_LO || n >= ST_HI ? 0 : n & 1 ? -1 : 1; }  // 1 eastbound (+x), -1 westbound, 0 both

// Broadway: a straight cut from Columbus Circle to Herald Square, one way downtown.
inline const vec2 BWAY_A{264, -912}, BWAY_B{616, 988};

inline const float BWAY_HW = 7, BWAY_WALK = 4.5f;
inline float bwayX(float z) { return BWAY_A.x + (BWAY_B.x - BWAY_A.x) * (z - BWAY_A.y) / (BWAY_B.y - BWAY_A.y); }
inline const vec2 BWAY_D = norm(BWAY_B - BWAY_A);  // heading downtown

// Central Park (its southern end) and its pond.
inline const float PARK_X0 = 277, PARK_X1 = 779, PARK_Z0 = -1420, PARK_Z1 = -926;

inline const vec2 POND{655, -1010};
inline const float POND_R = 46, POND_Y = -.35f;
inline bool inPark(float x, float z) { return x > PARK_X0 && x < PARK_X1 && z < PARK_Z1; }
inline bool inRiver(float x) { return (x < SHORE_W && x > NJ_SHORE) || x > SHORE_E; }

// The bridge: up the 57th Street corridor from 10th Avenue, over 11th and 12th, across the Hudson onto the cliff top.
inline const float BR_Z = -760, BR_HW = 10, BR_OUT = 12.8f, BR_X0 = -98, BR_X1 = -470, BR_X2 = NJ_TOP, BR_Y1 = 28, BR_YM = 43, BR_TOWER_E = -590,
                   BR_TOWER_W = -1150, BR_TOWER_H = 118;

inline float bridgeY(float x) {  // deck height along the crossing
  if (x > BR_X0) return 0;
  if (x < BR_X2) return NJ_Y;
  if (x > BR_X1) {
    float u = (BR_X0 - x) / (BR_X0 - BR_X1);
    float e = .10f;
    float s = 1 / (1 - e);
    return BR_Y1 * (u < e ? s * u * u / (2 * e) : s * (u - e * .5f)) * (1 / (s * (1 - e * .5f)));
  }  // eases off the street, then a steady climb
  float u = (BR_X1 - x) / (BR_X1 - BR_X2), a = BR_Y1, b = NJ_Y, c = BR_YM;
  return lerp(a, b, u) + 4 * u * (1 - u) * (c - (a + b) * .5f);
}

// Would something h metres high standing at p poke into the viaduct above it?
inline bool underDeck(vec3 p, float h) {
  float y = bridgeY(p.x);
  return p.x < BR_X0 && p.x > SHORE_W && fabsf(p.z - BR_Z) < BR_OUT + (h > 6.5f ? 3.f : .6f) && p.y < y - .3f && p.y + h > y - 2.4f;
}

// Where the roads of the interchange beside the eastern tower lie: a two-way ramp up from 12th Avenue at 52nd Street, which splits into the way off the bridge
// and the way onto it (under the deck, round a loop and in from the north).
inline const vec3 RAMP_FOOT{-440, 0, -380}, RAMP_FORK{-496, 20.4f, -612}, BR_JOIN{-560, 0, BR_Z};

inline const float RAMP_HW = 5.4f, SPUR_HW = 3.9f, TOLL_HW = 18, TOLL_X = -1490;

// Points every step metres along straight runs and arcs; pitch(s) gives the slope at each distance, and heights are scaled so the path ends at y1.
struct Tracer {
  std::vector<vec3> p;
  vec2 at;
  float dir;  // dir: heading, 0 = +x, turning right increases it
  Tracer(vec2 o, float d) : at(o), dir(d) { p.push_back({o.x, 0, o.y}); }
  Tracer &run(float L, float step = 4);
  Tracer &turn(float ang, float r, float step = 3);
  std::vector<vec3> climb(float y0, float y1, const std::function<float(vec3, float)> &pitch);
};

const std::vector<vec3> &cliffRoad();
const std::vector<vec3> &rampUp();
std::vector<vec3> bend(vec2 a, vec2 ta, vec2 tb, vec2 b);
std::vector<vec3> hang(std::vector<vec3> v, float y, float level);

inline const std::vector<vec3> &rampOff() {
  static const std::vector<vec3> p = hang(bend({BR_JOIN.x, BR_JOIN.z}, {-532, -735}, {-506, -680}, {-499, RAMP_FORK.z}), RAMP_FORK.y, 24);
  return p;
}                                           // deck to fork: leaves the eastbound side

const std::vector<vec3> &rampOn();
inline const float NJ_AV[3] = {-1420, -1560, -1740};
inline const char *NJ_AV_NAME[3] = {"BOULEVARD EAST", "PALISADE AV", "BERGENLINE AV"};
inline const float NJ_ST[10] = {-1060, -900, BR_Z, -600, -440, -280, -120, 40, 200, 400};
inline const float NJ_HW = 6.5f, RIVER_RD = -1300;

inline const float YARD_X = -1150, YARD_Z0 = 470, YARD_Z1 = 700, PIT_X0 = -1812, PIT_X1 = -1580, PIT_Z0 = 452, PIT_Z1 = 760, PIT_Y = 26, EDR_X = 1895,
                   EDR_HW = 7.4f;               // the export terminal's landfill; the quarry; the drive along the East River

inline const vec3 NJ_YARD{-1212, NJ_LOW, 612};  // stolen cars are delivered here
inline bool onFill(float x, float z) { return x >= NJ_SHORE && x < YARD_X && z > YARD_Z0 && z < YARD_Z1; }
inline bool inPit(float x, float z) { return x > PIT_X0 && x < PIT_X1 && z > PIT_Z0 && z < PIT_Z1; }

float landNoise(float x, float z);

// The brink of the cliff: x of the edge of the plateau. Straight where the bridge lands and where the road runs below.
inline float brink(float z) {
  if (fabsf(z - BR_Z) < 17) return NJ_TOP + 4;
  float k = smooth(215, 250, z) + smooth(25, -10, z) - (1 - smooth(18, 50, fabsf(z - BR_Z)));
  return NJ_TOP + (k > 0 ? sat(k) * (9 * (landNoise(z * .021f, 3.3f) - .5f) + 4 * (landNoise(z * .083f, 7.1f) - .5f)) : 0);
}

inline float talusTop(float z) { return 16 + 9 * landNoise(z * .017f, 11.7f); }  // where the bare columns end and the fallen rock begins

// The motocross course on the quarry floor: a closed line with the height of the dirt above the floor at every half metre.
struct Course {
  std::vector<vec3> p;
  std::vector<vec2> gate;
  float len = 0;
};
