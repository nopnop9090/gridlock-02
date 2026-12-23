// GRIDLOCK '02 - what flies, burns, sticks and crackles
#include "weapons/projectiles.h"

#include <algorithm>
#include <cmath>

#include "audio/audio.h"
#include "audio/synth.h"
#include "core/keys.h"
#include "destruction/destruction.h"
#include "game/snapshot.h"
#include "map/jersey.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "people/skinning.h"
#include "physics/debris.h"
#include "player/player.h"
#include "player/player_step.h"
#include "police/police.h"
#include "render/fx.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "render/view.h"
#include "skate/skater.h"
#include "vehicles/car_solid.h"
#include "vehicles/garage.h"
#include "weapons/blast.h"
#include "weapons/models.h"
#include "world/events.h"
#include "world/world.h"

static const float G_ = 9.8f, BODY = .55f;  // BODY: how much a throw slows down when it meets somebody

// ---- what a shot finds ----------------------------------------------------------
Struck strike(vec3 o, vec3 d, float range, int by, int self, const int *pass, int passed) {
  Struck h;
  int sol = -1, c = -1;
  float t = W.sight(o, d, range, true);
  const float land = t;
  t = std::min(t, W.ray(o, d, std::min(range, t + .02f), true, &sol));  // a little further, or it would not meet again what sight() has met
  h.land = land < range - .02f || sol >= 0;
  h.sol = sol;
  auto gone = [&](int who) {
    for (int i = 0; i < passed; i++)
      if (pass[i] == who) return true;
    return false;
  };
  if (const float u = carsRay(o, d, t, &c); c >= 0) {
    t = u;
    h.car = c;
    h.sol = -1;
    h.land = false;
  }
  const float a = d.x * d.x + d.z * d.z;
  auto person = [&](vec3 p, float tall) {
    const float x = o.x - p.x, z = o.z - p.z, b = x * d.x + z * d.z, k = x * x + z * z - .27f * .27f;
    if (a < 1e-6f) return k < 0 && d.y < 0 && o.y > p.y ? std::max(.01f, o.y - p.y - tall) : 1e9f;  // straight down
    const float q = b * b - a * k;
    if (q < 0) return 1e9f;
    const float s = (-b - sqrtf(q)) / a, y = o.y + d.y * s;
    if (s > 0 && y > p.y && y < p.y + tall) return s;
    if (d.y < -.2f && y >= p.y + tall) {  // from above, on the head
      const float u = (p.y + tall - o.y) / d.y, X = x + d.x * u, Z = z + d.z * u;
      if (u > 0 && X * X + Z * Z < .27f * .27f) return u;
    }
    return 1e9f;
  };
  for (int i = 0; i < NPC_ALL; i++) {
    const auto &n = life.npc[i];
    if (!n.on || i == self || gone(i)) continue;
    if (i >= NPC_N && (by == DR_COP || by == DR_GANG) && (police.a[i - NPC_N].role == AR_THUG) == (by == DR_GANG)) continue;
    const float s = person(n.p, n.rag >= 0 ? .45f : 1.8f);
    if (s < t) {
      t = s;
      h.npc = i;
      h.car = h.sol = -1;
      h.land = false;
      h.head = n.rag < 0 && o.y + d.y * s > n.p.y + 1.5f;
    }
  }
  if (const ZomHit z = zombies.ray(o, d, t); z.i >= 0 && z.t < t && !gone(1000 + z.i)) {
    t = z.t;
    h.zom = z.i;
    h.part = z.part;
    h.head = z.part == ZP_HEAD;
    h.npc = h.car = h.sol = -1;
    h.land = false;
  }
  if (by != 0 && hero.mode != PM_CAR) {
    const float s = person(hero.p, hero.mode == PM_RAGDOLL ? .5f : 1.8f);
    if (s < t) {
      t = s;
      h.hero = true;
      h.npc = h.car = h.sol = h.zom = -1;
      h.land = h.head = false;
    }
  }
  h.t = t;
  h.p = o + d * t;
  return h;
}

int deadNear(vec3 o, vec3 f, float reach, float arc, int *out_, int most) {
  int n = 0;
  float dist[32];
  most = std::min(most, 32);
  const int steps = std::max(1, (int)ceilf(arc / .22f));
  for (int k = -steps; k <= steps && n < most; k++) {  // the horde only knows its nearest in a direction, so it is asked fan-wise
    const vec3 d = qrot(qaxis({0, 1, 0}, arc * k / steps), f);
    const int i = zombies.nearest(o, reach, d, cosf(std::min(1.5f, arc / steps + .12f)));
    if (i < 0 || std::find(out_, out_ + n, i) != out_ + n) continue;
    const float l = len(zombies.at(i) - o);
    int j = n++;
    for (; j > 0 && dist[j - 1] > l; j--) {
      dist[j] = dist[j - 1];
      out_[j] = out_[j - 1];
    }
    dist[j] = l;
    out_[j] = i;
  }
  return n;
}

