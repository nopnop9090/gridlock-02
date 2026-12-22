// GRIDLOCK '02 - traffic: who, where and how many

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/view.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "map/roads.h"
#include "world/world.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "traffic/traffic.h"
#include "skate/skater.h"
#include "player/player.h"
#include "player/player_step.h"
#include "replay/recorder.h"
#include "player/chase_cam.h"
#include "player/mode_cam.h"

// ---- who, where and how many ------------------------------------------------
// Cars per metre of lane at this hour. Midtown is slow all day and only thins out in the small hours; the theatres keep their streets busy until midnight.
float Traffic::density(int id) const {
  if (geo[id].shut) return 0;
  const Lane &l = gMap.lane[id];
  const Road &q = gMap.road[l.road];
  vec3 m = l.p[l.p.size() / 2];
  const int ds = districtAt(m + vec3{0, 5, 0});
  const float h = gEnv.hour;
  auto peak = [&](float at, float wide) {
    float d = fabsf(wrapPi((h - at) * PI / 12)) * 12 / PI;
    return std::max(0.f, 1 - d * d / (wide * wide));
  };
  float day = .30f + .42f * smooth(5.5f, 7.5f, h) * smooth(24.5f, 20, h) + .28f * peak(8.6f, 2.4f) + .34f * peak(17.6f, 3.2f);
  if (ds == DS_THEATER) day = std::max(day, .85f * smooth(17, 19, h) + .9f * smooth(1.8f, .3f, h));
  static const float per[] = {4.0f, 5.4f, 5.2f, 5.2f, 5.0f, 4.2f, 4.0f, 3.7f, 0, 2.0f, 3.0f, 0};
  float k = per[ds];
  if (q.kind == RK_STREET) k *= stHW(33) < q.hw ? .85f : ds == DS_HELLS || ds == DS_TURTLE ? .55f : .72f;
  if (q.kind == RK_BROADWAY) k *= 1.05f;
  if (l.spd > 16) k = std::min(k, 3.4f);
  return k * day * .01f * geo[id].ease;
}

int Traffic::kindFor(int id) {
  const Lane &l = gMap.lane[id];
  const Road &q = gMap.road[l.road];
  const int ds = districtAt(l.p[l.p.size() / 2] + vec3{0, 5, 0});
  const float h = gEnv.hour;
  const bool night = h > 22 || h < 5.5f, work = h > 7 && h < 18, fast = l.spd > 16;
  //                          cab  sedan comp sport musc suv  limo police van truck bus sbike chop scoot bmx
  static const float city[] = {45, 17, 5, .7f, 1.8f, 7, 1.6f, 1.7f, 6.5f, 3.4f, 0, 1.4f, 1.0f, 1.4f, 2.6f},
                     hell[] = {33, 22, 9, .5f, 4, 9, .8f, 1.7f, 9, 5, 0, 1.4f, 2.0f, 1.0f, 1.6f},
                     nj[] = {3, 36, 17, 1.2f, 6, 18, .8f, 1.6f, 9, 6, 0, 1.4f, 2.2f, .6f, 0};
  const float *t = q.kind == RK_JERSEY ? nj : ds == DS_HELLS || ds == DS_PIERS || ds == DS_BRIDGE || ds == DS_TURTLE ? hell : city;
  float w[VK_N], sum = 0;
  for (int k = 0; k < VK_N; k++) w[k] = t[k];
  if (l.right < 0 && (q.kind == RK_AVENUE || q.hw > 8) && !fast && ds != DS_JERSEY) w[VK_BUS] = night ? 3 : 11;
  if (night) {
    w[VK_CAB] *= 1.4f;
    w[VK_BMX] = 0;
    w[VK_TRUCK] *= 1.3f;
  }
  if (!work) w[VK_VAN] *= .5f;
  if (ds == DS_THEATER) {
    w[VK_LIMO] *= h > 17 || h < 2 ? 5.f : 2.f;
    if (h > 17) w[VK_CAB] *= 1.25f;
  }
  if (ds == DS_MIDTOWN) w[VK_LIMO] *= 2.2f;
  if (ds == DS_GARMENT && work) w[VK_VAN] *= 2, w[VK_TRUCK] *= 2;
  if (fast || q.kind == RK_BRIDGE) w[VK_BMX] = 0, w[VK_SCOOTER] = 0, w[VK_CAB] *= .7f, w[VK_SEDAN] *= 1.5f;
  if (std::string(q.name) == "EAST RIVER DR") w[VK_TRUCK] = w[VK_BUS] = 0;
  if (hero.heat > 0) w[VK_POLICE] = 0;
  for (float x : w) sum += x;
  float f = r.f() * sum;
  for (int k = 0; k < VK_N; k++)
    if ((f -= w[k]) < 0) return k;
  return VK_CAB;
}

