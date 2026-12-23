// GRIDLOCK '02 - cab fares, police work, races, laps, tricks, the export list
#include "night/clinics.h"
#include "night/depots.h"
#include "night/night.h"
#include "missions/side_jobs.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/view.h"
#include "map/layout.h"
#include "map/jersey.h"
#include "map/blocks.h"
#include "map/roads.h"
#include "world/solids.h"
#include "world/world.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "ui/dash.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "physics/debris.h"
#include "traffic/traffic.h"
#include "police/police.h"
#include "skate/skater.h"
#include "skate/skater_step.h"
#include "player/player.h"
#include "player/player_step.h"
#include "player/mode_cam.h"
#include "places/beacons.h"
#include "places/where.h"
#include "places/places.h"
#include "missions/cast.h"
#include "missions/missions.h"

// ---- work for anybody, any time: cab fares, police work, races, laps, tricks and the export list ----
static const vec3 LAP_AT{-1771, 27, 694};

// A free place to stand on a pavement between r0 and r1 metres away.
vec3 Missions::kerb(vec3 c, float r0, float r1) {
  static std::vector<int> ln;
  gMap.around(c, r1, ln);
  for (int tr = 0; tr < 60 && !ln.empty(); tr++) {
    const Lane &l = gMap.lane[ln[r.i((int)ln.size())]];
    if (l.link || l.len < 40) continue;
    vec3 d, p = gMap.at((int)(&l - &gMap.lane[0]), r.r(14, l.len - 14), &d);
    float D = len(flat(p - c));
    if (D < r0 || D > r1 || p.y > c.y + 25 || !Driver::loaded(p)) continue;
    vec3 sd{-d.z, 0, d.x};
    for (float o = 1.5f; o < 10; o += .5f) {
      vec3 q = p + sd * o;
      float g = W.ground(q.x, q.z, p.y + .5f).y;
      if (g > p.y + .08f && g < p.y + .4f) {
        q += sd * .7f;
        q.y = g;
        if (Player::roomAt(q)) return q;
        break;
      }
    }
  }
  return {0, -1e6f, 0};
}

void Missions::sideBegin(int kind, int n) {
  clean();
  cur = kind;
  story = false;
  st = 0;
  t = total = 0;
  enter = true;
  cnt = n;
  shift = 0;
  streak = 0;
  for (auto &q : num) q = 0;
  for (auto &a : act) a.on = false;
  race = Race();
  for (auto &d : drv) d = Driver();
}

