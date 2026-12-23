// GRIDLOCK '02 - the renderer: textures, targets, set-up
#include "render/renderer.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "platform/gl.h"
#include "core/keys.h"
#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "render/shaders.h"
#include "render/program.h"
#include "render/culling.h"
#include "render/gpu_mesh.h"
#include "render/view.h"

int Renderer::defRow(vec3 half, float cy, const vec3 *d) {
  if (defN >= DMAX) return -1;
  vec4 *o = &defs[defN * (LN + 1)];
  for (int i = 0; i < LN; i++) o[i] = {d[i].x, d[i].y, d[i].z, 0};
  o[LN] = {half.x, half.y, half.z, cy};
  return defN++;
}

// How bright a lamp of the city still is in zombie time: most have gone out, some fail, a few hold.
float Renderer::failing(vec3 p) {
  const float d = sat(gEnv.dark);
  if (d <= 0) return 1;
  const uint32_t h = ((uint32_t)(int)floorf(p.x * 2) * 73856093u ^ (uint32_t)(int)floorf(p.z * 2) * 19349663u) * 2654435761u;
  const float a = (h >> 8 & 1023) / 1023.f, b = (h >> 18 & 1023) / 1023.f, at = .15f + .75f * b;
  if (d < at) return d > at - .12f ? fmodf(gTime * (9 + 7 * a), 1.f) < .5f ? .25f : 1.f : 1.f;
  if (a < .52f) return 0;
  if (a < .76f) return .85f;
  const float w = sinf(gTime * (1.3f + 2 * b) + b * 40) + .6f * sinf(gTime * (3.1f + a) + a * 90);  // starts, gives up, starts again
  return w < -.2f ? .06f : fmodf(gTime * 13 + b * 7, 1.f) < .16f + .3f * a ? .3f : .9f;
}

void Renderer::lampLights(vec3 eye) {
  for (vec3 p : bulbs)
    if (float k = smooth(185, 125, len(flat(p - eye))) * smooth(.22f, .60f, gEnv.night()) * failing(p); k > .004f) light(p, vec3{2.5f, 1.43f, .60f} * k, 22, {0, -1, 0}, .26f);
  bulbs.clear();
}  // farther away lampGlow in the shaders takes over

