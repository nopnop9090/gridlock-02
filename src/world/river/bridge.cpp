// GRIDLOCK '02 - the Hudson Bridge and its interchange
#include "world/river/bridge.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "map/jersey.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"

Kit::Way::Way(std::vector<vec3> q) : p(std::move(q)) {
  size_t n = p.size();
  s.resize(n);
  d.assign(n, 0);
  for (size_t i = 0; i < n; i++) {
    vec3 a = i ? norm(flat(p[i] - p[i - 1])) : vec3{0, 0, 0}, b = i + 1 < n ? norm(flat(p[i + 1] - p[i])) : vec3{0, 0, 0};
    if (!i) a = b;
    if (i + 1 == n) b = a;
    vec3 t = norm(a + b);
    float k = 1 / std::max(.5f, dot(t, a));
    s[i] = vec3{-t.z, 0, t.x} * k;
    if (i) d[i] = d[i - 1] + len(p[i] - p[i - 1]);
  }
  len_ = d.back();
}

vec3 Kit::Way::at(float q, vec3 *dir) const {
  size_t i = 1;
  while (i + 1 < p.size() && d[i] < q) i++;
  vec3 e = p[i] - p[i - 1];
  if (dir) *dir = norm(e);
  return p[i - 1] + e * ((q - d[i - 1]) / std::max(1e-4f, d[i] - d[i - 1]));
}

// Distance on the map from a point to the line; y gets the height there.
float Kit::Way::dist(vec3 q, float *y) const {
  float bd = 1e9f;
  for (size_t i = 1; i < p.size(); i++) {
    vec3 a = p[i - 1], e = p[i] - a;
    float t = sat(((q.x - a.x) * e.x + (q.z - a.z) * e.z) / std::max(1e-5f, e.x * e.x + e.z * e.z)), dx = q.x - a.x - e.x * t, dz = q.z - a.z - e.z * t,
          D = dx * dx + dz * dz;
    if (D < bd) {
      bd = D;
      if (y) *y = a.y + e.y * t;
    }
  }
  return sqrtf(bd);
}

// ---- the river, the bridge and New Jersey -----------------------------------
// Rectangular bar between two points: w across (level), h upright.
void Kit::strut(MB &m, vec3 a, vec3 b, float w, float h, bool caps) {
  vec3 d = norm(b - a), r = fabsf(d.y) > .99f ? vec3{0, 0, 1} : norm(cross(d, vec3{0, 1, 0})), u = cross(r, d);
  vec3 R_ = r * (w * .5f), U = u * (h * .5f);
  m.quad(a - R_ + U, a + R_ + U, b + R_ + U, b - R_ + U);
  m.quad(a + R_ - U, a - R_ - U, b - R_ - U, b + R_ - U);
  m.quad(a + R_ + U, a + R_ - U, b + R_ - U, b + R_ + U);
  m.quad(a - R_ - U, a - R_ + U, b - R_ + U, b - R_ - U);
  if (caps) {
    m.quad(a - R_ - U, a + R_ - U, a + R_ + U, a - R_ + U);
    m.quad(b + R_ - U, b - R_ - U, b - R_ + U, b + R_ + U);
  }
}

// Collision under a sloping line from a to b: the top runs from a.y + up to b.y + up, the underside is down below the lower end.
int Kit::slope(vec3 a, vec3 b, float hw, float down, float up, int surf, bool thin, float grow) {
  vec3 e = flat(b - a);
  float L = len(e);
  if (L < .01f) return -1;
  float g = (b.y - a.y) / L, yaw = atan2f(e.z, e.x);
  vec3 c = (a + b) * .5f;
  float hl = L * .5f + grow, lo = std::min(a.y, b.y) - fabsf(g) * grow + up, hi = std::max(a.y, b.y) + fabsf(g) * grow + up;
  if (hi - lo < .004f) return solid(SOL_BOX, c, {hl, 0, hw}, yaw, lo - up - down, hi, hi, surf, thin);
  return solid(SOL_WEDGE, c, {hl, 0, hw}, g >= 0 ? yaw : yaw + PI, lo - up - down, lo, hi, surf, thin);
}

// A strip of surface between two offsets to the right of a line.
void Kit::ribbon(const Way &w, size_t i0, size_t i1, float a, float b, float y, Finish f) {
  MB m = mb();
  m.st = f;
  for (size_t i = i0; i < i1; i++) m.quad(w.off(i, b, y), w.off(i + 1, b, y), w.off(i + 1, a, y), w.off(i, a, y));
}

// Wall swept along a line: th thick, from y0 to y1 above it.
void Kit::wall(const Way &w, size_t i0, size_t i1, float o, float th, float y0, float y1, Finish f, Finish cap) {
  MB m = mb();
  float a = o - th * .5f, b = o + th * .5f;
  for (size_t i = i0; i < i1; i++) {
    m.st = f;
    m.quad(w.off(i, b, y0), w.off(i + 1, b, y0), w.off(i + 1, b, y1), w.off(i, b, y1));
    m.quad(w.off(i + 1, a, y0), w.off(i, a, y0), w.off(i, a, y1), w.off(i + 1, a, y1));
    m.st = cap;
    m.quad(w.off(i, b, y1), w.off(i + 1, b, y1), w.off(i + 1, a, y1), w.off(i, a, y1));
  }
}

// Painted line along a road; dash > 0 breaks it into dashes with gaps.
void Kit::stripe(const Way &w, float s0, float s1, float o, float wd, unsigned c, float dash, float gap, float y) {
  MB m = mb();
  m.st = S(c, M_PAINT, .7f);
  float s = s0;
  while (s < s1 - .2f) {
    float e = dash > 0 ? std::min(s1, s + dash) : s1;
    for (float q = s; q < e - .05f;) {
      float r = std::min(e, q + 4);
      vec3 da, db, a = w.at(q, &da), b = w.at(r, &db);
      vec3 na = norm(vec3{-da.z, 0, da.x}), nb = norm(vec3{-db.z, 0, db.x}), u{0, y, 0};
      a += na * o + u;
      b += nb * o + u;
      m.quad(a + na * (wd * .5f), b + nb * (wd * .5f), b - nb * (wd * .5f), a - na * (wd * .5f));
      q = r;
    }
    s = e + (dash > 0 ? gap : 1e9f);
  }
}

// Four-cornered plate of thickness th, corners counter-clockwise seen from its top.
void Kit::plate(MB &m, vec3 a, vec3 b, vec3 c, vec3 d, float th) {
  vec3 n = norm(cross(b - a, c - a)) * th;
  m.quad(a, b, c, d);
  m.quad(d - n, c - n, b - n, a - n);
  m.quad(a - n, b - n, b, a);
  m.quad(b - n, c - n, c, b);
  m.quad(c - n, d - n, d, c);
  m.quad(d - n, a - n, a, d);
}

// Rows of windows on a wall. o: bottom left, r: along it, n: out of it.
void Kit::panes(vec3 o, vec3 r, vec3 n, float w, int nx, int ny, float ww, float wh, float y0, float fh, int seed, unsigned trim) {
  MB m = facade(o, r, n);
  float bw = w / std::max(1, nx);
  for (int j = 0; j < ny; j++)
    for (int i = 0; i < nx; i++) {
      float x = i * bw + (bw - ww) * .5f, y = y0 + j * fh, u = i * 3.1f + (3.1f - ww) * .5f + seed * 31.f;
      if (trim) {
        m.st = S(trim, M_WOOD, .7f, 0, .1f);
        m.bbox({x - .1f, y - .12f, 0}, {x + ww + .1f, y + wh + .1f, .04f}, 16);
      }
      m.st = S(0xffffff, M_WINDOW, .1f);
      m.quadUV({x, y, .045f}, {x + ww, y, .045f}, {x + ww, y + wh, .045f}, {x, y + wh, .045f}, {u, y, u + ww, y + wh});
    }
}

