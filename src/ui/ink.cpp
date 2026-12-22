// GRIDLOCK '02 - lettering and icons
#include "ui/ink.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

#include "platform/gl.h"
#include "platform/paint.h"
#include "core/math.h"
#include "render/program.h"
#include "render/gpu_mesh.h"
#include "render/paint.h"
#include "world/world.h"

Ink::Turn::Turn(Ink &q, float cx, float cy, float a, float k) : i(q), old(q.tf) {
  Tf n;
  float c = cosf(a) * k, s = sinf(a) * k;
  n.k = old.k * k;
  n.c = old.c * c - old.s * s;
  n.s = old.s * c + old.c * s;
  float ox = cx - (c * cx - s * cy), oy = cy - (s * cx + c * cy);
  n.x = old.c * ox - old.s * oy + old.x;
  n.y = old.s * ox + old.c * oy + old.y;
  i.tf = n;
}

// ---- baking -----------------------------------------------------------------
void Ink::edt1(const float *f, float *d, int n, int *v, float *z) {  // squared distances along one row (Felzenszwalb and Huttenlocher)
  int k = 0;
  v[0] = 0;
  z[0] = -1e20f;
  z[1] = 1e20f;
  for (int q = 1; q < n; q++) {
    float s;
    do {
      int r = v[k];
      s = ((f[q] + (float)q * q) - (f[r] + (float)r * r)) / (2.f * (q - r));
    } while (s <= z[k] && --k > -1);
    k++;
    v[k] = q;
    z[k] = s;
    z[k + 1] = 1e20f;
  }
  k = 0;
  for (int q = 0; q < n; q++) {
    while (z[k + 1] < q) k++;
    float e = (float)(q - v[k]);
    d[q] = e * e + f[v[k]];
  }
}

void Ink::edt(std::vector<float> &g, int w, int h) {
  int m = std::max(w, h);
  std::vector<float> f(m), d(m), z(m + 1);
  std::vector<int> v(m);
  for (int x = 0; x < w; x++) {
    for (int y = 0; y < h; y++) f[y] = g[y * w + x];
    edt1(f.data(), d.data(), h, v.data(), z.data());
    for (int y = 0; y < h; y++) g[y * w + x] = d[y];
  }
  for (int y = 0; y < h; y++) {
    edt1(&g[y * w], d.data(), w, v.data(), z.data());
    memcpy(&g[y * w], d.data(), w * 4);
  }
}

// Bridges that hold the insides of stencil letters: x of the gap as a share of the letter's width, and which heights it covers.
void Ink::bridges(CGContextRef g, char c, CGRect b, float e) {
  struct Cut {
    const char *of;
    float x, y0, y1;
  };
  static const Cut K[] = {{"CGOQ0368S&", .5f, -1, 2}, {"9", .5f, -1, 2},   {"DBPR", .40f, -1, 2}, {"A4", .5f, -1, 2},
                          {"U", .5f, -1, .5f},        {"EF", .42f, -1, 2}, {"HN", .5f, .2f, .9f}};
  CGContextSetGrayFillColor(g, 0, 1);
  for (auto &k : K)
    if (strchr(k.of, c)) {
      float w = e * .046f, x = (float)(b.origin.x + b.size.width * k.x);
      if (c == '4') x = (float)(b.origin.x + b.size.width * .46f);
      CGContextFillRect(g, CGRectMake(x - w * .5f, b.origin.y + b.size.height * k.y0, w, b.size.height * (k.y1 - k.y0)));
    }
}

