// GRIDLOCK '02 - the jobs: how they run
#include "missions/missions.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/mesh.h"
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
#include "ui/dash.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "police/police.h"
#include "skate/skater.h"
#include "skate/skater_step.h"
#include "player/player.h"
#include "player/player_step.h"
#include "replay/replay.h"
#include "replay/replay_edit.h"
#include "player/chase_cam.h"
#include "player/mode_cam.h"
#include "places/beacons.h"
#include "places/where.h"
#include "places/places.h"
#include "missions/cast.h"

// ---- the jobs: who gives them, where he stands, what must be done before ----
const Def DEF[] = {
    {"BLOCK PARTY", C_MINA, {-38, 1, 8.4f}, -PI / 2, {-1, -1, -1}, 100, true, nullptr},
    {"MURRAY'S BIG YELLOW HEART",
     C_MURRAY,
     {-77.2f, 1, 20},
     PI,
     {0, -1, -1},
     400,
     false,
     "Dex, a cabbie named Murray is crying on Tenth Avenue. It is scaring the pigeons. Go see what he wants."},
    {"TENDER LOVING CHROME",
     C_LORRAINE,
     {-78.1f, 1, -27.7f},
     0,
     {1, -1, -1},
     2500,
     true,
     "This is a friend of Murray's. Do not talk. There is a pay phone on Tenth by 48th Street. Be next to it, hon."},
    {"ZOOM ZOOM",
     C_MO,
     {253.5f, 1, 200},
     0,
     {1, -1, -1},
     700,
     false,
     "Yo, Dex? Mo, Zoom Zoom Couriers. Six guys called in sick, and I have four guys. Eighth Avenue and 44th. Bring legs."},
    {"NO PARKING ANY TIME",
     C_MO,
     {429.5f, 1, 126},
     0,
     {3, -1, -1},
     2000,
     false,
     "It's Mo. The Boot Boys clamped my bikes. My BICYCLES, Dex. Meet me in Times Square. We settle this on the road."},
    {"THUNDER AVENUE 3",
     C_VIC,
     {-280.5f, 1, 953.4f},
     0,
     {2, -1, -1},
     3000,
     false,
     "Dex? Vic Lazlo. Director. I saw you drive and I wept. 34th and Eleventh. Bring insurance, or do not mention insurance."},
    {"BUMPER CROP",
     C_LORRAINE,
     {-1646, 41, 161},
     PI,
     {2, -1, -1},
     4000,
     false,
     "Lorraine again, hon. That parking man, Lott, moved in next to my mother in Palisade Heights. Come see. I borrowed a bus."},
    {"THE WEDNESDAY BRIDGE CLUB",
     C_BEA,
     {98.6f, 1, -560},
     PI,
     {6, -1, -1},
     5000,
     false,
     "Hello dear, is this the driver? Three ladies need a lift to the bank and, a little later, very quickly, from it. Ninth and 54th."},
    {"NINE TONS OF QUARTERS",
     C_MURRAY,
     {-77.2f, 1, 20},
     PI,
     {4, 7, -1},
     8000,
     false,
     "Kid, it's Murray. Every quarter from every meter in Manhattan is driving around in ONE van. I need you to sit down before I say the rest."},
    {"CROSSTOWN",
     C_CHIP,
     {1800, 1, -771.6f},
     PI / 2,
     {4, -1, -1},
     5000,
     false,
     "This is Chip. Of the Boot Boys. Rematch. Real cars, First Avenue to the river. Loser writes the other guy's tickets."},
    {"WATER LANDING",
     C_VIC,
     {-480, 1, 21.6f},
     -PI / 2,
     {5, -1, -1},
     6000,
     false,
     "Vic here. The studio wants a bigger ending. I have a sports car, an aircraft carrier, and a permit for a picnic. Pier 86."},
    {"THE LOT",
     C_MINA,
     {-38, 1, 8.4f},
     -PI / 2,
     {8, 9, 10},
     25000,
     false,
     "Dex, it's Mina. Lott has papers. Bulldozers on Monday: our block is a nine-floor garage. Everyone is here. Come home."},
};