// Ship's hull, stern at local x = 0 and bow at x = L; heights are the world's. Red below the waterline.
void Kit::hull(MB &m, float L, float B, float yd, float rake, Finish paint, unsigned boot, int n, float full, float sheer, float stern) {
  auto P = [&](float t, float v, float s) {
    float f = full - .10f * (1 - v), q = t < f ? 0 : (t - f) / (1 - f),
          w = B * .5f * powf(std::max(0.f, 1 - q * q), lerp(1.15f, .7f, v)) * lerp(stern, 1, smooth(0, .14f, t)) * lerp(.86f, 1, smooth(0, .4f, v));
    return vec3{t * (L - rake * (1 - v)), lerp(WATER_Y - 1.4f, yd + sheer * t * t, v), s * std::max(w, .04f)};
  };
  float vw = (1.4f + .45f) / (yd - WATER_Y + 1.4f);
  for (float s : {-1.f, 1.f})
    for (int k = 0; k < 2; k++) {
      m.st = k ? paint : S(boot, M_METAL, .6f);
      float a = k ? vw : 0, b = k ? 1.f : vw;
      patch(m, n, k ? 3 : 1, [&](float u, float v) { return P(s > 0 ? u : 1 - u, lerp(a, b, v), s); }, {0, 0, L, yd});
    }
  m.st = paint;
  for (int k = 0; k < 4; k++) m.quad(P(0, k * .25f, -1), P(0, k * .25f, 1), P(0, k * .25f + .25f, 1), P(0, k * .25f + .25f, -1));
}

void Kit::deckTop(MB &m, float L, float B, float y, float full, float stern, float sheer, int n) {
  auto W_ = [&](float t) {
    float q = t < full ? 0 : (t - full) / (1 - full);
    return B * .5f * powf(std::max(0.f, 1 - q * q), .7f) * lerp(stern, 1, smooth(0, .14f, t));
  };
  for (int i = 0; i < n; i++) {
    float a = (float)i / n, b = (i + 1.f) / n;
    m.quad({a * L, y + sheer * a * a, W_(a)}, {b * L, y + sheer * b * b, W_(b)}, {b * L, y + sheer * b * b, -W_(b)}, {a * L, y + sheer * a * a, -W_(a)});
  }
}

// Six-cornered solid for a hull; p, yaw as the mesh's transform.
void Kit::hullSolid(vec3 p, float yaw, float L, float B, float y1, int surf) {
  vec3 f = yawDir(yaw), r{-f.z, 0, f.x};
  Poly q;
  for (vec2 c : {vec2{0, -.44f}, vec2{.72f, -.5f}, vec2{.99f, -.06f}, vec2{.99f, .06f}, vec2{.72f, .5f}, vec2{0, .44f}}) {
    vec3 w = p + f * (c.x * L) + r * (c.y * B);
    q.push_back({w.x, w.z});
  }
  solidPoly(q, RIVERBED, y1, surf);
}

// ---- the Hudson Bridge ------------------------------------------------------
float Kit::cableY(float x) {  // centre of the main cables
  const float mid = (BR_TOWER_E + BR_TOWER_W) * .5f, h = (BR_TOWER_E - BR_TOWER_W) * .5f, low = bridgeY(mid) + 4.6f;
  if (x <= BR_TOWER_E && x >= BR_TOWER_W) {
    float u = (x - mid) / h;
    return low + (BR_TOWER_H - low) * u * u;
  }
  bool e = x > BR_TOWER_E;
  float x0 = e ? BR_TOWER_E : BR_TOWER_W, x1 = e ? CAB_E : CAB_W, y1 = bridgeY(x1) + .3f, u = sat((x - x0) / (x1 - x0));
  return lerp(BR_TOWER_H, y1, u) - 4 * (e ? 4.f : 9.f) * u * (1 - u);
}

Kit::Way Kit::deckWay(float x0, float x1) const {  // the deck from x1 west to x0, cut finely where it curves and at the ramps
  std::vector<float> xs;
  for (float x = x1; x > x0 + .1f; x -= x > -148 ? 5.f : 10.f) xs.push_back(x);
  xs.push_back(x0);
  for (float q : {-196.f, -535.f, -550.f, -559.f, -566.f, -590.f, BR_X1, CAB_E + 3, CAB_E - 3, CAB_W + 3, CAB_W - 3})
    if (q < x1 - .1f && q > x0 + .1f) xs.push_back(q);
  std::sort(xs.rbegin(), xs.rend());
  xs.erase(std::unique(xs.begin(), xs.end(), [](float a, float b) { return fabsf(a - b) < .2f; }), xs.end());
  std::vector<vec3> p;
  for (float x : xs) p.push_back({x, bridgeY(x), BR_Z});
  return Way(p);
}

