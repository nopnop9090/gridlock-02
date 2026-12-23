// GRIDLOCK '02 - keyframed poses and blending
#pragma once
#include <cstdint>

#include "core/math.h"
#include "people/skeleton.h"
#include "people/gait.h"

// ---- keyframed poses --------------------------------------------------------
// A clip is a table of keys. The body is described in its own frame: x forward, y up, z outwards on either side; metres and radians.
enum KeyP {
  KP_T,
  KP_X,
  KP_Y,
  KP_TILT,
  KP_BEND,
  KP_SIDE,
  KP_HTW,
  KP_STW,
  KP_LX,
  KP_LY,
  KP_LZ,
  KP_LP,
  KP_RX,
  KP_RY,
  KP_RZ,
  KP_RP,
  KP_AX,
  KP_AY,
  KP_AZ,
  KP_BX,
  KP_BY,
  KP_BZ,
  KP_LOOK,
  KP_N
};

struct PoseKey {
  float v[KP_N];
};  // time; pelvis forward and height, lean of the whole body, extra bend of the back, lean to the right, twist of hips and shoulders (right side forward);
    // left foot x, sole y, z, toe-up pitch; right foot; left hand from its shoulder along the torso; right hand; gaze

struct Clip {
  const PoseKey *k;
  int n;
  float len() const { return k[n - 1].v[0]; }
};

extern const PoseKey CK_JAB[4];
extern const PoseKey CK_CROSS[5];
extern const PoseKey CK_HOOK[5];
extern const PoseKey CK_KICK[6];
extern const PoseKey CK_BAT[5];

inline const PoseKey CK_LAND[] = {
    {{0, 0, .80f, .10f, .28f, 0, 0, 0, .10f, 0, .13f, 0, -.06f, 0, .13f, -.1f, .22f, -.12f, .24f, .22f, -.12f, .24f, -.20f}},
    {{.09f, -.02f, .58f, .22f, .55f, 0, 0, .05f, .10f, 0, .14f, 0, -.08f, 0, .14f, -.35f, .24f, -.34f, .22f, .26f, -.36f, .20f, -.30f}},
    {{.40f, 0, .90f, .02f, .08f, 0, 0, 0, .05f, 0, .11f, 0, -.04f, 0, .11f, 0, .10f, -.47f, .08f, .10f, -.47f, .08f, -.05f}}};

extern const PoseKey CK_ROLL[6];
extern const PoseKey CK_UPBACK[6];
extern const PoseKey CK_UPFRONT[6];
extern const PoseKey CK_CLIMB[6];
extern const PoseKey CK_VAULT[4];

inline const PoseKey CK_COWER[] = {
    {{0, -.02f, .60f, .16f, .62f, 0, 0, .05f, .10f, 0, .12f, 0, -.14f, 0, .12f, -.45f, .16f, .24f, -.06f, .14f, .28f, -.06f, -.7f}},
    {{1, -.06f, .36f, .22f, .86f, 0, 0, 0, .08f, 0, .12f, 0, -.16f, 0, .13f, -.8f, .06f, .20f, -.11f, .04f, .22f, -.11f, -1.0f}}};

inline const PoseKey CK_HANDSUP[] = {{{0, 0, .947f, 0, .03f, 0, 0, 0, .03f, 0, .12f, 0, -.02f, 0, .12f, 0, .10f, .40f, .14f, .10f, .40f, .14f, 0}},
                                     {{1, 0, .932f, .02f, .02f, 0, 0, .04f, .03f, 0, .12f, 0, -.02f, 0, .12f, 0, .07f, .43f, .10f, .07f, .43f, .10f, -.05f}}};

inline const PoseKey CK_FALLEN[] = {
    {{0, 0, .12f, -1.48f, .03f, 0, 0, .1f, .62f, .16f, .14f, .4f, .82f, .05f, .16f, 1.2f, .10f, -.38f, .24f, .20f, -.20f, .30f, 1.2f}},
    {{1, 0, .12f, -1.30f, .12f, .05f, 0, -.1f, .60f, .18f, .12f, .4f, .78f, .06f, .18f, 1.2f, .12f, -.30f, .20f, .24f, -.12f, .18f, 1.0f}}};

extern const PoseKey CK_STRETCH[5];
extern const PoseKey CK_WATCH[4];

extern const Clip CL_SHAKE;
extern const Clip CL_WATCH;
extern const Clip CL_STRETCH;
extern const Clip CL_FALLEN;
extern const Clip CL_HANDSUP;
extern const Clip CL_COWER;
extern const Clip CL_VAULT;
extern const Clip CL_CLIMB;
extern const Clip CL_UPFRONT;
extern const Clip CL_UPBACK;
extern const Clip CL_ROLL;
extern const Clip CL_LAND;
extern const Clip CL_BAT;
extern const Clip CL_KICK;
extern const Clip CL_HOOK;
extern const Clip CL_CROSS;
extern const Clip CL_JAB;

PoseKey keyAt(const Clip &c, float t);

inline PoseKey mixKey(const PoseKey &a, const PoseKey &b, float t) {
  PoseKey o;
  for (int i = 0; i < KP_N; i++) o.v[i] = lerp(a.v[i], b.v[i], t);
  return o;
}

BodyIn poseBody(vec3 p, float yaw, const PoseKey &key, const Look &L, float grip = 0);

inline Skel clipSkel(vec3 p, float yaw, const Clip &c, float t, const Look &L, float grip = 0) {
  return sized(solveBody(poseBody(p, yaw, keyAt(c, t), L, grip)), p, L.scale);
}

void reachTo(BodyIn &b, int q, vec3 target, vec3 pole, float w, vec3 palm = {0, 0, 0});

// Turns a closed hand so that what it holds sticks out of the thumb side along t.
inline void gripAlong(BodyIn &b, int q, vec3 t) {
  vec3 fd = norm((q ? b.haR : b.haL) - shoulderAt(b, q));
  vec3 pm = norm(cross(t, fd));
  (q ? b.pmR : b.pmL) = pm * (q ? .112f : -.112f);
}

void aimPose(BodyIn &b, vec3 d, bool smg, float w, float kick);

// ---- working with finished skeletons ----------------------------------------
inline const int8_t PARENT[J_N] = {-1,     J_PELVIS, J_CHEST,  J_NECK, J_HEAD, J_CHEST, J_SHL, J_ELL, J_CHEST, J_SHR, J_ELR, J_PELVIS,
                                   J_HIPL, J_KNL,    J_PELVIS, J_HIPR, J_KNR,  J_ANL,   J_ANR, J_ANL, J_ANR,   J_HAL, J_HAR};

Skel blendSkel(const Skel &a, const Skel &b, float t);

inline Skel moved(Skel k, vec3 from, float y0, vec3 to, float y1) {
  quat q = qaxis({0, 1, 0}, y0 - y1);
  for (auto &p : k.j) p = to + qrot(q, p - from);
  return k;
}  // carries a pose along with a body that has moved and turned
