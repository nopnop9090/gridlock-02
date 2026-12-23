// GRIDLOCK '02 - traffic: the road, prepared
// Who is on the road, where they appear and which of them are real cars.
// How they drive is in traffic/driving.cpp, what is drawn in traffic/drawing.cpp.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "map/roads.h"
#include "world/props.h"
#include "world/kit.h"
#include "world/world.h"
#include "vehicles/specs.h"
#include "vehicles/garage.h"
#include "traffic/traffic.h"

// ---- the road, prepared -----------------------------------------------------
void Traffic::eval(int id, float s, vec3 &p, vec3 &d) const {
  const Lane &l = gMap.lane[id];
  const Geo &g = geo[id];
  if (g.line) {
    d = g.d;
    p = l.p[0] + d * s;
    return;
  }
  const int n = (int)l.p.size();
  int k = std::max(1, std::min(n - 1, 1 + (int)(s / l.len * (n - 1))));
  while (k > 1 && l.d[k - 1] > s) k--;
  while (k + 1 < n && l.d[k] < s) k++;
  const float h = l.d[k] - l.d[k - 1], u = (s - l.d[k - 1]) / h, u2 = u * u, u3 = u2 * u;
  const vec3 a = l.p[k - 1], b = l.p[k], ta = g.t[k - 1] * h, tb = g.t[k] * h;  // a smooth curve through the points, so that nobody turns in steps
  p = a * (2 * u3 - 3 * u2 + 1) + ta * (u3 - 2 * u2 + u) + b * (3 * u2 - 2 * u3) + tb * (u3 - u2);
  d = norm(a * (6 * u2 - 6 * u) + ta * (3 * u2 - 4 * u + 1) + b * (6 * u - 6 * u2) + tb * (3 * u2 - 2 * u));
}

// The point ds ahead of (or behind) the front axle, along the way this driver is going.
void Traffic::along(const Agent &a, float ds, vec3 &p, vec3 &d) const {
  float s = a.s + ds;
  int k = 0;
  if (s < 0) {
    int id = a.plan[0];
    for (int b : a.back) {
      if (b < 0) break;
      s += gMap.lane[b].len;
      id = b;
      if (s >= 0) break;
    }
    eval(id, std::max(s, 0.f), p, d);
    if (s < 0) p += d * s;
    return;
  }
  while (k < 3 && a.plan[k + 1] >= 0 && s > gMap.lane[a.plan[k]].len) s -= gMap.lane[a.plan[k++]].len;
  float L = gMap.lane[a.plan[k]].len;
  eval(a.plan[k], std::min(s, L), p, d);
  if (s > L) p += d * (s - L);
}