// ---- setting them going -----------------------------------------------------------
void Shots::launch(ShotKind k, vec3 p, vec3 v, float fuse, int by, float dmg) {
  Shot *q = &s[0];
  for (auto &o : s) {
    if (o.kind < 0) {
      q = &o;
      break;
    }
    if (o.t > q->t) q = &o;
  }
  *q = Shot();
  q->kind = k;
  q->id = ++ids & 0x7fff;
  q->p = p;
  q->v = v;
  q->fuse = fuse;
  q->by = by;
  q->dmg = dmg;
  q->ax = k == PJ_ROCKET || k == PJ_NAIL || k == PJ_SHELL ? norm(v) : norm(cross(v, vec3{0, 1, 0}) + r.dir() * .3f);
  q->w = k == PJ_GRENADE ? r.r(8, 14) : k == PJ_MOLOTOV ? r.r(9, 13) : k == PJ_ROCKET ? 14 : 20;
}

void Shots::ignite(vec3 p, float rad, float secs, int by, bool splash) {
  auto one = [&](vec3 q, float R_, float S_) {
    const Ground g = W.ground(q.x, q.z, q.y + .8f);
    if (g.y < q.y - 6 || waterY(q.x, q.z) > g.y + .05f) return;  // over the edge, or into the river
    q.y = g.y;
    S_ *= 1 - .45f * sat(gEnv.rain);
    for (auto &f : fire)
      if (f.t1 > gTime && len(f.p - q) < std::max(.5f, (f.r + R_) * .42f)) {  // it burns here already: longer now, and a little wider
        f.t1 = std::max(f.t1, gTime + S_);
        f.r = std::min(2.6f, std::max(f.r, R_));
        return;
      }
    fire[fires++ % FIRES] = {q, R_, gTime, gTime + S_, 0, by};
    fx.mark(q, {0, 0, 0}, 0, .55f, SF_ASPHALT, R_ * .9f);
  };
  one(p, rad, secs);
  if (!splash) return;
  for (int i = 0; i < 6; i++) {
    const float a = TAU * (i + r.r(-.3f, .3f)) / 6, d = rad * r.r(.9f, 1.7f);
    const vec3 q = p + vec3{cosf(a) * d, .2f, sinf(a) * d};
    if (W.clear(p + vec3{0, .5f, 0}, q + vec3{0, .4f, 0})) one(q, rad * r.r(.35f, .6f), secs * r.r(.5f, .95f));
  }
}

void Shots::spray(vec3 p, vec3 v, float dps, int by) {
  Gob &g = gob[gobs++ % GOBS];
  g.p = p;
  g.v = v;
  g.t = 0;
  g.by = by;
  g.dps = dps;
  g.lit = false;
}

void Shots::zap(vec3 a, vec3 b, float w) { bolt[bolts++ % BOLTS] = {a, b, gTime, w, r.next()}; }
void Shots::wave(vec3 p, float power) { wav[waves++ % WAVES] = {p, gTime, power, W.ground(p.x, p.z, p.y + .5f).y}; }

void Shots::burning(int npc, int by, float secs) {
  if (npc < 0 || npc >= NPC_ALL || !life.npc[npc].on) return;
  Hot *h = nullptr;
  for (auto &q : hot) {
    if (q.npc == npc && q.id == life.npc[npc].id) {
      q.t = std::max(q.t, secs);
      return;
    }
    if (q.npc < 0 && !h) h = &q;
  }
  if (h) *h = {npc, life.npc[npc].id, by, secs, 0};
}

