// GRIDLOCK '02 - the dead, one by one: what the files of this folder share among themselves. The rest of the game only sees zombies.h
#pragma once

#include <cstdint>
#include <vector>

#include "../core/math.h"
#include "../core/random.h"
#include "../people/ragdoll.h"
#include "../world/solids.h"
#include "body.h"
#include "kinds.h"
#include "nav.h"
#include "pose.h"
#include "zombies.h"

enum ZomState : uint8_t {
  ZS_RISE,
  ZS_ROAM,    // about, or after somebody
  ZS_STRIKE,
  ZS_HOLD,
  ZS_CLIMB,
  ZS_AIR,
  ZS_FEED,
  ZS_SCREAM,
  ZS_THROW,
  ZS_CHARGE,
  ZS_SPEAK,
  ZS_DOWN,    // limp, but not for good
  ZS_GETUP,
  ZS_DEAD,    // limp, for good
  ZS_CORPSE,  // lies still, sinks away in the end
  ZS_ASH      // daylight
};
enum ZomPrey { ZT_NOBODY = -1, ZT_HERO = -2 };  // or an index into life.npc

struct Zom {
  bool on = false;
  int id = 0, kind = 0;
  ZomDress dress;
  int worn = 0;  // where the recording keeps the dress
  uint32_t seed = 1;
  float scale = 1;
  ZomState st = ZS_ROAM;
  float t = 0;  // seconds in this state
  vec3 p, v, flinch, face{1, 0, 0};
  float vy = 0, yaw = 0, phase = 0, sp = 0, lean = 0, reach = 0;
  float hp = 1, part[ZP_N] = {}, hat = 0, vest = 0;  // part: what each limb has taken so far; hat, vest: what the armour still stands
  int lost = 0;
  float burn = 0, shock = 0, char_ = 0, blood = .3f, ash = 0, rage = 0, glow = 1;
  int prey = ZT_HERO, preyId = 0;
  bool sees = false, hunts = true;
  float look = 0, cool = 0, trick = 0, voice = 0, drip = 0;  // trick: until the next scream, throw, charge or hop
  vec3 goal;
  float goalT = 0;  // where something was heard, and for how long it still matters
  int blow = 0;
  bool struck = false;
  float span = 1;  // how long this state lasts
  vec3 from, to;
  float rise = 0;  // height of a climb
  bool wall = false;  // came over an edge
  vec3 wallN;
  float wallT = 0, still = 0, stuck = 0;
  vec3 was;
  int sol = -1, car = -1;  // what is in the way
  bool air = false, wet = false;
  float top = 0;    // where a fall began
  int rag = -1;
  Skel limp;        // the joints while they are not posed
  int skel = -1;    // where the recording keeps them
  long skelAt = 0;
  int by = -1;
  float spill = 0;  // the pool under a corpse
  bool walks() const { return on && st < ZS_DEAD; }
  const ZomSpec &s() const { return ZOMS[kind]; }
  float radius() const { return .27f * scale * (kind == ZK_BLOATER ? 1.35f : 1.f); }
  bool legless() const { return kind == ZK_CRAWLER || lost & ZL_LEGS; }
};

struct ZomBit {  // something that flies: a limb, a lid, a clod, a rock
  bool on = false;
  int id = 0;
  enum Kind : uint8_t { LIMB, LID, CLOD, BOARD, ROCK } what = LIMB;
  int worn = 0;  // its dress, in the recording
  unsigned only = 0;
  vec3 c, p, v, w;  // c: its middle in the body's own pose
  quat q;
  float scale = 1, r = .06f, t = 0, char_ = 0, drip = 0;
  bool rest = false;
  int by = -1;
};
struct ZomPick {
  bool on = false;
  int id = 0;
  vec3 p;
  float t = 0;
  enum Kind : uint8_t { AMMO, CASH, MED } what = AMMO;
};
struct ZomGas {
  vec3 p;
  float t = -1, r = 3;
};

struct Horde {
  inline static const int LIVE = 96, ALL = LIVE + 64, BITS = 72, PICKS = 14, GAS = 6, RAGS = 22;
  Zom z[ALL];
  ZomBit bit[BITS];
  ZomPick pick[PICKS];
  ZomGas gas[GAS];
  Ragdoll rag[RAGS];
  int ragOf[RAGS];
  Rng r{6661};
  long tick = 0;
  int ids = 0, alive = 0, holders = 0;
  bool hand = false;       // a script put them there: they stay although it is day
  float debt = 0, wait = 0, holdT = 0, held = 0, pull = 0, alone_ = 0, sore = 0, spoke = 0, sayT = 6, murmur = 0;
  int mash = 0, said = -1;
  struct Turned {
    int npc, id;
    float t;
  };
  std::vector<Turned> turned;  // bitten people, and when they get up again
  std::vector<vec4> told;      // explosions that have already been dealt with: place and time
  bool still = false, alone = false;          // a script wants to look at them; or wants them after nobody but the player
  float throat[9] = {}, blows = 0;  // when each of the voices that may sound at once is done; how many other noises lately
  float ms[3] = {};            // what stepping, posing and recording cost lately

