// GRIDLOCK '02 - things that can be knocked over
#pragma once

#include "core/math.h"

// Street furniture that repeats is drawn as instances and can be knocked flying. The prototypes are built at the origin, facing +x, once at start-up.
enum PropKind {
  PR_LAMP,
  PR_SIGNAL,
  PR_HYDRANT,
  PR_MAILBOX,
  PR_NEWSBOX,
  PR_TRASH,
  PR_PHONE,
  PR_METER,
  PR_CONE,
  PR_SAWHORSE,
  PR_BENCH,
  PR_TREE_A,
  PR_TREE_B,
  PR_TREE_C,
  PR_SHELTER,
  PR_DUMPSTER,
  PR_JERSEY,
  PR_BIKERACK,
  PR_HOTDOG,
  PR_AFRAME,
  PR_GARBAGE,
  PR_SIGNPOST,
  PR_SIGNAL_B,
  PR_SIGPOLE,
  PR_NEWS2,
  PR_NEWS3,
  PR_NEWS4,
  PR_SHED,
  PR_NEWSSTAND,
  PR_CART,
  PR_PLANTER,
  PR_TOLLARM,
  PR_COUNT
};

struct Prop {
  int kind;
  vec3 p;
  float yaw;
  bool broken = false;
  float brokenAt = 0;
  float glassAt = 1e9f, darkAt = 1e9f, shakeAt = -99;  // since when its glass is gone, its lamp is out, and when something shook it. See destruction/fixtures.h
  int sol0 = 0, nsol = 0, rail0 = 0, nrail = 0;
};

struct PropDef {
  const char *name;
  float mass, r, h;
  bool solid;
};  // mass in kg; 0 = will not move. r, h: rough radius and height

extern const PropDef PROPS[PR_COUNT];
