// GRIDLOCK '02 - who plays in the jobs, drivers and races
#include "missions/cast.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/mesh.h"
#include "render/view.h"
#include "map/roads.h"
#include "world/solids.h"
#include "world/world.h"
#include "people/skeleton.h"
#include "people/skinning.h"
#include "people/gait.h"
#include "people/looks.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "render/fx.h"
#include "people/npc_pose.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "ai/pilot.h"
#include "replay/replay.h"
#include "replay/replay_edit.h"
#include "places/beacons.h"

static Look castLook(int who, uint32_t seed = 0) {
  Rng r(100 + who);
  if (who == C_FARE) {
    Rng q(seed);
    return randomLook(q);
  }
  Look l = citizenLook(r);
  l.bag = l.hold = l.hatT = l.beard = l.wear = 0;
  l.phones = l.open = l.stripes = l.skirt = l.capBack = l.glasses = l.fem = false;
  l.longS = true;
  l.belly = 0;
  l.scale = 1;
  l.shoeT = 1;
  l.sole = rgb(0x1c1a18);
  switch (who) {
    case C_MINA:
      l.fem = true;
      l.skin = rgb(0xb07a54);
      l.topT = 1;
      l.top = rgb(0xe8467c);
      l.pants = rgb(0x2a2c38);
      l.baggy = 1.3f;
      l.hatT = 1;
      l.hat = rgb(0xf5b52a);
      l.hairT = 1;
      l.hair = rgb(0x1a1210);
      l.shoeT = 0;
      l.shoe = rgb(0xf0ece0);
      l.sole = rgb(0xe8e0d0);
      l.scale = .95f;
      l.phones = true;
      break;
    case C_MURRAY:
      l.skin = rgb(0xd8a888);
      l.topT = 2;
      l.top = rgb(0x7a5a34);
      l.top2 = rgb(0xd8d0b8);
      l.open = true;
      l.pants = rgb(0x4a4238);
      l.hatT = 2;
      l.hat = rgb(0xf2b21a);
      l.hairT = 8;
      l.hair = rgb(0xb8b4ac);
      l.beard = 3;
      l.belly = .85f;
      l.shoe = rgb(0x2a1c14);
      l.glasses = true;
      break;
    case C_LORRAINE:
      l.fem = true;
      l.skin = rgb(0xe0b494);
      l.topT = 3;
      l.top = rgb(0x8a2a5a);
      l.pants = rgb(0x1c1a20);
      l.hairT = 5;
      l.hair = rgb(0xc8482a);
      l.shoe = rgb(0x18141a);
      l.wear = WR_SCARF;
      l.trim = rgb(0xe8c84a);
      l.glasses = true;
      l.scale = 1.02f;
      break;
    case C_MO:
      l.skin = rgb(0x6a4430);
      l.topT = 6;
      l.top = rgb(0x1a9a8a);
      l.trim = rgb(0xf0f0e8);
      l.pants = rgb(0x2a3a4a);
      l.hairT = 7;
      l.hair = rgb(0x120e0c);
      l.shoeT = 0;
      l.shoe = rgb(0xd8d8d0);
      l.bag = 4;
      l.bagC = rgb(0xe86a1a);
      l.wear = WR_SHORTS | WR_POUCH;
      break;
    case C_VIC:
      l.skin = rgb(0xdcb090);
      l.topT = 3;
      l.top = rgb(0xc8b080);
      l.pants = rgb(0x2c2826);
      l.hatT = 4;
      l.hat = rgb(0x3a2c24);
      l.hairT = 4;
      l.hair = rgb(0xd0ccc4);
      l.beard = 2;
      l.wear = WR_SCARF | WR_CAMERA;
      l.trim = rgb(0xa82a2a);
      l.shoe = rgb(0x3a2418);
      l.glasses = true;
      break;
    case C_CHIP:
      l.skin = rgb(0xe8bc9c);
      l.topT = 2;
      l.top = rgb(0xf5c518);
      l.pants = rgb(0x26282c);
      l.hatT = 7;
      l.hat = rgb(0xf5c518);
      l.wear = WR_VEST | WR_BELT;
      l.shoeT = 2;
      l.shoe = rgb(0xe8b81a);
      l.beard = 1;
      l.bulk = 1.15f;
      break;
    case C_LOTT:
      l.skin = rgb(0xecc4a8);
      l.topT = 4;
      l.top = rgb(0xe8e2d0);
      l.pants = rgb(0xe8e2d0);
      l.hairT = 8;
      l.hair = rgb(0xe8dcc0);
      l.wear = WR_TIE;
      l.trim = rgb(0xf5c518);
      l.shoe = rgb(0xf4f0e4);
      l.belly = .5f;
      break;
    case C_BEA:
    case C_DOT:
    case C_FAY:
      l.fem = true;
      l.skin = rgb(who == C_DOT ? 0x8a5a3c : 0xe8c4a8);
      l.topT = who == C_FAY ? 2 : 3;
      l.top = rgb(who == C_BEA ? 0x5a7ab8 : who == C_DOT ? 0xb84a6a : 0x6a9a5a);
      l.pants = rgb(0x54504a);
      l.hairT = who == C_DOT ? 9 : 5;
      l.hair = rgb(who == C_FAY ? 0xc8b8e0 : 0xe4e0dc);
      l.glasses = true;
      l.scale = .92f;
      l.wear = WR_SCARF;
      l.trim = rgb(0xf0e0c0);
      l.bag = 2;
      l.bagC = rgb(0xd8b0c0);
      l.shoe = rgb(0x6a4a3a);
      break;
    default:
      break;
  }
  return l;
}

