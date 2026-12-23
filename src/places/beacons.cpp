// GRIDLOCK '02 - columns of light and painted signs
#include "places/beacons.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/math.h"
#include "render/mesh.h"
#include "render/view.h"
#include "render/paint.h"
#include "game/snapshot.h"
#include "render/fx.h"

void Beacons::draw(MB &b, const View &v, float t) const {
  for (auto &q : list) {
    float d = len(q.p - v.eye);
    if (d > 420) continue;
    float beat = .5f + .5f * sinf(t * 3.4f),
          k = sat((d - 1.5f) * .4f) * sat((len(flat(q.p - v.eye)) - q.r * 1.2f - 1) * .4f) *
              lerp(.14f, 1.f, smooth(q.r * .6f, q.r + 3.5f, len(q.p - hero.p)));  // never in the lens, and only a hint of it around whoever stands in it

    if (d < 118) {
      float H = 5.5f + q.r;
      for (int i = 0; i < 9; i++) {
        float a = TAU * i / 9 + t * .5f;
        vec3 o{cosf(a) * q.r * .8f, 0, sinf(a) * q.r * .8f};
        Particle p{
            q.p + o + vec3{0, H * .5f - .15f, 0}, {0, H * 25, 0}, 1, 1, .10f + q.r * .30f, .1f, q.col * (.75f * k), .18f + .05f * beat, Fx::SPARK, 0, 0, TAG};
        p.s1 = p.s0;
        fx.ps.push_back(p);
      }
    }
    if (d < 160) {
      b.X = mTrans(q.p + vec3{0, .035f, 0});
      b.st = S(q.col, M_GLOW, .5f, .55f + .25f * beat);
      const int N = d < 50 ? 32 : 16;
      float r0 = q.r, r1 = q.r + .09f + .02f * q.r;
      for (int i = 0; i < N; i++) {
        float a = TAU * i / N, c = TAU * (i + 1) / N;
        b.quad({cosf(c) * r0, 0, sinf(c) * r0}, {cosf(c) * r1, 0, sinf(c) * r1}, {cosf(a) * r1, 0, sinf(a) * r1}, {cosf(a) * r0, 0, sinf(a) * r0});
      }
    }
    if (q.arrow) {
      float s = std::max(.34f, d * .011f);
      b.X = mTrans(q.p + vec3{0, 2.6f + s * 2 + .16f * sinf(t * 3), 0}) * mYaw(t * 1.6f);
      b.st = S(q.col, M_GLOW, .5f, .75f);
      for (int i = 0; i < 4; i++) {
        float a = TAU * i / 4, c = TAU * (i + 1) / 4;
        vec3 A{cosf(a) * s, s * .5f, sinf(a) * s}, C{cosf(c) * s, s * .5f, sinf(c) * s};
        uint32_t n = b.vert({0, -s, 0}, norm(A + C), {0, 0});
        b.vert(A, norm(A + C), {0, 0});
        b.vert(C, norm(A + C), {0, 0});
        b.tri(n, n + 1, n + 2);
        uint32_t m = b.vert({0, s * .5f, 0}, {0, 1, 0}, {0, 0});
        b.vert(C, {0, 1, 0}, {0, 0});
        b.vert(A, {0, 1, 0}, {0, 0});
        b.tri(m, m + 1, m + 2);
      }
    }
  }
  b.X = mat4();
}

// ---- painted signs of our own -----------------------------------------------
void paintPlaces() {
  tSpraySign = gAtlas.add(512, 112, [](Paint &p) {
    p.all(0x14233a);
    for (int i = 0; i < 9; i++) p.disc(i % 3 == 0 ? 0xe8467c : i % 3 == 1 ? 0x2fb8a6 : 0xf5b52a, 24 + i * 58.f, i & 1 ? 26 : 88, 20 + i % 4 * 5.f, -1, .55f);
    p.text("NO QUESTIONS", F_FUTURA, 60, 256, 68, 0xfdf6e0, 480, 0, 0x14233a, 9);
    p.text("AUTO PAINT  *  IN & OUT  *  CASH", F_HELV, 21, 256, 24, 0xf5b52a, 480, 0, 0x14233a, 6);
  });
  tSurplus = gAtlas.add(384, 96, [](Paint &p) {
    p.all(0x3d4a2c);
    p.frame(0xe8dfb8, 5, 3);
    p.text("SAL'S SURPLUS", F_IMPACT, 46, 192, 60, 0xe8dfb8, 350);
    p.text("FELL OFF AN ARMY", F_HELV, 19, 192, 22, 0xe0b84a, 350);
  });
  tTapeLabel = gAtlas.add(128, 48, [](Paint &p) {
    p.all(0xf6f1df);
    p.fill(0xe8467c, 0, 36, 128, 12);
    p.text("SK8 '02", F_MARK, 28, 64, 18, 0x1c2a6a, 118);
  });
  tWanted = gAtlas.add(256, 320, [](Paint &p) {
    p.all(0x2f4a3a);
    p.frame(0x9a7a4a, 7, 14);
    p.text("LORRAINE'S", F_MARK, 34, 128, 282, 0xf6f1df, 220);
    p.text("ADOPTION LIST", F_MARK, 26, 128, 250, 0xf5b52a, 220);
    static const char *l[] = {"a sporty one",          "a long one",      "a loud one",         "something with a siren",
                              "two wheels, big heart", "a van. any van.", "a bus (long story)", "a truck. with a hat."};
    for (int i = 0; i < 8; i++) p.text(l[i], F_MARK, 20, 34, 214 - i * 25.f, 0xe8e6da, 200, -1);
  });
  tMotors = gAtlas.add(192, 256, [](Paint &p) {
    p.all(0xf5c22a);
    p.frame(0x141414, 6, 7);
    p.text("MURRAY'S", F_IMPACT, 40, 96, 206, 0x141414, 164);
    p.text("MOTORS", F_IMPACT, 40, 96, 162, 0x141414, 164);
    p.fill(0xb3141b, 18, 142, 156, 6);
    p.text("ONE OWNER.", F_HELV, 19, 96, 112, 0x141414, 160);
    p.text("SEVERAL NAMES.", F_HELV, 19, 96, 88, 0x141414, 160);
    p.text("no refunds, no returns,", F_MARK, 15, 96, 50, 0xb3141b, 166);
    p.text("no eye contact", F_MARK, 15, 96, 30, 0xb3141b, 166);
  });
  tLottSign = gAtlas.add(320, 128, [](Paint &p) {
    p.all(0xf5c518);
    p.frame(0x141414, 6, 6);
    p.text("LOTT PARKING", F_IMPACT, 52, 160, 84, 0x141414, 296);
    p.text("WE PUT THE LOT IN LOTT", F_HELV, 18, 160, 34, 0xb3141b, 296);
  });
}