void Missions::taxi(float dt) {
  static const char *chat[] = {"Take the scenic route. No, the OTHER scenic route.",
                               "Is it always this fast, or am I having a stroke?",
                               "I'm late for my own surprise party.",
                               "You're not Murray. Murray sings.",
                               "My ex lives there. Wait in front. Honk a lot.",
                               "I once met a man who found a parking space on 43rd. He was radiant.",
                               "Do you take buttons?",
                               "Don't talk to me. OK, talk to me.",
                               "I have a parrot in this bag. Don't brake.",
                               "If you hit the pothole on Sixth, I can see my old apartment.",
                               "Follow that... never mind. It turned.",
                               "I'm a critic. Of taxis."};
  Vehicle *c = mine();
  if (!c || c->kind != VK_CAB || c->wrecked) {
    if ((num[7] += dt) > 6) {
      quit("END OF SHIFT");
      return;
    }
    noGoal("Get back in a cab, or the shift is over");
    return;
  }
  num[7] = 0;
  nurse(.6f);
  if (gKeys.act && t > .5f) {
    gKeys.act = false;
    quit("END OF SHIFT");
    return;
  }
  gDash.countName = "FARES";
  gDash.count = streak;
  gDash.countMax = 0;
  CastMember &a = act[0];
  c->lights = st == 0 ? c->lights | VL_TAXI : c->lights & ~VL_TAXI;
  if (st == 0) {  // of eight people at the kerb the one he gets to with the shortest drive: streets are one way
    if (total < dt * 1.5f) gDash.say("ON DUTY", "Nobody in this town ever tickets a cab", 0xffc020, 3);
    if (fresh || (!a.on && fmodf(t, 1) < dt)) {
      vec3 p{0, -1e6f, 0};
      float way = 1e9f;
      for (int k = 0; k < 8; k++) {
        const vec3 q = kerb(hero.p, 45, 125);
        if (q.y < -1e5f) continue;
        float l = 0;
        const auto w = gMap.route(hero.p, q, c->fwd());
        for (size_t i = 1; i < w.size(); i++) l += len(w[i] - w[i - 1]);
        if (l < way) {
          way = l;
          p = q;
        }
      }
      if (p.y > -1e5f) {
        a.put(C_FARE, p, 0, r.next());
        a.face = atan2f(hero.p.z - p.z, hero.p.x - p.x);
      }
    }
    if (!a.on) {
      noGoal("Looking for a fare... keep driving");
      return;
    }
    float d = len(flat(a.p - hero.p));
    if (d > 260) {
      a.on = false;
      return;
    }
    goal(a.home, "Pick up the fare. E: end the shift", 2);
    if (d < 9 && len(hero.v) < 1.2f) {
      a.walk(c->at({-.4f, 0, c->local(a.p).z > 0 ? 1.5f : -1.5f}), 2.4f);
      if (d < 2.6f) {
        a.on = false;
        snd.play(SX_DOOR);
        next();
      }
    }
  } else {
    if (fresh) {
      const Lane *l = nullptr;
      for (int k = 0; k < 200; k++) {
        const Lane &q = gMap.lane[r.i((int)gMap.lane.size())];
        vec3 p = q.p[q.p.size() / 2];
        float d = len(flat(p - hero.p));
        bool nj = p.x < -900, here = hero.p.x < -900;
        if (q.link || q.len < 40 || d < 260 || d > 800 || nj != here || (p.x > -900 && p.x < -450)) continue;
        l = &q;
        mark[0] = p;
        break;
      }
      if (!l) mark[0] = gMap.node[r.i((int)gMap.node.size())].p;
      mark[0].y += .5f;
      where = std::string(gMap.nameAt(mark[0])) + ", " + DS_NAME[districtAt(mark[0])];
      const float d = len(flat(mark[0] - hero.p));
      float way = 0;
      const auto w = gMap.route(hero.p, mark[0], c->fwd());
      for (size_t i = 1; i < w.size(); i++) way += len(w[i] - w[i - 1]);
      num[0] = std::max(d * 1.25f, way) / 7 + 40;
      num[1] = 8 + d * .045f;
      num[2] = c->health;
      gDash.talk("FARE", where + ". " + chat[r.i(12)]);
    }
    num[0] -= dt;
    gDash.timer = std::max(0.f, num[0]);
    goal(mark[0], "Drive to " + where, 3);
    if (num[2] - c->health > .06f) {
      num[2] = c->health;
      num[1] *= .85f;
      static const char *ow[] = {"HEY! My spine!", "That was a mailbox! With MAIL in it!", "I'm deducting that!"};
      gDash.talk("FARE", ow[r.i(3)]);
    }
    if (num[0] <= 0) {
      gDash.talk("FARE", "I could have WALKED. I'm getting out. Here's nothing.");
      a.put(C_FARE, hero.p + c->right() * 2 + vec3{0, .4f, 0}, c->yaw(), 1);
      a.walk(a.p + c->right() * 14, 1.6f, true);
      streak = 0;
      next(2);
      return;
    }
    if (st == 1 && at(mark[0], 7) && len(hero.v) < 1.2f) {
      streak++;
      long d = (long)(num[1] * (1 + .15f * std::min(streak, 10)) + num[0] * .6f);
      shift += d;
      places.pay(d, streak > 1 ? fmt("%d fares in a row", streak).c_str() : "Keep the change");
      a.put(C_FARE, hero.p + c->right() * 2.1f + vec3{0, .4f, 0}, c->yaw(), r.next());
      a.walk(a.p + c->right() * 16, 1.6f, true);
      snd.play(SX_DOOR);
      next(2);
    }
    if (st == 2 && t > 3) {
      a.on = false;
      next(0);
    }
  }
}

