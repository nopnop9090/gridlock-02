// GRIDLOCK '02 - see destruction.h
#include "destruction.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "../audio/synth.h"
#include "../core/keys.h"
#include "../game/snapshot.h"
#include "../night/night.h"
#include "../physics/debris.h"
#include "../render/fx.h"
#include "../render/view.h"
#include "../tools/script.h"
#include "../vehicles/garage.h"
#include "../world/events.h"
#include "../world/props.h"
#include "../world/world.h"
#include "damage.h"
#include "fixtures.h"
#include "rubble.h"
#include "skin.h"
#include "works.h"

namespace {
Rng dice{90210};

// A blast loosens more than it throws: for some seconds pieces keep dropping from the edges of its holes.
struct Drip {
  vec3 p, n, col;
  float R, until, next;
  int stuff;
};
std::vector<Drip> drips;

struct Haze {
  vec3 p, col;
  float R, until, next;
};
std::vector<Haze> hazes;

int sound(int stuff) {
  static const int s[STU_N] = {SX_BREAK_BRICK, SX_BREAK_STONE, SX_GLASS, SX_BREAK_METAL, SX_BREAK_WOOD, SX_BREAK_STONE, SX_DROP, SX_DROP, SX_STEP_SOFT};
  return s[stuff];
}
vec3 dustOf(int stuff) {
  static const vec3 c[STU_N] = {{.55f, .40f, .33f}, {.60f, .57f, .52f}, {.62f, .64f, .65f}, {.30f, .29f, .28f}, {.52f, .44f, .34f}, {.24f, .23f, .22f}, {.36f, .28f, .20f}, {.62f, .54f, .40f}, {.5f, .48f, .45f}};
  return c[stuff];
}

// Broken panes of one shot or blast: how many of them may still throw shards about
void shatter(const Pane &q, vec3 at, vec3 dir, float force, bool whole, bool rich) {
  const vec3 U = cross(q.n, q.t);
  if (!whole) {
    fx.shards(at, q.n * 1.6f - dir * .4f, 8);
    rubble.shower(STU_GLASS, at, q.n, 2, 2, .3f, {1, 1, 1});
    noiseAt(SX_GLASS, at, .35f, dice.r(1.25f, 1.5f));
    return;
  }
  const float area = q.hw * q.hh * 4;
  const int n = rich ? std::min(16, 5 + (int)(area * 3)) : 3;
  for (int i = 0; i < n; i++) {
    const vec3 p = q.o + q.t * (q.hw * dice.r(-.9f, .9f)) + U * (q.hh * dice.r(-.9f, .9f)) + q.n * .06f;
    rubble.add(RB_SHARD_A + dice.i(3), p, q.n * dice.r(.3f, 1.6f) + dir * (dice.r(-.3f, .5f) * force) + vec3{0, dice.r(-.5f, .8f), 0}, dice.r(.7f, 1.9f), {1, 1, 1});
  }
  const int k = rich ? std::min(7, 2 + (int)area) : 1;
  for (int i = 0; i < k; i++) fx.shards(q.o + q.t * (q.hw * dice.r(-.8f, .8f)) + U * (q.hh * dice.r(-.8f, .8f)), q.n * dice.r(.4f, 2.f) + dir * (force * .2f), 16);
  noiseAt(SX_GLASS, q.o, rich ? 1.f : .5f, dice.r(.82f, 1.02f));
}
}  // namespace

