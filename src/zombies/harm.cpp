// GRIDLOCK '02 - what is done to the dead: shots, blows, blasts, fire. Limbs, blood and corpses
#include <algorithm>
#include <cmath>

#include "audio/audio.h"
#include "game/snapshot.h"
#include "map/jersey.h"
#include "night/night.h"
#include "night/progress.h"
#include "physics/debris.h"
#include "player/player_step.h"
#include "render/fx.h"
#include "ui/dash.h"
#include "vehicles/car_solid.h"
#include "vehicles/garage.h"
#include "weapons/arsenal.h"
#include "world/world.h"
#include "zombies/horde.h"

vec3 Horde::chest(const Zom &a) const {
  if (a.st == ZS_DOWN || a.st == ZS_GETUP || a.st >= ZS_DEAD) return a.limp.j[J_CHEST];
  const float h = a.legless() ? .30f : a.st == ZS_FEED ? .75f : a.st == ZS_RISE ? lerp(-.6f, 1.25f, sat(a.t / a.span)) : a.kind == ZK_BRUTE ? 1.2f : 1.27f;
  return a.p + vec3{0, h * a.scale, 0} + yawDir(a.yaw) * (a.legless() ? .15f : .08f);
}

void Horde::splat(vec3 p, float rad, float k) {
  if (zombies.gore <= 0) return;
  fx.blood(p, rad * (zombies.gore > 1 ? 1 : .6f), k, false);
}

void Horde::bleed(vec3 p, vec3 dir, float k) {  // mist, drops, and what lands on the ground and the wall behind
  if (zombies.gore <= 0) return;
  const int n = (int)((zombies.gore > 1 ? 9 : 4) * k) + 1;
  fx.burst(p, dir * .8f + vec3{0, .4f, 0}, n, 1.3f, {.20f, .012f, .010f}, .42f, .075f * (1 + .3f * k), Fx::VAPOUR, .8f, .55f);
  fx.burst(p, dir * 2.2f + vec3{0, 1.1f, 0}, n * 2, 2.6f, {.26f, .010f, .008f}, .95f, .013f, Fx::DROP, 9.8f, .9f);
  if (r.chance(.75f)) {
    vec3 g = p + flat(dir) * r.r(.1f, .9f) + vec3{r.r(-.3f, .3f), 0, r.r(-.3f, .3f)};
    splat(g, r.r(.10f, .26f) * sqrtf(k), .85f);
  }
  if (zombies.gore > 1 && dot(dir, dir) > .2f) {
    const vec3 d = norm(dir + r.dir() * .25f);
    int sol = -1;
    const float t = W.ray(p, d, 3.2f, true, &sol);
    if (t < 3.1f && t > .1f && fabsf(d.y) < .8f) {  // the wall's own direction, from two more looks at it
      const vec3 s = norm(cross(d, vec3{0, 1, 0})) * .12f, a = p + d * t, q0 = p + s, q1 = p - s;
      const float t0 = W.ray(q0, d, 4.f, true), t1 = W.ray(q1, d, 4.f, true);
      if (fabsf(t0 - t1) < .35f) {
        const vec3 along = norm(flat((q0 + d * t0) - (q1 + d * t1)));
        vec3 nn = cross(along, vec3{0, 1, 0});
        if (dot(nn, d) > 0) nn = -nn;
        fx.bloodWall(a + nn * .012f, along, r.r(.12f, .34f) * sqrtf(k), .85f * (1 - t / 3.6f));
      }
    }
  }
}

ZomBit *Horde::newBit(ZomBit::Kind k, vec3 p, vec3 v, float rad) {
  ZomBit *o = nullptr;
  float old = -1;
  for (ZomBit &b : bit) {
    if (!b.on) {
      o = &b;
      break;
    }
    if (b.t > old && b.what != ZomBit::ROCK) old = b.t, o = &b;
  }
  *o = ZomBit();
  o->on = true;
  o->id = ++ids;
  o->what = k;
  o->p = p;
  o->v = v;
  o->r = rad;
  o->w = r.dir() * r.r(3, 13);
  return o;
}