void Missions::vigil(float dt) {
  static const char *who[] = {"A man who microwaves fish at the office",
                              "The guy who sold the bridge. Twice",
                              "A dentist in Rotterdam's worst enemy",
                              "A pickpocket with very cold hands",
                              "Somebody who talks during movies",
                              "A squeegee man who used soup",
                              "An usher gone bad",
                              "The Upper East Side Umbrella Thief"};
  Vehicle *c = mine();
  if (!c || c->kind != VK_POLICE || c->wrecked) {
    if ((num[7] += dt) > 12) {
      quit("BADGE RETURNED");
      return;
    }
    noGoal("Get back in a police car, or hand in the badge");
    return;
  }
  num[7] = 0;
  if (gKeys.act && t > .5f) {
    gKeys.act = false;
    quit("BADGE RETURNED");
    return;
  }
  if (st == 0) {
    if (fresh) {
      car[0] = Slot();
      level++;
    }
    if (fmodf(t, .5f) < dt) {
      static std::vector<int> ln;
      gMap.around(hero.p, 170, ln);
      for (int k = 0; k < 30 && !ln.empty(); k++) {
        int l = ln[r.i((int)ln.size())];
        if (gMap.lane[l].link || gMap.lane[l].len < 30) continue;
        vec3 d, p = gMap.at(l, gMap.lane[l].len * .5f, &d);
        float D = len(p - hero.p);
        if (D < 60 || D > 135 || cars.nearest(p, 6) >= 0) continue;
        static const int kd[] = {VK_SEDAN, VK_COMPACT, VK_MUSCLE, VK_VAN, VK_SUV, VK_SPORT};
        if (Vehicle *q = need(0, kd[r.i(6)], p + vec3{0, .5f, 0}, atan2f(d.z, d.x))) {
          q->driver = DR_GANG;
          q->mode = VM_SIM;
          q->engine = true;
          num[0] = 100;
          drv[0] = Driver();
          gDash.talk("DISPATCH", std::string(who[r.i(8)]) + ", " + gMap.nameAt(p) + ". Stop the car.");
          next();
          break;
        }
      }
    }
    noGoal("Dispatch is typing with two fingers...");
  } else if (st == 1) {
    Vehicle *q = veh(0);
    num[0] -= dt;
    gDash.timer = std::max(0.f, num[0]);
    gDash.countName = "ARRESTS";
    gDash.count = streak;
    gDash.countMax = 0;
    if (!q) {
      next(0);
      return;
    }
    nurse(.5f);
    if (float m = rammed(0)) q->health = std::max(.05f, q->health - m * .025f);
    if (len(q->p - c->p) < q->s().half.x + c->s().half.x + 1.2f) q->health = std::max(.05f, q->health - (len(q->v) < 3 ? .12f : .05f) * dt);
    if (q->wrecked || q->health < .5f) {
      streak++;
      long d = 150L * std::min(level, 12) + 100;
      shift += d;
      places.pay(d, fmt("Suspect %d stopped", streak).c_str());
      q->in = VehCtl();
      q->in.brk = 1;
      q->driver = DR_NONE;
      q->mission = false;
      hero.heat = 0;
      next(2);
      return;
    }
    vec3 fw = flat(q->p - hero.p);
    if (fmodf(t, 5) < dt || near2(mark[0], q->p, 30)) {
      float bs = -1e9f;
      for (auto &n : gMap.node) {
        float D = len(n.p - q->p);
        if (D < 90 || D > 420) continue;
        float s = dot(norm(flat(n.p - q->p)), norm(fw)) * 200 - D * .2f + r.r(0, 80);
        if (s > bs) {
          bs = s;
          mark[0] = n.p;
        }
      }
    }
    drv[0].drive(*q, mark[0], {0, 0, 0}, (14.f + std::min(level, 8) * .8f) * (len(fw) > 110 ? .55f : 1.f), true, dt);
    goal(q->p, "Ram the suspect's car, or box it in. E: hand in the badge", 1.5f);
    gDash.meter = sat((q->health - .5f) * 2);
    gDash.meterName = "SUSPECT";
    if (num[0] <= 0) {
      gDash.talk("DISPATCH", "Lost him. He just called in to say thanks.");
      streak = 0;
      level = 0;
      q->mission = false;
      next(2);
    }
  } else if (t > 3)
    next(0);
}

