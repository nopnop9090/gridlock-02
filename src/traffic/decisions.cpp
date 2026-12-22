// GRIDLOCK '02 - traffic: decisions, and what happens to them

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/view.h"
#include "map/roads.h"
#include "world/solids.h"
#include "world/world.h"
#include "world/events.h"
#include "people/skeleton.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "audio/synth.h"
#include "physics/debris.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "traffic/traffic.h"
#include "player/player.h"
#include "player/player_step.h"
#include "traffic/driving.h"

// ---- decisions --------------------------------------------------------------
void Traffic::blow(Agent &a, float loud) {
  if (a.honk > 0) return;
  a.honk = r.r(.35f, .75f);
  if (clock_ < gTime - .001f || (gTime - hornAt < .16f && gTime >= hornAt)) return;
  hornAt = gTime;
  static const float P[VK_N] = {1, .94f, 1.22f, 1.05f, .86f, .9f, .92f, 1, .97f, .72f, .66f, 1.3f, 1.05f, 1.55f, 1};
  noiseAt(a.kind == VK_BMX ? SX_BELL : SX_HORN, a.p + vec3{0, 1, 0}, loud, P[a.kind] * lerp(.96f, 1.04f, (a.gen & 31) / 31.f));
  if (a.kind != VK_BMX) gEvents.push(EV_HORN, a.p, 1, a.car, a.drv);
}

// Moves over to lane `to` when that is worth `gain` m/s2 and nobody is in the way.
bool Traffic::change(int i, int to, float gain) {
  if (geo[to].shut) return false;
  Agent &a = ag[i];
  const VehSpec &sp = VEH[a.kind];
  const Lane &l = gMap.lane[to];
  float s = a.s;
  vec3 p, d;
  for (int k = 0; k < 2; k++) {
    eval(to, clampf(s, 0, l.len), p, d);
    s += dot(a.F - p, d);
  }
  const float nose = noseOf(a), rear = rearOf(a);
  if (s < rear + 1 || s > l.len - 8) return false;
  eval(to, s, p, d);
  const float side = dot(a.F - p, vec3{-d.z, 0, d.x});
  if (fabsf(side) > 5) return false;
  float ahead = INF, va = 0;
  for (int e = lo[to]; e < hi[to]; e++) {
    const Agent &o = ag[ord[e]];
    const float f = o.s - rearOf(o) - s - nose, b = s - rear - o.s - noseOf(o);
    if (f < 1.2f && b < 1.2f) return false;
    if (o.s > s && f < ahead) ahead = f, va = o.v;
    if (o.s <= s && b < 2 + o.v * .5f + std::max(0.f, o.v - a.v) * (a.wait > 5 ? .8f : 1.7f)) return false;
  }
  for (int id : geo[to].over)
    for (int e = lo[id]; e < hi[id]; e++) {
      const Agent &o = ag[ord[e]];
      const vec3 q = o.F - p;
      const float x = dot(q, d), z = dot(q, vec3{-d.z, 0, d.x});
      if (&o != &a && fabsf(z) < sp.half.z + VEH[o.kind].half.z + .7f && x < nose + rearOf(o) + 1.5f && x > -rear - noseOf(o) - 1.5f - o.v * .6f) return false;
    }
  const float now_ =
                  a.foe >= 0 ? std::min(follow(std::max(.1f, std::min(a.cd[0], a.cd[2])), a.foe < 1000 ? ag[a.foe].v : 0, a.v, a.A, a.head, a.s0), a.A) : a.A,
              then = ahead < INF ? std::min(a.A, follow(ahead, va, a.v, a.A, a.head, a.s0)) : a.A;
  const bool longer = a.v < 1 && ahead > a.cd[0] + 9;
  if (then - now_ < gain && !longer) return false;
  if (then < -1.5f) return false;
  const float st = 2.3f;
  pn = 0;
  px_[1] = st;
  for (float x = 0; x < 26 && pn < 14; x += st) along(a, x, pp[pn], pd[pn]), pn++;
  gather_(a, 26);
  Hit h = probe(a, -side, .15f);
  if (h.d < 6 + a.v * .8f && h.who >= 1000) return false;
  for (int e : cand)
    if (ob[e].who >= 1000) {
      const Ob &o = ob[e];
      vec3 q = o.p - p;
      const float x = dot(q, d), z = dot(q, vec3{-d.z, 0, d.x});
      if (fabsf(z) < sp.half.z + o.hz + .2f && x > -rear - o.hx - 1.5f - std::max(0.f, dot(o.v, d) - a.v) * 1.5f && x < nose + o.hx + 1) return false;
    }
  const bool right = to == gMap.lane[a.plan[0]].right;
  a.plan[0] = to;
  a.askLane = -1;
  a.asked = 0;
  a.s = s;
  a.lat = side;
  a.latT = 0;
  a.back[0] = a.back[1] = -1;
  extend(a, 0);
  a.sig = right ? VL_RIGHT : VL_LEFT;
  a.sigT = a.rude > .8f ? 0 : 2.2f;
  a.mindT = r.r(3, 7) * (1.3f - a.rude);
  a.run = false;
  sort();
  return true;
}

