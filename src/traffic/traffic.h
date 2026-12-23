// GRIDLOCK '02 - traffic: what the rest of the game knows of it
#pragma once
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "render/view.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"

// ---- traffic ----------------------------------------------------------------
// Everybody who drives in the neighbourhood is an Agent that follows the lanes of gMap. The ones close to the player also hold a slot in `cars`, on rails, so
// that they can be hit, stolen and heard; the rest exist only here and are handed to the vehicle renderer as extra VehS, so a car looks the same on both sides
// of that border and the streets stay full as far as one can see. Parked cars work the same way: every legal space has its car for good, and only the nearest
// ones are real. The code is in src/traffic.
struct Traffic {
  inline static const int AG = 560, KEEP = 14,
                   FAR_N = 30 * 29;  // agents; slots of `cars` left to others; far records kept, 30 a second for as long as a replay can reach back
  static constexpr float SIGHT = 300, GONE = 330, INF = 1e9f;
  inline static const uint32_t PARKED = 0x40000000;               // agents appear in the open no nearer than SIGHT; PARKED + index is the gen of a parked car
  enum Stage : uint8_t { T_DRIVE, T_HIT, T_BACK };         // on the lane; knocked off it, physics has the car; steering back to it
  enum Halt : uint8_t { H_NONE, H_BUS, H_FARE, H_GOODS };  // bus stop; a cab letting somebody in or out; a van double-parked with its hazards on
  struct Agent {
    bool on = false;
    uint8_t kind = 0;
    Stage st = T_DRIVE;
    Halt halt = H_NONE;
    int8_t drv = DR_CIVIL;
    uint32_t gen = 0;
    vec3 col;
    int car = -1;  // car: slot in cars, or -1
    int plan[4] = {-1, -1, -1, -1}, back[2] = {-1, -1};
    float s = 0, v = 0, acc = 0, want = 0;  // plan: this lane and the next three pieces of the way. s: front axle along plan[0]. want: acceleration asked for
    vec3 F, T, p, dir{1, 0, 0};
    float lat = 0, latV = 0, latT = 0, steer = 0, odo = 0;  // front and rear axle on the road, middle of the body, heading. lat: how far the front axle is
                                                            // right of the lane's middle, latT: where it should be
    float pace = 1, head = 1.2f, s0 = 2, A = 2, off = 1,
          rude = 0;  // share of the speed limit, headway, standing gap, acceleration, distance kept from the stop line, 0 polite .. 1 cab driver on a bad day
    float wait = 0, slow = 0, clear = 0, give = 0, honk = 0, panic = 0, way = 0, haltT = 0, haltS = 0, haltLat = 0, mindT = 0, sigT = 0, dive = 0, diveV = 0,
          roll = 0, tm = 0, age = 0, quiet = 0, back_ = 0, lastBack = 0, push = 0, asked = 0;
    int askLane = -1, haltLane = -1, sig = 0,
        foe = -1;  // wait: seconds held up by something other than a light; slow: seconds in this queue, red lights included; clear: a siren is behind him and
                   // he makes room by going on over the crossing, give: he stops short of it because one is coming from the side; way: seconds left of making
                   // way; back_: metres still to reverse; push: somebody in front needs him to back up; askLane: stuck and asking to be let into that lane;
                   // shut: somebody is in the way of moving over; foe: what is in front, see Ob
    uint32_t ticket = 0;
    long at = 0;
    int lights = 0;
    bool shut = false, run = false, limp = false, late = false, vacant = false;
    vec3 fear;  // at: tick of the last move    // ticket: order of entering the junction; run: going through on this yellow; late: the brakes are on
    float cd[3] = {};
    char why = 0;  // why: what the junction in front makes him wait for: l the light, x no room beyond it, c somebody crossing, y right of way (for tests).
                   // held: distance to the car ahead, the junction, anything else (for tests)
  };
  struct Ob {
    vec3 p, f, v;
    float hx, hz;
    int who, next;
  };  // something solid on or near the road, as a box. who: agent index, 1000 + slot in cars, 2000 + pedestrian, 3000 the player on foot
  struct Geo {
    bool line = true, level = true;
    vec3 d;
    std::vector<vec3> t;
    std::vector<float> lim;
    float vmin = 99, pr = 0, early = 0, ease = 1;
    int from = -1;
    bool shut = false;
    std::vector<int> over;
  };  // per lane: straight, flat, its direction, tangents and speed limits at its points, lowest limit, right of way, and for links the lane they leave. shut:
      // nobody drives there: it lies over another road's lane, or is a turn that would only hold others up; ease: how well the traffic gets away at the end of
      // it, 1 as usual; early: how much sooner than at its end one has to stop because a path across the junction cuts the corner; over: lanes of another road
      // that this one crosses at a flat angle without a junction
  struct Clash {
    int o;
    float a0, a1, b0, b1;
    bool merge;
  };  // where another path across the junction comes too close: stretch of this one, stretch of the other. merge: side by side for a while, not across
  struct Spot {
    vec3 p;
    float yaw = 0;
    int8_t kind = -1;
    bool locked = false;
    vec3 col;
    int car = -1;
    float gone = -INF;
  };  // a parking space and the car in it; gone: when that car was taken away
  struct FarS {
    vec3 p;
    float v, yaw, pitch, odo;
    uint32_t gen;
    int lights;
    uint8_t kind, r, g, b;
  };
  struct Ask {
    int lane, who;
    float s;
  };
  struct Act {
    int lane;
    float want;
  };
  struct Hit {
    float d = INF, v = 0;
    int who = -1;
  };
  std::vector<Agent> ag;
  std::vector<Geo> geo;
  std::vector<std::vector<Clash>> clash;
  std::vector<std::vector<float>> stops;
  std::vector<Spot> spot;
  std::vector<std::vector<int>> spotBin;
  std::vector<Act> act;
  std::vector<Ask> asks;
  std::vector<int> ord, near_;
  std::vector<int> lo, hi, touched;  // ord: agents by lane and distance; lo..hi: the part of it on each lane
  std::vector<Ob> ob;
  std::vector<int> cell;
  std::vector<std::vector<FarS>> rec;
  std::vector<float> recT;
  long recN = 0;
  std::vector<VehS> extra;
  struct Stray {
    int car;
    uint32_t gen;
    float t;
  };
  std::vector<Stray> stray;
  uint32_t slot[VEH_MAX] = {};  // gen of the car this module put in each slot of `cars`, 0 for other people's
  Rng r{313};
  long tick = 0;
  uint32_t tickets = 0;
  vec3 last{1e6f, 0, 0}, mid{1e6f, 0, 0}, spotMid{1e6f, 0, 0};
  float actT = 0, jam = 0, hum = 0, hornAt = 0, clock_ = 0, ease = 1;
  bool ready = false;
  int kerb = 0;  // ease: share of the usual traffic, set by a running job every tick. clock_: the time the drivers live in; behind gTime while the streets are
                 // being filled. kerb: parked cars close enough to want a slot
  float px_[32] = {};
  vec3 pp[32], pd[32];
  int pn = 0;
  std::vector<int> cand;

