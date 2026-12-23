// GRIDLOCK '02 - car bodies: flanks, lid, glasshouse
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <initializer_list>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "vehicles/specs.h"
#include "vehicles/car_skin.h"

struct CarBuild {
  int kind, q;
  const VehSpec &s;
  BodySkin sh;
  CarModel &o;
  const bool hi;
  const float step;  // q: level of detail, 0 near, 1 middle
  const Finish paint = S(0xffffff, M_CARPAINT, .32f), trim = S(0x17191b, M_PLAIN, .55f), rubber = S(0x0e0f10, M_PLAIN, .75f),
               chrome = S(0xced2d6, M_METAL, .16f, 0, .95f), alu = S(0xa9aeb2, M_METAL, .32f, 0, .85f), dark = S(0x08090a, M_PLAIN, .95f),
               pan = S(0x141516, M_PLAIN, .95f);
  Finish pane = S(0x4c5a56, M_PANE, .08f, 0, .14f);
  CarBuild(int k, int lod, const CarDef &d, CarModel &m) : kind(k), q(lod), s(VEH[k]), sh(d), o(m), hi(lod == 0), step(lod == 0 ? .125f : .42f) {
    if (!hi) pane = S(0x10161a, M_METAL, .07f, 0, .30f);
  }
  int n(int a) const { return hi ? a : std::max(1, (a + 2) / 4); }

  // Builds the right-hand half and mirrors it.
  template <class F>
  void both(Mesh &d, F f) {
    Mesh t;
    Pen k(&t);
    f(k);
    addMesh(d, t);
    addMesh(d, t, true);
  }
  template <class F>
  void pair(Mesh &l, Mesh &r, F f) {
    Mesh t;
    Pen k(&t);
    f(k);
    addMesh(r, t);
    addMesh(l, t, true);
  }
  vec3 F(float t, float w, float dep = 0) const {
    return dep ? sh.skin(t, w, -dep) : sh.tub(t, w);
  }  // nose: t metres round from the middle, dep metres below the skin
  vec3 B(float t, float w, float dep = 0) const { return dep ? sh.skin(sh.L - t, w, -dep) : sh.tub(sh.L - t, w); }  // tail
  mat4 on(float u, float w, float off = 0) const {
    vec3 p = sh.skin(u, w, off), nn = sh.nrm(u, w), up = norm(projPlane({0, 1, 0}, nn));
    return mTrans(p) * mQuat(qbasis(cross(up, nn), up));
  }  // frame on the skin: x to the right of someone facing it, z out
  void decal(Mesh &d, float u, float w, float W, float H, vec4 uv, int lr = 1, float em = 0, vec3 tint = {1, 1, 1}, float off = .006f, int nx = 10);
  static void flag(Mesh &d, const mat4 &X, float W, float H, vec4 uv, float em = 0) {
    MB m(&d);
    flag(m, X, W, H, uv, em);
  }
  static void flag(MB &m, const mat4 &X, float W, float H, vec4 uv, float em = 0, vec3 tint = {1, 1, 1});

  // ---- flanks ----
  float archX(float w, bool rear, bool aft) const;
  float low(float x) const;
  Cuts rows() const { return hi ? Cuts{0, .12f, .25f, .38f, .5f, .6f, .7f, .753f, .807f, .86f, 1} : Cuts{0, .35f, .7f, .86f, 1}; }
  float row(float u, float w0, float v) const {
    float y1 = sh.sh(u) - sh.d.rs, a = sh.d.rs * PI / 2;
    return v < .7f ? lerp(w0, y1, v / .7f) : v < .86f ? lerp(y1, y1 + a, (v - .7f) / .16f) : lerp(y1 + a, sh.wTop(u), (v - .86f) / .14f);
  }
  Cuts cols(float x0, float x1) const;
  typedef std::function<float(float)> Edge;  // x of a shut line at a height
  static Edge line(float bottom, float top, float y0 = .3f, float y1 = .95f, float bow = 0);
  vec2 shut(const Edge &x, float v, float gap) const;
  void jamb(const Edge &e);
  void wing(Mesh &d, float x0, float x1, const Edge &e, bool atHi);
  void lipAndWell(Mesh &d, bool rear);
  void rocker(Mesh &d, Finish f);
  void door(int f, const Edge &e0, const Edge &e1, Finish inner, float handleX, float handleY);
  void handle(Pen &k, float x, float y);
  Finish handleF = S(0x17191b, M_PLAIN, .45f);
  void moulding(Mesh &d, float xa, float xb, float y, float h, float off, Finish f) {
    both(d, [&](Pen &k) { strip(k, xa, xb, y, h, off, f); });
  }
  void strip(Pen &k, float xa, float xb, float y, float h, float off, Finish f);