void CastMember::put(int w, vec3 at, float y, uint32_t seed) {
  *this = CastMember();
  on = true;
  who = w;
  look = castLook(w, seed);
  p = to = home = onLand(at);
  yaw = face = y;
}

void CastMember::walk(vec3 q, float v, bool gone) {
  to = q;
  pace = v;
  vanish = gone;
  stuck = 0;
}

void CastMember::step(float dt) {
  if (!on) return;
  vec3 w = flat(to - p);
  float d = len(w), want = d > .35f ? pace : 0;
  for (auto &c : cars.v)
    if (c.on && c.mode == VM_SIM && len2(c.p - p) < 64) {
      vec3 l = c.local(p + vec3{0, .8f, 0});
      float s = c.speed();
      if (fabsf(l.z) < c.s().half.z + .7f && l.x * sgn(s) > 0 && fabsf(l.x) < c.s().half.x + .8f + fabsf(s) * .8f && fabsf(s) > 2) {
        w = c.right() * (l.z >= 0 ? 1.f : -1.f);
        want = 4.5f;
        d = 9;
        if (tick % 90 == 0) snd.play(SX_SHOUT, .5f, 0, look.fem ? 1.6f : 1);
      }
    }  // out of the way of cars
  sp = damp(sp, want, 8, dt);
  if (d > .35f) {
    vec3 dir = norm(w), was = p, n;
    face = atan2f(dir.z, dir.x);
    p += dir * (std::min(sp, d * 4) * dt);
    W.collide(p, .27f, .42f, 1.6f, n);
    p.y = W.ground(p.x, p.z, p.y + .45f).y;
    if (len(p - was) < sp * dt * .3f) {
      if ((stuck += dt) > 1.2f) {
        p += vec3{-dir.z, 0, dir.x} * (dt * 2);
      }
      if (stuck > 5) p = onLand(to + vec3{0, .5f, 0});
    }
  } else if (vanish)
    on = false;
  yaw = lerpAng(yaw, face, 1 - expf(-9 * dt));
  ph += sp * dt * TAU / strideOf(std::max(.5f, sp));
  if (tick++ % 6 == 0) {
    if (past.size() > 600) past.erase(past.begin(), past.begin() + 200);
    past.push_back({gTime, p, yaw, sp, ph});
  }
}

