// GRIDLOCK '02 - street furniture that bullets, axes and blasts can break
#include "fixtures.h"

#include <algorithm>
#include <cmath>

#include "../audio/synth.h"
#include "../core/keys.h"
#include "../game/snapshot.h"
#include "../night/night.h"
#include "../people/life_crowd.h"
#include "../physics/debris.h"
#include "../physics/impulses.h"
#include "../render/fx.h"
#include "../render/renderer.h"
#include "../render/renderer_frame.h"
#include "../render/view.h"
#include "../vehicles/garage.h"
#include "../weapons/blast.h"
#include "../world/props.h"
#include "../world/world.h"
#include "../zombies/zombies.h"
#include "damage.h"
#include "rubble.h"

namespace {
bool isTree(int k) { return k >= PR_TREE_A && k <= PR_TREE_C; }
bool isPost(int k) { return k == PR_LAMP || k == PR_SIGNAL || k == PR_SIGNAL_B || k == PR_SIGPOLE; }
bool folds(int k) { return k == PR_SHELTER || k == PR_NEWSSTAND; }
const vec3 BULB{2.32f, 7.7f, 0};  // of PR_LAMP, see World::draw
constexpr float HINGE = .62f;     // height at which a trunk breaks

// How much a thing takes: 1 is a pistol bullet
float bears(int k) {
  if (isTree(k)) return 16;
  if (isPost(k)) return 34;
  if (k == PR_SHELTER) return 15;
  if (k == PR_NEWSSTAND) return 22;
  if (k == PR_JERSEY) return 60;
  if (k == PR_HOTDOG || k == PR_CART) return 5;
  if (k == PR_SHED || k == PR_DUMPSTER) return 60;
  return clampf(PROPS[k].mass * .09f, .8f, 24);
}

// How a falling tree leans, t seconds after it was hit: it cracks, hesitates, goes, bounces once
float leaning(float t) {
  const float rest = 1.44f;
  if (t < 0) return 0;
  if (t < 1.1f) return .10f * t * t / 1.21f + .012f * sinf(t * 23) * t;
  const float u = (t - 1.1f) / 1.25f;
  if (u < 1) return .10f + (rest - .10f) * u * u * (.35f + .65f * u);
  const float w = t - 2.35f;
  return rest - .07f * fabsf(sinf(w * 5.2f)) * expf(-w * 3.2f);
}
mat4 turned(vec3 at, vec3 ax, float a) { return mTrans(at) * mQuat(qaxis(ax, a)) * mTrans(-at); }
}  // namespace

void Fixtures::init() {
  Mesh m;
  MB b(&m);
  b.st = S(0x4a3a2c, M_WOOD, .9f, 0, 1);
  b.cyl({0, 0, 0}, {0, HINGE - .10f, 0}, .135f, .122f, 10, false);
  Rng q(12);
  for (int i = 0; i < 16; i++) {  // torn fibres, pale inside
    const float a = i * 2.4f, R = .115f * sqrtf((i + .5f) / 16), h = q.r(.04f, .30f);
    b.st = S(rgb(0xcaa574) * q.r(.8f, 1.1f), M_WOOD, .9f);
    b.cyl({cosf(a) * R, HINGE - .16f, sinf(a) * R}, {cosf(a) * R * 1.2f, HINGE - .10f + h, sinf(a) * R * 1.2f}, .032f, .003f, 4, false);
  }
  stump.upload(m);
  for (int k = 0; k < 3; k++)
    for (int g = 0; g < 2; g++) {
      const Mesh &a = g ? W.proto[PR_TREE_A + k].glass : W.proto[PR_TREE_A + k].mesh;
      Mesh up, low;
      for (size_t i = 0; i + 2 < a.i.size(); i += 3) {
        const Vtx *q[3] = {&a.v[a.i[i]], &a.v[a.i[i + 1]], &a.v[a.i[i + 2]]};
        Mesh &o = std::max(q[0]->p.y, std::max(q[1]->p.y, q[2]->p.y)) > HINGE ? up : low;
        for (const Vtx *v : q) {
          o.i.push_back((uint32_t)o.v.size());
          o.v.push_back(*v);
          if (&o == &up) o.v.back().p.y = std::max(HINGE - .06f, v->p.y);
        }
      }
      if (g) {
        if (!up.i.empty()) leaf[k].upload(up);
      } else {
        top[k].upload(up);
        if (!low.i.empty()) foot[k].upload(low);
      }
    }
}

