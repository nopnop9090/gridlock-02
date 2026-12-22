// GRIDLOCK '02 - traffic: how they drive
#include "traffic/driving.h"

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "core/random.h"
#include "render/view.h"
#include "map/roads.h"
#include "world/solids.h"
#include "world/world.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "traffic/traffic.h"

// ---- how they drive ---------------------------------------------------------
// think() looks at the road ahead and asks for an acceleration, move() carries it out, ponder() takes the slower decisions: lanes, stops, horns.

static const float HANDS[VK_N] = {1, 1, 1.12f, 1, 1, 1, .8f, 1, .95f, .82f, .72f, 1.25f, 1.15f, 1.15f, 1.15f};  // how briskly each kind takes a bend

int Traffic::pick(const Agent &a, int id) {  // the way across the next junction
  const auto &nx = gMap.lane[id].next;
  if (nx.empty()) return -1;
  if (nx.size() == 1) return nx[0];
  const bool long_ = a.kind == VK_BUS || a.kind == VK_LIMO;
  float w[24], sum = 0;
  const int n = std::min(24, (int)nx.size());
  for (int i = 0; i < n; i++) {
    const Lane &k = gMap.lane[nx[i]];
    const int out = k.next[0];
    const Lane &l = gMap.lane[out];
    float q = k.turn == 0 ? 1.f : k.turn == 2 ? .004f : .42f;
    if (long_ && k.turn != 0) q *= .02f;
    if (a.kind == VK_TRUCK && k.turn != 0) q *= .4f;
    if (gMap.road[l.road].kind == RK_STREET && k.turn != 0 && a.kind == VK_BUS) q *= .1f;
    q *= .25f + std::min(1.f, density(out) * 22);
    const float full = (hi[out] - lo[out]) * 8.f / l.len;
    q *= full > .8f ? .06f : full > .55f ? .45f : 1;
    if (a.panic > 0) q *= dot(norm(flat(l.p.back() - l.p[0])), norm(flat(l.p[0] - a.fear))) > .3f ? 1.f : .1f;
    if (l.next.empty()) q *= .01f;
    q *= geo[out].ease;
    if (k.turn == 0 && gMap.road[l.road].kind != gMap.road[gMap.lane[id].road].kind) q *= .2f;
    if (geo[nx[i]].shut || geo[out].shut) q = 1e-9f;
    w[i] = q;
    sum += q;
  }
  float f = r.f() * sum;
  for (int i = 0; i < n; i++)
    if ((f -= w[i]) < 0) return nx[i];
  return nx[0];
}

void Traffic::extend(Agent &a, int from) {
  for (int k = from + 1; k < 4; k++)
    a.plan[k] = a.plan[k - 1] < 0 ? -1 : gMap.lane[a.plan[k - 1]].link ? gMap.lane[a.plan[k - 1]].next[0] : pick(a, a.plan[k - 1]);
}

// Whatever lies near the next `reach` metres of the way.
void Traffic::gather_(const Agent &a, float reach) {
  cand.clear();
  const vec3 m = pp[pn / 2];
  const float R = reach * .5f + 9;
  const int x0 = (int)floorf((m.x - R) / 20), x1 = (int)floorf((m.x + R) / 20), z0 = (int)floorf((m.z - R) / 20), z1 = (int)floorf((m.z + R) / 20);
  for (int x = x0; x <= x1; x++)
    for (int z = z0; z <= z1; z++)
      for (int i = cell[(x & 31) * 32 + (z & 31)]; i >= 0; i = ob[i].next) {
        const Ob &o = ob[i];
        if (o.who < 1000 && ag[o.who].gen == a.gen) continue;
        vec3 d = o.p - m;
        if (d.x * d.x + d.z * d.z < (R + o.hx) * (R + o.hx) && fabsf(d.y) < 9) cand.push_back(i);
      }
}

static inline float slope(const Traffic::Agent &a) {
  return lerp(.85f, .36f, smooth(2.5f, 7, a.v));
}  // metres to the side per metre ahead a driver is prepared to steer

