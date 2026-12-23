// GRIDLOCK '02 - what flies, burns, sticks and crackles after a trigger has been pulled
// Fixed pools; what is seen comes out of a recording of its own, looked up at the time of the picture, so that replays show it as it was.
#pragma once
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/gpu_mesh.h"
#include "render/mesh.h"
#include "zombies/zombies.h"

struct Snap;
struct View;

// The first thing along a shot, whatever it is. At most one of car, npc and zom is set, or hero.
struct Struck {
  float t = 0;
  vec3 p;
  int sol = -1, car = -1, npc = -1, zom = -1;
  ZomPart part = ZP_CHEST;
  bool hero = false, head = false, land = false;  // land: it ended on the city
  bool any() const { return sol >= 0 || car >= 0 || npc >= 0 || zom >= 0 || hero || land; }
};
// by: DriverKind; self: the pedestrian who fired, or -1. pass: up to 8 bodies already gone through, NPCs as they are, the dead + 1000.
Struck strike(vec3 o, vec3 d, float range, int by, int self, const int *pass = nullptr, int passed = 0);
// Everybody dead within reach whose direction is within arc of f, nearest first. Returns how many.
int deadNear(vec3 o, vec3 f, float reach, float arc, int *out_, int most);

enum ShotKind { PJ_GRENADE, PJ_MOLOTOV, PJ_SHELL, PJ_ROCKET, PJ_NAIL, PJ_N };

struct Shots {
  enum { MAX = 40, FIRES = 72, BOLTS = 128, NAILS = 200, WAVES = 24, PINS = 12, GOBS = 48, HOT = 24, FRAMES = 900, EVERY = 4 };
  struct Shot {
    int kind = -1, by = 0, id = 0;
    vec3 p, v, ax{0, 0, 1};
    float t = 0, fuse = 0, a = 0, w = 0, dmg = 1, tail = 0;
    bool calm = false;
  } s[MAX];
  struct Fire {
    vec3 p;
    float r = 0, t0 = -1e9f, t1 = -1e9f, tick = 0;
    int by = 0;
  } fire[FIRES];
  struct Bolt {
    vec3 a, b;
    float t = -1e9f, w = 1;
    uint32_t seed = 0;
  } bolt[BOLTS];
  struct Nail {
    vec3 p, d;
    float t0 = -1e9f, t1 = -1e9f;
  } nail[NAILS];
  struct Wave {
    vec3 p;
    float t = -1e9f, k = 1, floor = 0;  // floor: the ground below
  } wav[WAVES];
  struct Pin {
    int npc = -1, id = -1, joint = 0;
    vec3 at;
    float t = 0;
  } pin[PINS];  // somebody nailed to something
  struct Gob {
    vec3 p, v;
    float t = -1;
    int by = 0;
    float dps = 1;
    bool lit = false;
  } gob[GOBS];  // burning fuel in the air
  struct Hot {
    int npc = -1, id = -1, by = 0;
    float t = 0, tick = 0;
  } hot[HOT];  // passers-by on fire
  int fires = 0, bolts = 0, nails = 0, waves = 0, pins = 0, gobs = 0, ids = 0;
  float scorch = 0;  // until the fire under him bites again
  Rng r{1812};

  void launch(ShotKind k, vec3 p, vec3 v, float fuse, int by, float dmg = 1);
  void ignite(vec3 p, float rad, float secs, int by, bool splash = false);  // burning ground. splash: with smaller patches round about
  void spray(vec3 p, vec3 v, float dps, int by);                            // one gob out of the flamethrower
  void zap(vec3 a, vec3 b, float w = 1);                                    // only what is seen of it
  void arc(vec3 muzzle, vec3 dir, float range, float dmg, int hops, int by);
  void wave(vec3 p, float power);
  void burning(int npc, int by, float secs);
  vec3 path(ShotKind k, vec3 p, vec3 v, float t) const;  // where it will be, for the preview
  float burningAt(vec3 p) const;                         // 0..1, for anybody who would rather walk around it
  void clear();
  void step(float dt);
  void draw(MB &b, const Snap &sn, const View &v);

 private:
  struct Rec {
    vec3 p;
    int16_t id, kind;
    int16_t ax[3], a;
  };
  struct Frame {
    float t = -1e9f;
    int n = 0;
    Rec r[MAX];
  };
  std::vector<Frame> tape;
  long at = 0, tick = 0;
  GpuMesh nailMesh, shellMesh, rocketMesh;
  void record();
  void end(Shot &q, vec3 n);
  bool bounce(Shot &q, float dt, float rad, vec3 &n);
  void nailed(Shot &q, const Struck &h, vec3 d);
};
inline Shots shots;