// Stolen from the power company: from the fork to whoever is nearest, and on from one to the next.
void Shots::arc(vec3 m, vec3 dir, float range, float dmg, int hops, int by) {
  int had[24], n = 0;
  auto seen = [&](int who) { return std::find(had, had + n, who) != had + n; };
  auto shock = [&](vec3 from, int who, float k) {
    const vec3 at = who >= 2000 ? cars.v[who - 2000].at({0, cars.v[who - 2000].s().cy, 0}) : who >= 1000 ? zombies.at(who - 1000) : player.chestOf(who);
    zap(from, at, k);
    fx.sparks(at, r.dir() * 2.f, 4);
    if (n < 24) had[n++] = who;
    const vec3 dv = norm(at - from) * .7f + vec3{0, .3f, 0};
    if (who >= 2000) {
      cars.hurt(who - 2000, at, norm(at - from), .012f * k, by);
      cars.v[who - 2000].lights |= VL_HORN;
    } else if (who >= 1000) {
      zombies.shock(who - 1000, .35f);
      if (zombies.hit(who - 1000, ZP_CHEST, at, dv, dmg * k, WP_ARC, by) && by == 0) player.marked(false, true);
      else if (by == 0) player.marked(false, false);
    } else {
      life.hit(who, at, dv * (r.chance(.25f) ? 4.f : 1.f), dmg * k * .5f);
      if (by == 0) player.marked(false, false);
    }
    return at;
  };
  // the first of them
  int first = zombies.nearest(m, range, dir, .86f);
  if (first >= 0 && W.clear(m, zombies.at(first)))
    first += 1000;
  else {
    first = -1;
    int npc, car, zom;
    if (player.pick(m, dir, range, .9f, npc, car, zom)) first = npc >= 0 ? npc : car >= 0 ? 2000 + car : -1;
  }
  if (first < 0) {
    const Struck h = strike(m, norm(dir + r.dir() * .12f), range * .75f, by, -1);
    zap(m, h.p, .8f);
    if (h.any()) {
      fx.sparks(h.p, dir * -2.f, 8);
      if (h.land) wreckage.hit(h.p, dir, .5f, h.sol, by);
    }
    return;
  }
  vec3 at = shock(m, first, 1);
  float k = 1;
  for (int i = 0; i < hops; i++) {
    k *= .82f;
    int to = -1;
    float best = 7;
    for (int j = 0; j < 10; j++) {
      const float a = TAU * j / 10;
      const int z = zombies.nearest(at, 7, {cosf(a), 0, sinf(a)}, .78f);
      if (z < 0 || seen(1000 + z)) continue;
      const float l = len(zombies.at(z) - at);
      if (l < best && l > .05f && W.clear(at, zombies.at(z))) best = l, to = 1000 + z;
    }
    if (to < 0)
      for (int j = 0; j < NPC_ALL; j++)
        if (life.npc[j].on && !seen(j)) {
          const float l = len(player.chestOf(j) - at);
          if (l < std::min(best, 4.5f) && W.clear(at, player.chestOf(j))) best = l, to = j;
        }
    if (to < 0)
      for (auto &c : cars.v)
        if (c.on && c.id != hero.veh && !seen(2000 + c.id)) {
          const float l = len(c.at({0, c.s().cy, 0}) - at);
          if (l < std::min(best, 5.f)) best = l, to = 2000 + c.id;
        }
    if (to < 0) {  // nobody left: into the nearest lamp post, if there is one
      W.near(at.x, at.z, 6, [&](int, const Solid &q) {
        if (q.prop < 0 || W.props[q.prop].broken || (W.props[q.prop].kind != PR_LAMP && W.props[q.prop].kind != PR_SIGNAL)) return false;
        const vec3 p = W.props[q.prop].p + vec3{0, r.r(1.5f, 3.5f), 0};
        zap(at, p, k);
        fx.sparks(p, r.dir() * 2.f, 6);
        return true;
      });
      break;
    }
    at = shock(at, to, k);
  }
}

// ---- in flight ------------------------------------------------------------------
vec3 Shots::path(ShotKind k, vec3 p, vec3 v, float t) const {
  (void)k;
  return p + v * t - vec3{0, .5f * G_ * t * t, 0};
}

// Moves a thrown thing and lets it knock against ground, walls, cars and people. True when it touched something; n: from where.
bool Shots::bounce(Shot &q, float dt, float rad, vec3 &n) {
  q.v.y -= G_ * dt;
  const float sp = len(q.v), L = sp * dt;
  if (L < 1e-5f) return false;
  const vec3 d = q.v / sp;
  const Struck h = strike(q.p, d, L + rad, q.by, -1);
  if (h.any()) {
    q.p = q.p + d * std::max(0.f, h.t - rad);
    if (h.npc >= 0 || h.zom >= 0 || h.hero) {
      n = norm(d * -1.f + vec3{0, .4f, 0});
      return true;
    }
    if (h.car >= 0) {
      if (carBall(cars.v[h.car], h.p, rad + .06f, n) > 0) return true;
      n = d * -1.f;
      return true;
    }
    const Ground g = W.ground(h.p.x, h.p.z, h.p.y + .12f);
    if (fabsf(g.y - h.p.y) < .09f) {
      n = g.n;
      q.p.y = std::max(q.p.y, g.y + rad);
      return true;
    }
    vec3 at = h.p - vec3{0, .05f, 0}, o;
    if (W.collide(at, .10f, 0, .1f, o) && len(flat(o)) > .1f)
      n = norm(flat(o));
    else
      n = d.y > .5f ? vec3{0, -1, 0} : norm(flat(d) * -1.f);
    return true;
  }
  q.p += q.v * dt;
  const Ground g = W.ground(q.p.x, q.p.z, q.p.y + .5f);
  if (q.p.y < g.y + rad) {
    q.p.y = g.y + rad;
    n = g.n;
    return true;
  }
  return false;
}