// How far the way is clear if the driver moves over to `lat`, measured from the front bumper.
Traffic::Hit Traffic::probe(const Agent &a, float lat, float margin) {
  const VehSpec &sp = VEH[a.kind];
  const float nose = sp.half.x - sp.axF, hw = sp.half.z, lag = (sp.axF - sp.axR) * .8f, turn = fabsf(lat - a.lat) < .05f ? 99.f : slope(a) / fabsf(lat - a.lat),
              rate = (sp.cls == VC_CAR ? 2.f : 3.f) / std::max(a.v, .5f);
  Hit h;
  auto side = [&](float x) {
    return a.lat + (lat - a.lat) * std::max(0.f, std::min(1 - expf(-rate * (x - a.v * .18f)), (x - .3f) * turn));
  };  // side: where move() will have brought the car after x metres
  for (int i : cand) {
    const Ob &o = ob[i];
    const bool walks = o.who >= 2000;
    const int n = walks ? 2 : std::max(1, std::min(5, (int)(o.hx / o.hz + .6f)));
    const float big = o.hx + hw + fabsf(lat) + 3.5f;
    bool close = false;
    for (int j = 0; j < pn && !close; j++) {
      const float x = o.p.x - pp[j].x, z = o.p.z - pp[j].z;
      close = x * x + z * z < big * big;
    }
    if (!close) continue;
    const vec3 rt{-o.f.z, 0, o.f.x};
    for (int k = 0; k < n + (n > 1 ? 4 : 0); k++) {  // a box as a row of circles and its four corners
      const bool tip = k >= n;
      const float r = tip ? .06f : o.hz, R = r + hw + (walks ? margin + .22f : margin);
      vec3 c = walks    ? o.p + o.v * (k * .8f)
               : tip    ? o.p + o.f * ((k & 1 ? 1.f : -1.f) * (o.hx - r)) + rt * ((k - n < 2 ? 1.f : -1.f) * (o.hz - r))
               : n == 1 ? o.p
                        : o.p + o.f * ((o.hx - o.hz) * (2.f * k / (n - 1) - 1));
      int b = 0;
      float bd = INF;
      for (int j = 0; j < pn; j++) {
        float x = c.x - pp[j].x, z = c.z - pp[j].z, d = x * x + z * z;
        if (d < bd) bd = d, b = j;
      }
      vec3 e = c - pp[b];
      if (fabsf(e.y) > 2.6f) continue;
      const float x = b * px_[1] + dot(e, pd[b]);
      if (x < nose - .4f || (b == pn - 1 && x > b * px_[1] + 1.5f)) continue;
      const float z = -e.x * pd[b].z + e.z * pd[b].x, dev = std::min(fabsf(z - side(x)), fabsf(z - side(x - lag)));
      if (dev > R) continue;
      const float q = sat((dev - hw) / r), d = x - r * sqrtf(1 - q * q) - nose;
      if (d < h.d) h = {d, dot(o.v, pd[b]), o.who};
    }
  }
  return h;
}

// Is somebody right next to this car on the side it wants to move to?
bool Traffic::beside(const Agent &a, float lat) {
  const VehSpec &sp = VEH[a.kind];
  const float way = lat > a.lat ? 1.f : -1.f, nose = sp.half.x + .5f, reach = sp.half.z + std::min(.9f, fabsf(lat - a.lat)) + .12f;
  const vec3 rt = vec3{-a.dir.z, 0, a.dir.x} * way;
  for (int i : cand) {
    const Ob &o = ob[i];
    const vec3 d = o.p - a.p;
    if (fabsf(d.y) > 2.5f) continue;
    const float cx = fabsf(dot(o.f, a.dir)), cz = fabsf(dot(o.f, rt)), x = dot(d, a.dir), z = dot(d, rt);
    if (z > 0 && z - (o.hz * cx + o.hx * cz) < reach && fabsf(x) < nose + o.hx * cx + o.hz * cz) return true;
  }
  return false;
}

// Room in front of the bumper (way 1) or behind the car (way -1), straight along the body.
float Traffic::space(const Agent &a, int me, float way, int *who) const {
  const VehSpec &sp = VEH[a.kind];
  const vec3 f = a.dir * way, rt{-f.z, 0, f.x};
  float room = 20;
  for (auto &o : ob) {
    if (o.who == me || o.who == 1000 + a.car) continue;
    const vec3 d = o.p - a.p;
    const float x = dot(d, f), cx = fabsf(dot(o.f, f)), cz = fabsf(dot(o.f, rt));
    if (x < 0 || fabsf(d.y) > 3 || fabsf(dot(d, rt)) > sp.half.z + .25f + o.hx * cz + o.hz * cx) continue;
    const float free_ = x - sp.half.x - (o.hx * cx + o.hz * cz) + std::min(0.f, dot(o.v, f)) * 1.5f;
    if (free_ < room) {
      room = free_;
      if (who) *who = o.who;
    }
  }
  return room;
}

static inline float eta(float d, float v, float A) { return (sqrtf(v * v + 2 * A * std::max(0.f, d)) - v) / A; }  // seconds for d metres, speeding up

