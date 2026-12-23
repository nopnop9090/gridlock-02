// GRIDLOCK '02 - lettering and icons
// Everything flat is drawn with this: lettering, icons, plates, brush
// strokes. Glyphs and icons are kept as distance fields and shapes are
// worked out per pixel, so edges stay sharp at any window size. Units are
// those of the 720-high canvas of `ui`.
#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "platform/gl.h"
#include "platform/paint.h"
#include "core/math.h"
#include "render/program.h"
#include "render/paint.h"

enum Face {
  FN_BODY,
  FN_CAPS,
  FN_STEN,
  FN_MARK,
  FN_DIN,
  FN_TAPE,
  FN_N
};  // reading text, loud capitals, crate stencil, marker pen, road-sign figures, camcorder

enum Icon {
  IC_ARROW,
  IC_DOT,
  IC_STAR,
  IC_FLAG,
  IC_PHONE,
  IC_COP,
  IC_CAR,
  IC_SPRAY,
  IC_PISTOL,
  IC_CROSS,
  IC_SHIELD,
  IC_JOB,
  IC_RAMP,
  IC_CASH,
  IC_SKULL,
  IC_SMILE,
  IC_BOARD,
  IC_BMX,
  IC_MOTO,
  IC_WALK,
  IC_TAPE,
  IC_FIST,
  IC_BAT,
  IC_SMG,
  IC_HEART,
  IC_RADIO,
  IC_SUN,
  IC_MOON,
  IC_RAIN,
  IC_PIN,
  IC_FLAME,
  IC_WRENCH,
  IC_CHEV,
  IC_SWIM,
  IC_MAP,
  IC_KEY,
  IC_AXE,
  IC_MACHETE,
  IC_CHAINSAW,
  IC_MAGNUM,
  IC_SHOTGUN,
  IC_AUTOSHOT,
  IC_RIFLE,
  IC_HUNTING,
  IC_MINIGUN,
  IC_GRENADE,
  IC_MOLOTOV,
  IC_LAUNCHER,
  IC_ROCKET,
  IC_FLAMER,
  IC_ARC,
  IC_NAILGUN,
  IC_N
};

extern const char VS_INK[];  // assets/shaders/ink.vert.glsl

// vK.x says what: 0 plain with alpha from vU.x, 1 glyph, 2 rounded box, 3 arc, 4 stripes, 5 checks, 6 brush stroke, 7 spray. Lengths are in canvas units, uPx
// is the size of a pixel.
extern const char FS_INK[];  // assets/shaders/ink.frag.glsl

struct InkFx {
  float ol = 0;
  vec4 oc{.045f, .04f, .06f, 1};
  float drop = 0, slant = 0, track = 0, wear = 0, soft = 0;
  vec4 low{0, 0, 0, -1};
};  // outline and its colour, drop shadow, slant, extra spacing (ems), chipped paint, blur, colour at the foot of the letters

struct Ink {
  struct V {
    float x, y, u, v, k[4], m[2];
    uint8_t c[4], d[4];
  };
  struct Glyph {
    float u0 = 0, v0 = 0, u1 = 0, v1 = 0, w = 0, h = 0, ox = 0, oy = 0, adv = 0;
  };  // texture corners, then size, offset of the lower left corner and advance in ems
  typedef InkFx Fx;
  inline static const int N = 2048, IRIM = 18;
  inline static const unsigned NIGHT = 0x0f0d13, PAPER = 0xf7f0de, CAB = 0xfbb51c, STOP = 0xe5361f, GO = 0x5bd07a, SIGN = 0x0c6b45, COP = 0x3d7bff, DUST = 0x8d8676;
  std::vector<V> vb;
  Glyph gl[FN_N][96], ic[IC_N];
  float cap[FN_N] = {}, em[FN_N] = {}, rim[FN_N] = {}, px = 1, W = 1280, H = 720, dim = 1, y0 = -1e9f, y1 = 1e9f;
  GLuint tex = 0, vao = 0, vbo = 0, fb = 0;
  int pw = 0, ph = 0;
  Prog prog;  // dim: alpha of everything drawn; y0, y1: letters are cut off outside
  struct Tf {
    float c = 1, s = 0, x = 0, y = 0, k = 1;
  } tf;  // turn, scale and shift applied to what is drawn
  struct Turn {
    Ink &i;
    Tf old;
    Turn(Ink &q, float cx, float cy, float a, float k = 1);
    ~Turn() { i.tf = old; }
  };
  struct Dim {
    Ink &i;
    float old;
    Dim(Ink &q, float a) : i(q), old(q.dim) { i.dim *= a; }
    ~Dim() { i.dim = old; }
  };
  static vec4 C(unsigned h, float a = 1) {
    vec3 c = rgb(h);
    return {c.x, c.y, c.z, a};
  }
  static vec4 lit(vec4 c, float k) { return {c.x * k, c.y * k, c.z * k, c.w}; }

  // ---- baking ----
  static void edt1(const float *f, float *d, int n, int *v, float *z);
  static void edt(std::vector<float> &g, int w, int h);
  static void bridges(CGContextRef g, char c, CGRect b, float e);
  void bake();
  static void paintIcon(int i, Paint &p);
  void init();

