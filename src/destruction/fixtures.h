// GRIDLOCK '02 - street furniture that bullets, axes and blasts can break, and that stays broken
// Lamps, letter boxes and the like are knocked over by physics/impulses (topple). This keeps count of what each has taken, knows how the big ones go (a tree
// splinters and falls across the road, a bus shelter loses its glass and then folds up), and breaks them again when their tile comes back from being away.
#pragma once
#include <cstdint>
#include <vector>

#include "../core/math.h"
#include "../core/random.h"
#include "../render/gpu_mesh.h"
#include "skin.h"

struct Snap;
struct View;
struct Tile;
struct Prop;

struct Fixtures {
  struct Loss {
    int kind = 0, prop = -1;  // prop: its index while the tile is loaded
    vec3 p;
    float yaw = 0, hurt = 0, last = 0;
    float dark = 1e9f, bare = 1e9f, down = 1e9f;  // lamp shot out, glass gone, the whole thing down: when
    float rise = 1e9f;                            // when what fell begins to stand up again
    float lean = 0, fire = -1;                    // which way a tree fell; seconds until the gas in a food cart goes up
    int sol = -1, by = -1;                        // the trunk across the road
    bool felled = false, landed = false, gone = false;  // felled: draws itself lying; gone: being repaired
  };
  std::vector<Loss> loss;
  std::vector<Skin::Tri> look[64];  // surfaces of the prototypes, made when first asked for
  GpuMesh stump, top[3], foot[3], leaf[3];  // stump: splinters; top, foot: what falls of a tree and what stays in the ground
  Rng r{8080};
  bool busy = false;

  void init();
  bool surface(int prop, vec3 o, vec3 d, float range, SkinHit &h);
  void hit(int prop, vec3 at, vec3 dir, float force, int by);
  void blast(vec3 p, float radius, float power, int by);
  void flew(vec3 o, vec3 d, float t);  // a bullet on its way: street lamps
  void shaken(vec3 p, float speed);    // something heavy hit something here: lamps flicker
  void fallen(int prop);               // World::breakProp tells
  void tileIn(const Tile &t);          // World::commit and drop tell
  void tileOut(const Tile &t);
  void step(float dt);
  void draw(const Snap &s, const View &v);
  bool dead(vec3 head, float t) const;  // the traffic light whose post is down
  void mend();
  void tidy(vec3 eye, vec3 fwd);        // mended ones stand up again when nobody looks

 private:
  int entry(int prop);
  void fell(Loss &q, vec3 dir);
  void fold(Loss &q, vec3 dir);
  void apply(Loss &q);
  static float bent(const Loss &q, float t) { return 1 - smooth(q.rise, q.rise + 2.6f, t); }
  bool mending = false;
};
inline Fixtures fixtures;
