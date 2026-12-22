// GRIDLOCK '02 - car bodies: flanks, lid, glasshouse
#include "vehicles/car_build.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/car_skin.h"

// A printed panel that follows the skin; side -1 puts it on the left with the text still readable.
void CarBuild::decal(Mesh &d, float u, float w, float W, float H, vec4 uv, int lr, float em, vec3 tint, float off, int nx) {
  MB m(&d);
  m.st = S(tint, M_SIGN, .4f, em);
  uint32_t b = (uint32_t)d.v.size();
  const int ny = 5;
  for (int j = 0; j <= ny; j++)
    for (int i = 0; i <= nx; i++) {
      float a = (float)i / nx, c = (float)j / ny, uu = u - (a - .5f) * W * lr, ww = w + (c - .5f) * H;
      vec3 p = sh.skin(uu, ww, off), n = sh.nrm(uu, ww);
      p.z *= lr;
      n.z *= lr;
      m.vert(p, n, {lerp(uv.x, uv.z, a), lerp(uv.y, uv.w, c)});
    }
  for (int j = 0; j < ny; j++)
    for (int i = 0; i < nx; i++) {
      uint32_t k = b + j * (nx + 1) + i;
      m.tri(k, k + 1, k + nx + 2);
      m.tri(k, k + nx + 2, k + nx + 1);
    }
}

void CarBuild::flag(MB &m, const mat4 &X, float W, float H, vec4 uv, float em, vec3 tint) {
  mat4 k = m.X;
  m.X = k * X;
  m.st = S(tint, M_SIGN, .45f, em);
  m.quadUV({-W / 2, -H / 2, 0}, {W / 2, -H / 2, 0}, {W / 2, H / 2, 0}, {-W / 2, H / 2, 0}, uv);
  m.X = k;
}  // flat printed quad facing local +z

// ---- flanks -----------------------------------------------------------------
float CarBuild::archX(float w, bool rear, bool aft) const {
  float ax = rear ? sh.d.axR : sh.d.axF, dy = std::max(0.f, w - sh.d.wy), r = sh.d.ra;
  float e = dy < r ? sqrtf(r * r - dy * dy) : 0;
  return aft ? ax - e : ax + e;
}

float CarBuild::low(float x) const {
  const CarDef &d = sh.d;
  float y = x > d.axF ? d.yF : x < d.axR ? d.yR : d.yb;
  for (float ax : {d.axF, d.axR})
    if (fabsf(x - ax) < d.ra) y = std::max(y, d.wy + sqrtf(d.ra * d.ra - (x - ax) * (x - ax)));
  return y;
}

Cuts CarBuild::cols(float x0, float x1) const {  // columns that hit the arch exactly
  std::vector<float> k{x0, x1};
  const CarDef &d = sh.d;
  for (bool r : {false, true}) {
    float ax = r ? d.axR : d.axF, yb = r ? d.yR : d.yF;
    for (int i = 0, m = hi ? 14 : 6; i <= m; i++) {
      float a = -cosf(PI * i / m) * d.ra;
      k.push_back(ax + a * .9995f);
    }
    k.push_back(archX(yb, r, r));
    k.push_back(archX(d.yb, r, !r));
  }
  Cuts o;
  std::sort(k.begin(), k.end());
  std::vector<float> in;
  for (float a : k)
    if (a >= x0 && a <= x1) in.push_back(a);
  for (size_t i = 0; i + 1 < in.size(); i++) {
    float g = in[i + 1] - in[i];
    if (g < .004f) continue;
    int m = std::max(1, (int)(g / step + .5f));
    for (int j = 0; j < m; j++) o.push_back(in[i] + g * j / m);
  }
  o.push_back(x1);
  return o;
}

CarBuild::Edge CarBuild::line(float bottom, float top, float y0, float y1, float bow) {
  return [=](float w) {
    float t = sat((w - y0) / (y1 - y0));
    return lerp(bottom, top, t) + bow * 4 * t * (1 - t);
  };
}