void Destruction::init() {
  damageField.init();
  rubble.init();
  works.init();
  fixtures.init();
  using tools::Args;
  auto num = [](const char *n, float (*f)()) { tools::report(n, [f] { return fmt("%g", (double)f()); }); };
  tools::command("blast", [](const Args &a) -> std::string {  // blast x y z radius power: y may be ~h for h above the ground
    const float x = (float)a.num(0), z = (float)a.num(2), r = (float)a.num(3), p = (float)a.num(4);
    const float y = (float)a.num(1);
    if (!a.bad) fx.explode({x, y, z}, p), wreckage.blast({x, y, z}, r, p, 0);
    return "";
  });
  tools::command("hit", [](const Args &a) -> std::string {  // hit x y z dx dy dz force: a bullet from there into that direction
    const vec3 o{(float)a.num(0), (float)a.num(1), (float)a.num(2)}, d = norm(vec3{(float)a.num(3), (float)a.num(4), (float)a.num(5)});
    const float f = (float)a.num(6, 1);
    if (a.bad) return "";
    int sol = -1;
    const float t = W.sight(o, d, 200, true), u = W.ray(o, d, t + .02f, true, &sol);
    SkinHit h;
    const bool s = wreckage.surface(o, d, std::min(u + 1.f, 200.f), h);
    if (t < 199 || s) wreckage.hit(o + d * std::min(t, u), d, f, sol, 0);
    printf("hit: solid at %.3f m, surface at %.3f m, material %d, glass %d, normal %.2f %.2f %.2f\n", u, s ? h.t : -1.f, h.mat, (int)h.glass, h.n.x, h.n.y, h.n.z);
    return "";
  });
  tools::command("build", [](const Args &a) -> std::string {  // build kind x z [degrees]: a barricade, crates ... by its number or name
    static const char *name[WK_N] = {"barricade", "crates", "sandbags", "jersey", "fence", "tent", "tower", "barrels", "propane", "truck", "ambulance", "checkpoint"};
    const std::string n = a.str(0);
    const float x = (float)a.num(1), z = (float)a.num(2), yaw = (float)a.num(3, 0);
    if (a.bad) return "";
    int k = -1;
    for (int i = 0; i < WK_N; i++)
      if (n == name[i] || n == std::to_string(i)) k = i;
    if (k < 0) return "no such thing to build";
    return wreckage.build(k, {x, W.ground(x, z, 3).y, z}, yaw * PI / 180) < 0 ? "no room for it" : "";
  });
  tools::command("works", [](const Args &) -> std::string {  // what stands about, and where
    for (const Works::Build &b : works.build)
      if (b.on) printf("works %d: %.1f %.1f yaw %.0f\n", b.kind, b.p.x, b.p.z, b.yaw * 180 / PI);
    return "";
  });
  tools::command("mend", [](const Args &) -> std::string {
    wreckage.mend();
    return "";
  });
  tools::command("find", [](const Args &a) -> std::string {  // find kind [n]: where the nearest standing props of that PropKind are
    const int k = (int)a.num(0), n = (int)a.num(1, 1);
    std::vector<std::pair<float, int>> l;
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE)
        for (int i = t->prop0; i < t->prop0 + t->nprop; i++)
          if (W.props[i].kind == k && !W.props[i].broken) l.push_back({len(W.props[i].p - hero.p), i});
    std::sort(l.begin(), l.end());
    for (int i = 0; i < std::min(n, (int)l.size()); i++) {
      const Prop &q = W.props[l[i].second];
      printf("prop %d: %.2f %.2f %.2f yaw %.0f\n", k, q.p.x, q.p.y, q.p.z, q.yaw * 180 / PI);
    }
    return a.bad ? "a value is missing" : "";
  });
  tools::variable("siege", [](double v) { works.siege = v != 0; });
  num("holes", [] { return (float)damageField.count; });
  tools::report("works", [] {
    std::string o = "{";
    static const char *name[WK_N] = {"barricade", "crates", "sandbags", "jersey", "fence", "tent", "tower", "barrels", "propane", "truck", "ambulance", "checkpoint"};
    for (int k = 0; k < WK_N; k++) {
      int n = 0;
      for (const Works::Build &b : works.build) n += b.on && b.kind == k;
      if (n) o += (o.size() > 1 ? ",\"" : "\"") + std::string(name[k]) + "\":" + std::to_string(n);
    }
    return o + "}";
  });
  num("parts", [] { return (float)works.alive; });
  num("fallen", [] { return (float)fixtures.loss.size(); });
  num("rubble", [] { return (float)rubble.live; });
  num("rubble_awake", [] { return (float)rubble.awake; });
}