// Could the player notice something appearing at p? Behind him, round a corner or beyond reach he could not.
bool Traffic::seen(vec3 p, float reach) {
  const vec3 eye = hero.mode == PM_BOARD ? cam.eye : mcam.eye, q = p + vec3{0, 1.2f, 0}, d = q - eye;
  const float L = len(d);
  if (L > reach) return false;
  if (L < 16) return true;
  float c = dot(d, flat(hero.look)) / (L * std::max(.05f, len(flat(hero.look))));
  if (player.lookBack) c = -c;
  if (c < .52f) return false;
  return W.clear(eye, q);
}

// Puts a new driver on a lane. open: even where the player can see it, for filling the streets at the start.
bool Traffic::put(int id, float s, bool open) {
  const int kind = kindFor(id);
  const VehSpec &sp = VEH[kind];
  const Lane &l = gMap.lane[id];
  const float back = sp.axF + sp.half.x;
  if (s < back + 2 || s > l.len - sp.half.x - 3) return false;
  vec3 p, d;
  eval(id, s - sp.axF, p, d);
  const vec3 rt{-d.z, 0, d.x};
  const float D = len(flat(p - hero.p));
  if (D < (open ? 13.f : 30.f)) return false;
  auto hits = [&](vec3 q, float hx, float hz) {
    vec3 e = q - p;
    return fabsf(e.y) < 4 && fabsf(dot(e, d)) < sp.half.x + hx + 2.2f && fabsf(dot(e, rt)) < sp.half.z + hz + .35f;
  };
  int slot_ = -1;
  for (int i = 0; i < AG; i++) {
    const Agent &o = ag[i];
    if (!o.on) {
      if (slot_ < 0) slot_ = i;
      continue;
    }
    if (hits(o.p, VEH[o.kind].half.x, VEH[o.kind].half.z)) return false;
  }
  if (slot_ < 0) return false;
  for (auto &c : cars.v)
    if (c.on && c.mode != VM_RAIL && hits(c.p, c.s().half.x, c.s().half.z)) return false;
  if (!open && D < SIGHT && seen(p, SIGHT)) return false;
  float go = l.spd * .75f;
  go = std::min(go, sqrtf(3.2f * std::max(0.f, l.len - s - 5)));
  for (int e = lo[id]; e < hi[id]; e++) {
    const Agent &o = ag[ord[e]];
    const float f = o.s - rearOf(o) - s - (sp.half.x - sp.axF), b = s - back - o.s - noseOf(o);
    if (o.s > s) {
      go = std::min(go, sqrtf(o.v * o.v + 3.2f * std::max(0.f, f - 2.5f)));
      break;
    }
    if (b < 3 + o.v * 1.1f + std::max(0.f, o.v * o.v - go * go) / 5) return false;
  }
  Agent &a = ag[slot_];
  a = Agent();
  a.on = true;
  a.kind = (uint8_t)kind;
  a.gen = ++cars.gens;
  a.col = cars.paintFor(kind);
  a.drv = kind == VK_POLICE ? DR_COP : DR_CIVIL;
  a.at = tick;
  a.plan[0] = id;
  a.s = s;
  extend(a, 0);
  a.rude = kind == VK_CAB ? r.r(.35f, 1) : kind == VK_LIMO || kind == VK_BUS ? r.r(0, .4f) : r.r(0, .8f);
  a.pace = r.r(.84f, 1.08f) + a.rude * .10f;
  a.head = lerp(1.45f, .75f, a.rude) * r.r(.9f, 1.1f);
  a.s0 = lerp(2.7f, 1.4f, a.rude);
  a.A = lerp(1.9f, 2.9f, a.rude);
  a.off = r.r(.75f, 1.9f);
  a.vacant = kind == VK_CAB && r.chance(gEnv.hour > 16 && gEnv.hour < 19 ? .15f : .45f);
  if (kind == VK_BUS || kind == VK_TRUCK) a.A = 1.15f, a.pace *= .84f, a.s0 += .5f;
  if (kind == VK_BMX) a.pace = r.r(6.5f, 8.2f) / l.spd, a.A = 1.4f, a.head = .5f, a.s0 = 1;
  if (kind == VK_SCOOTER) a.pace = std::min(a.pace, 11 / l.spd);
  if (kind == VK_SPORTBIKE || kind == VK_CHOPPER) a.A = 3.6f, a.head = .7f, a.pace += .15f;
  if (sp.cls != VC_CAR) a.s0 = 1.2f;
  a.v = std::min(go, l.spd * a.pace);
  a.odo = r.r(0, 50);
  a.mindT = r.f();
  stand(a);
  return true;
}

