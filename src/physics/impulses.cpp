// GRIDLOCK '02 - impulses between bodies
#include "physics/impulses.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "core/math.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/world.h"
#include "world/events.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "render/fx.h"
#include "audio/synth.h"
#include "physics/hulls.h"
#include "physics/contacts.h"
#include "physics/bending.h"
#include "physics/debris.h"

// ---- impulses ---------------------------------------------------------------
// Solves all contacts of a tick together. Soft ones are held to the force the metal yields at, and bend it by their depth.
void resolve(std::vector<Hit> &hits, float dt) {
  for (Hit &h : hits) {
    Shell &a = *h.a, *b = h.b;
    vec3 ra = h.p - a.G, rb = b ? h.p - b->G : vec3{0, 0, 0};
    if (h.level) {
      const float even = lerp(.75f, .30f, smooth(16, 30, dot(b->c->v - a.c->v, h.n)));
      ra.y = lerp(h.mid - a.G.y, -.08f * a.c->s().cgY, even);
      rb.y = lerp(h.mid - b->G.y, -.08f * b->c->s().cgY, even);
      if (const float dive = .16f * smooth(5, 22, dot(b->c->v - a.c->v, h.n)); dive > 0)
        ra.y -= dive * fabsf(dot(h.n, a.X)), rb.y -= dive * fabsf(dot(h.n, b->X));
    }  // bumpers, sills and crossmembers take a push over their whole height, so it goes in near the middle of mass and not at the lowest node, or the struck
       // car would be tipped over the nose of the other. At real speed it still may be, and whatever is hit on the nose lifts its tail
    vec3 rel = a.c->v + cross(a.c->w, ra) - (b ? b->c->v + cross(b->c->w, rb) : vec3{0, 0, 0});
    h.v0 = -dot(rel, h.n);
    vec3 tv = rel + h.n * h.v0;
    h.vt = len(tv);
    h.t = h.vt > .01f ? tv / h.vt : norm(cross(h.n, vec3{.31f, .2f, .93f}));
    h.an = cross(ra, h.n);
    h.at = cross(ra, h.t);
    h.ian = a.spin(h.an);
    h.iat = a.spin(h.at);
    float kn = a.im + dot(h.an, h.ian), kt = a.im + dot(h.at, h.iat);
    if (b) {
      h.bn = cross(rb, h.n);
      h.bt = cross(rb, h.t);
      h.ibn = b->spin(h.bn);
      h.ibt = b->spin(h.bt);
      kn += b->im + dot(h.bn, h.ibn);
      kt += b->im + dot(h.bt, h.ibt);
    }
    h.mn = kn > 0 ? 1 / kn : 0;
    h.mt = kt > 0 ? 1 / kt : 0;
    h.left = h.depth - .012f;
    bool ca = a.c->s().cls == VC_CAR, cb = b && b->c->s().cls == VC_CAR;
    if (h.v0 < 1.1f || !(ca || cb)) {
      h.e = h.v0 > 1 ? .12f : 0;
      h.part = b ? .5f : 1;
      continue;
    }
    float ya = ca ? a.h->yield : 1e9f, yb = cb ? b->h->yield : 1e9f;
    if (ca && cb) {
      const float A = ya, B = yb;
      if (fabsf(dot(h.n, a.Z)) > .7f) ya = std::min(A, B * 3.5f);
      if (fabsf(dot(h.n, b->Z)) > .7f) yb = std::min(B, A * 3.5f);
    }  // the flank of a bus is sheet metal too
    h.soft = true;
    h.part = b ? yb / (ya + yb) : 1;
    float full = 0, took = 0;
    const vec3 la = a.local(h.p), ma = a.turnIn(h.n), lb = b ? b->local(h.p) : la, mb = b ? b->turnIn(-h.n) : ma;
    if (ca) took += dent(*a.c, h.na, la, ma, h.depth * h.part, full);
    if (cb) took += dent(*b->c, h.nb, lb, mb, h.depth * (1 - h.part), full);
    if (ca && cb && h.depth - took > .02f) {
      took += dent(*a.c, h.na, la, ma, h.depth - took, full);
      if (h.depth - took > .02f) took += dent(*b->c, h.nb, lb, mb, h.depth - took, full);
    }  // what one of them cannot take any more the other one has to
    h.left = h.depth - took;
    if (h.left < .03f)
      h.cap = std::min(ya, yb) * dt * h.wide * (b ? ca && cb ? .62f : .24f : 1) * (1 + 2.6f * full * full);
    else
      h.e = .08f;
  }
  int n = (int)hits.size();
  for (int it = 0; it < 10; it++)
    for (int q = 0; q < n; q++) {
      Hit &h = hits[it & 1 ? n - 1 - q : q];
      Vehicle &a = *h.a->c, *b = h.b ? h.b->c : nullptr;
      float vn = dot(a.v, h.n) + dot(a.w, h.an), ima = h.a->im, imb = b ? h.b->im : 0;
      if (b) vn -= dot(b->v, h.n) + dot(b->w, h.bn);
      float j = clampf(h.jn + (h.e * h.v0 - vn) * h.mn * .8f, 0, h.cap), d = j - h.jn;
      h.jn = j;
      a.v += h.n * (d * ima);
      a.w += h.ian * d;
      if (b) {
        b->v -= h.n * (d * imb);
        b->w -= h.ibn * d;
      }
      float vt = dot(a.v, h.t) + dot(a.w, h.at);
      if (b) vt -= dot(b->v, h.t) + dot(b->w, h.bt);
      float mx = h.grip * h.jn;
      j = clampf(h.jt - vt * h.mt * .8f, -mx, mx);
      d = j - h.jt;
      h.jt = j;
      a.v += h.t * (d * ima);
      a.w += h.iat * d;
      if (b) {
        b->v -= h.t * (d * imb);
        b->w -= h.ibt * d;
      }
    }
  for (Hit &h : hits)
    if (h.jn > 0) {
      Shell &a = *h.a, *b = h.b;
      float v1 = -(dot(a.c->v, h.n) + dot(a.c->w, h.an) - (b ? dot(b->c->v, h.n) + dot(b->c->w, h.bn) : 0)),
            e = h.v0 > 1.6f ? h.jn * std::max(0.f, h.v0 + v1) * .5f : 0;
      a.work += e * h.part * a.im;
      if (b) b->work += e * (1 - h.part) * b->im;
      for (Shell *s : {h.a, h.b})
        if (s) {
          const vec3 l = s->local(h.p);
          s->l0 = {std::min(s->l0.x, l.x), std::min(s->l0.y, l.y), std::min(s->l0.z, l.z)};
          s->l1 = {std::max(s->l1.x, l.x), std::max(s->l1.y, l.y), std::max(s->l1.z, l.z)};
          if (h.v0 > s->bang) {
            s->bang = h.v0;
            s->at = h.p;
            s->away = s == h.a ? h.n : -h.n;
            s->foe = s == h.a ? (b ? b->c->id : -1) : a.c->id;
          }
          if (h.vt > 2.2f && h.vt > s->slide) {
            s->slide = h.vt;
            s->slideP = h.p;
            s->slideV = h.t * (s == h.a ? h.vt : -h.vt);
          }
        }
    }
  for (Hit &h : hits)
    if (h.b && h.left > .45f) h.a->deep = h.b->deep = true;  // one inside the other: only a car put down on top of another gets there
  for (int it = 0; it < 3; it++)
    for (Hit &h : hits) {
      float im = h.a->im + (h.b ? h.b->im : 0), d = h.left - dot(h.a->move - (h.b ? h.b->move : vec3{0, 0, 0}), h.n);
      if (d <= 0 || im <= 0) continue;
      d = std::min(d * .45f, .22f) / im;
      h.a->move += h.n * (d * h.a->im);
      if (h.b) h.b->move -= h.n * (d * h.b->im);
    }
}