  // ---- the frame ----
  void begin(GLuint f, int w, int h);
  void flush();
  static uint8_t b8(float v) { return (uint8_t)(sat(v) * 255 + .5f); }
  V vert(vec2 p, vec2 u, const float *k, float m0, float m1, vec4 c, vec4 d) const;
  void quad(const vec2 *p, const vec2 *u, const float *k, float m0, float m1, vec4 ca, vec4 cb, vec4 d);

  // ---- lettering. y is the middle of the capitals; align -1 left, 0 centred, 1 right ----
  float width(Face f, float sz, const std::string &s, float track = 0) const;
  float text(Face f, float sz, float x, float y, vec4 c, const std::string &s, int align = -1, const Fx &fx = Fx());
  float fit(Face f, float sz, float x, float y, vec4 c, const std::string &s, float room, int align = -1, const Fx &fx = Fx());
  std::vector<std::string> even(Face f, float sz, const std::string &s, float room) const;
  std::vector<std::string> wrap(Face f, float sz, const std::string &s, float room) const;
  void icon(int i, float x, float y, float sz, vec4 c, const Fx &fx = Fx(), float rot = 0);

  // ---- shapes ----
  void local(int kind, float x, float y, float hx, float hy, float grow, float a, float b, float c3, float m0, float m1, vec4 ca, vec4 cb, vec4 d);
  void box(float x, float y, float w, float h, float r, vec4 c, vec4 low = {0, 0, 0, -1}, float edge = 0, vec4 ec = {0, 0, 0, 1}) {
    r = std::min(r, std::min(w, h) * .5f);
    local(2, x + w * .5f, y + h * .5f, w * .5f, h * .5f, px, w * .5f * tf.k, h * .5f * tf.k, r * tf.k, edge * tf.k, 0, c, low.w < 0 ? c : low, ec);
  }  // low: colour at the bottom; edge: width of a border inside
  void shade(float x, float y, float w, float h, float r, float soft, vec4 c) {
    local(2, x + w * .5f, y + h * .5f, w * .5f, h * .5f, soft, w * .5f * tf.k, h * .5f * tf.k, std::min(r, std::min(w, h) * .5f) * tf.k, 0, soft * tf.k, c, c,
          c);
  }  // a box with blurred edges
  void disc(float x, float y, float r, vec4 c, float edge = 0, vec4 ec = {0, 0, 0, 1}) { box(x - r, y - r, 2 * r, 2 * r, r, c, {0, 0, 0, -1}, edge, ec); }
  void arc(float x, float y, float r, float th, float a0, float a1, vec4 c) {
    if (a1 - a0 < .001f) return;
    local(3, x, y, r + th * .5f, r + th * .5f, px, r * tf.k, th * .5f * tf.k, 0, a0, a1, c, c, c);
  }  // a0 to a1 clockwise from +x
  void ring(float x, float y, float r, float th, vec4 c) { arc(x, y, r, th, 0, TAU, c); }
  void stripes(float x, float y, float w, float h, float r, float cell, vec4 a, vec4 b, float shift = 0) {
    local(4, x + w * .5f, y + h * .5f, w * .5f, h * .5f, 0, w * .5f * tf.k, h * .5f * tf.k, r * tf.k, cell * tf.k, shift, a, a, b);
  }
  void checks(float x, float y, float w, float h, float cell, vec4 a, vec4 b, float r = 0) {
    local(5, x + w * .5f, y + h * .5f, w * .5f, h * .5f, 0, w * .5f * tf.k, h * .5f * tf.k, r * tf.k, cell * tf.k, 0, a, a, b);
  }
  void brush(float x, float y, float w, float h, vec4 c, float seed = .3f, float dry = .92f) {
    local(6, x + w * .5f, y + h * .5f, w * .5f, h * .5f, 1, w * .5f * tf.k, h * .5f * tf.k, 0, dry, seed, c, c, c);
  }  // one stroke of a wide dry brush, left to right
  void spray(float x, float y, float r, vec4 c, float seed = .1f) { local(7, x, y, r, r, 0, r * tf.k, 0, 0, 0, seed, c, c, c); }
  void grad(float x, float y, float w, float h, vec4 top, vec4 low);
  void side(float x, float y, float w, float h, vec4 a, vec4 b);
  void poly(const std::vector<vec2> &q, vec4 c);
  void line(vec2 a, vec2 b, float t, vec4 c) {
    vec2 d = norm(b - a), n{-d.y * t * .5f, d.x * t * .5f};
    poly({a + n, b + n, b - n, a - n}, c);
  }

  // ---- small parts used everywhere ----
  char label[28] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ,";
  std::string mark(std::string k) const;
  float keyW(const std::string &k, float s) const { return std::max(s * 1.72f, width(FN_CAPS, s, mark(k)) + s * .95f); }
  float key(float x, float y, const std::string &k, float s = 13, unsigned face = PAPER);
  float keysW(const std::string &l, float s) const;
  float keys(float x, float y, const std::string &l, float s = 13, unsigned face = PAPER);
  void plate(float x, float y, float w, float h, float a = .78f, float r = 7) {
    shade(x - 2, y, w + 4, h + 4, r + 2, 7, C(0, .30f * a));
    box(x, y, w, h, r, C(NIGHT, a), C(0x1a1720, a));
  }
  void checkRow(float x, float y, float w, float cell, float a = 1) {
    checks(x, y, w, cell * 2, cell, C(CAB, a), C(NIGHT, a));
  }  // the band along the side of a cab
};
