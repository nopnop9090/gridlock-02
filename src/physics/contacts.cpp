// GRIDLOCK '02 - finding contacts
#include "physics/contacts.h"

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "map/jersey.h"
#include "world/solids.h"
#include "world/world.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "physics/hulls.h"

// The way out of a solid for a point inside it that moves at v: through the face it entered by, never one that is buried in a neighbouring solid. from: the
// middle of the body, which must end up outside.
bool Contacts::wayOut(int id, vec3 p, vec3 v, vec3 from, vec3 &n, float &depth) const {
  const Solid &s = W.sol[id];
  float u, w;
  if (p.y <= s.y0 || !s.local(p.x, p.z, u, w)) return false;
  float sl, ty = s.top(u, &sl);
  if (p.y >= ty) return false;
  float best = 1e9f;
  bool first = true;
  auto face = [&](vec3 m, float d, bool side) {
    if (d < 0) return;
    float q = d / (std::max(-dot(v, m), 0.f) + .5f);
    if (dot(from - p, m) + .25f < d) q += 20;
    if (side && (d > .02f || !first))
      for (int o : near)
        if (o != id && holds(W.sol[o], p + m * (d + .04f))) {
          q += 10;
          break;
        }
    first = false;
    if (q < best) {
      best = q;
      n = m;
      depth = d;
    }
  };
  vec3 up = sl != 0 ? norm(vec3{-sl * s.cs, 1, -sl * s.sn}) : vec3{0, 1, 0};
  float dt = (ty - p.y) * up.y;
  if (dt < .07f && from.y > ty - .1f) {
    n = up;
    depth = dt;
    return true;
  }
  face(up, dt, false);
  if (s.y0 > .5f) face({0, -1, 0}, p.y - s.y0, false);
  if (s.t == SOL_CYL) {
    float r = sqrtf(u * u + w * w);
    face(r > .01f ? vec3{(u * s.cs - w * s.sn) / r, 0, (u * s.sn + w * s.cs) / r} : norm(flat(from - p)), s.hx - r, true);
  } else if (s.t == SOL_POLY) {
    for (int i = 0; i < s.np; i++) {
      vec2 a = s.pt[i], e = norm(s.pt[(i + 1) % s.np] - a), o{e.y, -e.x};
      face({o.x, 0, o.y}, -((u - a.x) * o.x + (w - a.y) * o.y), true);
    }
  } else {
    face({s.cs, 0, s.sn}, s.hx - u, true);
    if (s.t == SOL_BOX) face({-s.cs, 0, -s.sn}, s.hx + u, true);
    face({-s.sn, 0, s.cs}, s.hz - w, true);
    face({s.sn, 0, -s.cs}, s.hz + w, true);
  }
  return best < 1e9f;
}

void Contacts::add(Shell &a, Shell *b, vec3 p, vec3 n, float depth, int na, int nb, float grip, int sol, float wide) {
  Hit h;
  h.a = &a;
  h.b = b;
  h.p = p;
  h.n = n;
  h.depth = depth;
  h.na = na;
  h.nb = nb;
  h.grip = grip;
  h.sol = sol;
  h.wide = wide;
  hit.push_back(h);
}

