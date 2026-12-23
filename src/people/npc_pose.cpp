// GRIDLOCK '02 - the pose of anybody in the crowd
#include "people/npc_pose.h"

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "people/skeleton.h"
#include "people/gait.h"
#include "people/looks.h"
#include "people/poses.h"
#include "game/snapshot.h"

// ---- the pose of a passer-by, a policeman or anybody else in Snap::npc ------
// COWER and HANDSUP: a is how far into it, 0..1. RUN: b > 0 throws the arms up in panic. AIM: a pitch of the gun, b recoil 0..1. PUNCH: a seconds into it, b 0
// jab, 1 cross, 2 hook, 3 kick, 4 bat. FALLEN: lying still, a varies it. The phase of anyone faster than a walk advances by speed * dt * TAU / strideOf(speed).
Skel npcSkel(const NpcS &n, const Look &l, const Snap &s) {
  static const Clip *hits[] = {&CL_JAB, &CL_CROSS, &CL_HOOK, &CL_KICK, &CL_BAT};
  Move m;
  m.phase = n.phase;
  m.speed = n.speed;
  switch (n.pose) {
    case PK_RAGDOLL: {
      int i = (int)(n.a + .5f);
      if (i >= 0 && i < RAG_ALL) return s.rag[i].k;
      break;
    }
    case PK_COWER: {
      PoseKey k = keyAt(CL_COWER, n.a);
      k.v[KP_Y] += .008f * sinf(s.t * 17 + n.id);
      return sized(solveBody(poseBody(n.p, n.yaw, k, l)), n.p, l.scale);
    }
    case PK_HANDSUP:
      return clipSkel(n.p, n.yaw, CL_HANDSUP, .5f + .5f * sinf(s.t * .9f + n.id), l);
    case PK_FALLEN:
      return clipSkel(n.p, n.yaw, CL_FALLEN, n.a, l);
    case PK_PUNCH:
      return clipSkel(n.p, n.yaw, *hits[std::max(0, std::min(4, (int)(n.b + .5f)))], n.a, l, 1);
    case PK_SIT:
      return walkSkel(n.p, n.yaw, n.phase, 0, n.react, n.cheer, true, l, n.id);
    case PK_RUN: {
      BodyIn b = moveBody(n.p, n.yaw, m, l, s.t);
      if (n.b > .05f)
        for (int q = 0; q < 2; q++) {
          vec3 f = yawDir(n.yaw), o = cross(f, vec3{0, 1, 0}) * (q ? 1.f : -1.f), sh = shoulderAt(b, q);
          reachTo(b, q, sh + f * .16f + vec3{0, .34f + .05f * sinf(s.t * 14 + q * 2 + n.id), 0} + o * .10f, o - vec3{0, .5f, 0}, n.b);
        }
      return sized(solveBody(b), n.p, l.scale);
    }
    case PK_AIM: {
      m.crouch = n.cheer;
      BodyIn b = moveBody(n.p, n.yaw, m, l, s.t);
      vec3 f = yawDir(n.yaw);
      aimPose(b, f * cosf(n.a) + vec3{0, sinf(n.a), 0}, false, 1, n.b);
      return sized(solveBody(b), n.p, l.scale);
    }
    default:
      break;
  }
  return walkSkel(n.p, n.yaw, n.phase, n.speed, n.react, n.cheer, false, l, n.id);
}
