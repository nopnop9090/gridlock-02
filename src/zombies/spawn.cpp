// GRIDLOCK '02 - where the dead come from: manholes, park soil, the subway, the river, over the edge of a roof, around a corner. Never out of thin air
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#include "audio/audio.h"
#include "game/snapshot.h"
#include "map/jersey.h"
#include "night/night.h"
#include "physics/debris.h"
#include "player/player_step.h"
#include "render/fx.h"
#include "render/view.h"
#include "vehicles/car_solid.h"
#include "vehicles/garage.h"
#include "world/world.h"
#include "zombies/horde.h"

int Horde::slot(bool) {
  for (int i = 0; i < ALL; i++)
    if (!z[i].on) return i;
  int o = -1;
  float t = -1;
  for (int i = 0; i < ALL; i++)  // the oldest corpse gives up its place
    if (z[i].st == ZS_CORPSE && z[i].t > t) t = z[i].t, o = i;
  return o;
}

void Horde::drop(int i) {
  if (z[i].rag >= 0) ragOf[z[i].rag] = -1, rag[z[i].rag].on = false;
  z[i] = Zom();
}

Zom *Horde::spawn(int kind, vec3 p, float yaw, int body) {
  if (alive >= LIVE) return nullptr;
  const int i = slot(false);
  if (i < 0) return nullptr;
  drop(i);
  Zom &a = z[i];
  const ZomSpec &s = ZOMS[kind];
  a.on = true;
  a.id = ++ids;
  a.kind = kind;
  a.seed = r.next() | 1;
  a.dress = zomDress(body >= 0 ? body : zomBodyFor(kind, r), r);
  a.worn = zomTape.wear(a.dress);
  a.scale = s.scale * r.r(1 - s.spread, 1 + s.spread) * (zomFem(a.dress.body) ? .95f : 1.f);
  a.hp = s.hp * r.r(.85f, 1.15f) * (1 + .5f * night.heat);
  a.p = a.was = p;
  a.yaw = yaw;
  a.phase = r.r(0, TAU);
  a.blood = r.r(.15f, .62f);
  a.cool = r.r(.2f, .8f);
  a.trick = r.r(1.5f, 6.f);
  a.voice = r.r(.3f, 5.f);
  a.look = r.r(0, .4f);
  a.hunts = kind == ZK_HERALD || r.chance(.62f + .38f * night.heat);
  if (kind == ZK_RIOT) a.hat = 1.6f, a.vest = 3.2f;
  if (kind == ZK_BRUTE) a.hat = 1.2f;
  if (kind == ZK_CRAWLER && r.chance(.75f)) {  // most have lost what they would stand on
    a.lost |= r.chance(.4f) ? ZL_LEG_L | ZL_LEG_R : r.chance(.5f) ? ZL_LEG_L | ZL_SHIN_R : ZL_LEG_R;
    a.blood = .7f;
  } else if (kind == ZK_SHAMBLER && r.chance(.16f))
    a.lost |= r.chance(.5f) ? ZL_ARM_L : ZL_FORE_R;
  alive++;
  return &a;
}

bool Horde::hidden(vec3 p) const {  // out of the picture, or behind something
  const vec3 e = player.camEye, d = p + vec3{0, 1.1f, 0} - (len(e - hero.p) < 30 ? e : hero.p + vec3{0, 1.6f, 0});
  const float l = len(d);
  if (dot(d / std::max(l, .1f), norm(flat(hero.look) + vec3{1e-4f, 0, 0})) < .25f) return true;
  const vec3 o = p + vec3{0, 1.1f, 0} - d;
  return W.ray(o, d / l, l) < l - .3f && W.ray(o + vec3{0, .6f, 0}, d / l, l) < l - .3f;
}