// ---- what the scripts are written with --------------------------------------
void Missions::next(int s) {
  st = s < 0 ? st + 1 : s;
  t = 0;
  enter = true;
}

void Missions::goal(vec3 p, const std::string &s, float R, bool light) {
  gDash.task = s;
  gDash.goalOn = true;
  gDash.goal = p;
  gDash.blip(p, 0xffd040, BI_GOAL, true);
  if (light) beacons.add(onLand(p), R, 0xffc030);
}

// Puts a mission car in its place as soon as the streets there are loaded. Null until then.
Vehicle *Missions::need(int k, int kind, vec3 p, float yaw, vec3 col) {
  if (Vehicle *c = veh(k)) return c;
  if (car[k].i >= 0 || len2(flat(p - hero.p)) > 140 * 140 || !Driver::loaded(p)) return nullptr;
  p = onLand(p);
  for (auto &c : cars.v)
    if (c.on && c.id != hero.veh && !c.mission && len(c.p - p) < VEH[kind].half.x + c.s().half.x + .6f) cars.remove(c.id);
  int i = cars.spawn(kind, p, yaw, VM_PARKED, col);
  if (i < 0) {
    int far = -1;
    float fd = 60;
    for (auto &c : cars.v)
      if (c.on && !c.mission && c.id != hero.veh && c.driver != DR_COP) {
        float d = len(c.p - hero.p);
        if (d > fd) {
          fd = d;
          far = c.id;
        }
      }
    cars.remove(far);
    i = cars.spawn(kind, p, yaw, VM_PARKED, col);
  }
  if (i < 0) return nullptr;
  cars.v[i].mission = true;
  car[k] = {i, cars.v[i].gen};
  return &cars.v[i];
}

// A car that has to last: it keeps its wheels, and only share f of any damage counts. `last` remembers its health.
void Missions::tough(Vehicle *c, float f, float &last) {
  if (!c || c->wrecked) return;
  if (last <= 0 || c->health > last) last = c->health;
  c->health = last = last - (last - c->health) * f;
  c->broken &= ~(15u << VP_WHEEL_FL);
  c->loose &= ~(15u << VP_WHEEL_FL);
  for (float &q : c->toe) q = clampf(q, -.05f, .05f);
}

// The same for whatever the player drives on a job, so that one bad corner does not cost him the evening.
void Missions::nurse(float f) {
  if (hero.veh != nurseV) {
    nurseV = hero.veh;
    nurseHp = 0;
  }
  tough(mine(), f, nurseHp);
}

vec3 Missions::nearSpray() {
  vec3 b = SPRAY[0].p;
  for (auto &q : SPRAY)
    if (len2(q.p - hero.p) < len2(b - hero.p)) b = q.p;
  return b;
}

// How hard the player ran into mission car k in this tick, m/s. Ramming hurts these more than it hurts the rest of the city.
float Missions::rammed(int k) const {
  float m = 0;
  if (veh(k))
    for (auto &e : gEvents.last)
      if (e.type == EV_CRASH && ((e.who == car[k].i && e.by == DR_PLAYER) || (e.who == hero.veh && len2(flat(e.p - cars.v[car[k].i].p)) < 16)))
        m = std::max(m, e.mag);
  return m;
}