int Fixtures::entry(int i) {
  const Prop &q = W.props[i];
  for (size_t k = 0; k < loss.size(); k++)
    if (loss[k].kind == q.kind && sqlen(loss[k].p - q.p) < .04f && !loss[k].gone) return loss[k].prop = i, (int)k;
  Loss o;
  o.kind = q.kind;
  o.prop = i;
  o.p = q.p;
  o.yaw = q.yaw;
  loss.push_back(o);
  return (int)loss.size() - 1;
}

bool Fixtures::surface(int i, vec3 o, vec3 d, float range, SkinHit &h) {
  const Prop &q = W.props[i];
  if (q.kind >= 64 || q.broken) return false;
  auto &t = look[q.kind];
  if (t.empty()) {
    Skin::add(t, W.proto[q.kind].mesh, .015f);
    Skin::add(t, W.proto[q.kind].glass, .015f);
  }
  const float c = cosf(q.yaw), s = sinf(q.yaw);
  auto in = [&](vec3 v) { return vec3{v.x * c + v.z * s, v.y, -v.x * s + v.z * c}; };
  auto out = [&](vec3 v) { return vec3{v.x * c - v.z * s, v.y, v.x * s + v.z * c}; };
  SkinHit g;
  g.t = std::min(range, h.t);
  bool any = false;
  const vec3 a = in(o - q.p), b = in(d);
  for (const Skin::Tri &u : t) any |= Skin::one(u, a, b, g);
  if (!any) return false;
  g.p = o + d * g.t;
  g.n = out(g.n);
  if (g.glass) {
    g.pane.o = q.p + out(g.pane.o);
    g.pane.n = out(g.pane.n);
    g.pane.t = fabsf(g.pane.n.y) > .7f ? vec3{1, 0, 0} : norm(cross(vec3{0, 1, 0}, g.pane.n));
    if (gTime >= q.glassAt) return false;
  }
  h = g;
  return true;
}

void Fixtures::fell(Loss &q, vec3 dir) {
  q.lean = atan2f(dir.z, dir.x);
  q.down = gTime;
  q.felled = true;
  q.landed = false;
  busy = true;
  if (q.prop >= 0) W.breakProp(q.prop);
  noiseAt(SX_TIMBER, q.p + vec3{0, 1.5f, 0}, 1, r.r(.92f, 1.06f));
  rubble.shower(STU_WOOD, q.p + vec3{0, HINGE, 0}, norm(dir + vec3{0, .5f, 0}), 14, 3, .9f, {.8f, .65f, .45f});
}

void Fixtures::fold(Loss &q, vec3 dir) {
  q.lean = atan2f(dir.z, dir.x);
  q.down = gTime;
  q.felled = true;
  q.landed = false;
  busy = true;
  if (q.bare > gTime) q.bare = gTime;
  if (q.prop >= 0) W.props[q.prop].glassAt = std::min(W.props[q.prop].glassAt, q.bare), W.breakProp(q.prop);
  noiseAt(SX_BREAK_METAL, q.p + vec3{0, 1, 0}, 1, .7f);
  noiseAt(SX_GLASS, q.p + vec3{0, 1, 0}, .9f, .9f);
  for (int i = 0; i < 5; i++) fx.shards(q.p + vec3{r.r(-1.5f, 1.5f), r.r(.6f, 2.2f), r.r(-1.5f, 1.5f)}, dir * 2.f, 14);
  rubble.shower(STU_GLASS, q.p + vec3{0, 1.4f, 0}, norm(dir + vec3{0, .3f, 0}), 14, 3, 1.4f, {1, 1, 1});
  rubble.shower(q.kind == PR_SHELTER ? STU_METAL : STU_WOOD, q.p + vec3{0, 1.2f, 0}, norm(dir + vec3{0, .6f, 0}), 12, 3.2f, 1.1f, {.5f, .5f, .45f});
}

