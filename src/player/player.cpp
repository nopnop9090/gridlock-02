// GRIDLOCK '02 - the player: state and changing over
#include "player/player.h"

#include <algorithm>
#include <cstdint>

#include "core/math.h"
#include "world/events.h"
#include "people/skeleton.h"
#include "people/gait.h"
#include "people/poses.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/car_art.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "people/ragdoll.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "vehicles/riders.h"
#include "skate/skater.h"
#include "skate/skater_step.h"

Look crewOf(const Vehicle &c) {
  if (c.s().cls == VC_CAR) return CarArt::crewLook(c.gen, c.driver);
  VehS o;
  o.gen = c.gen;
  o.kind = (int16_t)c.kind;
  o.driver = (int8_t)c.driver;
  o.col = c.col;
  return driverLook(o);
}  // the person seen at the controls, for when he is pulled out

// ---- state ------------------------------------------------------------------
void Player::blend(float d) {
  from = loc;
  mixT = 0;
  mixD = d;
}

void Player::go(Act a, float d, float b) {
  act = a;
  actT = 0;
  actD = d;
  blend(b);
}

void Player::mode(PMode m) {
  hero.mode = m;
  sinceMode = 0;
  deckBuf = 0;
  disarm();
}

// ---- changing over from one way of getting about to another -----------------
void Player::place(vec3 p, float yaw) {
  hero.p = p;
  hero.p.y = floorAt(p, p.y + .5f);
  hero.v = hv = {0, 0, 0};
  hero.yaw = yaw;
  vy = visY = 0;
  ground = true;
  plat = -1;
  phase = 0;
  footL = footR = 0;
  lean = acc = 0;
}

void Player::toFoot(vec3 p, float yaw) {
  mode(PM_FOOT);
  slide = {0, 0, 0};
  hero.veh = -1;
  place(p, yaw);
  act = A_MOVE;
  actT = 0;
  clip = nullptr;
  aiming = false;
  aimW = 0;
  mixD = 0;
  loc = solveBody(moveBody({0, 0, 0}, 0, Move(), look, clock));
  sk = world(loc);
}

void Player::toBoard() {
  float v = std::min(len(flat(hero.v)), 7.f);
  mode(PM_BOARD);
  board = true;
  aiming = false;
  aimW = 0;
  sk8.respawn(hero.p, hero.yaw);
  sk8.vel = yawDir(hero.yaw) * std::max(v, 1.2f);
  sk8.fade = 1;
  sk8.pushT = .10f;
  sk8.manDead = true;
  snd.play(SX_LAND, .4f);
}  // SHIFT still held from the sprint is no manual

void Player::leaveBoard() {
  vec3 v = flat(sk8.vel);
  float y = sk8.yaw;
  Skel k = sk8.sk;
  hero.v = v;
  toFoot(sk8.pos, y);
  hv = v;
  board = true;
  loc = moved(k, hero.p, y, {0, 0, 0}, 0);
  blend(.28f);
  snd.play(SX_CATCH, .6f);
}

// Straight into the seat; the harness and missions use it.
void Player::enter(int i) {
  Vehicle &c = cars.v[i];
  if (c.driver > 0) gEvents.push(EV_JACK, c.p, 0, i, 0);
  target = i;
  takeWheel();
  wire = 0;
}

void Player::takeWheel() {
  Vehicle &c = cars.v[target];
  c.stolen = true;
  c.driver = DR_PLAYER;
  c.mode = VM_SIM;
  c.lane = -1;
  c.locked = false;
  c.in = VehCtl();
  hero.veh = target;
  mode(c.s().cls == VC_CAR ? PM_CAR : PM_BIKE);
  wire = c.engine || c.s().cls == VC_BICYCLE ? 0 : .5f;
  c.engine = c.s().cls != VC_BICYCLE;
  if (wire > 0) snd.play(SX_START, .7f);
  act = A_MOVE;
  aiming = false;
  aimW = 0;
  gEvents.push(EV_ENTER, c.p, jacked, target, 0);
  jacked = false;
  target = -1;
}

// Knocked off his feet, or off whatever he was riding. v: speed of the body in the world.
void Player::thrown(vec3 v, vec3 spin, int skip) {
  if (hero.mode == PM_RAGDOLL && rag.upT < 0) {
    rag.hit(rag.p[J_CHEST], v - rag.vel());
    return;
  }
  if (hero.veh >= 0) {
    Vehicle &c = cars.v[hero.veh];
    c.driver = DR_NONE;
    c.in = VehCtl();
    skip = hero.veh;
    hero.veh = -1;
  }
  if (hero.mode == PM_ENTER) stopEnter();
  if (hero.mode == PM_BOARD) {
    sk = sk8.sk;
    sk8.cb = Combo();
    board = true;
  }
  rag.start(sk, v, spin, skip);
  mode(PM_RAGDOLL);
  aiming = false;
  aimW = 0;
  plat = -1;
  snd.play(SX_THUD, .6f);
  if (len(v) > 5) snd.play(SX_SHOUT, .5f);
}