  void init();
  void step(float dt, vec3 c);
  void drawSignals(MB &b, vec3 eye);
  void gather(const Snap &s, const View &v);  // gather fills `extra` for the renderer
  // For the police and the missions: take a car out of traffic for good (it keeps its driver and becomes VM_SIM), or give a VM_SIM car with a driver back to
  // it. The second returns false when it does not stand on a lane.
  void release(int car);
  bool adopt(int car, bool steer = false);
  bool fetch(int car);
  void sweep(vec3 p, float R);  // adopt: takes over a car with its driver, steer: also one that stands askew; fetch: somebody on foot takes what stands about;
                                // sweep: nobody within R of p any more, for places nobody can see
  int count(int *moving = nullptr) const;

 private:
  friend struct TrafficTest;
  void reset(vec3 c);
  void survey();
  void coverage(vec3 c);
  void eval(int id, float s, vec3 &p, vec3 &d) const;
  void along(const Agent &a, float ds, vec3 &p, vec3 &d) const;
  void sort();
  void obstacles();
  void refill(vec3 c);
  float density(int lane) const;
  int kindFor(int lane);
  bool put(int lane, float s, bool open);
  void drop(Agent &a);
  int pick(const Agent &a, int lane);
  void extend(Agent &a, int from);
  void think(int i);
  void ponder(int i, float dt);
  void move(int i, float dt);
  void stand(Agent &a);
  bool beside(const Agent &a, float lat);
  float space(const Agent &a, int me, float way, int *who = nullptr) const;
  Hit probe(const Agent &a, float lat, float margin);
  float junction(Agent &a, float &hold);
  void gather_(const Agent &a, float reach);
  bool change(int i, int to, float gain);
  void promote(vec3 c);
  void sync(int i, float dt);
  void crashed(int i, float dt);
  bool rejoin(Agent &a);
  void getOut(Agent &a, int mood);
  void parked(vec3 c);
  void hear(vec3 c);
  void blow(Agent &a, float loud);
  void record();
  float rearOf(const Agent &a) const { return VEH[a.kind].axF + VEH[a.kind].half.x; }
  float noseOf(const Agent &a) const { return VEH[a.kind].half.x - VEH[a.kind].axF; }
  static bool seen(vec3 p, float reach = INF);
  static uint8_t b8(float x) { return (uint8_t)clampf(x * 255 + .5f, 0, 255); }
};

inline Traffic traffic;
