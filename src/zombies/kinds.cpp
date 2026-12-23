// GRIDLOCK '02 - what kinds of dead there are, in numbers
#include "zombies/kinds.h"

//                             walk  run   hp    dmg   bite  reach every mass scale spr  heat  share most xp  head  limb
const ZomSpec ZOMS[ZK_N] = {{"shambler", .55f, 1.15f, 1.0f, .085f, .045f, 1.05f, 1.5f, 72, 1.00f, .06f, 0, 1.00f, 96, 10, 4.0f, .55f},
                            {"runner", 1.1f, 4.9f, .75f, .07f, .035f, 1.10f, .95f, 66, .98f, .05f, .08f, .34f, 30, 18, 4.0f, .50f},
                            {"crawler", .35f, .80f, .60f, .08f, .05f, .95f, 1.3f, 50, 1.00f, .05f, 0, .13f, 14, 8, 3.0f, .45f},
                            {"bloater", .50f, .85f, 2.6f, .14f, .10f, 1.25f, 1.9f, 160, 1.06f, .04f, .15f, .085f, 6, 30, 1.6f, 1.6f},
                            {"screamer", .60f, 2.1f, .80f, .07f, .04f, 1.05f, 1.4f, 52, 1.02f, .03f, .20f, .055f, 3, 35, 4.0f, .60f},
                            {"riot", .75f, 2.0f, 2.2f, .13f, .05f, 1.15f, 1.3f, 105, 1.04f, .02f, .25f, .10f, 10, 40, 3.0f, 1.3f},
                            {"brute", .90f, 1.7f, 11.0f, .30f, .06f, 2.05f, 2.1f, 320, 1.42f, .05f, .35f, .035f, 2, 150, 1.8f, 3.6f},
                            {"skater", 2.0f, 5.6f, .80f, .09f, .04f, 1.20f, 1.6f, 60, .94f, .03f, .12f, .075f, 6, 25, 4.0f, .55f},
                            {"herald", .45f, .80f, 7.0f, .12f, .10f, 1.30f, 2.2f, 80, 1.24f, .0f, .40f, 0, 1, 250, 2.2f, 9.0f}};

int zomBodyFor(int kind, Rng &r) {
  switch (kind) {
    case ZK_BLOATER: return ZY_BLOATER;
    case ZK_SCREAMER: return ZY_SCREAMER;
    case ZK_RIOT: return ZY_RIOT;
    case ZK_BRUTE: return ZY_BRUTE;
    case ZK_SKATER: return ZY_SKATER;
    case ZK_HERALD: return ZY_HERALD;
    case ZK_RUNNER: {
      static const int q[] = {ZY_JOGGER, ZY_JOGGER, ZY_TEE, ZY_HOODIE, ZY_GIRL, ZY_COP, ZY_NURSE, ZY_OFFICE};
      return q[r.i(8)];
    }
  }
  if (r.chance(.70f)) return r.i(ZY_GIRL + 1);
  static const int q[] = {ZY_COP, ZY_NURSE, ZY_WORKER, ZY_VENDOR, ZY_TOURIST, ZY_BRIDE, ZY_MASCOT, ZY_LIBERTY, ZY_COP, ZY_WORKER, ZY_TOURIST, ZY_NURSE};
  return q[r.i(12)];
}

ZomDress zomDress(int body, Rng &r) {
  ZomDress d;
  d.body = body;
  static const vec3 SKIN[] = {{1, 1, 1}, {.92f, .95f, .90f}, {1.05f, 1.0f, .92f}, {.74f, .70f, .66f}, {.56f, .50f, .47f}, {.42f, .38f, .36f}, {.95f, .98f, 1.05f}};
  d.skin = SKIN[r.i(7)] * r.r(.92f, 1.06f);
  if (body > ZY_GIRL) return d;
  static const unsigned TOP[] = {0x8a2f2c, 0x2f4a78, 0xb8b2a4, 0x3b3d42, 0x5c6b45, 0xa88a4c, 0x6b4a6e, 0x2b2d30, 0x7f8f9c, 0xa65a34, 0x46706c, 0xcfc9bb, 0x54402f},
                        PANTS[] = {0x39496a, 0x2b2d33, 0x6d6049, 0x47443c, 0x2a3550, 0x7b7768, 0x343a30, 0x1f2023}, HAIR[] = {0x1c1512, 0x35241a, 0x6b4c2c, 0x8f7444, 0x7a7a74, 0x3b1f16, 0x111112};
  d.top = rgb(TOP[r.i(13)]) * (1 / .78f);
  d.pants = rgb(PANTS[r.i(8)]) * (1 / .78f);
  d.hair = rgb(HAIR[r.i(7)]) * vec3{1 / .66f, 1 / .54f, 1 / .54f};
  if (body == ZY_OLD) d.hair = rgb(0x8d8b84) * vec3{1 / .66f, 1 / .54f, 1 / .54f};
  return d;
}
