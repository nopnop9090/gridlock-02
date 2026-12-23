// GRIDLOCK '02 - cab fares, police work, races, laps, tricks, the export list
#pragma once
#include <vector>

#include "core/math.h"
#include "vehicles/specs.h"

struct RaceDef {
  const char *name;
  int kind;
  float top;
  int laps;
  long purse;
  float yaw;
  std::vector<vec3> gate;
};  // kind: the vehicle everybody rides

// ---- work for anybody, any time: cab fares, police work, races, laps, tricks and the export list ----
inline const RaceDef RACES[] = {
    {"HIGHWAY ROBBERY", VK_MUSCLE, 24, 1, 1500, -PI / 2, {{-434, 1, 720}, {-434, 1, 420}, {-434, 1, 120}, {-434, 1, -110}, {-434, 1, -340}}},
    {"THE THEATER LOOP",
     VK_SPORT,
     22,
     1,
     2500,
     -PI / 2,
     {{264, 1, 116}, {264, 1, -340}, {264, 1, -640}, {352, 1, -756}, {440, 1, -640}, {440, 1, -340}, {440, 1, 38}, {352, 1, 152}}},
    {"PALISADES PLUNGE",
     VK_SPORTBIKE,
     22.5f,
     1,
     2500,
     PI / 2,
     {{-1423, 41, -560}, {-1423, 41, -200}, {-1423, 41, 90}, {-1423, 41, 180}, {-1300, 3, -60}, {-1300, 3, -500}, {-1300, 3, -960}}},
    {"MESSENGERS' BALL",
     VK_BMX,
     9.6f,
     1,
     900,
     PI / 2,
     {{792, 1, -490}, {792, 1, -266}, {792, 1, 38}, {704, 1, 152}, {616, 1, 114}, {616, 1, -190}, {704, 1, -228}, {792, 1, -190}, {792, 1, 38}}},
};

inline const int RACE_N = sizeof RACES / sizeof *RACES;

struct TrickDef {
  const char *name;
  vec3 p;
  float r, time;
  long score, pay;
};

inline const TrickDef SPOTS[] = {{"THE BLOCK", {-24, 1, 6.6f}, 75, 60, 8000, 400},     {"BRYANT PARK", {600, 1, 392}, 90, 60, 9000, 500},
                                 {"THE BOWL", {527, 1.6f, -1001}, 45, 60, 12000, 700}, {"FIREHOUSE", {-1574, 41, -362}, 40, 60, 15000, 900},
                                 {"RINK SIDE", {776, 1, -196}, 60, 60, 8000, 600},     {"PIER PRESSURE", {-470, 1, 640}, 70, 60, 6000, 500},
                                 {"HOME PLATE", {-1500, 41, 300}, 60, 60, 15000, 800}, {"UPTOWN MARBLE", {1350, 1, -482}, 60, 60, 12000, 800}};

inline const int SPOT_N = sizeof SPOTS / sizeof *SPOTS;

inline const struct ListedCar {
  int kind;
  const char *what;
} LIST[] = {{VK_SPORT, "a sporty one (Vesper GT)"},
            {VK_LIMO, "a long one (limousine)"},
            {VK_MUSCLE, "a loud one (Bandit 427)"},
            {VK_POLICE, "something with a siren"},
            {VK_CHOPPER, "two wheels, big heart (Night Shift)"},
            {VK_VAN, "a van. any van"},
            {VK_BUS, "a bus (long story)"},
            {VK_TRUCK, "a truck. with a hat"}};

inline const int LIST_N = 8;