void CastMember::draw(MB &b, const Snap &s, const View &v, bool talking) const {
  NpcS n;
  n.id = (int16_t)(900 + who);
  n.p = p;
  n.yaw = yaw;
  n.phase = ph;
  n.speed = sp;
  if (replay.on) {
    if (past.empty() || s.t < past[0].t) return;
    for (size_t i = past.size(); i-- > 0;)
      if (past[i].t <= s.t) {
        const Past &a = past[i], &c = past[std::min(i + 1, past.size() - 1)];
        float k = c.t > a.t ? sat((s.t - a.t) / (c.t - a.t)) : 0;
        n.p = lerp(a.p, c.p, k);
        n.yaw = lerpAng(a.yaw, c.yaw, k);
        n.phase = lerp(a.ph, c.ph, k);
        n.speed = a.sp;
        break;
      }
  } else if (!on)
    return;
  float d = len(n.p - v.eye);
  if (d > 150) return;
  n.talk = talking ? 1.f : 0;
  const Skel sk = npcSkel(n, look, s);
  drawPerson(b, sk, look, lodFor(d));
  fx.feet(sk, d);
}

bool Driver::loaded(vec3 p) {
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE && t->dist(p) <= 0) return true;
  return false;
}

void Driver::drive(Vehicle &c, vec3 goal, vec3 goalV, float top, bool rude, float dt) {
  if (c.wrecked) {
    c.in = VehCtl();
    return;
  }
  float d = len(c.p - hero.p);
  if (tick++ % 20 == 0) land = loaded(c.p) && loaded(c.p + c.fwd() * 12);
  if (c.health < .15f) c.health = .15f;
  if (!ghost) {
    if (c.mode != VM_SIM) c.mode = VM_SIM;
    c.engine = true;
    c.in = ai.drive(c, goal, goalV, top, rude, dt);
    still = fabsf(c.speed()) < 1.2f && top > 3 ? still + dt : 0;
    bool flipped = c.up().y < .3f;
    if (d > 175 || !land || (still > 5 && d > 40) || (flipped && d > 30 && still > 2)) {
      ghost = true;
      ghostT = still > 2 ? 2.5f : 0;
      way = gMap.route(c.p, goal, c.fwd());
      k = 0;
      v = std::max(6.f, std::min(top, len(c.v)));
      still = 0;
    }
    return;
  }
  ghostT -= dt;
  c.mode = VM_PARKED;
  c.in = VehCtl();
  if (way.size() < 2 || k + 1 >= way.size()) {
    if (len(flat(goal - c.p)) > 25 && tick % 60 == 0) {
      way = gMap.route(c.p, goal, c.fwd());
      k = 0;
    }
    if (way.size() < 2) {
      ghost = false;
      return;
    }
  }
  v = damp(v, std::min(top, 17.f) * .85f, 1, dt);
  float go_ = v * dt;
  while (k + 1 < way.size()) {
    vec3 e = way[k + 1] - c.p;
    float L = len(e);
    if (L > go_) {
      c.p += e * (go_ / L);
      c.q = qlerp(c.q, qbasis(norm(e), {0, 1, 0}), 1 - expf(-8 * dt));
      c.v = norm(e) * v;
      break;
    }
    c.p = way[k + 1];
    go_ -= L;
    k++;
  }
  c.w = {0, 0, 0};
  if (tick % 20 == 0 && d < 160 && ghostT <= 0 && land) {
    bool room = true;
    for (auto &o : cars.v)
      if (o.on && o.id != c.id && len(o.p - c.p) < 5.5f) room = false;
    if (room) {
      ghost = false;
      c.p.y = W.ground(c.p.x, c.p.z, c.p.y + 1).y + .05f;
      c.mode = VM_SIM;
      ai.reset();
    }
  }
  if (tick % 400 == 0) {
    way = gMap.route(c.p, goal, c.fwd());
    k = 0;
  }
}
