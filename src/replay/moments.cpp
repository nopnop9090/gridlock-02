// GRIDLOCK '02 - moments worth a replay
#include "replay/moments.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>

#include "core/math.h"
#include "core/random.h"
#include "world/solids.h"
#include "world/world.h"
#include "world/events.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "ui/dash.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "skate/skater.h"
#include "skate/skater_step.h"
#include "replay/recorder.h"
#include "replay/replay.h"
#include "player/stunts.h"

std::string Moments::a_(int kind) {
  static const char *n[VK_N] = {"A CAB", "A SEDAN", "A COMPACT", "A SPORTS CAR", "A MUSCLE CAR", "AN SUV",    "A LIMO",   "A POLICE CAR",
                                "A VAN", "A TRUCK", "A BUS",     "A MOTORCYCLE", "A CHOPPER",    "A SCOOTER", "A BICYCLE"};
  return n[kind];
}

void Moments::close() {
  if (!open) return;
  open = false;
  kept.push_back(now);
  if (kept.size() > 10) kept.pop_front();
}

// Adds one beat, to the moment going on or to a new one.
void Moments::beat(const Beat &q, float worth, const std::string &title, const std::string &tag, bool bad) {
  const long t = recd.count - 1;
  if (open && t - last > 200) close();
  if (!open) {
    now = Moment();
    now.id = ++ids;
    open = true;
  }
  last = std::max(last, t);
  if (!now.beat.empty() && now.worth > worth + .35f && now.beat.size() > 2) return;
  now.beat.push_back(q);
  std::stable_sort(now.beat.begin(), now.beat.end(), [](const Beat &a, const Beat &b) { return a.t < b.t; });
  while (now.beat.size() > 4) {
    size_t k = 0;
    for (size_t i = 1; i < now.beat.size(); i++)
      if (now.beat[i].kind == BT_MISS || now.beat[i].mag < now.beat[k].mag) k = i;
    now.beat.erase(now.beat.begin() + k);
  }
  if (!title.empty() && now.title.find(title) == std::string::npos) {
    std::string &n = now.title;
    for (const char *dull : {"HARD STOP", "SIDE ON", "BACKED INTO IT", "THROWN OFF"})
      if (size_t k = n.find(dull); k != std::string::npos && title != "ROLLOVER")
        n.erase(k ? k - 3 : 0, strlen(dull) + (k ? 3 : n.size() > strlen(dull) ? 3 : 0));
    bool jump = n.find("JUMP") != std::string::npos || n.find("ROLL") != std::string::npos;
    if (n.empty() || (worth > now.worth + .3f && !jump))
      n = title;
    else if (n.size() + title.size() < 46) {
      if (q.kind == BT_LEAP)
        n = title + " + " + n;
      else
        n += " + " + title;
    }
  }
  now.worth = std::max(now.worth, worth) + (now.worth > 0 ? .08f : 0);
  if (!tag.empty()) now.tag = tag;
  now.bad |= bad;
  now.t1 = q.b;
}

Beat *Moments::lastOf(int kind, long since) {
  if (open)
    for (size_t i = now.beat.size(); i-- > 0;)
      if (now.beat[i].kind == kind && now.beat[i].t >= since) return &now.beat[i];
  return nullptr;
}

void Moments::pay(long cash, const std::string &a, const std::string &b, unsigned col) {
  hero.cash += cash;
  gDash.say(a, b + (cash ? "  +" + money(cash) : ""), col, 3.2f);
  if (cash) snd.play(SX_CASH, .6f);
}

void Moments::style(const std::string &name, float pts) {
  stuntTick();
  sk8.trick(name, pts);
  sk8.cb.timer = 3.2f;
}

// How far apart two vehicles stand on the road, by their boxes; negative when they overlap.
float Moments::gapOf(const Vehicle &a, const Vehicle &b) {
  vec3 d = flat(b.p - a.p);
  float g = -1e9f;
  const Vehicle *q[2] = {&a, &b};
  for (int i = 0; i < 2; i++)
    for (int k = 0; k < 2; k++) {
      vec3 n = norm(flat(k ? q[i]->right() : q[i]->fwd()));
      auto ext = [&](const Vehicle &c) { return fabsf(dot(n, c.fwd())) * c.s().half.x + fabsf(dot(n, c.right())) * c.s().half.z; };
      g = std::max(g, fabsf(dot(d, n)) - ext(a) - ext(b));
    }
  return g;
}