// The bare steel of one tower. fine: every member as a box, else flat strips on the outside faces.
void Kit::tower(float tx, bool fine) {
  MB m = mb();
  Finish st = S(STEEL, M_METAL, .5f), dk = S(STEEL2, M_METAL, .55f);
  const float zi = 13.5f, zo = 18.7f, HX = 4.4f;
  auto bar = [&](vec3 a, vec3 b, vec3 n, float w, float t = .32f) {
    if (fine) {
      vec3 d = norm(b - a), r = norm(cross(d, n));
      vec3 A = r * (w * .5f), N = n * (t * .5f);
      m.quad(a - A + N, a + A + N, b + A + N, b - A + N);
      m.quad(a + A - N, a - A - N, b - A - N, b + A - N);
      m.quad(a + A + N, a + A - N, b + A - N, b + A + N);
      m.quad(a - A - N, a - A + N, b - A + N, b - A - N);
    } else
      strip(m, a, b, n, w);
  };
  std::vector<float> lv = {5};
  float dkY = bridgeY(tx);
  while (lv.back() < TOWER_TOP - 5) lv.push_back(lv.back() + (lv.back() < dkY ? 8.2f : 7.6f));
  lv.back() = TOWER_TOP - 2;
  for (float s : {-1.f, 1.f}) {
    float z0 = s * zi, z1 = s * zo, cz = (z0 + z1) * .5f;
    m.st = S(0xa8a294, M_STONE, .85f, 0, 1);
    m.bbox({tx - 9, RIVERBED, BR_Z + s * 11 - (s < 0 ? 11.f : 0.f)}, {tx + 9, 4, BR_Z + s * 11 + (s > 0 ? 11.f : 0.f)});
    m.st = S(0x8c8678, M_STONE, .85f, 0, 1);
    m.bbox({tx - 7, 4, BR_Z + cz - 4.6f}, {tx + 7, 5.2f, BR_Z + cz + 4.6f});
    m.st = st;
    for (float x : {-HX, HX})
      for (float z : {z0, z1}) {
        float in = z == z0 ? s * .55f : -s * .55f;
        m.bbox({tx + x - .6f, 5, BR_Z + z + in - .55f}, {tx + x + .6f, TOWER_TOP - 1, BR_Z + z + in + .55f}, 12);
      }  // four corner posts
    for (size_t i = 0; i + 1 < lv.size(); i++) {
      float a = lv[i], b = lv[i + 1];
      m.st = st;
      for (float x : {-HX, HX}) {
        vec3 n{x > 0 ? 1.f : -1.f, 0, 0};
        float X = tx + x + n.x * .3f;
        bar({X, b, BR_Z + z0}, {X, b, BR_Z + z1}, n, .7f);
        bar({X, a, BR_Z + z0}, {X, b, BR_Z + z1}, n, .5f);
        bar({X, a, BR_Z + z1}, {X, b, BR_Z + z0}, n, .5f);
      }
      for (float z : {z0, z1}) {
        vec3 n{0, 0, z == z1 ? s : -s};
        float Z = BR_Z + z;
        bar({tx - HX, b, Z}, {tx + HX, b, Z}, n, .7f);
        m.st = dk;
        bar({tx - HX, a, Z}, {tx + HX, b, Z}, n, .5f);
        bar({tx + HX, a, Z}, {tx - HX, b, Z}, n, .5f);
        m.st = st;
      }
      if (fine && (i % 2)) {
        m.st = dk;
        m.bbox({tx - HX, b - .12f, BR_Z + std::min(z0, z1)}, {tx + HX, b, BR_Z + std::max(z0, z1)});
      }  // inspection floors
    }
    m.st = st;
    m.bbox({tx - HX - 1, TOWER_TOP - 2, BR_Z + std::min(z0, z1) - .8f}, {tx + HX + 1, TOWER_TOP, BR_Z + std::max(z0, z1) + .8f});
    m.st = dk;
    m.bbox({tx - 2.6f, TOWER_TOP, BR_Z + cz - 1.5f}, {tx + 2.6f, TOWER_TOP + 1.5f, BR_Z + cz + 1.5f});  // cable saddle
    if (fine) {
      m.st = st;
      for (float x : {-HX - .9f, HX + .9f})
        for (float y : {.55f, 1.05f}) strut(m, {tx + x, TOWER_TOP + y, BR_Z + s * (zi - .7f)}, {tx + x, TOWER_TOP + y, BR_Z + s * (zo + .7f)}, .07f, .07f);
      for (float y : {.55f, 1.05f})
        strut(m, {tx - HX - .9f, TOWER_TOP + y, BR_Z + s * (zo + .7f)}, {tx + HX + .9f, TOWER_TOP + y, BR_Z + s * (zo + .7f)}, .07f, .07f);
    }
  }
  // arches between the legs: one high over the road, one under it
  auto arch = [&](float spring, float crown, float top, int n) {
    for (float x : {-HX, HX}) {
      vec3 nn{x > 0 ? 1.f : -1.f, 0, 0};
      float X = tx + x + nn.x * .2f;
      auto P = [&](int k, bool up) {
        float z = lerp(-zi, zi, (float)k / n), q = z / zi, y = up ? top : lerp(spring, crown, sqrtf(std::max(0.f, 1 - q * q)));
        return vec3{X, y, BR_Z + z};
      };
      m.st = st;
      bar(P(0, true), P(n, true), nn, 1.0f, .5f);
      for (int k = 0; k < n; k++) {
        m.st = st;
        bar(P(k, false), P(k + 1, false), nn, 1.05f, .5f);
        if (k) bar(P(k, false), P(k, true), nn, .42f);
        m.st = dk;
        bar(P(k, false), P(k + 1, true), nn, .34f);
        bar(P(k + 1, false), P(k, true), nn, .34f);
        if (fine && x > 0) {
          vec3 o{-2 * X + 2 * tx, 0, 0};
          m.st = dk;
          if (k % 2 == 0) {
            bar(P(k, false), P(k, false) + o, {0, 1, 0}, .4f);
            bar(P(k, true), P(k, true) + o, {0, 1, 0}, .4f);
          }
        }
      }
    }
  };
  arch(66, 95, 106, 10);
  arch(9, dkY - 12, dkY - 7.2f, 10);
  m.st = st;
  for (float x : {-HX, HX}) m.bbox({tx + x - .5f, TOWER_TOP - 3.4f, BR_Z - zi}, {tx + x + .5f, TOWER_TOP - 2, BR_Z + zi});
  if (fine) {
    m.st = dk;
    m.bbox({tx - 1.6f, TOWER_TOP - .3f, BR_Z - zi}, {tx + 1.6f, TOWER_TOP, BR_Z + zi});
    m.st = st;
    for (float x : {-1.55f, 1.55f})
      for (float y : {.5f, 1.0f}) strut(m, {tx + x, TOWER_TOP + y, BR_Z - zi + .6f}, {tx + x, TOWER_TOP + y, BR_Z + zi - .6f}, .06f, .06f);
  }
  if (!fine) return;
  m.st = S(0xffffff, M_SIGN, .8f);
  for (float n : {-1.f, 1.f})
    if (tx == BR_TOWER_E) decal(m, {tx + n * 1.2f, 71, BR_Z + n * 5.1f}, {0, 0, -10.2f * n}, {0, 19, 0}, tStars);
  for (float s : {-1.f, 1.f}) {
    float a = BR_Z + s * zi, b = BR_Z + s * zo;
    solidBox({tx - HX - .6f, RIVERBED, std::min(a, b)}, {tx + HX + .6f, TOWER_TOP, std::max(a, b)}, SF_METAL);
    solidBox({tx - 9, RIVERBED, BR_Z + s * 11 - (s < 0 ? 11.f : 0.f)}, {tx + 9, 4, BR_Z + s * 11 + (s > 0 ? 11.f : 0.f)}, SF_CONCRETE);
    solidBox({tx - 2.6f, TOWER_TOP, BR_Z + s * (zi + zo) * .5f - 1.5f}, {tx + 2.6f, TOWER_TOP + 1.5f, BR_Z + s * (zi + zo) * .5f + 1.5f}, SF_METAL, true);
  }
  solidBox({tx - 1.6f, TOWER_TOP - 3, BR_Z - zi}, {tx + 1.6f, TOWER_TOP, BR_Z + zi}, SF_METAL, true);
  for (float s : {-1.f, 1.f})
    rail({{tx + s * 1.55f, TOWER_TOP + 1.03f, BR_Z - zi + .6f}, {tx + s * 1.55f, TOWER_TOP + 1.03f, BR_Z + zi - .6f}}, SF_METAL, "Tower Top");
  ladder({tx + 9, RIVERBED, BR_Z - 6}, 0, 4 - RIVERBED);
}

// Rungs on a wall that a swimmer can climb: a flight of shallow solids. p at the foot, yaw points away from the wall, h: height.
void Kit::ladder(vec3 p, float yaw, float h) {
  MB m = mb();
  m.X = mAt({p.x, 0, p.z}, yaw);
  m.st = S(0xc8a21c, M_METAL, .5f);
  float y1 = p.y + h, y0 = WATER_Y - 1.4f;
  for (float s : {-.3f, .3f}) {
    m.cyl({.18f, y0, s}, {.18f, y1 + .95f, s}, .035f, .035f, 6, false);
    m.cyl({.18f, y1 + .95f, s}, {-.5f, y1 + .95f, s}, .035f, .035f, 6, false);
    m.cyl({-.5f, y1 + .95f, s}, {-.5f, y1, s}, .035f, .035f, 6, false);
  }
  for (float y = y0 + .2f; y < y1; y += .33f) m.cyl({.18f, y, -.3f}, {.18f, y, .3f}, .02f, .02f, 5, false);
  int n = std::max(3, (int)ceilf((y1 - WATER_Y + .9f) / .34f));
  for (int i = 0; i < n; i++) {
    float t = lerp(WATER_Y - .55f, y1, (i + 1.f) / n), d = .24f * (n - i);
    solid(SOL_BOX, vec3{p.x, 0, p.z} + yawDir(yaw) * (d * .5f), {d * .5f, 0, .55f}, yaw, t - .4f, t, t, SF_METAL, true);
  }
}

void Kit::roadSignBoard(vec3 a, vec3 r, float h, vec4 uv, float depth) {
  MB m = mb();
  vec3 u{0, h, 0}, n = norm(cross(r, u));
  m.st = S(0x9aa2a4, M_METAL, .5f, 0, .5f);
  vec3 b = a - n * depth;
  m.quad(b + r, b, b + u, b + r + u);
  m.quad(b, a, a + u, b + u);
  m.quad(a + r, b + r, b + r + u, a + r + u);
  m.quad(a + u, a + r + u, b + r + u, b + u);
  m.quad(b, b + r, a + r, a);
  decal(m, a, r, u, uv, .04f);
  m.st.param = 1;
}