void Shots::end(Shot &q, vec3 n) {
  const int k = q.kind;
  q.kind = -1;
  if (k == PJ_MOLOTOV) {
    fx.shards(q.p, n * 2.f + vec3{0, 1, 0}, 16);
    noiseAt(SX_GLASS, q.p, .7f, 1.3f);
    noiseAt(SX_FWOOM, q.p, 1, r.r(.94f, 1.06f));
    for (int i = 0; i < 26; i++) fx.fire(q.p + r.dir() * .3f, r.dir() * r.r(1, 4.5f) + n * 1.5f + vec3{0, 1.5f, 0}, r.r(.5f, 1.1f), r.r(.35f, .8f));
    for (int i = 0; i < NPC_ALL; i++)
      if (life.npc[i].on && len(player.chestOf(i) - q.p) < 2.4f) burning(i, q.by, 4);
    if (fabsf(n.y) < .5f) ignite(q.p + n * .5f, 1.1f, 7, q.by);  // against a wall: some runs down, the rest splashes back
    ignite(q.p + flat(n) * .6f, 1.9f, 9.5f * (.8f + .2f * q.dmg), q.by, true);
    zombies.noise(q.p, 25);
    gEvents.push(EV_SHOT, q.p, 1, -1, q.by);
  } else if (k == PJ_GRENADE)
    blast(q.p, 7.5f, .85f * q.dmg, q.by);
  else if (k == PJ_SHELL)
    blast(q.p, 6.2f, .74f * q.dmg, q.by);
  else if (k == PJ_ROCKET)
    blast(q.p - q.ax * .3f, 9, 1.55f * q.dmg, q.by, 5);
}

// A nail holds what it hits to whatever is right behind it.
void Shots::nailed(Shot &q, const Struck &h, vec3 d) {
  auto stick = [&](vec3 p, float secs) {
    nail[nails++ % NAILS] = {p, d, gTime, gTime + secs};
  };
  q.kind = -1;
  if (h.zom >= 0 || h.npc >= 0) {
    const Struck w = strike(h.p + d * .3f, d, 2.4f, 0, h.npc, nullptr, 0);
    const bool wall = w.land && w.sol >= 0 && fabsf(d.y) < .8f;
    noiseAt(SX_CHOP, h.p, .5f, 1.5f);
    if (h.zom >= 0) {
      const bool dead = zombies.hit(h.zom, h.part, h.p, d * (wall ? 3.5f : 1.2f), q.dmg, WP_NAILGUN, q.by);
      if (q.by == 0) player.marked(h.head, dead);
      zombies.shock(h.zom, wall ? 2.6f : h.part >= ZP_LEG_L ? 1.4f : .15f);
      if (wall) stick(w.p, 40);
      return;
    }
    life.hit(h.npc, h.p, d * (2.5f + q.dmg * 4), q.dmg * (h.head ? 2 : 1));
    gEvents.push(EV_PED_HIT, h.p, 6, h.npc, q.by);
    if (q.by == 0) player.marked(h.head, false);
    if (wall) {
      pin[pins++ % PINS] = {h.npc, life.npc[h.npc].id, h.p.y > life.npc[h.npc].p.y + 1.2f ? J_CHEST : J_PELVIS, w.p - d * .12f, 7};
      stick(w.p, 40);
    }
    return;
  }
  if (h.car >= 0) {
    cars.hurt(h.car, h.p, d, q.dmg * .05f, q.by);
    if (q.by == 0) player.softSpot(h.car, h.p, d);
    noiseAt(SX_RICO, h.p, .3f, 1.3f);
    return;
  }
  noiseAt(SX_RICO, h.p, .22f, 1.4f);
  wreckage.hit(h.p, d, .8f, h.sol, q.by);
  stick(h.p, 40);
}

void Shots::clear() {
  for (auto &q : s) q.kind = -1;
  for (auto &q : fire) q.t0 = q.t1 = -1e9f;
  for (auto &q : gob) q.t = -1;
  for (auto &q : hot) q.npc = -1;
  for (auto &q : pin) q.npc = -1;
}

float Shots::burningAt(vec3 p) const {
  float k = 0;
  for (const Fire &f : fire)
    if (f.t1 > gTime && fabsf(p.y - f.p.y) < 1.6f) k = std::max(k, sat((f.r + .5f - len(flat(p - f.p))) * 2));
  return k;
}