void Renderer::init(const std::function<void(float)> &show) {  // show: told now and then how far it has come, 0 .. 1 of the whole start
  static const char *fam[FM_N] = {"P_BASE", "P_GROUND", "P_WALL", "P_RICH", "P_CUT", "P_PANE"};
  for (int f = 0; f < FM_N; f++) {
    std::string d = std::string("#define COLOUR\n#define ") + fam[f] + "\n" + (f == FM_CUT ? LEAF_GLSL : "");
    scene[f] = makeProg(fam[f], VS_SCENE, FS_SCENE.c_str(), d);
    if (f != FM_PANE) low[f] = makeProg(fam[f], VS_SCENE, FS_SCENE.c_str(), d + "#define LOW\n#define MIRROR\n");
    show(.1f + .05f * (f + 1));
  }
  depth = makeProg("depth", VS_SCENE, "void main(){}", "", false, false);
  depthCut = makeProg("depth cut-out", VS_SCENE, FS_DEPTH, std::string("#define CUTDEPTH\n") + LEAF_GLSL, false, false);
  sky = makeProg("sky", VS_FULL, FS_SKY);
  part = makeProg("particles", VS_PART, FS_PART, "", true);
  rainP = makeProg("rain", VS_RAIN, FS_RAIN, "", true);
  linz = makeProg("depth resolve", VS_FULL, FS_LINZ);
  ssr = makeProg("reflections", VS_FULL, FS_SSR);
  ssrMix = makeProg("reflection mix", VS_FULL, FS_SSRMIX);
  air = makeProg("air light", VS_FULL, FS_AIR);
  copy = makeProg("copy", VS_FULL, FS_COPY);
  meter = makeProg("exposure meter", VS_FULL, FS_METER);
  ao = makeProg("ao", VS_FULL, FS_AO);
  blur = makeProg("blur", VS_FULL, FS_BLUR);
  down = makeProg("down", VS_FULL, FS_DOWN);
  up = makeProg("up", VS_FULL, FS_UP);
  post = makeProg("post", VS_FULL, FS_POST);
  ui = makeProg("ui", VS_UI, FS_UI, "", false, false);
  glGenVertexArrays(1, &emptyVao);
  makeWear();
  makeWaves();
  makeLeaves();
  glGenBuffers(1, &ubo);
  glGenBuffers(1, &ivb);
  auto depthArray = [&](GLuint &t, GLuint *fb, int n, bool cmp) {
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D_ARRAY, t);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT32F, SM, SM, n, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    GLenum f = cmp ? GL_LINEAR : GL_NEAREST;
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, f);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, f);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if (cmp) {
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    }
    glGenFramebuffers(n, fb);
    for (int i = 0; i < n; i++) {
      glBindFramebuffer(GL_FRAMEBUFFER, fb[i]);
      glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, t, 0, i);
      glDrawBuffer(GL_NONE);
      glReadBuffer(GL_NONE);
      glClear(GL_DEPTH_BUFFER_BIT);
    }
  };
  depthArray(smTex, smFb, CASC, true);
  depthArray(keepTex, keepFb, 2, false);
  roofTex = makeTex(512, 512, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, false);
  glGenFramebuffers(1, &roofFb);
  glBindFramebuffer(GL_FRAMEBUFFER, roofFb);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, roofTex, 0);
  glDrawBuffer(GL_NONE);
  glReadBuffer(GL_NONE);
  defs.resize((DMAX + BMAX) * (LN + 1));
  defTex = makeTex(LN + 1, DMAX + BMAX, GL_RGBA32F, GL_RGBA, GL_FLOAT, defs.data(), false);
  lDat = makeTex(3, LMAX, GL_RGBA32F, GL_RGBA, GL_FLOAT, nullptr, false);
  lIdx = makeTex(GRID * 4, GRID, GL_RGBA16UI, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT, nullptr, false);
  glGenVertexArrays(1, &partVao);
  glGenBuffers(1, &partVb);
  glBindVertexArray(partVao);
  glBindBuffer(GL_ARRAY_BUFFER, partVb);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 4, GL_FLOAT, 0, sizeof(PartV), (void *)0);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(PartV), (void *)16);
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 2, GL_FLOAT, 0, sizeof(PartV), (void *)20);
  glEnableVertexAttribArray(3);
  glVertexAttribPointer(3, 2, GL_FLOAT, 0, sizeof(PartV), (void *)28);
  glGenVertexArrays(1, &uiVao);
  glGenBuffers(1, &uiVb);
  glBindVertexArray(uiVao);
  glBindBuffer(GL_ARRAY_BUFFER, uiVb);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, 0, 32, (void *)0);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 2, GL_FLOAT, 0, 32, (void *)8);
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 4, GL_FLOAT, 0, 32, (void *)16);
}