bool Destruction::surface(vec3 o, vec3 d, float range, SkinHit &h) {
  bool any = false;
  for (auto &t : W.tile) {
    if (t->state != Tile::LIVE || !t->skin) continue;
    const float x0 = std::min(o.x, o.x + d.x * range), x1 = std::max(o.x, o.x + d.x * range), z0 = std::min(o.z, o.z + d.z * range), z1 = std::max(o.z, o.z + d.z * range);
    if (x1 < t->x0 - 8 || x0 > t->x1 + 8 || z1 < t->z0 - 8 || z0 > t->z1 + 8) continue;
    any |= t->skin->ray(o, d, range, h);
  }
  return any;
}

void Destruction::hit(vec3 at, vec3 dir, float force, int sol, int by) {
  SkinHit h;
  bool found;
  if (const int part = works.owner(sol); part >= 0) {
    static const int mat[STU_N] = {M_BRICK, M_STONE, M_SHOPWIN, M_METAL, M_WOOD, M_ASPHALT, M_GRASS, M_CLOTH, M_CLOTH};
    h.mat = mat[Works::KIND[works.part[part].kind].stuff];
    if (h.mat != M_CLOTH && works.face(part, at - dir * .7f, dir, h.p, h.n)) damageField.chip(h, .030f * powf(std::max(.2f, force), .3f), .02f);
    works.hurt(part, at, dir, force, by);
    return;
  }
  if (const int prop = sol >= 0 && sol < (int)W.sol.size() ? W.sol[sol].prop : -1; prop >= 0) {
    found = fixtures.surface(prop, at - dir * .9f, dir, 2.2f, h);
    if (found && !h.glass && stuffOf(h.mat, h.par) == STU_METAL) damageField.chip(h, .016f * powf(std::max(.2f, force), .45f), .01f);
    fixtures.hit(prop, found ? h.p : at, dir, force, by);
    if (!h.glass) return;
  } else
    found = surface(at - dir * .7f, dir, 1.6f, h);
  if (!found) {
    h.p = at;
    h.n = -dir;
    h.mat = sol >= 0 && W.sol[sol].surf == SF_BRICK ? M_BRICK : sol >= 0 && W.sol[sol].surf == SF_METAL ? M_METAL : sol >= 0 && W.sol[sol].surf == SF_WOOD ? M_WOOD : M_PLAIN;
    h.col = {.6f, .6f, .6f};
  }
  const bool blow = force > 1.9f && force < 12;
  if (h.glass) {
    const float whole = std::max(h.pane.hw, h.pane.hh), G = blow ? .16f + .05f * force : .022f + .012f * force;
    const int k = damageField.glass(h.pane, h.p, G);
    if (k < 0) return;  // only air there
    shatter(h.pane, h.p, dir, std::min(force, 4.f), damageField.d[k].G > whole * 1.3f, true);
    return;
  }
  const int st = stuffOf(h.mat, h.par);
  const float k = powf(std::max(.2f, force), .45f);
  if (found) {
    if (st == STU_METAL)
      damageField.chip(h, .016f * k, .01f);
    else if (st == STU_WOOD)
      damageField.chip(h, .032f * k, .02f);
    else if (st == STU_EARTH || st == STU_CLOTH)
      ;
    else if (force >= 6)
      damageField.crater(h.p, h.n, .055f * k, .03f * k, 0, false);
    else
      damageField.chip(h, (st == STU_TAR ? .030f : .040f) * k * dice.r(.75f, 1.3f), .022f * k);
  }
  if (st == STU_METAL) {
    if (blow) noiseAt(SX_BREAK_METAL, h.p, .3f, 1.4f);
    return;
  }
  rubble.shower(st, h.p, h.n, blow ? 3 + (int)(force * .6f) : dice.chance(.6f) ? 2 : 1, 1.6f + force * .25f, .2f, h.col);
  fx.burst(h.p + h.n * .04f, h.n * 1.1f, blow ? 7 : 4, .5f, dustOf(st), .30f, .05f, Fx::VAPOUR, .15f, dice.r(.7f, 1.3f));
  if (blow) noiseAt(sound(st), h.p, .35f, 1.3f);
}

