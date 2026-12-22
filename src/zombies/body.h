// GRIDLOCK '02 - the bodies of the dead: one mesh per sort of person, hung on 27 bones that the graphics card moves, so that a horde costs little
#pragma once

#include <vector>

#include "../core/math.h"
#include "../people/skeleton.h"
#include "../render/gpu_mesh.h"

// The bones. Each vertex belongs to one and leans towards that bone's parent near the joint. GEAR: things worn that can fly off. STUMP: the raw end that shows
// where something is missing; a bone that is folded into a point takes its part of the body with it.
enum ZomBone {
  ZB_PELVIS,
  ZB_SPINE,
  ZB_CHEST,
  ZB_NECK,
  ZB_HEAD,
  ZB_JAW,
  ZB_UAL,
  ZB_FAL,
  ZB_HAL,
  ZB_UAR,
  ZB_FAR,
  ZB_HAR,
  ZB_THL,
  ZB_SHL,
  ZB_FTL,
  ZB_THR,
  ZB_SHR,
  ZB_FTR,
  ZB_HAT,
  ZB_VEST,
  ZB_PAD_L,
  ZB_PAD_R,
  ZB_ST_NECK,
  ZB_ST_AL,
  ZB_ST_AR,
  ZB_ST_LL,
  ZB_ST_LR,
  ZB_N
};
enum ZomTint { ZT_NONE, ZT_TOP, ZT_PANTS, ZT_SKIN, ZT_HAIR, ZT_EYE };

// What is no longer on a body.
enum ZomLost {
  ZL_HEAD = 1,
  ZL_JAW = 2,
  ZL_ARM_L = 4,
  ZL_ARM_R = 8,
  ZL_FORE_L = 16,
  ZL_FORE_R = 32,
  ZL_LEG_L = 64,
  ZL_LEG_R = 128,
  ZL_SHIN_L = 256,
  ZL_SHIN_R = 512,
  ZL_HAT = 1024,
  ZL_VEST = 2048,
  ZL_PADS = 4096
};
inline const int ZL_LEGS = ZL_LEG_L | ZL_LEG_R | ZL_SHIN_L | ZL_SHIN_R, ZL_ARMS = ZL_ARM_L | ZL_ARM_R | ZL_FORE_L | ZL_FORE_R;

enum ZomBody {
  ZY_TEE,
  ZY_HOODIE,
  ZY_OFFICE,
  ZY_SECRETARY,
  ZY_JOGGER,
  ZY_JACKET,
  ZY_COAT,
  ZY_FAT,
  ZY_OLD,
  ZY_GIRL,  // up to here the clothes take any colour
  ZY_COP,
  ZY_NURSE,
  ZY_WORKER,
  ZY_VENDOR,
  ZY_TOURIST,
  ZY_BRIDE,
  ZY_MASCOT,
  ZY_LIBERTY,
  ZY_SKATER,
  ZY_BLOATER,
  ZY_RIOT,
  ZY_BRUTE,
  ZY_SCREAMER,
  ZY_HERALD,
  ZY_N
};

struct ZomDress {  // which body, and in what colours
  int body = 0;
  vec3 top{1, 1, 1}, pants{1, 1, 1}, skin{1, 1, 1}, hair{1, 1, 1};
};

struct ZomLooks {  // how it is drawn at this moment
  int lost = 0;
  float jaw = 0, blood = .4f, char_ = 0, ash = 0, glow = 1;
};

struct ZomBodies {
  GpuMesh mesh[ZY_N], lid, clod, ammo, med, cash;
  Look look[ZY_N];
  void init();
  // Queues a body. k: joints in the world; scale: its size; at: where it stands, the middle of what is drawn. only: bones that are drawn, for a flying piece.
  void put(const ZomDress &d, const Skel &k, vec3 at, float scale, const ZomLooks &z, unsigned only = ~0u) const;
  static Skel rest(const Look &l);  // the pose the meshes are built in
};
extern ZomBodies zomBodies;
bool zomFem(int body);