void Traffic::ponder(int i, float dt) {
  Agent &a = ag[i];
  const Lane &l = gMap.lane[a.plan[0]];
  const bool car = VEH[a.kind].cls == VC_CAR, real = clock_ >= gTime - .001f;
  const float end = l.len - a.s, near = len(a.p - hero.p);
  if (!l.link && a.halt == H_NONE && end > 26 && a.panic <= 0 && a.way <= 0) {  // reasons to stop at the kerb
    if (a.kind == VK_BUS) {
      for (float s : stops[a.plan[0]])
        if (s > a.s + 6 && s - a.s < 45 && r.chance(.55f)) {
          a.halt = H_BUS;
          a.haltLane = a.plan[0];
          a.haltS = std::min(s + VEH[a.kind].axF * .6f, l.len - 7);
          a.haltT = r.r(7, 13);
          a.haltLat = std::max(0.f, gMap.road[l.road].hw - gMap.road[l.road].fwd[l.idx] - 1.27f - .45f);
          break;
        }
    } else if (a.kind == VK_CAB && l.right < 0 && a.s > 8 && end > 34 && a.age > 6 &&
               r.chance(.035f * dt / .27f * (gMap.road[l.road].kind == RK_BRIDGE || l.spd > 16 ? 0 : 1))) {
      a.halt = H_FARE;
      a.haltLane = a.plan[0];
      a.haltS = a.s + a.v * a.v / 3.5f + r.r(5, 14);
      if (a.haltS > l.len - 15)
        a.halt = H_NONE, a.haltLane = -1;
      else
        a.haltT = r.r(4, 9), a.haltLat = l.phase == 1 ? .32f : .9f, a.vacant = !a.vacant;
    } else if ((a.kind == VK_VAN || a.kind == VK_TRUCK) && l.right < 0 && l.left >= 0 && l.spd < 16 && a.age > 5 && gEnv.hour > 6 && gEnv.hour < 21 &&
               r.chance(.028f * dt / .27f)) {
      int n = 0;
      for (auto &o : ag)
        if (o.on && o.halt == H_GOODS) n += len(o.p - a.p) < 90 ? 9 : 1;
      a.haltS = a.s + a.v * a.v / 3.5f + r.r(4, 20);
      if (n < 6 && a.haltS < l.len - 20) {
        a.halt = H_GOODS;
        a.haltLane = a.plan[0];
        a.haltT = r.r(25, 80);
        a.haltLat = a.kind == VK_TRUCK ? l.phase == 1 ? .05f : .75f : l.phase == 1 ? .3f : .85f;
      }
    }
  }
  // lanes: past somebody slow, out of a stuck queue, or simply where there is more room
  if (!l.link && a.mindT <= 0 && a.halt == H_NONE && end > 15 && a.s > 6 && a.way <= 0 && (l.left >= 0 || l.right >= 0) && fabsf(a.lat - a.latT) < .5f) {
    const bool stuck = a.foe >= 0 && (a.foe >= 1000 || ag[a.foe].halt != H_NONE);
    float g = stuck || a.wait > 4 ? .12f : a.kind == VK_BUS ? 3.f : lerp(1.5f, .5f, a.rude);
    int x = r.chance(.5f) ? l.left : l.right, y = x == l.left ? l.right : l.left;
    if (a.kind == VK_BUS && l.right >= 0) x = l.right, y = -1, g = -.6f;
    if (!car && a.kind == VK_BMX) g = 9;
    if ((x < 0 || !change(i, x, g)) && (y < 0 || !change(i, y, g)) && a.wait > 3 && stuck && car && a.v < 1) {
      a.asked = a.asked > 14 ? -8 : a.asked + dt;
      const int to = x >= 0 ? x : y;
      if (a.asked > 0)
        a.askLane = to, a.sig = to == l.right ? VL_RIGHT : VL_LEFT, a.sigT = 1;
      else
        a.askLane = -1;
    }
  }
  if (!real) return;
  const bool hot = a.foe >= 0 && a.foe != 3000 ? a.foe >= 1000 || ag[a.foe].halt != H_NONE : true,
             him = a.foe == 3000 || (hero.veh >= 0 && a.foe == 1000 + hero.veh);
  if (a.v < 1 && near < 130 && a.honk < -(him ? 1.6f : 11.f) * (1.5f - a.rude) && (him || gTime - hornAt > 1.2f || gTime < hornAt) &&
      ((a.wait > (him ? 1.f : 7.f - 3 * a.rude) && r.chance(him   ? .5f
                                                            : hot ? .10f
                                                                  : .035f)) ||
       (a.quiet > 0 && a.foe >= 0 && a.foe < 1000 && ag[a.foe].quiet <= 0 && ag[a.foe].v < .3f && a.rude > .5f && r.chance(.06f)))) {
    blow(a, him ? .55f : .42f);
    if (him && near < 16 && car && r.chance(.3f)) noiseAt(SX_SHOUT, a.p + vec3{0, 1, 0}, .5f, a.gen & 1 ? 1.6f : 1);
  }
  if (a.want < -5 && a.v > 4 && a.honk < -1 && r.chance(.1f)) {
    blow(a, .5f);
    if (a.v > 8 && near < 60 && car) noiseAt(SX_SKID, a.p, .25f, 1.1f);
  }
  if (!l.link && a.wait > 9 && end > 8 && l.next.size() > 1 && r.chance(.2f)) extend(a, 0);
  // no way round from here: back up a little, and so does the queue behind if it has to
  a.push -= dt;
  const bool front = a.push > 0, ring = a.wait > 5 && a.foe >= 0 && a.foe < 1000 && ag[a.foe].foe == i && a.gen > ag[a.foe].gen;
  if (a.v < .05f && car && a.back_ <= 0 && (!l.link || fabsf(a.lat) < 2.5f) &&
      ((a.wait > 3 && a.age - a.lastBack > 3 && std::min(a.cd[0], a.cd[2]) < swing(a) - 1 && a.foe >= 0 &&
        ((a.foe >= 1000 && !(a.foe >= 2000 && a.foe - 2000 < NPC_ALL && life.npc[a.foe - 2000].sp > .3f)) || (a.foe < 1000 && ag[a.foe].halt == H_GOODS) ||
         ring)) ||
       front)) {  // people who walk past are waited for
    int who = -1;
    const float room = std::min(l.link || a.back[0] >= 0 ? 12 : a.s - 5, space(a, i, -1, &who)) - .6f,
                need = front ? 3.f : swing(a) - std::min(a.cd[0], a.cd[2]);
    if (room < need && who >= 0 && who < 1000) ag[who].push = .8f;
    if (room > std::min(need, 1.f)) a.back_ = std::min(need, room), a.lastBack = a.age, a.push = 0;
  }
}