// Mission car k is where he should be: points him back to it when he is not aboard.
bool Missions::atWheel(int k, const char *what) {
  if (Vehicle *c = veh(k)) {
    tipT = c->up().y < .35f && len(c->v) < 1.5f && c->s().cls == VC_CAR ? tipT + DT : 0;
    if (tipT > 3) {
      tipT = 0;
      float w = c->yaw();
      c->p.y = W.ground(c->p.x, c->p.z, c->p.y + 1).y + .2f;
      c->q = qaxis({0, 1, 0}, -w);
      c->v = c->w = {0, 0, 0};
      snd.play(SX_THUD, .6f);
    }
  }  // on its roof nobody could get in: friendly New Yorkers turn it over
  if (aboard(k)) {
    stuckT = 0;
    return true;
  }
  if (Vehicle *c = veh(k)) {
    pull = c->id;
    if (hero.mode == PM_ENTER && (stuckT += DT) > 9) {
      float s;
      int l = gMap.nearest(c->p, &s, {0, 0, 0}, false, 40);
      stuckT = 0;
      if (l >= 0) {
        vec3 d, q = gMap.at(l, s, &d);
        for (auto &o : cars.v)
          if (o.on && !o.mission && o.driver != DR_PLAYER && len2(o.p - q) < 40) cars.remove(o.id);
        c->p = q + vec3{0, .2f, 0};
        c->q = qaxis({0, 1, 0}, -atan2f(d.z, d.x));
        c->v = c->w = {0, 0, 0};
        snd.play(SX_THUD, .5f);
        gDash.hint("Two pigeons and a tourist pull it out onto the road", 3);
      }
    }  // wedged where he cannot climb in
    gDash.task = what;
    gDash.goalOn = true;
    gDash.goal = c->p;
    gDash.blip(c->p, 0x4aa8ff, BI_CAR, true);
    beacons.add(c->p, 1.4f, 0x4aa8ff);
  }
  return false;
}

void Missions::talk(int slot, std::vector<Beat> b, std::function<void()> then) {
  if (rerun && st == 0) {
    then();
    face = true;
    return;
  }
  with = slot;
  scene = std::move(b);
  beat = 0;
  beatT = 0;
  beatD = 0;
  after = std::move(then);
  gDash.line.clear();
  gDash.lineT = 0;
}

// Sees the keys before the player does. True while his hands are tied.
bool Missions::keys(const Input &in) {
  if (awake < 0) awake = 0;
  if (in.hit[K_ACT]) gKeys.act = true;
  if (in.hit[K_T]) gKeys.retry = true;
  if (in.hit[K_OK] || in.hit[K_OLLIE] || in.hit[K_ENTER]) gKeys.ok = true;
  if (talking() || places.busy() || own) return true;
  // F takes the car the job needs, also when something else is parked closer
  if (in.hit[K_ENTER] && player.sinceMode > .2f && reach(pull)) {
    player.beginEnter(pull);
    return true;
  }
  return false;
}

bool Missions::reach(int i) const {
  if (i < 0 || hero.mode != PM_FOOT) return false;
  const Vehicle &c = cars.v[i];
  vec3 l = c.local(hero.p + vec3{0, .5f, 0}), h = c.s().half;
  return c.on && !c.wrecked && (c.up().y > .35f || c.s().cls != VC_CAR) && len(c.v) < 7 && fabsf(l.x) < h.x + 2 && fabsf(l.z) < h.z + 2 && fabsf(l.y) < 2;
}  // beside car i, and it can be got into

void Missions::keep(int slot) {
  const Vehicle *c = mine();
  if (!c) c = veh(slot);
  if (!c) return;
  save.slot = slot;
  save.health = std::max(.8f, c->health);
  save.m = cur;
  save.st = st;
  save.cnt = cnt;
  save.kind = c->kind;
  save.p = c->p;
  save.col = c->col;
  save.yaw = c->yaw();
  save.heat = hero.heat;
  std::copy(num, num + 8, save.num);
}

void Missions::resume() {
  st = save.st;
  cnt = save.cnt;
  std::copy(save.num, save.num + 8, num);
  act[0].on = false;
  W.stream(save.p, {0, 0, 0}, true);
  player.toFoot(save.p, save.yaw);
  for (auto &c : cars.v)
    if (c.on && len2(c.p - save.p) < 100) cars.remove(c.id);
  if (Vehicle *c = need(save.slot, save.kind, save.p + vec3{0, .3f, 0}, save.yaw, save.col)) {
    c->health = save.health;
    player.enter(c->id);
  }
  mcam.yaw = cam.yaw = save.yaw;
  hero.heat = save.heat;
}