void Fixtures::hit(int i, vec3 at, vec3 dir, float force, int by) {
  if (i < 0 || i >= (int)W.props.size() || W.props[i].broken) return;
  const int kind = W.props[i].kind, k = entry(i);
  if (gTime - loss[k].last > 90) loss[k].hurt *= .5f;
  loss[k].last = gTime;
  loss[k].hurt += force;
  loss[k].by = by;
  const float most = bears(kind), hurt = loss[k].hurt;
  if (isTree(kind)) {
    if (at.y - loss[k].p.y < 3) rubble.shower(STU_WOOD, at, dir * -1.f, force > 2 ? 4 : 2, 2, .4f, {.8f, .65f, .45f});
    if (hurt >= most) fell(loss[k], norm(flat(dir)));
    return;
  }
  if (kind == PR_SHELTER && loss[k].bare > 1e8f && hurt >= most * .5f) {  // first the glass
    loss[k].bare = gTime;
    W.props[i].glassAt = gTime;
    noiseAt(SX_GLASS, at, 1, .85f);
    for (int j = 0; j < 6; j++) fx.shards(loss[k].p + yawDir(loss[k].yaw) * r.r(-2, 2) + vec3{0, r.r(.4f, 2.2f), 0}, dir * 1.5f, 14);
    rubble.shower(STU_GLASS, loss[k].p + vec3{0, 1.2f, 0}, norm(dir + vec3{0, .2f, 0}), 18, 2.2f, 1.6f, {1, 1, 1});
  }
  if (hurt < most) return;
  if (folds(kind)) {
    fold(loss[k], norm(flat(dir)));
    return;
  }
  if (kind == PR_JERSEY || PROPS[kind].mass <= 0) {
    const vec3 p = loss[k].p, ax = yawDir(loss[k].yaw);
    W.breakProp(i);
    for (int j = -2; j <= 2; j++) rubble.shower(STU_STONE, p + ax * (j * .8f) + vec3{0, .4f, 0}, norm(dir + vec3{0, .8f, 0}), 7, 2 + force * .1f, 1.3f, {.7f, .68f, .63f});
    fx.burst(p + vec3{0, .6f, 0}, {0, .8f, 0}, 16, 1.5f, {.60f, .58f, .53f}, .4f, .6f, Fx::VAPOUR, 0, 2.8f);
    noiseAt(SX_BREAK_STONE, p, 1, .85f);
    return;
  }
  if ((kind == PR_HOTDOG || kind == PR_CART) && force < 12 && loss[k].fire < 0) {  // the gas bottle under the grill
    loss[k].fire = r.r(1.2f, 2.4f);
    noiseAt(SX_LEAK, at, 1, 1.3f);
    busy = true;
    return;
  }
  const float light = clampf(60 / std::max(6.f, PROPS[kind].mass), .4f, 3);
  topple(i, at, dir * -1.f, clampf(1.6f + force * .5f * light, 1.6f, 13), dir * clampf(1.2f + force * .45f * light, 1.2f, 11), by);
}

void Fixtures::blast(vec3 p, float radius, float power, int by) {
  std::vector<std::pair<float, int>> l;
  for (auto &t : W.tile) {
    if (t->state != Tile::LIVE || t->dist(p) > radius + 3) continue;
    for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
      const Prop &q = W.props[i];
      if (q.broken || (q.p.y - p.y) > radius + 1 || p.y - q.p.y > radius + PROPS[q.kind].h) continue;
      const float y = clampf(p.y, q.p.y, q.p.y + PROPS[q.kind].h), d = std::max(0.f, len(vec3{q.p.x, y, q.p.z} - p) - PROPS[q.kind].r * .7f);
      if (d < radius) l.push_back({d, i});
    }
  }
  std::sort(l.begin(), l.end());
  if (l.size() > 28) l.resize(28);
  for (auto &q : l) {
    const vec3 c = W.props[q.second].p + vec3{0, std::min(1.f, PROPS[W.props[q.second].kind].h * .5f), 0};
    const float k = 1 - q.first / radius;
    vec3 d = c - p;
    d.y = .15f * len(d);
    hit(q.second, c - norm(d) * .2f, norm(d), power * (3 + 46 * k * k), by);
  }
  // the glass of lamps bursts a good deal further out
  shaken(p, 20 * power);
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE && t->dist(p) < radius * 2)
      for (int i = t->prop0; i < t->prop0 + t->nprop; i++)
        if (W.props[i].kind == PR_LAMP && !W.props[i].broken && W.props[i].darkAt > gTime && len(xform(mAt(W.props[i].p, W.props[i].yaw), BULB) - p) < radius * 1.9f) {
          const vec3 b = xform(mAt(W.props[i].p, W.props[i].yaw), BULB);
          loss[entry(i)].dark = W.props[i].darkAt = gTime;
          fx.sparks(b, {0, -1, 0}, 12);
          fx.shards(b, {0, -1, 0}, 8);
        }
}

