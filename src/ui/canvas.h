// GRIDLOCK '02 - text and flat shapes on a 720-high canvas
#pragma once
#include <string>
#include <vector>

#include "platform/gl.h"
#include "core/math.h"

// ---- HUD text and shapes, in a virtual 720-high canvas ----------------------
enum Font { T_COND, T_MARK, T_VCR, T_COUNT };

struct UI {
  struct V {
    float x, y, u, v, r, g, b, a;
  };
  struct Glyph {
    float u0, v0, u1, v1, w, h, ox, oy, adv;
  };
  std::vector<V> vb;
  Glyph gl[T_COUNT][96];
  float cap[T_COUNT];
  float W = 1280, H = 720;
  static constexpr float BAKE = 88;
  void init();
  static void words();
  void quad(vec2 a, vec2 b, vec2 c, vec2 d, vec4 t, vec4 ca, vec4 cb);
  void rect(float x, float y, float w, float h, vec4 c) { quad({x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, {-1, -1, -1, -1}, c, c); }
  void grad(float x, float y, float w, float h, vec4 a, vec4 b) { quad({x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, {-1, -1, -1, -1}, a, b); }
  void line(vec2 a, vec2 b, float t, vec4 c) {
    vec2 d = norm(b - a), n{-d.y * t * .5f, d.x * t * .5f};
    quad(a + n, b + n, b - n, a - n, {-1, -1, -1, -1}, c, c);
  }
  float width(Font f, float sz, const std::string &s, float track = 0);
  void text(Font f, float sz, float x, float y, vec4 col, const std::string &s, int align = -1, float slant = 0, float track = 0);
  void outlined(Font f, float sz, float x, float y, vec4 col, const std::string &s, int align = -1, float slant = 0, float t = 2,
                vec4 oc = {.05f, .04f, .06f, 1});
  void begin(int pw, int ph);
  void flush(GLuint fb, int pw, int ph);
};

inline UI ui;