void Renderer::makeNoise() {  // R,G: tiling fbm   B: fine grain   A: fbm for cracks
  const int N = 512;
  std::vector<uint16_t> px(N * N * 4);
  Rng r(5);
  std::vector<float> g(N * N * 4);
  auto b16 = [](float v) { return (uint16_t)(sat(v) * 65535 + .5f); };  // 16 bits, or the broad layers would show steps
  auto layer = [&](int ch, int f, float amp) {
    std::vector<float> l(f * f);
    for (auto &v : l) v = r.f();
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        float u = (float)x * f / N, v = (float)y * f / N;
        int a = (int)u, b = (int)v;
        u -= a;
        v -= b;
        u = u * u * (3 - 2 * u);
        v = v * v * (3 - 2 * v);
        float t = lerp(lerp(l[b * f + a], l[b * f + (a + 1) % f], u), lerp(l[(b + 1) % f * f + a], l[(b + 1) % f * f + (a + 1) % f], u), v);
        g[(y * N + x) * 4 + ch] += t * amp;
      }
  };
  for (int c : {0, 1, 3}) {
    float a = .5f;
    for (int f = 8; f <= 256; f *= 2) {
      layer(c, f, a);
      a *= .5f;
    }
  }
  for (int i = 0; i < N * N; i++) {
    for (int c : {0, 1, 3}) px[i * 4 + c] = b16((g[i * 4 + c] / .984f - .5f) * 1.5f + .5f);
  }
  std::vector<float> w(N * N), b(N * N);
  for (auto &v : w) v = r.f() - .5f;  // grain with its low frequencies removed, so tiling never shows as bands
  for (int pass = 0; pass < 2; pass++) {
    const auto &src = pass ? b : w;
    std::vector<float> t(N * N);
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        float sum = 0;
        for (int k = -3; k <= 3; k++) sum += pass ? src[((y + k) & (N - 1)) * N + x] : src[y * N + ((x + k) & (N - 1))];
        t[y * N + x] = sum / 7;
      }
    b.swap(t);
  }
  for (int i = 0; i < N * N; i++) px[i * 4 + 2] = b16(w[i] - b[i] + .5f);
  noise = makeTex(N, N, GL_RGBA16, GL_RGBA, GL_UNSIGNED_SHORT, px.data(), true, GL_REPEAT);
  mips();
}

void Renderer::makeWear() {  // tiling road wear, 12 m across.  R: cracks  G: tar sealant  B: alligator cracking  A: drips
  const int N = 2048;
  const float S = N / 12.f;
  std::vector<uint8_t> px((size_t)N * N * 4, 0);
  Rng r(41);
  auto dab = [&](float x, float y, float rad, int ch, float v) {
    int q = (int)ceilf(rad + .5f), ix = (int)floorf(x), iy = (int)floorf(y);
    for (int j = -q; j <= q; j++)
      for (int i = -q; i <= q; i++) {
        float dx = ix + i + .5f - x, dy = iy + j + .5f - y, a = sat(rad + .5f - sqrtf(dx * dx + dy * dy)) * v;
        uint8_t &o = px[((size_t)((iy + j) & (N - 1)) * N + ((ix + i) & (N - 1))) * 4 + ch];
        o = std::max(o, MB::b8(a));
      }
  };
  std::function<void(float, float, float, float, float, int)> crack = [&](float x, float y, float dir, float L, float w,
                                                                          int depth) {  // jagged walk with side branches, tapering out
    float a = dir, k = 1;
    for (float s = 0; s < L; s += 1) {
      if (r.chance(.22f)) a += r.r(-.75f, .75f);
      a += (dir - a) * .07f;
      dir += r.r(-.012f, .012f);
      if (r.chance(.03f)) k = r.r(.35f, 1.25f);
      x += cosf(a);
      y += sinf(a);
      dab(x, y, w * k * (1 - .7f * s / L), 0, .95f);
      if (depth < 2 && r.chance(.0035f)) crack(x, y, dir + (r.chance(.5f) ? 1 : -1) * r.r(.5f, 1.3f), L * r.r(.10f, .32f), w * .75f, depth + 1);
    }
  };
  for (int i = 0; i < 17; i++) crack(r.r(0, N), r.r(0, N), (r.chance(.6f) ? 0 : PI / 2) + r.r(-.35f, .35f), S * r.r(2.5f, 9), r.r(.7f, 1.35f), 0);
  for (int i = 0; i < 7; i++) {
    float x = r.r(0, N), y = r.r(0, N), d = r.r(0, TAU), a = d, w = r.r(3.2f, 4.6f), k = 1, L = S * r.r(2, 6);
    for (float s = 0; s < L; s += 1.5f) {
      a += r.r(-.09f, .09f) + (d - a) * .012f;
      k = clampf(k + r.r(-.05f, .05f), .7f, 1.25f);
      x += cosf(a) * 1.5f;
      y += sinf(a) * 1.5f;
      dab(x, y, w * k * smooth(0, 30, std::min(s, L - s)), 1, 1);
    }
  }
  const int C = 80;
  std::vector<vec2> P(C * C);
  for (int i = 0; i < C * C; i++) P[i] = {(i % C + r.r(.12f, .88f)) * N / C, (i / C + r.r(.12f, .88f)) * N / C};
  for (int j = 0; j < C; j++)
    for (int i = 0; i < C; i++)
      for (int e = 0; e < 2; e++) {
        if (r.chance(.13f)) continue;
        int i2 = i + (e == 0), j2 = j + (e == 1);
        vec2 a = P[j * C + i], b = P[(j2 % C) * C + i2 % C];
        if (i2 == C) b.x += N;
        if (j2 == C) b.y += N;
        vec2 m = (a + b) * .5f + vec2{r.r(-4, 4), r.r(-4, 4)};
        float w = r.r(.45f, 1.0f);
        for (int h = 0; h < 2; h++) {
          vec2 u = h ? m : a, v = h ? b : m;
          float L = len(v - u);
          for (float s = 0; s < L; s += 1) {
            vec2 q = u + (v - u) * (s / L);
            dab(q.x, q.y, w, 2, .9f);
          }
        }
      }
  for (int i = 0; i < 34; i++) {
    float x = r.r(0, N), y = r.r(0, N), sp = r.r(8, 60);
    for (int k = r.i(26) + 4; k > 0; k--) {
      float a = r.r(0, TAU), d = sp * r.f();
      dab(x + cosf(a) * d, y + sinf(a) * d, r.r(.8f, 5.5f) * (1 - .6f * d / sp), 3, r.r(.25f, .8f));
    }
  }
  wear = makeTex(N, N, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, px.data(), true, GL_REPEAT);
  mips();
}