void Shots::step(float dt) {
  tick++;
  for (Shot &q : s) {
    if (q.kind < 0) continue;
    q.t += dt;
    q.a += q.w * dt;
    vec3 n{0, 1, 0};
    switch (q.kind) {
      case PJ_GRENADE:
      case PJ_SHELL: {
        const bool shell = q.kind == PJ_SHELL;
        if (shell && !q.calm) q.ax = norm(q.v);
        if (!q.calm && bounce(q, dt, .05f, n)) {
          if (shell && q.t > .06f) {
            end(q, n);
            break;
          }
          const float vn = dot(q.v, n);
          if (vn < 0) {
            if (vn < -1.2f) noiseAt(SX_BOUNCE, q.p, sat(-vn * .09f), r.r(.9f, 1.2f));
            q.v = (q.v - n * vn) * (fabsf(n.y) > .6f ? .72f : .8f) - n * (vn * .36f);
            q.w *= .7f;
          }
          if (len(q.v) < .5f && n.y > .7f) q.calm = true, q.w = 0;
        }
        if (q.calm && (tick & 15) == 0) {  // what it lay on may have driven off
          const Ground g = W.ground(q.p.x, q.p.z, q.p.y + .1f);
          if (g.y < q.p.y - .15f) q.calm = false;
        }
        if ((q.fuse -= dt) <= 0) end(q, {0, 1, 0});
        break;
      }
      case PJ_MOLOTOV:
        if ((q.tail -= dt) < 0) {
          q.tail = .022f;
          fx.fire(q.p + vec3{0, .12f, 0}, q.v * .25f, .22f, .28f);
        }
        if (bounce(q, dt, .05f, n) || q.t > 8) end(q, n);
        break;
      case PJ_ROCKET: {
        const float sp = std::min(78.f, len(q.v) + 85 * dt);
        q.ax = norm(q.ax + (r.dir() * .12f + vec3{0, -.03f, 0}) * dt);  // not quite straight
        q.v = q.ax * sp;
        const Struck h = strike(q.p, q.ax, sp * dt + .1f, q.by, -1);
        if ((q.tail -= dt) < 0) {
          q.tail = .010f;
          fx.fire(q.p - q.ax * .45f, q.ax * -5.f, .34f, .12f);
          fx.smoke(q.p - q.ax * .7f, q.ax * -1.5f + r.dir() * .35f, r.r(.7f, 1.2f), .22f, r.r(1.4f, 2.6f));
        }
        if (h.any()) {
          q.p = h.p;
          end(q, q.ax * -1.f);
        } else {
          q.p += q.v * dt;
          if ((q.fuse -= dt) <= 0) end(q, {0, 1, 0});
        }
        break;
      }
      case PJ_NAIL: {
        q.v.y -= G_ * .5f * dt;
        const float sp = len(q.v);
        const vec3 d = q.v / sp;
        q.ax = d;
        const Struck h = strike(q.p, d, sp * dt, q.by, -1);
        if (h.any()) {
          q.p = h.p;
          nailed(q, h, d);
        } else {
          q.p += q.v * dt;
          if ((q.fuse -= dt) <= 0) q.kind = -1;
        }
        break;
      }
      default:
        break;
    }
    if (q.kind >= 0 && q.p.y < -30) q.kind = -1;
  }
  // fuel in the air
  for (Gob &g : gob) {
    if (g.t < 0) continue;
    g.t += dt;
    g.v = g.v * (1 - 1.5f * dt) - vec3{0, 4.2f * dt, 0};
    const float sp = len(g.v), size = .25f + 1.0f * g.t;
    const vec3 d = g.v / std::max(.1f, sp);
    const Struck h = strike(g.p, d, sp * dt + .05f, g.by, -1);
    if (!g.lit && g.t > .16f) {
      g.lit = true;
      fx.fire(g.p, g.v * .75f + r.dir() * .5f, .55f + size * .6f, .42f);
      if (r.chance(.25f)) fx.smoke(g.p, g.v * .3f + vec3{0, 1.2f, 0}, .9f, .85f, 1.4f);
    }
    if (((int)(g.t * 120) & 3) == 0) zombies.burn(g.p, size, g.dps * .5f, g.by);
    if (h.npc >= 0) burning(h.npc, g.by, 5);
    if (h.car >= 0) cars.hurt(h.car, h.p, d, .006f, g.by);
    if (h.any()) {
      if (h.zom >= 0) zombies.burn(h.p, .7f, g.dps, g.by);
      if (h.land && r.chance(.35f)) ignite(h.p - d * .15f, .75f, 3.2f, g.by);
      fx.fire(h.p - d * .1f, r.dir() * 1.4f + vec3{0, 1.2f, 0}, .6f, .4f);
      if (h.land && h.sol >= 0 && r.chance(.1f)) wreckage.hit(h.p, d, .3f, h.sol, g.by);
      g.t = -1;
    } else {
      g.p += g.v * dt;
      if (g.t > .85f) g.t = -1;
    }
  }
  // burning ground
  for (Fire &f : fire) {
    if (f.t1 <= gTime || f.t0 > gTime) continue;
    const float age = gTime - f.t0, left = f.t1 - gTime, k = smooth(0, .25f, age) * smooth(0, 1.6f, left);
    zombies.burn(f.p, f.r + .25f, 1.6f * k, f.by);
    if (len(f.p - hero.p) < 90) {
      if (r.chance(dt * 15 * f.r * k)) {
        const float a = r.r(0, TAU), q = f.r * sqrtf(r.f()) * .85f;
        fx.fire(f.p + vec3{cosf(a) * q, .08f, sinf(a) * q}, {r.r(-.2f, .2f), r.r(.7f, 1.7f), r.r(-.2f, .2f)}, r.r(.5f, 1.05f) * (.5f + .5f * k), r.r(.45f, .8f));
      }
      if (r.chance(dt * 2.2f * k)) fx.smoke(f.p + vec3{r.r(-.4f, .4f), .9f, r.r(-.4f, .4f)}, {.2f, 1.6f, 0}, 1.2f, .9f, 2.4f);
    }
    if ((f.tick -= dt) > 0) continue;
    f.tick = .25f;
    for (int i = 0; i < NPC_ALL; i++)
      if (life.npc[i].on && len(flat(life.npc[i].p - f.p)) < f.r + .2f && fabsf(life.npc[i].p.y - f.p.y) < 1.3f) burning(i, f.by, 3.5f);
    for (auto &c : cars.v)
      if (c.on && !c.wrecked && carNear(c, f.p, f.r)) {
        vec3 n;
        if (carBall(c, f.p + vec3{0, .3f, 0}, f.r * .7f, n) > 0) {
          c.health = std::max(0.f, c.health - .035f * k);
          c.blame = f.by;
        }
      }
    if (r.chance(.5f)) snd.at(SX_FLAME, f.p, .16f * k, r.r(.7f, .9f));
  }
  // what it does to him: as much as one patch does, however many he stands in
  if ((scorch -= dt) <= 0 && hero.mode != PM_CAR && !hero.dead) {
    float k = 0;
    for (const Fire &f : fire)
      if (f.t1 > gTime && f.t0 <= gTime && len(flat(hero.p - f.p)) < f.r + .2f && fabsf(hero.p.y - f.p.y) < 1.3f)
        k = std::max(k, smooth(0, .25f, gTime - f.t0) * smooth(0, 1.6f, f.t1 - gTime));
    if (k > 0) {
      scorch = .25f;
      hero.hurt(.035f * k);
      player.shake = std::max(player.shake, .10f);
    }
  }
  // people on fire run, until they do not
  for (Hot &h : hot) {
    if (h.npc < 0) continue;
    auto &n = life.npc[h.npc];
    if (!n.on || n.id != h.id || (h.t -= dt) <= 0) {
      h.npc = -1;
      continue;
    }
    const vec3 c = player.chestOf(h.npc);
    if (r.chance(dt * 26)) fx.fire(c + vec3{r.r(-.2f, .2f), r.r(-.6f, .4f), r.r(-.2f, .2f)}, n.v * .8f + vec3{0, r.r(.6f, 1.5f), 0}, r.r(.3f, .6f), r.r(.3f, .55f));
    if ((h.tick -= dt) <= 0) {
      h.tick = .6f;
      life.hit(h.npc, c, r.dir() * .8f, .13f);
    }
  }
  for (Pin &p : pin) {
    if (p.npc < 0) continue;
    const auto &n = life.npc[p.npc];
    if (!n.on || n.id != p.id || (p.t -= dt) <= 0) {
      p.npc = -1;
      continue;
    }
    Ragdoll *g = nullptr;
    if (p.npc < NPC_N)
      g = n.rag >= 0 ? &life.rag[n.rag] : nullptr;
    else if (police.a[p.npc - NPC_N].rag >= 0)
      g = &police.rag[police.a[p.npc - NPC_N].rag];
    if (!g || g->upT >= 0) continue;
    const vec3 e = p.at - g->p[p.joint];
    if (len(e) > 2.6f) {
      p.npc = -1;
      continue;
    }
    g->p[p.joint] += e * .3f;
    g->q[p.joint] = g->p[p.joint];
    g->still = 0;
  }
  if (tick % EVERY == 0) record();
}