void Traffic::survey() {
  const int n = (int)gMap.lane.size();
  geo.assign(n, Geo());
  clash.assign(n, {});
  lo.assign(n, 0);
  hi.assign(n, 0);
  stops.assign(n, {});
  for (int i = 0; i < n; i++)
    if (!gMap.lane[i].link)
      for (int k : gMap.lane[i].next) geo[k].from = i;
  for (int i = 0; i < n; i++) {
    const Lane &l = gMap.lane[i];
    Geo &g = geo[i];
    const auto &p = l.p;
    const int m = (int)p.size();
    g.d = norm(p[m - 1] - p[0]);
    for (auto &q : p) {
      g.line &= len(cross(q - p[0], g.d)) < .012f;
      g.level &= fabsf(q.y - p[0].y) < .004f;
    }
    g.pr = l.spd;
    if (l.link) g.pr = gMap.lane[g.from].spd + (l.turn == 0 ? 1.f : l.turn == 1 ? .4f : l.turn == 2 ? -3.f : 0.f);
    g.t.resize(m);
    g.lim.assign(m, 99);
    auto e = [&](int k) { return norm(p[k + 1] - p[k]); };
    for (int k = 0; k < m; k++) g.t[k] = k == 0 ? e(0) : k == m - 1 ? e(m - 2) : norm(e(k - 1) + e(k));
    if (l.link) {
      const auto &a = gMap.lane[g.from].p, &b = gMap.lane[l.next[0]].p;
      g.t[0] = norm(a[a.size() - 1] - a[a.size() - 2]);
      g.t[m - 1] = norm(b[1] - b[0]);
    }
    if (g.line) continue;
    for (int k = 0; k < m; k++) {
      int a = std::max(0, k - 1), b = std::min(m - 1, k + 1);
      float bend = acosf(clampf(dot(norm(flat(g.t[a])), norm(flat(g.t[b]))), -1, 1)) / std::max(.1f, l.d[b] - l.d[a]);
      g.lim[k] = sqrtf(2.7f / std::max(bend, .001f));
      g.vmin = std::min(g.vmin, g.lim[k]);
    }
  }
  for (int i = 0; i < n; i++)
    if (const Lane &l = gMap.lane[i]; !l.link && gMap.road[l.road].kind == RK_BROADWAY)
      for (int j = 0; j < n; j++) {  // Broadway runs across the avenues at a flat angle, in places without a junction
        const Lane &m = gMap.lane[j];
        if (m.link || gMap.road[m.road].kind != RK_AVENUE || len(l.p[0] - m.p[0]) > l.len + m.len) continue;
        bool near_ = false;
        for (float s = 0; s <= l.len && !near_; s += 2) {
          vec3 p, d, q, e;
          eval(i, s, p, d);
          const float t = dot(p - m.p[0], geo[j].d);
          eval(j, clampf(t, 0, m.len), q, e);
          near_ = t > 0 && t < m.len && len(p - q) < 2;
        }
        if (!near_) continue;
        geo[i].shut = true;
      }
  for (int i = 0; i < n; i++)
    if (const Lane &l = gMap.lane[i]; !l.link) {  // turns that would hold others up: into a stretch too short to wait in, or into a lane nobody uses. And roads
                                                  // that lead into fewer lanes than they have, or nowhere, get fewer cars
      auto poor = [&](int k) {
        const Lane &q = gMap.lane[k], &o = gMap.lane[q.next[0]];
        return geo[q.next[0]].shut || (q.turn != 0 && o.len < 16);
      };
      bool any = false;
      for (int k : l.next) any |= !poor(k);
      if (any)
        for (int k : l.next) geo[k].shut = poor(k);
    }
  for (int i = 0; i < n; i++)
    if (const Lane &l = gMap.lane[i]; !l.link && !l.next.empty()) {
      const Road &rd = gMap.road[l.road];
      const int same = (int)((gMap.node[l.n0].p.x - gMap.node[rd.n0].p.x == 0 && gMap.node[l.n0].p.z == gMap.node[rd.n0].p.z ? rd.fwd : rd.back).size());
      std::vector<int> out;
      bool back = true;
      for (int e : gMap.node[l.n1].in)
        if (gMap.lane[e].road == l.road)
          for (int k : gMap.lane[e].next)
            if (!geo[k].shut) {
              back &= gMap.lane[k].turn == 2;
              if (std::find(out.begin(), out.end(), gMap.lane[k].next[0]) == out.end()) out.push_back(gMap.lane[k].next[0]);
            }
      geo[i].ease = back ? .25f : std::min(1.f, (float)out.size() / std::max(1, same));
    }
  for (int nd = 0; nd < (int)gMap.node.size(); nd++) {  // which paths across a junction come too close to each other, and where
    std::vector<int> ln;
    for (int a : gMap.node[nd].in)
      for (int k : gMap.lane[a].next)
        if (!geo[k].shut) ln.push_back(k);
    std::vector<std::vector<vec3>> pt(ln.size());
    const float st = .7f;
    for (size_t i = 0; i < ln.size(); i++)
      for (float s = 0; s <= gMap.lane[ln[i]].len; s += st) {
        vec3 p, d;
        eval(ln[i], s, p, d);
        pt[i].push_back(p);
      }
    for (size_t i = 0; i < ln.size(); i++)
      for (size_t j = 0; j < ln.size(); j++) {
        if (i == j || geo[ln[i]].from == geo[ln[j]].from) continue;
        Clash c{ln[j], INF, -INF, INF, -INF, false};
        for (size_t a = 0; a < pt[i].size(); a++)
          for (size_t b = 0; b < pt[j].size(); b++) {
            vec3 q = pt[i][a] - pt[j][b];
            if (q.x * q.x + q.z * q.z > 2.3f * 2.3f || fabsf(q.y) > 3) continue;
            c.a0 = std::min(c.a0, a * st);
            c.a1 = std::max(c.a1, a * st);
            c.b0 = std::min(c.b0, b * st);
            c.b1 = std::max(c.b1, b * st);
          }
        if (c.a0 < INF) {
          vec3 p, u, w;
          eval(ln[i], (c.a0 + c.a1) * .5f, p, u);
          eval(ln[j], (c.b0 + c.b1) * .5f, p, w);
          c.merge = dot(u, w) > .7f && c.a1 - c.a0 > 7 && c.b1 - c.b0 > 7;
          clash[ln[i]].push_back(c);
        }
      }
  }
  for (int i = 0; i < n; i++)
    if (gMap.lane[i].link && gMap.lane[i].turn != 0 &&
        !geo[i].shut) {  // where Broadway and an avenue have the green together nobody turns across the other one
      const int f = geo[i].from, rf = gMap.lane[f].road;
      bool cuts = false, other = false;
      for (const Clash &c : clash[i]) {
        const Lane &o = gMap.lane[c.o];
        const int ro = gMap.lane[geo[c.o].from].road;
        cuts |=
            !c.merge && o.turn == 0 && o.phase == gMap.lane[i].phase && ro != rf && (gMap.road[ro].kind == RK_BROADWAY) != (gMap.road[rf].kind == RK_BROADWAY);
      }
      for (int k : gMap.lane[f].next) other |= k != i && !geo[k].shut;
      geo[i].shut = (cuts || (gMap.lane[i].turn == 1 && gMap.lane[i].phase == 0 && len(gMap.node[gMap.lane[i].n0].p - vec3{264, 0, -912}) < 1)) &&
                    other;  // nor right out of the avenue at the rotary: those who cross there would hold up the lane for good
    }
  for (auto &c : clash) c.erase(std::remove_if(c.begin(), c.end(), [&](const Clash &q) { return geo[q.o].shut; }), c.end());
  for (auto &nd : gMap.node)
    for (int i : nd.in) {
      const Lane &l = gMap.lane[i];
      for (int j : nd.in)
        if (j != i)
          for (int k : gMap.lane[j].next)
            if (!geo[k].shut)
              for (float s = 0; s < gMap.lane[k].len; s += 1) {
                vec3 p, d, q, e;
                eval(k, s, p, d);
                eval(i, l.len, q, e);
                const float x = dot(p - q, e), z = fabsf(dot(p - q, vec3{-e.z, 0, e.x}));
                if (x < -1 && x > -9 && z < 1.9f) geo[i].early = std::max(geo[i].early, 1.2f - x);
              }
    }
}