// Takes a part off, with everything that hangs on it, and lets it fly.
void Horde::sever(Zom &a, int what, vec3 dv) {
  if (a.lost & what) return;
  struct Part {
    int bit, with;
    unsigned bones;
    int joint, joint2;
    float r;
  };
  static const auto B = [](int b) { return 1u << b; };
  static const Part T[] = {{ZL_HEAD, ZL_JAW | ZL_HAT, B(ZB_HEAD) | B(ZB_JAW) | B(ZB_HAT), J_HEAD, J_LOOK, .10f},
                           {ZL_JAW, 0, B(ZB_JAW), J_HEAD, J_LOOK, .03f},
                           {ZL_ARM_L, ZL_FORE_L, B(ZB_UAL) | B(ZB_FAL) | B(ZB_HAL) | B(ZB_PAD_L), J_SHL, J_HAL, .05f},
                           {ZL_ARM_R, ZL_FORE_R, B(ZB_UAR) | B(ZB_FAR) | B(ZB_HAR) | B(ZB_PAD_R), J_SHR, J_HAR, .05f},
                           {ZL_FORE_L, 0, B(ZB_FAL) | B(ZB_HAL), J_ELL, J_HAL, .04f},
                           {ZL_FORE_R, 0, B(ZB_FAR) | B(ZB_HAR), J_ELR, J_HAR, .04f},
                           {ZL_LEG_L, ZL_SHIN_L, B(ZB_THL) | B(ZB_SHL) | B(ZB_FTL), J_HIPL, J_ANL, .07f},
                           {ZL_LEG_R, ZL_SHIN_R, B(ZB_THR) | B(ZB_SHR) | B(ZB_FTR), J_HIPR, J_ANR, .07f},
                           {ZL_SHIN_L, 0, B(ZB_SHL) | B(ZB_FTL), J_KNL, J_ANL, .05f},
                           {ZL_SHIN_R, 0, B(ZB_SHR) | B(ZB_FTR), J_KNR, J_ANR, .05f},
                           {ZL_HAT, 0, B(ZB_HAT), J_HEAD, J_LOOK, .11f},
                           {ZL_VEST, 0, B(ZB_VEST), J_CHEST, J_NECK, .10f}};
  const Skel k = skelOf(a), rest = ZomBodies::rest(zomBodies.look[a.dress.body]);
  for (const Part &q : T) {
    if (q.bit != what) continue;
    unsigned bones = q.bones;
    if (a.lost & (ZL_FORE_L | ZL_SHIN_L)) bones &= ~(what == ZL_ARM_L ? B(ZB_FAL) | B(ZB_HAL) : what == ZL_LEG_L ? B(ZB_SHL) | B(ZB_FTL) : 0u);
    if (a.lost & (ZL_FORE_R | ZL_SHIN_R)) bones &= ~(what == ZL_ARM_R ? B(ZB_FAR) | B(ZB_HAR) : what == ZL_LEG_R ? B(ZB_SHR) | B(ZB_FTR) : 0u);
    if (what == ZL_HEAD && a.lost & ZL_HAT) bones &= ~B(ZB_HAT);
    if (what == ZL_HEAD && a.lost & ZL_JAW) bones &= ~B(ZB_JAW);
    const bool gear = what == ZL_HAT || what == ZL_VEST, bare = what == ZL_HAT && !(a.kind == ZK_RIOT || zomBodies.look[a.dress.body].hatT || a.dress.body == ZY_MASCOT || a.dress.body == ZY_BRIDE || a.dress.body == ZY_LIBERTY);
    if (!bare && (gear || zombies.gore > 1)) {
      const float u = what == ZL_HEAD || gear ? 0.f : .5f;
      const vec3 p = lerp(k.j[q.joint], k.j[q.joint2], u);
      ZomBit *b = newBit(ZomBit::LIMB, p, a.v * .6f + dv * r.r(.35f, .8f) + vec3{r.r(-1, 1), r.r(1.6f, 3.6f), r.r(-1, 1)}, q.r * a.scale);
      b->worn = a.worn;
      b->only = bones;
      b->c = lerp(rest.j[q.joint], rest.j[q.joint2], u);
      b->scale = a.scale;
      b->char_ = a.char_;
      b->drip = gear ? 0 : 1.6f;
      if (what != ZL_HEAD && !gear) {  // turned the way the limb was
        const vec3 f = norm(rest.j[q.joint2] - rest.j[q.joint]), g = norm(k.j[q.joint2] - k.j[q.joint]), ax = cross(f, g);
        const float l = len(ax);
        b->q = l < 1e-4f ? qaxis({0, 1, 0}, -a.yaw) : qaxis(ax / l, atan2f(l, dot(f, g)));
      } else
        b->q = qaxis({0, 1, 0}, -a.yaw);
    }
    if (!gear) {
      bleed(k.j[q.joint], norm(dv + vec3{0, .3f, 0}), 1.6f);
      cry(SX_Z_RIP, k.j[q.joint], .7f, r.r(.9f, 1.15f));
    }
    a.lost |= q.bit | q.with;
    if (a.kind == ZK_SKATER && what & ZL_LEGS) a.kind = ZK_SHAMBLER;
    return;
  }
}