void Missions::begin(int m, bool place, bool again) {
  if (!place || save.m != m) save.m = -1;
  rerun = again;
  auto go_ = [this, m] {
    cur = m;
    story = true;
    st = 0;
    t = total = 0;
    enter = true;
    cnt = 0;
    failed = -1;
    for (auto &n : num) n = 0;
    for (int i = 1; i < 8; i++) act[i].on = false;
    for (auto &c : car) c = Slot();
    race = Race();
    for (auto &d : drv) d = Driver();
    gDash.clearJob();
    if (DEF[m].phone)
      act[0].on = false;
    else
      act[0].put(DEF[m].who, DEF[m].at, DEF[m].yaw);
  };
  clean();
  if (!place) {
    go_();
    return;
  }
  places.dip([this, m, go_] {
    const Def &d = DEF[m];
    vec3 p = d.at + yawDir(d.yaw) * (d.phone ? .9f : 2.f);
    if (hero.veh >= 0) {
      cars.v[hero.veh].driver = DR_NONE;
      cars.v[hero.veh].in = VehCtl();
    }
    W.stream(p, {0, 0, 0}, true);
    if (m == 0) {
      hero.p = {-33, 0, -1};
      hero.yaw = 0;
      player.toFoot(hero.p, 0);
      player.toBoard();
      sk8.respawn(hero.p, 0);
    } else
      player.toFoot(Player::freeNear(onLand(p), p.y + .5f), wrapPi(d.yaw + PI));
    mcam.yaw = cam.yaw = hero.yaw;
    hero.hp = 1;
    hero.heat = 0;
    go_();
    if (save.m == m) resume();
  });
}

int Missions::goon(vec3 p, float yaw, float hp) {
  static Rng q(77);
  int i = police.thug(onLand(p), yaw, WP_FISTS, bootLook(q), false, hp);
  if (i >= 0) goons.push_back(i);
  return i;
}  // one of Lott's Boot Boys, on guard until roused

void Missions::clean() {
  police.callOff();
  goons.clear();
  for (auto &s : car) {
    if (s.i >= 0 && cars.v[s.i].on && cars.v[s.i].gen == s.gen) {
      Vehicle &c = cars.v[s.i];
      c.mission = false;
      if (c.driver > 0) {
        c.driver = DR_NONE;
        c.in = VehCtl();
        c.in.brk = 1;
      }
      if (len(c.p - hero.p) > 130) cars.remove(s.i);
    }
    s = Slot();
  }
  scene.clear();
  own = false;
  gDash.clearJob();
}

// It is done: the credits roll beside whatever he does next (Front::credits), the limousine comes home, and from now on the block pays rent.
void Missions::finale() {
  roll = 0;
  park(VK_LIMO, 0x0c0d10);
  phone(C_LORRAINE, "Checked the river, hon. Your limousine FLOATS. I left it outside your place. It smells like mints and bass.", 24);
  phone(C_MINA, "We own a parking lot now, Dex. A small one. Four spaces. You get the rent every morning. Don't be weird about it.", 34);
}

void Missions::fetch(size_t i) {
  pick = i;
  garage = owns[i].first;
  garageCol = owns[i].second;
  giftGone = false;
  if (gift.i >= 0 && cars.v[gift.i].on && cars.v[gift.i].gen == gift.gen) {
    cars.v[gift.i].mission = false;
    if (gift.i != hero.veh) cars.remove(gift.i);
  }
  gift = Slot();
}

void Missions::pass(const char *last) {
  save.m = -1;
  const Def &d = DEF[cur];
  int m = cur;
  bool again = done >> m & 1;
  done |= 1u << m;
  places.pay(again ? d.pay / 4 : d.pay);
  gDash.say("JOB DONE", std::string(d.name) + (again ? "  (again)  $" : "  $") + commas(again ? d.pay / 4 : d.pay), 0xffc020, 5);
  snd.play(SX_PASSED, .75f);
  if (last) say(d.who, last);
  if (m == 11 && !again) finale();
  clean();
  cur = -1;
  story = false;
  restT = 6;
}