// ---- what happens to them ---------------------------------------------------
void Traffic::hear(vec3) {
  for (const Event &e : gEvents.last) {
    const bool shot = e.type == EV_SHOT, bang = e.type == EV_EXPLODE;
    if (shot || bang) {
      for (auto &a : ag)
        if (a.on && a.st == T_DRIVE) {
          const float d = len(a.p - e.p);
          if (d > (bang ? 90 : 55)) continue;
          const bool fresh = a.panic <= 0;
          a.panic = std::max(a.panic, r.r(6, 11));
          a.fear = e.p;
          if (a.halt != H_NONE) a.halt = H_NONE, a.haltLane = -1, a.latT = 0;
          if (!fresh) continue;
          extend(a, gMap.lane[a.plan[0]].link ? 1 : 0);
          if (r.chance(.25f)) blow(a, .5f);
          if (a.car >= 0 && a.v < 1.5f && d < 32 && VEH[a.kind].cls == VC_CAR && a.kind != VK_BUS && a.drv == DR_CIVIL && r.chance(d < 14 ? .22f : .06f))
            getOut(a, 1);
        }
    } else if (e.type == EV_HORN && e.by == DR_PLAYER) {
      const vec3 f = yawDir(hero.yaw);
      for (auto &a : ag)
        if (a.on && a.st == T_DRIVE) {
          vec3 d = a.p - e.p;
          if (dot(d, f) > 0 && dot(d, f) < 26 && fabsf(cross(f, d).y) < 2.2f && a.halt == H_NONE) {
            a.wait = std::max(a.wait, 5.f);
            a.mindT = 0;
            if (r.chance(.2f)) blow(a, .4f);
          }
        }
    } else if (e.type == EV_CRASH && e.mag > 4)
      for (auto &a : ag)
        if (a.on && a.st == T_DRIVE && a.honk < -3 && len(a.p - e.p) < 30 && r.chance(.12f)) blow(a, .4f);
  }
  if (tick % 15 == 0)
    for (auto &v : cars.v)
      if (v.on &&
          ((v.siren && len(v.v) > 4) ||
           (v.id == hero.veh && hero.heat > 1 &&
            len(v.v) >
                8))) {  // sirens, and whoever they are after: out to the sides, over the crossing if that is close, and nobody drives in from the side streets
        const vec3 f = norm(flat(v.v));
        const float reach = 35 + 2.5f * len(v.v);
        for (auto &a : ag)
          if (a.on && a.st == T_DRIVE && a.car != v.id) {
            const vec3 d = a.p - v.p;
            const float x = dot(d, f), z = cross(f, d).y;
            if (x < -4 || x > reach || fabsf(z) > 45 || fabsf(d.y) > 6 || a.halt == H_GOODS) continue;
            const Lane &l = gMap.lane[a.plan[0]];
            const float end = l.len - a.s;
            if (l.link) continue;
            if (fabsf(dot(a.dir, f)) < .5f) {
              const vec3 q = l.p.back() - v.p;
              if (end < 40 && dot(q, f) > 0 && fabsf(cross(f, q).y) < 22) a.give = .5f;
              continue;
            }
            if (fabsf(z) > 9 || dot(a.dir, f) < .5f) continue;
            if (end < 48) a.clear = 1.2f;
            if (end < 14) continue;
            a.way = 1.2f;
            const bool one = l.left < 0 && l.right < 0;
            a.latT = one || l.left >= 0 ? (l.right >= 0 ? .85f : 1.0f) : -.95f;
            if (l.left >= 0 && l.right >= 0) a.latT = z < 0 ? .85f : -.85f;
          }
      }
}