// ---- what is seen ----------------------------------------------------------------
void Shots::record() {
  if (tape.empty()) tape.resize(FRAMES);
  Frame &f = tape[at++ % FRAMES];
  f.t = gTime;
  f.n = 0;
  auto q15 = [](float v) { return (int16_t)(clampf(v, -1, 1) * 32000); };
  for (const Shot &q : s)
    if (q.kind >= 0) f.r[f.n++] = {q.p, (int16_t)q.id, (int16_t)q.kind, {q15(q.ax.x), q15(q.ax.y), q15(q.ax.z)}, q15(wrapPi(q.a) / PI)};
}

void Shots::draw(MB &b, const Snap &sn, const View &v) {
  const float t = sn.t;
  if (!nailMesh.n) {
    Mesh m;
    MB q(&m);
    q.st = S(0xb9bcc2, M_METAL, .3f, 0, 1.f);
    q.cyl({-.075f, 0, 0}, {.02f, 0, 0}, .0032f, .0022f, 6);
    q.cyl({-.078f, 0, 0}, {-.074f, 0, 0}, .0075f, .0075f, 8);
    nailMesh.upload(m);
    m.clear();
    q.st = S(0xb87a20, M_PAINT, .4f);
    q.cyl({-.030f, 0, 0}, {.018f, 0, 0}, .019f, .019f, 12);
    q.ball({.018f, 0, 0}, {.022f, .019f, .019f}, 12, 7);
    shellMesh.upload(m);
    m.clear();
    q.st = S(0x4d5a30, M_PAINT, .5f);
    q.cyl({-.34f, 0, 0}, {-.02f, 0, 0}, .030f, .036f, 14);
    q.cyl({-.02f, 0, 0}, {.10f, 0, 0}, .036f, .046f, 14);
    q.cyl({.10f, 0, 0}, {.25f, 0, 0}, .046f, .012f, 14);
    for (int i = 0; i < 4; i++) {
      const float a = TAU * i / 4;
      const vec3 o{0, cosf(a), sinf(a)};
      q.quad(vec3{-.34f, 0, 0} + o * .028f, vec3{-.24f, 0, 0} + o * .028f, vec3{-.28f, 0, 0} + o * .12f, vec3{-.36f, 0, 0} + o * .12f);
      q.quad(vec3{-.36f, 0, 0} + o * .12f, vec3{-.28f, 0, 0} + o * .12f, vec3{-.24f, 0, 0} + o * .028f, vec3{-.34f, 0, 0} + o * .028f);
    }
    q.st = S(0xffd9a0, M_GLOW, .5f, 1);
    q.cyl({-.350f, 0, 0}, {-.338f, 0, 0}, .024f, .024f, 12);
    rocketMesh.upload(m);
  }
  // the two frames around this moment
  if (!tape.empty()) {
    long lo = std::max(0L, at - FRAMES), hi = at - 1;
    while (lo < hi) {  // last one not after t
      const long m = (lo + hi + 1) / 2;
      if (tape[m % FRAMES].t <= t)
        lo = m;
      else
        hi = m - 1;
    }
    const Frame &f = tape[lo % FRAMES], &g = tape[std::min(lo + 1, at - 1) % FRAMES];
    const bool next = g.t > f.t && g.t - f.t < .2f;
    const float u = next ? sat((t - f.t) / (g.t - f.t)) : 0;
    if (fabsf(f.t - t) < .2f)
      for (int i = 0; i < f.n; i++) {
        const Rec &q = f.r[i];
        vec3 p = q.p;
        float a = q.a / 32000.f * PI;
        bool found = !next;
        if (next)
          for (int j = 0; j < g.n; j++)
            if (g.r[j].id == q.id) {
              p = lerp(p, g.r[j].p, u);
              a = lerpAng(a, g.r[j].a / 32000.f * PI, u);
              found = true;
              break;
            }
        if (!found && u > .5f) continue;
        const vec3 ax = norm(vec3{(float)q.ax[0], (float)q.ax[1], (float)q.ax[2]});
        if (q.kind == PJ_GRENADE || q.kind == PJ_MOLOTOV) {
          ArmS s;
          s.turn = t * 3;
          armory.draw(q.kind == PJ_GRENADE ? WP_GRENADE : WP_MOLOTOV, mTrans(p) * mQuat(qaxis(ax, a)), s);
          if (q.kind == PJ_GRENADE) R.light(p, vec3{1, .15f, .1f} * (.25f * (fmodf(t, .3f) < .1f)), 1.2f);
        } else {
          const vec3 side = norm(cross(vec3{.01f, 1, .02f}, ax)), z = cross(ax, side);
          const mat4 X = frame(ax, side, z, p) * mQuat(qaxis({1, 0, 0}, a));
          R.inst(q.kind == PJ_ROCKET ? &rocketMesh : q.kind == PJ_SHELL ? &shellMesh : &nailMesh, X);
          if (q.kind == PJ_ROCKET) R.light(p - ax * .5f, vec3{3.4f, 1.9f, .8f}, 9);
        }
      }
  }
  for (const Nail &q : nail)
    if (t >= q.t0 && t < q.t1 && len(q.p - v.eye) < 26) {
      const vec3 side = norm(cross(vec3{.01f, 1, .02f}, q.d));
      R.inst(&nailMesh, frame(q.d, side, cross(q.d, side), q.p));
    }
  brass.draw(t, v.eye);
  // light of the fires, the nearest few
  int lit = 0;
  for (const Fire &f : fire)
    if (t >= f.t0 && t < f.t1 && len(f.p - v.eye) < 80 && f.r > .5f && lit < 14) {
      const float k = smooth(0, .3f, t - f.t0) * smooth(0, 1.6f, f.t1 - t), fl = .82f + .12f * sinf(t * 17 + f.p.x * 5) + .1f * sinf(t * 29 + f.p.z * 3);
      R.light(f.p + vec3{0, .7f, 0}, vec3{2.1f, .95f, .30f} * (k * fl * std::min(1.5f, f.r)), 4.5f + 3 * f.r);
      lit++;
    }
  // lightning: a jagged ribbon that faces the camera, a hot core in a blue one, with a few branches
  for (const Bolt &q : bolt) {
    const float age = t - q.t;
    if (age < 0 || age > .13f) continue;
    Rng j(q.seed ^ (uint32_t)(age * 40) * 2654435761u);
    const float k = 1 - age / .13f, L = len(q.b - q.a);
    if (L < .05f) continue;
    auto ribbon = [&](vec3 a, vec3 e, float w, float jag, int n) {
      vec3 at_[17];
      const vec3 d = (e - a) / (float)n;
      for (int i = 0; i <= n; i++) {
        const float s = sinf(PI * i / n);
        at_[i] = a + d * (float)i + j.dir() * (jag * s) + vec3{0, .10f * L * s * .3f, 0};
      }
      at_[0] = a;
      at_[n] = e;
      for (int pass = 0; pass < 2; pass++) {
        b.st = pass ? S(0xf4fbff, M_GLOW, .5f, 1) : S(0x4f8cff, M_GLOW, .5f, .8f);
        const float h = w * (pass ? .30f : 1.f);
        for (int i = 0; i < n; i++) {
          const vec3 s = norm(cross(at_[i + 1] - at_[i], v.eye - at_[i])) * h, toEye = norm(v.eye - at_[i]) * (pass ? .012f : 0);
          const vec3 A = at_[i] + toEye, B = at_[i + 1] + toEye;
          b.quad(A - s, B - s, B + s, A + s);
          b.quad(A + s, B + s, B - s, A - s);
        }
      }
      return at_[n / 2];
    };
    const int n = std::max(4, std::min(16, (int)(L * 2.2f)));
    const vec3 mid = ribbon(q.a, q.b, .022f * q.w * (.5f + .5f * k), .07f + .045f * L, n);
    for (int i = 0; i < 2; i++) ribbon(lerp(q.a, q.b, j.r(.25f, .8f)), mid + j.dir() * j.r(.4f, 1.1f), .009f * q.w * k, .12f, 4);
    R.light(lerp(q.a, q.b, .5f), vec3{.8f, 1.5f, 3.2f} * (q.w * k), 5 + L * .7f);
    R.light(q.b, vec3{.9f, 1.6f, 3.4f} * (q.w * k), 4);
  }
  // the ring that runs out from an explosion along the ground, and the flash
  for (const Wave &q : wav) {
    const float age = t - q.t;
    if (age < 0 || age > .55f) continue;
    const float k = age / .55f, R0 = (1.2f + 11 * powf(k, .55f)) * (.6f + .4f * q.k), w = .5f * (1 - k) * q.k + .05f;
    b.st = S(lerp(vec3{1, .8f, .5f}, vec3{.6f, .55f, .5f}, k), M_GLOW, .5f, .13f * (1 - k) * (1 - k));
    if (k < .4f && q.p.y - q.floor < 1.6f)  // only where it can lick the street
      for (int i = 0; i < 40; i++) {
        const float a0 = TAU * i / 40, a1 = TAU * (i + 1) / 40;
        const vec3 c0{cosf(a0), 0, sinf(a0)}, c1{cosf(a1), 0, sinf(a1)}, o{q.p.x, q.floor + .10f, q.p.z};
        b.quad(o + c0 * R0, o + c0 * (R0 + w), o + c1 * (R0 + w), o + c1 * R0);
      }
    R.light(q.p + vec3{0, 1.4f, 0}, vec3{9, 5.2f, 2.4f} * (q.k * expf(-age * 9)), 26 * (.5f + .5f * q.k));
  }
}