void Renderer::makeWaves() {  // tiling wind waves. RG: slope  B: slope squared, so that mip levels know how rough the water inside a pixel is  A: height
  const int N = 256;
  std::vector<float> g((size_t)N * N * 4, 0);
  Rng r(99);
  struct Wv {
    int a, b;
    float ph, amp;
  };
  std::vector<Wv> w;
  for (int i = 0; i < 46; i++) {
    float k = 1.5f * powf(1.075f, (float)i), t = r.r(-1.15f, 1.15f);
    Wv q{(int)lrintf(k * cosf(t)), (int)lrintf(k * sinf(t)), r.r(0, TAU), 0};
    float kk = sqrtf((float)(q.a * q.a + q.b * q.b));
    if (kk < 1) continue;
    q.amp = .085f / (kk * powf(kk, .12f));
    w.push_back(q);
  }
  std::vector<float> sn(N), cs(N);
  for (int i = 0; i < N; i++) {
    sn[i] = sinf(TAU * i / N);
    cs[i] = cosf(TAU * i / N);
  }
  for (auto &q : w) {
    float sp = sinf(q.ph), cp = cosf(q.ph);
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        int k = ((q.a * x + q.b * y) % N + N) % N;
        float s = sn[k] * cp + cs[k] * sp, c = cs[k] * cp - sn[k] * sp;
        float *o = &g[((size_t)y * N + x) * 4];
        o[0] += q.amp * q.a * c;
        o[1] += q.amp * q.b * c;
        o[3] += q.amp * s;
      }
  }
  for (size_t i = 0; i < g.size(); i += 4) {
    g[i + 2] = g[i] * g[i] + g[i + 1] * g[i + 1];
    g[i + 3] = sat(g[i + 3] * 1.4f + .5f);
  }
  wave = makeTex(N, N, GL_RGBA16F, GL_RGBA, GL_FLOAT, g.data(), true, GL_REPEAT);
  mips();
}