// Contacts of a body with the land and everything standing on it.
void Contacts::world(Shell &s) {
  const Hull &h = *s.h;
  float ground = terrainY(s.G.x, s.G.z);
  if (s.lo.y < ground + .02f || !terrainFlat(s.G.x, s.G.z) || !terrainFlat(s.lo.x, s.lo.z) || !terrainFlat(s.hi.x, s.hi.z))
    for (int k = 0; k < h.n; k++) {
      vec3 p = s.P[h.skin[k]];
      float y = terrainY(p.x, p.z);
      if (p.y >= y) continue;
      vec3 n = terrainN(p.x, p.z);
      float d = (y - p.y) * n.y;
      if (d > .9f && terrainY(s.G.x, s.G.z) < y - .8f) {
        n = norm(flat(s.G - p));
        d = .3f;
      }
      add(s, nullptr, p, n, d, h.skin[k], -1, .42f);
    }
  near.clear();
  float R = h.R;
  vec3 c = (s.lo + s.hi) * .5f;
  W.near(c.x, c.z, R, [&](int i, const Solid &q) {
    if (q.y0 > s.hi.y || std::max(q.ya, q.yb) < s.lo.y) return false;
    vec2 r = q.reach();
    if (q.cx + r.x < s.lo.x || q.cx - r.x > s.hi.x || q.cz + r.y < s.lo.z || q.cz - r.y > s.hi.z) return false;
    near.push_back(i);
    return false;
  });
  for (int id : near) {
    const Solid &q = W.sol[id];
    vec2 r = q.reach();
    int from = (int)hit.size();
    if (q.prop < 0 && (q.thin || q.yb > s.hi.y) && (q.t == SOL_BOX || q.t == SOL_WEDGE) && std::min(q.hx, q.hz) < .2f &&
        std::max(q.hx, q.hz) > .5f) {  // a fence or a thin wall: at speed the nodes would step over it, so whatever is on the far side of it from the middle
                                       // of the body has hit it
      float gu, gv, sg;
      q.local(s.G.x, s.G.z, gu, gv);
      const bool ax = q.hx < q.hz;
      const float hT = ax ? q.hx : q.hz, hL = ax ? q.hz : q.hx, gT = ax ? gu : gv, gL = ax ? gv : gu;
      sg = gT < 0 ? -1.f : 1.f;
      if (fabsf(gT) > hT) {
        const vec3 n = (ax ? vec3{q.cs, 0, q.sn} : vec3{-q.sn, 0, q.cs}) * sg;
        for (int k = 0; k < h.n; k++) {
          vec3 p = s.P[h.skin[k]];
          float u, v;
          q.local(p.x, p.z, u, v);
          float pT = (ax ? u : v) * sg, pL = ax ? v : u, d = hT - pT;
          if (d < 0 || d > 1.1f) continue;
          float f = d / (gT * sg - pT), y = lerp(p.y, s.G.y, f), l = lerp(pL, gL, f);
          if (fabsf(l) < hL && fabsf(pL) < hL + .3f && y > q.y0 && y < q.top(ax ? 0 : l)) add(s, nullptr, p, n, d, h.skin[k], -1, .20f, id);
        }
        if ((int)hit.size() > from) continue;
      }
    }
    for (int k = 0; k < h.n; k++) {
      int nd = h.skin[k];
      vec3 p = s.P[nd];
      if (fabsf(p.x - q.cx) > r.x || fabsf(p.z - q.cz) > r.y) continue;
      vec3 n;
      float d;
      if (!wayOut(id, p, s.vel(p), s.G, n, d)) continue;
      if (n.y < .3f && q.prop < 0 && q.t != SOL_CYL) {
        float lift = q.top(clampf((p.x - q.cx) * q.cs + (p.z - q.cz) * q.sn, -q.hx, q.hx)) - p.y;
        if (lift < .27f && s.G.y + .1f > p.y + lift && dot(n, s.X) * (dot(s.vel(p), s.X) + s.c->in.thr) < 0) {
          n = norm(n * .45f + vec3{0, 1, 0});
          d = lift * n.y;
        }
      }  // the nose rides up over a stair instead of digging in
      add(s, nullptr, p, n, d, nd, -1, n.y > .7f ? .42f : .20f, id);
    }
    // posts and corners slip between the nodes: test the solid's upright edges against the body instead
    float rad = q.t == SOL_CYL ? q.hx : 0;
    if (rad > .6f) continue;
    int ne = q.t == SOL_CYL ? 1 : q.t == SOL_POLY ? q.np : 4;
    for (int e = 0; e < ne; e++) {
      float u = 0, v = 0;
      if (q.t == SOL_POLY) {
        u = q.pt[e].x;
        v = q.pt[e].y;
      } else if (ne == 4) {
        u = e & 1 ? q.hx : -q.hx;
        v = e & 2 ? q.hz : -q.hz;
      }
      float x = q.cx + (q.t == SOL_POLY ? u : u * q.cs - v * q.sn), z = q.cz + (q.t == SOL_POLY ? v : u * q.sn + v * q.cs);
      if (x < s.lo.x - rad || x > s.hi.x + rad || z < s.lo.z - rad || z > s.hi.z + rad) continue;
      float y0 = std::max(q.y0, s.lo.y), y1 = std::min(q.top(clampf(u, -q.hx, q.hx)), s.hi.y);
      if (y1 < y0 + (rad > 0 || q.prop >= 0 ? .03f : .24f)) continue;
      vec3 bn;  // the end of a low median is a kerb, not a post
      float bd = 1e9f, by = 0;
      for (int k = 0; k < 4; k++) {
        vec3 p{x, lerp(y0, y1, .1f + .8f * k / 3), z}, l = s.local(p), n;
        float d;
        if (s.inside(l, s.turnIn(s.vel(p) * -1.f), rad, n, d, s.Y.y > .6f) && d < bd) {
          bd = d;
          bn = n;
          by = p.y;
        }
      }
      if (bd < 1e8f) {
        vec3 n = (s.X * bn.x + s.Y * bn.y + s.Z * bn.z) * -1.f;
        add(s, nullptr, {x, by, z}, n, bd, -1, -1, .22f, id, rad > 0 ? 3.2f : 2.2f);
      }
    }
    if (q.prop >= 0 && (int)hit.size() > from && knock(s, id, from)) hit.resize(from);
  }
}