// Truss across the road carrying signs. x0, z0..z1: feet; y: road level; face -1 reads for traffic heading west (east side of the truss), +1 for traffic
// heading east.
void Kit::gantry(float x, float y, float z0, float z1, const std::vector<std::pair<vec2, vec4>> &west, const std::vector<std::pair<vec2, vec4>> &east) {
  MB m = mb();
  m.st = S(0x8f999c, M_METAL, .5f, 0, .4f);
  const float h = 6.0f, H = 1.5f;
  for (float z : {z0, z1}) {
    for (float q : {-.55f, .55f}) m.cyl({x + q, y - .2f, z}, {x + q, y + h + H, z}, .13f, .11f, 8, false);
    for (int k = 0; k < 5; k++) strut(m, {x - .55f, y + .3f + k * 1.2f, z}, {x + .55f, y + 1.4f + k * 1.2f, z}, .05f, .05f);
    solid(SOL_BOX, {x, 0, z}, {.7f, 0, .16f}, 0, y - .2f, y + h + H, y + h + H, SF_METAL, true);
  }
  int n = std::max(4, (int)((z1 - z0) / 1.6f));
  for (float q : {-.55f, .55f})
    for (float v : {h, h + H}) m.cyl({x + q, y + v, z0}, {x + q, y + v, z1}, .075f, .075f, 6, false);
  for (int k = 0; k < n; k++) {
    float a = lerp(z0, z1, (float)k / n), b = lerp(z0, z1, (k + 1.f) / n);
    for (float q : {-.55f, .55f}) strut(m, {x + q, y + (k & 1 ? h : h + H), a}, {x + q, y + (k & 1 ? h + H : h), b}, .05f, .05f);
    strut(m, {x - .55f, y + h, a}, {x + .55f, y + h, b}, .05f, .05f);
    strut(m, {x - .55f, y + h + H, b}, {x + .55f, y + h + H, a}, .05f, .05f);
  }
  solidBox({x - .6f, y + h, z0}, {x + .6f, y + h + H, z1}, SF_METAL, true);
  for (int f = 0; f < 2; f++)
    for (auto &b : f ? east : west) {
      float w = b.first.y, c = b.first.x, hh = w * fabsf((b.second.w - b.second.y) / (b.second.z - b.second.x));
      if (f)
        roadSignBoard({x - .72f, y + h - .5f, c - w * .5f}, {0, 0, w}, hh, b.second);
      else
        roadSignBoard({x + .72f, y + h - .5f, c + w * .5f}, {0, 0, -w}, hh, b.second);
      m.st = S(0xfff0d0, M_GLOW, .5f, .2f);
      m.box({x + (f ? -1.5f : 1.5f), y + h - .7f, c}, {.12f, .05f, w * .35f});
      m.st = S(0x8f999c, M_METAL, .5f, 0, .4f);
    }
}

void Kit::bridgeNear(float x0, float x1) {
  Way w = deckWay(x0, x1);
  size_t n = w.p.size() - 1;
  const Finish conc = S(0xb9b2a4, M_STONE, .85f, 0, 1), cap = S(0xc6c0b2, M_STONE, .8f, 0, 1), st = S(STEEL, M_METAL, .5f), dk = S(STEEL2, M_METAL, .55f),
               road = S(0x3a3a3c, M_ASPHALT, .9f);
  MB m = mb();
  ribbon(w, 0, n, -BR_HW, BR_HW, .004f, road);
  wall(w, 0, n, 0, .26f, 0, .34f, conc, cap);
  wall(w, 0, n, 0, .16f, .3f, .84f, conc, cap);
  for (size_t i = 0; i < n; i++) {
    vec3 a = w.p[i], b = w.p[i + 1];
    float xm = (a.x + b.x) * .5f;
    bool ground_ = xm > -196;
    slope(a, b, BR_OUT, ground_ ? 60.f : 1.5f, 0, SF_ASPHALT);
    slope(a, b, .14f, 0, .84f, SF_CONCRETE, true);
    m.st = dk;
    m.quad(a + vec3{0, -1.1f, -BR_OUT}, b + vec3{0, -1.1f, -BR_OUT}, b + vec3{0, -1.1f, BR_OUT}, a + vec3{0, -1.1f, BR_OUT});
    for (float s : {-1.f, 1.f}) {  // travelling west, the north side is on the right: offset o = -s * z
      bool open = mouth(s, xm), plat = fabsf(xm - CAB_E) < 3 || fabsf(xm - CAB_W) < 3;
      float o = -s;
      if (open) {
        ribbon(w, i, i + 1, std::min(o * BR_HW, o * BR_OUT), std::max(o * BR_HW, o * BR_OUT), .004f, road);
        continue;
      }
      if (a.x < -103) {  // kerb wall, walkway, railing
        if (merge(s, xm))
          ribbon(w, i, i + 1, std::min(o * BR_HW, o * BR_OUT), std::max(o * BR_HW, o * BR_OUT), .004f, road);
        else {
          wall(w, i, i + 1, o * 10.15f, .30f, 0, .30f, conc, cap);
          wall(w, i, i + 1, o * 10.15f, .16f, .30f, .86f, conc, cap);
          if (a.x < -116) slope(a + vec3{0, 0, s * 10.15f}, b + vec3{0, 0, s * 10.15f}, .13f, 0, .86f, SF_CONCRETE, true);
          ribbon(w, i, i + 1, std::min(o * 10.3f, o * BR_OUT), std::max(o * 10.3f, o * BR_OUT), .17f, S(0xb0a898, M_SIDEWALK, .9f));
          slope(a + vec3{0, 0, s * 11.55f}, b + vec3{0, 0, s * 11.55f}, 1.25f, 0, .17f, SF_CONCRETE);
        }
        if (!plat) {
          vec3 p = a + vec3{0, .17f, s * 12.62f}, q = b + vec3{0, .17f, s * 12.62f};
          int k = std::max(1, (int)roundf(len(b - a) / 2.5f));
          m.st = st;
          strut(m, p + vec3{0, 1.08f, 0}, q + vec3{0, 1.08f, 0}, .11f, .08f);
          for (float y : {.16f, .62f}) strut(m, p + vec3{0, y, 0}, q + vec3{0, y, 0}, .05f, .06f);
          for (int j = 0; j < k; j++) {
            vec3 c = lerp(p, q, (float)j / k), d = lerp(p, q, (j + 1.f) / k);
            m.box(c + vec3{0, .56f, 0}, {.05f, .56f, .05f}, 12);
            vec3 u{0, .16f, 0}, v{0, 1.04f, 0};
            strut(m, c + u, d + v, .03f, .04f);
            strut(m, c + v, d + u, .03f, .04f);
          }
          slope(p, q, .06f, .1f, 1.12f, SF_METAL, true);
        } else {
          for (float e : {-1.f, 1.f}) {
            vec3 c = (a + b) * .5f + vec3{e * 3, 0, 0};
            if (e > 0 ? i == 0 || fabsf(w.p[i].x - c.x) > .3f : fabsf(w.p[i + 1].x - c.x) > .3f) continue;
          }
        }
      }
      m.st = st;
      vec3 f{0, 0, s * BR_OUT};
      if (s < 0)
        m.quad(b + f + vec3{0, -1.5f, 0}, a + f + vec3{0, -1.5f, 0}, a + f + vec3{0, .18f, 0}, b + f + vec3{0, .18f, 0});
      else
        m.quad(a + f + vec3{0, -1.5f, 0}, b + f + vec3{0, -1.5f, 0}, b + f + vec3{0, .18f, 0}, a + f + vec3{0, .18f, 0});
    }
  }
  // grindable edges, one run per tile and side, broken where the ramps join
  auto run = [&](float s, float z, float up, const char *name, float xs) {
    std::vector<vec3> p;
    for (size_t i = 0; i <= n; i++) {
      float xm = i < n ? (w.p[i].x + w.p[i + 1].x) * .5f : 0;
      bool cut = z > 1 && i < n && (mouth(s, xm) || (z < 12 && merge(s, xm)));
      if (w.p[i].x < xs) p.push_back(w.p[i] + vec3{0, up, s * z});
      if ((cut || i == n) && p.size() > 1) rail(p, z > 12 ? SF_METAL : SF_CONCRETE, name);
      if (cut) p.clear();
    }
  };
  run(1, 0, .84f, "Median", -90);
  for (float s : {-1.f, 1.f}) {
    run(s, 10.15f, .86f, "Bridge Barrier", -116);
    run(s, 12.62f, 1.29f, "Bridge Railing", -104);
  }
  // paint
  float L = w.len_;
  for (float s : {-1.f, 1.f}) {
    stripe(w, 0, L, s * .52f, .12f, 0xd8a81c);
    stripe(w, 0, L, s * 9.72f, .12f, 0xe8e4d8);
    for (float q : {3.62f, 6.75f}) stripe(w, fmodf(12 - fmodf(-98 - x1, 12), 12), L, s * q, .11f, 0xe8e4d8, 3, 9);
  }
  // finger joints
  auto joint = [&](float x) {
    if (x < x0 + .3f || x > x1 - .3f) return;
    float y = bridgeY(x) + .012f;
    m.st = S(0x55595a, M_METAL, .4f, 0, .8f);
    m.quad({x - .34f, y, BR_Z + BR_HW}, {x + .34f, y, BR_Z + BR_HW}, {x + .34f, y, BR_Z - BR_HW}, {x - .34f, y, BR_Z - BR_HW});
    m.st = S(0x17181a, M_PLAIN, .9f);
    for (float z = -BR_HW + .1f; z < BR_HW; z += .42f)
      m.quad({x - .16f, y + .005f, BR_Z + z + .07f}, {x + .16f, y + .005f, BR_Z + z + .07f}, {x + .16f, y + .005f, BR_Z + z},
             {x - .16f, y + .005f, BR_Z + z});
  };
  for (float x : {-200.f, -360.f, BR_X1, BR_TOWER_E, -700.f, -870.f, -1040.f, BR_TOWER_W, -1260.f, BR_X2 + 1.5f}) joint(x);
  // lamps on both kerbs, staggered
  for (int k = 0; k < 40; k++) {
    float x = -128 - k * 34.f;
    if (x < x0 || x >= x1) continue;
    float s = k & 1 ? 1.f : -1.f;
    if (mouth(s, x) || mouth(s, x - 3) || mouth(s, x + 3) || merge(s, x)) continue;
    prop(PR_LAMP, {x, bridgeY(x) + .03f, BR_Z + s * 10.55f}, s > 0 ? -PI / 2 : PI / 2);
  }
  for (float tx : {BR_TOWER_E, BR_TOWER_W})
    if (tx >= x0 && tx < x1) tower(tx, true);
  under(x0, x1, true);
  cables(x0, x1, true);
  anchorages(x0, x1, true);
  auto on = [&](float x) { return x >= x0 && x < x1; };
  float g = 11.0f;
  if (on(-300)) gantry(-300, bridgeY(-300), BR_Z - g, BR_Z + g, {{{BR_Z - 5.2f, 8.2f}, tGreen[0]}}, {{{BR_Z + 5.2f, 8.2f}, tGreen[1]}});
  if (on(-640)) gantry(-640, bridgeY(-640), BR_Z - g, BR_Z + g, {{{BR_Z - 5.2f, 8.2f}, tGreen[2]}}, {{{BR_Z + 5.2f, 8.2f}, tGreen[3]}});
  if (on(-1000)) gantry(-1000, bridgeY(-1000), BR_Z - g, BR_Z + g, {{{BR_Z - 5.2f, 8.2f}, tGreen[4]}}, {{{BR_Z + 5.2f, 8.2f}, tGreen[5]}});
  if (on(-1330)) gantry(-1330, bridgeY(-1330), BR_Z - g, BR_Z + g, {{{BR_Z - 5.2f, 8.2f}, tGreen[6]}}, {{{BR_Z + 5.2f, 8.2f}, tGreen[7]}});
  if (on(-872))
    for (float s : {-1.f, 1.f}) {
      float y = bridgeY(-872) + 1.5f;
      vec3 a{-872 - s * .02f, y, BR_Z + s * 13.0f};
      m.st = st;
      strut(m, {-872, y - 1.4f, a.z}, {-872, y + 1.2f, a.z}, .1f, .1f);
      roadSignBoard({-872 + s * .06f, y, a.z + 1.1f * s}, {0, 0, -2.2f * s}, .75f, tLine[s > 0 ? 1 : 0], .06f);
    }
}