// In the dark while the grid lines up the traffic is laid out anew (last), as thin as a race wants it.
void Missions::street(float dt) {
  const RaceDef &d = RACES[cnt];
  vec3 f = yawDir(d.yaw), s{-f.z, 0, f.x};
  if (st == 0) {
    if (num[1] > 0 || places.busy()) return;
    num[1] = 1;
    places.dip([this, &d, f, s] {
      if (cur != STREET) return;
      for (int i = 1; i < 4; i++) {
        static const unsigned c[] = {0xf5c518, 0x1a9a4a, 0xd8201a};
        vec3 p = d.gate[0] + s * ((i & 1) ? 3.f : 0.f) - f * (VEH[d.kind].half.x * 2 + 1.2f) * (float)(i / 2);
        need(i, d.kind, p, d.yaw, rgb(c[i - 1]));
      }
      if (Vehicle *c = mine()) {
        vec3 p = onLand(d.gate[0]);
        c->p = p;
        c->q = qaxis({0, 1, 0}, -d.yaw);
        c->v = c->w = {0, 0, 0};
        mcam.yaw = d.yaw;
      }
      traffic.last.x += 1e6f;
      raceStart(d.gate, d.laps, 12);
      for (int i = 1; i < 4; i++) raceFoe(i, d.top + i * .5f);
      next();
    });
    return;
  }
  if (!mine() && race.count <= 0) {
    if ((num[0] += dt) > 25) {
      fail("You need something to drive to win a race. It's in the rules.");
      return;
    }
    noGoal("Get back in the race!");
    return;
  }
  num[0] = 0;
  nurse(.4f);
  if (raceStep(dt, d.name)) {
    bool first = !(raced >> cnt & 1);
    if (race.place == 1) {
      raced |= 1u << cnt;
      long p = first ? d.purse : d.purse / 3;
      places.pay(p);
      gDash.say("FIRST PLACE", std::string(d.name) + "  $" + commas(p) + fmt("  in %d:%02d", (int)race.t / 60, (int)race.t % 60), 0xffc020, 4);
      snd.play(SX_CHEER, .8f);
      quit("");
    } else
      fail(race.place == 2 ? "Number 2. Second place is just the first loser with nicer hair."
                           : fmt("Number %d. They gave your trophy to a traffic cone.", race.place));
  }
}

void Missions::cross(float dt) {
  if (fresh) {
    raceStart(NJ_TRACK, 1, 11, false);
    race.gate.push_back(NJ_TRACK[0]);
    race.count = 0;
  }
  Vehicle *c = mine();
  if (!c || c->s().cls == VC_CAR) {
    if ((num[0] += dt) > 12) {
      fail("The track is for things with two wheels.");
      return;
    }
    noGoal("Back on the bike!");
    race.t += dt;
    return;
  }
  num[0] = 0;
  int e = raceStep(dt, "One lap of the pit. Follow the gates");
  gDash.timer = race.t;
  gDash.countName = "GATE";
  gDash.count = race.at - 1;
  gDash.countMax = race.last();
  if (e) {
    bool rec = best == 0 || race.t < best;
    const char *m = race.t < 62 ? "GOLD" : race.t < 75 ? "SILVER" : race.t < 95 ? "BRONZE" : "FINISHED";
    long p = race.t < 62 ? 1200 : race.t < 75 ? 600 : race.t < 95 ? 300 : 50;
    if (!rec) p /= 4;
    if (rec) best = race.t;
    places.pay(p);
    gDash.say(fmt("%s  %.2f", m, race.t), rec ? "Best lap so far. $" + commas(p) : fmt("Your best is %.2f", best), 0xffc020, 4.5f);
    snd.play(SX_CHEER, .7f);
    quit("");
  }
}

