// GRIDLOCK '02 - joints, looks and solving limbs
// A person is 23 joint positions. The same representation is posed by the
// animator, simulated by the bail ragdoll, recorded for replays and skinned
// every frame, so all of those blend freely.
#pragma once

#include "core/math.h"

enum Joint {
  J_PELVIS,
  J_CHEST,
  J_NECK,
  J_HEAD,
  J_LOOK,
  J_SHL,
  J_ELL,
  J_HAL,
  J_SHR,
  J_ELR,
  J_HAR,
  J_HIPL,
  J_KNL,
  J_ANL,
  J_HIPR,
  J_KNR,
  J_ANR,
  J_TOEL,
  J_TOER,
  J_SOL,
  J_SOR,
  J_PML,
  J_PMR,
  J_N
};  // SO: sole under the ankle. PM: a point off the palm; the further out, the tighter the grip

struct Skel {
  vec3 j[J_N];
};

inline const float THIGH = .43f, SHIN = .42f, UARM = .28f, FARM = .27f, ANKLE = .082f;

struct Look {
  vec3 skin, top, pants, shoe, hair, hat;
  int hatT = 0, topT = 0, hairT = 0, bag = 0;
  float baggy = 1, scale = 1, bulk = 1;
  vec3 bagC{.2f, .2f, .22f};
  vec3 top2{.80f, .78f, .72f}, sole{.86f, .84f, .78f}, trim{.8f, .8f, .8f};
  float belly = 0;
  int shoeT = 0, beard = 0, hold = 0;
  int wear = 0;
  bool longS = false, fem = false, skirt = false, stripes = false, open = false, glasses = false, phones = false, capBack = false, hero = false;
};  // topT 0 tee 1 hoodie 2 jacket 3 long coat 4 suit 5 puffer 6 track top   hatT 1 beanie 2 cap 3 bucket 4 fedora 5 hood up 6 peaked service cap 7 hard hat 8
    // cook's hat   bag 1 backpack 2 shopping 3 briefcase 4 shoulder bag hairT 0 short 1 long 2 afro 3 shaved 4 ponytail 5 bob 6 spiky 7 cornrows 8 receding 9
    // bun   shoeT 0 skate shoe 1 leather 2 boot   beard 1 goatee 2 full 3 stubble   hold 1 phone 2 coffee

enum Wear {
  WR_BELT = 1,
  WR_BADGE = 2,
  WR_VEST = 4,
  WR_APRON = 8,
  WR_CAMERA = 16,
  WR_SCARF = 32,
  WR_SHORTS = 64,
  WR_BRASS = 128,
  WR_POUCH = 256,
  WR_PATCH = 512,
  WR_TIE = 1024
};  // Look::wear, extras worn on top: duty belt with holster, badge, reflective vest, apron, camera round the neck, scarf, short trousers, two rows of brass
    // buttons, waist pouch, shoulder patches, collar and tie

vec3 ik2(vec3 a, vec3 &c, float l1, float l2, vec3 pole);

// Palm direction of a relaxed hand: the thumb side turns to the front of the body.
inline vec3 restPalm(vec3 fd, vec3 front, vec3 spine, int q) {
  vec3 t = norm(projPlane(front + spine * .45f, fd));
  return q ? cross(t, fd) : cross(fd, t);
}

struct BodyIn {
  vec3 pelvis, up, hipR, spine, shR, anL, anR, toeL, toeR, haL, haR, look, kneeL, kneeR, elbL, elbR, upL{0, 1, 0}, upR{0, 1, 0}, pmL{0, 0, 0}, pmR{0, 0, 0};
  float shW = .185f, girth = 1;
};

Skel solveBody(BodyIn b);
