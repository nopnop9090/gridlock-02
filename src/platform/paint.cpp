// The software painter behind paint.h. Shapes become edges, every row of pixels is cut by sixteen fine lines, and what lies inside between two crossings is
// added up exactly along the row. That gives a true nonzero fill, so strokes can be thrown together from overlapping pieces.
#include "platform/paint.h"

#include "platform/fonts.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#if defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wunused-function"
#endif
#include "../../third_party/stb_truetype.h"

namespace {

const float TURN = 6.28318530717959f;

struct P2 {
  float x, y;
};
struct Affine {  // x' = a x + c y + tx,  y' = b x + d y + ty
  double a = 1, b = 0, c = 0, d = 1, tx = 0, ty = 0;
  P2 at(double x, double y) const { return {(float)(a * x + c * y + tx), (float)(b * x + d * y + ty)}; }
  double grow() const { return std::sqrt(std::fabs(a * d - b * c)); }
  bool upright() const { return b == 0 && c == 0; }
  Affine inverse() const {
    const double k = a * d - b * c, i = k != 0 ? 1 / k : 0;
    Affine o;
    o.a = d * i;
    o.b = -b * i;
    o.c = -c * i;
    o.d = a * i;
    o.tx = -(o.a * tx + o.c * ty);
    o.ty = -(o.b * tx + o.d * ty);
    return o;
  }
};
struct Color {
  float r = 0, g = 0, b = 0, a = 1;
};
struct Line {  // one stroke of the pen, in the context's own pixels, y up
  std::vector<P2> p;
  bool closed = false;
};
struct State {
  Affine m;
  Color fill, stroke;
  float width = 1, miter = 10;
  CGLineCap cap = kCGLineCapButt;
  CGLineJoin join = kCGLineJoinMiter;
  CGBlendMode blend = kCGBlendModeNormal;
  float x0, y0, x1, y1;                           // the clip: a box in rows and columns, and what is left of it where the clip is no box
  std::shared_ptr<std::vector<uint8_t>> mask;
  float shX = 0, shY = 0, shBlur = 0;
  bool shadow = false;
};
struct Edge {
  float x, y0, y1, k;  // x at y0, k: columns a row; y0 < y1
  int w;
};
struct Cross {
  float x;
  int w;
};

const int FINE = 16;

}  // namespace

struct CGContext {
  uint8_t *px = nullptr;
  std::vector<uint8_t> own;
  int W = 0, H = 0, N = 4;
  State s;
  std::vector<State> kept;
  std::vector<Line> path;
  // scratch, kept between fills
  std::vector<Edge> edge;
  std::vector<int> live;
  std::vector<Cross> cut;
  std::vector<float> acc;

  // ---- pixels ----
  void dot(uint8_t *q, const Color &c, float a) const {
    if (s.blend == kCGBlendModeClear) {
      const float k = 1 - a;
      for (int i = 0; i < N; i++) q[i] = (uint8_t)(q[i] * k + .5f);
      return;
    }
    a *= c.a;
    const float k = 1 - a, u = 255 * a;
    if (N == 1) {
      q[0] = (uint8_t)(q[0] * k + c.r * u + .5f);
      return;
    }
    q[0] = (uint8_t)(q[0] * k + c.r * u + .5f);
    q[1] = (uint8_t)(q[1] * k + c.g * u + .5f);
    q[2] = (uint8_t)(q[2] * k + c.b * u + .5f);
    q[3] = (uint8_t)(q[3] * k + u + .5f);
  }
  void run(int y, int x0, int x1, const Color &c, float a) const {  // x0 <= x < x1, all covered alike
    if (x1 <= x0 || a <= 0) return;
    uint8_t *q = px + ((size_t)y * W + x0) * N;
    if (s.mask) {
      const uint8_t *m = s.mask->data() + (size_t)y * W;
      for (int x = x0; x < x1; x++, q += N)
        if (m[x]) dot(q, c, a * m[x] * (1 / 255.f));
      return;
    }
    const bool wipe = s.blend == kCGBlendModeClear;
    if (a >= .9999f && (wipe || c.a >= .9999f)) {
      uint8_t v[4] = {0, 0, 0, 0};
      if (!wipe) dot(v, c, 1);
      if (N == 1)
        memset(q, v[0], (size_t)(x1 - x0));
      else
        for (int x = x0; x < x1; x++, q += 4) memcpy(q, v, 4);
      return;
    }
    for (int x = x0; x < x1; x++, q += N) dot(q, c, a);
  }