void Horde::limpen(Zom &a, vec3 v, vec3 spin, bool dead) {
  const Skel k = skelOf(a);
  int n = a.rag;
  for (int i = 0; i < RAGS && n < 0; i++)
    if (ragOf[i] < 0) n = i;
  if (n < 0) {  // all in use: the one that has lain longest stays as it lies
    float t = -1;
    for (int i = 0; i < RAGS; i++)
      if (const Zom &o = z[ragOf[i]]; o.st == ZS_DEAD && rag[i].t > t) t = rag[i].t, n = i;
    if (n < 0) n = 0;
    Zom &o = z[ragOf[n]];
    o.rag = -1;
    if (o.st == ZS_DEAD) state(o, ZS_CORPSE);
    else state(o, ZS_ROAM);
  }
  if (a.kind == ZK_SKATER && a.st != ZS_DOWN && !(a.lost & ZL_LEGS)) {  // the board goes its own way
    ZomBit *b = newBit(ZomBit::BOARD, a.p + vec3{0, .1f, 0}, a.v + vec3{r.r(-1, 1), 1.5f, r.r(-1, 1)}, .06f);
    b->q = qaxis({0, 1, 0}, -a.yaw);
    a.kind = ZK_RUNNER;
  }
  a.rag = n;
  ragOf[n] = (int)(&a - z);
  rag[n].start(k, v, spin, -1, 1 / 60.f);
  a.limp = k;
  a.skel = -1;
  a.air = false;
  a.shock = 0;
  state(a, dead ? ZS_DEAD : ZS_DOWN);
}