void Horde::burstOut(Zom &a, int how) {
  a.st = ZS_RISE;
  a.t = 0;
  a.span = (how == 0 ? 2.4f : how == 1 ? 3.0f : how == 2 ? 1.9f : 1.5f) * (a.kind == ZK_RUNNER ? .55f : a.kind == ZK_BRUTE ? 1.2f : 1.f) * r.r(.9f, 1.15f);
  a.wall = how == 3;
  if (a.legless()) a.span *= .5f;
  const vec3 g = a.p + vec3{0, .05f, 0};
  if (how == 0) {
    fx.mark(g, {0, 0, 0}, 0, 1, SF_ASPHALT, .52f);
    fx.mark(g, {0, 0, 0}, 0, 1, SF_ASPHALT, .46f);
    ZomBit *b = newBit(ZomBit::LID, g + vec3{0, .15f, 0}, vec3{r.r(-2.2f, 2.2f), r.r(4.5f, 8.f), r.r(-2.2f, 2.2f)}, .04f);
    b->w = r.dir() * 9.f;
    fx.dust(g, {0, 2.2f, 0}, 1.4f);
    for (int i = 0; i < 4; i++) fx.smoke(g, {r.r(-.4f, .4f), r.r(.8f, 1.8f), r.r(-.4f, .4f)}, .5f, .1f, 1.8f);
    cry(SX_Z_LID, g, .9f, r.r(.85f, 1.1f));
  } else if (how == 1) {
    fx.mark(g, {0, 0, 0}, 0, 1, SF_ASPHALT, .62f);
    for (int i = 0; i < 9; i++) {
      const float w = r.r(0, TAU);
      newBit(ZomBit::CLOD, g + vec3{cosf(w) * .25f, .1f, sinf(w) * .25f}, {cosf(w) * r.r(.6f, 2.2f), r.r(2.f, 4.6f), sinf(w) * r.r(.6f, 2.2f)}, .05f)->scale = r.r(.5f, 1.3f);
    }
    fx.burst(g, {0, 2.4f, 0}, 26, 2.2f, {.13f, .095f, .06f}, .9f, .030f, Fx::DROP, 9.8f, 1);
    fx.dust(g, {0, 1.4f, 0}, 1.6f);
    cry(SX_Z_EARTH, g, .8f, r.r(.85f, 1.1f));
  } else if (how == 3 && a.p.y < waterY(a.p.x + cosf(a.yaw) * -1.2f, a.p.z + sinf(a.yaw) * -1.2f) + 6)
    fx.splash(a.p - yawDir(a.yaw) * 1.2f, .5f);
}

int Horde::pickKind() {
  float w[ZK_N], sum = 0;
  int have[ZK_N] = {};
  for (const Zom &a : z)
    if (a.walks()) have[a.kind]++;
  for (int k = 0; k < ZK_N; k++) {
    const ZomSpec &s = ZOMS[k];
    w[k] = night.heat + 1e-3f < s.heat || have[k] >= s.most ? 0 : s.share * (s.heat > 0 ? .5f + smooth(s.heat, s.heat + .35f, night.heat) : 1);
    if (k == ZK_SHAMBLER) w[k] *= 1.1f - .5f * night.heat;
    sum += w[k];
  }
  float x = r.f() * sum;
  for (int k = 0; k < ZK_N; k++)
    if ((x -= w[k]) < 0) return k;
  return ZK_SHAMBLER;
}

