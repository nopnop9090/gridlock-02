// GRIDLOCK '02 - the memory of every hole in the city
#include "damage.h"

#include <algorithm>
#include <cmath>

#include "../core/keys.h"
#include "../platform/gl.h"
#include "../render/gpu_mesh.h"
#include "../render/program.h"
#include "../render/renderer.h"
#include "../render/renderer_frame.h"

void DamageField::init() {
  d.assign(CAP, Dmg());
  dat = makeTex(4, SHOWN, GL_RGBA32F, GL_RGBA, GL_FLOAT, nullptr, false);
  idx = makeTex(CELLS, CELLS + ROWS, GL_RG16UI, GL_RG_INTEGER, GL_UNSIGNED_SHORT, nullptr, false);
}

void DamageField::clear() {
  for (Dmg &q : d) q.on = false;
  count = 0;
  version++;
}

float DamageField::seed() {
  dice ^= dice << 13, dice ^= dice >> 17, dice ^= dice << 5;
  return (dice & 0xffff) / 65536.f * .98f + .01f;
}

int DamageField::add(Dmg q) {
  // the oldest small hole makes room; what a blast left stays as long as it can
  int k = -1;
  for (int n = 0; n < CAP; n++) {
    const int i = (next + n) % CAP;
    if (!d[i].on) {
      k = i;
      break;
    }
  }
  if (k < 0)
    for (int n = 0; n < CAP && k < 0; n++)
      if (d[(next + n) % CAP].R < .15f && d[(next + n) % CAP].kind != DK_GLASS) k = (next + n) % CAP;
  if (k < 0) k = next;
  next = (k + 1) % CAP;
  if (!d[k].on) count++;
  q.on = true;
  if (q.seed <= 0) q.seed = seed();
  if (q.born > 1e8f) q.born = gTime;
  d[k] = q;
  version++;
  return k;
}

int DamageField::chip(const SkinHit &h, float R, float D) {
  int n = 0;
  float reach = .24f;
  vec3 mid = h.p;
  for (const Dmg &q : d)
    if (q.on && q.kind == DK_CHIP && q.gone > gTime && q.mend > gTime && sqlen(q.p - h.p) < reach * reach && dot(q.n, h.n) > .9f) n++, mid += q.p;
  if (n >= 6 && R < .12f && h.mat != M_METAL && h.mat != M_CORRUGATE) {  // so many holes that what is between them falls out
    for (Dmg &q : d)
      if (q.on && q.kind == DK_CHIP && q.gone > gTime && sqlen(q.p - h.p) < reach * reach && dot(q.n, h.n) > .9f) q.gone = gTime;
    mid = mid / (n + 1.f);
    return crater(mid, h.n, .24f, .10f, 0, false);
  }
  for (Dmg &q : d)
    if (q.on && q.kind == DK_CRATER && q.gone > gTime && q.R < .7f && len(q.p - h.p) < q.R * .9f && dot(q.n, h.n) > .9f) {  // into an old one: it frays
      Dmg o = q;
      q.gone = gTime;
      o.born = gTime;
      o.gone = o.mend = 1e9f;
      o.R = std::min(.7f, o.R + R * .22f);
      o.D = std::min(.32f, o.D + D * .15f);
      return add(o);
    }
  Dmg q;
  q.p = h.p, q.n = h.n, q.R = R, q.D = D;
  q.kind = DK_CHIP;
  return add(q);
}

int DamageField::crater(vec3 p, vec3 n, float R, float D, float soot, bool through) {
  Dmg q;
  q.p = p, q.n = n, q.R = R, q.D = D, q.soot = soot;
  q.kind = through ? DK_BREACH : DK_CRATER;
  for (Dmg &o : d) {
    if (!o.on || o.gone <= gTime || o.mend <= gTime || (o.kind != DK_CRATER && o.kind != DK_BREACH && o.kind != DK_CHIP) || dot(o.n, n) < .9f) continue;
    const float l = len(o.p - p);
    if (fabsf(dot(o.p - p, n)) > .08f) continue;
    if (l + o.R * .8f < R) {  // swallowed
      o.gone = gTime;
      q.soot = std::max(q.soot, o.soot);
      if (o.kind == DK_BREACH) q.kind = DK_BREACH;
    } else if (l < std::max(R, o.R) * .45f && o.kind != DK_CHIP) {  // the same hole, bigger and deeper
      o.gone = gTime;
      q.p = lerp(o.p, p, R / (R + o.R));
      q.R = std::min(4.f, cbrtf(o.R * o.R * o.R + R * R * R) + l * .3f);
      q.D = std::min(.95f, std::max(o.D, D) + std::min(o.D, D) * .5f);
      q.soot = std::max(soot, o.soot);
      if (o.kind == DK_BREACH || (q.R > 1.1f && fabsf(n.y) < .5f && q.D > .40f)) q.kind = DK_BREACH;
    }
  }
  return add(q);
}