void Horde::die(int i, vec3 at_, vec3 dv, int weapon, int by, bool head) {
  Zom &a = z[i];
  const float l = len(dv);
  vec3 v = a.v * .8f + dv * std::min(1.f, 5.f / (l + 1e-3f)) * (60.f / a.s().mass) * (l > 0 ? 1.f : 0.f);
  if (l > 6) v = a.v * .5f + dv * std::min(1.f, 75.f / a.s().mass);
  if (a.st == ZS_DOWN || a.st == ZS_GETUP) {
    if (a.rag < 0) limpen(a, v, {0, 0, 0}, true);
    else {
      if (rag[a.rag].upT >= 0) rag[a.rag].start(a.limp, v, {0, 0, 0}, -1, 1 / 60.f);
      rag[a.rag].hit(at_, dv * .7f, 1 / 60.f);
      state(a, ZS_DEAD);
    }
  } else {
    const vec3 side = cross(vec3{0, 1, 0}, norm(flat(dv) + vec3{1e-4f, 0, 0}));
    limpen(a, v + vec3{0, .3f + .10f * l, 0}, side * std::min(3.4f, .5f + l * .35f) * (head ? 1.4f : .8f) + vec3{0, r.r(-1.2f, 1.2f), 0}, true);
    if (l > .1f) rag[a.rag].hit(at_, dv * .45f, 1 / 60.f);
  }
  a.glow = 0;
  a.prey = ZT_NOBODY;
  a.by = by;
  cry(SX_Z_DIE, a.p, .55f, a.kind == ZK_BRUTE ? .6f : zomFem(a.dress.body) ? r.r(1.2f, 1.4f) : r.r(.85f, 1.1f));
  const vec3 c = chest(a);
  if (a.kind == ZK_BLOATER) pop(i);
  if (a.kind == ZK_HERALD) {  // every lamp around goes with it
    fx.shine(c, {.2f, 1.6f, .5f}, 26, 1.4f);
    zombies.noise(c, 60);
  }
  if (by == DR_PLAYER) {
    night.killed(a.kind, c, weapon, head);
    if (r.chance(a.kind == ZK_BRUTE || a.kind == ZK_HERALD ? 1.f : .17f)) {
      for (ZomPick &q : pick)
        if (!q.on) {
          q = ZomPick();
          q.on = true;
          q.id = ++ids;
          q.p = a.p + vec3{r.r(-.4f, .4f), 0, r.r(-.4f, .4f)};
          q.p.y = std::max(W.ground(q.p.x, q.p.z, a.p.y + .6f).y, waterY(q.p.x, q.p.z)) + .02f;
          const float d = r.f();
          q.what = d < .62f ? ZomPick::AMMO : d < .88f ? ZomPick::CASH : ZomPick::MED;
          break;
        }
    }
  }
}

void Horde::pop(int i) {
  Zom &a = z[i];
  const vec3 c = chest(a) - vec3{0, .15f, 0};
  cry(SX_Z_POP, c, 1.1f, r.r(.9f, 1.1f));
  if (zombies.gore > 0) {
    fx.burst(c, {0, 2, 0}, 46, 5.5f, {.24f, .02f, .012f}, .95f, .022f, Fx::DROP, 9.8f, 1.3f);
    fx.burst(c, {0, 1, 0}, 16, 2.2f, {.30f, .32f, .07f}, .55f, .30f, Fx::VAPOUR, .3f, 1.4f);
    splat(a.p, 1.9f, 1);
    for (int k = 0; k < 6; k++) splat(a.p + vec3{r.r(-2.6f, 2.6f), 0, r.r(-2.6f, 2.6f)}, r.r(.2f, .6f), .9f);
  }
  for (ZomGas &g : gas)
    if (g.t < 0 || g.t > 8) {
      g.p = {c.x, a.p.y, c.z};
      g.t = 0;
      g.r = 3.1f;
      break;
    }
  if (zombies.gore > 1)
    for (int w : {ZL_ARM_L, ZL_ARM_R, ZL_HEAD, ZL_LEG_L})
      if (r.chance(.7f)) sever(a, w, r.dir() * 5.f + vec3{0, 3, 0});
  a.lost |= ZL_JAW;
  const float d = len(hero.p + vec3{0, 1, 0} - c);
  if (d < 3.4f && !hero.dead) {
    hero.hurt(.16f * (1 - d / 3.6f));
    progress.bitten(.05f);
    player.shake = std::max(player.shake, .35f);
  }
  for (int k = 0; k < ALL; k++)
    if (k != i && z[k].on && z[k].st < ZS_CORPSE && z[k].kind != ZK_BRUTE)
      if (const vec3 e = z[k].p - a.p; dot(e, e) < 5.5f) {
        if (z[k].st < ZS_DOWN && z[k].st != ZS_RISE) limpen(z[k], norm(e) * 3.f + vec3{0, 2, 0}, r.dir() * 2.f, false);
        if (z[k].st == ZS_DEAD || z[k].st == ZS_DOWN) z[k].blood = std::min(1.f, z[k].blood + .3f);
      }
}