void Fixtures::flew(vec3 o, vec3 d, float range) {
  if (d.y < .02f) return;
  for (auto &t : W.tile) {
    if (t->state != Tile::LIVE || t->dist(o) > std::min(range, 60.f)) continue;
    for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
      Prop &q = W.props[i];
      if (q.kind != PR_LAMP || q.broken || q.darkAt < gTime) continue;
      const vec3 b = xform(mAt(q.p, q.yaw), BULB + vec3{0, .15f, 0}), e = b - o;
      const float s = dot(e, d);
      if (s < 1 || s > range + .3f || sqlen(e - d * s) > .34f * .34f) continue;
      loss[entry(i)].dark = q.darkAt = gTime;
      fx.sparks(b, d * 1.5f, 14);
      fx.shards(b, d * 1.f, 10);
      rubble.shower(STU_GLASS, b, {0, -1, 0}, 3, 1, .3f, {1, 1, 1});
      noiseAt(SX_GLASS, b, .5f, 1.5f);
      return;
    }
  }
}

void Fixtures::shaken(vec3 p, float speed) {
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE && t->dist(p) < 14)
      for (int i = t->prop0; i < t->prop0 + t->nprop; i++)
        if (W.props[i].kind == PR_LAMP && len(flat(W.props[i].p - p)) < std::min(14.f, speed * .6f)) W.props[i].shakeAt = gTime;
}

void Fixtures::fallen(int i) {
  if (mending) return;
  Loss &q = loss[entry(i)];
  if (q.down > 1e8f) q.down = gTime;
  if (q.dark > 1e8f) q.dark = gTime;
}

// Brings a prop that has just been built into the state it was left in.
void Fixtures::apply(Loss &q) {
  if (q.prop < 0 || q.gone) return;
  Prop &p = W.props[q.prop];
  p.darkAt = q.dark;
  p.glassAt = q.bare;
  if (q.down < 1e8f && !p.broken) W.breakProp(q.prop), p.brokenAt = q.down;
}

void Fixtures::tileIn(const Tile &t) {
  for (Loss &q : loss) {
    if (q.p.x < t.x0 - 6 || q.p.x > t.x1 + 6 || q.p.z < t.z0 - 6 || q.p.z > t.z1 + 6) continue;
    for (int i = t.prop0; i < t.prop0 + t.nprop; i++)
      if (W.props[i].kind == q.kind && sqlen(W.props[i].p - q.p) < .04f) {
        q.prop = i;
        apply(q);
      }
  }
}

void Fixtures::tileOut(const Tile &t) {
  for (size_t k = 0; k < loss.size();) {
    Loss &q = loss[k];
    if (q.prop >= t.prop0 && q.prop < t.prop0 + t.nprop) {
      q.prop = -1;
      const float since = std::max(q.last, std::max(q.down < 1e8f ? q.down : -1e9f, std::max(q.dark < 1e8f ? q.dark : -1e9f, q.bare < 1e8f ? q.bare : -1e9f)));
      const bool old = !night.on() && q.fire < 0 && gTime - since > 240;  // in ordinary time somebody mends what lies far behind him, as with the holes
      if (q.gone || old) {  // the tile will come back whole anyway
        if (q.sol >= 0) W.dropSolid(q.sol);
        loss.erase(loss.begin() + (long)k);
        continue;
      }
    }
    k++;
  }
}