// The driver leaves the car where it is. mood 0: he has a word with the player first; 1: he runs.
void Traffic::getOut(Agent &a, int mood) {
  if (a.car < 0) return;
  Vehicle &c = cars.v[a.car];
  const Look who = crewOf(c);
  const vec3 d = c.s().door;
  vec3 q = c.at({d.x, 0, d.z * (a.kind == VK_BUS ? 1.05f : 1.f)});
  q.y = W.ground(q.x, q.z, c.p.y + .8f).y;
  life.stepOut(q, atan2f(hero.p.z - q.z, hero.p.x - q.x) + (mood ? PI : 0), who, mood);
  noiseAt(SX_DOOR, q, .5f);
  if (!mood) noiseAt(SX_SHOUT, q + vec3{0, 1.6f, 0}, .8f, who.fem ? 1.6f : 1);
  c.driver = DR_NONE;
  c.door = c.s().cls == VC_CAR && a.kind != VK_BUS ? 1.f : 0;
  c.locked = false;
  c.in = VehCtl();
  if (c.mode == VM_RAIL) c.mode = VM_SIM, c.in.hand = true;
  c.lane = -1;
  slot[a.car] = 0;
  stray.push_back({a.car, a.gen, gTime});
  a.on = false;
  a.car = -1;
}