static inline float halt(float d, float v) {
  return d < .12f ? (v > .05f ? -5.f : 0) : v * v / (2 * d) < 1.1f && d > v * 1.1f + 1 ? 99.f : std::max(-8.f, follow(d + 1, 0, v, 2, .55f, 1));
}  // to come to rest d ahead

// The junction in front: lights, room beyond it and whose turn it is. Returns the acceleration it allows; hold is set when something other than a light is the
// reason to wait.
float Traffic::junction(Agent &a, float &hold) {
  const int now_ = a.plan[0];
  const Lane &l = gMap.lane[now_];
  const VehSpec &sp = VEH[a.kind];
  const float nose = sp.half.x - sp.axF, body = sp.half.x * 2, v = a.v, end = l.len - a.s;
  const int lk = l.link ? now_ : a.plan[1];
  if (lk < 0) return halt(end - nose - 1, v);
  const float base = l.link ? -a.s : end, line = end - nose - a.off - (l.link ? 0 : geo[now_].early);
  const bool before = !l.link && end - nose > .15f;
  if (!l.link && line > v * v * .25f + v * 1.5f + 9) return 99;
  const Lane &q = gMap.lane[lk];
  float best = 99;
  const bool out = a.panic > 0 || a.lights & VL_SIREN || a.clear > 0;
  const Junction &j = gMap.node[q.n0];
  const Signal sg = gMap.light(q.n0, q.phase, clock_);
  const float hard = v * v / (2 * std::max(line, .1f));
  a.why = 0;
  auto stop = [&](bool light, char why = 'l') {
    a.why = why;
    best = std::min(best, halt(std::max(line, -.2f), v));
    if (!light) hold = std::min(hold, std::max(line, 0.f));
    a.run = false;
  };  // hard: braking it takes to stop at the line
  if (before) {
    if (a.give > 0 && !out && hard < 6) {
      stop(false, 's');
      return best;
    }
    if (j.signal && !out) {
      if (sg == SG_RED && (!a.run || hard < 5)) {
        stop(true);
        return best;
      }
      if (sg == SG_YELLOW && (!a.run || v < 3)) {
        if (hard < 3.8f - a.rude * .8f || (hard < 6 && line > v * 2.7f)) {
          stop(true);
          return best;
        }
        a.run = true;
      }
      if (sg == SG_GREEN) a.run = false;
    }
    // room on the far side? Most drivers keep the crossing clear
    const int ex = q.next[0];
    float room = INF, vl = 0;
    if (lo[ex] < hi[ex]) {
      const Agent &o = ag[ord[lo[ex]]];
      room = o.s - rearOf(o);
      vl = o.v;
    }
    if (room < 34) {
      float need = body + 1.2f;
      for (int e : gMap.node[q.n0].in)
        for (int k : gMap.lane[e].next)
          if (gMap.lane[k].next[0] == ex)
            for (int i = lo[k]; i < hi[k]; i++) need += VEH[ag[ord[i]].kind].half.x * 2 + 1.8f;
      if (room + vl * 2.2f < need && !(a.rude > .93f && room + body * .7f > need && a.wait < 9) && hard < 6) {
        stop(false, 'x');
        return best;
      }
    }
  }
  const bool minor = !j.signal && !l.link;
  bool cross_ = false;
  for (const Clash &c : clash[lk]) {  // everybody whose path crosses this one
    const Lane &o = gMap.lane[c.o];
    const float zone = base + c.a0 - nose;
    if (zone < -.4f) continue;
    const float past = zone + (c.a1 - c.a0) + body;
    bool yield_ = false, wait_ = false;
    cross_ |= geo[c.o].pr > geo[lk].pr - .5f;
    for (int i = lo[c.o]; i < hi[c.o]; i++) {
      const Agent &x = ag[ord[i]];
      if (x.s - rearOf(x) > c.b1 || x.gen == a.gen || (x.v < .1f && x.wait > 1.5f && x.foe >= 0 && x.foe < 1000 && &ag[x.foe] == &a)) continue;
      const bool in = x.s + noseOf(x) > c.b0 - .3f;
      if (!in && gMap.lane[c.o].link && x.v < .1f && x.wait > 1.5f && x.foe >= 2000 && j.signal && sg == SG_GREEN && gMap.lane[c.o].phase != q.phase)
        continue;  // caught by people at the edge of the junction: let him stand, he is in nobody's way yet
      if (c.merge && in) {
        const float gap = base + c.a0 + (x.s - c.b0) * (c.a1 - c.a0) / (c.b1 - c.b0) - rearOf(x) - nose;
        if (gap > -.5f) {
          best = std::min(best, follow(gap, x.v, v, a.A, a.head, a.s0));
          hold = std::min(hold, gap);
          continue;
        }
      }
      if (x.v > 2 && !c.merge && (x.foe < 0 || x.cd[0] > 6) && eta(c.b1 + rearOf(x) - x.s, x.v, .5f) + .7f < eta(std::max(0.f, zone), v, 3))
        continue;  // the paths run together for a while: fall in behind him. Or he will be gone before this one gets there
      if (in || before || (x.ticket < a.ticket && !(a.wait > 3 && x.v < .1f && x.wait > 3))) wait_ = true;
    }
    // those still on their way to it: the better road goes first, but who has waited longer gains right of way over those who can still stop
    const int from = geo[c.o].from;
    if (before && !wait_ && a.wait < 2.5f && hard < 2.4f && lo[from] < hi[from]) {
      const Agent &x = ag[ord[hi[from] - 1]];
      wait_ = x.wait > 5 && x.v < .5f && x.plan[1] == c.o && gMap.lane[from].len - x.s < 5;
    }  // lets somebody in who has waited long enough
    if (!wait_ && !(j.signal && gMap.light(q.n0, o.phase, clock_) == SG_RED)) {
      const float mine = geo[lk].pr + std::min(a.wait, 7.f) * .5f, me = std::max(eta(past, v, 2), past / geo[lk].vmin), len_ = gMap.lane[from].len;
      for (int i = hi[from] - 1; i >= lo[from]; i--) {
        const Agent &x = ag[ord[i]];
        const float d = len_ - x.s - noseOf(x) + c.b0;
        if (d > 60) break;
        if (x.v < .5f && x.wait > 1.5f) break;
        if (x.plan[1] != c.o) continue;
        const float his = geo[c.o].pr + std::min(x.wait, 7.f) * .5f, brake = x.v * x.v / (2 * std::max(.5f, d - c.b0 - 1));
        if (brake < 3 && (his < mine - .2f || (his < mine + .2f && d > base - nose + c.a0))) continue;
        const float t = eta(d, x.v, 1.5f);
        if (t < me + std::max(-1.f, .9f - a.wait * .12f)) {
          yield_ = true;
          break;
        }
      }
    }
    if (!wait_ && !yield_) continue;
    if (before && hard < 6 && (wait_ || !j.signal || q.turn != -1)) {
      stop(false, wait_ ? 'c' : 'y');
      return best;
    }
    a.why = wait_ ? 'c' : 'y';
    const float d = std::max(0.f, zone - .5f);
    best = std::min(best, halt(d, v));
    hold = std::min(hold, d);
  }
  if (minor && cross_ && before) {
    const float t = 3.4f;
    if (v > t && line < (v * v - t * t) / 4.4f) best = std::min(best, -2.2f);
  }  // nobody rushes into a crossing without lights
  return best;
}