// Axles on the path, the body between them. Used when a car first appears or comes back to its lane from nowhere.
void Traffic::stand(Agent &a) {
  const VehSpec &sp = VEH[a.kind];
  vec3 d, e;
  along(a, 0, a.F, d);
  a.F += vec3{-d.z, 0, d.x} * a.lat;
  along(a, sp.axR - sp.axF, a.T, e);
  a.T += vec3{-e.z, 0, e.x} * a.lat;
  a.dir = norm(a.F - a.T);
  a.T = a.F - a.dir * (sp.axF - sp.axR);
  a.p = a.T - a.dir * sp.axR;
}

void Traffic::drop(Agent &a) {
  if (a.car >= 0 && slot[a.car] == a.gen && cars.v[a.car].on && cars.v[a.car].gen == a.gen) cars.remove(a.car);
  if (a.car >= 0) slot[a.car] = 0;
  a.on = false;
  a.car = -1;
}

void Traffic::release(int car) {
  for (auto &a : ag)
    if (a.on && a.car == car) {
      slot[car] = 0;
      a.on = false;
      a.car = -1;
      Vehicle &c = cars.v[car];
      if (c.mode == VM_RAIL) c.mode = VM_SIM;
      c.lane = -1;
      c.in = VehCtl();
    }
}

void Traffic::sweep(vec3 p, float R) {
  for (auto &a : ag)
    if (a.on && len(a.p - p) < R) drop(a);
}

// The player has been moved: start again around the new place, with queues at the lights as if it had always been there.
void Traffic::reset(vec3 c) {
  for (auto &a : ag)
    if (a.on) {
      if (a.car >= 0 && a.car == hero.veh)
        slot[a.car] = 0, a.on = false;
      else
        drop(a);
    }
  for (auto &o : spot)
    if (o.car >= 0) {
      Vehicle &v = cars.v[o.car];
      if (v.on && slot[o.car] && o.car != hero.veh) cars.remove(o.car);
      slot[o.car] = 0;
      o.car = -1;
    }
  mid = spotMid = {1e6f, 0, 0};
  act.clear();
  jam = 0;
  coverage(c);
  for (int pass = 0; pass < 3; pass++)
    for (auto &q : act) {
      const float L = gMap.lane[q.lane].len, n = q.want * ease * L / 3;
      int k = (int)n + (r.f() < n - (int)n);
      while (k-- > 0) put(q.lane, r.r(4, L - 4), true);
    }
  const float dt = .1f;
  for (int k = 170; k-- > 0;) {
    clock_ = gTime - k * dt;
    sort();
    obstacles();
    for (int i = 0; i < AG; i++)
      if (ag[i].on) {
        think(i);
        move(i, dt);
        if ((k + i) % 3 == 0) ponder(i, .3f);
      }
  }
  clock_ = gTime;
  for (auto &a : ag) {
    a.at = tick;
    a.wait = std::min(a.wait, 3.f);
  }
}