  // ---- lid, cowl and deck ----
  float edgeX(bool rear, float z) const;
  vec2 lipAt(bool rear, int i) const {
    float u = sh.L * (rear ? BodySkin::N - i : i) / BodySkin::N;
    return sh.lip(u, sh.over(u));
  }
  float lidZ(float x) const;
  std::function<vec3(float, float)> lid(bool rear, float xCorner, float xBase, float bow, float g) const;

  // ---- glasshouse ----
  float at(Ln l, float h) const { return l.k == 0 ? sh.sA(l.a, h) : l.k == 1 ? sh.sC(l.a, h) : sh.sX(l.a, l.b, h); }
  void glasshouse(const std::vector<Win> &win, float h1, float h2, Finish frame, Finish pillar, bool rearScreen = true, float roofBack = 1);
  void screen(bool rear, Mesh &d, Mesh &gl, float h0 = 0, float mx = .045f, float my0 = .05f, float my1 = .05f);

  // ---- lamps ----
  struct Bulb {
    float t, w, r;
  };
  void headlamp(float t0, float t1, float w0, float w1, float dep, std::initializer_list<Bulb> bulbs, float amber0 = 0, float amber1 = 0,
                Finish house = S(0xb9bfc4, M_METAL, .22f, 0, .9f));
  void taillamp(float t0, float t1, float w0, float w1, int c, float ribs = 60, bool low = true);
  void bumper(bool rear, float yb, float yt, float holeT, float h0, float h1, Finish f, float lipOut = .010f);
  void chin(bool rear, float y0, float y1, Finish f);
  void bumperStrip(bool rear, float w, float h, float off, Finish f, float t0 = 0);
  void fascia(Mesh &d, bool rear, float t0, float t1, float w0, std::vector<vec4> holes, Finish f, bool top = true);
  void grille(float t0, float t1, float w0, float w1, int style, int nb, Finish bar, float dep = .06f);
  void surround(Mesh &d, bool rear, float t0, float t1, float w0, float w1, float b, Finish f, float off = .006f);

  // ---- trim, glass, inside ----
  void mirrors(float x, float y, Finish f, vec3 h = {.055f, .062f, .105f}, bool arm = false);
  void wipers(float x, float len_, float y);
  void seat(Mesh &d, vec3 hip, float w, Finish f, float rec = .30f, float hb = .33f, bool rest = true);
  void bench(Mesh &d, vec3 hip, float w, Finish f, float rec = .36f, float hb = .31f);
  vec3 keepIn(vec3 p) const;
  void cockpit(float x1, float x0, float yd, float zw, Finish f, float yf = .27f, bool consoleOn = true);
  void underside(float yp, float xh, float xt, float w);
  void exhaust(float x, float y, float z, float r, float L = .22f, bool two = false);
  void antenna(vec3 p, float L, vec3 lean);
  void engineBay(float x0, float x1, float w, float y0, float yt, int cyl, unsigned cover);
  void boot(float x0, float x1, float w, float y0, float yt);

  void silhouette(Mesh &d);

  // ---- the models ---------------------------------------------------------------
  // Part of CarBuild: each function dresses one shell. Dimensions in metres; axles, wheels and overall size come from VEH[].
  Finish inner = S(0x6a655c, M_CLOTH, .9f), seatF = S(0x3a3c40, M_CLOTH, .8f);
  bool hasLid[2] = {true, true};

  static CarDef defOf(int k);

  // ---- shared assemblies ----
  void side4(const Edge &a, const Edge &b, const Edge &c, const Edge &d_, float xNose, float xTail, Finish rockerF);
  void arches(Finish rockerF);
  void hood(float xCorner, float xBase, float bow);
  void trunk(float xCorner, float xBase, float bow, float faceT, float faceY);
  void tailgate(float faceT, float faceY, float my0 = .06f);
  void seats(std::initializer_list<vec3> rows, float w);
  void shelf(float x0, float y, float w);
  void setHelm(float fwd = .46f, float up = .30f) { o.helm = {s.seat.x + fwd, s.seat.y + up, s.seat.z}; }
  void plates(float yF, float yR, int partR, float offF = .018f, float offR = .012f);
  void badge(Mesh &d, float u, float w, float W, int i);

  // ---- one after the other ----
  void bigSedan(Finish bump, Finish frame, bool cage);
  void doorStrips(float y, float h, float x0, float x1, float x2, float x3, Finish f);
  void cab();
  void roofLamp(vec3 p);
  void police();
  void limo();
  void sedan();
  void compact();
  void sport();
  void roundTail(float t, float w, float r, bool rev);
  void muscle();
  void suv();
  void van();
  void truck();
  void busSide(float q_, const std::vector<vec2> &gaps);
  void bus();
  void busCabin();
  void extras(Mesh &d);
  void sheetSign(Mesh &d, float x0, float x1, float h0, float h1, vec4 uv, int lr);
  float scoopY(float x, float z) const { return .075f * smooth(1.05f, 1.25f, x) * sqrtf(std::max(0.f, 1 - powf(fabsf(z / .24f), 4))); }
  void livery(int i);
  void build();
};