// Steel below the road, and what holds up the approach.
void Kit::under(float x0, float x1, bool fine) {
  MB m = mb();
  Finish st = S(STEEL, M_METAL, .5f), dk = S(STEEL2, M_METAL, .55f);
  const float P = 10;
  auto bar = [&](vec3 a, vec3 b, float w, float h) {
    if (fine)
      strut(m, a, b, w, h);
    else
      strip(m, a, b, {0, 0, b.z > BR_Z ? 1.f : -1.f}, h);
  };
  for (float x = x1; x > x0 + .1f; x -= P) {
    float a = std::max(x0, x - P), D = trussDepth((a + x) * .5f), ya = bridgeY(a), yb = bridgeY(x);
    if (x > BR_X1 + .5f) {  // plate girders
      if (x > -190) continue;
      m.st = dk;
      for (float z : {-9.2f, -3.2f, 3.2f, 9.2f})
        if (fine || fabsf(z) > 5) bar({a, ya - 2.0f, BR_Z + z}, {x, yb - 2.0f, BR_Z + z}, .5f, 1.8f);
      if (fine) strut(m, {a, ya - 1.6f, BR_Z - 12.4f}, {a, ya - 1.6f, BR_Z + 12.4f}, .3f, .8f);
      continue;
    }
    for (float s : {-1.f, 1.f}) {
      float z = BR_Z + s * 12.35f;
      m.st = st;
      bar({a, ya - 1.3f, z}, {x, yb - 1.3f, z}, .45f, .6f);
      bar({a, ya - 1.2f - D, z}, {x, yb - 1.2f - D, z}, .5f, .6f);
      m.st = dk;
      bar({a, ya - 1.3f, z}, {a, ya - 1.2f - D, z}, .28f, .34f);
      bar({a, ya - 1.3f, z}, {x, yb - 1.2f - D, z}, .26f, .32f);
      bar({a, ya - 1.2f - D, z}, {x, yb - 1.3f, z}, .26f, .32f);
    }
    if (fine) {
      m.st = dk;
      strut(m, {a, ya - 1.65f, BR_Z - 14.2f}, {a, ya - 1.65f, BR_Z + 14.2f}, .4f, .9f);
      strut(m, {a, ya - 1.2f - D, BR_Z - 12.35f}, {a, ya - 1.2f - D, BR_Z + 12.35f}, .3f, .4f);
      strut(m, {a, ya - 1.2f - D, BR_Z - 12.35f}, {x, yb - 1.2f - D, BR_Z + 12.35f}, .22f, .22f);
      strut(m, {a, ya - 1.2f - D, BR_Z + 12.35f}, {x, yb - 1.2f - D, BR_Z - 12.35f}, .22f, .22f);
      strut(m, {a, ya - 2, BR_Z}, {a, ya - 1.2f - D, BR_Z - 12}, .18f, .2f);
      strut(m, {a, ya - 2, BR_Z}, {a, ya - 1.2f - D, BR_Z + 12}, .18f, .2f);
      for (float z : {-6.f, 0.f, 6.f}) strut(m, {a, ya - 1.45f, BR_Z + z}, {x, yb - 1.45f, BR_Z + z}, .22f, .55f);
    }
  }
  // stone ramp off 10th Avenue
  if (x1 > -196) {
    Way w = deckWay(std::max(x0, -196.f), x1);
    size_t n = w.p.size() - 1;
    for (size_t i = 0; i < n; i++)
      for (float s : {-1.f, 1.f}) {
        vec3 a = w.p[i], b = w.p[i + 1], f{0, 0, s * (BR_OUT - .06f)};
        m.st = S(0xa49a88, M_STONE, .9f, 0, .6f);
        vec3 A = a + f, B = b + f, A0{A.x, 0, A.z}, B0{B.x, 0, B.z};
        if (s < 0)
          m.quad(B0, A0, A, B);
        else
          m.quad(A0, B0, B, A);
        if (fine && a.y > 2.2f && i % 2 == 0) {
          m.st = S(0xb8ae9a, M_STONE, .85f, 0, 1);
          m.bbox({a.x - .5f, 0, A.z - (s < 0 ? .16f : 0.f)}, {a.x + .5f, a.y - .4f, A.z + (s > 0 ? .16f : 0.f)});
        }
      }
    if (x0 <= -196) {
      float y = bridgeY(-196) - 1;
      m.st = S(0xa49a88, M_STONE, .9f, 0, .6f);
      m.quad({-196, 0, BR_Z - 12.7f}, {-196, 0, BR_Z + 12.7f}, {-196, y, BR_Z + 12.7f}, {-196, y, BR_Z - 12.7f});
      if (fine) {
        m.st = S(0x2c3236, M_METAL, .6f);
        m.box({-196.04f, 1.1f, BR_Z + 5}, {.05f, 1.1f, .6f});
        sign({-196.08f, 1.2f, BR_Z - 4}, {0, 0, 5}, {0, 2.1f, 0}, tTags[2]);
      }
    }
  }
  // steel bents with arched knees
  for (float x : {-222.f, -248.f, -280.f, -304.f, -328.f, -352.f, -376.f, -400.f, -424.f})
    if (x >= x0 && x < x1) {
      float y = bridgeY(x) - 2.9f;
      m.st = st;
      strut(m, {x, y + .1f, BR_Z - 11.2f}, {x, y + .1f, BR_Z + 11.2f}, 1.0f, 1.3f, true);
      for (float s : {-1.f, 1.f}) {
        float z = BR_Z + s * 10.4f;
        m.st = st;
        m.bbox({x - .55f, 0, z - .55f}, {x + .55f, y, z + .55f}, 12);
        m.st = S(0xa49a88, M_STONE, .9f, 0, .6f);
        m.bbox({x - .85f, 0, z - .85f}, {x + .85f, 1.3f, z + .85f}, 4);
        if (fine) {
          solidBox({x - .8f, 0, z - .8f}, {x + .8f, y, z + .8f}, SF_METAL);
          m.st = dk;
          vec3 p{x, y - 6.0f, z - s * .5f};
          for (int k = 1; k <= 7; k++) {
            float t = PI * .5f * k / 7;
            vec3 q{x, y - 6.0f + 5.5f * sinf(t), z - s * (.5f + 7.5f * (1 - cosf(t)))};
            strut(m, p, q, .5f, .4f);
            p = q;
          }
          for (float h = 3.2f; h < y - 1; h += 2.6f) m.box({x, h, z}, {.62f, .07f, .62f});
        }
      }
      if (fine) {
        m.st = dk;
        strut(m, {x, y - 1.2f, BR_Z}, {x, y, BR_Z}, .3f, .3f);
        prop(PR_LAMP, {x + 8, CURB, BR_Z + 9.7f}, -PI / 2);
      }
    }
}