void Missions::tricks(float dt) {
  const TrickDef &d = SPOTS[cnt];
  if (fresh) {
    num[0] = d.time;
    num[1] = (float)sk8.score;
    gDash.say(d.name, fmt("%s points in %.0f seconds", commas(d.score).c_str(), d.time), 0xff8ad0, 2.5f);
    sk8.recent.clear();
  }
  num[0] -= dt;
  long got = sk8.score - (long)num[1];
  bool open_ = sk8.cb.on;
  gDash.timer = std::max(0.f, num[0]);
  gDash.countName = "POINTS";
  gDash.count = (int)got;
  gDash.countMax = (int)d.score;
  noGoal("Skate or ride: bank the points before the time is up");
  beacons.add(onLand(d.p), .6f, 0xff8ad0, false);
  if (got >= d.score) {
    bool first = !(beaten >> cnt & 1);
    beaten |= 1u << cnt;
    long p = first ? d.pay : d.pay / 4;
    places.pay(p);
    gDash.say("SPOT CLEARED", fmt("%s  %d/%d  $%s", d.name, bitCount(beaten), SPOT_N, commas(p).c_str()), 0xff8ad0, 4);
    if (first && bitCount(beaten) == SPOT_N) places.pay(5000, "Every spot in two states");
    snd.play(SX_CHEER, .8f);
    quit("");
  } else if (len(flat(hero.p - d.p)) > d.r)
    fail("You rolled off the spot.");
  else if (num[0] <= 0 && !open_)
    fail(fmt("%s points short. The pigeons gave you a four.", commas(d.score - got).c_str()));
  else if (num[0] <= -12)
    fail("Time!");
}

// Lorraine takes any car that is on her list, whenever it rolls into the yellow bay.
void Missions::yard() {
  if (len2(flat(hero.p - NJ_YARD)) > 100 * 100) return;
  if (!(done >> 2 & 1)) return;
  if (wanted.empty())
    for (int i = 0; i < LIST_N; i++) wanted.push_back(LIST[i].kind);
  std::string l;
  for (auto &q : LIST)
    if (std::find(wanted.begin(), wanted.end(), q.kind) != wanted.end()) l += (l.empty() ? "" : ", ") + std::string(q.what);
  if (hero.veh < 0 && near2(onLand(WANTED.p), hero.p, 3)) gDash.hint("Still wanted: " + l, .3f);
  Vehicle *c = mine();
  if (!c) return;
  auto it = std::find(wanted.begin(), wanted.end(), c->kind);
  if (it == wanted.end()) return;
  beacons.add(onLand(NJ_YARD), 3, 0x4aa8ff);
  gDash.hint("Lorraine wants this one. Park it in the yellow bay", .3f);
  if (!at(NJ_YARD, 4.5f) || len(c->v) > 1) return;
  if (hero.heat > 0) {
    gDash.hint("\"Not with THEM behind you, hon!\"", .3f);
    return;
  }
  long p = (long)(c->s().value * .045f * (.4f + .6f * c->health));
  int left = (int)wanted.size() - 1;
  wanted.erase(it);
  int i = c->id;
  player.exit();
  places.dip([i] {
    if (hero.veh != i) cars.remove(i);
  });
  places.pay(p);
  gDash.say("ADOPTED", fmt("$%s. %d left on the list", commas(p).c_str(), left), 0x4aa8ff, 4);
  static const char *w[] = {"He'll go to a good home, hon. A dentist.", "Look at those headlights. Like a puppy.",
                            "Did it cry when you started it? They do that.", "I'll tell it you said goodbye."};
  say(C_LORRAINE, w[r.i(4)]);
  if (left == 0) {
    places.pay(12000, "The whole list. Lorraine is crying on a forklift");
    wanted.clear();
  }
}