bool Fixtures::dead(vec3 head, float t) const {
  for (const Loss &q : loss) {
    if (!(q.kind == PR_SIGNAL || q.kind == PR_SIGNAL_B || q.kind == PR_SIGPOLE) || t < q.down || q.gone) continue;
    const float d = len(flat(head - q.p));
    if (d > 8.5f) continue;
    bool other = false;  // it may hang on another post that still stands
    for (auto &u : W.tile)
      if (u->state == Tile::LIVE && u->dist(head) < 9)
        for (int i = u->prop0; i < u->prop0 + u->nprop && !other; i++) {
          const Prop &p = W.props[i];
          if ((p.kind == PR_SIGNAL || p.kind == PR_SIGNAL_B || p.kind == PR_SIGPOLE) && !p.broken && len(flat(head - p.p)) < d) other = true;
        }
    if (!other) return true;
  }
  return false;
}

void Fixtures::step(float dt) {
  if (!busy) return;
  busy = false;
  static float puff = 0;
  puff -= dt;
  const bool burn = puff <= 0;
  if (burn) puff = .05f;
  for (size_t k = 0; k < loss.size(); k++) {
    if (loss[k].fire >= 0) {
      Loss &q = loss[k];
      busy = true;
      q.fire -= dt;
      if (burn) fx.fire(q.p + vec3{r.r(-.4f, .4f), r.r(.3f, 1.1f), r.r(-.4f, .4f)}, {0, 1.4f, 0}, .4f, .6f), fx.smoke(q.p + vec3{0, 1.6f, 0}, {0, 1.3f, 0}, .5f, .9f, 2);
      if (q.fire < 0) {
        const vec3 p = q.p + vec3{0, .7f, 0};
        const int i = q.prop, by = q.by;
        if (i >= 0 && !W.props[i].broken) topple(i, p, r.dir(), 9, vec3{r.r(-2, 2), 7, r.r(-2, 2)}, by);
        ::blast(p, 5, .9f, by, 5);
        continue;
      }
    }
    if (loss[k].gone && loss[k].felled) {
      busy = true;
      if (gTime < loss[k].rise + 2.6f) continue;
      if (loss[k].prop >= 0) W.mendProp(loss[k].prop);
      loss.erase(loss.begin() + (long)k);
      k--;
      continue;
    }
    if (!loss[k].felled || loss[k].landed || loss[k].gone) continue;
    busy = true;
    const float t = gTime - loss[k].down;
    if (isTree(loss[k].kind)) {
      if (t < 2.35f) continue;
      loss[k].landed = true;
      const vec3 f = yawDir(loss[k].lean), p = loss[k].p, crown = p + f * 5.2f;
      const int by = loss[k].by;
      Solid s;
      s.t = SOL_BOX;
      s.cx = p.x + f.x * 2.3f, s.cz = p.z + f.z * 2.3f;
      s.hx = 2.2f, s.hz = .26f, s.cs = f.x, s.sn = f.z;
      const float g = W.ground(s.cx, s.cz, p.y + 1).y;
      s.y0 = g, s.ya = s.yb = g + .72f, s.R = 0, s.surf = SF_WOOD, s.thin = true;
      loss[k].sol = W.addSolid(s);
      for (int j = 0; j < 9; j++) fx.litter(crown + vec3{r.r(-1.8f, 1.8f), .1f, r.r(-1.8f, 1.8f)}, .5f, .8f, {.55f, .38f, .10f});
      fx.burst(crown + vec3{0, .8f, 0}, {0, 1.4f, 0}, 34, 2.6f, {.62f, .42f, .10f}, .9f, .05f, Fx::LEAF, .25f, 3.4f);
      fx.burst(crown, {0, .7f, 0}, 14, 2.f, {.5f, .45f, .38f}, .3f, .7f, Fx::VAPOUR, 0, 2.4f);
      rubble.shower(STU_WOOD, crown + vec3{0, .4f, 0}, {0, 1, 0}, 10, 2.6f, 1, {.45f, .36f, .28f});
      // whoever stood there
      auto under = [&](vec3 c, float wide) {
        const float u = dot(c - p, f);
        return u > .4f && u < 7.2f && len(flat(c - p) - f * u) < wide + (u > 3.4f ? 1.1f : 0) && c.y < p.y + 3;
      };
      for (int i = 0; i < NPC_ALL; i++)
        if (life.npc[i].on && under(life.npc[i].p, .5f)) life.hit(i, life.npc[i].p + vec3{0, 1.2f, 0}, f * 2.f + vec3{0, -1, 0}, .7f);
      for (float u : {1.8f, 3.6f, 5.4f}) zombies.blast(p + f * u + vec3{0, .8f, 0}, 1.3f, .5f, by);
      for (auto &c : cars.v)
        if (c.on && under(c.p, c.s().half.z)) cars.hurt(c.id, c.at({0, c.s().cy + c.s().half.y, 0}), {0, -1, 0}, .25f, by);
      if (under(hero.p, .4f)) hero.hurt(.35f);
      continue;
    }
    if (t < .55f) continue;
    loss[k].landed = true;
    const Loss &q = loss[k];
    fx.burst(q.p + vec3{0, .5f, 0}, {0, .6f, 0}, 14, 2.f, {.5f, .48f, .44f}, .3f, .6f, Fx::VAPOUR, 0, 2.4f);
    noiseAt(SX_CRASH, q.p, .6f, .9f);
    Solid s;
    s.t = SOL_BOX;
    s.cx = q.p.x, s.cz = q.p.z, s.hx = q.kind == PR_SHELTER ? 1.9f : .8f, s.hz = q.kind == PR_SHELTER ? .7f : 1.8f;
    s.cs = cosf(q.yaw), s.sn = sinf(q.yaw), s.y0 = q.p.y, s.ya = s.yb = q.p.y + .7f, s.R = 0, s.surf = SF_METAL, s.thin = true;
    loss[k].sol = W.addSolid(s);
  }
}