void Kit::cables(float x0, float x1, bool fine) {
  float a = std::max(x0, CAB_W), b = std::min(x1, CAB_E);
  if (a >= b) return;
  MB m = mb();
  Finish ca = S(0x8c9698, M_METAL, .5f), band = S(STEEL2, M_METAL, .5f), rope = S(0x9aa4a6, M_METAL, .5f);
  auto P = [&](float x, float s, float o, float up = 0) { return vec3{x, cableY(x) + up, BR_Z + s * (cableZ(x) + o)}; };
  std::vector<float> xs;
  for (float x = b; x > a + .1f; x -= fine ? 5.f : 12.5f) xs.push_back(x);
  xs.push_back(a);
  for (float t : {BR_TOWER_E, BR_TOWER_W})
    if (t < b - .1f && t > a + .1f) xs.push_back(t);
  std::sort(xs.rbegin(), xs.rend());
  xs.erase(std::unique(xs.begin(), xs.end(), [](float p, float q) { return fabsf(p - q) < .2f; }), xs.end());
  for (float s : {-1.f, 1.f}) {
    for (size_t i = 0; i + 1 < xs.size(); i++) {
      m.st = ca;
      if (!fine) {
        m.cyl(P(xs[i], s, 0), P(xs[i + 1], s, 0), .85f, .85f, 5, false);
        continue;
      }
      for (float o : {-CAB_GAP, CAB_GAP}) m.cyl(P(xs[i], s, o), P(xs[i + 1], s, o), CAB_R, CAB_R, 10, false);
      m.st = S(0x6c7678, M_METAL, .6f, 0, .5f);
      vec3 p = P(xs[i], s, 0, .36f), q = P(xs[i + 1], s, 0, .36f);
      strut(m, p, q, 1.1f, .05f);
      slope(p, q, CAB_GAP + .2f, .7f, .03f, SF_METAL, true, .05f);
      m.st = rope;
      for (float o : {-1.1f, 1.1f}) {
        strut(m, P(xs[i], s, o, 1.45f), P(xs[i + 1], s, o, 1.45f), .03f, .03f);
        m.box(P(xs[i], s, o, .85f), {.025f, .6f, .025f}, 12);
      }
    }
    for (float o : {-CAB_GAP, CAB_GAP})
      if (fine) {
        std::vector<vec3> p;
        for (float x : xs) p.push_back(P(x, s, o, CAB_R + .02f));
        rail(p, SF_METAL, "Main Cable");
      }
    for (float x = BR_X1; x > CAB_W; x -= 10) {
      if (x >= b || x < a || fabsf(x - BR_TOWER_E) < 6 || fabsf(x - BR_TOWER_W) < 6) continue;
      float yd = bridgeY(x) - 1.3f, yc = cableY(x);
      if (yc < yd + 2.2f || mouth(s, x)) continue;
      float zd = BR_Z + s * std::min(cableZ(x), 14.1f);
      m.st = rope;
      if (!fine) {
        strip(m, {x, yd, zd}, {x, yc, BR_Z + s * cableZ(x)}, {0, 0, s}, .22f);
        continue;
      }
      for (float o : {-.32f, .32f})
        for (float c : {-CAB_GAP, CAB_GAP})
          if (c * o > 0) strut(m, {x + o, yd, zd + s * c * .4f}, {x + o, yc, BR_Z + s * (cableZ(x) + c)}, .075f, .075f);
      m.st = band;
      for (float c : {-CAB_GAP, CAB_GAP}) {
        vec3 q = P(x, s, c), d = norm(P(x + .5f, s, c) - P(x - .5f, s, c));
        m.cyl(q - d * .45f, q + d * .45f, CAB_R + .07f, CAB_R + .07f, 10);
      }
    }
  }
}