static bool same(const Dmg &q, const Pane &p, vec3 T, vec3 U) {
  if (!q.on || q.kind != DK_GLASS || dot(q.n, p.n) < .7f) return false;
  const vec3 e = q.p + T * ((q.rect.x + q.rect.y) * .5f) + U * ((q.rect.z + q.rect.w) * .5f) - p.o;
  return sqlen(e) < .03f;
}

float DamageField::broken(const Pane &p) const {
  const vec3 T = p.t, U = cross(p.n, T);
  const float whole = std::max(p.hw, p.hh);
  float s = 0;
  for (const Dmg &q : d)
    if (same(q, p, T, U) && q.gone > gTime && q.mend > gTime) s += q.G * q.G;
  return sat(sqrtf(s) / (whole * 1.2f));
}

int DamageField::glass(const Pane &p, vec3 at, float G) {
  const vec3 T = p.t, U = cross(p.n, T);
  const float whole = std::max(p.hw, p.hh);
  float s = 0;
  int n = 0;
  for (const Dmg &q : d)
    if (same(q, p, T, U) && q.gone > gTime && q.mend > gTime) {
      if (q.G > whole * 1.3f) return -1;
      s += q.G * q.G;
      n++;
    }
  if (n >= 4 || sqrtf(s + G * G) > whole * .55f) {  // the rest cannot hold itself any longer
    G = whole * 2.6f;
    for (Dmg &q : d)
      if (same(q, p, T, U) && q.gone > gTime) q.gone = gTime;
  }
  Dmg q;
  at = at - p.n * dot(at - p.o, p.n);
  const vec3 e = at - p.o;
  const float x = clampf(dot(e, T), -p.hw * .98f, p.hw * .98f), y = clampf(dot(e, U), -p.hh * .98f, p.hh * .98f);
  q.p = p.o + T * x + U * y;
  q.n = p.n;
  q.G = G;
  q.D = std::min(p.hw, p.hh) > .35f ? 1.f : .3f;  // big enough for teeth along the frame
  q.rect = {-p.hw - x, p.hw - x, -p.hh - y, p.hh - y};
  q.kind = DK_GLASS;
  return add(q);
}

void DamageField::mendAll(float after) {
  for (Dmg &q : d)
    if (q.on && q.mend > 1e8f) q.mend = gTime + after + q.seed * 3;
  version++;
}

void DamageField::forget(vec3 p, float beyond, float older) {
  for (Dmg &q : d) {
    if (!q.on) continue;
    const bool over = std::min(q.gone, q.mend + HEAL) + KEEP < gTime;
    if (over || (q.born < gTime - older && sqlen(flat(q.p - p)) > beyond * beyond)) {
      q.on = false;
      count--;
      version++;
    }
  }
}

