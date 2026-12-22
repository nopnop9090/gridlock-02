// GRIDLOCK '02 - what the game tells the player
#pragma once
#include <deque>
#include <string>
#include <vector>

#include "core/math.h"

// ---- what the game tells the player -----------------------------------------
// Missions, police and other systems fill this in; the HUD draws it on the radar, the big map and the screen.
enum BlipIcon {
  BI_DOT,
  BI_GOAL,
  BI_MISSION,
  BI_COP,
  BI_CAR,
  BI_SPRAY,
  BI_GUN,
  BI_HOSPITAL,
  BI_PRECINCT,
  BI_JOB,
  BI_STUNT,
  BI_MONEY,
  BI_ENEMY,
  BI_FRIEND,
  BI_SKATE,
  BI_CLINIC
};

struct Blip {
  vec3 p;
  unsigned col;
  int icon;
  bool edge;
  const char *name;
};  // edge: stays on the rim of the radar when it is far away; name: shown on the big map, may be null

struct Dash {
  std::vector<Blip> blips;
  void blip(vec3 p, unsigned col, int icon = BI_DOT, bool edge = false, const char *name = nullptr) {
    if (blips.size() < 200) blips.push_back({p, col, icon, edge, name});
  }  // the list is emptied before every tick: add yours in step()
  bool goalOn = false;
  vec3 goal;
  bool pinOn = false;
  vec3 pin;  // where the job wants the player, and the pin he put on the map himself: the route line leads to the first one that is on
  bool search = false;
  vec3 searchAt;
  float searchR = 0, searchT = 0;  // the police have lost sight of the player and look for him in this circle; T: 0 just lost .. 1 given up
  std::string task;
  float timer = -1;
  std::string countName;
  int count = 0, countMax = 0;
  float meter = -1;
  std::string meterName;  // the job in one line; seconds left; "CARS 2/5"; a bar 0..1 (damage, trust)
  struct Big {
    std::string a, b;
    unsigned col;
    float dur;
  };
  struct Line {
    std::string who, text;
    float dur;
  };
  std::deque<Big> big;
  std::deque<Line> line;
  float bigT = 0, lineT = 0;
  std::string tip;
  float tipT = 0;             // queues: the HUD shows the front one and pops it
  std::string station, song;  // what is on the radio, shown when it changes
  void say(const std::string &a, const std::string &b = "", unsigned col = 0xffc020, float dur = 4) {
    if (big.size() < 6) big.push_back({a, b, col, dur});
  }  // MISSION PASSED / $500
  void talk(const std::string &who, const std::string &text, float dur = 0) {
    if (line.size() < 24) line.push_back({who, text, dur > 0 ? dur : 1.6f + text.size() * .055f});
  }  // subtitles, phone and pager
  void hint(const std::string &t, float dur = 5) {
    tip = t;
    tipT = dur;
  }  // "Press F to get in"
  void clearJob();
};

inline Dash gDash;