void Missions::side(float dt) {
  switch (cur) {
    case TAXI:
      taxi(dt);
      break;
    case VIGIL:
      vigil(dt);
      break;
    case STREET:
      street(dt);
      break;
    case CROSS:
      cross(dt);
      break;
    case TRICKS:
      tricks(dt);
      break;
    default:
      break;
  }
}

// Nothing is running: people who have work stand about, phones ring, and whatever he sits in may be worth a living.
void Missions::offers(float dt) {
  for (int m = 0; m < DEF_N; m++) {
    if (!open(m) || (done >> m & 1)) {
      if (host[m].on && !(cur == m)) host[m].on = false;
      continue;
    }
    const Def &d = DEF[m];
    if (m && !(told >> m & 1)) {
      if (callT <= 0 && restT <= 0 && gDash.line.empty()) {
        told |= 1u << m;
        phone(m == 1 ? C_MINA : d.who, d.call);
        callT = 14;
      }
      continue;
    }
    gDash.blip(d.at, 0xffd040, BI_MISSION, true, d.name);
    float D = len(flat(d.at - hero.p));
    if (D > 150) {
      host[m].on = false;
      continue;
    }
    if (!Driver::loaded(d.at)) continue;
    vec3 p = onLand(d.at);
    if (d.phone) {
      beacons.add(p, .9f, 0xffc030);
      if (m && D < 60 && (bell += dt) > 3.2f) {
        bell = 0;
        noiseAt(SX_PHONE, p + vec3{0, 1.4f, 0}, .7f);
      }
    } else {
      if (!host[m].on) host[m].put(d.who, d.at, d.yaw);
      host[m].step(dt);
      vec3 w = hero.p - host[m].p;
      if (D < 9) host[m].face = atan2f(w.z, w.x);
      beacons.add(host[m].p + yawDir(d.yaw) * 1.5f, .9f, 0xffc030);
    }
    bool free_ = hero.mode == PM_FOOT || (hero.mode == PM_BOARD && sk8.st == SK_GROUND) || hero.riding();
    vec3 spot = d.phone ? p : p + yawDir(d.yaw) * 1.5f;
    if (!free_ || restT > 0) continue;
    if (near2(spot, hero.p, hero.riding() ? 5.f : 1.7f) && len(hero.v) < (hero.riding() ? 1.5f : 6.f)) {
      if (d.phone && m) {
        gDash.hint("E: answer the phone", .2f);
        if (!gKeys.act || hero.veh >= 0) continue;
        gKeys.act = false;
      }
      if (hero.heat > 1) {
        gDash.hint("\"Lose the police first. I'm a respectable criminal.\"", .3f);
        continue;
      }
      begin(m, false);
      return;
    }
  }
}