void Missions::fail(const std::string &why) {
  int m = cur;
  bool s = story;
  clean();
  cur = -1;
  story = false;
  restT = 5;
  gDash.say(s ? "JOB BUNGLED" : "OVER", why, 0xff5a4a, 4);
  snd.play(SX_FAILED, .65f);
  if (s) {
    failed = m;
    failT = 25;
  }
}

bool Missions::open(int m) const {
  if (m && !(done & 1)) return false;
  for (int n : DEF[m].need)
    if (n >= 0 && !(done >> n & 1)) return false;
  return true;
}

// ---- races ------------------------------------------------------------------
// Gates of a street race are pulled onto the lane that leads the right way.
void Missions::raceStart(std::vector<vec3> gates, int laps, float R, bool lanes) {
  race = Race();
  race.gate = std::move(gates);
  race.laps = laps;
  race.R = R;
  auto &g = race.gate;
  if (lanes)
    for (size_t i = 0; i < g.size(); i++) {
      float s;
      int l = gMap.nearest(g[i], &s, norm(flat(i ? g[i] - g[i - 1] : g[1] - g[0])), false, 9);
      if (l >= 0) g[i] = gMap.at(l, s) + vec3{0, .5f, 0};
    }
}

void Missions::raceFoe(int slot, float top) {
  Race::Foe f;
  f.slot = slot;
  f.top = top;
  race.foe.push_back(f);
}

// Off his wheels for too long, or they lie in the river: back to the last gate with another set of the same.
void Missions::regate() {
  const Vehicle *o = veh(0);
  num[1] = 0;
  if (!o || places.busy()) return;
  places.dip([this, kind = o->kind, col = o->col, hp = std::max(.5f, o->health)] {
    if (!race.at || race.over || hero.veh >= 0) return;
    race.trail.clear();
    const vec3 p = race.g(race.at - 1), d = flat(race.g(race.at) - p);
    const float yaw = atan2f(d.z, d.x);
    W.stream(p, {0, 0, 0}, true);
    if (veh(0)) cars.remove(car[0].i);
    car[0] = Slot();
    player.toFoot(onLand(p), yaw);
    for (auto &c : cars.v)
      if (c.on && !c.mission && len2(c.p - p) < 100) cars.remove(c.id);
    if (Vehicle *c = need(0, kind, p, yaw, col)) {
      c->health = hp;
      player.enter(c->id);
    }
    mcam.yaw = cam.yaw = yaw;
    gDash.say("LAST GATE", "Somebody fished it out", 0xffc020, 1.6f);
  });
}

