// GRIDLOCK '02 - the jobs: how they run
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/mesh.h"
#include "render/view.h"
#include "people/skeleton.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "ui/dash.h"
#include "places/beacons.h"
#include "places/places.h"
#include "missions/cast.h"

// ---- the jobs: who gives them, where he stands, what must be done before ----
extern const Def DEF[12];
inline const int DEF_N = sizeof DEF / sizeof *DEF;

// Places the jobs use.
inline const vec3 AT_POUND{-184, 1, 121}, AT_MURRAY{-82.6f, 1, 26}, AT_GT{301, 1, -299.3f}, AT_COINS{-174.5f, 1, 124}, AT_OFFICE{1131, 1, -90},
    AT_BINGO{-101.5f, 1, -300}, AT_LIMO{136, 1, 117}, AT_BUS{-1651, 41, 172}, DECK_END{-698, 19, 46}, AT_TURN{-1560, 41, -440}, AT_CLIFF{-1384, 44, -440},
    AT_RIVER{-1250, 3, -440};

inline const vec3 DROPS[] = {{626.5f, 1, 40}, {781.5f, 1, -114}, {978.4f, 1, -118}, {1157, 1, -566}, {870, 1, -771}};
inline const float DROP_T[] = {145, 110, 85, 150, 135};

// What Murray sells, one thing at a time. It waits at the barricade outside home, and there is another one whenever he comes back without it.
inline const struct StockItem {
  int kind;
  long price;
  unsigned col;
  const char *line;
} STOCK[] = {
    {VK_SPORTBIKE, 3000, 0x1c5ad8, "Never raced. It says so on the trophy. It's outside your place."},
    {VK_MUSCLE, 7000, 0xe8641a, "It gets nine miles to the gallon. Downhill. It's outside your place."},
    {VK_SPORT, 14000, 0x17181c, "Black, quiet, and the radio only plays the police. It's outside your place."},
    {VK_BUS, 40000, 0xf5b52a, "A bus. You bought a BUS. Kid, I have never been so proud. It's outside your place."},
};

inline const int STOCK_N = sizeof STOCK / sizeof *STOCK;
inline const vec3 FLEET[] = {{-1676, 41, 128}, {-1692, 41, 128}, {-1708, 41, 128}, {-1676, 41, 157}, {-1692, 41, 157}, {-1716, 41, 143}};

inline const std::vector<vec3> RUN_BIKES = {{440, 1, 166},    {440, 1, 330},     {352, 1, 375},     {0, 1, 375},       {-350, 1, 375},
                                            {-434, 1, 260},   {-434, 1, -38},    {-434, 1, -330},   {-499, 22, -600},  {-640, 36, -766},
                                            {-960, 44, -766}, {-1290, 43, -766}, {-1385, 41, -766}, {-1425, 41, -690}, {-1425, 41, -590}};

inline const std::vector<vec3> RUN_CARS = {{1804, 1, -763}, {1584, 1, -765}, {1232, 1, -765}, {880, 1, -765}, {792, 1, -646}, {792, 1, -266}, {792, 1, 38},
                                           {792, 1, 330},   {704, 1, 375},   {352, 1, 375},   {0, 1, 375},    {-350, 1, 375}, {-434, 1, 260}, {-434, 1, 86}};

struct Missions {
  enum { TAXI = 20, VIGIL, STREET, CROSS, TRICKS };
  int cur = -1, st = 0;
  float t = 0, total = 0;
  bool fresh = false, enter = false;
  uint32_t done = 0;
  int failed = -1;
  float failT = 0, restT = 0;
  bool story = false;
  int calls = 0;
  struct Slot {
    int i = -1;
    uint32_t gen = 0;
  };
  Slot car[12];
  CastMember act[8];
  Race race;
  Driver drv[8];
  float num[8] = {}, nurseHp = 0, tipT = 0, stuckT = 0;
  int nurseV = -1, pull = -1;
  std::vector<int> goons;
  vec3 mark[4];
  int cnt = 0;
  Rng r{2002};
  // a talking scene: the player stands still, the camera cuts between the speakers
  struct Beat {
    int who;
    const char *text;
  };
  std::vector<Beat> scene;
  size_t beat = 0;
  float beatT = 0, beatD = 0;
  int with = 0;
  std::function<void()> after;
  bool own = false, rerun = false, face = false;  // rerun: a second try, which skips the opening scene. face: the camera is about to turn to the next goal
  struct Call {
    float t;
    int who;
    const char *text;
  };
  std::vector<Call> call;
  float ring = 0;
  Look dex;