  Zom *spawn(int kind, vec3 p, float yaw, int body = -1);  // null when the place is full
  int slot(bool dead);
  void drop(int i);
  // spawning
  void people(float dt);
  int pickKind();
  bool arrive(int kind);
  bool within(int kind);
  bool hidden(vec3 p) const;
  void burstOut(Zom &a, int how);  // 0 asphalt: a manhole, 1 earth, 2 stairs, 3 over an edge
  // behaviour
  void think(Zom &a, int i, float dt);
  void move(Zom &a, vec3 want, float speed, float dt);
  void fallOrStand(Zom &a, float dt);
  bool obstacle(Zom &a, vec3 d);
  void state(Zom &a, ZomState s, float span = 1);
  void strike(Zom &a);
  void wound(float d);  // the player, by their hands and teeth
  vec3 preyAt(const Zom &a, float &gap, vec3 &hull) const;
  void apart(float dt);
  void traffic(float dt);
  void grab(float dt);
  void pry(float dt);
  void hear();
  void feelFire(Zom &a, int i, float dt);
  void voice(Zom &a, float dt);
  void herald(Zom &a, float dt);
  // harm
  bool harm(int i, ZomPart part, vec3 at, vec3 dv, float dmg, int weapon, int by);
  void sever(Zom &a, int what, vec3 dv);
  void die(int i, vec3 at, vec3 dv, int weapon, int by, bool head);
  void limpen(Zom &a, vec3 v, vec3 spin, bool dead);
  void pop(int i);  // a bloater bursts
  void limps(float dt);
  void bits(float dt);
  void picks(float dt);
  void gases(float dt);
  ZomBit *newBit(ZomBit::Kind k, vec3 p, vec3 v, float r);
  void bleed(vec3 p, vec3 dir, float k);
  void splat(vec3 p, float rad, float k);
  ZomPose poseOf(const Zom &a) const;
  Skel skelOf(const Zom &a) const;
  vec3 chest(const Zom &a) const;
  void say(int line);
  void cry(int sfx, vec3 p, float vol, float pitch = 1);  // noiseAt, with a limit on how many sound at once
  void turn(float dt);                                    // the bitten get up again
  void fade(Zom &a, int i, float dt);                     // corpses and ash
};
inline Horde horde;

// ---- the recording ------------------------------------------------------------
struct ZomFrameBody {
  int16_t slot;
  uint8_t kind, move, reach, blood, char_, ash, glow, shock, a;
  int16_t lost;
  int8_t lean, fx, fz;
  int id;
  uint32_t seed;
  int dress, skel;
  vec3 p;
  float yaw, phase, speed, b, scale;
};
struct ZomFrameBit {
  int id;
  uint8_t what, pick, char_, pad;
  int dress;
  unsigned only;
  vec3 c, p;
  quat q;
  float scale;
};
struct ZomTape {
  inline static const int FRAMES = 30 * 34, BODIES = 1 << 17, BITS = 1 << 16, SKELS = 1 << 15, DRESSES = 1024;
  static constexpr float STEP = 1 / 30.f;
  struct Frame {
    float t;
    long body, bit;
    int bodies, bits;
    ZomGas gas[Horde::GAS];
  };
  std::vector<Frame> frame;
  std::vector<ZomFrameBody> body;
  std::vector<ZomFrameBit> bit;
  std::vector<int16_t> skel;  // J_N * 3 each, in millimetres from the pelvis' own place
  std::vector<vec3> skelP;
  std::vector<ZomDress> dress;
  long frames = 0, bodies = 0, bits = 0, skels = 0;
  int dresses = 0;
  void clear();
  void write(float t);
  int put(const Skel &k, int at);
  Skel get(int at) const;
  int wear(const ZomDress &d) {
    dress[dresses % DRESSES] = d;
    return dresses++ % DRESSES;
  }
  bool find(float t, const Frame *&a, const Frame *&b, float &k) const;
};
inline ZomTape zomTape;

extern const char *const BIJAN_LINES[];
extern const int BIJAN_N;