void Traffic::think(int i) {
  Agent &a = ag[i];
  const VehSpec &sp = VEH[a.kind];
  const Lane &l = gMap.lane[a.plan[0]];
  const Geo &g = geo[a.plan[0]];
  const float nose = sp.half.x - sp.axF, v = a.v, end = l.len - a.s;
  const bool two = sp.cls != VC_CAR;
  const float reach = clampf(v * v * .2f + v * 1.1f + 8, 10, 50), st = 2.3f;
  pn = 0;
  px_[1] = st;
  for (float d = 0; d < reach + nose && pn < 25; d += st) along(a, d, pp[pn], pd[pn]), pn++;
  gather_(a, reach);
  // the speed this stretch allows
  float top = l.spd * a.pace;
  const float hands = HANDS[a.kind], bend = 1.9f + a.rude;
  if (a.panic > 0) top = std::max(top * 1.5f, 14.f);
  if (a.way > 0 && a.clear <= 0) top *= .30f;
  if (a.limp) top = std::min(top, 5.f);
  if (gEnv.wet > .4f) top *= .88f;
  if (!g.line)
    for (size_t k = 0; k < l.d.size(); k++)
      if (float d = l.d[k] - a.s; d > -2.5f && d < 40) top = std::min(top, sqrtf(g.lim[k] * g.lim[k] * hands * hands + 2 * bend * std::max(0.f, d)));
  float at = end;
  for (int k = 1; k < 4 && a.plan[k] >= 0 && at < 46; k++) {
    if (const Geo &q = geo[a.plan[k]]; !q.line)
      top = std::min(top, sqrtf(q.vmin * q.vmin * hands * hands + 2 * bend * std::max(0.f, at)));
    else if (gMap.lane[a.plan[k]].spd < l.spd)
      top = std::min(top, sqrtf(powf(gMap.lane[a.plan[k]].spd * a.pace, 2) + 2 * bend * std::max(0.f, at)));
    at += gMap.lane[a.plan[k]].len;
  }
  float want = v <= top ? a.A * (1 - powf(v / std::max(.5f, top), 4)) : -std::min(3.f, (v - top) * 1.4f), head = a.panic > 0 ? .5f : a.head;
  int foe = -1;
  float hold = INF, gap = INF, vl = 0;
  // the car ahead on this lane and the next ones
  {
    float off = 0;
    const float hw = sp.half.z;
    int k = 0, e = (int)(std::find(ord.begin() + lo[a.plan[0]], ord.begin() + hi[a.plan[0]], i) - ord.begin()) + 1;
    for (; k < 4 && a.plan[k] >= 0 && off - a.s < 90; k++) {
      const int id = a.plan[k];
      if (k) e = lo[id];
      bool found = false;
      for (; e < hi[id]; e++) {
        const Agent &o = ag[ord[e]];
        if (&o == &a) continue;
        const float side = hw + VEH[o.kind].half.z + .12f;
        if (fabsf(o.lat - a.lat) > side && fabsf(o.latT - a.latT) > side) continue;
        const float d = off + o.s - rearOf(o) - a.s - nose;
        if (d < -1) continue;
        gap = d;
        vl = o.v;
        foe = ord[e];
        found = true;
        break;
      }
      if (found) break;
      off += gMap.lane[id].len;
    }
  }
  if (gap < INF) want = std::min(want, follow(gap, vl, v, a.A, head, a.s0 + (vl < .1f && ag[foe].halt != H_NONE && !two ? 5.6f - a.s0 : 0)));
  a.cd[0] = gap;
  for (const Ask &q : asks)
    if (q.lane == a.plan[0] && q.who != i && v < 6) {
      const float d = q.s - a.s - nose;
      if (d > -.6f && d < 16) want = std::min(want, follow(d + 1.2f, 0, v, a.A, .8f, 1.4f));
    }  // somebody is stuck and wants in: let him
  for (int id : g.over)
    for (int e = lo[id]; e < hi[id]; e++) {  // another road runs across this one at a flat angle: who is ahead goes first
      const Agent &o = ag[ord[e]];
      const vec3 q = o.F - a.F, rt{-a.dir.z, 0, a.dir.x};
      const float x = dot(q, a.dir), z = dot(q, rt);
      if (x < 0 || x > 40 || fabsf(z) > sp.half.z + VEH[o.kind].half.z + 1 + std::max(0.f, x - 6) * .12f || z * dot(o.dir, rt) > 0) continue;
      const float d = x - rearOf(o) - nose;
      want = std::min(want, d < .8f ? v > .6f * o.v ? -2.5f : 0 : follow(d, o.v, v, a.A, head, a.s0));
    }
  // anything else in the way: people, wrecks, the player, somebody's tail across the lane
  const float slim = clampf(.36f - a.wait * .04f, 0, .2f);
  Hit h = probe(a, a.latT, slim);
  const float need = v * v / 7 + 5;
  if (h.d < std::min(need + 9, 26.f) && h.who != foe && (h.who >= 1000 || ag[h.who].halt || two || a.wait > 4)) {  // go round it?
    const Road &rd = gMap.road[l.road];
    const auto &of = rd.fwd.size() > (size_t)l.idx ? rd.fwd : rd.back;
    const float mid_ = l.link || (size_t)l.idx >= of.size() ? 0 : of[l.idx], curb = rd.hw - (rd.kind == RK_BRIDGE || l.spd > 16 ? .5f : 2.35f),
                right = l.right >= 0 ? 2.1f : std::max(0.f, curb - mid_ - sp.half.z),
                left = l.left >= 0       ? 2.1f
                       : rd.back.empty() ? std::max(0.f, curb + mid_ - sp.half.z)
                                         : std::max(0.f, mid_ - sp.half.z - .2f);
    float bestD = h.d + 5, bl = a.latT;
    const float wide = std::max(1.75f, sp.half.z + .9f);
    for (float q : {.55f, -.55f, 1.05f, -1.05f, wide, -wide}) {
      if (q > right || -q > left || (!two && a.wait < 1.2f && v > 1 && fabsf(q) > 1.3f)) continue;
      Hit e = probe(a, q, a.wait > 8 ? .08f : .16f);
      if (e.d > bestD + fabsf(q) * 2) bestD = e.d, bl = q, h = e;
    }
    if (!rd.back.empty() && l.left < 0 && a.wait > 6 && !l.link && end > 24 && l.phase >= 0) {
      const float q = -2 * mid_;
      Hit e = probe(a, q, .2f);
      if (e.d > bestD + 14) bestD = e.d, bl = q, h = e;
    }
    if (!beside(a, bl)) a.latT = bl;
    a.mindT = std::min(a.mindT, 0.f);
  } else if (a.latT != 0 && a.halt == H_NONE && a.way <= 0 && a.mindT <= 0 && h.d > 9 && probe(a, 0, .2f).d > std::min(need + 9, 26.f))
    a.latT = 0;
  a.shut = fabsf(a.latT - a.lat) > .12f && beside(a, a.latT);
  // (in front of something that will not move, room enough to steer round it is kept)
  if (h.d < INF) {
    const bool person = h.who >= 2000;
    const float s0 = h.who >= 1000 ? fabsf(h.v) < .3f && !two ? a.age - a.lastBack < 15 ? swing(a) : 5.2f : person ? 1.5f : 1.f : a.s0 * .6f;
    float f = follow(h.d, std::max(0.f, h.v), v, a.A, person ? .5f : head * .8f, s0);
    if (f < want) want = f;
    if (h.d < gap - .5f) {
      gap = h.d;
      vl = h.v;
      foe = h.who;
    }
  }
  a.cd[2] = h.d;
  {
    const int k = l.link ? 1 : 2, lk = a.plan[k + 1];
    float d = end - nose - a.off - (a.plan[k] >= 0 ? geo[a.plan[k]].early : 0);
    for (int e = 1; e <= k; e++) d += a.plan[e] >= 0 ? gMap.lane[a.plan[e]].len : 0;
    if (lk >= 0 && a.panic <= 0 && gMap.lane[lk].link && d < v * v * .25f + v * 1.5f + 9 &&
        gMap.light(gMap.lane[lk].n0, gMap.lane[lk].phase, clock_) != SG_GREEN)
      want = std::min(want, halt(d, v));
  }  // the light after the next one, when it is close behind it
  const float jn = junction(a, hold);
  a.cd[1] = hold;
  bool light = false;
  if (jn < 90) {
    light = hold >= INF;
    want = std::min(want, jn);
  }
  if (a.halt != H_NONE && a.haltLane == a.plan[0]) {
    const float d = a.haltS - a.s;
    if (d > -2) want = std::min(want, halt(std::max(d, 0.f), v));
  }
  if (a.way > 0 && v < 2.2f && gap > 7) want = std::max(want, .3f);
  // standing still: do not creep, and know why
  if (v < .02f && want < .25f) want = std::min(want, 0.f);
  if (v < .05f && gap < a.s0 + .8f && vl < .4f && fabsf(a.latT - a.lat) < .3f) want = std::min(want, 0.f);
  const bool queue = foe >= 0 && foe < 1000 && gap < 12 && ag[foe].quiet > 0;
  a.quiet = light || queue ? .6f : a.halt != H_NONE && a.haltLane == a.plan[0] && a.haltS - a.s < 1 ? .6f : a.quiet;
  a.foe = gap < 14 ? foe : -1;
  a.want = want;
}

