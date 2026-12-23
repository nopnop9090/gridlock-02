// GRIDLOCK '02 - the renderer: light and weather of this moment

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "platform/gl.h"
#include "core/math.h"
#include "core/keys.h"
#include "render/program.h"
#include "render/view.h"
#include "render/sky.h"
#include "render/renderer.h"

// ---- light and weather of this moment ---------------------------------------
float Renderer::byHour(const float (*k)[2], int n, float h) {
  for (int i = 1; i < n; i++)
    if (h < k[i][0]) return lerp(k[i - 1][1], k[i][1], (h - k[i - 1][0]) / (k[i][0] - k[i - 1][0]));
  return k[n - 1][1];
}

void Renderer::environment() {
  const float hr = fmodf(gEnv.hour + 48, 24.f), rain = sat(gEnv.rain), fog = sat(gEnv.fog), nt = gEnv.night(), grey = sat(rain * 1.4f);
  vec3 s = Env::orb(hr, 15), mo = Env::orb(hr + 11, -8), c[PA_N];
  float e = asinf(s.y) * 180 / PI, ex;
  const int NK = (int)(sizeof SKY / sizeof *SKY);
  int k = 1;
  while (k + 1 < NK && SKY[k].e < e) k++;
  float t = sat((e - SKY[k - 1].e) / (SKY[k].e - SKY[k - 1].e));
  for (int i = 0; i < PA_N; i++) c[i] = lerp(SKY[k - 1].c[i], SKY[k].c[i], t);
  ex = lerp(SKY[k - 1].exp, SKY[k].exp, t);
  auto lum = [](vec3 v) { return v.x * .25f + v.y * .66f + v.z * .09f; };
  float L = lum(c[PA_HOR2]) * .8f + lum(c[PA_ZEN]) * .3f;
  vec3 g = lerp(vec3{.93f, 1, 1.09f} * L, vec3{.082f, .067f, .060f}, nt);
  for (int i : {PA_HOR, PA_HOR2}) c[i] = lerp(c[i], g, grey * .92f);
  for (int i : {PA_MID, PA_MID2}) c[i] = lerp(c[i], g * .82f, grey * .92f);
  c[PA_ZEN] = lerp(c[PA_ZEN], g * .62f, grey * .92f);
  for (int i : {PA_HAZE, PA_HAZE2}) c[i] = lerp(c[i], g * .86f, std::max(grey * .92f, fog));
  for (int i : {PA_GLOW, PA_SIDE, PA_BACK, PA_RIM})
    c[i] *= 1 - .93f * grey;  // an overcast flattens everything towards grey; at night it throws the light of the city back
  c[PA_CLOUD] = lerp(c[PA_CLOUD], g * .86f, grey);
  c[PA_CLOUD2] = lerp(c[PA_CLOUD2], g * .50f, grey);
  c[PA_UP] = lerp(c[PA_UP], lerp(vec3{.95f, 1, 1.05f} * (lum(c[PA_UP]) * .80f), vec3{.112f, .098f, .094f}, nt), grey);
  c[PA_DOWN] = lerp(c[PA_DOWN], vec3{1, 1, 1} * (lum(c[PA_DOWN]) * lerp(.75f, 1.2f, nt)), grey);
  ex *= 1 + .20f * grey;
  const float dk = sat(gEnv.dark);
  if (dk > 0) {  // zombie time: the glow of the city is gone. Rust along the horizon where the moon hangs, a sick green everywhere else
    static const vec3 DOOM[PA_N] = {{.105f, .034f, .018f},  {.030f, .040f, .022f},  {.034f, .017f, .014f},  {.013f, .021f, .014f}, {.0035f, .0062f, .0052f},
                                    {0, 0, 0},              {.090f, .036f, .020f},  {.028f, .038f, .021f},  {.066f, .092f, .068f}, {.040f, .046f, .034f},
                                    {0, 0, 0},              {0, 0, 0},              {.044f, .026f, .019f},  {.009f, .013f, .010f}, {.02f, .004f, .002f},
                                    {0, 0, 0}};
    for (int i = 0; i < PA_N; i++) c[i] = lerp(c[i], DOOM[i], dk * smooth(3, -9, e));
  }
  bool moon = e < -2.5f;
  float mi = smooth(-3, -10, e) * smooth(.02f, .2f, mo.y) * (1 - .9f * grey);
  sun = moon ? mo : s;
  sunCol = moon ? vec3{.105f, .14f, .22f} * mi : c[PA_SUN] * (smooth(-1.5f, 2.f, e) * (1 - .97f * grey) * (1 - .7f * fog));
  if (moon) sunCol = lerp(sunCol, vec3{.150f, .118f, .078f} * mi, dk);
  exposure = ex;
  static const float HM[][2] = {{0, .30f},  {2, .13f},     {4.5f, .06f},  {6.5f, .30f},  {8, .28f}, {10, .16f},
                                {15, .18f}, {17.1f, .34f}, {19.5f, .60f}, {21.5f, .62f}, {24, .30f}},
                     OF[][2] = {{0, .17f},  {3, .10f},  {5.5f, .12f}, {8, .55f}, {16, .55f},
                                {18, .72f}, {20, .52f}, {22, .30f},   {24, .17f}};  // share of windows lit through the day: homes, offices
  for (int i = 0; i < PA_SUN; i++) fr.pal[i] = {c[i].x, c[i].y, c[i].z, 0};
  vec3 d = c[PA_SUN] * 8.f * smooth(-3, 0, e);
  fr.pal[15] = {d.x, d.y, d.z, 0};
  float day = lum(c[PA_UP]) / .70f, gain = .94f / ex * lerp(1, 1.2f, nt);
  fr.pal[16] = {.16f * day + .012f, .145f * day + .008f, .135f * day + .005f, day};
  fr.pal[17] = {.62f * gain, .36f * gain, .155f * gain, hr};
  fr.sunT = {sun.x, sun.y, sun.z, gTime};
  fr.sunC = {sunCol.x, sunCol.y, sunCol.z, ex};
  fr.sky = {s.x, s.y, s.z, smooth(-5, -14, e) * (1 - grey)};
  fr.moon = {mo.x, mo.y, mo.z, smooth(-1, -9, e) * smooth(-.01f, .06f, mo.y) * (1 - .97f * grey)};
  fr.envA = {nt, sat(gEnv.wet), rain, byHour(HM, 11, hr)};
  fr.envB = {byHour(OF, 9, hr), gain, grey, (float)std::min<int>(16, (int)pud.size())};
  fr.fog = {.00017f + .00005f * smooth(35, 8, fabsf(e)) + .0010f * rain * rain + .009f * fog * fog, 200,
            .05f + .05f * smooth(45, 10, fabsf(e)) + .15f * rain + .3f * fog, sat(.35f * rain + fog)};
  fr.fog.x += .0011f * dk;
  fr.fog.z += (.10f + .16f * gEnv.dread) * dk;
  fr.doom = {dk, sat(gEnv.dread), sat(gEnv.glitch), sat(gEnv.crawl)};
  fr.sign = nameInAtlas;
  for (int i = 0; i < 16; i++) fr.pud[i] = i < (int)pud.size() ? vec4{pud[i].x, pud[i].z, pud[i].r, pud[i].sq} : vec4{};
  for (int i = 0; i < 8; i++) fr.rip[i] = rip[i];
}