void Destruction::blast(vec3 p, float radius, float power, int by) {
  // the walls and the road around: feel for them in all directions, one hole for each plane that is met, where it is nearest
  struct Plane {
    SkinHit h;
    float w;
  };
  std::vector<Plane> hit;
  const float reach = radius * 1.05f;
  for (int i = 0; i < 90; i++) {
    const float y = 1 - 2 * (i + .5f) / 90, a = i * 2.399963f, q = sqrtf(1 - y * y);
    const vec3 d{q * cosf(a), y, q * sinf(a)};
    SkinHit h;
    if (!surface(p, d, reach, h)) continue;
    // the foot of the perpendicular is where that plane gets most of it, if it is still wall there
    const vec3 f = h.n * -1.f;
    SkinHit g;
    if (surface(p, f, h.t + .02f, g) && dot(g.n, h.n) > .97f && fabsf(dot(g.p - h.p, h.n)) < .05f) h = g;
    bool old = false;
    for (Plane &o : hit)
      if (dot(o.h.n, h.n) > .97f && fabsf(dot(o.h.p - h.p, h.n)) < .10f && len(o.h.p - h.p) < radius * .8f) {
        if (h.t < o.h.t) o.h = h;
        o.w++;
        old = true;
      }
    if (!old && hit.size() < 24) hit.push_back({h, 1});
  }
  std::sort(hit.begin(), hit.end(), [](const Plane &a, const Plane &b) { return a.h.t < b.h.t; });
  float room = 34 + 46 * std::min(power, 2.f);  // pieces this blast may throw
  bool heard[STU_N] = {};
  int holes = 0;
  for (Plane &o : hit) {
    const SkinHit &h = o.h;
    const float k = sat(1 - h.t / reach), st_ = powf(power, .6f);
    const int st = stuffOf(h.mat, h.par);
    const bool ground = h.n.y > .7f;
    float R = radius * (ground ? .24f : .30f) * st_ * k * (1.1f - .1f * k);
    float D = R * (ground ? .24f : .36f);
    const float soot = std::min(radius * .85f, R * 2.6f + .3f) * std::min(1.f, .4f + k);
    if (st == STU_GLASS && h.glass) continue;
    if (st == STU_METAL) R *= .45f, D *= .3f;
    if (st == STU_CLOTH) continue;
    if (holes >= 9 || R < .10f) {
      if (R > .03f && holes < 14) {
        Dmg q;
        q.p = h.p, q.n = h.n, q.soot = soot, q.kind = DK_SCORCH;
        damageField.add(q);
        holes++;
      }
      continue;
    }
    const bool wall = fabsf(h.n.y) < .5f && st != STU_METAL && st != STU_WOOD;
    const bool through = wall && power >= 1.25f && R > .95f && k > .55f;
    D = std::min(D, ground ? .34f : .40f);
    damageField.crater(h.p, h.n, R, D, soot, through);
    holes++;
    const int n = (int)std::min(room, R * R * (ground ? 14.f : 26.f) + 3);
    room -= n;
    rubble.shower(st, h.p, h.n, n, 3.2f + 3.4f * power * k, std::min(1.6f, R * 1.5f), h.col);
    fx.burst(h.p + h.n * .3f, h.n * (1.6f + power), 8 + (int)(R * 8), 1.8f, dustOf(st), .30f, .45f + R * .35f, Fx::VAPOUR, -.02f, dice.r(1.6f, 3.2f));
    if (R > .4f && hazes.size() < 24) hazes.push_back({h.p + h.n * (.4f + R * .4f), dustOf(st), R, gTime + 2.2f + R * 2, gTime + .1f});
    if (!ground && R > .3f && drips.size() < 32) drips.push_back({h.p, h.n, h.col, R, gTime + 1.6f + R * 1.4f, gTime + .35f, st});
    if (!heard[st]) noiseAt(sound(st), h.p, sat(.5f + R * .4f), dice.r(.8f, .95f)), heard[st] = true;
  }
  // glass goes much further out than walls
  std::vector<Pane> gl;
  const float far_ = radius * (1.7f + .5f * power);
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE && t->skin && p.x > t->x0 - far_ - 8 && p.x < t->x1 + far_ + 8 && p.z > t->z0 - far_ - 8 && p.z < t->z1 + far_ + 8) t->skin->panes(p, far_, gl);
  std::sort(gl.begin(), gl.end(), [&](const Pane &a, const Pane &b) { return sqlen(a.o - p) < sqlen(b.o - p); });
  int full = 0, part = 0;
  for (const Pane &q : gl) {
    const float l = len(q.o - p), k = 1 - l / far_, side = dot(p - q.o, q.n);
    if (full + part > 70) break;
    if (side < .05f || dice.f() > .25f + 2.2f * k) continue;
    if (l > 1.2f && !W.clear(p, q.o + q.n * .35f)) continue;
    const bool whole = k > .3f || dice.chance(.4f + k);
    const vec3 at = q.o + q.t * (q.hw * dice.r(-.6f, .6f)) + cross(q.n, q.t) * (q.hh * dice.r(-.6f, .6f));
    const int i = damageField.glass(q, at, whole ? std::max(q.hw, q.hh) * 2.6f : dice.r(.08f, .3f));
    if (i < 0) continue;
    if (whole)
      shatter(q, at, norm(q.o - p), 2 + 3 * k * power, true, full++ < 6);
    else
      part++;
  }
  rubble.push(p, radius * 1.3f, power);
  works.blast(p, radius, power, by);
  fixtures.blast(p, radius, power, by);
}

