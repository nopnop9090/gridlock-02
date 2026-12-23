// GRIDLOCK '02 - skating: scoring, bails
// 120 Hz simulation. The skater is a point on the ground with a heading;
// speed lives along the wheels, so ramps, carving and grinds all follow
// from projecting gravity and velocity onto whatever is underneath.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "map/jersey.h"
#include "world/solids.h"
#include "world/world.h"
#include "people/skeleton.h"
#include "people/skater_pose.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"

inline const float DT = 1.f / 120, GRAV = 11.2f, PUSH_MAX = 8.6f, SPIN_RATE = 7.6f, COMBO_T = 1.0f;

inline const float STEP_UP = .16f, BUMP_UP = .26f, AIR_STEP = .24f,
                   SLAM = 6.0f;  // rolls over curbs, bumps up low pads, clips onto edges in the air, bails above this wall speed

struct Popup {
  std::string s;
  float t = 0, life = 1.6f;
  vec4 col;
  float size = 26;
};

struct FlipDef {
  Key k;
  const char *name;
  float roll, shove, pitch, dur;
  int pts;
};

inline const FlipDef FLIPS[] = {{K_KICK, "Kickflip", 1, 0, 0, .44f, 100},       {K_HEEL, "Heelflip", -1, 0, 0, .44f, 100},
                                {K_SHOVE, "Pop Shove-It", 0, .5f, 0, .40f, 80}, {K_TRE, "360 Flip", 1, 1, 0, .56f, 300},
                                {K_HARD, "Hardflip", 1, -.5f, 0, .50f, 250},    {K_IMP, "Impossible", 0, 0, 1, .52f, 250}};

struct Gap {
  const char *name;
  vec3 a0, a1, b0, b1;
  int pts;
};  // take off inside a, land inside b

extern const Gap GAPS[23];

struct Combo {
  bool on = false;
  std::vector<std::string> names;
  float base = 0;
  int mult = 0;
  float timer = 0;
  int rail = -1;
};

struct TrickRec {
  bool valid = false, bail = false;
  long t0 = 0, t1 = 0;
  std::string title;
  long pts = 0;
  struct Ev {
    long t;
    int type;
  };
  std::vector<Ev> ev;
};  // ev: 0 pop 1 flip 2 grind 3 land 4 bail 5 grind end

enum SkState { SK_GROUND, SK_AIR, SK_GRIND, SK_BAIL };

struct Skater {
  vec3 pos{-33, 0, -1}, vel, up{0, 1, 0}, n{0, 1, 0};
  float yaw = 0;
  int stance = 1;
  SkState st = SK_GROUND;
  Rng r{99};
  float steer = 0, crouch = 0, pushT = -1, airT = 0, spin = 0, spinV = 0, visY = 0, landT = 9, landAmt = 0, tl = 1, bailT = 0, fade = 1, pitchV = 0, wet = 0,
        brakeT = 0, airTop = 0;
  bool charging = false, vert = false, boardRev = false, popped = false, align = false;
  vec3 takeoff;
  const FlipDef *flip = nullptr, *flipBuf = nullptr;
  float flipT = 0, flipDur = 0, flipBufT = 0, popBufT = 0;
  int flipN = 0, airTricks = 0, bare = 0;
  float grabT = 0;
  int grab = 0;
  bool grabScored = false;
  float grabW = 0;
  float catchT = 9;
  int rail = -1, lastRail = -1, gType = 0, wantMod = 0, vertQ = -1;
  float gs = 0, gv = 0, gdir = 1, bal = 0, balV = 0, gT = 0, gYaw = 0, noGrind = 0, vertU = 0, aimYaw = 0;
  vec3 snapO, press;
  bool manual = false, manDead = false, manNew = true, manW = false, manS = false;
  float mBal = 0, mBalV = 0, mT = 0, tired = 0;  // tired: balance seconds already spent in this combo
  int tow = -1, towCan = -1, towN = 0;
  uint32_t towGen = 0;
  float towT = 0, towU = 0, towV = 0, towA = 0, towD = 0, towYaw = 0, towBuf = 0, towOff = 9;
  vec3 towP;  // tow: the car held on to by its rear bumper, towCan: the one within reach. U, V: how far to the side and how fast, A: arm stretched out, D:
              // metres pulled, N: milestones passed, P: the hand
  int over = -1, hops = 0;  // the kind of vehicle this jump has passed above; how often it has bounced off bodywork
  struct Safe {
    vec3 p;
    float yaw;
  };
  std::vector<Safe> trail;
  float safeT = 0, resetT = 9;  // recent spots on open ground, newest last
  Combo cb;
  long score = 0, best = 0, shown = 0;
  std::vector<Popup> pops;
  std::string banner;
  float bannerT = 9;
  int bannerKind = 0;
  std::vector<std::string> recent, spots;
  TrickRec rec, last;
  long tick = 0;
  float lastBankT = 99, idle = 0;
  float shake = 0;
  Pose pose = restPose();
  quat qv, bq;
  vec3 bpos;
  Skel sk;
  vec3 body{0, 1, 0}, look{1, 0, 0};
  vec3 rp[J_N], rq[J_N];
  struct {
    vec3 p, v, w;
    quat q;
  } loose;