  // ---- shapes ----
  // How much of each pixel in each row is covered; row(y, x0, x1, cover) hears of every row that has something.
  template <class F>
  void scan(F &&row) {
    if (edge.empty()) return;
    float top = 1e30f, bot = -1e30f;
    for (const Edge &e : edge) top = std::min(top, e.y0), bot = std::max(bot, e.y1);
    const int r0 = std::max(0, (int)std::floor(std::max(top, s.y0))), r1 = std::min(H, (int)std::ceil(std::min(bot, s.y1)));
    if (r0 >= r1) return;
    std::sort(edge.begin(), edge.end(), [](const Edge &a, const Edge &b) { return a.y0 < b.y0; });
    acc.assign((size_t)W + 2, 0.f);
    live.clear();
    size_t next = 0;
    const float LO = std::max(0.f, s.x0), HI = std::min((float)W, s.x1), w = 1.f / FINE;
    for (int y = r0; y < r1; y++) {
      while (next < edge.size() && edge[next].y0 < y + 1) live.push_back((int)next++);
      size_t n = 0;
      for (int i : live)
        if (edge[i].y1 > y) live[n++] = i;
      live.resize(n);
      if (live.empty()) continue;
      int lo = W, hi = -1;
      auto span = [&](float a, float b) {  // adds the difference; the running sum along the row is the cover
        a = std::max(a, LO);
        b = std::min(b, HI);
        if (b <= a) return;
        const int i = (int)a, j = (int)b;
        const float f = a - i, g = b - j;
        acc[i] += (1 - f) * w;
        acc[i + 1] += f * w;
        acc[j] -= (1 - g) * w;
        acc[j + 1] -= g * w;
        lo = std::min(lo, i);
        hi = std::max(hi, j + 1);
      };
      for (int k = 0; k < FINE; k++) {
        const float at = y + (k + .5f) * w;
        if (at < s.y0 || at >= s.y1) continue;
        cut.clear();
        for (int i : live) {
          const Edge &e = edge[i];
          if (at >= e.y0 && at < e.y1) cut.push_back({e.x + (at - e.y0) * e.k, e.w});
        }
        for (size_t i = 1; i < cut.size(); i++) {  // few, and nearly in order
          const Cross c = cut[i];
          size_t j = i;
          for (; j && cut[j - 1].x > c.x; j--) cut[j] = cut[j - 1];
          cut[j] = c;
        }
        int in = 0;
        float from = 0;
        for (const Cross &c : cut) {
          if (!in) from = c.x;
          in += c.w;
          if (!in) span(from, c.x);
        }
      }
      if (hi < 0) continue;
      row(y, lo, std::min(hi + 1, W), acc.data());
      std::fill(acc.begin() + lo, acc.begin() + std::min(hi + 2, W + 2), 0.f);
    }
  }
  void ink(const Color &c) {
    scan([&](int y, int x0, int x1, const float *d) {
      float v = 0;
      for (int x = x0; x < x1;) {
        v += d[x];
        int e = x + 1;
        while (e < x1 && d[e] == 0) e++;  // the same cover until the next change
        const float a = v > .9995f ? 1.f : v;
        if (a > .0005f) run(y, x, e, c, a);
        x = e;
      }
    });
    edge.clear();
  }
  void put(P2 a, P2 b) {  // one edge, turned over into rows
    a.y = H - a.y;
    b.y = H - b.y;
    if (!(std::fabs(a.x) + std::fabs(a.y) + std::fabs(b.x) + std::fabs(b.y) < 1e7f) || a.y == b.y) return;
    int w = 1;
    if (a.y > b.y) std::swap(a, b), w = -1;
    if (b.y <= s.y0 || a.y >= s.y1) return;
    edge.push_back({a.x, a.y, b.y, (b.x - a.x) / (b.y - a.y), w});
  }
  void poly(const P2 *p, int n) {
    for (int i = 0; i < n; i++) put(p[i], p[(i + 1) % n]);
  }
  void piece(P2 *p, int n) {  // a convex part of a stroke; all have to turn the same way
    float a = 0;
    for (int i = 0; i < n; i++) {
      const P2 &q = p[i], &r = p[(i + 1) % n];
      a += q.x * r.y - r.x * q.y;
    }
    if (a < 0) std::reverse(p, p + n);
    poly(p, n);
  }
  void outline(const std::vector<Line> &v) {
    for (const Line &l : v)
      if (l.p.size() > 2) poly(l.p.data(), (int)l.p.size());
  }
  void disc(const Affine &m, P2 c, float r) {
    P2 q[64];
    const int n = std::max(8, std::min(64, (int)(3.5f * std::sqrt(r * m.grow())) + 6));
    for (int i = 0; i < n; i++) q[i] = m.at(c.x + r * std::cos(TURN * i / n), c.y + r * std::sin(TURN * i / n));
    piece(q, n);
  }
  // The band along the lines, in pieces: a box for each stretch, something in every corner, something at the ends. The pen is as round as the coordinates are
  // when it moves, so all this happens before the turn into pixels.
  void band(const std::vector<Line> &v) {
    const Affine m = s.m, back = m.inverse();
    const float h = s.width * .5f;
    std::vector<P2> p;
    for (const Line &l : v) {
      p.clear();
      for (P2 q : l.p) {
        q = back.at(q.x, q.y);
        if (p.empty() || std::hypot(q.x - p.back().x, q.y - p.back().y) > 1e-5f) p.push_back(q);
      }
      bool ring = l.closed;
      if (ring && p.size() > 1 && std::hypot(p[0].x - p.back().x, p[0].y - p.back().y) <= 1e-5f) p.pop_back();
      const int n = (int)p.size();
      if (n < 2) {
        if (n && s.cap == kCGLineCapRound) disc(m, p[0], h);
        continue;
      }
      if (n < 3) ring = false;
      const int segs = ring ? n : n - 1;
      auto dir = [&](int i) {
        const P2 a = p[i % n], b = p[(i + 1) % n];
        const float k = 1 / std::hypot(b.x - a.x, b.y - a.y);
        return P2{(b.x - a.x) * k, (b.y - a.y) * k};
      };
      for (int i = 0; i < segs; i++) {
        P2 a = p[i], b = p[(i + 1) % n], d = dir(i);
        if (!ring && s.cap == kCGLineCapSquare) {
          if (i == 0) a = {a.x - d.x * h, a.y - d.y * h};
          if (i == segs - 1) b = {b.x + d.x * h, b.y + d.y * h};
        }
        const float x = -d.y * h, y = d.x * h;
        P2 q[4] = {m.at(a.x + x, a.y + y), m.at(b.x + x, b.y + y), m.at(b.x - x, b.y - y), m.at(a.x - x, a.y - y)};
        piece(q, 4);
        if (!ring && i == segs - 1) break;
        const P2 e = dir((i + 1) % n), c = p[(i + 1) % n];
        const float cr = d.x * e.y - d.y * e.x, co = d.x * e.x + d.y * e.y;
        if (std::fabs(cr) < 1e-5f && co > 0) continue;
        if (s.join == kCGLineJoinRound && co < .97f) {
          disc(m, c, h);
          continue;
        }
        const float o = cr > 0 ? -h : h;  // the outer side
        const P2 u{c.x - d.y * o, c.y + d.x * o}, w{c.x - e.y * o, c.y + e.x * o};
        const float half = std::sqrt(std::max(0.f, (1 + co) * .5f));  // cosine of half the turn, one over which is how far a point sticks out
        if (s.join == kCGLineJoinMiter && half * s.miter >= 1) {
          const float k = o / (half * half) * .5f;
          const P2 tip{c.x - (d.y + e.y) * k, c.y + (d.x + e.x) * k};
          P2 t[4] = {m.at(c.x, c.y), m.at(u.x, u.y), m.at(tip.x, tip.y), m.at(w.x, w.y)};
          piece(t, 4);
        } else {
          P2 t[3] = {m.at(c.x, c.y), m.at(u.x, u.y), m.at(w.x, w.y)};
          piece(t, 3);
        }
      }
      if (!ring && s.cap == kCGLineCapRound) {
        disc(m, p[0], h);
        disc(m, p[n - 1], h);
      }
    }
  }
  // A blurred black copy, a little aside, below what comes next.
  void cast() {
    std::vector<float> a((size_t)W * H, 0.f), b(a.size());
    const std::vector<Edge> e = edge;
    scan([&](int y, int x0, int x1, const float *d) {
      float v = 0;
      const int to = y - (int)std::lround(s.shY);
      for (int x = x0; x < x1; x++) {
        v += d[x];
        const int at = x + (int)std::lround(s.shX);
        if (to >= 0 && to < H && at >= 0 && at < W) a[(size_t)to * W + at] = v;
      }
    });
    edge = e;
    const int r = std::max(1, (int)(s.shBlur * .5f));
    auto box = [&](const std::vector<float> &i, std::vector<float> &o, int n, int step, int m, int hop) {
      for (int k = 0; k < m; k++) {
        const size_t z = (size_t)k * hop;
        float v = 0;
        for (int x = 0; x < std::min(r, n); x++) v += i[z + (size_t)x * step];
        for (int x = 0; x < n; x++) {
          if (x + r < n) v += i[z + (size_t)(x + r) * step];
          if (x - r > 0) v -= i[z + (size_t)(x - r - 1) * step];
          o[z + (size_t)x * step] = v / (2 * r + 1);
        }
      }
    };
    for (int k = 0; k < 2; k++) {
      box(a, b, W, 1, H, W);
      box(b, a, H, W, W, 1);
    }
    const Color black{0, 0, 0, 1 / 3.f};
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++)
        if (a[(size_t)y * W + x] > .002f) run(y, x, x + 1, black, std::min(1.f, a[(size_t)y * W + x]));
  }
  void fill(const std::vector<Line> &v) {
    outline(v);
    if (s.shadow) cast();
    ink(s.fill);
  }
  void stroke(const std::vector<Line> &v) {
    band(v);
    ink(s.stroke);
  }
  // Most of what is painted are boxes that stand straight: no edges needed.
  void box(CGRect r, const Color &c) {
    if (!s.m.upright()) {
      Line l;
      corners(r, l);
      outline({l});
      ink(c);
      return;
    }
    P2 a = s.m.at(r.origin.x, r.origin.y), b = s.m.at(r.origin.x + r.size.width, r.origin.y + r.size.height);
    if (!(std::fabs(a.x) + std::fabs(a.y) + std::fabs(b.x) + std::fabs(b.y) < 1e9f)) return;
    float x0 = std::max(std::min(a.x, b.x), s.x0), x1 = std::min(std::max(a.x, b.x), s.x1), y0 = std::max(H - std::max(a.y, b.y), s.y0),
          y1 = std::min(H - std::min(a.y, b.y), s.y1);
    if (x0 >= x1 || y0 >= y1) return;
    const int i0 = (int)x0, i1 = std::min(W - 1, (int)std::ceil(x1) - 1);
    for (int y = (int)y0; y < H && y < y1; y++) {
      const float v = std::min(y1, y + 1.f) - std::max(y0, (float)y);
      if (i0 == i1) {
        run(y, i0, i0 + 1, c, v * (x1 - x0));
        continue;
      }
      const float l = i0 + 1 - x0, q = x1 - i1;
      const int m0 = l < 1 ? i0 + 1 : i0, m1 = q < 1 ? i1 : i1 + 1;
      if (m0 > i0) run(y, i0, i0 + 1, c, v * l);
      run(y, m0, m1, c, v);
      if (m1 <= i1) run(y, i1, i1 + 1, c, v * q);
    }
  }

  // ---- lines ----
  void corners(CGRect r, Line &l) const {
    const double x = r.origin.x, y = r.origin.y, w = r.size.width, h = r.size.height;
    l.p = {s.m.at(x, y), s.m.at(x + w, y), s.m.at(x + w, y + h), s.m.at(x, y + h)};
    l.closed = true;
  }
  void arc(Line &l, double cx, double cy, double rx, double ry, double a0, double a1) const {
    const double r = std::max(std::fabs(rx), std::fabs(ry)) * s.m.grow();
    const int n = std::max(2, (int)std::ceil((4 * std::sqrt(r) + 8) * std::fabs(a1 - a0) / TURN));
    for (int i = 0; i <= n; i++) {
      const double a = a0 + (a1 - a0) * i / n;
      l.p.push_back(s.m.at(cx + rx * std::cos(a), cy + ry * std::sin(a)));
    }
  }
  void round(CGRect r, Line &l) const {
    arc(l, r.origin.x + r.size.width * .5, r.origin.y + r.size.height * .5, r.size.width * .5, r.size.height * .5, 0, TURN);
    l.p.pop_back();
    l.closed = true;
  }
  static void bend(Line &l, P2 b, P2 c, P2 d) {  // cubic, from where the pen is
    const P2 a = l.p.back();
    const float len = std::hypot(b.x - a.x, b.y - a.y) + std::hypot(c.x - b.x, c.y - b.y) + std::hypot(d.x - c.x, d.y - c.y);
    const int n = std::max(2, std::min(64, (int)(1.6f * std::sqrt(len)) + 1));
    for (int i = 1; i <= n; i++) {
      const float t = (float)i / n, u = 1 - t, k0 = u * u * u, k1 = 3 * u * u * t, k2 = 3 * u * t * t, k3 = t * t * t;
      l.p.push_back({a.x * k0 + b.x * k1 + c.x * k2 + d.x * k3, a.y * k0 + b.y * k1 + c.y * k2 + d.y * k3});
    }
  }
  static void bend(Line &l, P2 b, P2 d) {
    const P2 a = l.p.back();
    bend(l, {a.x + (b.x - a.x) * 2 / 3, a.y + (b.y - a.y) * 2 / 3}, {d.x + (b.x - d.x) * 2 / 3, d.y + (b.y - d.y) * 2 / 3}, d);
  }
};

