// GRIDLOCK '02 - what zombie time looks and feels like: the sky, the picture, the walls, and THE BIJAN, which is only ever sensed
#pragma once

#include <deque>
#include <string>
#include <vector>

#include "../core/math.h"
#include "../core/random.h"
#include "../render/gpu_mesh.h"
#include "../render/mesh.h"

struct Snap;
struct View;

struct Atmosphere {
  void init();       // meshes of the painted words, once, with a GL context
  void start();
  void stop();
  void step(float dt);
  void tear(float k, float seconds);  // the picture tears for a moment, k 0..1
  void pop(vec3 p, const std::string &s, bool strong);  // a figure that rises from where somebody fell
  void draw(MB &b, const Snap &s, const View &v);
  // where it is in the sky, for tests: -1 wherever it likes, else a heading in degrees
  float pinned = -1;
  float stare = 0;   // seconds he has been looking straight at it

  struct Pop {
    vec3 p;
    std::string s;
    float t;
    bool strong;
  };
  std::deque<Pop> pops;

 private:
  Rng r{77};
  float tearK = 0, tearT = 0, tearD = 1, away = 0, bearing = 0, toBearing = 0, wideNow = 0, cutT = 12, hintT = 100, pagerT = 60, blinkT = 0, crawl = 0, tick_ = 0;
  // words on the walls. One place in each cell of a grid over the city, worked out once the houses there are loaded
  struct Tag {
    int cell = -1, art = 0;
    vec3 p;
    float yaw = 0, size = 1, need = 0;
  };
  std::vector<Tag> tags;
  std::vector<int> looked;
  int seenVer = -1;
  GpuMesh art[8];
  void sky(float dt);
  void choose(bool first);
  void hints(float dt);
  void walls();
  static bool missionsQuiet();
};
inline Atmosphere atmosphere;

void paintNight();  // signs and words of zombie time, into the atlas with all the others
inline vec4 tName, tWords[8], tClinic, tDepot[8], tClosed;
