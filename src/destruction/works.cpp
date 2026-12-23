// GRIDLOCK '02 - barricades, crates, sandbags, checkpoints, fuel
#include "works.h"

#include <algorithm>
#include <cmath>

#include "../audio/synth.h"
#include "../core/keys.h"
#include "../game/snapshot.h"
#include "../map/layout.h"
#include "../map/roads.h"
#include "../night/night.h"
#include "../physics/debris.h"
#include "../render/fx.h"
#include "../render/paint.h"
#include "../render/renderer.h"
#include "../render/renderer_frame.h"
#include "../render/view.h"
#include "../vehicles/garage.h"
#include "../weapons/blast.h"
#include "../world/kit.h"
#include "../world/world.h"
#include "../zombies/zombies.h"
#include "damage.h"
#include "rubble.h"

// half sizes, what it takes, what it is made of, whether one can walk into it, whether one can look through it
const Works::Kind Works::KIND[PT_N] = {
    {{1.05f, .085f, .022f}, 3.2f, STU_WOOD, true, true},    // PLANK, along x
    {{.62f, .085f, .022f}, 2.6f, STU_WOOD, true, true},     // BOARD
    {{.055f, .62f, .055f}, 6, STU_WOOD, true, true},        // POST
    {{.50f, .085f, .022f}, 1.5f, STU_WOOD, false, true},    // HALF of a plank
    {{.42f, .42f, .42f}, 5.5f, STU_WOOD, true, false},      // CRATE
    {{.30f, .24f, .22f}, 2.5f, STU_WOOD, true, false},      // BOX of ammunition
    {{.31f, .085f, .17f}, 9, STU_SAND, true, false},        // BAG
    {{.40f, .42f, .30f}, 26, STU_STONE, true, false},       // JERSEY, one slice of a barrier
    {{1.2f, 1.05f, .03f}, 9, STU_METAL, true, true},        // MESH, a field of chain link in its frame
    {{.035f, 1.25f, .035f}, 9, STU_METAL, true, true},      // POLE
    {{1.75f, .32f, 1.60f}, 5, STU_CLOTH, false, true},      // CANVAS roof
    {{1.70f, .80f, .02f}, 4, STU_CLOTH, true, true},        // FLAP, a side wall
    {{.075f, 1.9f, .075f}, 14, STU_WOOD, true, true},       // LEG
    {{1.25f, .06f, 1.25f}, 18, STU_WOOD, true, false},      // DECK
    {{1.25f, .30f, .03f}, 4, STU_WOOD, true, true},         // RAIL
    {{1.45f, .10f, 1.45f}, 9, STU_METAL, false, true},      // ROOF
    {{.20f, .22f, .20f}, 1, STU_GLASS, false, true},        // LIGHT
    {{.29f, .44f, .29f}, 1.6f, STU_METAL, true, false},     // BARREL
    {{.16f, .34f, .16f}, 1.4f, STU_METAL, false, false},    // BOTTLE
    {{.75f, .85f, .40f}, 12, STU_METAL, true, true},        // CAGE
    {{1.05f, 1.05f, 1.12f}, 90, STU_METAL, true, false},    // CAB of an army truck
    {{2.05f, .42f, 1.18f}, 120, STU_METAL, true, false},    // BED
    {{2.00f, .75f, 1.16f}, 7, STU_CLOTH, true, true},       // TARP over it
    {{.50f, .50f, .18f}, 40, STU_METAL, true, false},       // WHEEL
    {{1.75f, 1.05f, 1.02f}, 110, STU_METAL, true, false},   // VAN, the box of an ambulance
    {{1.05f, .78f, .95f}, 90, STU_METAL, true, false},      // VANCAB
    {{.60f, .40f, .015f}, 2, STU_WOOD, false, true}};       // SIGN

namespace {
vec4 aStop, aFuel, aGas, aArmy, aCross, aSay;
float h11_(int i) { return fmodf(sinf(i * 12.9f + 1.3f) * 437.5f + 500, 1.f); }
const unsigned OLIVE = 0x4c5038, KHAKI = 0x7d7655, PINE = 0xb58f5f;
}  // namespace

void Works::paint() {
  aStop = gAtlas.add(256, 170, [](Paint &p) {
    p.all(0xe8e4d8);
    p.frame(0xa81c18, 8, 10);
    p.text("QUARANTINE", F_COND, 44, p.w * .5f, 112, 0xa81c18, 220);
    p.text("NO ENTRY  -  NO EXIT", F_COND, 24, p.w * .5f, 72, 0x181818, 216);
    p.text("DO NOT SAY ITS NAME", F_COND, 18, p.w * .5f, 38, 0x181818, 216);
  });
  aFuel = gAtlas.add(256, 64, [](Paint &p) { p.text("FLAMMABLE", F_COND, 44, p.w * .5f, 18, 0xf0e8d8, 240); });
  aGas = gAtlas.add(256, 96, [](Paint &p) {
    p.all(0xe8e4d8);
    p.frame(0x1a4a8a, 5, 6);
    p.text("PROPANE", F_COND, 42, p.w * .5f, 44, 0x1a4a8a, 226);
    p.text("NO SMOKING. REALLY.", F_COND, 18, p.w * .5f, 18, 0xa81c18, 226);
  });
  aArmy = gAtlas.add(192, 96, [](Paint &p) {
    p.text("U.S. ARMY", F_COND, 38, p.w * .5f, 50, 0x16180f, 180);
    p.text("NG 1022", F_COND, 24, p.w * .5f, 16, 0x16180f, 180);
  });
  aCross = gAtlas.add(320, 96, [](Paint &p) {
    p.fill(0xc8281e, 0, 0, p.w, 14);
    p.text("AMBULANCE", F_COND, 52, p.w * .5f, 34, 0xc8281e, 300);
  });
  aSay = gAtlas.add(224, 96, [](Paint &p) { p.text("IT IS CLOSER", F_MARK, 34, p.w * .5f, 48, 0x181010, 214, 0, 0, 0, .05f), p.text("THAN YESTERDAY", F_MARK, 26, p.w * .5f, 16, 0x181010, 214, 0, 0, 0, .03f); });
}