static CGContextRef create(void *data, int w, int h, int n) {
  CGContextRef g = new CGContext;
  g->W = w;
  g->H = h;
  g->N = n;
  if (!data) g->own.assign((size_t)w * h * n, 0);
  g->px = data ? (uint8_t *)data : g->own.data();
  g->s.x0 = g->s.y0 = 0;
  g->s.x1 = (float)w;
  g->s.y1 = (float)h;
  return g;
}
CGContextRef CGBitmapContextCreateRGBA(void *data, int w, int h) { return create(data, w, h, 4); }
CGContextRef CGBitmapContextCreateGray(void *data, int w, int h) { return create(data, w, h, 1); }
uint8_t *CGBitmapContextGetData(CGContextRef g) { return g->px; }
void CGContextRelease(CGContextRef g) { delete g; }

void CGContextSaveGState(CGContextRef g) { g->kept.push_back(g->s); }
void CGContextRestoreGState(CGContextRef g) {
  if (g->kept.empty()) return;
  g->s = g->kept.back();
  g->kept.pop_back();
}
void CGContextTranslateCTM(CGContextRef g, CGFloat x, CGFloat y) {
  Affine &m = g->s.m;
  m.tx += m.a * x + m.c * y;
  m.ty += m.b * x + m.d * y;
}
void CGContextScaleCTM(CGContextRef g, CGFloat x, CGFloat y) {
  Affine &m = g->s.m;
  m.a *= x;
  m.b *= x;
  m.c *= y;
  m.d *= y;
}
void CGContextRotateCTM(CGContextRef g, CGFloat a) {
  if (a == 0) return;
  Affine &m = g->s.m;
  const double c = std::cos(a), s = std::sin(a), p = m.a, q = m.b;
  m.a = p * c + m.c * s;
  m.b = q * c + m.d * s;
  m.c = m.c * c - p * s;
  m.d = m.d * c - q * s;
}