void Renderer::makeLeaves() {  // R: light and shade on each leaf  G: its hue  B: how near the front it lies  A: cover. See LEAF_GLSL for the layers
  const int N = 512, K = 5;
  std::vector<vec4> px((size_t)N * N);
  std::vector<uint8_t> out;
  glGenTextures(1, &leaf);
  glBindTexture(GL_TEXTURE_2D_ARRAY, leaf);
  for (int l = 0, n = N; n; l++, n /= 2) glTexImage3D(GL_TEXTURE_2D_ARRAY, l, GL_RGBA8, n, n, K, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, 4);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  for (int k = 0; k < K; k++) {
    Rng r(77 + k);
    std::fill(px.begin(), px.end(), vec4{0, 0, 0, 0});
    auto one = [&](float cx, float cy, float a, float L, float w, float tone, float hue,
                   float front) {  // a pointed oval from its stalk at (cx, cy), one half in shade, with a pale midrib
      cx *= N;
      cy *= N;
      L *= N;
      w *= N;
      float c = cosf(a), s = sinf(a);
      int x0 = (int)floorf(cx + std::min(0.f, c * L) - w), x1 = (int)ceilf(cx + std::max(0.f, c * L) + w), y0 = (int)floorf(cy + std::min(0.f, s * L) - w),
          y1 = (int)ceilf(cy + std::max(0.f, s * L) + w);
      for (int y = y0; y <= y1; y++)
        for (int x = x0; x <= x1; x++) {
          float dx = x + .5f - cx, dy = y + .5f - cy, u = (dx * c + dy * s) / L, v = dy * c - dx * s;
          if (u <= 0 || u >= 1) continue;
          float cov = sat(w * powf(sinf(PI * powf(u, .72f)), .85f) - fabsf(v) + .5f);
          if (cov <= 0) continue;
          vec4 &o = px[(size_t)(y & (N - 1)) * N + (x & (N - 1))];
          float t = tone * (v > 0 ? 1.f : .74f) * (1 + .22f * sat(1 - fabsf(v) / (w * .16f + .4f)) - .12f * u);
          o = {lerp(o.x, t, cov), lerp(o.y, hue, cov), lerp(o.z, front, cov), std::max(o.w, cov)};
        }
    };
    auto twig = [&](int n, float size, float R0) {
      float ph = r.r(0, 9);
      for (int i = 0; i < n; i++) {
        float t = r.r(0, TAU), q = R0 * powf(r.f(), .56f) * (.74f + .20f * sinf(t * 3 + ph) + .20f * sinf(t * 7 + ph * 2)), k_ = size * r.r(.8f, 1.2f);
        one(.5f + cosf(t) * q, .5f + sinf(t) * q, t + r.r(-1.1f, 1.1f), k_, k_ * r.r(.25f, .33f), r.r(.42f, .92f), r.f(), (float)i / n);
      }
    };
    if (k == 0)
      twig(300, .078f, .43f);
    else if (k == 1)
      twig(84, .150f, .35f);
    else if (k == 2)
      for (int i = 0; i < 760; i++) {
        float q = .115f * r.r(.8f, 1.2f);
        one(r.f(), r.f(), r.r(0, TAU), q, q * r.r(.25f, .33f), r.r(.40f, .92f), r.f(), i / 760.f);
      }
    else if (k == 3)
      for (int c = 0; c < 46; c++) {
        float t = r.r(0, TAU), q = .37f * powf(r.f(), .55f), x = .5f + cosf(t) * q, y = .5f + sinf(t) * q, R0 = r.r(.055f, .095f),
              up = .62f + .30f * (y - .3f), h = r.f();
        for (int i = 0; i < 70; i++) {
          float a = r.r(0, TAU), d = R0 * sqrtf(r.f()), k_ = r.r(.026f, .038f);
          one(x + cosf(a) * d, y + sinf(a) * d, r.r(0, TAU), k_, k_ * .36f, sat(up + .34f * sinf(a) * d / R0 + r.r(-.12f, .12f)), lerp(h, r.f(), .4f),
              c / 46.f);
        }
      }  // y runs up a crown, so its top is lit and its underside dark
    else
      for (int i = 0; i < 17; i++) {
        float q = r.r(.13f, .20f);
        one(r.r(.14f, .86f), r.r(.14f, .86f), r.r(0, TAU), q, q * r.r(.27f, .36f), r.r(.45f, .92f), r.f(), 1);
      }
    vec4 mean{0, 0, 0, 0};
    float cov = 0;
    for (vec4 &q : px) {
      mean.x += q.x * q.w;
      mean.y += q.y * q.w;
      mean.z += q.z * q.w;
      mean.w += q.w;
      cov += q.w > .5f;
    }
    mean = {mean.x / mean.w, mean.y / mean.w, mean.z / mean.w, 0};
    cov /= N * N;
    std::vector<vec4> a = px, b;
    for (vec4 &q : a) q = {q.x * q.w, q.y * q.w, q.z * q.w, q.w};
    for (int l = 0, n = N; n; l++, n /= 2) {  // smaller copies keep the same share of cover, so that trees do not thin out with distance
      if (l) {
        b.assign((size_t)n * n, vec4{0, 0, 0, 0});
        for (int y = 0; y < n; y++)
          for (int x = 0; x < n; x++)
            for (int e = 0; e < 4; e++) {
              const vec4 &q = a[(size_t)(y * 2 + (e >> 1)) * n * 2 + x * 2 + (e & 1)];
              vec4 &o = b[(size_t)y * n + x];
              o = {o.x + q.x * .25f, o.y + q.y * .25f, o.z + q.z * .25f, o.w + q.w * .25f};
            }
        a.swap(b);
      }
      float lo = .5f, hi = 6;
      for (int i = 0; i < 12 && l; i++) {
        float m = (lo + hi) * .5f, c = 0;
        for (auto &q : a) c += q.w * m > .5f;
        (c / (n * n) < cov ? lo : hi) = m;
      }
      float sc = l ? lo : 1;
      out.resize((size_t)n * n * 4);
      for (int i = 0; i < n * n; i++) {
        const vec4 &q = a[i];
        float w = q.w > 1e-3f ? 1 / q.w : 0;
        vec4 o = w > 0 ? vec4{q.x * w, q.y * w, q.z * w, q.w * sc} : mean;
        out[i * 4] = MB::b8(o.x);
        out[i * 4 + 1] = MB::b8(o.y);
        out[i * 4 + 2] = MB::b8(o.z);
        out[i * 4 + 3] = MB::b8(o.w);
      }
      glTexSubImage3D(GL_TEXTURE_2D_ARRAY, l, 0, 0, k, n, n, 1, GL_RGBA, GL_UNSIGNED_BYTE, out.data());
    }
  }
}