// Where row v of a panel meets a leaning column: x depends on the height and the height on x (the arch cuts in). Returns the skin coordinates.
vec2 CarBuild::shut(const Edge &x, float v, float gap) const {
  float w = lerp(sh.d.yb, .95f, std::min(1.f, v / .8f)), u = 0;
  for (int i = 0; i < 7; i++) {
    float X = x(std::min(w, .95f));
    u = sh.uOf(X);
    w = lerp(w, row(u, std::max(sh.d.yb + gap, low(X)), v), i < 6 ? .7f : 1.f);
  }
  return {u, w};
}

// The pillar or sill edge you see down a shut line, and what is left when the door is gone.
void CarBuild::jamb(const Edge &e) {
  both(o.body, [&](Pen &k) {
    k.m.st = S(paint.col * .22f, M_CARPAINT, .5f);
    k.grid({-.05f, .05f}, hi ? Cuts{0, .3f, .6f, .75f, .97f} : Cuts{0, .7f, .97f}, [&](float a, float v) {
      vec2 q = shut([&](float w) { return e(w) + a; }, v, 0);
      return sh.skin(q.x, q.y, -.024f);
    });
  });
}

// Wing or quarter: fixed end x0 at one side, a shut line at the other.
void CarBuild::wing(Mesh &d, float x0, float x1, const Edge &e, bool atHi) {
  both(d, [&](Pen &k) {
    k.m.st = paint;
    float xe = e(.9f), far = .35f;
    k.grid(
        cols(x0, x1), rows(),
        [&](float x, float v) {
          float f = sat(1 - (atHi ? x1 - x : x - x0) / far);
          vec2 q = shut([&](float w) { return x + (e(w) - xe) * f; }, v, 0);
          return sh.tub(q.x, q.y);
        },
        (atHi ? 2 : 1) | 8);
  });
}

void CarBuild::lipAndWell(Mesh &d, bool rear) {  // rolled edge of the arch and the liner behind it
  const CarDef &c = sh.d;
  float ax = rear ? c.axR : c.axF, zi = s.track - s.wheelW * .5f - .13f;
  both(d, [&](Pen &k) {
    float a0 = asinf(clampf(((rear ? c.yb : c.yb) - c.wy) / c.ra, -.6f, .6f));
    auto P = [&](float a, float t) {
      float x = ax + cosf(a) * c.ra, y = c.wy + sinf(a) * c.ra;
      vec3 p = sh.side(x, y);
      p.z -= t;
      return p;
    };
    if (hi) {
      k.m.st = S(paint.col * .5f, M_CARPAINT, .4f);
      k.grid(lin(a0, PI - a0, 18), {0, .035f}, P);
    }
    k.m.st = dark;
    k.in = true;
    k.grid(lin(a0 - .2f, PI - a0 + .2f, n(10)), {0, 1}, [&](float a, float t) {
      vec3 p = P(a, .034f);
      float r = c.ra + .012f;
      return vec3{ax + cosf(a) * r, c.wy + sinf(a) * r, lerp(p.z, zi, t)};
    });
    k.grid(lin(-1, 1, n(6)), {0, 1}, [&](float a, float t) {
      float r = c.ra + .014f;
      return vec3{ax + a * r, lerp(c.y0, c.wy + sqrtf(std::max(0.f, r * r - a * a * r * r)), t), zi};
    });
  });
}

void CarBuild::rocker(Mesh &d, Finish f) {
  const CarDef &c = sh.d;
  both(d, [&](Pen &k) {
    k.m.st = f;
    k.grid(
        cuts(c.axR + c.ra, c.axF - c.ra, step), hi ? Cuts{0, .5f, 1} : Cuts{0, 1}, [&](float x, float v) { return sh.side(x, lerp(c.y0, c.yb - .004f, v)); },
        4 | 8, nullptr, .05f);
  });
}