bool Horde::harm(int i, ZomPart part, vec3 at_, vec3 dv, float dmg, int weapon, int by) {
  if (i < 0 || i >= ALL) return false;
  Zom &a = z[i];
  if (!a.on || a.st >= ZS_CORPSE || dmg <= 0) return false;
  const float l = len(dv);
  const vec3 dir = l > .01f ? dv / l : vec3{0, 1, 0};
  if (a.st == ZS_DEAD) {  // still falling: it takes what comes
    if (a.rag >= 0) rag[a.rag].hit(at_, dv * std::min(1.f, 70.f / a.s().mass), 1 / 60.f);
    bleed(at_, dir, std::min(1.5f, .4f + dmg));
    a.part[part] += dmg;
    if (zombies.gore > 1 && part != ZP_CHEST && a.part[part] > a.s().limb * 1.3f && r.chance(.6f)) {
      static const int W_[] = {ZL_HEAD, 0, ZL_ARM_L, ZL_ARM_R, ZL_LEG_L, ZL_LEG_R};
      sever(a, W_[part], dv);
    }
    return false;
  }
  const ZomSpec &s = a.s();
  float d = dmg;
  // ---- armour first
  if (part == ZP_HEAD && a.hat > 0 && !(a.lost & ZL_HAT)) {
    a.hat -= dmg;
    fx.sparks(at_, dir * -4.f + vec3{0, 1.5f, 0}, 6);
    cry(SX_Z_ARMOR, at_, .75f, r.r(.9f, 1.15f));
    if (a.hat <= 0) sever(a, ZL_HAT, dv + vec3{0, 3, 0});
    a.flinch = flat(dir) * .8f;
    if (a.st == ZS_STRIKE) state(a, ZS_ROAM);
    return false;
  }
  if (part == ZP_CHEST && a.vest > 0 && !(a.lost & ZL_VEST)) {
    a.vest -= dmg;
    d = dmg * .22f;
    fx.sparks(at_, dir * -3.f, 4);
    cry(SX_Z_ARMOR, at_, .6f, r.r(.7f, .9f));
    if (a.vest <= 0) sever(a, ZL_VEST, dv + vec3{0, 2, 0});
  } else {
    bleed(at_, dir, std::min(2.2f, .5f + dmg));
    cry(SX_Z_FLESH, at_, std::min(.9f, .35f + dmg * .4f), r.r(.85f, 1.15f));
  }
  const float limb = s.limb;
  a.part[part] += dmg;
  a.blood = std::min(1.f, a.blood + .05f + .08f * dmg);
  if (part == ZP_HEAD) d *= s.headK;
  if (part >= ZP_ARM_L) d *= part >= ZP_LEG_L ? .45f : .35f;
  // ---- what comes off
  const bool cut = a.part[part] > limb * r.r(.85f, 1.25f);
  if (cut && part >= ZP_ARM_L && zombies.gore > 0) {
    const bool lft = part == ZP_ARM_L || part == ZP_LEG_L, arm = part <= ZP_ARM_R;
    const int low = arm ? (lft ? ZL_FORE_L : ZL_FORE_R) : (lft ? ZL_SHIN_L : ZL_SHIN_R), all = arm ? (lft ? ZL_ARM_L : ZL_ARM_R) : (lft ? ZL_LEG_L : ZL_LEG_R);
    const bool whole = a.lost & low || r.chance(.45f) || dmg > limb * 1.6f;
    const bool stood = !a.legless();
    sever(a, whole ? all : low, dv);
    a.part[part] = 0;
    d += .12f;
    if (!arm && stood && a.hp > d) {  // down it goes, and comes on crawling
      a.hp -= d;
      a.v = a.v * .5f;
      limpen(a, a.v + dv * .15f, cross(vec3{0, 1, 0}, yawDir(a.yaw)) * 1.8f, false);
      a.hunts = true;
      return false;
    }
  }
  if (part == ZP_HEAD && !(a.lost & ZL_JAW) && a.hp > d && zombies.gore > 0 && r.chance(.3f)) sever(a, ZL_JAW, dv);
  if (part == ZP_HEAD && a.hp > d) sever(a, ZL_HAT, dv + vec3{0, 2, 0});
  a.hp -= d;
  if (a.goalT <= 0 && by == DR_PLAYER) a.goal = hero.p, a.goalT = 12;
  a.hunts = true;
  if (a.hp <= 0) {
    const bool head = part == ZP_HEAD;
    if (head && zombies.gore > 1 && !(a.lost & ZL_HEAD) && (dmg >= .6f || a.part[ZP_HEAD] > .9f || r.chance(.3f))) {
      if (r.chance(.55f))
        sever(a, ZL_HEAD, dv + vec3{0, 1.5f, 0});
      else {  // there is nothing left to fly
        const vec3 h = skelOf(a).j[J_HEAD];
        sever(a, ZL_JAW, dv);
        a.lost |= ZL_HEAD | ZL_HAT | ZL_JAW;
        bleed(h, dir, 2.6f);
        bleed(h, dir * .4f + vec3{0, .8f, 0}, 2.f);
        for (int k = 0; k < 3; k++) newBit(ZomBit::CLOD, h, dv * .3f + r.dir() * 2.f + vec3{0, 2.5f, 0}, .02f)->scale = -.16f;  // below 0: of bone
        cry(SX_Z_RIP, h, .9f, .85f);
      }
    }
    if (zombies.gore > 1 && dmg > 2.2f && part == ZP_CHEST)
      for (int w : {ZL_ARM_L, ZL_ARM_R}) if (r.chance(.4f)) sever(a, w, dv);
    die(i, at_, dv, weapon, by, head);
    return true;
  }
  // ---- it gives way, or not
  const float give = std::min(1.f, (.35f + dmg * .7f) * std::min(1.3f, 75.f / s.mass));
  a.flinch = a.flinch * .3f + flat(dir) * give;
  if (len(a.flinch) > 1) a.flinch = norm(a.flinch);
  a.v += flat(dv) * (.10f * std::min(1.f, 70.f / s.mass));
  if (a.st == ZS_HOLD || (a.st == ZS_STRIKE && give > .45f) || (a.st == ZS_SCREAM && give > .4f)) state(a, ZS_ROAM), a.cool = std::max(a.cool, .5f);
  if (l * (70.f / s.mass) > 5.2f && a.st != ZS_RISE && a.st != ZS_DOWN && a.st != ZS_GETUP) limpen(a, a.v + dv * std::min(1.f, 62.f / s.mass) + vec3{0, 1, 0}, cross(vec3{0, 1, 0}, dir) * 2.f, false);
  else if (a.st == ZS_DOWN && a.rag >= 0) rag[a.rag].hit(at_, dv * .5f, 1 / 60.f);
  return false;
}