// Looks for one place around the player where one of this kind may come from. A few tries at a time; there is always the next tick.
bool Horde::arrive(int kind) {
  const vec3 me = hero.p;
  const bool legs = kind != ZK_CRAWLER;
  if (kind != ZK_SKATER && kind != ZK_HERALD && r.chance(.45f)) {  // up the subway stairs, if there are any
    static int ver = -1;
    static std::vector<vec3> stairs;
    if (ver != W.version) {
      ver = W.version;
      stairs.clear();
      std::vector<vec3> mid;
      for (const Rail &q : W.rails)
        if (q.name && q.p.size() > 1 && !strcmp(q.name, "Subway Rail")) mid.push_back((q.p.front() + q.p.back()) * .5f);
      for (size_t i = 0; i < mid.size(); i++)
        for (size_t k = i + 1; k < mid.size(); k++)
          if (const float d = len(mid[i] - mid[k]); d > .8f && d < 2.6f) stairs.push_back((mid[i] + mid[k]) * .5f);
    }
    for (int n = 0; n < 4 && !stairs.empty(); n++) {
      vec3 p = stairs[r.i((int)stairs.size())];
      const float d = len(flat(p - me));
      if (d < 9 || d > 60 || fabsf(p.y - me.y) > 3) continue;
      p.y = W.ground(p.x, p.z, p.y).y;
      bool busy = false;
      for (const Zom &a : z) busy |= a.on && a.st == ZS_RISE && len(a.p - p) < 1.2f;
      float way, up;
      if (zomNav.f[zomNav.shown].ok && (zomNav.way(p, way, up), way >= ZomNav::FAR)) continue;
      if (busy) continue;
      if (Zom *b = spawn(kind, p, atan2f(me.z - p.z, me.x - p.x))) burstOut(*b, 2), b->hunts = true;
      return true;
    }
  }
  for (int n = 0; n < 5; n++) {
    const float a = atan2f(hero.v.z, hero.v.x) + (len(flat(hero.v)) > 4 ? r.r(-1.1f, 1.1f) : r.r(-PI, PI)), d = r.r(17, 46) + std::min(30.f, len(flat(hero.v)) * 1.6f);
    vec3 p = me + vec3{cosf(a) * d, 0, sinf(a) * d};
    const Ground g = W.ground(p.x, p.z, me.y + 1.6f);
    p.y = g.y;
    if (g.y < waterY(p.x, p.z)) {  // from the river: look for the edge between here and there
      vec3 q = p, s = norm(flat(me - p));
      for (int k = 0; k < 60; k++) {
        q += s * .8f;
        const float y = W.ground(q.x, q.z, me.y + 1.6f).y;
        if (y > waterY(q.x, q.z) && y < me.y + 1.6f) {
          vec3 nn, at = q + s * .5f;
          at.y = y;
          if (W.collide(at, .3f, .4f, 1.7f, nn) || len(flat(at - me)) < 9) break;
          Zom *b = spawn(kind, at, atan2f(s.z, s.x));
          if (!b) return true;
          b->char_ = 0;
          burstOut(*b, 3);
          return true;
        }
      }
      if (hero.mode == PM_SWIM && d < 34) {  // he swims: then they come up beside him, from below
        const float wy = waterY(p.x, p.z);
        Zom *b = spawn(kind == ZK_BRUTE || kind == ZK_SKATER || kind == ZK_RIOT ? ZK_SHAMBLER : kind, {p.x, wy - 1.35f, p.z}, atan2f(me.z - p.z, me.x - p.x));
        if (!b) return true;
        b->wet = b->hunts = true;
        fx.splash({p.x, wy, p.z}, .8f, {0, 1, 0});
        return true;
      }
      continue;
    }
    bool edge = false;
    if (fabsf(g.y - me.y) > 5 && me.y > g.y) {  // he is up on something: they come over its edge
      const vec3 s = yawDir(a);
      float last = me.y;
      for (float k = 2; k < 40; k += .5f) {
        const vec3 q = me + s * k;
        const float y = W.ground(q.x, q.z, last + .6f).y;
        if (y < last - 3) {
          edge = true;
          if (k < 7) break;
          vec3 at = me + s * (k - .9f), nn;
          at.y = last;
          if (W.collide(at, .3f, .6f, 1.7f, nn)) break;
          if (Zom *b = spawn(kind == ZK_BRUTE || kind == ZK_SKATER ? ZK_RUNNER : kind, at, atan2f(-s.z, -s.x))) burstOut(*b, 3);
          return true;
        }
        last = y;
      }
      if (edge) continue;  // else it is only a hillside
    }
    const bool soil = g.surf == SF_GRASS || g.surf == SF_DIRT;
    if (g.y > me.y + (soil ? 14.f : 1.5f)) continue;
    vec3 nn;
    vec3 q = p;
    if (W.collide(q, .42f, .3f, 1.9f, nn) || g.n.y < (soil ? .72f : .95f)) continue;
    if (W.ray(p + vec3{0, .3f, 0}, {0, 1, 0}, 2.4f) < 2.3f) continue;
    bool car = false;
    for (const Vehicle &c : cars.v) car |= c.on && len(flat(c.p - p)) < c.s().half.x + .9f;
    if (car) continue;
    float way = 0, up;
    if (d < 50 && zomNav.f[zomNav.shown].ok) {
      zomNav.way(p, way, up);
      if (way >= ZomNav::FAR) continue;  // from there nobody would ever get to him
    }
    const float yaw = atan2f(me.z - p.z, me.x - p.x) + r.r(-.5f, .5f);
    const bool hid = hidden(p);
    if (hid && (d > 24 || kind == ZK_SKATER || r.chance(.6f))) {  // just walks in from where nobody looked
      Zom *b = spawn(kind, p, yaw);
      if (b) b->hunts = true;
      return true;
    }
    if (!legs && !hid) continue;
    if (kind == ZK_SKATER || kind == ZK_HERALD) continue;  // these are only ever seen coming
    if (!soil && g.id >= 0 && g.y > 2.f) continue;  // no manholes on a bridge or a roof
    if (Zom *b = spawn(kind, p, yaw)) burstOut(*b, soil ? 1 : 0);
    return true;
  }
  return false;
}