// 0 on the way, 1 finished; race.place tells how. Rivals wait for a player who falls behind and hurry after one who leads.
int Missions::raceStep(float dt, const char *what) {
  Race &q = race;
  if (q.count > 0) {
    float c = q.count;
    q.count -= dt;
    own = true;
    if (Vehicle *m = mine()) {
      m->v = vec3{0, std::min(0.f, m->v.y), 0};
      m->in = VehCtl();
      m->in.hand = true;
    }
    for (int i = 3; i >= 1; i--)
      if (c > i && q.count <= i) {
        gDash.say(std::to_string(i), "", 0xffc020, .8f);
        snd.play(SX_BELL, .5f, 0, .8f);
      }
    if (q.count <= 0) {
      own = false;
      gDash.say("GO!", "", 0x7af08a, .9f);
      snd.play(SX_BELL, .8f, 0, 1.4f);
    }
    for (auto &f : q.foe)
      if (Vehicle *c = veh(f.slot)) {
        c->mode = VM_SIM;
        c->driver = DR_RACER;
        c->engine = true;
        c->in = VehCtl();
        c->in.hand = true;
      }
    gDash.task = what;
    return 0;
  }
  q.t += dt;
  vec3 G = q.g(q.at);
  goal(G, what, q.R * .55f);
  if (q.at < q.last()) beacons.add(onLand(q.g(q.at + 1)), q.R * .35f, 0x8a7a40, false);
  float me = q.along(q.at, hero.p);
  q.liftT -= dt;
  if (const Vehicle *m = mine())
    if (m->up().y > .9f && (q.trail.empty() || len(flat(m->p - q.trail.back().p)) > 8)) {
      q.trail.push_back({m->p, norm(flat(q.trail.empty() ? m->fwd() : m->p - q.trail.back().p)), q.at});
      if (q.trail.size() > 24) q.trail.erase(q.trail.begin());
    }
  if (near2(G, hero.p, q.R, 6)) {
    q.at++;
    snd.play(SX_CHECKPOINT, .6f);
    if (q.at > q.last()) q.over = true;
  }
  q.place = 1 + q.home;
  for (auto &f : q.foe) {
    Vehicle *c = veh(f.slot);
    if (!c || c->wrecked || f.in) continue;
    if (c->driver < 0) c->driver = DR_RACER;
    vec3 g = q.g(f.at), nx = q.g(std::min(f.at + 1, q.last()));
    float s = q.along(f.at, c->p);
    if (s > me && !q.over) q.place++;
    // one who got stuck far behind and out of sight turns up again in the mirror: on the player's own trail, 140 meters back
    if (s < me && q.liftT <= 0 && q.trail.size() > 18 && len2(flat(c->p - hero.p)) > 260 * 260) {
      const Race::Mark &w = q.trail[q.trail.size() - 18];
      if (dot(flat(w.p - hero.p), yawDir(cam.yaw)) < -40 && cars.nearest(w.p, 7) < 0) {
        c->p = w.p + vec3{0, .1f, 0};
        c->q = qaxis({0, 1, 0}, -atan2f(w.d.z, w.d.x));
        c->v = w.d * 18;
        c->w = {0, 0, 0};
        f.at = w.at;
        f.d = Driver();
        g = q.g(f.at);
        nx = q.g(std::min(f.at + 1, q.last()));
        q.liftT = 9;
      }
    }
    float lead = (f.at - q.at) * 250.f + len(flat(G - hero.p)) - len(flat(g - c->p)), top = f.top * clampf(1 - lead / 400, .5f, 1.1f);
    f.d.drive(*c, g, norm(flat(nx - g)) * 6, top, true, dt);
    if (near2(g, c->p, std::max(9.f, q.R), 7)) {
      if (++f.at > q.last()) {
        f.in = true;
        f.place = ++q.home;
      }
    }
    gDash.blip(c->p, 0xff6a3a, BI_ENEMY, true);
  }
  if (!q.foe.empty()) {
    gDash.countName = "PLACE";
    gDash.count = q.place;
    gDash.countMax = (int)q.foe.size() + 1;
  }
  return q.over ? 1 : 0;
}

// ---- what is on offer while nothing is running ------------------------------
void Missions::quit(const std::string &why) {
  clean();
  cur = -1;
  restT = 2;
  if (!why.empty()) gDash.say(why, shift ? "Earned $" + commas(shift) : "", 0xffc020, 3);
  shift = 0;
  streak = 0;
}

void Missions::sceneStep(float dt) {
  if (scene.empty()) return;
  if (hero.veh >= 0) cars.v[hero.veh].v *= .96f;
  if (gKeys.ok && beatT > .3f) beatD = 0;
  beatT += dt;
  gKeys.ok = false;
  if (beatD > 0 && beatT < beatD) return;
  if (beatD > 0 || beatT > .02f + beatD) {
    if (beatD > 0 || beat > 0) {
      gDash.line.clear();
      gDash.lineT = 0;
    }
  }
  if (beat >= scene.size()) {
    scene.clear();
    face = true;
    gDash.line.clear();
    if (after) {
      auto f = std::move(after);
      after = nullptr;
      f();
    }
    return;
  }
  const Beat &b = scene[beat++];
  beatT = 0;
  beatD = 1.2f + strlen(b.text) * .048f;
  gDash.talk(CAST_NAME[b.who], b.text, beatD + .1f);
}