void Traffic::move(int i, float dt) {
  Agent &a = ag[i];
  const VehSpec &sp = VEH[a.kind];
  const Lane *l = &gMap.lane[a.plan[0]];
  a.age += dt;
  a.quiet -= dt;
  a.panic = std::max(0.f, a.panic - dt);
  a.way = std::max(0.f, a.way - dt);
  a.clear = std::max(0.f, a.clear - dt);
  a.give = std::max(0.f, a.give - dt);
  a.honk -= dt;
  a.sigT = std::max(0.f, a.sigT - dt);
  a.mindT -= dt;
  if (a.v < .4f && a.quiet <= 0)
    a.wait += dt;
  else if (a.v > 1.5f)
    a.wait = std::max(0.f, a.wait - dt * 6);
  a.slow = a.v < 1.5f ? a.slow + dt : std::max(0.f, a.slow - dt * (a.v > 5 ? 9 : 2));
  if (a.back_ > 0) {  // a few steps straight back, to get out from behind something
    const float go = std::min(a.back_, 1.3f * dt), k = a.s;
    a.back_ -= go;
    a.v = a.acc = 0;
    a.F = a.F - a.dir * go;
    a.T = a.T - a.dir * go;
    a.p = a.p - a.dir * go;
    vec3 p, d;
    eval(a.plan[0], k, p, d);
    if (k < .15f && a.back[0] >= 0) {
      for (int q = 3; q > 0; q--) a.plan[q] = a.plan[q - 1];
      a.plan[0] = a.back[0];
      a.back[0] = a.back[1];
      a.back[1] = -1;
      a.s = gMap.lane[a.plan[0]].len + k - go;
      return;
    }
    a.s = std::max(.1f, k + dot(a.F - p, d));
    eval(a.plan[0], a.s, p, d);
    a.lat = dot(a.F - p, vec3{-d.z, 0, d.x});
    a.latV = 0;
    a.odo -= go;
    a.lights = (a.lights & ~VL_BRAKE) | VL_REVERSE;
    return;
  }
  const float d = a.want - a.acc;
  a.acc += clampf(d, -(a.want < -4 ? 90.f : 26.f) * dt, (a.v < .1f ? 9.f : 14.f) * dt);
  a.v = std::max(0.f, a.v + a.acc * dt);
  if (a.v < .10f && a.want <= 0) a.v = 0, a.acc = std::max(a.acc, 0.f);
  {
    float k = 0;
    if (!geo[a.plan[0]].line && a.v > 0) {
      vec3 p, d, e;
      eval(a.plan[0], std::max(0.f, a.s - .3f), p, d);
      eval(a.plan[0], std::min(l->len, a.s + .3f), p, e);
      k = -cross(d, e).y / .6f;
    }
    a.s += a.v * dt / clampf(1 - a.lat * k, .45f, 9);
  }
  a.odo += a.v * dt;
  while (a.s > l->len) {  // on to the next piece of road
    if (a.plan[1] < 0) {
      drop(a);
      return;
    }
    a.s -= l->len;
    a.back[1] = a.back[0];
    a.back[0] = a.plan[0];
    for (int k = 0; k < 3; k++) a.plan[k] = a.plan[k + 1];
    a.plan[3] = -1;
    const bool link = gMap.lane[a.plan[0]].link;
    if (link)
      a.ticket = ++tickets;
    else {
      a.run = false;
      extend(a, 0);
    }
    extend(a, link ? 1 : 2);
    l = &gMap.lane[a.plan[0]];
    if (a.haltLane == a.back[0]) a.halt = H_NONE, a.haltLane = -1, a.latT = 0;
  }
  if (a.halt != H_NONE && a.haltLane == a.plan[0]) {
    if (a.haltS - a.s < 14) a.latT = a.haltLat;
    if (a.v < .05f && a.haltS - a.s < 1.2f && (a.haltT -= dt) <= 0) a.halt = H_NONE, a.haltLane = -1, a.latT = 0, a.sig = VL_LEFT, a.sigT = 2.5f;
  }
  float to = a.latT;
  if (l->link && !geo[a.plan[0]].line && sp.cls != VC_CAR) to = clampf(to, -.8f, .8f);
  if (l->link && l->turn != 0 && l->turn != 2 && sp.axF - sp.axR > 4) to = -(float)l->turn * std::min(1.6f, (sp.axF - sp.axR - 3) * .5f);
  const float side = std::min(2.2f, slope(a) * a.v), lv = a.shut ? 0 : clampf((to - a.lat) * (sp.cls == VC_CAR ? 2.f : 3.f), -side, side);
  a.latV += (lv - a.latV) * std::min(1.f, 5.5f * dt);
  a.latV = clampf(a.latV, -side, side);
  a.lat += a.latV * dt;
  vec3 t, e, b;
  along(a, 0, a.F, t);
  a.F += vec3{-t.z, 0, t.x} * a.lat;
  const float wb = sp.axF - sp.axR;
  if (!geo[a.plan[0]].level || (a.back[0] >= 0 && !geo[a.back[0]].level)) {
    along(a, -wb, b, e);
    a.T.y = b.y;
  } else
    a.T.y = a.F.y;
  vec3 q = a.F - a.T;
  const float h = std::max(.1f, len(flat(q))), r_ = wb / sqrtf(1 + (q.y / h) * (q.y / h));
  q = vec3{q.x / h * r_, q.y, q.z / h * r_};
  a.T = {a.F.x - q.x, a.T.y, a.F.z - q.z};
  const vec3 was = a.dir;
  a.dir = norm(q);
  a.p = a.T - a.dir * sp.axR;
  const float turn = dt > 0 ? -cross(was, a.dir).y / dt : 0,
              aim = clampf(wrapPi(atan2f(t.z, t.x) + (a.v > .3f ? atan2f(a.latV, a.v) : 0) - atan2f(a.dir.z, a.dir.x)), -sp.steer, sp.steer);
  a.steer = damp(a.steer, a.v > .05f ? aim : a.steer, 14, dt);
  const float dive = clampf(a.acc * .0052f, -.024f, .014f);
  a.diveV += ((dive - a.dive) * 110 - a.diveV * 9) * dt;
  a.dive += a.diveV * dt;
  a.roll = damp(a.roll, clampf(-turn * a.v * .011f, -.035f, .035f), 6, dt);
  if (dt > .05f) a.dive = dive, a.diveV = 0;
  // lamps
  const int nx = l->link ? a.plan[0] : l->len - a.s < 34 ? a.plan[1] : -1;
  int s = a.sigT > 0 ? a.sig : 0;
  if (nx >= 0 && a.rude < .9f) {
    const int tn = gMap.lane[nx].turn;
    s |= tn == 0 ? 0 : tn == 1 ? VL_RIGHT : VL_LEFT;
  }
  if (a.halt == H_BUS)
    s = VL_RIGHT;
  else if (a.halt != H_NONE && a.haltS - a.s < 16 && a.haltLane == a.plan[0])
    s = VL_LEFT | VL_RIGHT;
  if (a.limp) s = VL_LEFT | VL_RIGHT;
  if (sp.cls == VC_BICYCLE) s = 0;
  a.late = a.late ? a.acc < -.25f || a.v < .25f : a.acc < -.9f || a.v < .02f;
  const bool dark = gEnv.lamps() || gEnv.rain > .3f || sp.cls == VC_MOTO;
  a.lights = s | (a.late && sp.cls != VC_BICYCLE ? VL_BRAKE : 0) | (dark && sp.cls != VC_BICYCLE ? VL_HEAD : 0) | (a.vacant ? VL_TAXI : 0) |
             (a.honk > 0 ? VL_HORN : 0);
}