// The lanes in reach and how many cars each should carry. The road the player is on, and what he can look along, gets its full share.
void Traffic::coverage(vec3 c) {
  if (len(flat(c - mid)) < 18 && actT > 0) return;
  mid = c;
  actT = 6;
  std::vector<int> ln;
  gMap.around(c, SIGHT + 20, ln);
  act.clear();
  float sum = 0;
  for (int id : ln) {
    const Lane &l = gMap.lane[id];
    vec3 a = l.p[0], b = l.p.back();
    float d = INF;
    for (auto &q : l.p) d = std::min(d, len(flat(q - c)));
    if (d > SIGHT + 20 || l.len < 16) continue;
    const bool sight = fabsf(cross(norm(flat(b - a)), flat(c - a)).y) < 24 || d < 100;
    float w = density(id) * (sight ? 1.f : .5f);
    act.push_back({id, w});
    sum += w * l.len;
  }
  const float most = AG * .9f;
  if (sum > most)
    for (auto &q : act) q.want *= most / sum;
}

void Traffic::refill(vec3 c) {
  // jam: share of drivers who have been standing for long without a red light. The more it is, the fewer come and the sooner those out of sight leave, so that
  // a full junction clears again. Every lane has its own share, but lanes that a green light has just emptied would draw in more and more cars, so there is a
  // limit for all of them together too. A chase empties the streets: people hear it coming
  coverage(c);
  if (act.empty()) return;
  const float few = ease * (1 - .6f * sat(jam * 8 - .1f)) * (hero.heat > 2 ? .38f : hero.heat > 1 ? .55f : 1.f), soon = 1 + 2.5f * sat(jam * 8 - .1f);
  float all = 0;
  for (auto &q : act) all += q.want * gMap.lane[q.lane].len;
  all = (all * 1.2f + 60) * few;
  for (int k = 0; k < 4 && ord.size() < all; k++) {
    const Act &q = act[r.i((int)act.size())];
    const float L = gMap.lane[q.lane].len, n = (float)(hi[q.lane] - lo[q.lane]);
    if (n + r.f() > q.want * L * few) continue;
    float held = 0;
    for (int e = lo[q.lane]; e < hi[q.lane]; e++) held += ag[ord[e]].wait;
    if (held > 5 * n && n > 1) continue;
    if (put(q.lane, r.r(4, L - 4), false)) {
      sort();
      break;
    }
  }
  Agent &a = ag[tick % AG];
  if (!a.on || a.st != T_DRIVE) return;
  const float d = len(flat(a.p - c));
  const bool clean = a.car < 0 || (!cars.v[a.car].mission && !cars.v[a.car].stolen);
  if (!clean) return;
  const float w = a.wait * soon;
  jam += ((a.wait > 12) - jam) * .0015f;
  if (d > GONE || (d > (hero.heat > 1 ? 60 : 110) && ord.size() > all * 1.06f && !seen(a.p)) || (d > 120 && w > 10 && !seen(a.p)) ||
      (d > 60 && a.slow > 48 && !seen(a.p)) || (d > 90 && w > 22 && !seen(a.p)) || (d > 45 && w > 45 && !seen(a.p)) ||
      (d > 170 && gMap.lane[a.plan[0]].link == false && hi[a.plan[0]] - lo[a.plan[0]] > 3 + 26 * gMap.lane[a.plan[0]].len * .01f && !seen(a.p)))
    drop(a);
}

// ---- the tick ---------------------------------------------------------------
// Agents in the order they stand on their lanes. The order hardly changes from tick to tick, so sorting by insertion is next to free.
void Traffic::sort() {
  for (int l : touched) lo[l] = hi[l] = 0;
  touched.clear();
  static std::vector<uint8_t> has;
  has.assign(AG, 0);
  size_t n = 0;
  for (int i : ord)
    if (ag[i].on && ag[i].st == T_DRIVE) ord[n++] = i, has[i] = 1;
  ord.resize(n);
  for (int i = 0; i < AG; i++)
    if (ag[i].on && ag[i].st == T_DRIVE && !has[i]) ord.push_back(i);
  auto less = [&](int a, int b) {
    const Agent &x = ag[a], &y = ag[b];
    return x.plan[0] != y.plan[0] ? x.plan[0] < y.plan[0] : x.s < y.s;
  };
  for (size_t i = 1; i < ord.size(); i++) {
    int v = ord[i];
    size_t j = i;
    while (j > 0 && less(v, ord[j - 1])) {
      ord[j] = ord[j - 1];
      j--;
    }
    ord[j] = v;
  }
  for (size_t i = 0; i < ord.size();) {
    int l = ag[ord[i]].plan[0];
    size_t j = i;
    while (j < ord.size() && ag[ord[j]].plan[0] == l) j++;
    lo[l] = (int)i;
    hi[l] = (int)j;
    touched.push_back(l);
    i = j;
  }
}