void Traffic::init() {
  survey();
  const int nb = (int)gMap.block.size();
  std::vector<std::vector<Kit::Spot>> raw(nb);
  std::vector<std::vector<vec3>> shelter(nb);
  std::vector<std::vector<Kit::Item>> rack(nb);
  World::parallel(nb, [&](int i) {
    const Block &b = gMap.block[i];
    Kit::kerbSpots(b, raw[i]);
    for (auto &q : Kit::furnish(b, Kit::plan(b)).item)
      if (q.kind == PR_SHELTER)
        shelter[i].push_back(q.p);
      else if (q.kind == PR_BIKERACK)
        rack[i].push_back(q);
  });
  for (auto &v : shelter)
    for (vec3 p : v) {
      float s = 0;
      int l = gMap.nearest(p, &s, {0, 0, 0}, false, 12);
      if (l >= 0 && gMap.lane[l].right < 0 && s > 14 && s < gMap.lane[l].len - 8) stops[l].push_back(s);
    }
  // the cars that stand at the kerbs: always the same ones, chosen by the place
  for (int i = 0; i < nb; i++) {
    const Block &b = gMap.block[i];
    Rng q(b.id * 977 + 131);
    const int ds = districtAt({(b.x0 + b.x1) * .5f, 0, (b.z0 + b.z1) * .5f});
    const bool posh = ds == DS_MIDTOWN || (ds == DS_UPPER && b.i >= A6), west = ds == DS_HELLS || ds == DS_PIERS, show = ds == DS_THEATER;
    int wide = 0;
    for (auto &k : raw[i]) {
      Spot o;
      o.p = k.p;
      o.yaw = k.yaw;
      if (wide > 0) {
        wide--;
        continue;
      }
      const float full = k.want == 1 ? .8f : k.want == 2 ? .72f : k.want == 3 ? .78f : ds == DS_PIERS ? .6f : .86f;
      if (!q.chance(full)) {
        if (k.want == 0 && q.chance(.45f)) {
          o.kind = (int8_t)(q.chance(west ? .5f : .25f) ? VK_CHOPPER : q.chance(.5f) ? VK_SPORTBIKE : VK_SCOOTER);
          vec3 rt{-sinf(k.yaw), 0, cosf(k.yaw)};
          o.p += rt * .15f;
          o.yaw += .95f;
        }
      } else if (k.want == 1)
        o.kind = VK_CAB;
      else if (k.want == 2)
        o.kind = (int8_t)(q.chance(.6f) ? VK_TRUCK : VK_VAN);
      else {
        const float f = q.f();
        struct {
          int k;
          float w;
        } t[] = {{VK_SEDAN, .40f},
                 {VK_COMPACT, west ? .24f : .17f},
                 {VK_SUV, posh ? .18f : .13f},
                 {VK_VAN, k.want == 3 ? .04f : .11f},
                 {VK_CAB, .055f},
                 {VK_MUSCLE, west ? .055f : .03f},
                 {VK_SPORT, posh          ? .045f
                            : k.want == 3 ? .035f
                            : show        ? .016f
                                          : .006f},
                 {VK_LIMO, k.want == 3 ? 0
                           : show      ? .035f
                           : posh      ? .03f
                                       : .002f},
                 {VK_POLICE, .008f}};
        float sum = 0, at = 0;
        for (auto &e : t) sum += e.w;
        o.kind = VK_SEDAN;
        for (auto &e : t) {
          at += e.w / sum;
          if (f < at) {
            o.kind = (int8_t)e.k;
            break;
          }
        }
      }
      if (o.kind == VK_LIMO && !spot.empty()) {
        Spot &z = spot.back();
        if (len(z.p - o.p) < 8 && z.kind >= 0)
          o.kind = VK_SEDAN;
        else
          wide = 1;
      }
      if (o.kind == VK_SEDAN && k.want == 0) o.p += vec3{-sinf(k.yaw), 0, cosf(k.yaw)} * q.r(-.12f, .10f);
      o.p += yawDir(k.yaw) * q.r(-.25f, .25f);
      if (k.want != 3) o.yaw += q.r(-.012f, .012f);
      o.locked = q.chance(posh ? .5f : .34f);
      spot.push_back(o);
    }
    for (auto &k : rack[i])
      for (int e = 0; e < 2; e++)
        if (q.chance(.6f)) {
          Spot o;
          vec3 f = yawDir(k.yaw);
          o.p = k.p + f * (e ? .75f : -.75f);
          o.yaw = k.yaw + PI / 2 + q.r(-.15f, .15f);
          o.kind = (int8_t)(q.chance(.8f) ? VK_BMX : VK_SCOOTER);
          spot.push_back(o);
        }
  }
  Rng keep = cars.r;
  cars.r = Rng(5150);
  for (auto &o : spot)
    if (o.kind >= 0) o.col = cars.paintFor(o.kind);
  cars.r = keep;
  spotBin.assign(64 * 64, {});
  for (int i = 0; i < (int)spot.size(); i++)
    if (spot[i].kind >= 0) spotBin[((int)floorf(spot[i].p.x / 40) & 63) * 64 + ((int)floorf(spot[i].p.z / 40) & 63)].push_back(i);
  ag.assign(AG, Agent());
  cell.assign(1024, -1);
  rec.assign(FAR_N, {});
  recT.assign(FAR_N, -1e9f);
  ready = true;
}