// Contacts between two bodies: the nodes of each inside the other.
void Contacts::pair(Shell &a, Shell &b) {
  if (a.lo.x > b.hi.x || b.lo.x > a.hi.x || a.lo.z > b.hi.z || b.lo.z > a.hi.z || a.lo.y > b.hi.y || b.lo.y > a.hi.y) return;
  const bool level = dot(a.Y, b.Y) > .75f && a.c->s().cls == VC_CAR && b.c->s().cls == VC_CAR;
  for (int side = 0; side < 2; side++) {
    Shell &p = side ? b : a, &q = side ? a : b;
    for (int k = 0; k < p.h->n; k++) {
      int nd = p.h->skin[k];
      vec3 w = p.P[nd];
      if (w.x < q.lo.x || w.x > q.hi.x || w.y < q.lo.y || w.y > q.hi.y || w.z < q.lo.z || w.z > q.hi.z) continue;
      vec3 n;
      float d, over = 0, under = 0;
      const vec3 lp = level ? p.local(w) : vec3{0, 0, 0}, lq = q.local(w);
      if (level && !(p.c->s().mass > 2.2f * q.c->s().mass && len(p.c->v - q.c->v) > 15)) {
        over = std::max(0.f, lp.y - p.h->low);
        under = std::max(0.f, p.roof(lp.x) - lp.y);
      }
      if (!q.inside(lq, q.turnIn(p.vel(w) - q.vel(w)), 0, n, d, false, over, under)) continue;
      n = q.X * n.x + q.Y * n.y + q.Z * n.z;
      const bool push = level && fabsf(n.y) < .65f;
      if (push) n = norm(vec3{n.x, 0, n.z});
      if (side)
        add(a, &b, w, -n, d, -1, nd, .25f);
      else
        add(a, &b, w, n, d, nd, -1, .25f);
      if (push)
        hit.back().level = true, hit.back().mid = (std::max(w.y - over, w.y - lq.y + q.h->low) + std::min(w.y + under, w.y - lq.y + q.roof(lq.x))) * .5f;
    }
  }
}