void Works::init() {
  part.reserve(CAP);
  auto make = [&](int k, auto &&fn) {
    Mesh m;
    MB o(&m);
    fn(o, KIND[k].half);
    mesh[k].upload(m);
  };
  auto wood = [](unsigned c, float k = 1) { return S(rgb(c) * k, M_WOOD, .85f); };
  auto metal = [](unsigned c, float bare = .1f) { return S(c, M_METAL, .5f, 0, bare); };
  auto plank = [&](MB &o, vec3 h) {
    o.st = wood(PINE);
    o.box({0, 0, 0}, h);
    o.st = metal(0x3a3a3c, .6f);
    for (float x : {-h.x + .12f, h.x - .12f})
      for (float y : {-.035f, .035f}) o.cyl({x, y, h.z}, {x, y, h.z + .005f}, .009f, .009f, 6);
  };
  make(PT_PLANK, plank);
  make(PT_BOARD, plank);
  make(PT_HALF, [&](MB &o, vec3 h) {
    o.st = wood(PINE);
    o.box({-.1f, 0, 0}, {h.x - .1f, h.y, h.z}, 2);
    o.st = wood(0xd8b88a);
    for (int i = 0; i < 6; i++) {  // the torn end
      const float y = -h.y + (i + .5f) * h.y / 3, l = .05f + .16f * h11_(i);
      o.cyl({h.x - .2f, y, 0}, {h.x - .2f + l, y + .01f, .01f}, .018f, .002f, 4, false);
    }
  });
  make(PT_POST, [&](MB &o, vec3 h) { o.st = wood(PINE, .85f), o.box({0, 0, 0}, h); });
  make(PT_LEG, [&](MB &o, vec3 h) { o.st = wood(PINE, .8f), o.box({0, 0, 0}, h); });
  make(PT_CRATE, [&](MB &o, vec3 h) {
    o.st = wood(PINE, .82f);
    o.box({0, 0, 0}, h * .955f);
    o.st = wood(PINE, 1.02f);
    for (int s = -1; s <= 1; s += 2)
      for (int t = -1; t <= 1; t += 2) {
        o.box({s * h.x * .9f, 0, t * h.z * .9f}, {h.x * .1f, h.y, h.z * .1f});
        o.box({0, s * h.y * .9f, t * h.z * .9f}, {h.x * .8f, h.y * .1f, h.z * .1f});
        o.box({s * h.x * .9f, t * h.y * .9f, 0}, {h.x * .1f, h.y * .1f, h.z * .8f});
      }
    for (int s = -1; s <= 1; s += 2) {  // a brace across two sides
      const float z = s * h.z * .975f, a = h.x * .78f, w = .05f;
      o.quad({-a * s, -a, z}, {(-a + w * 2) * s, -a, z}, {a * s, a, z}, {(a - w * 2) * s, a, z});
    }
  });
  make(PT_BOX, [&](MB &o, vec3 h) {
    o.st = wood(OLIVE, 1.2f);
    o.box({0, 0, 0}, h);
    o.st = wood(OLIVE, .9f);
    for (float x : {-h.x * .7f, h.x * .7f}) o.box({x, 0, 0}, {.03f, h.y + .012f, h.z + .012f});
    o.st = metal(0x4a4a44, .5f);
    o.box({0, h.y * .3f, h.z + .01f}, {.05f, .02f, .01f});
  });
  make(PT_BAG, [&](MB &o, vec3 h) {
    const vec3 c = rgb(0xa08e68);
    Ring q[7];
    for (int i = 0; i < 7; i++) {
      const float u = i / 6.f * 2 - 1, k = powf(std::max(0.f, 1 - powf(fabsf(u), 3.5f)), .5f) * .85f + .15f, w = (i & 1 ? 1.f : .95f);
      q[i] = {{u * h.x, -h.y * .12f * (1 - k), 0}, {0, h.y * k * w, 0}, {0, 0, h.z * k * w}, c * (i == 0 || i == 6 ? .8f : 1.f), M_CLOTH, .95f};
    }
    o.loft(q, 7, 10, true, .72f);
  });
  make(PT_JERSEY, [&](MB &o, vec3 h) {
    o.st = S(0xb4aea2, M_STONE, .9f, 0, 1);
    const vec2 pr[] = {{.30f, -h.y}, {.30f, -h.y + .08f}, {.13f, -h.y + .34f}, {.09f, h.y}};
    for (float s : {-1.f, 1.f})
      for (int i = 0; i < 3; i++) o.quad({-h.x * s, pr[i].y, pr[i].x * s}, {h.x * s, pr[i].y, pr[i].x * s}, {h.x * s, pr[i + 1].y, pr[i + 1].x * s}, {-h.x * s, pr[i + 1].y, pr[i + 1].x * s});
    o.quad({-h.x, h.y, .09f}, {h.x, h.y, .09f}, {h.x, h.y, -.09f}, {-h.x, h.y, -.09f});
    for (float s : {-1.f, 1.f})
      for (int i = 0; i < 3; i++) o.quad({h.x * s, pr[i].y, pr[i].x * s}, {h.x * s, pr[i].y, -pr[i].x * s}, {h.x * s, pr[i + 1].y, -pr[i + 1].x * s}, {h.x * s, pr[i + 1].y, pr[i + 1].x * s});
  });
  make(PT_MESH, [&](MB &o, vec3 h) {
    o.st = metal(0x9a9ea0, .6f);
    for (float x : {-h.x + .03f, h.x - .03f}) o.cyl({x, -h.y, 0}, {x, h.y, 0}, .024f, .024f, 7);
    for (float y : {-h.y + .06f, h.y - .02f}) o.cyl({-h.x, y, 0}, {h.x, y, 0}, .020f, .020f, 6);
    o.st = S(0x9a9ea0, M_FENCE, .5f);
    o.quad({-h.x, -h.y + .06f, 0}, {h.x, -h.y + .06f, 0}, {h.x, h.y - .02f, 0}, {-h.x, h.y - .02f, 0});
    o.st = S(0x8a867c, M_STONE, .9f, 0, 1);
    for (float x : {-h.x + .05f, h.x - .05f}) o.box({x, -h.y + .06f, 0}, {.14f, .06f, .30f});
  });
  make(PT_POLE, [&](MB &o, vec3 h) { o.st = metal(0x6a6a5a, .3f), o.cyl({0, -h.y, 0}, {0, h.y, 0}, .032f, .032f, 7); });
  make(PT_CANVAS, [&](MB &o, vec3 h) {
    o.st = S(rgb(OLIVE) * 1.15f, M_CLOTH, .95f);
    for (float s : {-1.f, 1.f}) {
      o.quad({-h.x * s, -h.y, h.z * s}, {h.x * s, -h.y, h.z * s}, {h.x * s, h.y, 0}, {-h.x * s, h.y, 0});
      o.quad({-h.x * s, -h.y - .16f, h.z * s}, {h.x * s, -h.y - .16f, h.z * s}, {h.x * s, -h.y, h.z * s}, {-h.x * s, -h.y, h.z * s});
      const uint32_t i = o.vert({h.x * s, -h.y, h.z}, {s, 0, 0}, {0, 0});
      o.vert({h.x * s, -h.y, -h.z}, {s, 0, 0}, {h.z * 2, 0});
      o.vert({h.x * s, h.y, 0}, {s, 0, 0}, {h.z, h.y * 2});
      o.tri(i, i + 1, i + 2);
    }
  });
  make(PT_FLAP, [&](MB &o, vec3 h) {
    o.st = S(rgb(OLIVE) * 1.05f, M_CLOTH, .95f);
    const int n = 6;
    for (int i = 0; i < n; i++) {  // it hangs in folds
      const float a = -h.x + 2 * h.x * i / n, b = a + 2 * h.x / n, za = i & 1 ? .03f : -.03f;
      o.quad({a, -h.y, za}, {b, -h.y, -za}, {b, h.y, -za * .3f}, {a, h.y, za * .3f});
    }
  });
  make(PT_DECK, [&](MB &o, vec3 h) {
    for (int i = 0; i < 10; i++) o.st = wood(PINE, .7f + .35f * h11_(i)), o.box({-h.x + (i + .5f) * h.x / 5, 0, 0}, {h.x / 5 * .49f, h.y * .5f, h.z});
    o.st = wood(PINE, .7f);
    for (float z : {-h.z * .85f, h.z * .85f}) o.box({0, -h.y * .8f, z}, {h.x, h.y * .5f, .05f});
  });
  make(PT_RAIL, [&](MB &o, vec3 h) {
    o.st = wood(PINE, .9f);
    for (float y : {-.16f, .16f}) o.box({0, y, 0}, {h.x, .09f, h.z * .8f});
  });
  make(PT_ROOF, [&](MB &o, vec3 h) {
    o.st = S(0x6a7066, M_CORRUGATE, .6f, 0, .3f);
    o.quad({-h.x, -h.y, h.z}, {h.x, -h.y, h.z}, {h.x, h.y, -h.z}, {-h.x, h.y, -h.z});
    o.quad({-h.x, h.y - .02f, -h.z}, {h.x, h.y - .02f, -h.z}, {h.x, -h.y - .02f, h.z}, {-h.x, -h.y - .02f, h.z});
    o.st = wood(PINE, .8f);
    for (float x : {-h.x * .8f, h.x * .8f})
      for (float z : {-h.z * .8f, h.z * .8f}) o.box({x, -.75f, z}, {.045f, .72f, .045f});
  });
  make(PT_LIGHT, [&](MB &o, vec3 h) {
    o.st = metal(0x30342c);
    o.cyl({-.16f, .02f, 0}, {.12f, .02f, 0}, .10f, .19f, 14);
    o.box({0, -h.y * .7f, 0}, {.03f, h.y * .3f, .16f});
    o.st = S(0xfff0c8, M_GLOW, .3f, .9f);
    o.cyl({.12f, .02f, 0}, {.135f, .02f, 0}, .165f, .165f, 14);
  });
  make(PT_BARREL, [&](MB &o, vec3 h) {
    o.st = S(0xb0261c, M_METAL, .45f, 0, .05f);
    o.cyl({0, -h.y, 0}, {0, h.y, 0}, h.x * .965f, h.x * .965f, 20);
    for (float y : {-h.y + .02f, -.15f, .15f, h.y - .02f}) o.cyl({0, y - .018f, 0}, {0, y + .018f, 0}, h.x, h.x, 20, y > .3f || y < -.3f);
    o.st = metal(0x7a1812);
    o.cyl({.13f, h.y, .08f}, {.13f, h.y + .02f, .08f}, .035f, .035f, 8);
    o.st = S({.9f, .88f, .82f}, M_SIGN, .55f, 0, 0);
    for (int s = 0; s < 2; s++)
      for (int i = 0; i < 6; i++) {
        const float a0 = s * PI + (i - 3) * .21f, a1 = a0 + .21f, R = h.x * .975f + .004f, u0 = lerp(aFuel.x, aFuel.z, 1 - i / 6.f), u1 = lerp(aFuel.x, aFuel.z, 1 - (i + 1) / 6.f);
        o.quadUV({cosf(a1) * R, -.09f, sinf(a1) * R}, {cosf(a0) * R, -.09f, sinf(a0) * R}, {cosf(a0) * R, .11f, sinf(a0) * R}, {cosf(a1) * R, .11f, sinf(a1) * R}, {u1, aFuel.y, u0, aFuel.w});
      }
  });
  make(PT_BOTTLE, [&](MB &o, vec3 h) {
    o.st = S(0xd8d6cc, M_METAL, .4f, 0, .05f);
    o.cyl({0, -h.y, 0}, {0, h.y * .45f, 0}, h.x, h.x, 14);
    o.ball({0, h.y * .45f, 0}, {h.x, h.x * .7f, h.x}, 14, 6);
    o.st = metal(0x4a4e50, .6f);
    o.cyl({0, h.y * .7f, 0}, {0, h.y, 0}, .035f, .03f, 8);
    for (float s : {-1.f, 1.f}) o.box({s * .10f, h.y * .82f, 0}, {.012f, .09f, .06f});
  });
  make(PT_CAGE, [&](MB &o, vec3 h) {
    o.st = metal(0x5a6064, .4f);
    for (float x : {-h.x, h.x})
      for (float z : {-h.z, h.z}) o.box({x * .97f, 0, z * .97f}, {.025f, h.y, .025f});
    for (float y : {-h.y + .05f, 0.f, h.y - .02f}) {
      for (float z : {-h.z * .97f, h.z * .97f}) o.box({0, y, z}, {h.x, .018f, .018f});
      for (float x : {-h.x * .97f, h.x * .97f}) o.box({x, y, 0}, {.018f, .018f, h.z});
      o.box({0, y - .01f, 0}, {h.x, .008f, h.z});
    }
    o.st = S(0x8a9094, M_FENCE, .5f);
    o.quad({-h.x, -h.y, h.z}, {h.x, -h.y, h.z}, {h.x, h.y, h.z}, {-h.x, h.y, h.z});
    o.quad({h.x, -h.y, -h.z}, {-h.x, -h.y, -h.z}, {-h.x, h.y, -h.z}, {h.x, h.y, -h.z});
    Kit::decal(o, {-.36f, .28f, h.z + .012f}, {.72f, 0, 0}, {0, .27f, 0}, aGas);
  });
  auto wheel = [&](MB &o, vec3 c, float R, float w) {
    o.st = S(0x18181a, M_RUBBER, .85f);
    o.cyl({c.x, c.y, c.z - w}, {c.x, c.y, c.z + w}, R, R, 18);
    o.st = S(rgb(OLIVE) * .7f, M_METAL, .6f);
    o.cyl({c.x, c.y, c.z - w - .01f}, {c.x, c.y, c.z + w + .01f}, R * .55f, R * .55f, 12);
    o.cyl({c.x, c.y, c.z - w - .04f}, {c.x, c.y, c.z + w + .04f}, R * .2f, R * .2f, 8);
  };
  make(PT_WHEEL, [&](MB &o, vec3 h) { wheel(o, {0, 0, 0}, h.x, h.z); });
  make(PT_CAB, [&](MB &o, vec3 h) {  // blunt nose, flat windscreen in two halves, brush guard
    const Finish g = S(rgb(OLIVE), M_METAL, .75f), dark = S(0x14181a, M_METAL, .10f, 0, .4f);
    o.st = g;
    o.box({.52f, -.42f, 0}, {.53f, .42f, h.z * .86f});
    o.box({-.52f, -.35f, 0}, {.53f, .49f, h.z});
    for (float z : {-h.z * .93f, h.z * .93f}) o.box({.62f, -.30f, z}, {.42f, .05f, .13f}), o.box({.24f, -.50f, z}, {.05f, .20f, .13f});
    o.box({-.52f, h.y - .05f, 0}, {.50f, .05f, h.z * .96f});
    for (float x : {-1.f, -.04f})
      for (float z : {-h.z * .92f, h.z * .92f}) o.box({x, .57f, z}, {.045f, .45f, .05f});
    o.box({-.04f, .57f, 0}, {.035f, .45f, .035f});
    o.st = dark;
    o.box({-.05f, .57f, 0}, {.012f, .38f, h.z * .88f});
    o.box({-1.0f, .57f, 0}, {.012f, .38f, h.z * .88f});
    for (float z : {-h.z * .92f, h.z * .92f}) o.box({-.52f, .57f, z}, {.42f, .36f, .012f});
    o.st = S(0x20221a, M_METAL, .7f);
    for (int i = 0; i < 7; i++) o.box({1.055f, -.40f, -.42f + i * .14f}, {.012f, .26f, .03f});
    o.box({1.10f, -.82f, 0}, {.06f, .10f, h.z * .95f});
    for (float z : {-.62f, .62f}) o.box({1.12f, -.35f, z}, {.03f, .50f, .03f}), o.st = S(0xe8e0c8, M_GLOW, .3f, 0), o.cyl({1.05f, -.18f, z * 1.25f}, {1.08f, -.18f, z * 1.25f}, .09f, .09f, 12), o.st = S(0x20221a, M_METAL, .7f);
    Kit::decal(o, {-.90f, -.28f, h.z + .008f}, {.76f, 0, 0}, {0, .38f, 0}, aArmy);
    Kit::decal(o, {-.14f, -.28f, -h.z - .008f}, {-.76f, 0, 0}, {0, .38f, 0}, aArmy);
  });
  make(PT_BED, [&](MB &o, vec3 h) {
    o.st = S(rgb(OLIVE) * .95f, M_METAL, .8f);
    o.box({0, -.02f, 0}, {h.x, .06f, h.z});
    for (float s : {-1.f, 1.f}) {
      o.box({0, .24f, s * (h.z - .03f)}, {h.x, .19f, .03f});
      o.box({s * (h.x - .03f), .24f, 0}, {.03f, .19f, h.z});
      for (int i = 0; i < 5; i++) o.box({-h.x + .2f + i * (h.x * 2 - .4f) / 4, .22f, s * h.z}, {.03f, .22f, .025f});
    }
    o.st = S(0x23251c, M_METAL, .8f);
    for (float s : {-1.f, 1.f}) o.box({0, -.26f, s * .45f}, {h.x * 1.02f, .13f, .06f});
    o.box({-h.x * .3f, -.24f, 0}, {.3f, .12f, .8f});
  });
  make(PT_TARP, [&](MB &o, vec3 h) {
    o.st = S(rgb(KHAKI) * .85f, M_CLOTH, .95f);
    const int n = 8;
    vec2 p[n + 1];
    for (int i = 0; i <= n; i++) {
      const float a = PI * i / n, c = cosf(a), s = sinf(a);
      p[i] = {sgn(c) * powf(fabsf(c), .45f) * h.z, -h.y + 2 * h.y * powf(s, .6f)};
    }
    for (int k = 0; k < 4; k++) {
      const float a = -h.x + k * h.x * .5f, b = a + h.x * .5f;
      for (int i = 0; i < n; i++) o.quad({a, p[i].y, p[i].x}, {b, p[i].y, p[i].x}, {b, p[i + 1].y, p[i + 1].x}, {a, p[i + 1].y, p[i + 1].x});
    }
    o.quad({h.x, -h.y, h.z}, {h.x, -h.y, -h.z}, {h.x, h.y * .8f, -h.z * .8f}, {h.x, h.y * .8f, h.z * .8f});
  });
  make(PT_VAN, [&](MB &o, vec3 h) {
    o.st = S(0xe6e4dc, M_METAL, .35f);
    o.roundBox({0, 0, 0}, h, .06f);
    o.st = S(0xc8281e, M_METAL, .4f);
    for (float s : {-1.f, 1.f}) o.box({0, -.36f, s * h.z}, {h.x * .98f, .07f, .008f});
    o.st = S(0x14181a, M_METAL, .1f, 0, .4f);
    for (float z : {-.45f, .45f}) o.box({-h.x, .35f, z}, {.008f, .28f, .30f});
    for (float s : {-1.f, 1.f}) o.box({.7f, .42f, s * h.z}, {.42f, .22f, .010f});
    o.st = S(0x88888a, M_METAL, .5f, 0, .6f);
    o.box({-h.x, -.1f, 0}, {.012f, .85f, .012f});
    o.box({-h.x - .1f, -h.y + .06f, 0}, {.12f, .04f, .8f});
    for (float x : {-.9f, .9f}) o.st = S(0xd02018, M_PLAIN, .3f), o.box({x, h.y + .07f, 0}, {.13f, .07f, .62f});
    Kit::decal(o, {-1.5f, -.22f, h.z + .012f}, {1.6f, 0, 0}, {0, .48f, 0}, aCross);
    Kit::decal(o, {.1f, -.22f, -h.z - .012f}, {-1.6f, 0, 0}, {0, .48f, 0}, aCross);
    for (float s : {-1.f, 1.f}) wheel(o, {-.55f, -h.y - .02f, s * (h.z - .16f)}, .36f, .12f);
  });
  make(PT_VANCAB, [&](MB &o, vec3 h) {
    o.st = S(0xe6e4dc, M_METAL, .35f);
    o.roundBox({.25f, -.30f, 0}, {.80f, .44f, h.z}, .08f);
    o.st = S(0x14181a, M_METAL, .08f, 0, .4f);
    o.quad({.42f, .12f, h.z * .92f}, {.42f, .12f, -h.z * .92f}, {-.28f, h.y - .05f, -h.z * .84f}, {-.28f, h.y - .05f, h.z * .84f});
    for (float s : {-1.f, 1.f}) o.quad({-.9f, .12f, s * h.z * .93f}, {.40f, .12f, s * h.z * .93f}, {-.28f, h.y - .06f, s * h.z * .85f}, {-.9f, h.y - .06f, s * h.z * .85f});
    o.st = S(0xe6e4dc, M_METAL, .35f);
    o.box({-.62f, h.y - .03f, 0}, {.38f, .035f, h.z * .88f});
    for (float s : {-1.f, 1.f}) o.box({-.30f, .42f, s * h.z * .90f}, {.03f, .32f, .03f});
    o.st = S(0xc8281e, M_METAL, .4f);
    for (float s : {-1.f, 1.f}) o.box({.2f, -.10f, s * h.z}, {.78f, .07f, .008f});
    o.st = S(0x202224, M_METAL, .5f);
    o.box({1.06f, -.62f, 0}, {.05f, .10f, h.z * .96f});
    o.box({1.05f, -.30f, 0}, {.012f, .13f, .45f});
    o.st = S(0xe8e8e0, M_GLOW, .2f, 0);
    for (float s : {-1.f, 1.f}) o.box({1.05f, -.28f, s * .70f}, {.015f, .10f, .13f});
    for (float s : {-1.f, 1.f}) wheel(o, {.42f, -h.y + .06f, s * (h.z - .12f)}, .36f, .12f);
  });
  make(PT_SIGN, [&](MB &o, vec3 h) {
    o.st = wood(PINE, .7f);
    o.box({0, 0, 0}, h);
    Kit::decal(o, {-h.x, -h.y, h.z + .004f}, {h.x * 2, 0, 0}, {0, h.y * 2, 0}, aStop);
    Kit::decal(o, {h.x, -h.y, -h.z - .004f}, {-h.x * 2, 0, 0}, {0, h.y * 2, 0}, aStop);
  });
}

