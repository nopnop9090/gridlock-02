// GRIDLOCK '02 - one instant of the world, for drawing and replays
#pragma once
#include <cmath>
#include <cstdint>

#include "core/math.h"
#include "people/skeleton.h"
#include "vehicles/vehicle.h"
#include "weapons/arsenal.h"

// ---- one instant of the world -----------------------------------------------
// Everything that moves is written into a Snap each tick. The live view and the replay both draw from interpolated Snaps, so a replay shows exactly what
// happened.

inline const int NPC_N = 72, NPC_ALL = NPC_N + 26, BIRD_N = 20,
                 FAR_N = 320;  // people from NPC_N to NPC_ALL belong to the police module: officers and gangsters

enum SnapFlag {
  SNF_GROUND = 1,
  SNF_GRIND = 2,
  SNF_METAL = 4,
  SNF_WET = 8,
  SNF_BAIL = 16,
  SNF_MANUAL = 32,
  SNF_LAND = 64,
  SNF_BRAKE = 128,
  SNF_BOARD = 256,
  SNF_HIDE = 512
};  // BOARD: draw the skateboard. HIDE: the player is inside something closed

enum PMode {
  PM_FOOT,
  PM_BOARD,
  PM_CAR,
  PM_BIKE,
  PM_RAGDOLL,
  PM_SWIM,
  PM_ENTER
};  // PM_BIKE: motorcycles and bicycles. PM_ENTER: climbing in or out, nobody steers

struct NpcS {
  vec3 p;
  float yaw = 0, phase = 0, speed = 0, react = 0, cheer = 0, phone = 0, talk = 0, clap = 0, gaze = 0;
  int16_t id = -1, pose = 0;
  float a = 0, b = 0;
  int16_t look = -1;
  int8_t hold = 0, kit = 0;
  vec3 pet;
  float petYaw = 0, petPh = 0;
  int16_t item = 0;
};  // id: which person (stable while they exist), -1 empty. pose: PoseKind, a and b its parameters. look: index into gWardrobe. hold, kit: what the hands do
    // and carry (HD_ and KT_ in people/carry.h). pet: the dog on the leash

struct FarS {
  int16_t link = -1, look = 0, id = 0;
  int8_t lat = 0;
  uint8_t kit = 0;
  float s = 0;
};  // somebody too far off to matter: s metres along a link of life.net, lat sixteenths of a metre to the right. kit: KT_ and FG_ bits

struct BirdS {
  vec3 p;
  float yaw = 0, flap = 0, fly = 0, peck = 0;
};

struct RagS {
  int16_t npc = -1;
  Skel k;
};                                                 // a limp body: npc is the slot in Snap::npc it belongs to

inline const int RAG_N = 10, RAG_ALL = RAG_N + 6;  // the last ones are the police module's too

struct LawS {
  vec3 p, beam;
  quat q;
  float rotor = 0;
  bool heli = false;
  int16_t armour[6] = {-1, -1, -1, -1, -1, -1};
  struct Strip {
    vec3 p;
    float yaw = 0, half = 0;
  } strip[4];
};  // the police helicopter and where its light falls, vehicles with police livery bolted on, and spike strips (half 0: none)

enum PoseKind {
  PK_NONE,
  PK_RAGDOLL,
  PK_COWER,
  PK_RUN,
  PK_AIM,
  PK_PUNCH,
  PK_SIT,
  PK_DRIVE,
  PK_HANDSUP,
  PK_FALLEN,
  PK_ENTER
};  // NpcS::pose. RAGDOLL: a = index into Snap::rag

// The weapon in his hands, for drawing. dir, up: how it lies when both hands hold it, dir 0 when it just follows the fist.
struct ArmS {
  vec3 dir, up;
  float reload = -1, turn = 0, work = 0, glow = 0;
};  // reload: 0..1 through it, -1 not. turn: angle of barrels or chain. work: 1 just fired .. 0 the slide, pump or bolt is home. glow: heat, charge

struct Snap {
  float t = 0, hour = 17;
  Skel sk;
  vec3 boardP;
  quat boardQ;
  vec3 pos, vel, up{0, 1, 0};
  float heading = 0, shake = 0;
  int flags = 0, mode = PM_BOARD, veh = -1, item = 0;
  vec3 aim;  // item: what is in the player's hand (ITEM_ bits); aim: where he points a gun, 0 when he does not
  ArmS arm;
  NpcS npc[NPC_ALL];
  BirdS bird[BIRD_N];
  VehS veh_[VEH_MAX];
  DebS deb[DEB_N];
  RagS rag[RAG_ALL];
  FarS far[FAR_N];
  LawS law;
};

inline float lerpAng(float a, float b, float t) { return a + wrapPi(b - a) * t; }
void mixSnap(Snap &o, const Snap &a, const Snap &b, float t);

// The player, as every other system sees them. p, v and yaw are right in every mode.
struct Hero {
  PMode mode = PM_BOARD;
  vec3 p{-33, 0, -1}, v;
  float yaw = 0;
  int veh = -1;
  float hp = 1, armor = 0, stamina = 1;
  long cash = 40;
  float heat = 0;
  int weapon = WP_FISTS, ammo[WP_N] = {}, mag[WP_N] = {};  // ammo: in the pockets; mag: in the weapon
  bool has[WP_N] = {true};
  Upgrades up[WP_N];
  uint32_t kept = 0;  // bought, not found: he has them back after hospital
  bool dead = false, busted = false;
  float deadT = 0, aim = 0;
  vec3 look{1, 0, 0};  // heat: 0..5 stars; look: where the camera points
  int stars() const { return (int)ceilf(heat - .01f); }
  bool riding() const { return mode == PM_CAR || mode == PM_BIKE; }
  void hurt(float a);
};

inline Hero hero;