// Masonry that takes the pull of the cables: a pierced block on the Manhattan shore, a bunker in the Palisades.
void Kit::anchorages(float x0, float x1, bool fine) {
  MB m = mb();
  Finish st = S(0xb0a690, M_STONE, .9f, 0, .7f), tr = S(0xc2b8a2, M_STONE, .85f, 0, 1);
  const float E0 = -477, E1 = -454.5f;
  if (E1 >= x0 && E1 < x1) {
    float top = bridgeY(-466) - 1.4f, z0 = BR_Z - 17.5f, z1 = BR_Z + 17.5f, a = -471.2f, b = -461.8f, sp = 4.4f, cr = 8.6f;
    m.st = st;
    m.bbox({E0, -4, z0}, {a, top, z1}, 4);
    m.bbox({b, -4, z0}, {E1, top, z1}, 4);
    m.st = tr;
    m.bbox({E0 - .35f, top - 1.6f, z0 - .35f}, {E1 + .35f, top, z1 + .35f});
    m.bbox({E0 - .3f, 0, z0 - .3f}, {a, 1.4f, z1 + .3f}, 2);
    m.bbox({b, 0, z0 - .3f}, {E1 + .3f, 1.4f, z1 + .3f}, 1);
    const int N = fine ? 12 : 5;
    auto A = [&](int i) {
      float t = PI * i / N;
      return vec2{(a + b) * .5f - (b - a) * .5f * cosf(t), sp + (cr - sp) * sinf(t)};
    };
    for (int i = 0; i < N; i++) {
      vec2 p = A(i), q = A(i + 1);
      m.st = st;
      for (float z : {z0, z1}) m.quad({p.x, p.y, z}, {q.x, q.y, z}, {q.x, top, z}, {p.x, top, z});
      m.quad({p.x, p.y, z1}, {q.x, q.y, z1}, {q.x, q.y, z0}, {p.x, p.y, z0});
      if (fine) {
        m.st = tr;
        for (float z : {z0 - .12f, z1 + .12f}) {
          vec2 c{(a + b) * .5f, sp};
          vec2 u = p + norm(p - c) * .8f, v = q + norm(q - c) * .8f;
          m.quad({p.x, p.y, z}, {q.x, q.y, z}, {v.x, v.y, z}, {u.x, u.y, z});
        }
      }
    }
    for (float s : {-1.f, 1.f}) {
      float zc = BR_Z + s * 14.8f;
      m.st = tr;
      m.bbox({E0 + 6, top, zc - 2.6f}, {E1, top + 3.4f, zc + 2.6f});
      m.bbox({CAB_E + .5f, top, zc - 2.0f}, {E1 - .6f, top + 5.4f, zc + 2.0f});
      if (fine) solidBox({CAB_E + .5f, top, zc - 2.0f}, {E1 - .6f, top + 5.4f, zc + 2.0f}, SF_CONCRETE);
    }
    if (!fine) return;
    for (float s : {-1.f, 1.f}) {
      float y = bridgeY(CAB_E);
      m.st = tr;
      m.bbox({CAB_E - 3, y - 1.2f, BR_Z + s * 14.3f - 1.6f}, {CAB_E + 3, y + .17f, BR_Z + s * 14.3f + 1.6f});
      solidBox({CAB_E - 3, y - 1.2f, BR_Z + s * 14.3f - 1.6f}, {CAB_E + 3, y + .17f, BR_Z + s * 14.3f + 1.6f}, SF_CONCRETE);
    }
    solidBox({E0, -9, z0}, {a, top, z1}, SF_CONCRETE);
    solidBox({b, -9, z0}, {E1, top, z1}, SF_CONCRETE);
    solidBox({a, cr - .6f, z0}, {b, top, z1}, SF_CONCRETE);
    m.st = S(0xffe0a8, M_GLOW, .5f, .3f);
    for (float z = z0 + 5; z < z1; z += 8) m.box({(a + b) * .5f, cr - .2f, z}, {.5f, .06f, .12f});
    for (float s : {-1.f, 1.f})
      if (s > 0) sign({E1 + .34f, 14, BR_Z + 7.5f}, {0, 0, -15}, {0, 2.6f, 0}, tLine[2]);
  }
  if (CAB_W - 8 >= x0 && CAB_W - 8 < x1)
    for (float s : {-1.f, 1.f}) {
      float y = bridgeY(CAB_W), zc = BR_Z + s * 15.2f;
      m.st = st;
      m.bbox({CAB_W - 20, 2, zc - 2.4f}, {CAB_W - .5f, y + 3.6f, zc + 3.2f});
      m.st = tr;
      m.bbox({CAB_W - 20.3f, y + 3.6f, zc - 2.7f}, {CAB_W - .2f, y + 4.1f, zc + 3.5f});
      m.bbox({CAB_W - 3, y - 1.2f, BR_Z + s * 14.3f - 1.6f}, {CAB_W + 3, y + .17f, BR_Z + s * 14.3f + 1.6f});
      if (fine) {
        solidBox({CAB_W - 20, 2, zc - 2.4f}, {CAB_W - .5f, y + 4.1f, zc + 3.2f}, SF_CONCRETE);
        solidBox({CAB_W - 3, y - 1.2f, BR_Z + s * 14.3f - 1.6f}, {CAB_W + 3, y + .17f, BR_Z + s * 14.3f + 1.6f}, SF_CONCRETE);
      }
    }
  if (BR_X2 >= x0 && BR_X2 < x1) {
    m.st = st;
    m.bbox({BR_X2 - 3, 10, BR_Z - BR_OUT - 1}, {BR_X2 + 3.5f, bridgeY(BR_X2 + 3) - 1.2f, BR_Z + BR_OUT + 1});
    if (fine) solidBox({BR_X2 - 3, 2, BR_Z - BR_OUT - 1}, {BR_X2 + 3.5f, NJ_Y - 1.2f, BR_Z + BR_OUT + 1}, SF_CONCRETE);
  }
  for (float x : {-1290.f + 26, -1330.f})
    if (x >= x0 && x < x1) {
      float y = bridgeY(x) - 6.9f, g = x > NJ_SHORE ? RIVERBED : terrainY(x, BR_Z) - 1;
      for (float s : {-1.f, 1.f}) {
        m.st = tr;
        m.bbox({x - 2, g, BR_Z + s * 11 - 2}, {x + 2, y, BR_Z + s * 11 + 2}, 12);
        if (fine) solidBox({x - 2, g, BR_Z + s * 11 - 2}, {x + 2, y, BR_Z + s * 11 + 2}, SF_CONCRETE);
      }
      m.st = tr;
      m.bbox({x - 2.3f, y - 2.2f, BR_Z - 13.4f}, {x + 2.3f, y, BR_Z + 13.4f});
    }
}

void Kit::bridgeFar(float x0, float x1) {
  Way w = deckWay(x0, x1);
  size_t n = w.p.size() - 1;
  MB m = mb();
  ribbon(w, 0, n, -BR_HW, BR_HW, 0, S(0x3a3a3c, M_ASPHALT, .9f));
  wall(w, 0, n, 0, .26f, 0, .84f, S(0xb9b2a4, M_STONE, .85f, 0, 1), S(0xc6c0b2, M_STONE));
  for (size_t i = 0; i < n; i++) {
    vec3 a = w.p[i], b = w.p[i + 1];
    m.st = S(STEEL2, M_METAL, .55f);
    m.quad(a + vec3{0, -1.1f, -BR_OUT}, b + vec3{0, -1.1f, -BR_OUT}, b + vec3{0, -1.1f, BR_OUT}, a + vec3{0, -1.1f, BR_OUT});
    for (float s : {-1.f, 1.f}) {
      if (mouth(s, (a.x + b.x) * .5f)) continue;
      ribbon(w, i, i + 1, std::min(-s * 10.f, -s * BR_OUT), std::max(-s * 10.f, -s * BR_OUT), .17f, S(0xb0a898, M_SIDEWALK, .9f));
      vec3 f{0, 0, s * BR_OUT};
      m.st = S(STEEL, M_METAL, .5f);
      m.quad(a + f + vec3{0, -1.5f, 0}, b + f + vec3{0, -1.5f, 0}, b + f + vec3{0, .5f, 0}, a + f + vec3{0, .5f, 0});
    }
  }
  for (float tx : {BR_TOWER_E, BR_TOWER_W})
    if (tx >= x0 && tx < x1) tower(tx, false);
  under(x0, x1, false);
  cables(x0, x1, false);
  anchorages(x0, x1, false);
}

