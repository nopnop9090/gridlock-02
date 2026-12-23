// GRIDLOCK '02 - the player: state and changing over
// On foot, in the water, climbing, fighting, getting into and out of
// things, being knocked over. Owns every mode except skating itself, and
// every change from one mode to another.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdlib>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/mesh.h"
#include "render/gpu_mesh.h"
#include "render/view.h"
#include "world/solids.h"
#include "world/world.h"
#include "people/skeleton.h"
#include "people/looks.h"
#include "people/poses.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"
#include "vehicles/car_solid.h"
#include "people/ragdoll.h"
#include "weapons/arsenal.h"

Look crewOf(const Vehicle &c);

struct Player {
  // ---- state ----
  enum Act { A_MOVE, A_AIR, A_LAND, A_ROLL, A_CLIMB, A_VAULT, A_FENCE, A_HIT };
  enum Stage { S_WALK, S_SMASH, S_OPEN, S_PULL, S_IN, S_OUT };
  struct Ledge {
    vec3 edge, n, land;
    float h = 0;
    int car = -1;
    bool over = false;
  };
  Look look = skaterLook();
  Skel sk, loc, from;
  float mixT = 1, mixD = 0;
  Rng r{5150};  // sk: this tick's body; loc: the same in the frame of the player; from: what we are blending away from
  Act act = A_MOVE;
  const Clip *clip = nullptr;
  float clock = 0, actT = 0, actD = 0, sinceMode = 0, deckBuf = 0, shake = 0, phase = 0, vy = 0, visY = 0, lean = 0, acc = 0, idleT = 0, footL = 0, footR = 0,
        airT = 0, airTop = 0, windedT = 0, aimW = 0, kick = 0, fireT = 0, holdT = 0, flashT = 0, fadeT = 0, dip = 0, heldT = 0, poleT = 0, poleS = 0;
  vec3 hv, heldP;
  bool ground = true, queued = false, struck = false, board = true, sneaking = false;
  int combo = 0, idleClip = -1, plat = -1;
  uint32_t platGen = 0;
  vec3 platP, slope{0, 1, 0};
  Ledge lg;
  vec3 climb0;
  Ragdoll rag;
  int ignoreCar = -1;
  float ignoreT = 0;
  Stage stage = S_WALK;
  int target = -1;
  float stT = 0, side = 1, wire = 0, sitD = .48f;
  vec3 st0;
  bool jacked = false;
  VehMode oldMode = VM_PARKED;
  struct Alarm {
    int id = -1;
    uint32_t gen = 0;
    float t = 0;
  } alarm;
  int nearVeh = -1;  // nearVeh: something he could get into from here, for the HUD. sitD: how long climbing in takes
  int lockNpc = -1, lockCar = -1, lockZom = -1;
  vec3 aimDir{1, 0, 0}, aimAt, camEye;
  bool aiming = false, lookBack = false;
  bool lostNight = false;  // he died in zombie time, for ending(): set by whoever ends the night at that moment
  float turn = 0,
        mouseT = 0;  // aimAt: the point being aimed at; camEye: written by the camera; turn: aiming with the keys alone, left and right turn the camera

  static float axis(const Input &in, Key a, Key b) { return (in.down[a] ? 1.f : 0) - (in.down[b] ? 1.f : 0); }
  vec3 base() const { return hero.p + vec3{0, visY, 0}; }
  Skel world(const Skel &l) const { return moved(l, {0, 0, 0}, 0, base() + slide, hero.yaw); }
  void blend(float d);
  vec3 slide;  // where the body is still seen, relative to where he is
  void shift(vec3 p) {
    slide += hero.p - p;
    hero.p = p;
  }  // elsewhere at once, but the body is seen to slide there
  void go(Act a, float d = 0, float b = .12f);
  void mode(PMode m);

  // ---- changing over from one way of getting about to another ----
  void place(vec3 p, float yaw);
  void toFoot(vec3 p, float yaw);
  void toBoard();
  void leaveBoard();
  void enter(int i);
  void takeWheel();
  void exit() {
    if (hero.veh >= 0) beginExit();
  }
  void thrown(vec3 v, vec3 spin = {0, 0, 0}, int skip = -1);

  // ---- the world around a standing man ----
  static float floorAt(vec3 p, float yMax) { return std::max(W.ground(p.x, p.z, yMax).y, carsGround(p, yMax, nullptr)); }
  static bool roomAt(vec3 p, int skip = -1);
  static vec3 freeNear(vec3 p, float yMax);
  float cast(vec3 o, vec3 d, float best, int *sol, int *car) const;
  // Looks for the top edge of whatever stands in the way: reach metres ahead, no higher than hi above the feet. Fences have holes for the toes and may be
  // higher.
  static bool fence(int sol) {
    return sol >= 0 && W.sol[sol].thin && std::min(W.sol[sol].hx, W.sol[sol].hz) < .1f && std::max(W.sol[sol].hx, W.sol[sol].hz) > 1;
  }
  bool findLedge(vec3 d, float reach, float hi, Ledge &o) const;
  // Up to TALL he gets his hands on the edge straight away; higher things are scrambled up first. Returns how far the pull over the edge is, and in k the
  // scramble, 1 when that is done.
  static constexpr float TALL = 2.6f, SCR = .40f;
  float climbT(float &k) const;
  void startClimb(const Ledge &l);
  void climbing(float dt);

  // ---- moving about on foot ----
  void fall();
  void landed(float imp);
  bool meetCars();
  void walkOn(float dt);
  void steerBody(vec3 want, float top, float dt, bool strafe);
  vec3 wish(const Input &in) const;
  void onFoot(const Input &in, float dt);
  const Clip &idler() const;
  void step_(float v);

