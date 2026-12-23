// GRIDLOCK '02 - lettering and icons: drawing
#include "ui/ink_draw.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "platform/gl.h"
#include "core/math.h"
#include "render/program.h"
#include "render/renderer.h"
#include "ui/ink.h"

// ---- the frame --------------------------------------------------------------
void Ink::begin(GLuint f, int w, int h) {
  fb = f;
  pw = w;
  ph = h;
  H = 720;
  W = H * w / std::max(1, h);
  px = H / std::max(1, h);
  vb.clear();
  tf = Tf();
  dim = 1;
}

void Ink::flush() {  // sends what has been drawn so far; the map draws itself in between
  if (vb.empty()) return;
  glBindFramebuffer(GL_FRAMEBUFFER, fb);
  glViewport(0, 0, pw, ph);
  glDisable(GL_DEPTH_TEST);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  prog.use();
  prog.v2("uScr", W, H);
  prog.f("uPx", px);
  Renderer::tex(TU_A, GL_TEXTURE_2D, tex);
  glBindVertexArray(vao);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBufferData(GL_ARRAY_BUFFER, vb.size() * sizeof(V), vb.data(), GL_STREAM_DRAW);
  glDrawArrays(GL_TRIANGLES, 0, (GLsizei)vb.size());
  glDisable(GL_BLEND);
  vb.clear();
}

Ink::V Ink::vert(vec2 p, vec2 u, const float *k, float m0, float m1, vec4 c, vec4 d) const {
  V v;
  v.x = p.x * tf.c - p.y * tf.s + tf.x;
  v.y = p.x * tf.s + p.y * tf.c + tf.y;
  v.u = u.x;
  v.v = u.y;
  memcpy(v.k, k, 16);
  v.m[0] = m0;
  v.m[1] = m1;
  v.c[0] = b8(c.x);
  v.c[1] = b8(c.y);
  v.c[2] = b8(c.z);
  v.c[3] = b8(c.w * dim);
  v.d[0] = b8(d.x);
  v.d[1] = b8(d.y);
  v.d[2] = b8(d.z);
  v.d[3] = b8(d.w);
  return v;
}

void Ink::quad(const vec2 *p, const vec2 *u, const float *k, float m0, float m1, vec4 ca, vec4 cb, vec4 d) {
  V v[4];
  for (int i = 0; i < 4; i++) v[i] = vert(p[i], u[i], k, m0, m1, i < 2 ? ca : cb, d);
  for (int i : {0, 1, 2, 0, 2, 3}) vb.push_back(v[i]);
}  // corners: top left, top right, bottom right, bottom left

// ---- lettering. y is the middle of the capitals; align -1 left, 0 centred, 1 right ----
float Ink::width(Face f, float sz, const std::string &s, float track) const {
  float x = 0;
  for (char ch : s) {
    int c = (uint8_t)ch;
    if (c < 32 || c > 126) c = '?';
    x += (gl[f][c - 32].adv + track) * sz;
  }
  return x - (s.empty() ? 0 : track * sz);
}

float Ink::text(Face f, float sz, float x, float y, vec4 c, const std::string &s, int align, const Fx &fx) {
  const float w = width(f, sz, s, fx.track);
  if (c.w * dim < .004f) return w;
  if (align >= 0) x -= align ? w : w * .5f;
  const float base = y + cap[f] * sz * .5f, k0 = 2 * rim[f] / em[f] * sz * tf.k;
  const vec4 low = fx.low.w < 0 ? c : vec4{fx.low.x, fx.low.y, fx.low.z, c.w};
  for (int pass = fx.drop > 0 ? 0 : 1; pass < 2; pass++) {
    float X = x + (pass ? 0 : fx.drop * .55f), B = base + (pass ? 0 : fx.drop);
    for (char ch : s) {
      int q = (uint8_t)ch;
      if (q < 32 || q > 126) q = '?';
      const Glyph &g = gl[f][q - 32];
      if (g.w > 0) {
        float xa = X + g.ox * sz, xb = xa + g.w * sz, yb = B - g.oy * sz, ya = yb - g.h * sz, va = g.v0, vb_ = g.v1;
        if (ya < y0) {
          va = lerp(va, vb_, (y0 - ya) / (yb - ya));
          ya = y0;
        }
        if (yb > y1) {
          vb_ = lerp(va, vb_, (y1 - ya) / (yb - ya));
          yb = y1;
        }
        float sa = fx.slant * (B - ya), sb = fx.slant * (B - yb);
        if (yb > ya) {
          const float k[4] = {1, k0, std::min(fx.ol * tf.k, k0 * .46f), fx.soft * tf.k};
          vec2 p[4] = {{xa + sa, ya}, {xb + sa, ya}, {xb + sb, yb}, {xa + sb, yb}}, u[4] = {{g.u0, va}, {g.u1, va}, {g.u1, vb_}, {g.u0, vb_}};
          if (pass)
            quad(p, u, k, fx.wear * tf.k, x * .01f, c, low, fx.oc);
          else {
            vec4 o = fx.oc;
            o.w *= c.w;
            quad(p, u, k, 0, 0, o, o, fx.oc);
          }
        }
      }
      X += (g.adv + fx.track) * sz;
    }
  }
  return w;
}