void Moments::news(float dt) {
  const long t = recd.count - 1;
  hitT += dt;
  const int me = hero.riding() ? hero.veh : -1;
  for (auto &e : gEvents.last) {
    if (e.type == EV_CRASH && e.who >= 0 && e.mag > 7) {
      Vehicle &c = cars.v[e.who];
      bool mine = e.who == me, cop = !mine && c.kind == VK_POLICE && c.driver == DR_COP && (e.by == DR_PLAYER || c.blame == DR_PLAYER);
      if (!mine && !cop) continue;
      if (mine && hitT > 1.2f) nhit = 0, roll = 0;
      int with = -1;
      float bd = 3.2f;
      for (auto &o : cars.v)
        if (o.on && o.id != e.who) {
          vec3 l = o.local(e.p), h = o.s().half;
          float d = len(vec3{std::max(0.f, fabsf(l.x) - h.x), std::max(0.f, fabsf(l.y - o.s().cy) - h.y), std::max(0.f, fabsf(l.z) - h.z)});
          if (d < bd) {
            bd = d;
            with = o.id;
          }
        }
      if (mine) {
        hitT = 0;
        air.hurt = true;
        if (e.mag > 9 && sk8.cb.on && hero.mode == PM_CAR) {
          if (sk8.cb.base >= 100) sk8.popup("COMBO LOST", {1, .35f, .25f, 1}, 24);
          sk8.cb = Combo();
          sk8.rec.valid = false;
        }
      }
      if (with >= 0) {
        bool old = false;
        for (int i = 0; i < nhit; i++) old |= hits[i] == cars.v[with].gen;
        if (!old && nhit < 8) hits[nhit++] = cars.v[with].gen;
      }
      std::string n;
      vec3 l = c.local(e.p);
      bool nose = l.x > c.s().half.x * .55f, tail = l.x < -c.s().half.x * .6f;
      if (cop && !mine)
        n = "TAKEDOWN";
      else if (with >= 0) {
        const Vehicle &o = cars.v[with];
        float hd = dot(c.fwd(), o.fwd());
        vec3 m = o.local(e.p);
        bool side = fabsf(m.x) < o.s().half.x * .45f;
        n = nhit > 2                            ? fmt("PILE-UP x%d", nhit + 1)
            : nose && hd < -.6f && !side        ? "HEAD-ON"
            : nose && (side || fabsf(hd) < .6f) ? "T-BONED " + a_(o.kind)
            : nose                              ? "REAR-ENDED " + a_(o.kind)
            : tail                              ? "REAR-ENDED"
                                                : "HIT BY " + a_(o.kind);
      } else
        n = nose ? "HARD STOP" : tail ? "BACKED INTO IT" : "SIDE ON";
      float w = .30f + .62f * sat((e.mag - 7) / 20) + (cop ? .2f : 0) + (nhit > 2 ? .1f : 0);
      if (Beat *q = lastOf(BT_HIT, t - 90)) {
        if (e.mag > q->mag * 1.25f) {
          q->t = q->a = t;
          q->mag = e.mag;
          q->p = e.p;
          q->with = with;
          q->b = t + 150;
          now.title = n;
        }
        last = t;
        now.worth = std::max(now.worth, w);
        if (nhit > 2) now.title = n;
        continue;
      }
      if (e.mag < 9) continue;
      beat({BT_HIT, t, t, t + 150, e.mag, e.p, mine ? -1 : e.who, with}, w, n, "", mine);
    } else if (e.type == EV_EXPLODE && (e.by == DR_PLAYER || len(e.p - hero.p) < 45))
      beat({BT_BOOM, t, t, t + 170, 30, e.p, e.who, -1}, .85f + (e.by == DR_PLAYER ? .15f : 0),
           e.who == me                                     ? "BLOWN UP"
           : e.who >= 0 && cars.v[e.who].kind == VK_POLICE ? "TAKEDOWN"
                                                           : "KABOOM");
    else if (e.type == EV_WRECKED && e.who >= 0 && e.by == DR_PLAYER && cars.v[e.who].kind == VK_POLICE && !lastOf(BT_BOOM, t - 5))
      beat({BT_HIT, t, t, t + 150, 20, e.p, e.who, -1}, .8f, "TAKEDOWN");
    else if (e.type == EV_BAIL && e.by == DR_PLAYER)
      beat({BT_THROWN, t, t, t + 200, 12 + e.mag, e.p, -1, e.who}, .62f + .3f * sat(e.mag / 22), "THROWN OFF", "SLAM", true);
    else if (e.type == EV_SPLASH && e.who >= 0 && (e.who == me || (hitT < 4 && e.by == DR_PLAYER)) && e.mag > 4 && !lastOf(BT_SPLASH, t - 240)) {
      if (air.on && air.land < 0 && air.veh == e.who && t - air.t0 > 80)
        beat({BT_LEAP, air.t0, std::max(air.t0 + 36, std::min(air.topT, t - 40)), t, 18, air.p0, -1, -1}, .6f,
             fmt("%.0f m JUMP", len(flat(e.p - air.p0))));  // off a pier: the flight belongs to it
      beat({BT_SPLASH, t, t, t + 200, 10 + e.mag, e.p, len(e.p - hero.p) < 7 ? -1 : e.who, -1}, .7f, "INTO THE WATER", "", true);
    } else if (e.type == EV_PED_HIT && (e.who == PED_HERO || e.who == -2) && e.mag > 4 && !lastOf(BT_THROWN, t - 120)) {
      int w = cars.nearest(e.p, 3);
      beat({BT_THROWN, t, t, t + 200, 10 + e.mag, e.p, -1, w}, .6f + .3f * sat(e.mag / 20), w >= 0 ? "HIT BY " + a_(cars.v[w].kind) : "RUN OVER", "SLAM",
           true);
    }
  }
  if (mode == PM_CAR && hero.mode == PM_RAGDOLL && !lastOf(BT_BOOM, t - 5)) {
    const char *n = "THROUGH THE WINDSHIELD";
    for (auto *l : {&gEvents.last, &gEvents.now})
      for (auto &e : *l)
        if (e.type == EV_EXIT && e.by == DR_PLAYER)
          n = "JUMPED OUT";
        else if (e.type == EV_JACK && e.by > 0)
          n = "DRAGGED OUT";
    beat({BT_THROWN, t, t, t + 200, 28, hero.p, -1, -1}, n[0] == 'T' ? .95f : .7f, n, "SLAM", true);
  }
}

