// GRIDLOCK '02 - a vehicle: state, soft body, snapshot
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "vehicles/specs.h"

struct Dent {
  vec3 d[LN];
};  // stored in a ring so that replays show the exact shape at any moment

struct DentPool {
  inline static const int N = 6000;
  std::vector<Dent> d;
  int at = 0;
  long puts = 0;
  void init() { d.resize(N); }
  int put(const vec3 *s);
};

// ---- the soft body: LX x LY x LZ nodes spread over the body box; d is how far each has moved, in the body frame ----
inline DentPool gDents;

inline vec3 latticeRest(const VehSpec &s, int i, int j, int k) {
  return {lerp(-s.half.x, s.half.x, (float)i / (LX - 1)), s.cy + lerp(-s.half.y, s.half.y, (float)j / (LY - 1)),
          lerp(-s.half.z, s.half.z, (float)k / (LZ - 1))};
}

vec3 latticeAt(const VehSpec &s, const vec3 *d, vec3 p);

// Where a wheel sits. susp is 0 with the wheel hanging, SUSP_REST standing still and 1 at the bump stop; d is the lattice (or null). Physics and drawing both
// use this, so a bent axle looks and steers alike.
inline const float SUSP_REST = .42f;

inline float suspTravel(int kind) {
  static const float t[VK_N] = {.25f, .23f, .20f, .13f, .20f, .29f, .27f, .20f, .27f, .29f, .30f, .13f, .13f, .11f, .06f};
  return t[kind];
}

vec3 wheelHub(int kind, int w, float susp, const vec3 *d);

void wheelBend(int kind, int w, const vec3 *d, float &toe,
               float &camber);

enum VehPart {
  VP_BUMP_F,
  VP_BUMP_R,
  VP_HOOD,
  VP_TRUNK,
  VP_DOOR_FL,
  VP_DOOR_FR,
  VP_DOOR_RL,
  VP_DOOR_RR,
  VP_GLASS_F,
  VP_GLASS_R,
  VP_GLASS_L,
  VP_GLASS_RT,
  VP_WHEEL_FL,
  VP_WHEEL_FR,
  VP_WHEEL_RL,
  VP_WHEEL_RR,
  VP_LAMP_L,
  VP_LAMP_R,
  VP_N
};                                            // *_FL: front, left (-z)

enum VehMode { VM_PARKED, VM_RAIL, VM_SIM };  // asleep at the kerb; placed by the traffic system along a lane; full physics
enum VehLight { VL_HEAD = 1, VL_BRAKE = 2, VL_LEFT = 4, VL_RIGHT = 8, VL_REVERSE = 16, VL_SIREN = 32, VL_HORN = 64, VL_FIRE = 128, VL_TAXI = 256 };

struct VehCtl {
  float thr = 0, brk = 0, steer = 0, lean = 0;
  bool hand = false, horn = false, jump = false;
};  // thr -1..1 (negative reverses), steer -1..1 (positive turns right), lean -1..1 forward/back on two wheels

enum DriverKind { DR_NONE = -1, DR_PLAYER = 0, DR_CIVIL = 1, DR_COP = 2, DR_RACER = 3, DR_GANG = 4 };

struct Vehicle {  // PARKED and RAIL cars turn into SIM ones when something hits them, and a driverless SIM car that has come to rest goes back to PARKED
  bool on = false;
  int kind = 0, id = 0;
  VehMode mode = VM_PARKED;
  uint32_t gen = 0;
  vec3 p, v, w;
  quat q;
  VehCtl in;
  vec3 col{.5f, .1f, .1f};  // p: the point on the road under the middle of the body box; q turns body axes (+x nose, +y up, +z right) into the world; v, w:
                            // velocity and spin of the centre of mass, world frame
  float steer = 0, rpm = 900, thr = 0, spin[4] = {}, susp[4] = {SUSP_REST, SUSP_REST, SUSP_REST, SUSP_REST}, slip[4] = {};
  bool contact[4] = {};
  int gear = 1;
  float lean = 0;  // spin: wheel angle in radians; susp: 0 hanging .. 1 bottomed out
  float health = 1, fuel = 1, burn = 0, hitT = 9;
  uint32_t broken = 0, loose = 0;
  int lights = 0;
  bool engine = false, siren = false, wrecked = false, locked = false, stolen = false, mission = false;  // broken: bit per VehPart gone; loose: hanging on
  vec3 d[LN], dv[LN], set[LN];
  bool soft = false;
  int dent = -1;
  long dentAt = 0;
  int driver = -1;
  int lane = -1;
  float laneS = 0, door = 0;
  float idle = 0;  // driver: -1 nobody, 0 the player, else a DriverKind; set: how far each node has bent for good; dent: newest shape in gDents, -1 when
                   // undamaged; door: driver's door, 0 shut .. 1 wide open, below 0 the same on the passenger side; idle: seconds at rest
  float wv[4] = {}, toe[4] = {}, hitV = 0, crushT = 0, shiftT = 0, flipT = 0, fireT = 0, wetT = 0, sndT[3] = {}, exh = 0;
  vec3 mark[4];
  int marking = 0, blame = DR_NONE;
  uint8_t pin[LN] = {};  // wv: wheel spin, rad/s; toe: bent axles; hitV: closing speed of the last hit and hitT the seconds since; fireT: seconds in flames;
                         // pin: nodes something is pressing on this tick; blame: the kind of driver who last hurt it
  float boil = 0,
        stuck = 0;  // boil: seconds of steam left in a burst radiator, below 0 once it is empty; stuck: seconds a horn goes on by itself after a crash
  const VehSpec &s() const { return VEH[kind]; }
  vec3 dir(vec3 a) const { return qrot(q, a); }
  vec3 at(vec3 a) const { return p + qrot(q, a); }
  vec3 fwd() const { return qrot(q, {1, 0, 0}); }
  vec3 up() const { return qrot(q, {0, 1, 0}); }
  vec3 right() const { return qrot(q, {0, 0, 1}); }
  vec3 local(vec3 a) const { return qrot(qconj(q), a - p); }
  float yaw() const {
    vec3 f = fwd();
    return atan2f(f.z, f.x);
  }
  float speed() const { return dot(v, fwd()); }
  vec3 cg() const { return at({0, s().cgY, 0}); }
};

inline const int VEH_MAX = 72, PED_HERO = 1000;  // PED_HERO: `who` of an EV_PED_HIT that struck the player; anyone else is an index into Snap::npc

// What the replay needs to redraw a vehicle.
struct VehS {
  vec3 p;
  quat q;
  vec3 col;
  float steer = 0, spinF = 0, spinR = 0, susp[4] = {}, lean = 0, rpm = 0, burn = 0, slide = 0, door = 0,
        ex[10] = {};  // burn: 0 clean .. 1 burnt out (flames show while VL_FIRE is lit); slide: tyres sliding, 0..1
  float thr = 0;
  int8_t gear = 0;
  bool engine = false;  // for the ears: thr -1..1, gear -1 when the car runs on rails and has none
  int16_t kind = -1, dent = -1, pose = 0;
  uint32_t gen = 0, broken = 0, loose = 0;
  int lights = 0;
  int8_t driver = -1;
};

struct DebS {
  vec3 p;
  quat q;
  int16_t mesh = -1, dent = -1;
  vec3 col;
};  // a flying piece: mesh >= 0 is a PropKind, 100 + kind * VP_N + part is a car part. p, q place the mesh as it is modelled: a prop by its foot, a car part in
    // the body frame of its car. dent: the shape a car part was torn off in, for inst()

inline const int DEB_N = 40;