// A yard with walls all round, or some other place where nobody finds the way to him: he has not been forgotten. They dig.
bool Horde::within(int kind) {
  const ZomNav::Field &f = zomNav.f[zomNav.shown];
  for (int n = 0; n < 40; n++) {
    const int i = r.i(ZomNav::N), k = r.i(ZomNav::N);
    const float d = f.d[(size_t)k * ZomNav::N + i];
    if (d >= ZomNav::FAR || d < 4.5f || d > 45) continue;
    vec3 p{f.x0 + i + .5f, 0, f.z0 + k + .5f}, nn;
    const Ground g = W.ground(p.x, p.z, hero.p.y + 1.6f);
    p.y = g.y;
    if (fabsf(p.y - hero.p.y) > 4 || p.y < waterY(p.x, p.z)) continue;
    vec3 q = p;
    if (W.collide(q, .42f, .3f, 1.9f, nn)) continue;
    if (Zom *b = spawn(kind == ZK_SKATER || kind == ZK_BRUTE ? ZK_RUNNER : kind, p, atan2f(hero.p.z - p.z, hero.p.x - p.x))) burstOut(*b, g.surf == SF_GRASS || g.surf == SF_DIRT ? 1 : 0), b->hunts = true;
    return true;
  }
  return false;
}

void Horde::people(float dt) {
  if (!night.hunting()) return;
  // Those he has left behind give up their places, or a player who drives across town meets nobody any more. So do the ones that found no way for a long time.
  if (tick % 60 == 0)
    for (int i = 0; i < ALL; i++) {
      Zom &a = z[i];
      if (!a.walks() || hand) continue;
      const float d = len(flat(a.p - hero.p));
      float way = 0, up;
      if (d > 20 && d < 50 && a.st == ZS_ROAM && zomNav.f[zomNav.shown].ok) zomNav.way(a.p, way, up);
      a.stuck = way >= ZomNav::FAR ? a.stuck + .5f : std::max(0.f, a.stuck - 1);
      if (d > 105 || ((d > 62 || a.stuck > 12) && hidden(a.p))) drop(i), alive--;
    }
  const float ramp = smooth(0, 45, night.t + (night.phase == NP_FRENZY ? 90.f : 0.f)), full = (6 + 68 * night.heat) * (night.nights ? 1.f : .72f) * lerp(.4f, 1.f, ramp) * (night.phase == NP_FRENZY ? 1.1f + .4f * night.heat : 1.f) * (1 + .15f * night.dread);
  const int want = std::min((int)LIVE - 2, (int)full);
  debt = std::min(debt, 8.f);
  wait -= dt;
  if (wait > 0 || alive >= want + (int)debt) return;
  wait = alive < want / 2 ? .2f : r.r(.5f, 1.5f) * lerp(1.15f, .3f, night.heat);
  int kind = pickKind();
  if (night.phase == NP_FRENZY && night.heat >= ZOMS[ZK_HERALD].heat && !spoke) {  // one, once
    for (Zom &a : z)
      if (a.walks() && a.kind == ZK_HERALD) spoke = 1;
    if (!spoke) kind = ZK_HERALD;
  }
  const int before = alive;
  bool in = false;
  if (alone_ > 4) in = within(kind);
  if (in || arrive(kind)) alone_ = in ? 5 : 0;
  else alone_ += std::max(wait, dt);
  if (alive > before) {
    if (kind == ZK_HERALD) spoke = 1, sayT = 3;
    if (debt >= 1) debt -= 1;
  }
}
