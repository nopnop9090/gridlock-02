// GRIDLOCK '02 - cars against people, tricks on two wheels
#include "player/stunts.h"

#include <algorithm>
#include <string>

#include "core/math.h"
#include "core/random.h"
#include "world/events.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "ui/dash.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "physics/hulls.h"
#include "physics/bending.h"
#include "physics/debris.h"
#include "physics/vehicle_step.h"
#include "physics/bike.h"
#include "skate/skater.h"
#include "skate/skater_step.h"
#include "replay/recorder.h"
#include "replay/moments.h"

// ---- cars against people ----------------------------------------------------
// Reads where everybody stood in the last recorded instant and reports who was struck. Whoever owns the person decides what happens to them; the car only feels
// the weight.
void Garage::people(float dt) {
  static float quiet[NPC_ALL + 1] = {};
  for (float &q : quiet) q = std::max(0.f, q - dt);
  if (!recd.count) return;
  const Snap &s = recd.at(recd.count - 1);
  bool walking = (hero.mode == PM_FOOT || hero.mode == PM_BOARD) && !hero.dead;
  for (int i : crash.act) {
    Shell &c = crash.sh[i];
    if (len(c.c->v) < .8f || !c.c->on) continue;
    c.pose(*c.c);
    auto test = [&](int slot, int who, vec3 p) {
      if (quiet[slot] > 0 || p.x < c.lo.x - .4f || p.x > c.hi.x + .4f || p.z < c.lo.z - .4f || p.z > c.hi.z + .4f || p.y > c.hi.y || p.y + 1.7f < c.lo.y)
        return;
      vec3 n;
      float d;
      bool in = false;
      for (float h : {.55f, .95f, .25f})
        if ((in = c.inside(c.local(p + vec3{0, h, 0}), c.turnIn(c.vel(p) * -1.f), .24f, n, d, true))) {
          p.y += h;
          break;
        }
      if (!in) return;
      n = c.X * n.x + c.Y * n.y + c.Z * n.z;
      float v = dot(c.vel(p), n);
      if (v < .9f) return;
      quiet[slot] = .7f;
      gEvents.push(EV_PED_HIT, p, v, who, c.c->driver);
      c.push(p, n * (-70 * v * .8f));
      noiseAt(SX_THUD, p, .25f + .6f * sat(v / 14), .85f);
      if (v > 7 && c.c->s().cls == VC_CAR) {
        float full = 0;
        dent(*c.c, -1, c.local(p), c.turnIn(-n), clampf(v * .004f, .02f, .09f), full);
      }
    };
    for (int k = 0; k < NPC_ALL; k++) {
      const NpcS &n = s.npc[k];
      if (n.id < 0 || n.pose == PK_RAGDOLL || n.pose == PK_FALLEN || n.pose == PK_DRIVE || n.pose == PK_ENTER) continue;
      test(k, k, n.p);
    }
    if (walking && hero.veh != i) test(NPC_ALL, PED_HERO, hero.p);
  }
}

// ---- tricks on two wheels ---------------------------------------------------
void bikeCue(int ev) {
  stuntTick();
  if (!sk8.cb.on && (ev == 0 || ev == 2) && !(sk8.rec.valid && sk8.rec.ev.size() && sk8.rec.ev.back().type == 0 && sk8.tick - sk8.rec.t0 < 400)) {
    sk8.rec = TrickRec();
    sk8.rec.valid = true;
    sk8.rec.t0 = std::max(recd.oldest(), sk8.tick - (ev == 2 ? 30 : 12));
  }
  sk8.event(ev);
}

void bikeTrick(const std::string &name, float pts, bool fresh) {
  stuntTick();
  if (!sk8.rec.valid) bikeCue(2);
  sk8.trick(name, pts, fresh || !sk8.cb.mult);
}