// Speed at which each kind of street furniture gives way to a 1700 kg car; a lighter thing needs more.
bool gives(int kind, float v, float m, float *lim) {
  static const float need[] = {5,  6,    4,    3,   1.4f, .7f, 3, 1.6f, 0,    .8f,  2.5f, 99, 99, 99,   99, 5.5f,
                               99, 2.6f, 2.2f, .4f, .2f,  2,   6, 4.5f, 1.4f, 1.4f, 1.4f, 6,  99, 2.4f, 3,  .3f};
  static_assert(sizeof need / sizeof *need == PR_COUNT, "one per kind of prop");
  float l = need[kind] * sqrtf(1700 / m);
  if (lim) *lim = l;
  return PROPS[kind].mass > 0 && v >= l;
}

// A fixture is hit at `at` with closing speed v by something moving at vc, n pointing back at it: it flies off, with its noise, water and glass.
void topple(int pi, vec3 at, vec3 n, float v, vec3 vc, int by) {
  const Prop q = W.props[pi];
  const PropDef &d = PROPS[q.kind];
  const bool heavy = d.mass > 50;
  W.breakProp(pi);
  debris.prop(pi, vc * .85f + n * (-v * .35f) + vec3{0, clampf(v * .16f, .5f, 3.2f), 0}, at);
  gEvents.push(EV_PROP, at, v, pi, by);
  noiseAt(heavy ? SX_CRASH : SX_THUD, at, sat(v / 16) * (heavy ? .8f : .6f), heavy ? 1.25f : 1.15f);
  if (v > 5 && d.mass > 25) fx.sparks(at, vc * .5f, 10);
  if (q.kind == PR_HYDRANT) fx.geyser(q.p);
  if (q.kind == PR_PHONE || q.kind == PR_NEWSBOX || (q.kind >= PR_NEWS2 && q.kind <= PR_NEWS4) || q.kind == PR_CART) fx.shards(at, vc * .4f, 14);
  if (q.kind == PR_LAMP || q.kind == PR_SIGNAL || q.kind == PR_SIGNAL_B || q.kind == PR_SIGPOLE) fx.sparks(q.p + vec3{0, d.h * .7f, 0}, vc * .2f, 16);
}

