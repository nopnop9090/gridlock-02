// GRIDLOCK '02 - police and gangsters: what they are
// Wanted stars, officers on foot and in cars, roadblocks, a helicopter,
// and the gangsters that missions call in. The code is in src/police.
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "render/view.h"
#include "people/skeleton.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"
#include "people/ragdoll.h"
#include "ai/pilot.h"

inline const int LAW_N = NPC_ALL - NPC_N;
enum ActorRole { AR_COP, AR_SWAT, AR_THUG };

struct Actor {  // slot k is person NPC_N + k for everybody else (life.npc, Snap::npc, `who` of an event)
  enum Job {
    BEAT,
    HUNT,
    BOARD,
    POST,
    FLEE
  };  // walking his round or standing about; after the player; back to his car; keeping to a spot and shooting from there; running for his life
  bool on = false, hostile = false, out = false;
  int id = 0, role = AR_COP, job = BEAT, unit = -1, weapon = WP_PISTOL, rag = -1, turn = 0, blow = 0, shots = 0,
      block = -1;  // out: he will not get up again. unit: the car he belongs to. turn: which way round he goes about an obstacle
  vec3 p, v, post, dir, at;
  float yaw = 0, sp = 0, phase = 0, hp = 1, react = 0, t = 0, probe = 0, think = 0, fire = 1, aim = 0, pitch = 0, kick = 0, hold = 0, stun = 0, swing = -1,
        struck = -9, lost = 9, downT = 0, crouch = 0, duck = 0, beat = 0, flash = 0, sayT = 0;
  bool sees = false, open = true;
  const char *say = nullptr;
  Look look;  // at: what the gun points at. hold: seconds of having a grip on the suspect. lost: seconds since he saw him. duck: seconds left behind cover.
              // open: his last look along the barrel showed nothing in the way
  bool gun() const { return weapon >= WP_PISTOL; }
};

struct Squad {  // a car with people in it who act together
  enum Task { PATROL, CHASE, BLOCK, LEAVE, CROOK, ANSWER };
  bool on = false, law = true, boots = false;
  int car = -1, crew = 2, task = CHASE, rank = 0, weapon = WP_PISTOL, foe = -1;
  uint32_t gen = 0;
  Pilot pilot;
  float t = 0, still = 0, fire = 2, over = 0, toT = 0;
  vec3 to, was;  // crew: how many are inside; boots: a Boot Boy's crew; rank: 0 the closest pursuer; foe: vehicle it is after, -1 the player; CROOK: runs from
                 // the police; ANSWER: somebody has called them to that place. was: velocity a tick ago
};

struct Chopper {
  bool on = false, down = false;
  vec3 p, v, beam, via;
  quat q;
  float yaw = 0, hp = 1, rotor = 0, t = 0, think = 0, fire = 3;
};

struct Police {
  inline static const int UNITS = 14, STRIPS = 4;
  Actor a[LAW_N];
  Squad u[UNITS];
  Ragdoll rag[RAG_ALL - RAG_N];
  int ragOf[RAG_ALL - RAG_N];
  Chopper heli;
  LawS::Strip strip[STRIPS];
  float stripT[STRIPS] = {};
  Rng r{9111};
  Look faces[64];
  int ids = 0;
  uint8_t holes[VEH_MAX] = {};
  uint32_t holesGen[VEH_MAX] = {};
  struct Report {
    float t, stars;
    int least;
    vec3 p;
  };
  std::vector<Report> calls;
  vec3 last, heroV;
  float unseen = 0, evade = 0, shown = 0, armed = 0, fought = 0, crimeT[4] = {}, spawnT = 0, blockT = 12, heliT = 0, rankT = 0, crookT = 140, answerT = 0,
        hurtT = 0, hp0 = 1, talkT = 0, beatT = 0;
  uint32_t known = 0;
  int shooters = 0, melee = 0, quick = 0;
  long tick = 0;
  bool off = false;         // zombie time: nobody comes, whoever is there goes home
  float cap = 5, grip = 1;  // faces: looks by person number, so that a replay can still show who has left. last: where he was last seen; unseen: seconds ago;
                            // evade: 0..1 of the way to being forgotten; armed, fought: seconds left of "he has a gun", "he hits back"; known: the car they
                            // look for; quick: cars that come at once, after them a lost one takes its time to be replaced. Set by a running job every tick:
                            // cap: no more stars than this; grip: how many times longer an arrest takes

  // ---- for everyone else ----
  void init() {
    for (int &i : ragOf) i = -1;
  }
  void step(float dt);
  void write(Snap &s) const;
  void draw(MB &b, const Snap &s, const View &v);
  void crime(
      float stars, int least, vec3 p,
      bool certain = false);  // something the law minds: adds stars (fewer the more there are), at least `least`, if anybody saw it; certain: no witness needed
  void raise(float stars, int least) { hero.heat = std::max(hero.heat, std::min(cap, std::max(hero.heat + stars / (1 + .45f * hero.heat), least - .7f))); }
  void clear();  // resprayed, changed, forgiven: nobody looks for him any more
  void bribe();
  int thug(vec3 p, float yaw, int weapon, const Look &k, bool hostile = true,
           float hp = .6f);  // a gangster on foot; hostile: attacks on sight, else only when provoked. Returns his person number or -1
  int gang(int kind, vec3 p, float yaw, int crew, int weapon);  // a car full of them that hunts the player. Returns the vehicle or -1
  void enlist(int car, int crew);                               // a mission car whose Boot Boys come after the player from now on, bare-knuckled
  void rouse(int who, const char *s);
  void callOff();  // the gangsters of a job go home
  bool alive(int who) const { return who >= NPC_N && who < NPC_ALL && a[who - NPC_N].on && !a[who - NPC_N].out; }
  void dismiss(int who);
  void puncture(int car, int wheel);
  bool wanted() const { return hero.heat > 0; }
  bool hunted() const { return hero.heat > 0 && unseen < 1.2f; }

  // ---- inside ----
  int person(int role, vec3 p, float yaw, int weapon, int unit = -1);
  void dress(int k, const Look &l);
  void drop(int k);
  void hit(int k, vec3 at, vec3 dv, float dmg);
  void hear();
  void watch(float dt);
  void spotted();
  void bust();
  int witness(vec3 p);
  void say(Actor &n, const char *s, float t = 1.6f);
  void act(int k, float dt);
  void brawl(int k, vec3 h, float d, float dt);
  void shootout(int k, vec3 h, float d, float dt);
  void go(Actor &n, vec3 to, float sp, float dt, bool face = true);
  vec3 course(Actor &n, vec3 d, float L);
  void shoot(int k);
  bool lineFree(vec3 o, vec3 to, int self);
  vec3 outOfCars(vec3 p, float r);
  vec3 mark(bool tyre = false);
  int unit(int kind, vec3 p, float yaw, int crew, int task);
  void drive(int i, float dt);
  void getOut(int i);
  void dispatch(float dt);
  bool spot(float r0, float r1, int side, vec3 &p, float &yaw);
  bool adopt();
  int room();
  void barricade(float left);
  void crooks();
  void answer(vec3 p);
  void stroll(Actor &n, float d, float dt);
  void tyres(float dt);
  void fly(float dt);
  int insiders(int i) const;
  static vec3 eye(const Actor &n) { return n.p + vec3{0, 1.6f - .55f * n.crouch, 0}; }
};

inline Police police;
Look thugLook(Rng &r, int gang = 0);
Look bootLook(Rng &r);

// an officer or gangster is struck: see the police module
void lawHit(int i, vec3 at, vec3 dv, float dmg);