// ---- putting up ---------------------------------------------------------------
int Works::add(Build &b, int kind, vec3 at, float yaw, bool ground, float tilt) {
  int k = -1;
  for (size_t i = 0; i < part.size() && k < 0; i++)
    if (!part[i].live && gTime > part[i].gone + 36) k = (int)i;
  if (k < 0) {
    if (part.size() >= (size_t)CAP) return -1;
    k = (int)part.size();
    part.push_back({});
  }
  const float c = cosf(b.yaw), s = sinf(b.yaw);
  Part q;
  q.kind = kind;
  q.half = KIND[kind].half;
  q.hp = KIND[kind].hp;
  q.yaw = b.yaw + yaw;
  q.tilt = tilt;
  q.p = b.p + vec3{at.x * c - at.z * s, at.y, at.x * s + at.z * c};
  q.ground = ground;
  q.live = true;
  q.born = gTime;
  q.build = (int)(&b - build.data());
  part[k] = q;
  b.part.push_back(k);
  if (KIND[kind].solid) {
    const float t = fabsf(sinf(tilt)) * q.half.x, hy = q.half.y * cosf(tilt) + t;
    Solid o;
    o.t = kind == PT_BARREL ? SOL_CYL : SOL_BOX;
    o.cx = q.p.x, o.cz = q.p.z;
    o.hx = q.half.x * cosf(tilt), o.hz = std::max(.05f, q.half.z);
    o.cs = cosf(q.yaw), o.sn = sinf(q.yaw);
    o.y0 = q.p.y - hy, o.ya = o.yb = q.p.y + hy;
    o.R = 0;
    static const int sf[STU_N] = {SF_BRICK, SF_CONCRETE, SF_METAL, SF_METAL, SF_WOOD, SF_ASPHALT, SF_DIRT, SF_DIRT, SF_WOOD};
    o.surf = sf[KIND[kind].stuff];
    o.thin = KIND[kind].thin;
    part[k].sol = W.addSolid(o);
  }
  alive++;
  return k;
}