// Hands the agent's state to its vehicle.
void Traffic::sync(int i, float dt) {
  Agent &a = ag[i];
  if (!a.on || a.car < 0) return;
  Vehicle &c = cars.v[a.car];
  const VehSpec &sp = VEH[a.kind];
  vec3 F = a.F, T = a.T;
  if (!geo[a.plan[0]].level)
    for (vec3 *q : {&F, &T}) {
      Ground g = W.ground(q->x, q->z, q->y + .5f);
      if (fabsf(g.y - q->y) < .4f) q->y = g.y;
    }
  const vec3 f = norm(F - T);
  c.p = T - f * sp.axR;
  quat q = qbasis(f, {0, 1, 0});
  if (sp.cls == VC_CAR) q = qmul(q, qmul(qaxis({0, 0, 1}, a.dive), qaxis({1, 0, 0}, a.roll)));
  c.q = q;
  const float go = a.back_ > 0 ? -1.3f : a.v;
  c.v = f * go;
  c.w = {0, 0, 0};
  c.steer = a.steer;
  c.in = VehCtl();
  c.lane = a.plan[0];
  c.laneS = a.s - sp.axF;
  c.lights = a.lights;
  c.driver = a.halt == H_GOODS && a.v < .1f && a.haltT > 4 ? (int)DR_NONE : (int)a.drv;
  c.thr = a.acc > .3f ? sat(a.acc / a.A) : 0;
  c.idle = 0;
  const float tr = suspTravel(a.kind);
  for (int w = 0; w < 4; w++) {
    const float x = w < 2 ? sp.axF : sp.axR, z = w & 1 ? sp.track : -sp.track;
    c.susp[w] = sp.cls == VC_CAR ? clampf(SUSP_REST + (z * a.roll - x * a.dive) / tr, 0, 1) : SUSP_REST;
    c.spin[w] = fmodf(c.spin[w] + go / sp.wheelR * dt, TAU * 40);
    c.wv[w] = go / sp.wheelR;
    c.slip[w] = 0;
  }
  static const float GEAR[] = {0, 5.5f, 11, 17, 25, 60};
  int k = 1;
  while (k < 5 && a.v > GEAR[k]) k++;
  c.gear = k;
  c.rpm = damp(c.rpm, (a.kind == VK_BUS || a.kind == VK_TRUCK ? .6f : 1.f) * (880 + 2300 * (a.v - GEAR[k - 1]) / (GEAR[k] - GEAR[k - 1]) + c.thr * 500), 7, dt);
}