void Missions::idle(float dt) {
  offers(dt);
  if (cur >= 0) return;
  if (gStory && awake > 2.2f && !(done & 1) && !(told & 1)) {
    told |= 1;
    begin(0, false);
    return;
  }
  yard();
  auto spot = [&](vec3 p, unsigned col, int icon, const char *name, const std::string &what, bool ok, const char *need_, float R = 3.2f) {
    gDash.blip(p, col, icon, false, name);
    if (len2(flat(p - hero.p)) > 110 * 110) return false;
    vec3 q = onLand(p);
    beacons.add(q, 1, col, false);
    if (!near2(q, hero.p, R, 3) || restT > 0) return false;
    if (!ok) {
      gDash.hint(std::string(name) + ": " + need_, .2f);
      return false;
    }
    gDash.hint("E: " + what, .2f);
    if (!gKeys.act) return false;
    gKeys.act = false;
    return true;
  };
  Vehicle *c = mine();
  if (done & 2)
    for (int i = 0; i < RACE_N; i++) {
      const RaceDef &d = RACES[i];
      bool ok = c && (c->kind == d.kind || (d.kind == VK_SPORT && c->kind == VK_MUSCLE) || (d.kind == VK_MUSCLE && c->kind == VK_SPORT) ||
                      (d.kind == VK_SPORTBIKE && c->kind == VK_CHOPPER));
      if (spot(d.gate[0], 0xff6a3a, BI_JOB, d.name, std::string(d.name) + ", purse $" + commas(d.purse), ok,
               (std::string("bring a ") + VEH[d.kind].name).c_str(), 6)) {
        sideBegin(STREET, i);
        return;
      }
    }
  if ((done & 2) && bought < STOCK_N) {
    const auto &q = STOCK[bought];
    if (!pitched && !bought && hero.cash >= q.price && callT <= 0 && restT <= 0 && gDash.line.empty()) {
      pitched = true;
      callT = 14;
      phone(C_MURRAY, "Kid! You have money! I can hear it! I sell cars now, one at a time. Tenth and 47th, look for the yellow sign.");
    }
    if (spot(MOTORS.p, 0xf5c22a, BI_CAR, MOTORS.name, fmt("buy the %s, $%s", VEH[q.kind].name, commas(q.price).c_str()), hero.veh < 0,
             "leave that outside. It lowers the tone", 1.6f) &&
        places.spend(q.price)) {
      park(q.kind, q.col);
      bought++;
      gDash.say("SOLD", fmt("One %s. No refunds", VEH[q.kind].name), 0xf5c22a, 3);
      say(C_MURRAY, q.line);
      return;
    }
  }
  if (spot(LAP_AT, 0xff8a4a, BI_JOB, "THE PIT", best > 0 ? fmt("one lap (best %.2f)", best) : "one lap against the clock", c && c->s().cls != VC_CAR,
           "bring anything with two wheels", 5)) {
    sideBegin(CROSS);
    return;
  }
  for (int i = 0; i < SPOT_N; i++)
    if (spot(SPOTS[i].p, 0xff8ad0, BI_SKATE, SPOTS[i].name, fmt("%s, %s points", SPOTS[i].name, commas(SPOTS[i].score).c_str()),
             hero.mode == PM_BOARD || (c && c->kind == VK_BMX), "bring the board (G) or a BMX", 2.2f)) {
      sideBegin(TRICKS, i);
      return;
    }
  if (c && (c->kind == VK_CAB || c->kind == VK_POLICE) && !c->wrecked && restT <= 0) {
    giftT = giftT < 0 ? 0 : giftT + dt;
    if (giftT < 7) gDash.hint(c->kind == VK_CAB ? "E: start a taxi shift" : "E: answer police calls", .2f);
    if (gKeys.act) {
      gKeys.act = false;
      sideBegin(c->kind == VK_CAB ? TAXI : VIGIL);
      if (cur == VIGIL) level = 0;
      return;
    }
  } else
    giftT = -1;
}