// Everything a driver must not run into, hashed by place.
void Traffic::obstacles() {
  asks.clear();
  for (int i : ord)
    if (Agent &a = ag[i]; a.askLane >= 0) {
      if (a.wait < 1) {
        a.askLane = -1;
        a.asked = 0;
        continue;
      }
      const Lane &l = gMap.lane[a.askLane];
      asks.push_back({a.askLane, i, a.s * l.len / gMap.lane[a.plan[0]].len - rearOf(a)});
    }
  ob.clear();
  for (int i = 0; i < AG; i++)
    if (const Agent &a = ag[i]; a.on && a.st == T_DRIVE) {
      const VehSpec &s = VEH[a.kind];
      ob.push_back({a.p, a.dir, a.dir * a.v, s.half.x, s.half.z, i, -1});
    }
  for (auto &c : cars.v)
    if (c.on && c.mode != VM_RAIL) ob.push_back({c.p, norm(flat(c.fwd())), c.v, c.s().half.x, c.s().half.z, 1000 + c.id, -1});
  if (recd.count) {
    const Snap &s = recd.at(recd.count - 1);
    for (int i = 0; i < NPC_N; i++) {
      const NpcS &n = s.npc[i];
      if (n.id < 0 || n.pose == PK_DRIVE || n.pose == PK_ENTER) continue;
      vec3 f = yawDir(n.yaw);
      ob.push_back({n.p, f, f * n.speed, .3f, .3f, 2000 + i, -1});
    }
  }
  if (!hero.riding() && hero.mode != PM_SWIM) ob.push_back({hero.p, yawDir(hero.yaw), hero.v, .32f, .32f, 3000, -1});
  std::fill(cell.begin(), cell.end(), -1);
  for (int i = 0; i < (int)ob.size(); i++) {
    int k = ((int)floorf(ob[i].p.x / 20) & 31) * 32 + ((int)floorf(ob[i].p.z / 20) & 31);
    ob[i].next = cell[k];
    cell[k] = i;
  }
}

void Traffic::step(float dt, vec3 c) {
  if (!ready) init();
  tick++;
  clock_ = gTime;
  actT -= dt;
  if (len(flat(c - last)) > 60) reset(c);
  last = c;
  hear(c);
  for (int i = 0; i < AG; i++) {
    Agent &a = ag[i];
    if (!a.on || a.car < 0) continue;
    Vehicle &v = cars.v[a.car];
    if (!v.on || v.gen != a.gen) {
      slot[a.car] = 0;
      a.on = false;
      continue;
    }
    if (v.driver == DR_PLAYER || v.stolen || v.mission) {
      slot[a.car] = 0;
      stray.push_back({a.car, a.gen, gTime});
      a.on = false;
      continue;
    }
    if (a.st == T_DRIVE && v.mode != VM_RAIL) {
      a.st = T_HIT;
      a.tm = 0;
      a.wait = 0;
    }
  }
  sort();
  obstacles();
  for (int i = 0; i < AG; i++) {
    Agent &a = ag[i];
    if (!a.on) continue;
    if (a.st != T_DRIVE) {
      crashed(i, dt);
      continue;
    }
    const int ph = (int)((tick + i) & 3);
    if (a.car >= 0) {
      if (ph & 1) think(i);
      move(i, dt);
      sync(i, dt);
    } else if (!ph) {
      think(i);
      move(i, (tick - a.at) * dt);
    }
    a.at = a.car >= 0 || !ph ? tick : a.at;
    if (((tick + i) & 31) == 0 && ag[i].on) ponder(i, 32 * dt);
  }
  refill(c);
  if ((tick & 3) == 0) {
    promote(c);
    record();
  }
  if (tick % 5 == 0) parked(c);
}