// Finds out for every part what it rests on: whatever touches it from below, or what it is nailed to.
void Works::link(Build &b) {
  for (int i : b.part) {
    Part &q = part[i];
    q.n = 0;
    if (q.ground) continue;
    const Solid box{SOL_BOX, q.p.x, q.p.z, q.half.x, q.half.z, cosf(q.yaw), sinf(q.yaw), 0, 0, 0, 0, 0, false};
    const vec2 r = box.reach();
    struct Near {
      float d;
      int j;
    } near_[24];
    int n = 0;
    for (int j : b.part) {
      if (j == i || n >= 24) continue;
      const Part &o = part[j];
      const vec2 s = Solid{SOL_BOX, o.p.x, o.p.z, o.half.x, o.half.z, cosf(o.yaw), sinf(o.yaw), 0, 0, 0, 0, 0, false}.reach();
      const float gx = fabsf(o.p.x - q.p.x) - r.x - s.x, gz = fabsf(o.p.z - q.p.z) - r.y - s.y, top = o.p.y + o.half.y, bot = q.p.y - (q.kind == PT_ROOF ? 1.47f : q.half.y);  // a roof brings its own posts
      if (gx > .05f || gz > .05f || top < bot - .07f || o.p.y - o.half.y > bot + .02f || (!o.ground && o.p.y >= q.p.y - .01f && j > i)) continue;
      near_[n++] = {fabsf(top - bot) + .1f * len(vec2{o.p.x - q.p.x, o.p.z - q.p.z}), j};
    }
    std::sort(near_, near_ + n, [](const Near &a, const Near &c) { return a.d < c.d; });
    for (int k = 0; k < std::min(n, 5); k++) q.on[(int)q.n++] = (int16_t)near_[k].j;
    if (!q.n) q.ground = true;  // nothing found: it stands by itself
  }
}