static Color tint(CGContextRef g, CGFloat r, CGFloat gr, CGFloat b, CGFloat a) {
  auto k = [](CGFloat v) { return (float)(v > 0 ? std::min(v, 1.0) : 0.0); };
  Color c{k(r), k(gr), k(b), k(a)};
  if (g->N == 1) c.r = c.r * .299f + c.g * .587f + c.b * .114f;
  return c;
}
void CGContextSetRGBFillColor(CGContextRef g, CGFloat r, CGFloat gr, CGFloat b, CGFloat a) { g->s.fill = tint(g, r, gr, b, a); }
void CGContextSetRGBStrokeColor(CGContextRef g, CGFloat r, CGFloat gr, CGFloat b, CGFloat a) { g->s.stroke = tint(g, r, gr, b, a); }
void CGContextSetGrayFillColor(CGContextRef g, CGFloat v, CGFloat a) { g->s.fill = tint(g, v, v, v, a); }
void CGContextSetGrayStrokeColor(CGContextRef g, CGFloat v, CGFloat a) { g->s.stroke = tint(g, v, v, v, a); }
void CGContextSetLineWidth(CGContextRef g, CGFloat w) { g->s.width = (float)w; }
void CGContextSetLineCap(CGContextRef g, CGLineCap c) { g->s.cap = c; }
void CGContextSetLineJoin(CGContextRef g, CGLineJoin j) { g->s.join = j; }
void CGContextSetMiterLimit(CGContextRef g, CGFloat m) { g->s.miter = (float)m; }
void CGContextSetBlendMode(CGContextRef g, CGBlendMode m) { g->s.blend = m; }
void CGContextSetShadow(CGContextRef g, CGSize off, CGFloat blur) {
  g->s.shadow = true;
  g->s.shX = (float)off.width;
  g->s.shY = (float)off.height;
  g->s.shBlur = (float)blur;
}