void DamageField::upload(vec3 eye, float t) {
  R.fr.dmg = {0, 0, 0, 0};
  shown = 0;
  Renderer::tex(TU_DDAT, GL_TEXTURE_2D, dat);
  Renderer::tex(TU_DIDX, GL_TEXTURE_2D, idx);
  if (!count) return;
  static int kept = 0;
  static float turn = 0;  // when the next hole comes or goes
  static vec4 grid;
  if (lastV == version && !moving && t >= lastT && t < turn && sqlen(flat(eye - lastEye)) < 36) {
    R.fr.dmg = grid;
    shown = kept;
    return;
  }
  lastV = version;
  lastT = t;
  lastEye = eye;
  moving = false;
  turn = 1e9f;
  struct Q {
    float k;
    int i;
    float s;
  };
  static std::vector<Q> o;
  o.clear();
  const float half = CELLS * CELL * .5f, x0 = floorf(eye.x / CELL) * CELL - half, z0 = floorf(eye.z / CELL) * CELL - half;
  for (int i = 0; i < CAP; i++) {
    const Dmg &q = d[i];
    if (q.on)
      for (float e : {q.born, q.gone, q.mend})
        if (e > t) turn = std::min(turn, e);
    if (!q.on || t < q.born || t >= q.gone || t >= q.mend + HEAL) continue;
    const float l = len(q.p - eye), e = q.reach();
    if (l - e > half) continue;
    const float size = std::max(q.R, std::max(q.soot * .4f, q.kind == DK_GLASS ? std::min(q.G, 1.5f) : 0.f));
    if (size < .1f && l > 45) continue;
    float s = 1;
    if (t > q.mend) s = 1 - smooth(0, 1, (t - q.mend) / HEAL), moving = true;
    o.push_back({size / (l + 2), i, s});
  }
  if (o.size() > (size_t)SHOWN) {
    std::nth_element(o.begin(), o.begin() + SHOWN, o.end(), [](const Q &a, const Q &b) { return a.k > b.k; });
    o.resize(SHOWN);
  }
  std::sort(o.begin(), o.end(), [&](const Q &a, const Q &b) { return a.k != b.k ? a.k > b.k : a.i < b.i; });
  kept = shown = (int)o.size();
  grid = {x0, z0, 1 / CELL, (float)o.size()};
  R.fr.dmg = grid;
  if (o.empty()) return;
  static std::vector<vec4> px;
  static std::vector<uint16_t> cell, ix;
  static std::vector<uint8_t> n;
  px.assign((size_t)SHOWN * 4, vec4{});
  cell.resize((size_t)CELLS * CELLS * PER);
  n.assign((size_t)CELLS * CELLS, 0);
  for (size_t k = 0; k < o.size(); k++) {
    const Dmg &q = d[o[k].i];
    const float s = o[k].s, e = q.reach() * (q.kind == DK_GLASS ? 1 : s);
    px[k * 4] = {q.p.x, q.p.y, q.p.z, e};
    px[k * 4 + 1] = {q.n.x, q.n.y, q.n.z, q.R * s};
    px[k * 4 + 2] = {q.D * (q.kind == DK_GLASS ? 1 : s), q.G * s, q.soot * s, (float)(q.kind == DK_GLASS ? 0 : q.kind) + q.seed};
    px[k * 4 + 3] = q.rect;
    const float rx = e * sqrtf(std::max(.02f, 1 - q.n.x * q.n.x * (q.soot > 0 ? 0 : 1))) + .1f, rz = e * sqrtf(std::max(.02f, 1 - q.n.z * q.n.z * (q.soot > 0 ? 0 : 1))) + .1f;
    const int a0 = std::max(0, (int)((q.p.x - rx - x0) / CELL)), a1 = std::min(CELLS - 1, (int)((q.p.x + rx - x0) / CELL)),
              b0 = std::max(0, (int)((q.p.z - rz - z0) / CELL)), b1 = std::min(CELLS - 1, (int)((q.p.z + rz - z0) / CELL));
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++) {
        const int c = b * CELLS + a;
        if (n[c] < PER) cell[(size_t)c * PER + n[c]++] = (uint16_t)k;
      }
  }
  ix.assign((size_t)CELLS * (CELLS + ROWS) * 2, 0);
  uint32_t at = 0;
  const uint32_t room = CELLS * ROWS * 2;
  // soot of big blasts reaches many cells: when the list gets too long every cell gives up its least important ones, not the last rows all of theirs
  int most = PER;
  for (uint32_t all = room + 1; all > room; most--) {
    all = 0;
    for (uint8_t q : n) all += (uint32_t)std::min<int>(q, most);
    if (all <= room) break;
  }
  for (int c = 0; c < CELLS * CELLS; c++) {
    const int m = std::min<int>(std::min<int>(n[c], most), (int)(room - at));
    ix[(size_t)c * 2] = (uint16_t)at;
    ix[(size_t)c * 2 + 1] = (uint16_t)m;
    for (int k = 0; k < m; k++) ix[(size_t)CELLS * CELLS * 2 + at++] = cell[(size_t)c * PER + k];
  }
  Renderer::tex(TU_DDAT, GL_TEXTURE_2D, dat);
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 4, (GLsizei)o.size(), GL_RGBA, GL_FLOAT, px.data());
  Renderer::tex(TU_DIDX, GL_TEXTURE_2D, idx);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 2);
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, CELLS, CELLS + ROWS, GL_RG_INTEGER, GL_UNSIGNED_SHORT, ix.data());
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
}