// A door: outer skin, inner trim and pocket. Left and right go to different parts.
void CarBuild::door(int f, const Edge &e0, const Edge &e1, Finish inner, float handleX, float handleY) {
  const float g = .0035f;
  jamb(e0);
  jamb(e1);
  pair(o.part[f ? VP_DOOR_RL : VP_DOOR_FL], o.part[f ? VP_DOOR_RR : VP_DOOR_FR], [&](Pen &k) {
    auto at = [&](float a, float v, float off) {
      vec2 q = shut([&](float w) { return lerp(e0(w) + g, e1(w) - g, a); }, v, .003f);
      return off ? sh.skin(q.x, q.y, off) : sh.tub(q.x, q.y);
    };
    float L = e1(.6f) - e0(.6f);
    k.m.st = paint;
    k.grid(lin(0, 1, std::max(2, (int)(L / step + .5f))), rows(), [&](float a, float v) { return at(a, v, 0); }, hi ? 15 : 0);
    if (!hi) return;
    k.in = true;
    k.m.st = inner;
    auto card = [&](float a, float v) {
      vec3 p = at(a, v * .84f, 0);
      p.z -= .055f + .02f * smooth(.45f, .50f, v) - .035f * smooth(.52f, .56f, v) * smooth(.66f, .62f, v);
      return p;
    };
    k.grid(lin(.02f, .98f, 7), {0, .2f, .44f, .5f, .53f, .57f, .61f, .65f, .8f, 1}, card);
    k.in = false;
    {
      vec3 a = card(.05f, 0), b = card(.05f, 1);
      (void)a;
      vec3 b2 = card(.95f, 1);
      k.m.st = trim;
      k.m.quad(b, b2, at(.95f, .985f, 0), at(.05f, .985f, 0));
    }
    k.m.st = alu;
    vec3 h = card(.78f, .72f);
    k.m.box(h - vec3{0, 0, .012f}, {.045f, .012f, .010f});
    k.m.st = trim;
    k.m.box(card(.35f, .55f) - vec3{0, 0, .03f}, {L * .22f, .02f, .03f});
    handle(k, handleX, handleY);
  });
}

void CarBuild::handle(Pen &k, float x, float y) {
  mat4 K = k.m.X;
  k.m.X = on(sh.uOf(x), y);
  k.m.st = S(0x0a0a0b, M_PLAIN, .8f);
  k.m.box({0, 0, .001f}, {.085f, .026f, .002f});
  k.m.st = handleF;
  k.m.roundBox({-.004f, .008f, .014f}, {.078f, .011f, .009f}, .006f);
  k.m.st = chrome;
  k.m.cyl({.105f, .006f, 0}, {.105f, .006f, .005f}, .010f, .009f, 8);
  k.m.X = K;
}

void CarBuild::strip(Pen &k, float xa, float xb, float y, float h, float off, Finish f) {
  k.m.st = f;
  if (!hi) {
    k.grid({xa, xb}, {y - h * .5f, y + h * .5f}, [&](float x, float w) { return sh.side(x, w, off); });
    return;
  }
  k.grid(cuts(xa, xb, .22f), {0, 1, 2, 3}, [&](float x, float t) {
    static const float yy[] = {-.5f, -.36f, .36f, .5f}, oo[] = {.001f, 1, 1, .001f};
    float a = clampf(t, 0, 3);
    int i = std::min(2, (int)a);
    a -= i;
    return sh.side(x, y + h * lerp(yy[i], yy[i + 1], a), off * lerp(oo[i], oo[i + 1], a));
  });
}

// ---- lid, cowl and deck -----------------------------------------------------
// Both lids: a runs from the outer edge (nose or tail) to the screen, b across.
float CarBuild::edgeX(bool rear, float z) const {
  int a = 0, b = 0;
  for (int i = 0; i <= BodySkin::N / 2; i++) {
    int k = rear ? BodySkin::N - i : i;
    vec2 r = sh.lip(sh.L * k / BodySkin::N, sh.over(sh.L * k / BodySkin::N));
    if (r.y >= z) {
      b = i;
      break;
    }
    a = i;
  }
  vec2 r0 = lipAt(rear, a), r1 = lipAt(rear, b);
  return lerp(r0.x, r1.x, sat((z - r0.y) / std::max(1e-5f, r1.y - r0.y)));
}

float CarBuild::lidZ(float x) const {
  float u = sh.uOf(x);
  for (int i = 0; i < 3; i++) u += (sh.lip(u, sh.over(u)).x - x);
  return sh.lip(u, sh.over(u)).y;
}  // half width of the opening at x