// Shrinks the lettering until it fits.
float Ink::fit(Face f, float sz, float x, float y, vec4 c, const std::string &s, float room, int align, const Fx &fx) {
  float w = width(f, sz, s, fx.track);
  if (w > room) sz *= room / w;
  text(f, sz, x, y, c, s, align, fx);
  return sz;
}

std::vector<std::string> Ink::even(Face f, float sz, const std::string &s, float room) const {
  auto o = wrap(f, sz, s, room);
  if (o.size() > 1)
    for (float r = room * .95f; r > room * .5f; r -= room * .05f) {
      auto q = wrap(f, sz, s, r);
      if (q.size() > o.size()) break;
      o = q;
    }
  return o;
}  // lines of about the same length

std::vector<std::string> Ink::wrap(Face f, float sz, const std::string &s, float room) const {
  std::vector<std::string> o;
  std::string line, word;
  auto put = [&] {
    if (word.empty()) return;
    if (!line.empty() && width(f, sz, line + " " + word) > room) {
      o.push_back(line);
      line = word;
    } else
      line += (line.empty() ? "" : " ") + word;
    word.clear();
  };
  for (char c : s) {
    if (c == ' ')
      put();
    else
      word += c;
  }
  put();
  if (!line.empty()) o.push_back(line);
  return o;
}

void Ink::icon(int i, float x, float y, float sz, vec4 c, const Fx &fx, float rot) {
  const Glyph &g = ic[i];
  const float k0 = 2 * IRIM / 96.f * sz * tf.k, cs = cosf(rot), sn = sinf(rot), h = g.w * sz * .5f;
  for (int pass = fx.drop > 0 ? 0 : 1; pass < 2; pass++) {
    vec2 p[4];
    for (int q = 0; q < 4; q++) {
      float a = q == 1 || q == 2 ? h : -h, b = q > 1 ? h : -h;
      p[q] = {x + a * cs - b * sn + (pass ? 0 : fx.drop * .55f), y + a * sn + b * cs + (pass ? 0 : fx.drop)};
    }
    const vec2 u[4] = {{g.u0, g.v0}, {g.u1, g.v0}, {g.u1, g.v1}, {g.u0, g.v1}};
    const float k[4] = {1, k0, std::min(fx.ol * tf.k, k0 * .46f), fx.soft * tf.k};
    vec4 o = fx.oc;
    o.w *= c.w;
    if (pass)
      quad(p, u, k, fx.wear * tf.k, x * .01f, c, fx.low.w < 0 ? c : vec4{fx.low.x, fx.low.y, fx.low.z, c.w}, fx.oc);
    else
      quad(p, u, k, 0, 0, o, o, fx.oc);
  }
}

// ---- shapes -----------------------------------------------------------------
void Ink::local(int kind, float x, float y, float hx, float hy, float grow, float a, float b, float c3, float m0, float m1, vec4 ca, vec4 cb, vec4 d) {
  if (ca.w * dim < .004f && cb.w * dim < .004f) return;
  const float X = hx + grow, Y = hy + grow, s = tf.k, k[4] = {(float)kind, a, b, c3};
  vec2 p[4] = {{x - X, y - Y}, {x + X, y - Y}, {x + X, y + Y}, {x - X, y + Y}}, u[4] = {{-X * s, -Y * s}, {X * s, -Y * s}, {X * s, Y * s}, {-X * s, Y * s}};
  quad(p, u, k, m0, m1, ca, cb, d);
}