// Jumps, spins and rolls of a car, and long flights on a motorcycle. A car that lies on its roof or side has landed too.
void Moments::flight(float dt) {
  const long t = recd.count - 1;
  const int id = hero.riding() ? hero.veh : -1;
  if (id < 0 || cars.v[id].s().cls == VC_BICYCLE) {
    air = Air();
    return;
  }
  if (air.veh >= 0 && air.veh != id) air = Air();
  const Vehicle &c = cars.v[id];
  int wheels = 0;
  for (bool w : c.contact) wheels += w;
  const bool car = c.s().cls == VC_CAR;
  bool down = false;
  if (car && !wheels && c.up().y < .35f) {
    vec3 g = c.cg(), h = c.s().half;
    down = g.y - W.ground(g.x, g.z, g.y).y < fabsf(c.up().y) * h.y + fabsf(c.right().y) * h.z + fabsf(c.fwd().y) * h.x + .15f;
  }
  const bool off = car ? wheels == 0 && !down : !(recd.now.flags & SNF_GROUND) && c.contact[0] + c.contact[2] == 0;
  if (!air.on) {
    if (off) {
      if (air.off == 0) {
        air.t0 = t;
        air.p0 = c.p;
        air.top = c.p.y;
        air.y0 = W.ground(c.p.x, c.p.z, c.p.y + .3f).y;
        air.roll = air.flip = air.turn = 0;
        air.topT = t;
        air.veh = id;
      }
      air.off += dt;
    } else
      air.off = 0;
    if (air.off > .14f && len(c.v) > 5) {
      air.on = true;
      air.land = -1;
      air.down = 0;
      air.hurt = hitT < .3f;
    } else if (!off)
      return;
  }
  if (air.land < 0) {
    air.roll += dot(c.w, c.fwd()) * dt;
    air.flip += dot(c.w, c.right()) * dt;
    air.turn += dot(c.w, c.up()) * dt;
    if (c.p.y > air.top) {
      air.top = c.p.y;
      air.topT = t;
    }
    if (off) {
      air.down = 0;
      return;
    }
    air.down += dt;
    if (air.down < .05f) return;
    air.land = t;
    air.down = 0;
    air.hurt = hitT < .1f;
    return;
  }
  air.down += dt;
  if (air.down < .7f && off && air.down > .1f) {
    air.land = -1;
    air.down = 0;
    return;
  }
  if (air.down < .7f) return;
  const float T = (air.land - air.t0) / 120.f, dist = len(flat(recd.head(air.land).pos - air.p0)), high = air.top - air.p0.y,
              drop = air.p0.y - recd.head(air.land).pos.y;
  const int rolls = (int)((fabsf(air.roll) + 1.2f) / TAU), flips = (int)((fabsf(air.flip) + 1.2f) / TAU), turns = (int)(fabsf(air.turn) / PI + .15f);
  const bool good = c.up().y > .6f && !air.hurt && hitT > .5f && !c.wrecked && !hero.dead;
  const float up = c.up().y;
  const long t0 = air.t0, topT = air.topT, land = air.land;
  const vec3 p0 = air.p0;
  air = Air();
  if (T < .55f || dist < 7) return;
  float S = dist * 2 + std::max(high, drop * .5f) * 12 + rolls * 160 + flips * 220 + turns * 60 + T * 35 - 60;
  if (T < .75f && dist < 15 && !rolls && !flips) return;
  std::string d = fmt("%.0f ft", dist * 3.28f);
  if (high > 1.5f)
    d += fmt(", %.0f ft up", high * 3.28f);
  else if (drop > 3)
    d += fmt(", %.0f ft down", drop * 3.28f);
  if (rolls) d += rolls > 1 ? fmt(", %d rolls", rolls) : ", barrel roll";
  if (flips) d += flips > 1 ? fmt(", %d flips", flips) : ", flip";
  if (turns) d += fmt(", %d turn", turns * 180);
  const char *n = S > 620 ? "LEGENDARY STUNT" : S > 330 ? "INSANE STUNT" : S > 170 ? "HUGE AIR" : "BIG AIR";
  std::string name = rolls ? "BARREL ROLL" : flips ? "CAR FLIP" : fmt("%.0f FT JUMP", dist * 3.28f);
  if (!good) name = !rolls && !flips && up < 0 ? "LANDED ON THE ROOF" : name + " GONE WRONG";
  long cash = good && car ? (long)(S / 2) * 5 : 0;
  if (S > 60) {
    if (good && car) {
      pay(cash, n, d);
      style(name, S * 5);
      gEvents.push(EV_AIR, c.p, T, id, 0);
    }
    beat({BT_LEAP, t0,
          (T > .5f ? clampf((float)topT, t0 + T * 30, t0 + T * 84) : (t0 + land) / 2) > 0 ? (long)clampf((float)topT, t0 + T * 30, t0 + T * 84) : t0, land,
          14 + S / 30, p0, -1, -1},
         .34f + .55f * sat(S / 420), name, cash ? "+" + money(cash) : "", !good);
  }
}