void Ink::bake() {
  struct Job {
    int w, h, x = 0, y = 0;
    float rim;
    std::function<void(CGContextRef)> draw;
    Glyph *out;
  };
  std::vector<Job> job;
  const float SS = 2;  // drawn at twice the size, then measured
  static const char *names[FN_N] = {"HelveticaNeue-CondensedBold", F_COND, F_IMPACT, F_MARK, "DINCondensed-Bold", F_VCR};
  static const float E[FN_N] = {60, 64, 104, 76, 80, 52}, RM[FN_N] = {11, 10, 15, 12, 13, 9};
  std::vector<CTFontRef> fonts;
  for (int f = 0; f < FN_N; f++) {
    CTFontRef ft = CTFontCreateWithName(names[f], E[f] * SS);
    fonts.push_back(ft);
    em[f] = E[f];
    rim[f] = RM[f];
    cap[f] = (float)CTFontGetCapHeight(ft) / (E[f] * SS);
    for (int c = 32; c < 127; c++) {
      int k = f == FN_STEN && c >= 'a' && c <= 'z' ? c - 32 : c;
      const CGGlyph gg = CTFontGetGlyph(ft, (uint32_t)k);
      const CGRect b = CTFontGetGlyphBounds(ft, gg);
      Glyph &o = gl[f][c - 32];
      float e = E[f] * SS, r = RM[f] * SS;
      o.adv = (float)CTFontGetGlyphAdvance(ft, gg) / e;
      if (c == 32 || k != c) continue;
      Job j;
      j.w = (int)ceil((b.size.width + 2 * r) / SS) + 1;
      j.h = (int)ceil((b.size.height + 2 * r) / SS) + 1;
      j.rim = RM[f];
      j.out = &o;
      o.w = j.w / E[f];
      o.h = j.h / E[f];
      o.ox = (float)(b.origin.x - r) / e;
      o.oy = (float)(b.origin.y - r) / e;
      CGPoint p{r - b.origin.x, r - b.origin.y};
      j.draw = [=](CGContextRef g) {
        CGContextSetGrayFillColor(g, 1, 1);
        CTFontDrawGlyph(ft, gg, p, g);
        if (f == FN_STEN) bridges(g, (char)c, CGRectMake(r, r, b.size.width, b.size.height), e);
      };
      job.push_back(j);
    }
  }
  for (int i = 0; i < IC_N; i++) {
    Job j;
    j.w = j.h = 96 + 2 * IRIM;
    j.rim = IRIM;
    j.out = &ic[i];
    const float w = (96 + 2 * IRIM) / 96.f;
    ic[i] = {0, 0, 0, 0, w, w, -w * .5f, -w * .5f, 1};
    j.draw = [i](CGContextRef g) {
      CGContextScaleCTM(g, 2, 2);
      CGContextTranslateCTM(g, IRIM, IRIM);
      Paint p{g, 96, 96};
      paintIcon(i, p);
    };
    job.push_back(j);
  }
  std::vector<int> ord(job.size());
  for (size_t i = 0; i < ord.size(); i++) ord[i] = (int)i;
  std::sort(ord.begin(), ord.end(), [&](int a, int b) { return job[a].h > job[b].h; });
  int cx = 1, cy = 1, row = 0;
  for (int i : ord) {
    Job &j = job[i];
    if (cx + j.w + 1 > N) {
      cx = 1;
      cy += row + 1;
      row = 0;
    }
    j.x = cx;
    j.y = cy;
    cx += j.w + 1;
    row = std::max(row, j.h);
  }
  const int NH = (cy + row + 4) & ~3;
  std::vector<uint8_t> out((size_t)N * NH, 0);
  World::parallel((int)job.size(), [&](int q) {
    Job &j = job[ord[q]];
    const int w = j.w * 2, h = j.h * 2;
    std::vector<uint8_t> a((size_t)w * h, 0);
    CGContextRef g = CGBitmapContextCreateGray(a.data(), w, h);
    j.draw(g);
    CGContextRelease(g);
    std::vector<float> in(a.size()), ex(a.size());
    for (size_t i = 0; i < a.size(); i++) {
      float v = a[i] / 255.f, e = std::max(0.f, .5f - v), n = std::max(0.f, v - .5f);
      ex[i] = v <= 0 ? 1e12f : e * e;
      in[i] = v >= 1 ? 1e12f : n * n;
    }
    edt(ex, w, h);
    edt(in, w, h);
    for (int y = 0; y < j.h; y++)
      for (int x = 0; x < j.w; x++) {
        float d = 0;
        for (int k = 0; k < 4; k++) {
          size_t i = (size_t)(y * 2 + (k >> 1)) * w + x * 2 + (k & 1);
          d += sqrtf(in[i]) - sqrtf(ex[i]);
        }
        out[(size_t)(j.y + y) * N + j.x + x] = (uint8_t)(sat(d * .125f / (2 * j.rim) + .5f) * 255 + .5f);
      }
    j.out->u0 = (float)j.x / N;
    j.out->u1 = (float)(j.x + j.w) / N;
    j.out->v0 = (float)j.y / NH;
    j.out->v1 = (float)(j.y + j.h) / NH;
  });
  for (int c = 'a'; c <= 'z'; c++) gl[FN_STEN][c - 32] = gl[FN_STEN][c - 64];
  for (auto f : fonts) CTFontRelease(f);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  tex = makeTex(N, NH, GL_R8, GL_RED, GL_UNSIGNED_BYTE, out.data());
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 3);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

