// GRIDLOCK '02 - one tick of every vehicle
#include "physics/vehicle_step.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "render/view.h"
#include "map/jersey.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "physics/hulls.h"
#include "physics/contacts.h"
#include "physics/bending.h"
#include "physics/debris.h"
#include "physics/impulses.h"
#include "physics/driving.h"
#include "physics/damage.h"
#include "physics/bike_air.h"

// ---- one tick of every vehicle ----------------------------------------------
void Garage::step(float dt) {
  std::vector<Shell> &sh = crash.sh;
  sh.resize(VEH_MAX);
  crash.act.clear();
  crash.con.hit.clear();
  bool on_[VEH_MAX] = {};
  debris.step(dt);  // on_: in motion this tick
  for (Vehicle &c : v) {
    if (!c.on) continue;
    upkeep(c, dt);
    if (c.mode != VM_SIM) {
      if (c.soft && c.s().cls == VC_CAR) bendStep(c, {0, 0, 0}, dt);
      continue;
    }
    bool asked = fabsf(c.in.thr) > .02f || (c.driver == DR_PLAYER && fabsf(c.in.steer) > .02f) || c.soft || c.in.jump;
    if (c.driver == DR_NONE) {
      c.in = VehCtl();
      c.in.hand = true;
      asked = c.soft;
    }
    if (len(c.v) < .09f && len(c.w) < .09f && !asked && (c.idle > 0 || c.contact[0] || c.contact[2] || c.up().y < .5f || c.s().cls != VC_CAR))
      c.idle += dt;
    else
      c.idle = 0;
    if (c.idle > .8f && c.s().cls == VC_CAR) {
      c.v = c.w = {0, 0, 0};
      for (float &q : c.wv) q = 0;
      if (c.driver == DR_NONE) c.mode = VM_PARKED;
      c.rpm = damp(c.rpm, c.engine ? 850.f : 0.f, 8, dt);
      c.thr = 0;
      c.lights = (c.lights & ~(VL_BRAKE | VL_HORN | VL_HEAD)) | (c.in.brk > .1f ? VL_BRAKE : 0) | (c.in.horn || c.stuck > 0 ? VL_HORN : 0) |
                 (gEnv.lamps() && c.engine ? VL_HEAD : 0);
      continue;
    }
    if (c.s().cls == VC_CAR) {
      sh[c.id].pose(c);
      driveCar(sh[c.id], dt);
    } else
      bikeStep(c, dt);
    if (!c.on) continue;
    sh[c.id].set(c);
    crash.act.push_back(c.id);
    on_[c.id] = true;
  }
  // contacts. A sleeping or lane-bound vehicle that is touched hard enough joins in; touched gently it stands like a wall
  auto &hits = crash.con.hit;
  bool done[VEH_MAX] = {};
  for (size_t k = 0; k < crash.act.size(); k++) {
    int i = crash.act[k];
    Shell &a = sh[i];
    done[i] = true;
    for (Vehicle &o : v) {
      if (!o.on || done[o.id]) continue;
      float R = a.h->R + gHull[o.kind].R;
      vec3 d = o.p - a.O;
      if (dot(d, d) > R * R) continue;
      Shell &b = sh[o.id];
      if (!on_[o.id]) {
        b.set(o);
        b.fix();
      }
      size_t from = hits.size();
      crash.con.pair(a, b);
      if (on_[o.id]) continue;
      float hard = 0;
      for (size_t q = from; q < hits.size(); q++) hard = std::max(hard, -dot(a.vel(hits[q].p) - o.v, hits[q].n));
      if (hard > .22f) {
        if (o.mode == VM_RAIL) {
          o.lane = -1;
          o.in = VehCtl();
          o.in.brk = 1;
        }
        o.mode = VM_SIM;
        o.idle = 0;
        b.pose(o);
        crash.act.push_back(o.id);
        on_[o.id] = true;
      }
    }
    if (a.c->s().cls == VC_CAR) crash.con.world(a);
  }
  solve(dt);
  people(dt);
}

void Garage::solve(float dt) {
  resolve(crash.con.hit, dt);
  for (int i : crash.act) {
    Shell &s = crash.sh[i];
    Vehicle &c = *s.c;
    bool car = c.s().cls == VC_CAR;
    if (!(dot(c.v, c.v) < 2e4f) || !(dot(c.w, c.w) < 1e4f)) {
      c.v = c.w = {0, 0, 0};
      c.q = qaxis({0, 1, 0}, atan2f(-s.X.z, s.X.x));
      if (!(dot(c.v + s.move, s.move) < 1e4f)) s.move = {0, 0, 0};
    }
    if (float l = len(s.move); l > .14f && !s.deep) s.move *= .14f / l;  // eased apart over a few ticks: half a metre in one looked like a jump
    if (car) {
      float l = len(c.w);
      if (l > 9) {
        c.w *= 9 / l;
        l = 9;
      }
      if (l > 1e-5f) c.q = qnorm(qmul(qaxis(c.w / l, l * dt), c.q));
      c.p = s.G + c.v * dt + s.move - c.up() * c.s().cgY;
      float g = terrainY(c.p.x, c.p.z);
      if (c.p.y < g - 2.5f) {
        c.p.y = g + .3f;
        c.v = {0, 0, 0};
      }
    } else
      c.p += s.move;
    if (car && c.soft) bendStep(c, s.turnIn(c.v - s.v0), dt);
    suffer(s, s.foe >= 0 ? v[s.foe].driver : c.driver);
    debris.kick(s);
  }
}

void Garage::write(Snap &s) const {
  for (int i = 0; i < VEH_MAX; i++) {
    const Vehicle &c = v[i];
    VehS &o = s.veh_[i];
    if (!c.on) {
      o.kind = -1;
      continue;
    }
    o.p = c.p;
    o.q = c.q;
    o.col = c.col;
    o.door = c.door;
    o.steer = c.steer;
    o.spinF = c.spin[0];
    o.spinR = c.spin[2];
    for (int k = 0; k < 4; k++) {
      o.susp[k] = c.susp[k];
      o.slide = k ? std::max(o.slide, c.slip[k]) : c.slip[k];
    }
    o.lean = c.lean;
    o.rpm = c.rpm;
    o.burn = c.burn;
    o.kind = (int16_t)c.kind;
    o.dent = (int16_t)c.dent;
    o.gen = c.gen;
    o.broken = c.broken;
    o.loose = c.loose;
    o.lights = c.lights | (c.siren ? VL_SIREN : 0);
    o.driver = (int8_t)c.driver;
    if (c.s().cls != VC_CAR) bikeWrite(c, o);
  }
  debris.write(s);
  for (const Vehicle &c : v)
    if (c.on) {
      VehS &o = s.veh_[c.id];
      o.thr = c.in.thr != 0 ? c.in.thr : c.thr;
      o.gear = (int8_t)(c.mode == VM_SIM ? c.gear : -1);
      o.engine = c.engine;
    }
}