// ---- which of them are real -------------------------------------------------
// The nearest drivers hold slots in `cars`. Either side of the border looks the same, so this may happen in plain sight.
void Traffic::promote(vec3 c) {
  int other = 0;
  for (auto &v : cars.v) other += v.on && !slot[v.id];
  const int room = std::max(0, VEH_MAX - KEEP - other), most = std::max(0, room - std::min(kerb, room / 3));
  const vec3 q = c + flat(hero.v) * .7f;
  static std::vector<std::pair<float, int>> o;
  o.clear();
  for (int i = 0; i < AG; i++) {
    Agent &a = ag[i];
    if (!a.on) continue;
    float d = len(a.p - q);
    if (a.car >= 0) d = a.st != T_DRIVE || cars.v[a.car].health < .97f || cars.v[a.car].dent >= 0 ? d * .4f : d * .85f;
    if (d < 150)
      o.push_back({d, i});
    else if (a.car >= 0)
      o.push_back({1e4f + d, i});
  }
  std::sort(o.begin(), o.end());
  int left = most;
  for (auto &e : o) {
    Agent &a = ag[e.second];
    if (e.first < 1e4f && left > 0) {
      left--;
      continue;
    }
    if (a.car < 0) continue;
    Vehicle &v = cars.v[a.car];
    if (a.st != T_DRIVE || v.health < .97f || v.dent >= 0 || v.broken || v.driver < 0) {
      if (e.first > 90 && !seen(a.p))
        drop(a);
      else
        left--;
      continue;
    }
    slot[a.car] = 0;
    cars.remove(a.car);
    a.car = -1;
  }
  left = most;
  for (auto &e : o) {
    if (left-- <= 0 || e.first >= 1e4f) break;
    Agent &a = ag[e.second];
    if (a.car >= 0) continue;
    int free_ = 0;
    for (auto &v : cars.v) free_ += !v.on;
    if (free_ <= KEEP) break;
    if (a.at != tick) {
      move(e.second, (tick - a.at) * DT);
      a.at = tick;
    }
    int i = cars.spawn(a.kind, a.p, atan2f(a.dir.z, a.dir.x), VM_RAIL, a.col);
    if (i < 0) break;
    Vehicle &v = cars.v[i];
    v.gen = a.gen;
    v.driver = a.drv;
    v.engine = VEH[a.kind].cls != VC_BICYCLE;
    a.car = i;
    slot[i] = a.gen;
    for (int k = 0; k < 4; k++) v.spin[k] = a.odo / v.s().wheelR, v.contact[k] = true;
    sync(e.second, DT);
  }
}