void Destruction::crash(vec3 at, vec3 v, float speed, int by) {
  (void)by;
  const vec3 f = norm(flat(v));
  fixtures.shaken(at, speed);
  SkinHit h;
  bool any = false;
  for (float y : {0.f, .5f, .95f}) {  // from the bumper up to the bonnet
    SkinHit g;
    if (!surface(at - f * 1.6f + vec3{0, y, 0}, f, 3.2f, g)) continue;
    if (g.glass) {
      const float whole = std::max(g.pane.hw, g.pane.hh);
      if (damageField.glass(g.pane, g.p, whole * 2.6f) >= 0) shatter(g.pane, g.p, f, speed * .3f, true, true);
      std::vector<Pane> more;  // and the panes next to it
      for (auto &t : W.tile)
        if (t->state == Tile::LIVE && t->skin && at.x > t->x0 - 10 && at.x < t->x1 + 10 && at.z > t->z0 - 10 && at.z < t->z1 + 10) t->skin->panes(g.p, .5f + speed * .05f, more);
      for (const Pane &q : more)
        if (damageField.glass(q, g.p, std::max(q.hw, q.hh) * 2.6f) >= 0) shatter(q, q.o, f, 2, true, true);
    } else if (!any) {
      any = true;
      h = g;
    }
  }
  if (!any || fabsf(h.n.y) > .5f) return;
  const int st = stuffOf(h.mat, h.par);
  const float R = clampf((speed - 5) * .045f, .06f, .75f) * (st == STU_METAL ? .4f : 1);
  damageField.crater(h.p, h.n, R, R * .22f, 0, false);
  rubble.shower(st, h.p, h.n, 3 + (int)(R * 22), 1.5f + speed * .16f, R * 1.3f, h.col);
  fx.burst(h.p + h.n * .2f, h.n * 1.4f, 6 + (int)(R * 10), 1.2f, dustOf(st), .36f, .4f + R * .4f, Fx::VAPOUR, 0, 2.2f);
  noiseAt(sound(st), h.p, sat(.25f + R), 1);
}

