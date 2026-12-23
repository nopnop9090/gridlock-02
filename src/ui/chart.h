// GRIDLOCK '02 - the city plan: drawing it
// One drawing of the whole city as soft-edged polygons, built once from
// gMap, turned and scaled on the GPU. The radar is a round window onto it,
// the big map the same drawing with names, a legend and a pin.
#pragma once
#include <algorithm>
#include <cstdint>
#include <future>
#include <string>
#include <vector>

#include "platform/gl.h"
#include "core/math.h"
#include "render/program.h"
#include "render/view.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "game/snapshot.h"
#include "ui/dash.h"
#include "ui/ink.h"
#include "ui/ink_draw.h"

extern const char VS_PLAN[];  // assets/shaders/plan.vert.glsl
extern const char FS_PLAN[];  // assets/shaders/plan.frag.glsl

struct Chart {
  struct V {
    float x, z, nx, nz, w, least, out;
    uint8_t c[4];
  };  // the corner moves along n by w metres, by `least` pixels at the least, and half a pixel in or out for the soft edge
  static constexpr unsigned WATER = 0x16384a, ROAD = 0x9b958d, WALK = 0x4b4850, LAND = 0x46444b, GREEN = 0x3c6334, SAND = 0x7d6c4a, WAY = 0xfbb51c,
                            HOT = 0xd9b98a;
  std::vector<V> vb;
  GLuint vao = 0, vbo = 0, rao = 0, rbo = 0;
  GLsizei n = 0, rn = 0;
  Prog prog;
  struct Part {
    vec2 c;
    float r;
    GLint first;
    GLsizei n;
  };
  std::vector<Part> part;
  std::vector<GLint> from;
  std::vector<GLsizei> many;
  struct Mark {
    const char *name;
    vec2 p;
    int tier;
  };
  std::vector<Mark> marks;
  std::vector<Blip> fixed;  // names on the big map; places that are always on it

  // ---- drawing it ----
  void put(vec2 p, vec2 q, float w, float least, float out, vec4 c) {
    V v{p.x, p.y, q.x, q.y, w, least, out, {Ink::b8(c.x), Ink::b8(c.y), Ink::b8(c.z), Ink::b8(c.w)}};
    vb.push_back(v);
  }
  void fill(const Poly &q, vec4 c);
  void rect(float x0, float z0, float x1, float z1, vec4 c) { fill({{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}}, c); }
  void disc(float x, float z, float r, vec4 c, float ry = -1);
  void band(const std::vector<vec2> &p, float hw, float least, vec4 c);
  static std::vector<vec2> flatten(const std::vector<vec3> &p, float ext = 0);

  void build();
  void special(const Block &b);
  void cut(vec2 at, float r) {
    GLint a = part.empty() ? 0 : part.back().first + part.back().n;
    if ((GLint)vb.size() > a) part.push_back({at, r, a, (GLsizei)((GLint)vb.size() - a)});
  }  // closes a piece of the drawing that can be left out when it is far away
  void init();

  // ---- views ----
  struct Eye {
    vec2 at{0, 0};
    float k = 1, a = 0;
    vec2 mid{0, 0};
    vec2 to(vec2 w) const;
    vec2 back(vec2 q) const;
  };                                        // world point `at` lands on `mid`, k canvas units to the metre, turned by a
  void render(const Eye &e, float round);

  // ---- the way to go: worked out beside the frame, since it can take milliseconds ----
  std::vector<vec3> way;
  std::future<std::vector<vec3>> job;
  float wayT = 9;
  vec3 wayTo{1e9f, 0, 0}, wayAsk{1e9f, 0, 0};
  size_t wayAt = 0;
  void routing(float dt, vec3 from, vec3 head);

  // ---- blips ----
  static int iconOf(int b);
  static bool pale(unsigned c) {
    vec3 k = rgb(c);
    return k.x * .3f + k.y * .6f + k.z * .1f > .42f;
  }
  void blip(float x, float y, const Blip &b, float t, float sz, float dy = 0, float a = 1);
  float zoom = 150, lead = 0;
  double clock = 0;
  void radar(const Snap &s, const View &v, float dt, float cx, float cy, float r, float a);

  // ---- the big map ----
  vec2 look{0, 0}, cur{640, 360};
  float mag = .3f, magTo = .3f, openT = 0;
  bool drag = false, moved = false;
  vec2 grabAt{0, 0}, grabLook{0, 0};
  Eye eye;
  std::string flash;
  float flashT = 9;
  struct Box {
    float x, y, w, h;
  };
  std::vector<Box> used;
  bool room(float x, float y, float w, float h, bool keep = true);
  float least() const { return std::max(ink.H / (MAP_Z1 - MAP_Z0 + 60), ink.W / (MAP_X1 - MAP_X0 + 260)); }
  void open(vec3 p);
  int steer(float dt, vec2 mv, float zm, float wheel, vec2 mouse, bool mouseMoved, bool press, bool click, bool ok);
  Eye view() const;
  void name(Face f, float sz, vec2 at, vec4 c, const std::string &s, float rot, float track, float pad = 3, bool must = false, float ol = 2);
  void big(const Snap &s, float dt);
};