// Height of the mirror plane: the street, the raised park or the fountain pool, whichever water is closest in view.
float Renderer::mirrorPlane(vec3 eye, vec3 fwd) const {
  float best = 1e9f, y = 0;
  for (auto &q : pud) {
    bool pool = q.r < .1f;
    float r = pool ? 3.2f : q.r, dx = std::max(0.f, fabsf(q.x - eye.x) - r), dz = std::max(0.f, fabsf(q.z - eye.z) - r * q.sq), d = dx * dx + dz * dz;
    if ((q.x - eye.x) * fwd.x + (q.z - eye.z) * fwd.z < -r) d += 900;
    if (d < best) {
      best = d;
      y = pool ? .42f : fabsf(q.z) < 6 ? 0.f : .14f;
    }
  }
  return y;
}

// Screen rectangle, in mirror-texture pixels, that covers the skate block's visible puddles. Returns false when there are none within sight.
bool Renderer::mirrorRect(const mat4 &VP, vec3 eye, int *rc) const {
  float x0 = 1, y0 = 1, x1 = -1, y1 = -1;
  Cull cu(VP, true);
  for (auto &q : pud) {
    bool pool = q.r < .1f;
    float r = pool ? 3.4f : q.r * 1.1f, y = pool ? .42f : fabsf(q.z) < 6 ? 0.f : .14f, hz = pool ? r : r * q.sq;
    if (fabsf(q.x - eye.x) + fabsf(q.z - eye.z) > 95 || eye.y > 30 || cu.out({q.x, y, q.z}, {r, .05f, hz})) continue;
    for (int i = 0; i < 4; i++) {
      vec3 p{q.x + (i & 1 ? r : -r), y, q.z + (i & 2 ? hz : -hz)};
      float w = VP.m[3] * p.x + VP.m[7] * p.y + VP.m[11] * p.z + VP.m[15];
      if (w < .2f) {
        x0 = y0 = -1;
        x1 = y1 = 1;
        break;
      }
      vec3 c = xform(VP, p) / w;
      x0 = std::min(x0, c.x);
      x1 = std::max(x1, c.x);
      y0 = std::min(y0, c.y);
      y1 = std::max(y1, c.y);
    }
  }
  x0 = clampf(x0 - .06f, -1, 1);
  y0 = clampf(y0 - .10f, -1, 1);
  x1 = clampf(x1 + .06f, -1, 1);
  y1 = clampf(y1 + .10f, -1, 1);
  if (x1 <= x0 || y1 <= y0) return false;
  rc[0] = (int)((x0 * .5f + .5f) * refl.w);
  rc[1] = (int)((y0 * .5f + .5f) * refl.h);
  rc[2] = (int)((x1 - x0) * .5f * refl.w) + 1;
  rc[3] = (int)((y1 - y0) * .5f * refl.h) + 1;
  return true;
}