// After a scene and at the start of a second try he looks down the road he has to take.
void Missions::look(vec3 to) {
  vec3 w = flat(to - hero.p);
  if (len(w) > 60) {
    auto r = gMap.route(hero.p, to);
    float go_ = 24;
    for (size_t i = 1; i < r.size(); i++)
      if ((go_ -= len(r[i] - r[i - 1])) < 0) {
        w = flat(r[i] - hero.p);
        break;
      }
  }
  if (len(w) < 1) return;
  const float y = atan2f(w.z, w.x);
  mcam.yaw = y;
  if (hero.mode == PM_FOOT) hero.yaw = y;
}

vec3 Missions::headOf(int who, vec3 *f) const {
  if (who != C_DEX)
    for (auto &a : act)
      if (a.on && a.who == who) {
        if (f) *f = yawDir(a.yaw);
        return a.p + vec3{0, 1.58f * a.look.scale, 0};
      }
  if (f) *f = yawDir(hero.yaw);
  return game_head();
}

vec3 Missions::game_head() {
  return hero.riding() && hero.mode == PM_CAR ? cars.v[hero.veh].at(cars.v[hero.veh].s().seat + vec3{0, .72f, 0})
         : hero.mode == PM_BOARD              ? sk8.sk.j[J_HEAD]
                                              : player.sk.j[J_HEAD];
}

// Last word on the camera: talking scenes, the jump camera and the dip to black.
void Missions::film(View &v) const {
  if (!scene.empty() && beat > 0) {
    int who = scene[beat - 1].who;
    vec3 S_ = headOf(who), O = headOf(who == C_DEX ? act[with].who : C_DEX);
    vec3 d = flat(O - S_);
    float D = len(d);
    d = D > .3f ? d / D : yawDir(act[with].yaw);
    vec3 sd{-d.z, 0, d.x};
    int k = (int)beat;
    const Vehicle *in = hero.mode == PM_CAR && hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
    bool wide = k == 1, over = !wide && !in && k % 3 == 0 && D > 1 && D < 5;
    float push = beatT * .05f;
    vec3 mid = (S_ + O) * .5f, eye, at;
    float fov, best = -1;
    for (float q : {1.f, -1.f}) {
      if (q < 0 && best > .93f) break;
      vec3 e, a;
      float f;
      if (wide) {
        a = mid - vec3{0, .35f, 0};
        e = mid + sd * (q * (3.4f + D * .5f)) + d * .8f + vec3{0, .5f, 0};
        f = .75f;
      } else if (in && who == C_DEX) {
        a = S_;
        e = in->at({in->s().half.x + 1.1f - push, in->s().seat.y + .95f, in->s().seat.z + q * .7f});
        f = .42f;
      } else if (over) {
        a = S_ + sd * (q * -.12f);
        e = O + d * .75f + sd * (q * .55f) + vec3{0, .12f, 0};
        f = .62f;
      } else {
        a = S_ + vec3{0, -.07f, 0} + sd * (q * .13f);
        e = S_ + (d * .86f + sd * (q * .5f)) * (1.55f - push) + vec3{0, .02f, 0};
        f = .60f;
      }
      vec3 w = e - a;
      float L = len(w), T = W.ray(a, w / L, L + .2f, true) / (L + .2f);
      if (T > best) {
        best = T;
        eye = a + w * std::min(1.f, std::max(.3f, T - .03f));
        at = a;
        fov = f;
      }
    }
    float g = W.ground(eye.x, eye.z, eye.y + .5f).y;
    eye.y = std::max(eye.y, g + .3f);
    v = View();
    v.eye = eye;
    v.at = at;
    v.fov = fov;
    v.dof = wide ? 0 : .5f;
    v.focus = len(S_ - eye);
    v.fade *= 1 - places.dark();
    return;
  }
  places.film(v);
}

void Missions::draw(MB &b, const Snap &s, const View &v) {
  const std::string *w = gDash.line.empty() ? nullptr : &gDash.line.front().who;
  auto cast = [&](const CastMember &a) {
    if (a.on || replay.on) a.draw(b, s, v, w && *w == CAST_NAME[a.who]);
  };
  for (auto &a : act) cast(a);
  for (auto &a : host) cast(a);
  places.draw(b, s, v);
}