void Horde::limps(float dt) {  // sixty times a second is enough for the dead
  for (int n = 0; n < RAGS; n++) {
    const int i = ragOf[n];
    if (i < 0) continue;
    if ((n + tick) & 1) continue;
    Zom &a = z[i];
    Ragdoll &g = rag[n];
    g.step(dt * 2);
    const Look &lk = zomBodies.look[a.dress.body];
    a.limp = g.skel(lk);
    a.p = a.limp.j[J_PELVIS];
    a.p.y = std::max(W.ground(a.p.x, a.p.z, a.p.y + .3f).y, a.p.y - 1.f);
    a.v = g.vel(dt * 2);
    if (g.slam > 7.5f) {
      cry(SX_Z_BONE, a.p, sat(g.slam / 16), r.r(.8f, 1.1f));
      splat(a.p, .3f + g.slam * .02f, .9f);
      if (a.st == ZS_DOWN && g.slam > 13) die(i, a.p, {0, 0, 0}, -1, a.by, false);
      else if (a.st == ZS_DOWN && g.slam > 9 && !(a.lost & ZL_LEGS) && r.chance(.4f)) sever(a, r.chance(.5f) ? ZL_SHIN_L : ZL_SHIN_R, {0, 1, 0});
      g.slam = 0;
    }
    if (a.st == ZS_DEAD) {
      if (g.settled() || a.t > 6) {
        state(a, ZS_CORPSE);
        a.rag = -1;
        ragOf[n] = -1;
        g.on = false;
      }
    } else if (a.st == ZS_DOWN && (g.settled() || a.t > 4)) {
      if (a.legless()) {  // no use in standing up
        a.rag = -1;
        ragOf[n] = -1;
        const vec3 up = a.limp.j[J_CHEST] - a.limp.j[J_PELVIS];
        a.yaw = atan2f(up.z, up.x);
        a.p = a.limp.j[J_PELVIS];
        a.p.y = std::max(W.ground(a.p.x, a.p.z, a.p.y + .3f).y, carsGround(a.p, a.p.y + .3f, nullptr));
        a.v = {};
        state(a, ZS_ROAM);
      } else {
        g.rise();
        state(a, ZS_GETUP);
      }
    } else if (a.st == ZS_GETUP) {
      if (a.t > .3f) g.step(dt * (.4f + .5f * a.rage));  // slower than the living, unless they are in a hurry
      if (g.standing()) {
        a.p = g.foot;
        a.yaw = g.yaw;
        a.v = {};
        a.rag = -1;
        ragOf[n] = -1;
        state(a, ZS_ROAM);
        a.cool = .4f;
      }
    }
  }
}

