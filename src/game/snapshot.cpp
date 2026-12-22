// GRIDLOCK '02 - one instant of the world, for drawing and replays
#include "game/snapshot.h"

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "world/events.h"
#include "people/skeleton.h"
#include "vehicles/vehicle.h"

// ---- one instant of the world -----------------------------------------------
void mixSnap(Snap &o, const Snap &a, const Snap &b, float t) {
  const Snap &n = t < .5f ? a : b;
  float jump = len(a.pos - b.pos) > 6 ? 1.f : t;
  o.t = lerp(a.t, b.t, t);
  o.hour = n.hour;
  for (int i = 0; i < J_N; i++) o.sk.j[i] = lerp(a.sk.j[i], b.sk.j[i], jump);
  o.boardP = lerp(a.boardP, b.boardP, jump);
  o.boardQ = qlerp(a.boardQ, b.boardQ, t);
  o.pos = lerp(a.pos, b.pos, jump);
  o.vel = lerp(a.vel, b.vel, t);
  o.up = norm(lerp(a.up, b.up, t));
  o.heading = lerpAng(a.heading, b.heading, t);
  o.shake = lerp(a.shake, b.shake, t);
  o.flags = n.flags;
  o.mode = n.mode;
  o.veh = n.veh;
  o.item = n.item;
  o.aim = lerp(a.aim, b.aim, t);
  o.arm = n.arm;
  if ((a.item & ITEM_WEAPON) == (b.item & ITEM_WEAPON) && len(a.arm.dir) > .5f && len(b.arm.dir) > .5f) {
    o.arm.dir = norm(lerp(a.arm.dir, b.arm.dir, t));
    o.arm.up = norm(lerp(a.arm.up, b.arm.up, t));
    if (a.arm.reload >= 0 && b.arm.reload >= 0) o.arm.reload = lerp(a.arm.reload, b.arm.reload, t);
    o.arm.turn = lerpAng(a.arm.turn, b.arm.turn, t);
    o.arm.work = lerp(a.arm.work, b.arm.work, t);
    o.arm.glow = lerp(a.arm.glow, b.arm.glow, t);
  }
  for (int i = 0; i < NPC_ALL; i++) {
    const NpcS &x = a.npc[i], &y = b.npc[i];
    NpcS &z = o.npc[i];
    float k = x.id != y.id || len(x.p - y.p) > 2 ? 1 : t;
    z = y;
    if (k < 1) {
      z.p = lerp(x.p, y.p, k);
      z.yaw = lerpAng(x.yaw, y.yaw, k);
      z.phase = lerp(x.phase, y.phase, k);
      z.speed = lerp(x.speed, y.speed, k);
      z.react = lerp(x.react, y.react, k);
      z.cheer = lerp(x.cheer, y.cheer, k);
      z.phone = lerp(x.phone, y.phone, k);
      z.talk = lerp(x.talk, y.talk, k);
      z.clap = lerp(x.clap, y.clap, k);
      z.gaze = lerp(x.gaze, y.gaze, k);
      z.a = lerp(x.a, y.a, k);
      z.b = lerp(x.b, y.b, k);
      z.pet = lerp(x.pet, y.pet, k);
      z.petYaw = lerpAng(x.petYaw, y.petYaw, k);
      z.petPh = lerp(x.petPh, y.petPh, k);
    }
  }
  for (int i = 0; i < FAR_N; i++) {
    const FarS &x = a.far[i], &y = b.far[i];
    o.far[i] = y;
    if (x.link == y.link && x.id == y.id && fabsf(x.s - y.s) < 2) o.far[i].s = lerp(x.s, y.s, t);
  }
  for (int i = 0; i < BIRD_N; i++) {
    const BirdS &x = a.bird[i], &y = b.bird[i];
    float k = len(x.p - y.p) > 3 ? 1 : t;
    o.bird[i] = {lerp(x.p, y.p, k), lerpAng(x.yaw, y.yaw, k), lerp(x.flap, y.flap, k), lerp(x.fly, y.fly, k), lerp(x.peck, y.peck, k)};
  }
  for (int i = 0; i < VEH_MAX; i++) {
    const VehS &x = a.veh_[i], &y = b.veh_[i];
    VehS &z = o.veh_[i];
    z = t < .5f && x.kind >= 0 ? x : y;
    if (x.kind < 0 || y.kind < 0 || x.gen != y.gen || len(x.p - y.p) > 4) continue;
    z.p = lerp(x.p, y.p, t);
    z.q = qlerp(x.q, y.q, t);
    z.steer = lerp(x.steer, y.steer, t);
    z.spinF = lerp(x.spinF, y.spinF, t);
    z.spinR = lerp(x.spinR, y.spinR, t);
    for (int k = 0; k < 4; k++) z.susp[k] = lerp(x.susp[k], y.susp[k], t);
    z.lean = lerp(x.lean, y.lean, t);
    for (int k = 0; k < 10; k++) z.ex[k] = lerp(x.ex[k], y.ex[k], t);
    z.rpm = lerp(x.rpm, y.rpm, t);
    z.burn = lerp(x.burn, y.burn, t);
  }
  for (int i = 0; i < DEB_N; i++) {
    const DebS &x = a.deb[i], &y = b.deb[i];
    o.deb[i] = y;
    if (x.mesh == y.mesh && len(x.p - y.p) < 3) {
      o.deb[i].p = lerp(x.p, y.p, t);
      o.deb[i].q = qlerp(x.q, y.q, t);
    }
  }
  {
    const LawS &x = a.law, &y = b.law;
    o.law = y;
    if (x.heli && y.heli && len(x.p - y.p) < 4) {
      o.law.p = lerp(x.p, y.p, t);
      o.law.beam = lerp(x.beam, y.beam, t);
      o.law.q = qlerp(x.q, y.q, t);
      o.law.rotor = lerp(x.rotor, y.rotor, t);
    }
  }
  for (int i = 0; i < RAG_ALL; i++) {
    const RagS &x = a.rag[i], &y = b.rag[i];
    o.rag[i] = y;
    if (x.npc == y.npc && y.npc >= 0 && len(x.k.j[0] - y.k.j[0]) < 3)
      for (int j = 0; j < J_N; j++) o.rag[i].k.j[j] = lerp(x.k.j[j], y.k.j[j], t);
  }
}

void Hero::hurt(float a) {
  if (dead) return;
  float s = std::min(armor, a * .7f);
  armor -= s;
  hp -= a - s;
  if (hp <= 0) {
    hp = 0;
    dead = true;
    deadT = 0;
    gEvents.push(EV_WASTED, p);
  }
}