int Destruction::build(int kind, vec3 p, float yaw) { return kind < 0 || kind >= WK_N ? -1 : works.put(kind, p, yaw, true); }
void Destruction::flew(vec3 o, vec3 d, float t) { fixtures.flew(o, d, t); }

void Destruction::falling(float) {
  for (size_t i = 0; i < drips.size();) {
    Drip &q = drips[i];
    if (gTime > q.until) {
      drips[i] = drips.back();
      drips.pop_back();
      continue;
    }
    if (gTime >= q.next) {
      q.next = gTime + dice.r(.05f, .5f) / (.5f + q.R);
      const vec3 T = fabsf(q.n.y) > .7f ? vec3{1, 0, 0} : norm(cross(vec3{0, 1, 0}, q.n)), U = cross(q.n, T);
      const float a = dice.r(0, PI), r = q.R * dice.r(.6f, 1.f);
      const vec3 p = q.p + T * (cosf(a) * r) + U * (sinf(a) * r) + q.n * .08f;
      rubble.shower(q.stuff, p, q.n, dice.chance(.3f) ? 2 : 1, .5f, dice.chance(.3f) ? .9f : .3f, q.col);
      if (dice.chance(.5f)) fx.burst(p, {0, -.6f, 0}, 2, .25f, dustOf(q.stuff), .3f, .10f, Fx::VAPOUR, .1f, 1.2f);
    }
    i++;
  }
  for (size_t i = 0; i < hazes.size();) {
    Haze &q = hazes[i];
    if (gTime > q.until) {
      hazes[i] = hazes.back();
      hazes.pop_back();
      continue;
    }
    if (gTime >= q.next) {
      q.next = gTime + .16f;
      const vec3 p = q.p + dice.dir() * (q.R * .8f);
      fx.burst({p.x, std::max(p.y, q.p.y - .4f), p.z}, vec3{0, .10f, 0}, 1, .35f, q.col, .085f, .8f + q.R * .5f, Fx::VAPOUR, -.004f, dice.r(3.f, 6.5f));
    }
    i++;
  }
}

void Destruction::step(float dt) {
  for (const Event &e : gEvents.last)
    if (e.type == EV_CRASH && e.mag > 6.5f && e.who >= 0 && e.who < VEH_MAX && cars.v[e.who].on) {
      const Vehicle &c = cars.v[e.who];
      const vec3 to = flat(e.p - c.p);
      crash(e.p, len(flat(c.v)) > 2 && dot(c.v, to) > 0 ? c.v : to, e.mag, e.by);
    }
  falling(dt);
  works.step(dt);
  fixtures.step(dt);
  rubble.step(dt);
  static int n = 0;
  const vec3 eye = hero.p + vec3{0, 1.6f, 0}, fwd = norm(flat(hero.look));
  if (++n % 24 == 0) {
    works.places(eye, fwd);
    fixtures.tidy(eye, fwd);
    if (gTime < tidyUntil) rubble.vanish(eye, fwd, gTime > tidyUntil - 4);
  }
  if (n % 240 == 0) damageField.forget(hero.p, night.on() ? 900.f : 240.f, night.on() ? 1e9f : 240.f);
}

void Destruction::draw(MB &, const Snap &s, const View &v) {
  rubble.draw(s, v);
  works.draw(s, v);
  fixtures.draw(s, v);
  damageField.upload(v.eye, s.t);
}

void Destruction::mend() {
  fx.scrub();
  damageField.mendAll(.5f);
  drips.clear();
  hazes.clear();
  works.mend();
  fixtures.mend();
  tidyUntil = gTime + 30;
}