void CGContextMoveToPoint(CGContextRef g, CGFloat x, CGFloat y) {
  g->path.emplace_back();
  g->path.back().p.push_back(g->s.m.at(x, y));
}
static Line &pen(CGContextRef g) {  // where the next stretch goes; after a closed figure a new one starts at its first point
  if (g->path.empty()) CGContextMoveToPoint(g, 0, 0);
  if (g->path.back().closed) {
    const P2 a = g->path.back().p[0];
    g->path.emplace_back();
    g->path.back().p.push_back(a);
  }
  return g->path.back();
}
void CGContextAddLineToPoint(CGContextRef g, CGFloat x, CGFloat y) { pen(g).p.push_back(g->s.m.at(x, y)); }
void CGContextAddQuadCurveToPoint(CGContextRef g, CGFloat cx, CGFloat cy, CGFloat x, CGFloat y) { g->bend(pen(g), g->s.m.at(cx, cy), g->s.m.at(x, y)); }
void CGContextAddCurveToPoint(CGContextRef g, CGFloat ax, CGFloat ay, CGFloat bx, CGFloat by, CGFloat x, CGFloat y) {
  g->bend(pen(g), g->s.m.at(ax, ay), g->s.m.at(bx, by), g->s.m.at(x, y));
}
void CGContextAddRect(CGContextRef g, CGRect r) {
  g->path.emplace_back();
  g->corners(r, g->path.back());
}
void CGContextAddEllipseInRect(CGContextRef g, CGRect r) {
  g->path.emplace_back();
  g->round(r, g->path.back());
}
void CGContextAddRoundedRect(CGContextRef g, CGRect r, CGFloat rx, CGFloat ry) {
  g->path.emplace_back();
  Line &l = g->path.back();
  const double x0 = r.origin.x + rx, y0 = r.origin.y + ry, x1 = r.origin.x + r.size.width - rx, y1 = r.origin.y + r.size.height - ry, q = TURN / 4;
  g->arc(l, x1, y0, rx, ry, -q, 0);
  g->arc(l, x1, y1, rx, ry, 0, q);
  g->arc(l, x0, y1, rx, ry, q, 2 * q);
  g->arc(l, x0, y0, rx, ry, 2 * q, 3 * q);
  l.closed = true;
}
void CGContextClosePath(CGContextRef g) {
  if (!g->path.empty()) g->path.back().closed = true;
}
void CGContextFillPath(CGContextRef g) {
  g->fill(g->path);
  g->path.clear();
}
void CGContextStrokePath(CGContextRef g) {
  g->stroke(g->path);
  g->path.clear();
}
void CGContextClip(CGContextRef g) {
  auto m = std::make_shared<std::vector<uint8_t>>((size_t)g->W * g->H, (uint8_t)0);
  const auto old = g->s.mask;
  g->outline(g->path);
  g->path.clear();
  g->scan([&](int y, int x0, int x1, const float *d) {
    float v = 0;
    for (int x = x0; x < x1; x++) {
      v += d[x];
      const size_t i = (size_t)y * g->W + x;
      (*m)[i] = (uint8_t)(std::min(1.f, std::max(0.f, v)) * (old ? (*old)[i] : 255) + .5f);
    }
  });
  g->edge.clear();
  g->s.mask = m;
}
void CGContextClipToRect(CGContextRef g, CGRect r) {
  State &s = g->s;
  if (!s.m.upright()) {
    std::vector<Line> keep;
    keep.swap(g->path);
    CGContextAddRect(g, r);
    CGContextClip(g);
    g->path.swap(keep);
    return;
  }
  const P2 a = s.m.at(r.origin.x, r.origin.y), b = s.m.at(r.origin.x + r.size.width, r.origin.y + r.size.height);
  s.x0 = std::max(s.x0, std::min(a.x, b.x));
  s.x1 = std::min(s.x1, std::max(a.x, b.x));
  s.y0 = std::max(s.y0, g->H - std::max(a.y, b.y));
  s.y1 = std::min(s.y1, g->H - std::min(a.y, b.y));
}