  // ---- in the water ----
  void swim0();
  void swimming(const Input &in, float dt);
  bool climbOut(vec3 d);

  // ---- fists, bat and guns ----
  float lungeV = 0, stow = 0, stowT = 0;  // stow: the board is under his arm at 0 and on his back at 1
  vec3 chestOf(int i) const;
  bool gunOut() const { return isGun(hero.weapon); }
  bool pick(vec3 o, vec3 d, float range, float cone, int &npc, int &car, int &zom) const;
  // ---- weapons/firing.cpp: choosing, aiming, pulling the trigger ----
  ArmS arm;                         // how the weapon lies, and its moving parts, as of this tick
  int lastArm = WP_FISTS, tossArm = WP_GRENADE;  // the one before; what the quick throw throws
  float reloadT = -1, reloadD = 1, busy = 0;     // seconds into a reload, how long it takes; busy: the weapon has come down for it
  float sinceShot = 9, spinV = 0, hum = 0, bloom = 0, heatV = 0, drawT = 0, switchT = 9, cock = 0, tossT = -1, fuseT = 0;
  float climb = 0, climbed = 0, drift = 0;       // recoil still to come, and to go back
  float hitT = 9, killT = 9, scope = 0;          // since a shot of his found somebody; ended one of the dead. scope: 0..1 looking through the telescope
  bool hitHead = false, dry = false, quick = false, blade = false, steady = false;  // quick: thrown by the other key. steady: aiming on purpose
  bool glassed = false;  // looking through the telescope; glassTilt: what it has done to the camera, to be undone
  float glassTilt = 0;
  int cues = 0;
  int held() const { return quick ? tossArm : hero.weapon; }  // what is in his hand right now
  float tapT = 0;
  bool wantLoad = false;
  bool spent = false;                  // an empty case is still in the chamber
  void disarm();                       // hands off everything: he has something else to do
  bool choose(int w);
  void pickArm(const Input &in);
  void reload();
  void reloading(float dt);
  void throwing(const Input &in, float dt, bool free);
  void letFly();
  void saw(float dt, bool on);
  void recoil(float dt);
  void eject(int kind);
  void marked(bool head, bool ended);  // for the cross hairs
  vec3 muzzle() const;
  float slow() const;                  // how much heavy things hold him up
  int sweep(vec3 o, vec3 f, float reach, float arc, float dmg, float push, float force, int most, int w);
  void arms(const Input &in, float dt);
  float clipHit = 0;
  void swing(bool leg);
  void blow();
  void shoot();

  void softSpot(int i, vec3 at, vec3 d);

  float bullet(vec3 o, vec3 d, float range, float dmg, int by, int self, int w = -1, int pierce = 0);

  // ---- getting in and out ----
  vec3 stallP;
  float stallT = 0;
  bool swapped = false;  // where he last made headway on his way to a door
  static bool twoWheels(const Vehicle &c) { return c.s().cls != VC_CAR; }
  float homeSide(const Vehicle &c) const { return c.s().door.z < 0 ? -1.f : 1.f; }
  vec3 doorLocal(const Vehicle &c, float sd) const {
    const VehSpec &s = c.s();
    return twoWheels(c) ? vec3{s.seat.x + .05f, 0, sd * (s.half.z * .5f + .42f)} : vec3{s.door.x - .42f, 0, sd * (s.half.z + .34f)};
  }
  vec3 doorSpot(const Vehicle &c, float sd) const;
  int canEnter() const;
  void beginEnter(int i);
  void stopEnter();
  void giveUp();
  static Skel headFirst(Skel k, vec3 right);
  Skel seated(const Vehicle &c, const Look &look) const;
  static PoseKey mirrored(PoseKey k);
  vec3 handle(const Vehicle &c, float open) const;
  Skel ducking(const Vehicle &c, float yaw) const;
  void entering(const Input &in, float dt);
  void emptyOut(const Vehicle &c, float sd);
  void stopEnterOf(int i) {
    target = i;
    stopEnter();
  }
  float exitSide(const Vehicle &c) const;
  void beginExit();
  void leaving();
  float closeT = 0;
  int closing = -1;
  void bailOut();

  // ---- at the wheel ----
  void driving(const Input &in, float dt);

  // ---- knocked about ----
  void limp(const Input &in, float dt);
  // The end of the road: hospital or police station.
  struct Refuge {
    vec3 p;
    float yaw;
    const char *name;
  };
  static const Refuge &refuge(vec3 p, bool law);
  float black() const { return fadeT; }  // 0 clear .. 1 black, for the camera
  void ending(float dt);
  void events();
  void aboard(const Input &in);
  void offBail();

  void step(const Input &in, float dt);

  // ---- the picture of him ----
  BodyIn standing(float dt);
  BodyIn swimmer() const;
  void pose(float dt);
  Skel doorway(const Vehicle &c) const;
  void hold(BodyIn &b) const;
  // Where the carried skateboard is: under the arm, or across the back when both hands are busy.
  mutable bool put = false;  // the board is with the car or strapped to the bike, and stays there when he is thrown off
  bool carried(vec3 &p, quat &q) const;

  // ---- drawing, from the snapshot only ----
  void drawItem(const Skel &k, int item, vec3 aim = {0, 0, 0}, const ArmS *a = nullptr);
  void draw(MB &b, const Snap &s, const View &v);
  void torch(const Snap &s, const View &v);  // the lamp on his jacket
  void sight(const View &v, float a = 1) const;
  void write(Snap &s) const;
};