// Lights go into a texture, and each 7 m cell of a grid around the camera lists the ones that reach it.
void Renderer::gridLights(vec3 eye) {
  const float R = CELL * GRID * .5f;
  float x0 = floorf(eye.x / CELL) * CELL - R, z0 = floorf(eye.z / CELL) * CELL - R;
  struct Q {
    float k;
    int i;
  };
  static std::vector<Q> ord;
  ord.clear();
  for (int i = 0; i < (int)lights.size(); i++) {
    Light &l = lights[i];
    float d = len(vec3{l.p.x - eye.x, 0, l.p.z - eye.z}), f = 1 - smooth(R * .72f, R * .93f, d);
    if (f <= 0 || l.r <= 0) continue;
    l.c *= f;
    ord.push_back({d / l.r, i});
  }
  if (ord.size() > (size_t)LMAX) {
    std::nth_element(ord.begin(), ord.begin() + LMAX, ord.end(), [](const Q &a, const Q &b) { return a.k < b.k; });
    ord.resize(LMAX);
  }
  fr.grid = {x0, z0, 1 / CELL, (float)ord.size()};
  if (ord.empty()) return;
  static std::vector<vec4> dat;
  dat.assign((size_t)LMAX * 3, vec4{});
  struct Slot {
    float k;
    uint16_t i;
  };
  static std::vector<Slot> cell;
  static std::vector<uint8_t> cnt;
  cell.resize((size_t)GRID * GRID * 16);
  cnt.assign((size_t)GRID * GRID, 0);
  for (int n = 0; n < (int)ord.size(); n++) {
    const Light &l = lights[ord[n].i];
    bool spot = l.cone > 0;
    vec3 dir = spot ? norm(l.d) : vec3{0, -1, 0};
    vec3 c = l.c * fr.envB.y;
    dat[n * 3] = {l.p.x, l.p.y, l.p.z, 1 / (l.r * l.r)};
    dat[n * 3 + 1] = {c.x, c.y, c.z, spot ? l.cone : 0};
    dat[n * 3 + 2] = {dir.x, dir.y, dir.z, spot && fabsf(dir.y) < .3f ? 1.f : 0.f};
    float pw = c.x + c.y + c.z, sn = spot ? sqrtf(std::max(0.f, 1 - l.cone * l.cone)) : 0, fl = sqrtf(dir.x * dir.x + dir.z * dir.z);
    int a0 = std::max(0, (int)((l.p.x - l.r - x0) / CELL)), a1 = std::min(GRID - 1, (int)((l.p.x + l.r - x0) / CELL)),
        b0 = std::max(0, (int)((l.p.z - l.r - z0) / CELL)), b1 = std::min(GRID - 1, (int)((l.p.z + l.r - z0) / CELL));
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++) {
        float cx = x0 + (a + .5f) * CELL - l.p.x, cz = z0 + (b + .5f) * CELL - l.p.z, d = sqrtf(cx * cx + cz * cz), m = CELL * .71f;
        if (d > l.r + m) continue;
        if (spot && fl > .6f && d > m) {
          float along = (cx * dir.x + cz * dir.z) / fl, off = fabsf(cx * dir.z - cz * dir.x) / fl;
          if (along < -m || (off - m) * l.cone > (along + m) * sn * 1.05f) continue;
        }  // cells beside a headlight's cone
        float q = std::max(0.f, d - m) / l.r, k = pw * (1 - q * q) / (1 + 7 * q * q);
        int ci = b * GRID + a;
        Slot *s = &cell[(size_t)ci * 16];
        int nn = cnt[ci];
        if (nn == 16) {
          if (s[15].k >= k) continue;
          nn = 15;
        }
        int at = nn;
        while (at > 0 && s[at - 1].k < k) {
          s[at] = s[at - 1];
          at--;
        }
        s[at] = {k, (uint16_t)(n + 1)};
        cnt[ci] = (uint8_t)(nn + 1);
      }
  }
  static std::vector<uint16_t> ix;
  ix.assign((size_t)GRID * GRID * 16, 0);
  for (int i = 0; i < GRID * GRID; i++)
    for (int j = 0; j < cnt[i]; j++) ix[(size_t)i * 16 + j] = cell[(size_t)i * 16 + j].i;
  tex(TU_LDAT, GL_TEXTURE_2D, lDat);
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 3, (GLsizei)ord.size(), GL_RGBA, GL_FLOAT, dat.data());
  tex(TU_LIDX, GL_TEXTURE_2D, lIdx);
  glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GRID * 4, GRID, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT, ix.data());
}