int Works::put(int kind, vec3 p, float yaw, bool night_, int site_, const std::vector<uint8_t> *was) {
  int at = -1;
  for (size_t i = 0; i < build.size() && at < 0; i++)
    if (!build[i].on) at = (int)i;
  if (at < 0) at = (int)build.size(), build.push_back({});
  Build &b = build[at];
  b = Build();
  b.on = true;
  b.kind = kind;
  b.p = p;
  b.yaw = yaw;
  b.night = night_;
  b.site = site_;
  Rng q((uint32_t)(fabsf(p.x) * 31 + fabsf(p.z) * 57 + kind * 7 + 3));
  auto barrel = [&](float x, float z, float y = 0) { add(b, PT_BARREL, {x, y + .44f, z}, q.r(0, 6), y <= 0); };
  auto bags = [&](float x, float z, float yw, int n, int rows) {  // a wall of sandbags, laid like bricks
    const float c = cosf(yw), s = sinf(yw);
    for (int j = 0; j < rows; j++)
      for (int i = 0; i < n - (j & 1); i++) {
        const float u = (i - (n - 1) * .5f + (j & 1) * .5f) * .60f;
        add(b, PT_BAG, {x + u * c, .085f + j * .155f, z + u * s}, yw + q.r(-.06f, .06f), j == 0);
      }
  };
  auto jersey = [&](float x, float z, float yw, int n) {
    const float c = cosf(yw), s = sinf(yw);
    for (int i = 0; i < n; i++) add(b, PT_JERSEY, {x + (i - (n - 1) * .5f) * .80f * c, .42f, z + (i - (n - 1) * .5f) * .80f * s}, yw, true);
  };
  auto barricade = [&](float x, float z, float yw) {  // three posts with a brace behind each, planks nailed across, no two alike
    const float c = cosf(yw), s = sinf(yw);
    auto w = [&](float u, float y, float v) { return vec3{x + u * c - v * s, y, z + u * s + v * c}; };
    for (float u : {-1.05f, 0.f, 1.05f}) add(b, PT_POST, w(u, .62f, 0), yw, true);
    for (int j = 0; j < 5; j++) {
      const float y = .16f + j * .235f + q.r(-.02f, .02f);
      if (q.chance(.68f))
        add(b, PT_PLANK, w(q.r(-.07f, .07f), y, .078f), yw, false, q.r(-.05f, .05f));
      else
        for (float u : {-.60f, .60f})
          if (!q.chance(.12f)) add(b, PT_BOARD, w(u + q.r(-.05f, .05f), y, .078f), yw, false, q.r(-.10f, .10f));
    }
  };
  auto crates = [&](float x, float z) {
    add(b, PT_CRATE, {x - .45f, .42f, z}, q.r(-.08f, .08f), true);
    add(b, PT_CRATE, {x + .45f, .42f, z + q.r(-.08f, .08f)}, q.r(-.12f, .12f), true);
    add(b, PT_CRATE, {x - .02f, 1.26f, z}, q.r(-.3f, .3f), false);
    if (q.chance(.6f)) add(b, PT_BOX, {x + .95f, .24f, z + .55f}, q.r(0, 3), true);
    if (q.chance(.6f)) add(b, PT_BOX, {x + q.r(-.1f, .1f), 1.92f, z}, q.r(0, 3), false);
  };
  auto tent = [&](float x, float z) {
    for (float u : {-1.7f, 1.7f})
      for (float v : {-1.55f, 1.55f}) add(b, PT_POLE, {x + u, .95f, z + v}, 0, true);
    add(b, PT_CANVAS, {x, 2.24f, z}, 0, false);
    for (float v : {-1.57f, 1.57f}) add(b, PT_FLAP, {x, .98f, z + v}, 0, false);
    add(b, PT_BOX, {x - 1.0f, .24f, z - .8f}, .1f, true);
    add(b, PT_BOX, {x - .3f, .24f, z - .9f}, -.05f, true);
  };
  auto tower = [&](float x, float z) {
    for (float u : {-1.1f, 1.1f})
      for (float v : {-1.1f, 1.1f}) add(b, PT_LEG, {x + u, 1.9f, z + v}, 0, true);
    add(b, PT_DECK, {x, 3.86f, z}, 0, false);
    for (float v : {-1.2f, 1.2f}) add(b, PT_RAIL, {x, 4.22f, z + v}, 0, false);
    for (float u : {-1.2f, 1.2f}) add(b, PT_RAIL, {x + u, 4.22f, z}, PI / 2, false);
    add(b, PT_ROOF, {x, 5.4f, z}, 0, false);
    add(b, PT_LIGHT, {x + 1.15f, 4.74f, z}, 0, false);
    // braces
    for (float v : {-1.18f, 1.18f}) add(b, PT_PLANK, {x, 1.5f, z + v}, 0, false, v > 0 ? .5f : -.5f);
    for (float u : {-1.18f, 1.18f}) add(b, PT_PLANK, {x + u, 2.5f, z}, PI / 2, false, u > 0 ? .5f : -.5f);
  };
  switch (kind) {
    case WK_BARRICADE:
      barricade(0, 0, 0);
      break;
    case WK_CRATES:
      crates(0, 0);
      break;
    case WK_SANDBAGS:
      bags(0, 0, 0, 5, 5);
      bags(1.75f, .75f, PI / 2 + .35f, 3, 4);
      bags(-1.75f, .75f, PI / 2 - .35f, 3, 4);
      break;
    case WK_JERSEY:
      jersey(0, 0, 0, 5);
      break;
    case WK_FENCE:
      for (int i = -1; i <= 1; i++) add(b, PT_MESH, {i * 2.42f, 1.05f, 0}, 0, true);
      add(b, PT_SIGN, {.2f, 1.5f, .05f}, 0, false);
      break;
    case WK_TENT:
      tent(0, 0);
      break;
    case WK_TOWER:
      tower(0, 0);
      break;
    case WK_BARRELS:
      barrel(0, 0);
      barrel(.62f, .12f);
      barrel(.26f, .62f);
      if (q.chance(.5f)) barrel(-.52f, .50f);
      if (q.chance(.5f)) add(b, PT_BARREL, {.30f, 1.32f, .24f}, 1, false);
      break;
    case WK_PROPANE:
      add(b, PT_CAGE, {0, .85f, 0}, 0, true);
      for (int j = 0; j < 2; j++)
        for (int i = 0; i < 4; i++) add(b, PT_BOTTLE, {-.52f + i * .35f, .42f + j * .84f, .02f}, q.r(0, 6), false);
      break;
    case WK_TRUCK:
      add(b, PT_CAB, {2.10f, 1.45f, 0}, 0, true);
      add(b, PT_BED, {-1.05f, 1.15f, 0}, 0, true);
      add(b, PT_TARP, {-1.05f, 2.10f, 0}, 0, false);
      for (float x : {2.45f, -.85f, -1.95f})
        for (float z : {-.98f, .98f}) add(b, PT_WHEEL, {x, .50f, z}, 0, true);
      break;
    case WK_AMBULANCE:
      add(b, PT_VAN, {-1.1f, 1.42f, 0}, 0, true);
      add(b, PT_VANCAB, {1.55f, 1.06f, 0}, 0, true);
      break;
    case WK_CHECKPOINT:
      for (float z : {-3.63f, -1.21f}) add(b, PT_MESH, {0, 1.05f, z - 1.6f}, PI / 2, true);
      add(b, PT_MESH, {0, 1.05f, 4.0f}, PI / 2, true);
      add(b, PT_SIGN, {.05f, 1.5f, -2.8f}, PI / 2, false);
      bags(2.0f, 3.0f, PI / 2, 4, 5);
      bags(2.0f, -3.4f, PI / 2, 4, 5);
      tower(-2.6f, 5.6f);
      add(b, PT_BOX, {-.8f, .24f, 3.2f}, .3f, true);
      barrel(-1.4f, -4.4f);
      barrel(-1.9f, -4.0f);
      break;
    default:
      break;
  }
  link(b);
  b.first = b.part.empty() ? 0 : b.part[0];
  b.was.assign(b.part.size(), 0);
  if (was && was->size() == b.part.size()) {  // it was here before, and not all of it is left
    b.was = *was;
    for (size_t i = 0; i < b.part.size(); i++)
      if (b.was[i]) {
        Part &o = part[b.part[i]];
        unsolid(o);
        o.live = false;
        o.gone = gTime;
        o.born = 1e9f;
        alive--;
      }
  }
  return at;
}

void Works::unsolid(Part &q) {
  if (q.sol >= 0) W.dropSolid(q.sol);
  q.sol = -1;
}