void Moments::drift(float dt) {
  const long t = recd.count - 1;
  bool on = false;
  float ang = 0, sp = 0;
  if (hero.mode == PM_CAR) {
    const Vehicle &c = cars.v[hero.veh];
    vec3 v = flat(c.v);
    sp = len(v);
    ang = sp > 7 ? fabsf(wrapPi(atan2f(v.z, v.x) - c.yaw())) : 0;
    on = ang > .30f && sp > 7.5f && c.up().y > .8f && c.contact[2] + c.contact[3] + c.contact[0] + c.contact[1] >= 2;
    if (slide.on) slide.turn += dot(c.w, c.up()) * dt;
  } else
    slide.on = false;
  if (on) {
    if (!slide.on) slide = Slide(), slide.on = true, slide.t0 = t;
    slide.rest = 0;
    slide.dist += sp * dt;
    if (ang > slide.ang && ang < 1.9f) slide.ang = ang, slide.best = t;
    return;
  }
  if (!slide.on || (slide.rest += dt) < .40f) return;
  Slide q = slide;
  slide = Slide();
  if (q.dist < 20 || hitT < 1) return;
  int spins = (int)(fabsf(q.turn) / TAU + .2f);
  std::string n = spins ? fmt("%d SPIN", spins * 360) : fmt("%.0f FT DRIFT", q.dist * 3.28f);
  style(n, q.dist * 5 * (.7f + q.ang) + spins * 250);
  long b = t - 48, mid = std::max(q.t0 + 30, std::min(q.best, b - 30)), a = std::max(q.t0, mid - 190);
  beat({BT_SLIDE, a, mid, std::min(b, mid + 190), 6 + q.dist * .1f, hero.p, -1, -1}, .30f + .35f * sat(q.dist / 90) + .15f * spins, n);
}