void CGContextFillRect(CGContextRef g, CGRect r) { g->box(r, g->s.fill); }
void CGContextClearRect(CGContextRef g, CGRect r) {
  const CGBlendMode m = g->s.blend;
  g->s.blend = kCGBlendModeClear;
  g->box(r, g->s.fill);
  g->s.blend = m;
}
void CGContextStrokeRect(CGContextRef g, CGRect r) {
  Line l;
  g->corners(r, l);
  g->stroke({l});
}
void CGContextFillEllipseInRect(CGContextRef g, CGRect r) {
  Line l;
  g->round(r, l);
  g->fill({l});
}
void CGContextStrokeEllipseInRect(CGContextRef g, CGRect r) {
  Line l;
  g->round(r, l);
  g->stroke({l});
}

// ---- lettering ---------------------------------------------------------------
namespace {
struct Face {  // cap: how tall the capitals of the original are, as a share of the size
  const char *asked, *file;
  float cap;
};
const Face FACE[] = {{"HelveticaNeue-CondensedBlack", "RobotoCondensed-Black", .714f},
                     {"HelveticaNeue-CondensedBold", "RobotoCondensed-Bold", .714f},
                     {"Helvetica-Bold", "Arimo-Bold", .720f},
                     {"MarkerFelt-Wide", "PermanentMarker-Regular", .720f},
                     {"Impact", "Anton-Regular", .790f},
                     {"Futura-CondensedExtraBold", "PassionOne-Bold", .760f},
                     {"Copperplate-Bold", "Cinzel-Bold", .620f},
                     {"BrushScriptMT", "KaushanScript-Regular", .640f},
                     {"Rockwell-Bold", "Rokkitt-Bold", .680f},
                     {"Chalkduster", "CabinSketch-Bold", .750f},
                     {"Menlo-Bold", "DejaVuSansMono-Bold", .729f},
                     {"DINCondensed-Bold", "BarlowCondensed-Bold", .712f}};
const int FACES = sizeof FACE / sizeof *FACE;

struct Loaded {
  stbtt_fontinfo f;
  float cap = 0;  // tallness of the capitals in the file's own units
};
struct Shelf {  // all typefaces are looked at once, when the first is asked for; after that nothing changes, so any thread may read
  Loaded l[FACES];
  Shelf() {
    for (int i = 0; i < FACES; i++) {
      const FontFile *q = nullptr;
      for (int k = 0; k < FONT_FILES; k++)
        if (!strcmp(FONT_FILE[k].name, FACE[i].file)) q = FONT_FILE + k;
      if (!q || !stbtt_InitFont(&l[i].f, q->data, stbtt_GetFontOffsetForIndex(q->data, 0))) {
        fprintf(stderr, "typeface %s is missing or damaged\n", FACE[i].file);
        exit(1);
      }
      int x0, y0, x1, y1 = 0;
      stbtt_GetCodepointBox(&l[i].f, 'H', &x0, &y0, &x1, &y1);
      l[i].cap = (float)std::max(1, y1);
    }
  }
};
const Shelf &shelf() {
  static const Shelf s;
  return s;
}
uint32_t letter(const char *&s) {  // the next one of a UTF-8 text, 0 at the end
  const uint8_t a = (uint8_t)*s;
  if (!a) return 0;
  s++;
  if (a < 0x80) return a;
  int n = a >= 0xf0 ? 3 : a >= 0xe0 ? 2 : a >= 0xc0 ? 1 : 0;
  uint32_t c = n == 3 ? a & 7 : n == 2 ? a & 15 : a & 31;
  if (!n) return '?';
  for (; n && ((uint8_t)*s & 0xc0) == 0x80; n--) c = c << 6 | ((uint8_t)*s++ & 63);
  return n ? '?' : c;
}
}  // namespace