void Fixtures::draw(const Snap &s, const View &v) {
  for (const Loss &q : loss) {
    if (!q.felled || s.t < q.down) continue;
    if (len(q.p - v.eye) > 190) continue;
    const float t = s.t - q.down;
    const vec3 f = yawDir(q.lean), ax = cross(vec3{0, 1, 0}, f);
    const mat4 stand = mAt(q.p, q.yaw);
    if (isTree(q.kind)) {
      const float a = leaning(t) * bent(q, s.t), low = .30f * smooth(.3f, 1.4f, a);
      const int j = q.kind - PR_TREE_A;
      const mat4 X = mTrans({0, -low, 0}) * turned(q.p + vec3{0, HINGE, 0}, ax, a) * stand;
      R.inst(&top[j], X);
      if (leaf[j].n) R.inst(&leaf[j], X);
      if (foot[j].n) R.inst(&foot[j], stand);
      R.inst(&stump, mAt(q.p, q.lean));
      continue;
    }
    // folds up: the posts lean over and the roof comes down on them
    const float k = smooth(0, .55f, t) * (1 - .06f * fabsf(sinf(t * 14)) * expf(-t * 4)) * bent(q, s.t);
    mat4 X;  // shear along f and lose height, seen from its foot
    X.m[4] = f.x * k * .62f, X.m[6] = f.z * k * .62f;
    X.m[5] = 1 - k * .66f;
    const mat4 tilt = mQuat(qaxis(norm(ax + f * .4f), k * .11f));
    R.inst(&W.propMesh[q.kind], mTrans(q.p) * tilt * X * mTrans(-q.p) * stand);
  }
}

void Fixtures::mend() {
  for (Loss &q : loss) {
    if (q.gone) continue;
    q.gone = true;
    q.last = gTime;
    q.fire = -1;
    if (!q.felled) continue;
    q.rise = gTime + r.r(.4f, 3.f);
    if (q.sol >= 0) W.dropSolid(q.sol);
    q.sol = -1;
    busy = true;
  }
}

void Fixtures::tidy(vec3 eye, vec3 fwd) {
  for (size_t k = 0; k < loss.size();) {
    Loss &q = loss[k];
    const vec3 e = q.p - eye;
    if (q.gone && !q.felled) {
      const bool seen = dot(e, fwd) > -3 && len(e) < 160;
      if (seen && gTime < q.last + 25) {
        k++;
        continue;
      }
      if (q.sol >= 0) W.dropSolid(q.sol);
      if (q.prop >= 0) W.mendProp(q.prop);
      loss.erase(loss.begin() + (long)k);
      continue;
    }
    k++;
  }
}