// The kerb. A space keeps its car; when somebody drives it away the space stays empty for a while.
void Traffic::parked(vec3 c) {
  if (len(flat(c - spotMid)) > 9) {
    spotMid = c;
    near_.clear();
    for (int a = -7; a <= 7; a++)
      for (int b = -7; b <= 7; b++)
        for (int i : spotBin[(((int)floorf(c.x / 40) + a) & 63) * 64 + (((int)floorf(c.z / 40) + b) & 63)])
          if (len(flat(spot[i].p - c)) < 262) near_.push_back(i);
  }
  int other = 0, moving = 0;
  for (auto &v : cars.v)
    if (v.on) {
      if (!slot[v.id])
        other++;
      else if (slot[v.id] < PARKED)
        moving++;
    }
  const int room = std::max(0, VEH_MAX - KEEP - other), most = std::max(0, std::min(room - moving, std::max(room / 3, 6)));
  const vec3 q = c + flat(hero.v) * .5f;
  static std::vector<std::pair<float, int>> o;
  o.clear();
  for (int i : near_) {
    Spot &k = spot[i];
    if (k.car >= 0) {
      Vehicle &v = cars.v[k.car];
      if (!v.on || v.gen != PARKED + i) {
        slot[k.car] = 0;
        k.car = -1;
        k.gone = gTime;
        continue;
      }
      if (v.mode != VM_PARKED || v.driver >= 0 || v.stolen || v.mission || v.health < .97f || v.dent >= 0 || len(flat(v.p - k.p)) > .4f) {
        if (player.target == k.car && v.driver < 0) continue;
        slot[k.car] = 0;
        stray.push_back({k.car, v.gen, gTime});
        k.car = -1;
        k.gone = gTime;
        continue;
      }
    } else if (gTime - k.gone < 900)
      continue;
    float d = len(flat(k.p - q));
    for (auto &v : cars.v)
      if (v.on && v.mode == VM_SIM && v.id != hero.veh && dot(v.v, v.v) > 9) d = std::min(d, len(flat(k.p - v.p - v.v * .4f)) + 8);
    if (k.car >= 0) d *= .85f;
    if (d < 70 || k.car >= 0) o.push_back({d, i});
  }
  std::sort(o.begin(), o.end());
  kerb = 0;
  for (auto &e : o) kerb += e.first < 55;
  for (size_t e = 0; e < o.size(); e++) {
    Spot &k = spot[o[e].second];
    if ((int)e < most && o[e].first < 70) continue;
    if (k.car >= 0) {
      slot[k.car] = 0;
      cars.remove(k.car);
      k.car = -1;
    }
  }
  for (size_t e = 0; e < o.size() && (int)e < most; e++) {
    Spot &k = spot[o[e].second];
    if (k.car >= 0 || o[e].first >= 70) continue;
    int free_ = 0;
    for (auto &v : cars.v) free_ += !v.on;
    if (free_ <= KEEP) break;
    const vec3 p = k.p;
    const float R = VEH[k.kind].half.x;
    bool taken = len(flat(hero.p - p)) < 1.2f && !hero.riding();
    for (auto &v : cars.v)
      if (v.on && fabsf(v.p.y - p.y) < 3 && len(flat(v.p - p)) < 9) {
        vec3 l = v.local(p), h = v.s().half;
        taken |= fabsf(l.x) < h.x + R * .9f && fabsf(l.z) < h.z + VEH[k.kind].half.z * .8f;
      }
    if (taken) continue;
    const int i = cars.spawn(k.kind, p, k.yaw, VM_PARKED, k.col);
    if (i < 0) break;
    cars.v[i].gen = PARKED + o[e].second;
    cars.v[i].locked = k.locked;
    k.car = i;
    slot[i] = PARKED + o[e].second;
  }
  // what was ours once and stands about: taken away when nobody can see it any more
  for (size_t i = 0; i < stray.size();) {
    Vehicle &v = cars.v[stray[i].car];
    if (!v.on || v.gen != stray[i].gen) {
      stray[i] = stray.back();
      stray.pop_back();
      continue;
    }
    if (v.driver == DR_PLAYER || v.mission || stray[i].car == hero.veh || player.target == stray[i].car) {
      stray[i].t = gTime;
      i++;
      continue;
    }
    const float d = len(flat(v.p - c)), t = gTime - stray[i].t;
    if (v.driver == DR_NONE && !v.stolen && !v.wrecked && t > 14 && d < 120 && hero.heat <= 0 && dot(v.v, v.v) < .1f && v.health > .35f &&
        (v.s().cls != VC_CAR || v.up().y > .6f) && len(v.p - hero.p) > 4 && fetch(v.id)) {
      stray[i] = stray.back();
      stray.pop_back();
      continue;
    }
    const bool own = v.stolen && !v.wrecked, many = stray.size() > (own ? 14u : v.wrecked ? 4u : 8u);
    if (v.driver <= DR_CIVIL &&
        ((own ? d > 260 && t > 90 : d > 110 && t > 6) || (many && (own ? d > 110 : d > 22) &&
                                                          t > (own         ? 90
                                                               : v.wrecked ? 15
                                                                           : 40))) &&
        !seen(v.p)) {
      cars.remove(stray[i].car);
      stray[i] = stray.back();
      stray.pop_back();
      continue;
    }
    i++;
  }
}