// Physics has this car. When it has come to rest its driver collects himself and drives on, limps on, or gives up.
void Traffic::crashed(int i, float dt) {
  Agent &a = ag[i];
  Vehicle &c = cars.v[a.car];
  a.p = c.p;
  a.dir = norm(flat(c.fwd()));
  a.v = len(c.v);
  a.tm += dt;
  if (player.target == a.car) {
    a.tm = 0;
    if (c.mode == VM_RAIL) c.mode = VM_SIM;
    return;
  }
  if (c.driver < 0) {
    if (VEH[a.kind].cls != VC_CAR || c.wrecked) {
      slot[a.car] = 0;
      stray.push_back({a.car, a.gen, gTime});
      a.on = false;
      return;
    }
  }
  const Vehicle *h = hero.mode == PM_CAR && hero.veh >= 0 && hero.veh != a.car ? &cars.v[hero.veh] : nullptr;
  const bool shoved = h && h->in.thr > .3f && dot(h->fwd(), c.p - h->p) > 0 &&
                      len(flat(h->p - c.p)) < c.s().half.x + h->s().half.x + .7f;  // his foot slips off the brake when the player pushes
  c.in = VehCtl();
  c.in.brk = shoved ? .10f : 1;
  c.lights |= a.limp ? VL_LEFT | VL_RIGHT : 0;
  const bool bad = c.health < .22f || c.fireT > 0 || c.wrecked || c.up().y < .5f || c.broken >> VP_WHEEL_FL & 15, still = len(c.v) < .4f;
  if (bad && (still || c.fireT > 1.2f) && a.tm > .8f) {
    getOut(a, c.fireT > 0 || c.health < .1f || (a.gen & 3) ? 1 : 0);
    return;
  }
  if (!still && a.st == T_HIT) return;
  if (a.st == T_HIT) {
    a.wait += dt;
    const float dazed = 1.0f + (a.gen % 13) * .16f + sat(c.hitV / 14) * 1.5f;
    if (a.wait < dazed) return;
    const bool him = c.blame == DR_PLAYER && len(hero.p - c.p) < 24;
    if (him && c.hitV > 3 && (a.gen >> 3) % 100 < 30 && a.kind != VK_BUS && VEH[a.kind].cls == VC_CAR) {
      getOut(a, (a.gen >> 6) % 3 == 0);
      return;
    }
    if (him) noiseAt(SX_SHOUT, c.p + vec3{0, 1, 0}, .7f, a.gen & 1 ? 1.6f : 1), a.honk = 0, blow(a, .5f);
    a.st = T_BACK;
    a.tm = 0;
    a.wait = 0;
    a.limp = c.health < .55f;
  }
  if (rejoin(a)) return;
  if (a.tm > 13) {
    getOut(a, 0);
    return;
  }  // steer back by hand, forwards and backwards in turns
  float s = 0;
  int l = gMap.nearest(c.p, &s, a.dir, true, 9);
  if (l < 0) l = gMap.nearest(c.p, &s, {0, 0, 0}, true, 16);
  if (l < 0) return;
  vec3 p, d;
  eval(l, s, p, d);
  const vec3 q = p + d * 6.5f;
  const float ahead = space(a, i, 1), behind = space(a, i, -1);
  const bool back = (fmodf(a.tm, 4.6f) > 2.6f || ahead < 1.2f) && behind > 1;
  const float err = dot(a.dir, d) > .3f ? atan2f(c.local(q).z, c.local(q).x) : wrapPi(atan2f(d.z, d.x) - c.yaw());
  c.in.brk = 0;
  c.in.thr = back ? (c.speed() > -2.4f ? -.5f : 0) : c.speed() < 2.6f && ahead > 1 ? .45f : 0;
  if (!back && ahead < 1) c.in.brk = 1;
  c.in.steer = clampf(err * 1.6f, -1, 1) * (back ? -1.f : 1.f);
  c.lights |= VL_LEFT | VL_RIGHT;
}