// ---- the interchange beside the eastern tower -------------------------------
// Builds the parts of the three ramps whose middle lies between z0 and z1.
void Kit::ramps(float z0, float z1, bool fine) {
  const Way wy[3] = {Way(rampUp()), Way(rampOff()), Way(rampOn())};
  const float hw[3] = {RAMP_HW, SPUR_HW, SPUR_HW};
  const Finish conc = S(0xb4ac9c, M_STONE, .85f, 0, 1), cap = S(0xc4bdae, M_STONE, .8f, 0, 1), road = S(0x3a3a3c, M_ASPHALT, .9f);
  MB m = mb();
  for (int k = 0; k < 3; k++) {
    const Way &w = wy[k];
    size_t n = w.p.size() - 1;
    std::vector<vec3> edge[2];
    auto flush = [&](int e) {
      if (edge[e].size() > 1) rail(edge[e], SF_CONCRETE, "Ramp Parapet");
      edge[e].clear();
    };
    for (size_t i = 0; i < n; i++) {
      vec3 a = w.p[i], b = w.p[i + 1], c = (a + b) * .5f;
      auto E = [&](size_t j, float o, float up = 0) {
        vec3 q = w.off(j, o, up), q0 = w.p[j];
        if (k) q.y += (bridgeY(q.x) - bridgeY(q0.x)) * (1 - smooth(BR_HW + 4, BR_HW + 16, fabsf(q0.z - BR_Z))) * (q0.y > bridgeY(q0.x) - 6 ? 1.f : 0.f);
        return q;
      };
      if (k == 0 && c.x > avX(A12) - 13) continue;
      if (c.z < z0 || c.z >= z1) {
        if (fine) {
          flush(0);
          flush(1);
        }
        continue;
      }
      float H = hw[k] + (k ? 0.f : 1.5f * smooth(RAMP_FORK.z + 30, RAMP_FORK.z + 4, a.z)),
            H2 = hw[k] + (k ? 0.f : 1.5f * smooth(RAMP_FORK.z + 30, RAMP_FORK.z + 4, b.z)), dz = fabsf(c.z - BR_Z);
      bool rim = dz < BR_OUT && c.y > bridgeY(c.x) - 3;
      if (!rim) {
        m.st = road;
        m.quad(E(i, H, .008f), E(i + 1, H2, .008f), E(i + 1, -H2, .008f), E(i, -H, .008f));
      }
      if (fine && !(rim && dz + H * .7f < BR_HW)) {
        if (k && dz < 26)
          for (float o : {-1.f, 0.f, 1.f}) slope(E(i, o * H * .667f), E(i + 1, o * H * .667f), H / 3 + .1f, 1.1f, 0, SF_ASPHALT, false, .2f);
        else
          slope(a, b, H, c.y < 3 ? 4.f : 1.1f, 0, SF_ASPHALT, false, .3f);
      }
      m.st = S(0x8c8678, M_STONE, .9f, 0, 1);
      m.quad(E(i, -H * .7f, -1.5f), E(i + 1, -H2 * .7f, -1.5f), E(i + 1, H2 * .7f, -1.5f), E(i, H * .7f, -1.5f));
      for (float s : {-1.f, 1.f}) m.quad(E(i, s * H * .7f, -1.5f), E(i + 1, s * H2 * .7f, -1.5f), E(i + 1, s * H2, -.35f), E(i, s * H, -.35f));
      for (int e = 0; e < 2; e++) {  // parapets, left out where another road runs through them
        float o = (e ? 1 : -1) * (H + .05f), o2 = (e ? 1 : -1) * (H2 + .05f);
        vec3 q = c + (w.s[i] + w.s[i + 1]) * (o * .5f);
        bool skip = (fabsf(q.z - BR_Z) < BR_OUT + .1f && q.y > bridgeY(q.x) - 3) || q.x > SHORE_W + 14;
        for (int j = 0; j < 3 && !skip; j++)
          if (j != k) {
            float y, d = wy[j].dist(q, &y);
            skip = d < hw[j] + (c.z < RAMP_FORK.z - 8 && dz > 40 ? 1.f : .1f) && fabsf(y - q.y) < 2.5f;
          }
        if (skip) {
          if (fine) flush(e);
          continue;
        }
        vec3 A = E(i, o), B = E(i + 1, o2);
        m.st = conc;
        Way ww({A, B});
        wall(ww, 0, 1, 0, .28f, -.4f, .82f, conc, cap);
        if (fine) {
          slope(A, B, .14f, .5f, .82f, SF_CONCRETE, true, .06f);
          if (edge[e].empty()) edge[e].push_back(A + vec3{0, .83f, 0});
          edge[e].push_back(B + vec3{0, .83f, 0});
        }
      }
      if (c.y < 3.2f && k == 0) {
        m.st = conc;
        for (float s : {-1.f, 1.f}) {
          vec3 A = w.off(i, s * H), B = w.off(i + 1, s * H);
          m.quad({A.x, -6, A.z}, {B.x, -6, B.z}, B, A);
        }
      }
      if ((int)((w.d[i + 1] + 10) / 24) != (int)((w.d[i] + 10) / 24)) {
        if (c.y > 3.2f && dz > 15 && dz < 400) {
          float gy = c.x > SHORE_W ? 0 : RIVERBED;
          m.st = conc;
          m.cyl({c.x, gy, c.z}, {c.x, c.y - 2.6f, c.z}, 1.0f, .9f, fine ? 14 : 6, false);
          vec3 r = norm(flat(w.s[i])) * (H * .72f);
          vec3 t{0, c.y - 2.0f, 0};
          vec3 f = flat(c);
          strut(m, f + t - r, f + t + r, 1.7f, 1.1f, true);
          m.st = S(0x8c8678, M_STONE, .9f, 0, 1);
          m.cyl({c.x, gy, c.z}, {c.x, std::max(gy + 1, WATER_Y + 1.2f), c.z}, 1.9f, 1.8f, fine ? 14 : 6);
          if (fine) solid(SOL_CYL, {c.x, 0, c.z}, {1.05f, 0, 1.05f}, 0, gy, c.y - 1.2f, c.y - 1.2f, SF_CONCRETE);
        }
      }
    }
    if (!fine) continue;
    flush(0);
    flush(1);
  }
  if (!fine) return;
  for (int k = 0; k < 3; k++) {  // paint and lamps, cut to this tile
    const Way &w = wy[k];
    for (float s = k ? 12.f : 32.f; s + 6 < w.len_; s += 6) {
      vec3 dr, c = w.at(s + 3, &dr), rt = norm(vec3{-dr.z, 0, dr.x});
      if (c.z < z0 || c.z >= z1) continue;
      auto open = [&](float q) {
        for (int j = 0; j < 3; j++)
          if (j != k && wy[j].dist(c + rt * (q * (hw[k] - .35f))) < hw[j]) return false;
        return true;
      };
      if (k == 0)
        for (float q : {-.13f, .13f}) stripe(w, s, s + 6, q, .1f, 0xd8a81c, 0, 0, .022f);
      for (float q : {-1.f, 1.f})
        if ((fabsf(c.z - BR_Z) > 20 || c.y < 24) && open(q)) stripe(w, s, s + 6, q * (hw[k] - .35f), .1f, 0xe8e4d8, 0, 0, .022f);
    }
    for (float s = 40; s < w.len_ - 20; s += 32) {
      vec3 d, c = w.at(s, &d);
      if (c.z < z0 || c.z >= z1 || c.y < 2 || fabsf(c.z - BR_Z) < 24 || fabsf(c.z - RAMP_FORK.z) < 27) continue;
      vec3 r{-d.z, 0, d.x};
      r = norm(r);
      vec3 q = c + r * (hw[k] + .05f);
      prop(PR_LAMP, {q.x, c.y + .66f, q.z}, atan2f(-r.z, -r.x));
    }
  }
  if (RAMP_FORK.z - 20 >= z0 && RAMP_FORK.z - 20 < z1) {
    vec3 c{-497.45f, RAMP_FORK.y + .5f, RAMP_FORK.z - 20};
    m.st = S(0xf2b01a, M_PLAIN, .5f);
    for (int i = 0; i < 5; i++) m.cyl({c.x, c.y - .5f, c.z - i * .72f}, {c.x, c.y + .5f, c.z - i * .72f}, .34f, .34f, 12);
    solidBox({c.x - .4f, c.y - .5f, c.z - 3.3f}, {c.x + .4f, c.y + .5f, c.z + .4f}, SF_METAL, true);
    m.st = S(0x8f999c, M_METAL, .5f, 0, .4f);
    m.cyl({c.x, c.y, c.z - 3.6f}, {c.x, c.y + 4.4f, c.z - 3.6f}, .09f, .09f, 8, false);
    roadSignBoard({c.x - 2.1f, c.y + 2.6f, c.z - 3.5f}, {4.2f, 0, 0}, 1.8f, tGreen[8], .06f);
    solid(SOL_CYL, {c.x, 0, c.z - 3.6f}, {.1f, 0, .1f}, 0, c.y, c.y + 4.4f, c.y + 4.4f, SF_METAL, true);
  }
}