void Horde::bits(float dt) {
  for (ZomBit &b : bit) {
    if (!b.on) continue;
    b.t += dt;
    if (b.t > (b.what == ZomBit::CLOD ? 7 : 28) || dot(b.p - hero.p, b.p - hero.p) > 110 * 110) {
      b.on = false;
      continue;
    }
    if (b.t > 26 && b.what == ZomBit::LIMB) b.p.y -= dt * .12f;
    if (b.rest) continue;
    b.v.y -= 9.8f * dt;
    const float l = len(b.v);
    vec3 d = b.v * dt;
    if (l > .5f) {
      const float t = W.ray(b.p, b.v / l, l * dt + b.r, true);
      if (t < l * dt + b.r) {
        const vec3 s = b.v;
        d = b.v / l * std::max(0.f, t - b.r);
        b.v = {-s.x * .25f, s.y * .5f, -s.z * .25f};
      }
    }
    b.p += d;
    const float a = len(b.w);
    if (a > .01f) b.q = qnorm(qmul(qaxis(b.w / a, a * dt), b.q));
    if (b.drip > 0 && b.t < b.drip && r.chance(dt * 24)) {
      fx.burst(b.p, b.v * .3f, 2, .5f, {.26f, .010f, .008f}, .9f, .012f, Fx::DROP, 9.8f, .7f);
      if (r.chance(.3f)) splat(b.p, r.r(.04f, .12f), .9f);
    }
    const float wy = waterY(b.p.x, b.p.z), g = std::max(W.ground(b.p.x, b.p.z, b.p.y + .15f).y, carsGround(b.p, b.p.y + .15f, nullptr));
    if (b.p.y < wy) {
      if (b.v.y < -2) fx.splash(b.p, .4f);
      b.on = false;
      continue;
    }
    if (b.p.y - b.r < g) {
      b.p.y = g + b.r;
      if (b.v.y < -1.2f) {
        cry(b.what == ZomBit::LID ? SX_Z_LID : b.what == ZomBit::ROCK ? SX_DEBRIS : b.what == ZomBit::BOARD ? SX_DROP : b.what == ZomBit::LIMB ? SX_Z_FLESH : SX_STEP_SOFT, b.p, sat(-b.v.y * .10f), r.r(.8f, 1.2f));
        if (b.what == ZomBit::LIMB && b.drip > 0) splat(b.p, r.r(.10f, .24f), .9f);
        if (b.what == ZomBit::ROCK) {
          fx.dust(b.p, {0, .6f, 0}, .8f);
          b.by = -1;
        }
      }
      b.v = {b.v.x * .55f, b.v.y < -1.2f ? -b.v.y * (b.what == ZomBit::LID ? .34f : .22f) : 0, b.v.z * .55f};
      b.w *= .5f;
      if (fabsf(b.v.y) < .05f && l < .6f) {
        b.rest = true;
        if (b.what == ZomBit::LID || b.what == ZomBit::BOARD) {  // lies flat
          const vec3 f = qrot(b.q, {1, 0, 0});
          b.q = qaxis({0, 1, 0}, -atan2f(f.z, f.x));
          b.p.y = g + (b.what == ZomBit::LID ? .02f : .10f);
        }
      }
    }
    if (b.what == ZomBit::ROCK && b.by == -9 && !hero.dead) {  // thrown at him
      const vec3 e = hero.p + vec3{0, .9f, 0} - b.p;
      if (dot(e, e) < 1.1f) {
        b.by = -1;
        if (hero.mode == PM_CAR && hero.veh >= 0)
          cars.hurt(hero.veh, b.p, norm(b.v), .12f, -1);
        else {
          hero.hurt(.20f);
          player.thrown(flat(b.v) * .45f + vec3{0, 2, 0}, {0, 1, 0});
        }
        player.shake = std::max(player.shake, .6f);
        noiseAt(SX_THUD, b.p, 1);
      } else
        for (const Vehicle &c : cars.v)
          if (carNear(c, b.p, .2f)) {
            vec3 n;
            if (carBall(c, b.p, .25f, n) > 0) {
              cars.hurt(c.id, b.p, norm(b.v), .10f, -1);
              noiseAt(SX_CRASH, b.p, .5f, 1.2f);
              b.v = b.v * -.2f;
              b.by = -1;
              break;
            }
          }
    }
  }
}