  void init() { places.init(); }
  // ---- what the scripts are written with ----
  void next(int s = -1);
  void say(int who, const char *s) { gDash.talk(CAST_NAME[who], s); }
  void phone(int who, const char *s, float in = 0) { call.push_back({in, who, s}); }
  void task(const std::string &s) { gDash.task = s; }
  void goal(vec3 p, const std::string &s, float R = 3, bool light = true);
  static void hint_(const std::string &s, float d = 5) { gDash.hint(s, d); }
  vec3 mine_right() const { return hero.riding() && hero.veh >= 0 ? cars.v[hero.veh].right() : vec3{0, 0, 1}; }
  void noGoal(const std::string &s) {
    gDash.task = s;
    gDash.goalOn = false;
  }
  bool at(vec3 p, float R) const { return near2(p, hero.p, R, 5); }
  bool driving(int kind) const { return hero.riding() && hero.veh >= 0 && cars.v[hero.veh].kind == kind; }
  Vehicle *mine() const { return hero.riding() && hero.veh >= 0 ? &cars.v[hero.veh] : nullptr; }
  Vehicle *veh(int k) const {
    const Slot &s = car[k];
    return s.i >= 0 && cars.v[s.i].on && cars.v[s.i].gen == s.gen ? &cars.v[s.i] : nullptr;
  }
  bool lost(int k) const { return car[k].i >= 0 && !veh(k); }
  bool aboard(int k) const { return hero.riding() && hero.veh >= 0 && veh(k) && hero.veh == car[k].i; }
  Vehicle *need(int k, int kind, vec3 p, float yaw, vec3 col = {-1, 0, 0});
  static void tough(Vehicle *c, float f, float &last);
  void nurse(float f);
  bool dead(int k) const { return car[k].i >= 0 && (!veh(k) || veh(k)->wrecked || veh(k)->health < .1f); }
  static vec3 nearSpray();
  float rammed(int k) const;
  void show(int k, unsigned col, int icon, const char *name = nullptr) {
    if (Vehicle *c = veh(k)) gDash.blip(c->p, col, icon, true, name);
  }
  bool atWheel(int k, const char *what);
  void talk(int slot, std::vector<Beat> b, std::function<void()> then = nullptr);
  bool talking() const { return !scene.empty(); }
  bool keys(const Input &in);
  bool reach(int i) const;

  // The last good moment of a long job: T goes back to it, in the same car.
  struct Save {
    int m = -1, st = 0, kind = 0, cnt = 0;
    vec3 p, col;
    float yaw = 0, heat = 0, health = 1, num[8] = {};
    int slot = 0;
  } save;
  void keep(int slot = 0);
  void resume();
  void begin(int m, bool place, bool again = false);
  int goon(vec3 p, float yaw, float hp = .35f);
  void clean();
  void finale();
  void park(int kind, unsigned col) {
    owns.push_back({kind, col});
    fetch(owns.size() - 1);
  }  // his from now on, and outside home
  void fetch(size_t i);
  void pass(const char *last = nullptr);
  void fail(const std::string &why);
  bool open(int m) const;

  // ---- races ----
  void raceStart(std::vector<vec3> gates, int laps, float R, bool lanes = true);
  void raceFoe(int slot, float top);
  void regate();
  int raceStep(float dt, const char *what);

  // ---- what is on offer while nothing is running ----
  CastMember host[DEF_N];
  uint32_t told = 0;
  float callT = 0, awake = -1, bell = 0, rangT = -9, giftT = 0;
  Slot gift;
  bool giftGone = false;
  int bought = 0, garage = VK_SPORT;
  unsigned garageCol = 0xd8201a;
  std::vector<std::pair<int, unsigned>> owns;
  size_t pick = 0;
  bool pitched = false;
  float roll = -1;
  int dawn = 24;
  std::vector<int> wanted;
  long shift = 0;
  int streak = 0, level = 0;
  float best = 0;
  uint32_t beaten = 0, raced = 0;
  std::string where;
  void script(float dt);
  void side(float dt);
  void offers(float dt);
  void idle(float dt);
  void sideBegin(int kind, int n = 0);
  void quit(const std::string &why);
  vec3 kerb(vec3 c, float r0, float r1);
  void taxi(float dt);
  void vigil(float dt);
  void street(float dt);
  void cross(float dt);
  void tricks(float dt);
  void yard();
  void step(float dt);
  void sceneStep(float dt);
  void look(vec3 to);
  vec3 headOf(int who, vec3 *f = nullptr) const;
  static vec3 game_head();
  void film(View &v) const;
  void draw(MB &b, const Snap &s, const View &v);
};

inline Missions missions;
inline bool gStory = true;  // gStory: the first call comes by itself