void Missions::step(float dt) {
  beacons.list.clear();
  if (awake >= 0) awake += dt;
  restT = std::max(0.f, restT - dt);
  callT = std::max(0.f, callT - dt);
  places.step(dt);
  clinics.step(dt);
  depots.step(dt);
  sceneStep(dt);
  if (!call.empty() && night.phase == NP_DAY) {
    call.front().t -= dt;
    if (call.front().t <= 0 && gDash.line.size() < 3) {
      if (fabsf(gTime - rangT) > 5) snd.play(SX_PAGER, .5f);
      rangT = gTime;
      gDash.talk(CAST_NAME[call.front().who], call.front().text);
      call.erase(call.begin());
    }
  }
  // something fast at the barricade, with the keys in it: somebody's at first, later whatever he owns
  if (!giftGone) {
    static const vec3 at_{74.5f, 1, -3.4f};
    const float D = len(flat(at_ - hero.p));
    Vehicle *g = gift.i >= 0 && cars.v[gift.i].on && cars.v[gift.i].gen == gift.gen ? &cars.v[gift.i] : nullptr;
    if (gift.i >= 0 && (!g || g->driver >= 0 || len(g->p - at_) > 6)) {
      if (g) g->mission = false;
      giftGone = owns.empty();
      if (!owns.empty() && D > 130 && (!mine() || mine()->kind != garage)) gift = Slot();
      g = nullptr;
    } else if (gift.i < 0 && D < 130 && Driver::loaded(at_)) {
      const bool big = garage == VK_BUS || garage == VK_LIMO;
      for (auto &c : cars.v)
        if (c.on && c.driver < 0 && c.id != hero.veh && !c.mission && len(c.p - at_) < VEH[garage].half.x + 2.5f) cars.remove(c.id);
      int i = cars.spawn(garage, onLand(at_), big ? PI / 2 : -.35f, VM_PARKED, rgb(garageCol));
      if (i >= 0) {
        cars.v[i].mission = true;
        gift = {i, cars.v[i].gen};
      }
    }
    if (owns.size() > 1 && cur < 0 && hero.mode == PM_FOOT && D < 7 && gift.i >= 0) {
      const size_t next = (pick + 1) % owns.size();
      gDash.hint(fmt("E: swap it for your %s", VEH[owns[next].first].name), .2f);
      if (gKeys.act) {
        gKeys.act = false;
        snd.play(SX_DOOR);
        fetch(next);
        g = nullptr;
      }
    }
    if (g && (!owns.empty() || !(done & 2)))
      gDash.blip(g->p, garageCol == 0x0c0d10 || garageCol == 0x17181c ? 0xc8ccd4 : garageCol, BI_CAR, false,
                 !owns.empty() ? "Your ride" : "Somebody's Vesper GT");
  }
  if (roll >= 0 && (roll += dt) > 90) roll = -1;
  if (cur < 0 && (done >> 11 & 1)) {
    const int h = (int)gEnv.hour;
    if (h >= 8 && dawn < 8) places.pay(500, "Rent. Four parking spaces, honest work");
    dawn = h;
  }
  if (cur >= 0 && (hero.dead || hero.busted)) {
    fail(hero.dead ? "You got flattened. Clean the sidewalk later." : "You got arrested. The trial took four minutes.");
  }
  if (failT > 0 && cur < 0 && !hero.dead && !hero.busted) {
    failT -= dt;
    gDash.hint(save.m == failed ? "T: try again from the last stop" : "T: try again", .2f);
    if (gKeys.retry) {
      failT = 0;
      begin(failed, true, true);
    }
  }
  police.cap = cur < 0 ? 5.f : 0.f;
  police.grip = 1;
  traffic.ease = cur == STREET ? .2f : cur == TAXI || cur == VIGIL ? .45f : 1.f;
  fresh = enter;
  enter = false;
  pull = -1;
  if (cur >= 0) gDash.clearJob();
  if (cur >= 0 && cur < DEF_N)
    script(dt);
  else if (cur >= TAXI)
    side(dt);
  else if (night.phase == NP_DAY)
    idle(dt);
  else  // nobody has work for him in zombie time
    for (auto &h : host) h.on = false;
  if (police.cap <= 0 && hero.heat > 0) police.clear();
  if (face && gDash.goalOn && !talking()) {
    face = false;
    look(gDash.goal);
  }
  if (!enter) t += dt;
  total += dt;
  for (auto &a : act) a.step(dt);
  gKeys = Keys();
}