void Works::take(int k) {
  Build &b = build[k];
  if (!b.on) return;
  for (size_t i = 0; i < b.part.size(); i++) {
    Part &q = part[b.part[i]];
    if (!q.live || q.build != k) continue;
    unsolid(q);
    q.live = false;
    q.gone = gTime;
    alive--;
  }
  if (b.site >= 0 && b.site < (int)site.size()) site[b.site].was = b.was, site[b.site].build = -1;
  b.on = false;
}

int Works::owner(int sol) const {
  if (sol < 0) return -1;
  for (size_t i = 0; i < part.size(); i++)
    if (part[i].live && part[i].sol == sol) return (int)i;
  return -1;
}

static quat stand(const Works::Part &q) { return qmul(qaxis({0, 1, 0}, -q.yaw), qaxis({0, 0, 1}, q.tilt)); }

bool Works::face(int i, vec3 o, vec3 d, vec3 &p, vec3 &n) const {
  const Part &q = part[i];
  const quat a = stand(q);
  const vec3 X = qrot(a, {1, 0, 0}), Y = qrot(a, {0, 1, 0}), Z = qrot(a, {0, 0, 1}), e = o - q.p;
  const float O[3] = {dot(e, X), dot(e, Y), dot(e, Z)}, D[3] = {dot(d, X), dot(d, Y), dot(d, Z)}, H[3] = {q.half.x, q.half.y, q.half.z};
  const vec3 A[3] = {X, Y, Z};
  float t0 = -1e9f, t1 = 1e9f;
  for (int k = 0; k < 3; k++) {
    if (fabsf(D[k]) < 1e-6f) {
      if (fabsf(O[k]) > H[k]) return false;
      continue;
    }
    float s = (-H[k] - O[k]) / D[k], t = (H[k] - O[k]) / D[k];
    if (s > t) std::swap(s, t);
    if (s > t0) t0 = s, n = A[k] * (D[k] > 0 ? -1.f : 1.f);
    t1 = std::min(t1, t);
  }
  if (t0 > t1 || t1 < 0) return false;
  p = o + d * std::max(0.f, t0);
  return true;
}

// ---- breaking -----------------------------------------------------------------
// The part leaves the building. drop: it only lost its hold and falls as it is; else it is broken by a push along dir.
void Works::smash(int i, vec3 dir, float power, bool drop) {
  Part &q = part[i];
  if (!q.live) return;
  const Kind &k = KIND[q.kind];
  q.live = false;
  q.gone = gTime;
  alive--;
  dirty = true;
  unsolid(q);
  Build &b = build[q.build];
  for (size_t j = 0; j < b.part.size(); j++)
    if (b.part[j] == i) b.was[j] = 1;
  const quat a = stand(q);
  const vec3 push = dir * (drop ? .3f : 1.2f + 1.6f * power) + vec3{0, drop ? 0 : .8f + .7f * power, 0};
  auto whole = [&](vec3 v, float spin) { rubble.part(&mesh[q.kind], q.p, a, q.half, v, r.dir() * spin, k.stuff); };
  if (drop) {
    whole(push + r.dir() * .3f, 1.2f);
    return;
  }
  const int big = power > 2.5f ? 2 : 1;
  switch (q.kind) {
    case PT_PLANK:
    case PT_BOARD:
    case PT_RAIL:
    case PT_LEG:
    case PT_POST: {
      const vec3 X = qrot(a, q.half.y > q.half.x ? vec3{0, 1, 0} : vec3{1, 0, 0});
      const float L = std::max(q.half.x, q.half.y);
      for (float s : {-1.f, 1.f})
        rubble.part(&mesh[PT_HALF], q.p + X * (s * L * .5f), s > 0 ? qmul(a, qaxis({0, 1, 0}, PI)) : a, KIND[PT_HALF].half, push * r.r(.6f, 1.2f), r.dir() * (3 + power * 2), STU_WOOD);
      rubble.shower(STU_WOOD, q.p, norm(dir + vec3{0, .4f, 0}), 5 * big, 2.5f + power, .6f, rgb(PINE));
      noiseAt(SX_BREAK_WOOD, q.p, .8f, r.r(.85f, 1.15f));
      break;
    }
    case PT_CRATE:
    case PT_BOX:
      for (int j = 0; j < 5; j++)
        rubble.part(&mesh[PT_HALF], q.p + r.dir() * (q.half.x * .7f), qnorm({r.r(-1, 1), r.r(-1, 1), r.r(-1, 1), r.r(-1, 1)}), KIND[PT_HALF].half * .9f, push * r.r(.4f, 1.1f) + r.dir() * 1.8f, r.dir() * 6, STU_WOOD);
      rubble.shower(STU_WOOD, q.p, norm(dir + vec3{0, .6f, 0}), 9 * big, 3 + power, .8f, rgb(PINE));
      noiseAt(SX_BREAK_WOOD, q.p, 1, r.r(.7f, .85f));
      break;
    case PT_BAG:
      rubble.shower(STU_SAND, q.p, norm(dir + vec3{0, .5f, 0}), 5, 1.6f + power, .5f, {1, 1, 1});
      fx.burst(q.p, dir * .8f + vec3{0, .6f, 0}, 9, .8f, {.66f, .57f, .42f}, .42f, .28f, Fx::VAPOUR, .1f, 1.8f);
      fx.burst(q.p, {0, -.4f, 0}, 10, .7f, {.60f, .52f, .38f}, .9f, .016f, Fx::CRUMBS, 1, .8f);
      noiseAt(SX_THUD, q.p, .4f, .8f);
      break;
    case PT_JERSEY:
      rubble.shower(STU_STONE, q.p, norm(dir + vec3{0, .8f, 0}), 11, 1.6f + power * 1.2f, 1.3f, rgb(0xb4aea2));
      fx.burst(q.p, vec3{0, .8f, 0}, 9, .9f, {.60f, .58f, .53f}, .4f, .4f, Fx::VAPOUR, 0, 2.6f);
      noiseAt(SX_BREAK_STONE, q.p, .9f, r.r(.9f, 1.1f));
      break;
    case PT_LIGHT:
      fx.shards(q.p, dir * 2.f, 14);
      fx.sparks(q.p, dir * 1.f, 14);
      whole(push, 6);
      noiseAt(SX_GLASS, q.p, .7f, 1.2f);
      break;
    case PT_CANVAS:
    case PT_FLAP:
    case PT_TARP:
      whole(push * .4f + vec3{0, .4f, 0}, .8f);
      noiseAt(SX_SWING, q.p, .5f, .5f);
      break;
    default:
      whole(push * (q.half.x * q.half.y * q.half.z > .3f ? .5f : 1.f), 2 + power);
      rubble.shower(STU_METAL, q.p, norm(dir + vec3{0, .5f, 0}), 3 * big, 2.5f + power, .8f, {.4f, .4f, .4f});
      noiseAt(SX_BREAK_METAL, q.p, .9f, r.r(.8f, 1.f));
      break;
  }
}

void Works::hurt(int i, vec3 at, vec3 dir, float dmg, int by) {
  Part &q = part[i];
  if (!q.live) return;
  q.by = by;
  const int stuff = KIND[q.kind].stuff;
  if (q.kind == PT_BARREL || q.kind == PT_BOTTLE) {
    if (build[q.build].until < 1e8f) return;  // it is morning: somebody has emptied it, and the first cars may run into it
    if (q.fuse < 0) {  // the first hole: fuel runs out and burns
      q.leak = at - q.p;
      q.fuse = dmg > 2.5f ? r.r(.04f, .3f) : q.kind == PT_BOTTLE ? r.r(.5f, 1.1f) : r.r(1.7f, 3.2f);
      noiseAt(SX_LEAK, at, .8f, q.kind == PT_BOTTLE ? 1.5f : 1);
      fx.sparks(at, dir * -2.f, 8);
    } else
      q.fuse = std::min(q.fuse, q.fuse * .55f);
    return;
  }
  q.hp -= dmg;
  if (q.hp <= 0) {
    smash(i, dir, std::min(4.f, dmg * .35f), false);
    return;
  }
  if (stuff == STU_WOOD) {
    rubble.shower(STU_WOOD, at, dir * -1.f, 1 + (int)std::min(4.f, dmg), 1.8f, .3f, rgb(PINE));
    if (dmg > 1.5f) noiseAt(SX_BREAK_WOOD, at, .3f, 1.35f);
  } else if (stuff == STU_SAND)
    fx.burst(at, dir * -1.2f, 6, .4f, {.62f, .54f, .40f}, .8f, .014f, Fx::CRUMBS, 1, .7f);
  else if (stuff == STU_STONE)
    rubble.shower(STU_STONE, at, dir * -1.f, 1 + (int)std::min(4.f, dmg * .5f), 1.8f, .3f, rgb(0xb4aea2));
}

