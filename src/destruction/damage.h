// GRIDLOCK '02 - the memory of every hole in the city
// The houses are baked into big meshes, so nothing is cut out of them. Instead there is a list of damage: points on surfaces with a radius and a depth. Those
// near the eye go to the graphics card in two small textures, a grid over the map says which of them reach a place, and the material shader
// (assets/shaders/damage.glsl) carves what is there: craters down to the bricks and the steel, broken panes with the room behind them, potholes, dents, soot.
// Every point knows when it was made and when it was mended, so a replay shows a wall whole until the shot.
#pragma once
#include <cstdint>
#include <vector>

#include "../core/math.h"
#include "skin.h"

// CHIP: a bullet. CRATER: a bowl. BREACH: right through the wall. GLASS: a pane with a hole, or what is left of it in the frame. SCORCH: soot only
enum DmgKind : uint8_t { DK_CHIP, DK_CRATER, DK_SCORCH, DK_BREACH, DK_GLASS };

struct Dmg {
  vec3 p, n;
  float R = 0, D = 0;       // radius and depth of the bowl
  float G = 0, soot = 0;    // reach of the hole in glass, of the soot
  vec4 rect{0, 0, 0, 0};    // the pane around p: along from, to, up from, to
  float seed = 0;
  float born = 1e9f, gone = 1e9f, mend = 1e9f;  // gone: replaced by something bigger at this moment. mend: starts to close
  DmgKind kind = DK_CHIP;
  bool on = false;
  float reach() const { return std::max(std::max(R * 2.1f, soot), kind == DK_GLASS ? sqrtf(rect.y * rect.y + rect.w * rect.w + rect.x * rect.x + rect.z * rect.z) + .1f : 0.f); }
};

struct DamageField {
  inline static const int CAP = 4096, SHOWN = 512, CELLS = 128, ROWS = 32, PER = 40;
  static constexpr float CELL = 2, HEAL = 5, KEEP = 40;  // metres; seconds a hole takes to close, and that it is remembered for replays afterwards
  std::vector<Dmg> d;
  int next = 0, count = 0;  // count: alive now
  long version = 0;
  int shown = 0;

  void init();
  void clear();
  int add(Dmg q);                                       // returns its index
  int chip(const SkinHit &h, float R, float D);         // a bullet; many close together become a crater. Returns the index
  int crater(vec3 p, vec3 n, float R, float D, float soot, bool through);  // one more blast close to an old hole makes that one bigger
  int glass(const Pane &q, vec3 at, float G);           // returns -1 when this pane was gone already
  float broken(const Pane &q) const;                    // 0 whole .. 1 nothing left
  void mendAll(float after);                            // everything closes, each a little later than its neighbour
  void forget(vec3 p, float beyond, float older);       // old damage far away is repaired while nobody looks
  void upload(vec3 eye, float t);                       // once per picture

 private:
  uint32_t dat = 0, idx = 0;
  vec3 lastEye{1e9f, 0, 0};
  long lastV = -1;
  float lastT = -1;
  bool moving = false;  // something grows or closes just now
  float seed();
  uint32_t dice = 0x9e3779b9u;
};
inline DamageField damageField;