// Feet, boards and bicycle wheels kick traffic cones over.
void kickCones(vec3 p, vec3 v, int by) {
  if (dot(v, v) < 1) return;
  int hit = -1;
  W.near(p.x, p.z, .3f, [&](int, const Solid &s) {
    if (!W.cone(s) || fabsf(s.y0 - p.y) > .5f) return false;
    vec3 d = vec3{s.cx, p.y, s.cz} - p;
    if (dot(d, d) > .16f || dot(d, v) < 0) return false;
    hit = s.prop;
    return true;
  });
  if (hit >= 0) topple(hit, W.props[hit].p + vec3{0, .35f, 0}, norm(v) * -1.f, std::min(6.f, len(v)), v, by);
}

// Street furniture gives way when it is hit hard enough, and costs speed by its weight.
bool Contacts::knock(Shell &s, int id, int from) {
  int pi = W.sol[id].prop;
  const Prop &q = W.props[pi];
  const PropDef &d = PROPS[q.kind];
  if (q.broken) return false;
  float v = 0, lim;
  int b = from;
  for (int i = from; i < (int)hit.size(); i++) {
    float x = -dot(s.vel(hit[i].p), hit[i].n);
    if (x > v) {
      v = x;
      b = i;
    }
  }
  const float m = s.c->s().mass;
  if (!gives(q.kind, v, m, &lim)) return false;
  Hit h = hit[b];
  vec3 vc = s.vel(h.p);
  s.push(h.p, h.n * (v * d.mass * m / (d.mass + m) * .9f + m * lim * .22f));
  float full = 0;
  if (v > 4 && s.c->s().cls == VC_CAR && d.mass > 12) dent(*s.c, h.na, s.local(h.p), s.turnIn(h.n), clampf(v * d.mass / m * .30f, .02f, .22f), full);
  s.work += v * v * .5f * d.mass / m;
  if (d.mass > 12 && v > s.bang) {
    s.bang = std::min(v, 3 + v * d.mass / 200);
    s.at = h.p;
    s.away = h.n;
  }
  topple(pi, h.p, h.n, v, vc, s.c->driver);
  return true;
}