void Moments::near(float dt) {
  const long t = recd.count - 1;
  missT += dt;
  if (missT > 4) misses = 0;
  if (!hero.riding()) return;
  const Vehicle &c = cars.v[hero.veh];
  const float sp = len(c.v);
  for (Vehicle &o : cars.v) {
    Pass &q = pass[o.id];
    if (!o.on || o.id == c.id || o.gen != q.gen) {
      q = Pass();
      q.gen = o.gen;
      if (!o.on || o.id == c.id) continue;
    }
    vec3 d = o.p - c.p;
    float R = c.s().half.x + o.s().half.x + 2;
    if (dot(d, d) > R * R || fabsf(d.y) > 2) {
      q.on = false;
      q.gap = 9;
      continue;
    }
    float g = gapOf(c, o), rel = len(c.v - o.v);
    if (g < .75f && sp > 13 && rel > 11 && len(o.v) > 2) {
      if (!q.on) q.on = true, q.gap = 9;
      if (g < q.gap) q.gap = g, q.t = t, q.rel = rel, q.face = dot(c.v, o.v) < -30;
    }
    if (!q.on || (g < q.gap + .35f && g < 1)) continue;
    q.on = false;
    if (q.gap < .03f || hitT < .8f || o.hitT < .8f) continue;
    misses++;
    missT = 0;
    const char *n = q.face ? "HEAD-ON MISS" : q.gap < .3f ? "PAINT SCRAPER" : "NEAR MISS";
    style(n, (q.gap < .3f ? 120.f : 70.f) * (q.face ? 2 : 1));
    gEvents.push(EV_NEARMISS, hero.p, q.gap, o.id, 0);
    float w = .22f + .10f * std::min(4, misses) + (q.face ? .16f : 0) + (q.gap < .3f ? .06f : 0);
    beat({BT_MISS, q.t, q.t, q.t + 60, 5 + q.rel * .2f, o.p, -1, o.id}, w, misses > 2 ? fmt("%d NEAR MISSES", misses) : n);
  }
}

// Falls on his own two feet, or without them.
void Moments::drop() {
  const long t = recd.count - 1;
  if (hero.mode != PM_FOOT && hero.mode != PM_RAGDOLL && hero.mode != PM_SWIM) {
    fall.on = false;
    return;
  }
  const float y = hero.p.y, vy = (y - fall.y) * 120;
  fall.y = y;
  if (fabsf(vy) > 90 && !(fall.on && vy > 0)) {
    fall.on = false;
    return;
  }
  if (!fall.on) {
    if (vy < -2.5f) fall.on = true, fall.t0 = t - 26, fall.top = y;
    return;
  }
  if (vy < -2.5f && hero.mode != PM_SWIM) return;
  fall.on = false;
  float h = fall.top - y;
  if (h < 4.5f || t - fall.t0 < 50) return;
  bool wet = hero.mode == PM_SWIM;
  std::string n = wet ? fmt("%.0f FT HIGH DIVE", h * 3.28f) : fmt("%.0f FT FALL", h * 3.28f);
  long cash = wet && h > 6 ? (long)h * 5 : 0;
  if (cash) pay(cash, "HIGH DIVE", fmt("%.0f ft", h * 3.28f));
  if (wet || !lastOf(BT_THROWN, t - 40))
    beat({BT_FALL, fall.t0, t - 1, t, 8 + h, hero.p, -1, -1}, .45f + .4f * sat(h / 25), n, cash ? "+" + money(cash) : "", !wet && hero.mode == PM_RAGDOLL);
}