void Works::blast(vec3 p, float radius, float power, int by) {
  for (size_t i = 0; i < part.size(); i++) {
    Part &q = part[i];
    if (!q.live) continue;
    vec3 e = q.p - p;
    const float l = std::max(0.f, len(e) - std::min(.6f, std::max(q.half.x, q.half.z) * .6f));
    if (l > radius) continue;
    const float k = 1 - l / radius, dmg = power * (4 + 34 * k * k);
    e = norm(e + vec3{0, .15f, 0});
    q.by = by;
    if (q.kind == PT_BARREL || q.kind == PT_BOTTLE) {
      if (build[q.build].until < 1e8f) continue;
      if (q.fuse < 0 || q.fuse > .5f) q.fuse = r.r(.06f, .42f), q.leak = e * -.2f;
      continue;
    }
    q.hp -= dmg;
    if (q.hp <= 0) smash((int)i, e, 1 + 3 * k * power, false);
  }
}

void Works::ram(vec3 lo, vec3 hi, vec3 v, int by) {
  const float sp = len(v);
  for (size_t i = 0; i < part.size(); i++) {
    Part &q = part[i];
    if (!q.live || q.p.x < lo.x - q.half.x || q.p.x > hi.x + q.half.x || q.p.z < lo.z - q.half.x || q.p.z > hi.z + q.half.x || q.p.y - q.half.y > hi.y || q.p.y + q.half.y < lo.y) continue;
    hurt((int)i, q.p, norm(v), sp * .9f, by);
  }
}

// Is there something under both sides of its middle? now: only what still stands counts.
bool Works::holds(const Part &q, bool now) const {
  const float slack = .12f * std::max(q.half.x, q.half.z);
  for (int a = 0; a < 8; a++) {
    const vec3 d = yawDir(q.yaw + a * PI / 4);
    bool behind = false;
    for (int k = 0; k < q.n && !behind; k++) {
      const Part &o = part[q.on[k]];
      if (now && !(o.live && o.build == q.build)) continue;
      behind = dot(flat(o.p - q.p), d) < slack;
    }
    if (!behind) return false;
  }
  return true;
}

void Works::step(float dt) {
  static float puff = 0;
  puff -= dt;
  const bool burn = puff <= 0;
  if (burn) puff = .045f;
  for (size_t i = 0; i < part.size(); i++) {
    Part &q = part[i];
    if (!q.live) continue;
    if (q.fall < gTime) {
      smash((int)i, {0, -1, 0}, 0, true);
      continue;
    }
    if (q.fuse < 0) continue;
    q.fuse -= dt;
    const vec3 hole = q.p + q.leak, out = norm(flat(q.leak));
    if (burn) {
      fx.fire(hole, out * 1.6f + vec3{0, .5f, 0}, .22f, .4f);
      const float g = q.p.y - q.half.y;
      fx.fire({hole.x + out.x * r.r(.1f, .7f), g + .05f, hole.z + out.z * r.r(.1f, .7f)}, {0, .9f, 0}, r.r(.25f, .5f), .5f);
      fx.smoke(hole + vec3{0, .4f, 0}, {0, 1.2f, 0}, .4f, .8f, 1.4f);
    }
    zombies.burn(q.p + out * .5f, 1.1f, .8f * dt, q.by);
    if (q.fuse > 0) continue;
    const bool keg = q.kind == PT_BARREL;
    const vec3 p = q.p;
    const int by = q.by;
    q.live = false;
    q.gone = gTime;
    alive--;
    dirty = true;
    unsolid(q);
    Build &b = build[q.build];
    for (size_t j = 0; j < b.part.size(); j++)
      if (b.part[j] == (int)i) b.was[j] = 1;
    if (keg) rubble.part(&mesh[PT_BARREL], p + vec3{0, .3f, 0}, stand(q), q.half, vec3{r.r(-3, 3), r.r(8, 13), r.r(-3, 3)}, r.dir() * 11, STU_METAL);
    ::blast(p + vec3{0, .1f, 0}, keg ? 5.4f : 3.4f, keg ? 1.f : .55f, by, keg ? 7.f : 1.5f);
  }
  if (dirty) {  // whose support is gone
    dirty = false;
    for (Part &q : part) {
      if (!q.live || q.ground || q.fall < 1e8f || !q.n) continue;
      int left = 0;
      for (int k = 0; k < q.n; k++) left += part[q.on[k]].live && part[q.on[k]].build == q.build;
      if (!left || left * 2 < q.n || (left < q.n && !holds(q, true) && holds(q, false))) q.fall = gTime + r.r(.03f, .22f);
    }
  }
  // vehicles go through it
  static int n = 0;
  if (alive && ++n % 4 == 0)
    for (auto &c : cars.v) {
      if (!c.on || len(flat(c.v)) < 4) continue;
      const vec3 f = c.at({c.s().half.x, c.s().cy, 0}), g = f + norm(flat(c.v)) * .5f;
      const float w = c.s().half.z;
      ram({std::min(f.x, g.x) - w, c.p.y, std::min(f.z, g.z) - w}, {std::max(f.x, g.x) + w, c.p.y + c.s().half.y * 2, std::max(f.z, g.z) + w}, c.v, c.driver);
    }
}

void Works::draw(const Snap &s, const View &v) {
  const vec3 fwd = norm(v.at - v.eye);
  for (const Part &q : part) {
    if (s.t < q.born || s.t >= q.gone || q.gone < q.born) continue;
    const vec3 e = q.p - v.eye;
    const float big = std::max(q.half.x, std::max(q.half.y, q.half.z)), l = len(e);
    if (l > 190 || big < l * .0022f || dot(e, fwd) < -big - 2) continue;
    R.inst(&mesh[q.kind], mTrans(q.p) * mQuat(stand(q)));
    if (q.kind == PT_LIGHT && gEnv.night() > .3f && l < 90) {
      const float a = q.yaw + sinf(s.t * .4f) * .6f;
      const vec3 d = norm(vec3{cosf(a), -.35f, sinf(a)});
      R.light(q.p + d * .3f, vec3{3.2f, 3.0f, 2.5f}, 34, d, .90f);
    }
  }
}

// ---- where they stand -----------------------------------------------------------
static uint32_t mix(uint32_t a, uint32_t b, uint32_t c) {
  uint32_t h = a * 0x9e3779b1u ^ b * 0x85ebca77u ^ c * 0xc2b2ae3du;
  h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u, h ^= h >> 15;
  return h;
}

int Works::siteOf(uint32_t key, int kind, vec3 p, float yaw, bool night_) {
  for (size_t i = 0; i < site.size(); i++)
    if (site[i].key == key) return (int)i;
  site.push_back({key, kind, p, yaw, night_, {}, -1});
  return (int)site.size() - 1;
}