Target Renderer::makeTarget(int w, int h, GLenum fmt, bool dep) {
  Target t;
  t.w = w;
  t.h = h;
  glGenFramebuffers(1, &t.fb);
  glBindFramebuffer(GL_FRAMEBUFFER, t.fb);
  t.tex = makeTex(w, h, fmt, GL_RGBA, GL_FLOAT, nullptr);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.tex, 0);
  if (dep) {
    t.depth = makeTex(w, h, GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, false);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, t.depth, 0);
  }
  return t;
}

void Renderer::freeTarget(Target &t) {
  if (t.fb) {
    glDeleteFramebuffers(1, &t.fb);
    glDeleteTextures(1, &t.tex);
    if (t.depth) glDeleteTextures(1, &t.depth);
  }
  t = Target();
}

void Renderer::resize(int w, int h) {
  if (w == W && h == H) return;
  W = w;
  H = h;
  if (msFb) {
    glDeleteFramebuffers(1, &msFb);
    glDeleteRenderbuffers(1, &msCol);
    glDeleteTextures(1, &msDep);
  }
  glGenFramebuffers(1, &msFb);
  glBindFramebuffer(GL_FRAMEBUFFER, msFb);
  glGenRenderbuffers(1, &msCol);
  glBindRenderbuffer(GL_RENDERBUFFER, msCol);
  glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA16F, w, h);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msCol);
  glGenTextures(1, &msDep);
  glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, msDep);
  glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, 4, GL_DEPTH_COMPONENT32F, w, h, GL_TRUE);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D_MULTISAMPLE, msDep,
                         0);  // a texture, so the post passes can read depth without a resolve
  for (Target *t : {&hdr, &refl, &zT, &ssrT, &aoT, &aoB, &airT}) freeTarget(*t);
  for (auto &b : bloom) freeTarget(b);
  int hw = std::max(1, w / 2), hh = std::max(1, h / 2);
  hdr = makeTarget(w, h, GL_RGBA16F, false);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 5);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glGenerateMipmap(GL_TEXTURE_2D);
  airT = makeTarget(std::max(1, w / 2), std::max(1, h / 2), GL_R11F_G11F_B10F, false);
  if (!eyeT.fb) eyeT = makeTarget(1, 1, GL_RGBA16F, false), lastHour = -9;
  refl = makeTarget(hw, hh, GL_RGBA16F, true);
  zT = makeTarget(hw, hh, GL_R32F, false);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  ssrT = makeTarget(hw, hh, GL_RGBA16F, false);
  aoT = makeTarget(hw, hh, GL_RG16F, false);
  aoB = makeTarget(hw, hh, GL_RG8, false);
  int bw = w / 2, bh = h / 2;
  for (auto &b : bloom) {
    bw = std::max(1, bw / 2);
    bh = std::max(1, bh / 2);
    b = makeTarget(bw, bh, GL_R11F_G11F_B10F, false);
  }
}

void Renderer::common(Prog &p, vec3 cam, float w, float h) {
  p.use();
  p.v3("uCam", cam);
  p.v2("uRes", w, h);
}

void Renderer::full(Target &t) {
  glBindFramebuffer(GL_FRAMEBUFFER, t.fb);
  glViewport(0, 0, t.w, t.h);
  glBindVertexArray(emptyVao);
}
