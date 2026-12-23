// GRIDLOCK '02 - the noises of things that break: walls, concrete, planks, sheet metal, a tree that comes down, fuel running out
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "audio/synth.h"
#include "audio/noises.h"

std::vector<Wave> Noises::breakage(int kind) {
  std::vector<Wave> out;
  auto add = [&](Wave w, float pk) {
    level(w, pk);
    out.push_back(std::move(w));
  };
  // lumps that fall on the pavement one after the other, more and smaller ones towards the end
  auto fall = [&](Wave &w, float from, float T, int n, float low, float high, float amp) {
    for (int i = 0; i < n; i++) {
      const float u = powf(r.f(), 1.5f), t = from + T * u, f = lerp(low, high, r.f() * (.3f + .7f * u)), a = amp * (1 - .75f * u) * r.r(.3f, 1);
      burst(w, t, f, 1.6f, r.r(45, 110), a, .0006f);
      mode(w, t, f * .42f, r.r(50, 90), a * .6f);
    }
  };
  switch (kind) {
    case SX_BREAK_BRICK:
      for (int v = 0; v < 3; v++) {
        Wave w = len(1.7f);
        mode(w, 0, 84 + v * 9, 20, 1);
        burst(w, 0, 640 + v * 90, .6f, 26, 1.1f, .0008f);
        burst(w, 0, 2300, .6f, 55, .6f, .0004f);
        fall(w, .03f, .35f, 16, 420, 1500, .7f);
        fall(w, .25f, 1.2f, 34, 700, 2900, .34f);
        roar(w, .02f, 1500, 380, 5, 4.5f, .22f, .5f);
        drive(w, 1.4f);
        room(w, .12f);
        add(w, .9f);
      }
      break;
    case SX_BREAK_STONE:
      for (int v = 0; v < 3; v++) {
        Wave w = len(2.0f);
        mode(w, 0, 58 + v * 6, 14, 1.2f);
        mode(w, 0, 103 + v * 9, 22, .8f);
        burst(w, 0, 420, .5f, 20, 1.2f, .001f);
        burst(w, .004f, 1700, .7f, 60, .8f, .0003f);
        fall(w, .05f, .5f, 14, 190, 700, .9f);
        fall(w, .3f, 1.5f, 40, 480, 2200, .33f);
        roar(w, .02f, 900, 220, 5, 3.4f, .30f, .6f);
        drive(w, 1.5f);
        room(w, .14f);
        add(w, .95f);
      }
      break;
    case SX_BREAK_WOOD:
      for (int v = 0; v < 4; v++) {
        Wave w = len(.8f);
        for (int i = 0; i < 5 + v; i++) {
          const float t = i ? r.r(.004f, .16f) : 0, f = r.r(700, 1900);
          burst(w, t, f, 3.5f, r.r(60, 120), i ? r.r(.3f, .8f) : 1.1f, .0002f);
          mode(w, t, f * .31f, r.r(40, 70), .5f);
        }
        burst(w, 0, 3800, .6f, 90, .7f, .0002f);
        mode(w, 0, 150 + v * 22, 26, .8f);
        fall(w, .14f, .5f, 9, 500, 1600, .25f);
        drive(w, 1.6f);
        add(w, .85f);
      }
      break;
    case SX_BREAK_METAL:
      for (int v = 0; v < 3; v++) {
        Wave w = len(1.1f);
        const float f = 190 + v * 57;
        static const float q[] = {1, 1.52f, 2.31f, 3.18f, 4.07f, 5.61f};
        for (int i = 0; i < 6; i++) mode(w, 0, f * q[i], 7 + i * 3.5f, .7f / (1 + i * .5f));
        burst(w, 0, 1400, .6f, 50, 1, .0004f);
        crumple(w, .004f, .22f, 12, .6f, 1.1f);
        clatter(w, .2f, .25f, 1.1f + v * .12f, 5);
        drive(w, 1.3f);
        add(w, .8f);
      }
      break;
    case SX_TIMBER:  // fibres tear one by one, then all of them; the crown rushes through the air and lands
      for (int v = 0; v < 2; v++) {
        Wave w = len(3.4f);
        for (int i = 0; i < 26; i++) {
          const float u = r.f(), t = 1.1f * powf(u, .6f), f = r.r(300, 1500) * (1 - .4f * u);
          burst(w, t, f, 4, r.r(45, 130), .25f + .8f * u * r.f(), .0002f);
          mode(w, t, f * .3f, 40, .4f * u);
        }
        burst(w, 1.12f, 900, .6f, 14, 1.2f, .001f);
        whoosh(w, .9f, 1.5f, 500, 2400, .5f);
        mode(w, 2.35f, 52 + v * 5, 9, 1.4f);
        burst(w, 2.35f, 380, .5f, 12, 1.1f, .002f);
        burst(w, 2.35f, 3000, .5f, 5, .5f, .01f);
        fall(w, 2.4f, .7f, 14, 500, 1800, .25f);
        drive(w, 1.4f);
        room(w, .12f);
        add(w, .95f);
      }
      break;
    case SX_LEAK: {  // a jet of petrol that has caught fire
      Wave w = len(1.4f);
      Svf a, b;
      a.set(2600, .8f), b.set(260, .7f);
      float g = 0;
      for (size_t i = 0; i < w.size(); i++) {
        const float t = i / SR, u = (float)i / w.size();
        if (i % 300 == 0) g = r.r(.5f, 1);
        w[i] = (a.bp(nz()) * .7f + b.bp(nz()) * 1.6f * g) * smooth(0, .05f, t) * smooth(1, .75f, u);
      }
      add(w, .5f);
      break;
    }
    default:
      break;
  }
  return out;
}