// Lists the places near the eye. They follow from the map and the number of the night alone.
void Works::look(vec3 eye, vec3 fwd, bool dark) {
  auto offer = [&](uint32_t key, int kind, vec3 p, float yaw, bool night_) {
    const float d = len(flat(p - eye));
    if (d > 145) return;
    const int s = siteOf(key, kind, p, yaw, night_);
    Site &q = site[s];
    if (q.build >= 0) return;
    const bool seen = dot(flat(p - eye), fwd) > -4 && W.clear(eye, p + vec3{0, 1.2f, 0});
    if (seen && d < 90 && !(night_ && std::max(night.dark, siege ? 1.f : 0.f) > .75f && d > 24)) return;  // never before his eyes, unless it is pitch dark
    if (d < 14) return;
    if (W.cell.empty()) return;
    // the ground must be there and free
    const float y = W.ground(p.x, p.z, 2.5f).y;
    if (y > .6f + (p.x < -470 ? 1.5f : 0) || y < -.5f) return;
    static const float R[WK_N] = {1.3f, 1.2f, 2.3f, 2.1f, 3.7f, 2.2f, 1.6f, .9f, .9f, 3.3f, 2.9f, 4.2f};
    const vec3 ax = yawDir(yaw), az{-ax.z, 0, ax.x};
    for (float u : {-1.f, -.5f, 0.f, .5f, 1.f})
      for (float w : {-.6f, .6f}) {
        const bool wide = kind == WK_CHECKPOINT;
        vec3 c = p + ax * (wide ? w * 3 : u * R[kind]) + az * (wide ? u * 6 : w * 1.1f), n;
        c.y = y;
        const vec3 c0 = c;
        if (W.collide(c, .30f, .3f, 1.6f, n) || fabsf(W.ground(c0.x, c0.z, y + 1).y - y) > .3f) return;
        for (auto &v : cars.v)
          if (v.on && len(flat(v.p - c0)) < v.s().half.x + .4f) return;
      }
    q.build = put(kind, {p.x, y, p.z}, yaw, night_, s, q.was.empty() ? nullptr : &q.was);
  };
  const int i0 = std::max(0, (int)floorf((eye.x - avX(0)) / (avX(1) - avX(0)))), n0 = 47 - (int)lroundf(eye.z / (stZ(46) - stZ(47)));
  if (dark)
    for (int i = std::max(0, i0 - 1); i <= std::min(AV_N - 1, i0 + 2); i++)
      for (int n = std::max(ST_LO, n0 - 2); n <= std::min(ST_HI, n0 + 2); n++) {
        const uint32_t h = mix((uint32_t)i, (uint32_t)n, (uint32_t)night.nights + 11);
        const float x = avX(i), z = stZ(n), hw = avHW(i), sw = stHW(n);
        auto r_ = [&](int k) { return (mix(h, (uint32_t)k, 5) & 0xffff) / 65536.f; };
        const uint32_t key = h & ~31u;
        const float s = r_(1) < .5f ? 1.f : -1.f, t = r_(2) < .5f ? 1.f : -1.f;
        switch (h % 8) {
          case 0:  // the army has been here
            offer(key + 1, WK_CHECKPOINT, {x + s * (hw + 9), 0, z}, s > 0 ? 0 : PI, true);
            offer(key + 2, WK_TRUCK, {x + s * (hw + 17), 0, z + t * (sw - 1.9f)}, r_(3) * .3f, true);
            offer(key + 3, WK_TENT, {x + s * (hw + 26), 0, z - t * (sw - 2.4f)}, 0, true);
            offer(key + 4, WK_JERSEY, {x, 0, z + t * (sw + 7)}, 0, true);
            offer(key + 5, WK_BARRELS, {x + s * (hw + 21), 0, z + t * (sw - 1.2f)}, 0, true);
            break;
          case 1:  // somebody tried to close the street with what was at hand
          case 2:
            for (int k = 0; k < 3; k++)
              if (r_(10 + k) > .2f) offer(key + 1 + k, WK_BARRICADE, {x + s * (hw + 6 + r_(20 + k)), 0, z + (k - 1) * 3.4f}, PI / 2 * s + (r_(30 + k) - .5f) * .3f, true);
            offer(key + 5, WK_CRATES, {x + s * (hw + 9), 0, z + t * 4}, r_(6), true);
            if (r_(7) > .4f) offer(key + 6, WK_BARRELS, {x + s * (hw + 8), 0, z - t * 4.3f}, 0, true);
            break;
          case 3:
            offer(key + 1, WK_JERSEY, {x - 4.2f, 0, z + t * (sw + 9)}, .05f, true);
            offer(key + 2, WK_JERSEY, {x + 3.6f, 0, z + t * (sw + 11)}, -.12f, true);
            offer(key + 3, WK_BARRELS, {x - .6f, 0, z + t * (sw + 12)}, 0, true);
            offer(key + 4, WK_SANDBAGS, {x + 1, 0, z + t * (sw + 15)}, t > 0 ? 0 : PI, true);
            break;
          case 4:
            offer(key + 1, WK_AMBULANCE, {x + (r_(3) - .5f) * 6, 0, z + t * (sw + 10)}, PI / 2 + .5f * (r_(4) - .5f), true);
            offer(key + 2, WK_SANDBAGS, {x + s * (hw + 7), 0, z}, -PI / 2 * s, true);
            offer(key + 3, WK_CRATES, {x + s * (hw + 10), 0, z + 3.4f}, .4f, true);
            break;
          case 5:
            offer(key + 1, WK_FENCE, {x + s * (hw + 8), 0, z + 1.5f}, PI / 2, true);
            offer(key + 2, WK_BARRICADE, {x + s * (hw + 8), 0, z - 4.3f}, PI / 2, true);
            offer(key + 3, WK_PROPANE, {x + s * (hw + 14), 0, z + t * (sw - .8f)}, 0, true);
            break;
          case 6:
            offer(key + 1, WK_TRUCK, {x + t * 2.5f, 0, z + s * (sw + 13)}, PI / 2 + (r_(3) - .5f) * .7f, true);
            offer(key + 2, WK_BARRELS, {x - t * 4, 0, z + s * (sw + 9)}, 0, true);
            offer(key + 3, WK_CRATES, {x - t * 4.5f, 0, z + s * (sw + 16)}, .2f, true);
            break;
          default:
            break;
        }
      }
  // in ordinary time too: crates and fuel beside the rubbish skips of alleys and lots, and on the piers
  for (auto &t : W.tile) {
    if (t->state != Tile::LIVE || t->dist(eye) > 120) continue;
    for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
      const Prop &q = W.props[i];
      const bool skip = q.kind == PR_DUMPSTER, pier = q.kind == PR_LAMP && q.p.x < -482 && q.p.x > -760;
      if (!(skip || pier) || (fabsf(q.p.x) < 95 && fabsf(q.p.z - 20) < 70)) continue;
      const uint32_t h = mix((uint32_t)(int)(q.p.x * 4), (uint32_t)(int)(q.p.z * 4), 77);
      if (h % 100 > (skip ? 62u : 45u)) continue;
      const vec3 f = yawDir(q.yaw), sd{-f.z, 0, f.x};
      const int kind = h >> 8 & 1 ? WK_BARRELS : h >> 9 & 1 ? WK_CRATES : pier ? WK_CRATES : WK_PROPANE;
      const float side = h >> 10 & 1 ? 1.f : -1.f;
      offer((h | 1u) ^ 0x5a5a5a5au, kind, q.p + (skip ? sd * (side * 2.6f) : sd * (side * 3.1f) + f * -.4f), q.yaw + (kind == WK_PROPANE ? -PI / 2 : 0), false);
    }
  }
}

void Works::places(vec3 eye, vec3 fwd) {
  fwd = norm(flat(fwd));
  for (size_t k = 0; k < build.size(); k++) {
    Build &b = build[k];
    if (!b.on) continue;
    const vec3 e = flat(b.p - eye);
    const float d = len(e);
    const bool unseen = d > 60 && (dot(e, fwd) < 0 || d > 150);
    if (d > 200 || (b.until < gTime && (unseen || dot(e, fwd) < -6 || gTime > b.until + 14))) take((int)k);
  }
  look(eye, fwd, night.on() || siege);
  if (site.size() > 600) {  // forget the ones furthest away that are not standing
    std::vector<int> moved(site.size(), -1);
    std::vector<Site> keep;
    for (size_t i = 0; i < site.size(); i++)
      if (site[i].build >= 0 || len(flat(site[i].p - eye)) < 400) moved[i] = (int)keep.size(), keep.push_back(site[i]);
    site.swap(keep);
    for (Build &b : build)
      if (b.on && b.site >= 0) b.site = moved[b.site];
  }
}

void Works::mend() {
  for (Build &b : build)
    if (b.on && b.night) b.until = gTime + 1;
  for (Build &b : build)
    if (b.on && !b.night && std::count(b.was.begin(), b.was.end(), 1)) b.until = gTime + 1, std::fill(b.was.begin(), b.was.end(), 0);
  for (Part &q : part)
    if (q.live && build[q.build].until < 1e8f) q.fuse = -1;
  for (Site &q : site) q.was.clear();
}