// A car that stands more or less along a lane is put back on its rails exactly where it is.
bool Traffic::rejoin(Agent &a) {
  Vehicle &c = cars.v[a.car];
  const VehSpec &sp = c.s();
  if (c.up().y < .985f && fabsf(c.p.y) < .3f) return false;
  if (len(c.v) > 1.2f || len(c.w) > .5f) return false;
  const vec3 F = c.at({sp.axF, 0, 0}), f = norm(flat(c.fwd()));
  float s = 0;
  int l = gMap.nearest(F, &s, f, false, 4.4f);
  if (l < 0) l = gMap.nearest(F, &s, f, true, 4.4f);
  if (l < 0) return false;
  vec3 p, d;
  if (gMap.lane[l].link && geo[l].shut) {
    const int nd = gMap.lane[l].n0;
    float best = 4.4f;
    l = -1;
    for (int e : gMap.node[nd].in)
      for (int k : gMap.lane[e].next)
        if (!geo[k].shut)
          for (float x = .5f; x < gMap.lane[k].len; x += .5f) {
            eval(k, x, p, d);
            const float m = len(F - p);
            if (m < best && dot(d, f) > .62f) best = m, l = k, s = x;
          }
    if (l < 0) return false;
  }  // nobody drives there: the nearest way that is open
  eval(l, s, p, d);
  s = clampf(s + dot(F - p, d), 0, gMap.lane[l].len);
  eval(l, s, p, d);
  const float side = dot(F - p, vec3{-d.z, 0, d.x});
  if (dot(d, f) < .62f || fabsf(side) > 4.2f || fabsf(F.y - p.y) > .35f || s < .5f || s > gMap.lane[l].len - .5f) return false;
  a.plan[0] = l;
  a.back[0] = a.back[1] = -1;
  a.s = s;
  a.lat = side;
  a.latV = 0;
  a.latT = 0;
  a.v = a.acc = a.want = 0;
  a.F = F;
  a.F.y = p.y;
  a.T = c.at({sp.axR, 0, 0});
  a.T.y = p.y;
  a.dir = f;
  a.halt = H_NONE;
  a.haltLane = -1;
  a.run = false;
  a.wait = 0;
  a.dive = a.diveV = a.roll = 0;
  a.honk = 0;
  extend(a, 0);
  a.ticket = ++tickets;
  a.st = T_DRIVE;
  a.at = tick;
  c.mode = VM_RAIL;
  c.lane = l;
  c.v = c.w = {0, 0, 0};
  sort();
  return true;
}

bool Traffic::adopt(int car, bool steer) {
  if (car < 0 || !cars.v[car].on || cars.v[car].driver < DR_CIVIL || slot[car]) return false;
  for (auto &a : ag)
    if (!a.on) {
      Vehicle &c = cars.v[car];
      a = Agent();
      a.on = true;
      a.kind = (uint8_t)c.kind;
      a.gen = c.gen;
      a.col = c.col;
      a.drv = (int8_t)c.driver;
      a.car = car;
      a.off = r.r(.8f, 1.8f);
      a.rude = .3f;
      a.at = tick;
      if (!rejoin(a)) {
        if (!steer) {
          a.on = false;
          a.car = -1;
          return false;
        }
        a.st = T_BACK;
        a.p = c.p;
        a.dir = norm(flat(c.fwd()));
        if (c.mode != VM_SIM) c.mode = VM_SIM;
      }
      slot[car] = a.gen;
      return true;
    }
  return false;
}

// An abandoned car or motorcycle stands in the way: whoever walks closest goes there, gets in and drives on.
bool Traffic::fetch(int car) {
  Vehicle &v = cars.v[car];
  const vec3 f = yawDir(v.yaw()), to = v.p + vec3{f.z, 0, -f.x} * (v.up().y < .6f ? 1.3f : v.s().half.z + .45f);
  int b = -1;
  float bd = 26;
  for (int i = 0; i < NPC_N; i++) {
    auto &n = life.npc[i];
    if (!n.on || n.rag >= 0 || n.puppet || n.vendor || n.kit || n.car >= 0) continue;
    const float D = len(flat(n.p - to));
    if ((n.mode == Life::M_GO || n.mode == Life::M_ACT) && len(flat(n.goal - to)) < .5f) {
      if (D > .8f && (n.t < 0 || D > 2.6f)) return false;
      v.driver = DR_CIVIL;
      if (v.up().y < .9f) v.q = qaxis({0, 1, 0}, -v.yaw()), v.p.y += .3f, v.w = v.v = {0, 0, 0};
      if (adopt(car, true)) {
        life.drop(i);
        v.in = VehCtl();
        return true;
      }
      v.driver = DR_NONE;
      return false;
    }
    if (n.mode == Life::M_WALK && n.mate < 0 && fabsf(n.p.y - v.p.y) < 1.5f && D < bd) bd = D, b = i;
  }
  if (b >= 0) {
    auto &n = life.npc[b];
    n.mode = Life::M_GO;
    n.act = Life::AC_NONE;
    n.goal = to;
    n.t = -bd / 2;
    n.want = std::max(n.want, 1.9f);
    n.fuss = 3;
  }
  return false;
}
