// GRIDLOCK '02 - the dead: who they are, where they come from, what they do. What the rest of the game may ask of them.
#pragma once

#include "../core/math.h"
#include "../render/mesh.h"

struct Snap;
struct View;

enum ZomKind { ZK_SHAMBLER, ZK_RUNNER, ZK_CRAWLER, ZK_BLOATER, ZK_SCREAMER, ZK_RIOT, ZK_BRUTE, ZK_SKATER, ZK_HERALD, ZK_N };
enum ZomPart { ZP_HEAD, ZP_CHEST, ZP_ARM_L, ZP_ARM_R, ZP_LEG_L, ZP_LEG_R, ZP_N };
struct ZomHit {
  int i = -1;
  float t = 1e9f;
  ZomPart part = ZP_CHEST;
  vec3 p;
};

struct Zombies {
  float gore = 2;              // 0 no blood and nothing comes off, 1 a little of both, 2 all of it. The only place that decides
  void init();                 // meshes, once, with a GL context
  void clear();                // all gone at once
  void crumble();              // daylight: those that are left fall to ash within a few seconds
  void step(float dt);         // spawns while night.hunting(), hunts, bites
  void draw(MB &b, const Snap &s, const View &v);  // reads its own recording at s.t, so replays show them too
  ZomHit ray(vec3 o, vec3 d, float range) const;   // nearest one hit by a shot
  // dmg: 1 is what kills a plain shambler by a chest hit. dv: push. weapon: Weapon or -1. by: DriverKind. Returns true if that ended it.
  bool hit(int i, ZomPart part, vec3 at, vec3 dv, float dmg, int weapon, int by);
  void blast(vec3 p, float radius, float power, int by);
  void burn(vec3 p, float radius, float dps, int by);  // called every tick for a patch of fire
  void shock(int i, float seconds);                    // arc gun: held in place, twitching
  int nearest(vec3 p, float range, vec3 dir = {}, float cone = -1) const;  // -1 if none
  vec3 at(int i) const;                                                   // the middle of the chest
  bool alive(int i) const;
  void noise(vec3 p, float loud);  // metres it carries; the dead come to look
  int count() const;               // still walking
};
inline Zombies zombies;