struct CTFont {
  const stbtt_fontinfo *f;
  float k, cap;  // k: units of the file to points
  void shape(int q, double x, double y, const Affine &m, std::vector<Line> &out) const {
    stbtt_vertex *v = nullptr;
    const int n = stbtt_GetGlyphShape(f, q, &v);
    auto at = [&](int a, int b) { return m.at(x + a * k, y + b * k); };
    for (int i = 0; i < n; i++) {
      const stbtt_vertex &e = v[i];
      if (e.type == STBTT_vmove) {
        out.emplace_back();
        out.back().closed = true;
        out.back().p.push_back(at(e.x, e.y));
      } else if (out.empty())
        continue;
      else if (e.type == STBTT_vline)
        out.back().p.push_back(at(e.x, e.y));
      else if (e.type == STBTT_vcurve)
        CGContext::bend(out.back(), at(e.cx, e.cy), at(e.x, e.y));
      else
        CGContext::bend(out.back(), at(e.cx, e.cy), at(e.cx1, e.cy1), at(e.x, e.y));
    }
    stbtt_FreeShape(f, v);
  }
};
CTFontRef CTFontCreateWithName(const char *name, CGFloat size) {
  int i = 0;
  while (i < FACES && strcmp(FACE[i].asked, name)) i++;
  if (i == FACES) i = 2;
  const Loaded &l = shelf().l[i];
  return new CTFont{&l.f, (float)size * FACE[i].cap / l.cap, (float)size * FACE[i].cap};
}
void CTFontRelease(CTFontRef f) { delete f; }
CGFloat CTFontGetCapHeight(CTFontRef f) { return f->cap; }
CGGlyph CTFontGetGlyph(CTFontRef f, uint32_t code) { return (CGGlyph)stbtt_FindGlyphIndex(f->f, (int)code); }
CGRect CTFontGetGlyphBounds(CTFontRef f, CGGlyph q) {
  int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
  if (!stbtt_GetGlyphBox(f->f, q, &x0, &y0, &x1, &y1)) return {{0, 0}, {0, 0}};
  return CGRectMake(x0 * f->k, y0 * f->k, (x1 - x0) * f->k, (y1 - y0) * f->k);
}
CGFloat CTFontGetGlyphAdvance(CTFontRef f, CGGlyph q) {
  int a = 0, l = 0;
  stbtt_GetGlyphHMetrics(f->f, q, &a, &l);
  return a * f->k;
}
void CTFontDrawGlyph(CTFontRef f, CGGlyph q, CGPoint at, CGContextRef g) {
  std::vector<Line> v;
  f->shape(q, at.x, at.y, g->s.m, v);
  g->fill(v);
}
template <class F>
static double walk(CTFontRef f, const char *s, F &&each) {
  double x = 0;
  int last = -1;
  while (const uint32_t c = letter(s)) {
    const int q = stbtt_FindGlyphIndex(f->f, (int)c);
    if (last >= 0) x += stbtt_GetGlyphKernAdvance(f->f, last, q) * (double)f->k;
    each(q, x);
    x += CTFontGetGlyphAdvance(f, (CGGlyph)q);
    last = q;
  }
  return x;
}
CGFloat CTTextWidth(CTFontRef f, const char *s) {
  return walk(f, s, [](int, double) {});
}
void CTTextDraw(CTFontRef f, const char *s, CGFloat x, CGFloat y, CGTextDrawingMode m, CGContextRef g) {
  std::vector<Line> v;  // letter by letter, so that touching ones never cancel each other out
  walk(f, s, [&](int q, double o) {
    v.clear();
    f->shape(q, x + o, y, g->s.m, v);
    if (m != kCGTextStroke) g->fill(v);
    if (m != kCGTextFill) g->stroke(v);
  });
}