// The icons, white on black in a square of 96 with y up.
void Ink::paintIcon(int i, Paint &p) {
  const unsigned W_ = 0xffffff, K = 0;
  auto star = [&](float x, float y, float R0, float r, int n, unsigned c) {
    std::vector<vec2> q;
    for (int k = 0; k < n * 2; k++) {
      float a = PI / 2 + PI * k / n, d = k & 1 ? r : R0;
      q.push_back({x + cosf(a) * d, y + sinf(a) * d});
    }
    p.poly(c, q);
  };
  auto bar = [&](float x0, float y0, float x1, float y1, float w, unsigned c = 0xffffff) { p.line(c, x0, y0, x1, y1, w); };
  auto shield = [&](unsigned c, float s) {
    std::vector<vec2> q = {{0, 44}, {16, 36}, {36, 34}};
    for (int k = 0; k <= 8; k++) {
      float a = k / 8.f;
      q.push_back({36 * cosf(a * PI / 2), 8 - 50 * sinf(a * PI / 2)});
    }
    std::vector<vec2> o;
    for (vec2 v : q) o.push_back({48 + v.x * s, 46 + v.y * s});
    for (size_t k = q.size(); k-- > 1;) o.push_back({48 - q[k].x * s, 46 + q[k].y * s});
    p.poly(c, o);
  };
  auto wheels = [&](float a, float b, float y, float r, float w) {
    p.ring(W_, a, y, r, w);
    p.ring(W_, b, y, r, w);
  };
  switch (i) {
    case IC_ARROW:
      p.poly(W_, {{48, 94}, {82, 8}, {48, 28}, {14, 8}});
      break;
    case IC_DOT:
      p.disc(W_, 48, 48, 34);
      break;
    case IC_STAR:
      star(48, 45, 48, 20, 5, W_);
      break;
    case IC_FLAG:
      p.fill(W_, 18, 4, 9, 88);
      p.poly(W_, {{27, 90}, {54, 82}, {84, 90}, {84, 46}, {54, 38}, {27, 46}});
      p.fill(K, 27, 68, 19, 13);
      p.fill(K, 46, 53, 19, 14);
      p.fill(K, 65, 69, 19, 13);
      break;
    case IC_PHONE:
      for (int k = 0; k < 12; k++) {
        float a = PI * (.15f + .7f * k / 11), b = PI * (.15f + .7f * (k + 1) / 11);
        if (k < 11) bar(48 + 34 * cosf(a), 34 + 34 * sinf(a), 48 + 34 * cosf(b), 34 + 34 * sinf(b), 17);
      }
      bar(18, 44, 16, 30, 24);
      bar(78, 44, 80, 30, 24);
      break;
    case IC_COP:
      p.fill(W_, 12, 12, 72, 15);
      p.fill(W_, 26, 27, 44, 22);
      p.disc(W_, 48, 48, 22);
      bar(48, 80, 48, 92, 7);
      bar(19, 70, 10, 79, 7);
      bar(77, 70, 86, 79, 7);
      break;
    case IC_CAR:
      p.poly(W_, {{24, 82}, {72, 82}, {82, 54}, {90, 46}, {90, 18}, {6, 18}, {6, 46}, {14, 54}});
      p.fill(W_, 12, 6, 16, 16);
      p.fill(W_, 68, 6, 16, 16);
      p.poly(K, {{31, 74}, {65, 74}, {71, 54}, {25, 54}});
      p.disc(K, 22, 36, 7);
      p.disc(K, 74, 36, 7);
      p.fill(K, 38, 28, 20, 6);
      break;
    case IC_SPRAY:
      p.fill(W_, 26, 4, 40, 54);
      p.poly(W_, {{26, 58}, {66, 58}, {58, 70}, {34, 70}});
      p.fill(W_, 38, 70, 16, 12);
      p.fill(K, 26, 38, 40, 6);
      p.disc(W_, 74, 80, 5);
      p.disc(W_, 86, 88, 5);
      p.disc(W_, 88, 74, 5);
      break;
    case IC_PISTOL:
      p.poly(W_, {{6, 74}, {90, 74}, {90, 54}, {58, 54}, {54, 38}, {40, 38}, {32, 8}, {8, 12}, {17, 50}, {6, 56}});
      p.poly(K, {{40, 53}, {51, 53}, {48, 44}, {38, 44}});
      p.fill(K, 58, 62, 26, 3);
      break;
    case IC_CROSS:
      p.fill(W_, 33, 6, 30, 84);
      p.fill(W_, 6, 33, 84, 30);
      break;
    case IC_SHIELD:
      shield(W_, 1);
      break;
    case IC_JOB:
      p.fill(W_, 6, 12, 84, 56);
      p.fill(W_, 30, 68, 36, 16);
      p.fill(K, 38, 68, 20, 8);
      p.fill(K, 6, 38, 84, 5);
      p.fill(W_, 41, 34, 14, 14);
      break;
    case IC_RAMP:
      p.poly(W_, {{4, 8}, {62, 8}, {62, 40}, {40, 32}, {20, 18}});
      bar(26, 46, 62, 74, 10);
      p.poly(W_, {{84, 90}, {50, 82}, {76, 54}});
      break;
    case IC_CASH:
      p.text("$", F_COND, 122, 48, 48, W_);
      break;
    case IC_SKULL:
      p.disc(W_, 48, 54, 38, 36);
      p.fill(W_, 28, 6, 40, 28);
      p.disc(K, 32, 50, 11, 12);
      p.disc(K, 64, 50, 11, 12);
      p.poly(K, {{48, 40}, {54, 28}, {42, 28}});
      p.fill(K, 39, 6, 4, 14);
      p.fill(K, 53, 6, 4, 14);
      break;
    case IC_SMILE:
      p.disc(W_, 48, 48, 42);
      p.disc(K, 33, 60, 6, 9);
      p.disc(K, 63, 60, 6, 9);
      for (int k = 0; k < 10; k++) {
        float a = PI * (1.15f + .7f * k / 10), b = PI * (1.15f + .7f * (k + 1) / 10);
        bar(48 + 26 * cosf(a), 46 + 26 * sinf(a), 48 + 26 * cosf(b), 46 + 26 * sinf(b), 7, K);
      }
      break;
    case IC_BOARD:
      bar(20, 50, 76, 50, 11);
      bar(20, 50, 7, 60, 11);
      bar(76, 50, 89, 60, 11);
      p.disc(W_, 28, 30, 12);
      p.disc(W_, 68, 30, 12);
      p.fill(W_, 24, 36, 8, 12);
      p.fill(W_, 64, 36, 8, 12);
      break;
    case IC_BMX:
      wheels(22, 74, 26, 17, 7);
      bar(22, 26, 40, 54, 6);
      bar(40, 54, 66, 56, 6);
      bar(40, 54, 46, 26, 6);
      bar(46, 26, 66, 56, 6);
      bar(22, 26, 46, 26, 6);
      bar(74, 26, 64, 70, 6);
      bar(64, 70, 74, 76, 6);
      bar(40, 54, 38, 62, 6);
      bar(30, 64, 46, 62, 7);
      break;
    case IC_MOTO:
      wheels(20, 76, 24, 15, 10);
      p.poly(W_, {{26, 40}, {52, 34}, {68, 52}, {60, 66}, {44, 66}, {38, 54}, {12, 58}, {10, 50}});
      bar(76, 24, 62, 68, 7);
      bar(62, 68, 50, 76, 7);
      p.fill(W_, 34, 22, 24, 16);
      break;
    case IC_WALK:
      p.disc(W_, 56, 84, 10);
      bar(52, 66, 44, 42, 15);
      bar(44, 42, 60, 26, 11);
      bar(60, 26, 58, 6, 11);
      bar(42, 40, 32, 22, 11);
      bar(32, 22, 16, 10, 11);
      bar(54, 66, 70, 52, 9);
      bar(70, 52, 80, 56, 9);
      bar(48, 66, 32, 56, 9);
      bar(32, 56, 28, 42, 9);
      break;
    case IC_TAPE:
      p.fill(W_, 4, 24, 60, 48);
      p.poly(W_, {{68, 44}, {92, 26}, {92, 70}, {68, 54}});
      p.disc(K, 22, 50, 8);
      p.disc(K, 46, 50, 8);
      break;
    case IC_FIST:
      p.fill(W_, 22, 30, 60, 38);
      for (int k = 0; k < 4; k++) bar(29 + k * 15.f, 44, 29 + k * 15.f, 72, 14);
      bar(20, 38, 40, 34, 17);
      p.fill(W_, 32, 4, 40, 30);
      for (int k = 0; k < 3; k++) bar(36.5f + k * 15, 50, 36.5f + k * 15, 74, 2.5f, K);
      bar(20, 47, 46, 43, 3, K);
      break;
    case IC_BAT:
      for (int k = 0; k < 12; k++) bar(12 + k * 6.4f, 12 + k * 6.4f, 18 + k * 6.4f, 18 + k * 6.4f, 7 + std::min(12.f, std::max(0.f, k - 3.f) * 2.1f));
      bar(8, 16, 16, 8, 7);
      break;
    case IC_SMG:
      p.fill(W_, 14, 50, 62, 24);
      p.fill(W_, 76, 58, 18, 8);
      p.poly(W_, {{30, 52}, {46, 52}, {42, 4}, {26, 6}});
      p.poly(W_, {{58, 52}, {72, 52}, {76, 24}, {62, 24}});
      p.fill(W_, 2, 60, 14, 6);
      p.fill(W_, 2, 40, 6, 26);
      p.fill(K, 22, 63, 40, 3);
      break;
    case IC_HEART:
      p.disc(W_, 29, 62, 23);
      p.disc(W_, 67, 62, 23);
      p.poly(W_, {{8.5f, 52}, {48, 6}, {87.5f, 52}, {66, 66}, {30, 66}});
      break;
    case IC_RADIO:
      p.fill(W_, 4, 10, 88, 52);
      bar(20, 62, 70, 90, 6);
      p.disc(K, 28, 36, 16);
      p.disc(W_, 28, 36, 8);
      p.fill(K, 52, 42, 32, 10);
      p.fill(K, 52, 22, 32, 6);
      break;
    case IC_SUN:
      p.disc(W_, 48, 48, 20);
      for (int k = 0; k < 8; k++) {
        float a = TAU * k / 8;
        bar(48 + cosf(a) * 30, 48 + sinf(a) * 30, 48 + cosf(a) * 41, 48 + sinf(a) * 41, 8);
      }
      break;
    case IC_MOON:
      p.disc(W_, 44, 48, 38);
      p.disc(K, 62, 58, 32);
      break;
    case IC_RAIN:
      p.disc(W_, 32, 62, 18);
      p.disc(W_, 54, 68, 22);
      p.disc(W_, 72, 58, 16);
      p.fill(W_, 30, 44, 44, 18);
      for (int k = 0; k < 3; k++) bar(34 + k * 17.f, 32, 27 + k * 17.f, 10, 7);
      break;
    case IC_PIN:
      p.disc(W_, 48, 62, 30);
      p.poly(W_, {{21, 50}, {48, 2}, {75, 50}});
      p.disc(K, 48, 62, 12);
      break;
    case IC_FLAME:
      p.poly(W_, {{52, 94}, {44, 70}, {28, 54}, {20, 34}, {28, 12}, {48, 3}, {70, 12}, {78, 34}, {70, 56}, {64, 48}, {60, 66}});
      p.poly(K, {{48, 42}, {38, 26}, {42, 13}, {54, 13}, {58, 26}});
      break;
    case IC_WRENCH:
      bar(24, 24, 62, 62, 18);
      p.disc(W_, 68, 68, 25);
      p.poly(K, {{66, 66}, {80, 100}, {100, 80}});
      p.disc(W_, 22, 22, 13);
      p.disc(K, 22, 22, 5);
      break;
    case IC_CHEV:
      p.poly(W_, {{10, 22}, {48, 76}, {86, 22}});
      break;
    case IC_SWIM:
      p.disc(W_, 72, 62, 12);
      bar(18, 50, 52, 46, 14);
      bar(52, 46, 40, 76, 10);
      for (int k = 0; k < 3; k++) {
        bar(6 + k * 28.f, 22, 20 + k * 28.f, 30, 7);
        bar(20 + k * 28.f, 30, 34 + k * 28.f, 22, 7);
      }
      break;
    case IC_MAP:
      p.poly(W_, {{4, 16}, {32, 6}, {32, 80}, {4, 90}});
      p.poly(W_, {{36, 6}, {60, 16}, {60, 90}, {36, 80}});
      p.poly(W_, {{64, 16}, {92, 6}, {92, 80}, {64, 90}});
      break;
    default:
      bar(36, 48, 88, 48, 12);
      p.ring(W_, 24, 48, 16, 11);
      bar(74, 48, 74, 30, 10);
      bar(86, 48, 86, 34, 10);
      break;
  }
}

void Ink::init() {
  bake();
  prog = makeProg("ink", VS_INK, FS_INK, "", false, false);
  glGenVertexArrays(1, &vao);
  glGenBuffers(1, &vbo);
  glBindVertexArray(vao);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  static const int n[] = {2, 2, 4, 2};
  size_t o = 0;
  for (int i = 0; i < 4; i++) {
    glEnableVertexAttribArray(i);
    glVertexAttribPointer(i, n[i], GL_FLOAT, 0, sizeof(V), (void *)o);
    o += n[i] * 4;
  }
  for (int i = 4; i < 6; i++) {
    glEnableVertexAttribArray(i);
    glVertexAttribPointer(i, 4, GL_UNSIGNED_BYTE, 1, sizeof(V), (void *)o);
    o += 4;
  }
}
