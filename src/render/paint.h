// GRIDLOCK '02 - painting signs and labels into texture atlases
// A software painter (src/platform/paint.h) puts every shop sign, poster and tag into one atlas at
// start-up, and bakes the HUD typefaces.
#pragma once
#include <cstdint>
#include <functional>
#include <vector>

#include "platform/paint.h"
#include "core/math.h"

inline const char *F_COND = "HelveticaNeue-CondensedBlack", *F_HELV = "Helvetica-Bold", *F_MARK = "MarkerFelt-Wide", *F_IMPACT = "Impact",
                  *F_FUTURA = "Futura-CondensedExtraBold", *F_COPPER = "Copperplate-Bold", *F_BRUSH = "BrushScriptMT", *F_ROCK = "Rockwell-Bold",
                  *F_CHALK = "Chalkduster", *F_VCR = "Menlo-Bold";

struct Paint {  // thin drawing helper around a CGContext, y up, pixels
  CGContextRef g;
  float w, h;
  void col(vec3 c, float a = 1) {
    CGContextSetRGBFillColor(g, c.x, c.y, c.z, a);
    CGContextSetRGBStrokeColor(g, c.x, c.y, c.z, a);
  }
  void fill(unsigned c, float x, float y, float W, float H, float a = 1) {
    col(rgb(c), a);
    CGContextFillRect(g, CGRectMake(x, y, W, H));
  }
  void all(unsigned c) { fill(c, 0, 0, w, h); }
  void frame(unsigned c, float inset, float lw);
  void disc(unsigned c, float x, float y, float rx, float ry = -1, float a = 1);
  void ring(unsigned c, float x, float y, float r, float lw);
  void line(unsigned c, float x0, float y0, float x1, float y1, float lw);
  void poly(unsigned c, std::vector<vec2> p, float a = 1);
  void text(const char *s, const char *font, float size, float x, float y, unsigned c, float maxW = 1e9f, int align = 0, unsigned oc = 0, float outline = 0,
            float rot = 0);
};

struct Atlas {  // pages of a texture array. A UV's page is the whole part of its u, so any mesh can use any page
  inline static const int N = 2048;
  static constexpr size_t BYTES = (size_t)N * N * 4;
  std::vector<uint8_t *> page;
  std::vector<CGContextRef> ctx;
  int cx = 4, cy = 4, rowH = 0;
  void turn();
  void begin() { turn(); }
  vec4 add(int w, int h, const std::function<void(Paint &)> &fn);
  void finish();
};

inline Atlas gAtlas;