  // ---- scoring ----
  void popup(const std::string &s, vec4 c, float size = 26, float life = 1.5f) {
    pops.push_back({s, 0, life, c, size});
    if (pops.size() > 5) pops.erase(pops.begin());
  }
  void event(int type) {
    if (rec.valid) rec.ev.push_back({tick, type});
  }
  void beginRec();
  std::string comboTitle() const;
  void trick(const std::string &name, float pts, bool fresh = true);
  void bank();
  void saveRec(bool bail, const char *why = "Ollie");

  // ---- helpers ----
  float boardYaw() const { return yaw + (stance < 0 ? PI : 0); }
  vec3 fwd() const { return norm(projPlane(yawDir(yaw), n)); }
  static float yawOn(vec3 t, vec3 nn) {
    vec3 h = nn.y > .15f ? t - nn * (t.y / nn.y) : t;
    return atan2f(h.z, h.x);
  }  // the heading whose projection on the plane nn runs along t
  void fakie() {
    yaw = wrapPi(yaw + PI);
    stance = -stance;
  }
  void setY(float y) {
    visY += pos.y - y;
    pos.y = y;
  }  // move the physics point, let the picture catch up
  static int quarterAt(vec3 p);
  bool walls(vec3 &p, float rad, float step, float h, vec3 &wn, int ignore) const;
  static int deckOf(int q) {
    return q >= 0 && W.sol[q].t == SOL_QUARTER ? q + 1 : -1;
  }  // a quarter pipe's platform is the next solid; it must not act as a wall while riding up
  void toAir(bool pop);
  void pop(float c);
  bool launchVert(vec3 nn, int si);
  void vertPath(bool toDeck);
  void startFlip(const FlipDef &f);
  void flipKey(const FlipDef &f);
  void endFlip();

  // ---- bail ----
  void bail(const char *why);
  void bump(vec3 to);
  bool inWater(vec3 p) const { return (p.y < W.fountainY && len(flat(p - W.fountain)) < W.fountainR - .5f) || p.y < waterY(p.x, p.z); }
  void ragdoll();
  void tumbleBoard();
  void respawn(vec3 p, float y);
  static bool sidewalk(vec3 &p, float &y);
  void respawnNear();

  // ---- grinding ----
  // An edge can take the board from further away on the outside than from its own top surface.
  static float reach(const Rail &q, vec3 off, vec3 d, float out) { return q.side && dot(off, cross(d, vec3{0, 1, 0})) * q.side > 0 ? q.in : out; }
  bool edgeOk(int i, float y) const {
    return !(i == lastRail && noGrind > 0) && (popped || align || vert || y < takeoff.y - .12f);
  }  // rolling off a ledge must not catch that ledge
  float seekRail();
  bool tryGrind();
  void startGrind(int bi, float bs, float a);
  bool nextRail(vec3 end, vec3 d);
  void leaveRail(float hop, float side);
  static float seat(int type) {
    return type == 0 ? .045f : type <= 2 ? -.010f : .083f;
  }  // how far animate() sinks the board onto the edge; absorbed so entry and exit do not jump
  void popOut(float hop);
  int scoreSpin();
  void land(const Ground &g);

  // ---- skitching: a hand on somebody's bumper ----
  int bumper() const;
  static const char *towName(int kind);
  void grabOn(int i);
  void hop(Vehicle &c, vec3 cv);
  void letGo(const char *why = nullptr);
  void towed(const Input &in);

  // ---- per-state updates ----
  void ground_(const Input &in);
  float stale() const { return std::min(1.f, 5 / std::max(tired, 5.f)); }  // balancing on and on pays less and less
  // Balance drift: nearly calm for the first two seconds, a real fight after four.
  float wobble(float b, float t, float ph) const {
    float k = std::max(0.f, t - 1.2f);
    return b * (.45f + .34f * k) + (sinf(t * 2.7f + ph) * .55f + sinf(t * 5.9f + ph * 2) * .35f) * (.16f + .17f * k);
  }
  void air_(const Input &in);
  void grind_(const Input &in);
  void step(const Input &in);

  void animate();  // poses board and body, defined below
  void write(Snap &s) const;
};