void Horde::gases(float dt) {
  for (ZomGas &g : gas) {
    if (g.t < 0) continue;
    g.t += dt;
    if (g.t > 8) {
      g.t = -1;
      continue;
    }
    if (r.chance(dt * 22 * (1 - g.t / 9))) {
      const float a = r.r(0, TAU), d = g.r * sqrtf(r.f());
      fx.burst(g.p + vec3{cosf(a) * d, r.r(.1f, 1.3f), sinf(a) * d}, {0, .12f, 0}, 1, .15f, {.24f, .29f, .06f}, .34f, .62f, Fx::VAPOUR, -.02f, 2.6f);
    }
    if (g.t > .3f && !hero.dead && len(flat(hero.p - g.p)) < g.r && fabsf(hero.p.y - g.p.y) < 1.8f && hero.mode != PM_CAR) {
      progress.bitten(.035f * dt);
      hero.hurt(.030f * dt);
    }
  }
}

void Horde::picks(float dt) {
  for (ZomPick &q : pick) {
    if (!q.on) continue;
    q.t += dt;
    if (q.t > 60) {
      q.on = false;
      continue;
    }
    if (hero.dead || q.t < .4f || len(flat(hero.p - q.p)) > 1.1f + (hero.mode == PM_CAR ? 1.2f : 0) || fabsf(hero.p.y - q.p.y) > 1.6f) continue;
    if (q.what == ZomPick::MED) {
      if (progress.medkits >= Progress::MEDKITS) continue;
      progress.medkits++;
      gDash.hint("Medkit", 1.6f);
      snd.play(SX_CATCH, .6f);
    } else if (q.what == ZomPick::CASH) {
      const int n = 5 * (2 + r.i(9));
      hero.cash += n;
      gDash.hint(fmt("$%d. Nobody is going to ask.", n), 1.6f);
      snd.play(SX_CASH, .5f);
    } else {  // for one of the guns he owns, first of all the one in his hand
      int w = -1, n = 0;
      for (int k = WP_PISTOL; k < WP_N; k++)
        if (hero.has[k] && (k == hero.weapon || r.i(++n) == 0) && (w != hero.weapon || w < WP_PISTOL)) w = k;
      if (w < 0) continue;
      if (!arsenal.add(w, std::max(1, (int)(WEAPON[w].box * r.r(.35f, .6f))))) continue;  // his pockets are full: it stays there
      gDash.hint("Ammunition", 1.6f);
      snd.play(SX_RELOAD, .5f);
    }
    q.on = false;
  }
}