// Picks the twenty lights that glow most in the air in front of the camera.
void Renderer::airLights(vec3 eye, vec3 fwd) {
  struct Q {
    float k;
    int i;
  };
  static std::vector<Q> o;
  o.clear();
  air_.clear();
  for (int i = 0; i < (int)lights.size(); i++) {
    const Light &l = lights[i];
    vec3 e = l.p - eye;
    float d = len(e), a = dot(e, fwd);
    if (a < -l.r * .5f || d > 260) continue;
    o.push_back({(l.c.x + l.c.y + l.c.z) * smooth(260, 150, d) * (a > d * .5f ? 1.f : .45f) / (d + 6), i});
  }
  size_t n = std::min<size_t>(o.size(), 15);
  std::partial_sort(o.begin(), o.begin() + n, o.end(), [](const Q &a, const Q &b) { return a.k > b.k; });
  const float last = o.size() > n && n ? o[n - 1].k : 0;
  for (size_t i = 0; i < n; i++) {
    const Light &l = lights[o[i].i];
    vec3 c = l.c * (fr.envB.y * smooth(260, 150, len(l.p - eye)) * (last > 0 ? sat((o[i].k - last) / (last * .5f + 1e-6f)) : 1) *
                    (l.cone > .5f ? .55f
                     : l.r > 24   ? .25f
                                  : sat(l.r * .09f - .15f))),
         d = l.cone > .5f ? norm(l.d) : vec3{0, 0, 0};
    air_.push_back({l.p.x, l.p.y, l.p.z, l.cone > .5f ? l.cone : 0});
    air_.push_back({c.x, c.y, c.z, 0});
    air_.push_back({d.x, d.y, d.z, 0});
  }  // the weakest fade out, so that none pops
}