void Moments::tricks() {  // lines on the board and on bikes are scored elsewhere
  const TrickRec &r = sk8.last;
  if (!r.valid || (r.t1 == seenRec.t1 && r.t0 == seenRec.t0 && r.pts == seenRec.pts)) return;
  bool same = r.t0 == seenRec.t0 && !kept.empty() && kept.back().trick;
  seenRec = r;
  if (r.bail && hero.mode != PM_BOARD) return;
  Moment m;
  m.trick = true;
  m.rec = r;
  m.title = r.title;
  m.bad = r.bail;
  m.t1 = r.t1;
  m.worth = r.bail ? .55f : clampf(.30f + r.pts / 4000.f, .30f, 1);
  m.id = same ? kept.back().id : ++ids;
  if (same)
    kept.back() = m;
  else {
    close();
    kept.push_back(m);
    if (kept.size() > 10) kept.pop_front();
  }
}

void Moments::step(float dt) {
  if (!recd.count) return;
  news(dt);
  flight(dt);
  drift(dt);
  near(dt);
  drop();
  tricks();
  mode = hero.mode;
  const long t = recd.count - 1;
  if (!open)
    for (int i = 0; i < VEH_MAX; i++) health[i] = cars.v[i].on ? cars.v[i].health : 0;
  if (open && now.beat.size()) {
    Beat &q = now.beat.back();
    int id = q.veh >= 0 ? q.veh : hero.riding() ? hero.veh : -1;
    if (q.kind == BT_HIT && id >= 0 && cars.v[id].on) {
      const Vehicle &c = cars.v[id];
      if ((c.up().y < .5f || len(c.w) > 2.2f) && len(c.v) > 1 && t - q.t < 380) {
        q.b = std::max(q.b, t + 60);
        last = t;
        roll += dot(c.w, c.fwd()) * dt;
      }
      int n = (int)((fabsf(roll) + 1) / TAU);
      if (n && now.title.find("ROLL") == std::string::npos) now.title += n > 1 ? fmt(" + ROLLED x%d", n) : " + ROLLOVER", now.worth += .15f;
    }
    if (t - last > 200) close();
  }
  if (open && lastOf(BT_HIT, 0) && (now.tag.empty() || now.tag[0] == '$')) {
    float cost = 0;
    for (auto &c : cars.v)
      if (c.on && health[c.id] > c.health && (c.id == hero.veh || c.driver == DR_PLAYER || c.blame == DR_PLAYER || c.hitT < 6))
        cost += c.s().value * (health[c.id] - c.health) * .8f;
    if (cost > 100) now.tag = money((long)(cost / 50) * 50) + " DAMAGE";
  }
  const Moment *m = best();
  cueT += dt;
  if (m && !m->trick && m->id != seen && m->worth > .42f && t - m->t1 > -60 && t - m->t1 < 400) {
    if (gDash.tipT <= 0 || gDash.tip.empty()) gDash.hint("Z: Replay: " + m->title, 4);
    seen = m->id;
    cueT = 0;
  }
}

// The one Z should show: recent and worth it. None when nothing that is still on tape was.
const Moment *Moments::best() const {
  const Moment *b = nullptr;
  float top = 0;
  auto look = [&](const Moment &m) {
    long a = m.trick ? m.rec.t0 : m.beat.empty() ? -1 : m.beat[0].a;
    if (a < recd.oldest() + 40) return;
    float q = m.worth - .045f * (recd.count - m.t1) / 120.f + 1;
    if (q > top) top = q, b = &m;
  };
  for (auto &m : kept) look(m);
  if (open) look(now);
  return b;
}

// With nothing special on tape, the last few seconds will do, if he went anywhere.
Moment Moments::ride() {
  Moment m;
  const long b = recd.count - 2, a = std::max(recd.oldest() + 40, b - 780);
  if (b - a < 200 || len(recd.head(b).pos - recd.head(a).pos) < 9) return m;
  m.id = -(int)(b / 240) - 2;
  m.title = hero.riding() ? VEH[cars.v[hero.veh].kind].name : hero.mode == PM_BOARD ? "ROLLING" : "ON FOOT";
  m.tag = "LAST 6 SECONDS";
  m.t1 = b;
  m.beat.push_back({BT_RIDE, a, (a + b) / 2, b, 0, hero.p, -1, -1});
  return m;
}
