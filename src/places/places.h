// GRIDLOCK '02 - pickups, shops, unique jumps
#pragma once
#include <cstdint>
#include <functional>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "render/gpu_mesh.h"
#include "render/view.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"
#include "places/where.h"

struct Places {
  GpuMesh mesh[PU_N], booth, door, stall, board, easel, ramp;
  float back[PICK_N] = {};
  bool tape[TAPE_N] = {};
  int tapes = 0;
  bool jump[JUMP_N] = {};
  int jumps = 0;
  float clock = 0;
  struct Coin {
    vec3 p, v;
    long amt;
    float t;
  };
  std::vector<Coin> coins;
  Rng r{1977};
  // the spray shop at work, and the dip to black that hides what must not be seen
  int spray = -1;
  float sprayT = 0;
  uint32_t sprayed = 0;
  bool freebie = false;
  float dipT = -1;
  std::function<void()> dipDo;
  long spent = 0, earned = 0;
  int hues = 0;
  // the jump he is in the middle of
  int fly = -1;
  float airT = 0, landT = -1;
  vec3 from, camAt;
  bool camOn = false;
  float flyD = 0, flyTop = 0;
  long fly0 = 0;
  bool wasUp = false;
  int flyVeh = -1;
  // breaking things for money
  float rageT = 0;
  int rage = 0;
  long rageSum = 0;

  static void solid(vec3 c, vec3 h, float yaw, bool ramp = false);

  void init();
  void makePicks();
  void makeRamp();
  void makeBooth();
  void makeStall();

  // ---- money, and what it says about it ----
  void pay(long d, const char *why = nullptr);
  bool spend(long d);
  void dip(std::function<void()> f);
  float dark() const { return dipT < 0 ? 0 : dipT < .5f ? smooth(0, .4f, dipT) : 1 - smooth(.55f, 1.05f, dipT); }
  bool busy() const { return spray >= 0 || (dipT >= 0 && dipT < .6f); }  // nobody drives just now

  static void mend(Vehicle &c);
  void sprayStep(float dt);
  float shutter() const { return spray < 0 ? 0 : smooth(0, .7f, sprayT) - smooth(2.6f, 3.1f, sprayT); }

  // ---- everything that is walked into ----
  void take(int kind);
  static const char *label(int kind) {
    static const char *n[] = {"Tape", "Hot dog", "Vest", "Bat", "Pistol", "Submachine gun", "Bribe", "Cash"};
    return n[kind];
  }
  bool full(int kind) const { return kind == PU_FOOD ? hero.hp > .99f : kind == PU_ARMOR ? hero.armor > .99f : kind == PU_BRIBE ? hero.heat <= 0 : false; }
  void step(float dt);
  void breakage(float dt);
  // ---- the unique jumps ----
  static bool airborne();
  void flying(float dt);
  void land();

  // ---- the picture ----
  void draw(MB &b, const Snap &s, const View &v);
  void film(View &v) const;
  static vec3 game_at() { return hero.p + vec3{0, .8f, 0}; }
};

inline Places places;