void Ink::grad(float x, float y, float w, float h, vec4 top, vec4 low) {
  const float k[4] = {0, 0, 0, 0};
  vec2 p[4] = {{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}}, u[4] = {{1, 0}, {1, 0}, {1, 0}, {1, 0}};
  quad(p, u, k, 0, 0, top, low, low);
}

void Ink::side(float x, float y, float w, float h, vec4 a, vec4 b) {
  const float k[4] = {0, 0, 0, 0};
  V v[4];
  vec2 p[4] = {{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}};
  for (int i = 0; i < 4; i++) v[i] = vert(p[i], {1, 0}, k, 0, 0, i == 1 || i == 2 ? b : a, b);
  for (int i : {0, 1, 2, 0, 2, 3}) vb.push_back(v[i]);
}                                                // a fade from left to right

void Ink::poly(const std::vector<vec2> &q, vec4 c) {  // convex; the edge fades over one pixel
  const float k[4] = {0, 0, 0, 0}, e = px * .5f / tf.k;
  const size_t n = q.size();
  vec2 m{0, 0};
  for (vec2 v : q) m = m + v * (1.f / n);
  std::vector<vec2> in(n), out(n);
  float s = 0;
  for (size_t i = 0; i < n; i++) {
    vec2 a = q[i], b = q[(i + 1) % n];
    s += a.x * b.y - b.x * a.y;
  }
  s = s > 0 ? 1.f : -1.f;
  for (size_t i = 0; i < n; i++) {
    vec2 a = norm(q[i] - q[(i + n - 1) % n]), b = norm(q[(i + 1) % n] - q[i]), u = norm(vec2{a.y + b.y, -a.x - b.x} * s);
    float g = e / std::max(.35f, fabsf(dot(u, vec2{b.y, -b.x} * s)));
    in[i] = q[i] - u * g;
    out[i] = q[i] + u * g;
  }
  for (size_t i = 0; i < n; i++) {
    size_t j = (i + 1) % n;
    vb.push_back(vert(m, {1, 0}, k, 0, 0, c, c));
    vb.push_back(vert(in[i], {1, 0}, k, 0, 0, c, c));
    vb.push_back(vert(in[j], {1, 0}, k, 0, 0, c, c));
    V a = vert(in[i], {1, 0}, k, 0, 0, c, c), b = vert(in[j], {1, 0}, k, 0, 0, c, c), d = vert(out[j], {0, 0}, k, 0, 0, c, c),
      f = vert(out[i], {0, 0}, k, 0, 0, c, c);
    for (const V &v : {a, b, d, a, d, f}) vb.push_back(v);
  }
}

// ---- small parts used everywhere --------------------------------------------
std::string Ink::mark(std::string k) const {
  if (k.size() == 1 || k == "WASD") {
    for (char &c : k) {
      if (c >= 'A' && c <= 'Z')
        c = label[c - 'A'];
      else if (c == ',')
        c = label[26];
    }
  }
  return k;
}  // label: what the letter keys of this keyboard have printed on them (90_main asks the system)

float Ink::key(float x, float y, const std::string &k, float s, unsigned face) {
  float w = keyW(k, s), h = s * 1.62f;
  box(x, y - h * .5f + s * .16f, w, h, s * .34f, C(0x6e6757));
  box(x, y - h * .5f, w, h, s * .34f, C(face), {0, 0, 0, -1}, s * .07f, C(0xffffff));
  text(FN_CAPS, s, x + w * .5f, y, C(0x15131a), mark(k), 0);
  return w;
}  // a keycap; returns its width

float Ink::keysW(const std::string &l, float s) const {
  float w = 0;
  std::string k;
  for (char c : l + " ") {
    if (c == ' ') {
      if (!k.empty()) w += keyW(k, s) + s * .22f;
      k.clear();
    } else
      k += c;
  }
  return w - s * .22f;
}

float Ink::keys(float x, float y, const std::string &l, float s, unsigned face) {
  float x0 = x;
  std::string k;
  for (char c : l + " ") {
    if (c == ' ') {
      if (!k.empty()) x += key(x, y, k, s, face) + s * .22f;
      k.clear();
    } else
      k += c;
  }
  return x - x0 - s * .22f;
}
