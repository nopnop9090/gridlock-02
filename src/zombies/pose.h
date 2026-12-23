// GRIDLOCK '02 - how the dead move: every gait, blow, climb and crawl as a function of a few numbers
#pragma once

#include <cstdint>

#include "../core/math.h"
#include "../people/skeleton.h"

enum ZomMove : uint8_t {
  ZM_WALK,    // standing, shambling, running, crawling, rolling: what suits the kind, its speed and what is left of its legs
  ZM_STRIKE,  // a: 0..1 through the blow, b: which one
  ZM_HOLD,    // hangs on to somebody
  ZM_RISE,    // a: 0..1 out of the ground
  ZM_CLIMB,   // a: 0..1 up and over, b: metres
  ZM_AIR,     // falling
  ZM_FEED,    // on the knees over somebody
  ZM_SCREAM,  // a: 0..1
  ZM_THROW,   // a: 0..1
  ZM_CHARGE,
  ZM_SPEAK,  // the herald
  ZM_LIMP    // the joints come from a limp body
};

struct ZomPose {
  int kind = 0, body = 0, lost = 0;
  uint32_t seed = 0;
  ZomMove move = ZM_WALK;
  vec3 p, flinch;  // flinch: the way it was knocked, up to 1 long
  float yaw = 0, phase = 0, speed = 0, a = 0, b = 0, reach = 0, lean = 0, scale = 1, t = 0, shock = 0;  // t: the time, for what never stops moving
};

Skel zomSkel(const ZomPose &q, const Look &l);
float zomJaw(const ZomPose &q);