std::function<vec3(float, float)> CarBuild::lid(bool rear, float xCorner, float xBase, float bow, float g) const {
  std::vector<vec2> e;
  float zc = lidZ(xCorner) - g;
  for (int i = 0; i <= 24; i++) {
    float z = zc * i / 24;
    e.push_back({z, edgeX(rear, z) + (rear ? g : -g)});
  }
  return [this, e, zc, xBase, bow, g](float a, float b) {
    float t = fabsf(b), xf = spl(e, t * zc), xw = xBase + bow * (1 - powf(t, 2.4f)), xs = lerp(e.back().y, xBase, a), x = lerp(xf, xw, a);
    return sh.top(x, b * (lidZ(xs) - g));
  };
}

// ---- glasshouse -------------------------------------------------------------
void CarBuild::glasshouse(const std::vector<Win> &win, float h1, float h2, Finish frame, Finish pillar, bool rearScreen, float roofBack) {
  if (!hi) pane = S(lerp(rgb(0x10161a), seatF.col, .26f), M_METAL, .07f, 0, .30f);  // from afar the panes are solid and carry a hint of the seats
  const float seal = .012f;
  auto G = [&](float s, float h, float in_) {
    vec3 p = sh.G(s, h);
    p.z -= in_;
    return p;
  };
  const Cuts top = lin(h2, 1, hi ? 4 : 1);
  Cuts all = lin(0, h2, n(8));
  all.insert(all.end(), top.begin() + 1, top.end());  // neighbours share their rows, or daylight shows between them
  auto strip2 = [&](Pen &k, Ln a, Ln b, const Cuts &H, int nx, float in_ = 0, int rim = 0) {
    k.grid(lin(0, 1, nx), H, [&, in_](float t, float h) { return G(lerp(at(a, h), at(b, h), t), h, in_); }, rim);
  };
  auto sheet = [&](Pen &k, Ln a, Ln b, float ga, float gb, float h0, float h3, int nx, int ny, float in_ = 0, int rim = 0) {
    k.grid(
        lin(0, 1, nx), lin(h0, h3, ny),
        [&, in_](float t, float h) {
          float l = sh.len0(h);
          return G(lerp(at(a, h) + ga / l, at(b, h) - gb / l, t), h, in_);
        },
        rim);
  };
  const Ln s0{0, 0, 0}, s1{1, 0, 0}, wf = win[0].f, wr = win.back().r;
  const int nr = std::max(n(5), (int)((at(s1, 0) - at(wr, 0)) * sh.len0(0) / step)), nm = std::max(n(8), (int)(sh.len0(.5f) / step));
  both(o.body, [&](Pen &k) {
    k.m.st = paint;
    strip2(k, s0, wf, all, hi ? 4 : 1);
    strip2(k, wr, s1, all, nr);
    strip2(k, wf, wr, top, nm);
    for (size_t i = 0; i + 1 < win.size(); i++) {
      k.m.st = pillar;
      sheet(k, win[i].r, win[i + 1].f, 0, 0, 0, h2, 1, n(6));
    }
    if (!hi) return;
    k.m.st = trim;
    k.grid(cuts(0, 1, .06f), {0, 1, 2}, [&](float s, float v) {
      vec3 p = sh.G(s, 1);
      return p + vec3{0, .005f - .012f * v + (v == 1 ? .004f : 0), v == 1 ? .004f : v > 1 ? .003f : -.004f};
    });
    k.in = true;
    k.m.st = S(inner.col * 1.05f, M_CLOTH, .9f);
    strip2(k, s0, wf, lin(0, .97f, 6), 2, .024f);
    strip2(k, wr, s1, lin(0, .97f, 6), 3, .024f);
    for (size_t i = 0; i + 1 < win.size(); i++) sheet(k, win[i].r, win[i + 1].f, -.012f, -.012f, 0, .97f, 1, 4, .030f);
    k.in = false;
  });
  for (auto &w : win) {
    Mesh &L = w.door < 0 ? o.body : o.part[w.door ? VP_DOOR_RL : VP_DOOR_FL], &R = w.door < 0 ? o.body : o.part[w.door ? VP_DOOR_RR : VP_DOOR_FR];
    pair(L, R, [&](Pen &k) {
      k.m.st = frame;
      sheet(k, w.f, w.r, 0, 0, h1, h2, n(6), 1, -.002f, hi ? 4 : 0);
      if (!hi) return;
      k.m.st = rubber;
      Ln f0 = w.f, r0 = w.r;
      auto edge = [&](Ln a, float d0, float d1, float hb) {
        k.grid(
            {0, 1}, lin(0, hb, 5),
            [&](float t, float h) {
              float l = sh.len0(h);
              return G(at(a, h) + lerp(d0, d1, t) / l, h, -.003f);
            },
            d1 > 0 ? 2 : 1, nullptr, .018f);
      };
      edge(f0, 0, seal * 1.6f, h1);
      edge(r0, -seal * 1.6f, 0, h1);
      sheet(k, f0, r0, 0, 0, 0, .035f, 5, 1, -.004f, 8);
      for (int e = 0; e < 2; e++) {
        Ln a = e ? w.r : w.f;
        float sg = e ? -1.f : 1.f, rr = .055f;
        vec3 c = G(at(a, h1) + sg * seal * 1.5f / sh.len0(h1), h1, -.002f);
        std::vector<vec3> ar;
        float H = sh.G(.5f, 1).y - sh.G(.5f, 0).y;
        for (int i = 0; i <= 5; i++) {
          float t = PI / 2 * i / 5, dx = rr * (1 - cosf(t)), dy = rr * (1 - sinf(t)), h = h1 - dy / H;
          ar.push_back(G(at(a, h) + sg * (seal * 1.5f + dx) / sh.len0(h), h, -.002f));
        }
        uint32_t b = k.m.vert(c, {0, 0, 1}, {0, 0});
        for (auto &p : ar) k.m.vert(p, {0, 0, 1}, {0, 0});
        for (int i = 0; i < 5; i++) {
          if (e)
            k.m.tri(b, b + 2 + i, b + 1 + i);
          else
            k.m.tri(b, b + 1 + i, b + 2 + i);
        }
      }
    });
    Mesh &gl = w.door < 0 ? o.pane[VP_GLASS_L] : o.dpane[w.door ? 2 : 0], &gr = w.door < 0 ? o.pane[VP_GLASS_RT] : o.dpane[w.door ? 3 : 1];
    pair(gl, gr, [&](Pen &k) {
      k.m.st = pane;
      sheet(k, w.f, w.r, 0, 0, 0, h1 + .01f, hi ? 5 : 1, hi ? 3 : 1, hi ? .010f : .003f);
    });
  }
  screen(false, o.body, o.pane[VP_GLASS_F]);
  if (rearScreen) screen(true, o.body, o.pane[VP_GLASS_R]);
  Pen r(&o.body);
  r.m.st = paint;
  r.hy = 0;
  r.grid(lin(0, roofBack, std::max(n(8), (int)(sh.len0(1) / step))), lin(-1, 1, n(12)), [&](float s, float b) { return sh.roof(s, b); });
}

void CarBuild::screen(bool rear, Mesh &d, Mesh &gl, float h0, float mx, float my0, float my1) {  // glass with a black printed border
  const int rows_ = hi && h0 == 0 ? 9 : n(5);
  auto P = [&](float b, float h) { return sh.screen(rear, b, lerp(h0, 1, h)); };
  Cuts U{-1, -1 + mx}, V{0, my0};
  for (int i = 1, k = n(12); i <= k; i++) U.push_back(lerp(-1 + mx, 1 - mx, (float)i / k));
  U.push_back(1);
  for (int i = 1; i <= rows_; i++) V.push_back(lerp(my0, 1 - my1, (float)i / rows_));
  V.push_back(1);
  int nu = (int)U.size() - 2, nv = (int)V.size() - 2;
  auto mid = [=](int i, int j) { return i > 0 && i < nu && j > 0 && j < nv; };
  Pen k(&d);
  k.m.st = S(0x0b0c0d, M_PLAIN, .22f);
  k.grid(U, V, P, 0, mid);
  Pen g(&gl);
  g.m.st = pane;
  g.grid(U, V, P, 0, [=](int i, int j) { return !mid(i, j); });
}