void bikeDown() {
  if (!sk8.cb.on) return;
  stuntTick();
  sk8.event(3);
  sk8.saveRec(false);
}  // back on the ground after a small drop: nothing gained, but the tape knows

void bikeHold(float ptsPerSec, float dt) {
  if (sk8.cb.on) {
    sk8.tired += dt;
    sk8.cb.base += ptsPerSec * sk8.stale() * dt;
    sk8.cb.timer = COMBO_T;
  }
}

void bikeLand(bool clean) {
  stuntTick();
  sk8.event(3);
  if (!sk8.cb.on) {
    sk8.rec.valid = false;
    return;
  }
  sk8.cb.timer = COMBO_T;
  if (clean) {
    sk8.cb.base *= 1.1f;
    sk8.popup("Clean!", {.55f, 1, .62f, 1}, 20, 1);
  } else {
    sk8.cb.base *= .75f;
    bikeNote("Sketchy");
  }
  sk8.saveRec(false);
}

void bikeBail(const char *why) {
  stuntTick();
  if (!sk8.rec.valid || !sk8.cb.on) {
    sk8.rec = TrickRec();
    sk8.rec.valid = true;
    sk8.rec.t0 = std::max(recd.oldest(), sk8.tick - 70);
  }
  sk8.event(4);
  sk8.saveRec(true, why);
  if (sk8.cb.on && sk8.cb.base >= 50) sk8.popup("COMBO LOST", {1, .35f, .25f, 1}, 24);
  sk8.cb = Combo();
  sk8.rec.valid = false;
  sk8.banner = why;
  sk8.bannerT = 0;
  sk8.bannerKind = 3;
  sk8.shake = .5f;
}

void stuntStep(float dt) {
  static bool held = false;
  stuntWatch(dt);
  sk8.tick = recd.count;
  if (hero.mode == PM_BOARD) return;
  sk8.bannerT += dt;
  sk8.lastBankT += dt;
  sk8.shake = damp(sk8.shake, 0, 5, dt);
  for (auto &p : sk8.pops) p.t += dt;
  while (!sk8.pops.empty() && sk8.pops[0].t > sk8.pops[0].life) sk8.pops.erase(sk8.pops.begin());
  sk8.manual = false;
  sk8.st = SK_GROUND;
  sk8.pos = hero.p;
  const Bike *b = hero.mode == PM_BIKE && hero.veh >= 0 && gBikes[hero.veh].gen == cars.v[hero.veh].gen ? &gBikes[hero.veh] : nullptr;
  bool busy = false;
  if (b) {
    if (b->mode == BM_GRIND) {
      sk8.st = SK_GRIND;
      sk8.bal = b->bal;
      busy = true;
    }
    if (b->man) {
      sk8.manual = true;
      sk8.mBal = b->man > 0 && cars.v[hero.veh].s().cls == VC_MOTO ? b->mBal : -b->mBal;
      busy = true;
    }
    if (b->mode == BM_AIR || b->mode == BM_WALL || b->burn > .5f || b->slideD > 6) busy = true;
  }
  if (held && !busy && sk8.cb.on) {
    stuntTick();
    sk8.event(3);
    sk8.cb.timer = COMBO_T;
    sk8.saveRec(false);
  }
  held = b && (b->man || b->burn > .5f || b->slideD > 6);
  if (sk8.cb.on && !busy && (sk8.cb.timer -= dt) <= 0) {
    long v = (long)sk8.cb.base * std::max(1, sk8.cb.mult);
    int m = sk8.cb.mult;
    sk8.bank();
    sk8.rec.valid = false;
    if (hero.mode == PM_CAR && v >= 200) {
      hero.cash += v / 10;
      if (m > 1) gDash.say(fmt("STYLE x%d", m), "+$" + commas(v / 10), 0x7ae0ff, 2.6f);
      snd.play(SX_CASH, .4f);
    }
    gEvents.push(EV_TRICK, hero.p, (float)v, hero.veh, 0);
  }
}
