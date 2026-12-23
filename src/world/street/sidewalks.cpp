// GRIDLOCK '02 - sidewalks, driveways, pavement and the roadway

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "map/roads.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/kit.h"

// ---- the layout of every sidewalk: driveways, stops, posts, trees, parking ----
Kit::Street Kit::furnish(const Block &b, const std::vector<Lot> &lots) {
  Street o;
  Rng r(b.id * 53 + 29);
  const bool city = b.special == BK_CITY || b.special == BK_SKATE;
  int ds = districtAt({(b.x0 + b.x1) * .5f, 0, (b.z0 + b.z1) * .5f});
  bool green = ds == DS_HELLS || ds == DS_TURTLE || ds == DS_UPPER || ds == DS_EAST;
  int steam = 0;
  for (auto &pad : b.pad) {
    auto ss = sides(pad);
    for (auto &s : ss) {
      const bool own = city && !(b.special == BK_SKATE && s.st == 47);
      std::vector<Cut> cut;
      std::vector<vec2> busy, kerb, roof;
      const float L = s.L;
      auto at = [&](float d, float in) {
        vec2 p = s.a + s.d * d - s.n * in;
        return vec3{p.x, CURB, p.y};
      };
      auto open = [&](const std::vector<vec2> &v, float a, float e) {
        for (vec2 q : v)
          if (a < q.y && e > q.x) return false;
        return true;
      };
      auto tall = [](int k) { return (k >= PR_TREE_A && k <= PR_TREE_C) || k == PR_SHELTER || k == PR_NEWSSTAND || k == PR_CART || k == PR_HOTDOG; };
      auto put = [&](int k, float d, float in, float yaw, float half) {
        if (d - half < 2.2f || d + half > L - 2.2f || !open(busy, d - half, d + half) || (tall(k) && !open(roof, d - half - .8f, d + half + .8f)))
          return false;
        o.item.push_back({k, at(d, in), yaw});
        busy.push_back({d - half, d + half});
        return true;
      };
      if (L > 9)
        for (float d : {2.9f, L - 2.9f}) cut.push_back({d - .8f, d + .8f});
      bool shut = ramp57(s, (s.a.x + s.b.x) * .5f) || (b.i == A10 && b.special == BK_SKATE && s.st == 47);
      busy.push_back({0, 4.2f});
      busy.push_back({L - 4.2f, L});
      kerb.push_back({0, 6.5f});
      kerb.push_back({L - 6.5f, L});
      const bool ave = s.av >= 0 || s.bway;
      float ny = yawTo(s.n), in = yawTo(s.n * -1.f);
      if (own)
        for (auto &l : lots)
          for (size_t e = 0; e < l.p.size(); e++)
            if (l.face[e] >= FC_STREET) {  // what the buildings need at the kerb
              vec2 a = l.p[e], c = l.p[(e + 1) % l.p.size()];
              if (dot(norm(c - a), s.d) < .999f || fabsf(dot(a - s.a, s.n) + s.walk) > .2f) continue;
              float s0 = dot(a - s.a, s.d);
              auto need = [&](float m, float half) {
                if (m - half > 5 && m + half < L - 5 && !shut) {
                  cut.push_back({m - half, m + half});
                  busy.push_back({m - half - .5f, m + half + .5f});
                  kerb.push_back({m - half - 1, m + half + 1});
                }
              };
              if (l.use == US_PARKING) {
                need(s0 + len(c - a) * .5f, 3);
                continue;
              }
              if (l.use == US_POCKET) continue;
              auto shed = [&] {
                float w = len(c - a);
                int n = (int)(w / 3);
                roof.push_back({s0, s0 + w});
                for (int k = 0; k < n; k++) o.item.push_back({PR_SHED, at(s0 + (w - n * 3) * .5f + 1.5f + k * 3, s.walk), ny});
              };
              if (l.use == US_SITE) {
                shed();
                continue;
              }
              if (l.tier.empty() || fabsf(polyArea(l.tier[0].p)) < fabsf(polyArea(l.p)) * .98f) continue;
              for (auto &m : modules(l, e, b.id)) {
                float c0 = s0 + m.x + m.w * .5f;
                if (drives(m.kind))
                  need(m.kind == MD_GATE ? s0 + m.x + (m.w - std::min(m.w - 1.4f, 4.2f)) * .4f + std::min(m.w - 1.4f, 4.2f) * .5f : c0,
                       m.kind == MD_GARAGE ? 3.2f : 2.3f);
                if (m.kind == MD_APT) busy.push_back({c0 - 2.2f, c0 + 2.2f});
                if (m.kind == MD_HOTEL || m.kind == MD_THEATRE) {
                  busy.push_back({c0 - 4, c0 + 4});
                  if (!shut && c0 > 12 && c0 < L - 12) {
                    vec2 p = s.a + s.d * c0 + s.n * 1.15f;
                    o.spot.push_back({{p.x, 0, p.y}, 0, 1});
                    kerb.push_back({c0 - 6, c0 + 6});
                    busy.push_back({c0 - 5, c0 + 5});
                  }
                }
                if (m.kind == MD_DOCK && c0 > 12 && c0 < L - 12 && !shut) {
                  vec2 p = s.a + s.d * c0 + s.n * 1.3f;
                  o.spot.push_back({{p.x, 0, p.y}, 0, 2});
                  kerb.push_back({c0 - 5, c0 + 5});
                  busy.push_back({c0 - 4.5f, c0 + 4.5f});
                }
              }
              if (l.floors > 4 && len(c - a) > 11 && l.seed % 11 == 0 && l.use != US_THEATRE && l.use != US_HOTEL && l.use != US_SLAB) {
                auto ms = modules(l, e, b.id);
                if (std::none_of(ms.begin(), ms.end(), [&](auto &m) { return drives(m.kind); })) shed();
              }  // a sidewalk shed, but never with its posts in a driveway
            }
      if (s.st == 57 && shut) {
        o.cut.push_back(cut);
        continue;
      }
      bool right = s.av >= 0 && avDir(s.av) != 0 ? (avDir(s.av) > 0) == (s.n.x < 0) : true;
      float first = s.av >= 0 && avDir(s.av) > 0 ? 1 : 0;  // on the right of one-way traffic; buses stop just past the corner
      if (own && L > 40) {
        for (int e = 0; e < 2 && s.av >= 0; e++) {
          int n = (e == 0) == (s.d.y > 0) ? b.n + 1 : b.n;
          if (stationAt(s.av, n) && (s.n.x < 0) == (n & 1)) {
            float d = e ? L - 9.4f : 9.4f;
            o.item.push_back({IT_SUBWAY, at(d, .55f), yawTo(s.d) + (e ? 0 : PI)});
            busy.push_back({d - 3.4f, d + 3.4f});
            for (int k = 0; k < 3; k++) {
              float v = e ? L - 18.f - k * 3.4f : 18.f + k * 3.4f;
              o.item.push_back({IT_VENT, at(v, 1.7f), yawTo(s.d)});
            }
          }
        }
        if (s.av >= 0 && s.av != A12 && s.av != A11 && s.av != APARK && right && (b.n % 2 == 0 || s.av == A5)) {
          float d = first > 0 ? L - 13.5f : 13.5f;
          if (s.av >= 0 && put(PR_SHELTER, d, 1.35f, faceTo(s.n), 3)) kerb.push_back({d - 11, d + 11});
        }
        float h = L * (r.chance(.5f) ? .36f : .63f);
        for (int k = 0; k < 6; k++)
          if (put(PR_HYDRANT, h, .55f, ny, .7f)) {
            kerb.push_back({h - 3.6f, h + 3.6f});
            break;
          } else
            h += 1.7f;
        for (float d = 15; d < L - 9; d += ave ? 26 : 31)
          for (int k = 0; k < 5; k++)
            if (put(PR_LAMP, d + k * 1.3f, .5f, ny, .5f)) break;
        for (int k = 0; k < 2; k++)
          if (r.chance(ave ? .8f : .45f)) put(PR_TRASH, k ? L - 5.2f : 5.2f, .7f, 0, .5f);
        if (ave) {
          float d = r.chance(.5f) ? 6.6f : L - 9.2f;
          int n = 3 + r.i(3);
          if (open(busy, d - .4f, d + n * .56f))
            for (int k = 0; k < n; k++) put(newsKind(r.i(4)), d + k * .56f, .55f, in, .27f);
          if (r.chance(.4f)) put(PR_MAILBOX, L * .5f - 8 + r.r(-4, 4), .6f, in, .5f);
          if (r.chance(.7f)) {
            float p = L * r.r(.3f, .7f);
            if (put(PR_PHONE, p, .7f, in, .45f) && r.chance(.5f)) put(PR_PHONE, p + .95f, .7f, in, .45f);
          }
        }
        bool mid = ds == DS_MIDTOWN || ds == DS_THEATER || ds == DS_EAST || ds == DS_GARMENT;
        if (mid && s.av >= A8 && s.av <= ALEX) {
          if (r.chance(.30f)) put(PR_NEWSSTAND, r.chance(.5f) ? 12.f : L - 12.f, 1.15f, in, 2.2f);
          for (int k = 0; k < 2; k++)
            if (r.chance(.32f)) put(r.chance(.5f) ? PR_HOTDOG : PR_CART, k ? L - 7.6f : 7.6f, 1.0f, faceTo(s.n), 1.3f);
        }
        if ((s.av == A9 || s.av == A2 || ds == DS_TURTLE) && r.chance(.3f)) put(PR_BIKERACK, L * r.r(.25f, .75f), .9f, ny + PI / 2, 1.4f);
        if (mid && ave && r.chance(.35f))
          for (int k = 0; k < 4; k++) put(PR_PLANTER, L * .5f + (k - 1.5f) * 2.6f, .75f, r.r(0, 6), .6f);
        float td = green ? 9.5f : ds == DS_MIDTOWN ? 13.f : 17.f;
        if (s.av == A7 || s.av == A8 || s.bway || (ds == DS_GARMENT && !ave)) td = 26;
        for (float d = r.r(6, 10); d < L - 6; d += td * r.r(.85f, 1.2f))
          if (r.chance(.88f)) put(PR_TREE_A + r.i(3), d, 1.0f, r.r(0, 6), .85f);
        if (!ave && !shut)
          for (int k = 0; k < 4; k++)
            if (r.chance(green ? .55f : .4f)) put(PR_GARBAGE, r.r(8, L - 8), .75f, yawTo(s.d) + (r.chance(.5f) ? PI : 0), 1.0f);
        for (float d = r.r(9, 14); d < L - 8; d += ave ? 38 : 24) put(PR_SIGNPOST, d, .45f, yawTo(s.d), .25f);
        if (own && s.st != 57)
          for (auto &l : lots)
            if (l.tier.size() && l.seed % 4 == 1 && (l.use == US_TENEMENT || l.use == US_RETAIL))
              for (size_t e = 0; e < l.p.size(); e++) {
                vec2 a = l.p[e], c = l.p[(e + 1) % l.p.size()];
                if (dot(norm(c - a), s.d) < .999f || fabsf(dot(a - s.a, s.n) + s.walk) > .2f) continue;
                auto ms = modules(l, e, b.id);
                for (auto &q : ms)
                  if (q.kind == MD_SHOP || q.kind == MD_OLD) {
                    float d = dot(a - s.a, s.d) + q.x + q.w - .7f;
                    if (d > 5 && d < L - 5) o.item.push_back({PR_AFRAME, at(d, s.walk - .95f), yawTo(s.d) + r.r(-.2f, .2f)});
                    break;
                  }
              }
      }
      // parking: a car every 6.2 m where nothing forbids it
      float hw = s.av >= 0 ? avHW(s.av) : s.bway ? BWAY_HW : stHW(clampi(s.st, ST_LO, ST_HI));
      bool park = !shut && s.av != A12 && (ave || hw < 8) && L > 24 && (s.st < 0 || (s.st > ST_LO && s.st < ST_HI));
      vec2 way = s.d * -1.f;
      if (s.av >= 0 && avDir(s.av)) way = {0, (float)-avDir(s.av)};
      if (s.st >= 0 && stDir(s.st)) way = {(float)stDir(s.st), 0};
      if (s.bway) way = BWAY_D;
      float wy = yawTo(way);
      for (auto &q : o.spot)
        if (q.yaw == 0 && q.want) q.yaw = wy != 0 ? wy : 1e-5f;
      if (park && own && !ave && !steam && r.chance(.12f)) {
        float d = L * r.r(.3f, .7f);
        if (open(kerb, d - 1, d + 1)) {
          steam = 1;
          o.item.push_back({IT_STEAM, at(d, -1.1f), 0});
          kerb.push_back({d - .6f, d + .6f});
        }
      }
      if (park) {
        int n = 0;
        for (float d = 9.6f; d < L - 9.4f; d += 6.1f) {
          if (!open(kerb, d - 2.6f, d + 2.6f)) continue;
          vec2 p = s.a + s.d * d + s.n * 1.15f;
          o.spot.push_back({{p.x, 0, p.y}, wy, 0});
          if (own && ave && !(n++ & 1)) put(PR_METER, d + 2.9f, .4f, wy, .15f);
        }
      }

      o.cut.push_back(cut);
    }
  }
  for (auto &l : lots)
    if (l.use == US_PARKING)
      for (auto &q : stalls(l)) o.spot.push_back(q);
  return o;
}

// Legal parking spaces of a block, clear of hydrants, crossings, bus stops and driveways. Position is the middle of the car at road level.
void Kit::kerbSpots(const Block &b, std::vector<Spot> &out) {
  out = furnish(b, plan(b)).spot;
  out.erase(std::remove_if(out.begin(), out.end(), [](const Spot &q) { return inPark(q.p.x, q.p.z); }), out.end());
  if (b.special == BK_SKATE)
    for (auto &q : skateCars())
      if ((q.p.z < 0) == (b.n == 47)) out.push_back(q);
  out.erase(std::remove_if(out.begin(), out.end(), [](const Spot &q) { return q.p.x > 246 && q.p.x < 266 && fabsf(q.p.z - 1027.5f) < 11; }), out.end());
}  // nobody parks at the foot of the post office steps: somebody might come down them

// ---- pavement ---------------------------------------------------------------
// Sidewalk slab with rounded corners, a granite kerb and lowered stretches. The solids follow: ramps really are ramps.
void Kit::pavement(const Poly &pad, const std::vector<std::vector<Cut>> &cuts, size_t first, bool solidToo) {
  const Finish top = S(0xb4aca0, M_SIDEWALK, .9f), kerb = S(0xa09a92, M_STONE, .8f, 0, 1);
  if (farView) {
    padPoly(pad, CURB, top, kerb, CURB);
    return;
  }
  auto ss = sides(pad);
  size_t n = ss.size();
  const float rim = 1.2f, ks = .16f;
  Poly in = wound(insetPoly(pad, [&](vec2) { return rim; }));
  if (in.size() < 3) {
    padPoly(pad, CURB, top, kerb, CURB);
    if (solidToo) solidPoly(pad, 0, CURB, SF_CONCRETE);
    return;
  }
  padPoly(in, CURB, top, Finish(), 0);
  if (solidToo) solidPoly(in, 0, CURB, SF_CONCRETE, true);
  MB m = mb();
  auto P = [&](vec2 q, float y) { return vec3{q.x, y, q.y}; };
  std::vector<float> cut0(n), cut1(n);
  struct Arc {
    vec2 c;
    float r, a0, a1;
  };
  std::vector<Arc> arc(n);
  for (size_t i = 0; i < n; i++) {  // corner i sits between side i-1 and side i
    const Side &p = ss[(i + n - 1) % n], &q = ss[i];
    float turn = acosf(clampf(dot(p.d, q.d), -1, 1)), rr = 2.0f, t = rr * tanf(turn * .5f), cap = std::min(p.L, q.L) * .3f;
    if (t > std::min(cap, 3.2f)) {
      t = std::min(cap, 3.2f);
      rr = t / tanf(turn * .5f);
    }
    vec2 c = q.a + q.d * t - q.n * rr;
    arc[i] = {c, rr, atan2f(p.n.y, p.n.x), 0};
    arc[i].a1 = arc[i].a0 - turn;
    cut1[(i + n - 1) % n] = t;
    cut0[i] = t;
    int k = std::max(2, (int)(turn / .26f));
    vec2 hub = in.size() == n ? q.a - (q.n + p.n) * (rim / (1 + dot(p.n, q.n))) : c;
    for (int j = 0; j < k; j++) {
      float a = lerp(arc[i].a0, arc[i].a1, (float)j / k), e = lerp(arc[i].a0, arc[i].a1, (j + 1.f) / k);
      vec2 u{cosf(a), sinf(a)}, v{cosf(e), sinf(e)};
      vec2 A = c + u * rr, B = c + v * rr, A1 = c + u * (rr - ks), B1 = c + v * (rr - ks);
      m.st = kerb;
      m.quad(P(A, 0), P(B, 0), P(B, CURB), P(A, CURB));
      m.quad(P(A, CURB), P(B, CURB), P(B1, CURB), P(A1, CURB));
      m.st = top;
      uint32_t w = m.vert(P(A1, CURB), {0, 1, 0}, A1);
      m.vert(P(B1, CURB), {0, 1, 0}, B1);
      m.vert(P(hub, CURB), {0, 1, 0}, hub);
      m.tri(w, w + 1, w + 2);
      if (j == 0) {
        vec2 z = p.b - p.d * t - p.n * rim;
        w = m.vert(P(A1, CURB), {0, 1, 0}, A1);
        m.vert(P(hub, CURB), {0, 1, 0}, hub);
        m.vert(P(z, CURB), {0, 1, 0}, z);
        m.tri(w, w + 1, w + 2);
      }
      if (j == k - 1) {
        vec2 z = q.a + q.d * t - q.n * rim;
        w = m.vert(P(B1, CURB), {0, 1, 0}, B1);
        m.vert(P(z, CURB), {0, 1, 0}, z);
        m.vert(P(hub, CURB), {0, 1, 0}, hub);
        m.tri(w, w + 1, w + 2);
      }
    }
    if (solidToo) solid(SOL_CYL, {c.x, 0, c.y}, {rr, 0, rr}, 0, 0, CURB, CURB, SF_CONCRETE, true);
  }
  for (size_t i = 0; i < n; i++) {
    const Side &s = ss[i];
    std::vector<Cut> c = first + i < cuts.size() ? cuts[first + i] : std::vector<Cut>();
    std::sort(c.begin(), c.end(), [](Cut a, Cut b) { return a.s0 < b.s0; });
    float at = cut0[i], end = s.L - cut1[i], yaw = yawTo(s.d);
    auto Q = [&](float d, float inn) { return s.a + s.d * d - s.n * inn; };
    auto level = [&](float a, float b) {
      if (b - a < .02f) return;
      m.st = kerb;
      m.quad(P(Q(a, 0), 0), P(Q(b, 0), 0), P(Q(b, 0), CURB), P(Q(a, 0), CURB));
      m.quad(P(Q(a, 0), CURB), P(Q(b, 0), CURB), P(Q(b, ks), CURB), P(Q(a, ks), CURB));
      m.st = top;
      m.quad(P(Q(a, ks), CURB), P(Q(b, ks), CURB), P(Q(b, rim), CURB), P(Q(a, rim), CURB));
      if (solidToo) {
        vec2 k = Q((a + b) * .5f, rim * .5f);
        solid(SOL_BOX, {k.x, 0, k.y}, {(b - a) * .5f, 0, rim * .5f + .01f}, yaw, 0, CURB, CURB, SF_CONCRETE, true);
      }
    };
    for (auto &q : c) {
      float a = std::max(q.s0, at), b = std::min(q.s1, end);
      if (b - a < .5f) continue;
      level(at, a);
      const float lo = .015f, fl = .28f;
      m.st = S(0xa49c90, M_SIDEWALK, .9f);
      m.quad(P(Q(a + fl, 0), lo), P(Q(b - fl, 0), lo), P(Q(b, rim), CURB), P(Q(a, rim), CURB));
      m.st = top;
      for (int k = 0; k < 2; k++) {
        vec2 e = Q(k ? b : a, 0), f = Q(k ? b - fl : a + fl, 0), g = Q(k ? b : a, rim);
        uint32_t w = m.vert(P(e, CURB), {0, 1, 0}, e);
        m.vert(P(f, lo), {0, 1, 0}, f);
        m.vert(P(g, CURB), {0, 1, 0}, g);
        m.tri(w, w + 1, w + 2);
        m.st = kerb;
        w = m.vert(P(e, 0), P(s.n, 0), {0, 0});
        m.vert(P(f, lo), P(s.n, 0), {.3f, 0});
        m.vert(P(e, CURB), P(s.n, 0), {0, .14f});
        m.tri(w, w + 1, w + 2);
        m.st = top;
      }
      if (solidToo) {
        vec2 k = Q((a + b) * .5f, rim * .5f);
        solid(SOL_WEDGE, {k.x, 0, k.y}, {rim * .5f + .01f, 0, (b - a) * .5f}, yawTo(s.n * -1.f), 0, lo, CURB, SF_CONCRETE, true);
      }
      at = b;
    }
    level(at, end);
  }
}

void Kit::walks(const Block &b, bool solidToo) {
  Street st;
  if (!farView) st = furnish(b, {});
  size_t k = 0;
  for (auto &p : b.pad) {
    pavement(p, st.cut, k, solidToo);
    k += sides(p).size();
  }
}

// ---- the roadway: asphalt and everything painted on it ----------------------
void Kit::roads(float x0, float x1, float z0, float z1) {
  MB m = mb();
  m.st = S(0x3a3a3c, M_ASPHALT, .9f);
  m.quad({x0, 0, z1}, {x1, 0, z1}, {x1, 0, z0}, {x0, 0, z0});
  const float y = farView ? .045f : .012f;
  Finish white = S(0xd8d6cc, M_PAINT, .7f), yellow = S(0xd8a828, M_PAINT, .7f);
  auto mine = [&](vec3 p) { return p.x >= x0 && p.x < x1 && p.z >= z0 && p.z < z1; };
  m.st = white;
  auto bar = [&](vec3 c, vec3 d, float hl, float hw) {
    if (!mine(c)) return;
    vec3 n{-d.z * hw, 0, d.x * hw}, e = d * hl;
    c.y = y;
    m.quad(c - e + n, c + e + n, c + e - n, c - e - n);
  };  // a painted rectangle along d
  auto stencil = [&](vec3 c, vec3 d, float w, float h, vec4 uv, bool half) {
    if (!mine(c) || farView) return;
    vec3 r{-d.z, 0, d.x};
    c.y = y + .002f;
    m.st = S(half ? vec3{.75f, .75f, .72f} : vec3{.85f, .85f, .82f}, M_SIGN, .8f);
    m.quadUV(c - r * (w * .5f) - d * (h * .5f), c + r * (w * .5f) - d * (h * .5f), c + r * (w * .5f) + d * (h * .5f), c - r * (w * .5f) + d * (h * .5f), uv);
    m.st = white;
  };
  for (size_t id = 0; id < gMap.road.size(); id++) {
    const Road &q = gMap.road[id];
    if (q.kind == RK_BRIDGE || q.kind == RK_JERSEY) continue;
    vec3 a = q.p[0], b = q.p.back();
    if (std::max(a.x, b.x) < x0 - 20 || std::min(a.x, b.x) > x1 + 20 || std::max(a.z, b.z) < z0 - 20 || std::min(a.z, b.z) > z1 + 20) continue;
    vec3 d = b - a;
    float L = len(d);
    d = d / L;
    vec3 r{-d.z, 0, d.x};
    bool two = !q.back.empty(), ave = q.kind == RK_AVENUE;
    int av = ave ? (int)roundf((a.x - AV_X0) / AV_P) : -1;
    Rng rg((int)id * 31 + 7);
    auto edge = [&](int nd) {
      const Junction &j = gMap.node[nd];
      return std::min(fabsf(d.x) > .05f ? j.rx / fabsf(d.x) : 1e9f, fabsf(d.z) > .05f ? j.rz / fabsf(d.z) : 1e9f);
    };
    float e0 = edge(q.n0), e1 = L - edge(q.n1);
    bool sg0 = gMap.node[q.n0].signal, sg1 = gMap.node[q.n1].signal;
    float s0 = e0 + (sg0 ? 5 : 1), s1 = e1 - (sg1 ? 5 : 1);
    if (s1 - s0 < 6) continue;
    auto at = [&](float s, float o) { return a + d * s + r * o; };
    // crossings and stop lines
    for (int e = 0; e < 2; e++) {
      if (!(e ? sg1 : sg0)) continue;
      bool shared = false;  // where Broadway leaves by the mouth of an avenue, the avenue's crossing does for both
      if (q.kind == RK_BROADWAY)
        for (auto &o : gMap.road)
          if (o.kind == RK_AVENUE)
            for (int z = 0; z < 2; z++)
              shared |= (z ? o.n1 : o.n0) == (e ? q.n1 : q.n0) && dot(norm(o.p.back() - o.p[0]), d) * (z == e ? 1.f : -1.f) > .9f &&
                        fabsf(at(e ? e1 - 2.4f : e0 + 2.4f, 0).x - o.p[0].x) < q.hw + o.hw;
      if (shared) continue;
      float c = e ? e1 - 2.4f : e0 + 2.4f;
      int n = (int)(q.hw * 2 / (farView ? 2.3f : 1.15f));
      for (int i = 0; i < n; i++) bar(at(c, lerp(-q.hw + .5f, q.hw - .5f, (i + .5f) / n)), d, 1.4f, farView ? .55f : .28f);
      bool arrives = e ? true : two;
      if (arrives) {
        float w0 = two ? (e ? .25f : -q.hw + .4f) : -q.hw + .4f, w1 = two ? (e ? q.hw - .4f : -.25f) : q.hw - .4f;
        bar(at(e ? e1 - 4.5f : e0 + 4.5f, (w0 + w1) * .5f), r, (w1 - w0) * .5f, .22f);
      }
    }
    // lanes
    const float gap = 9, dash = 1.5f;
    std::vector<float> dv;
    for (size_t i = 0; i + 1 < q.fwd.size(); i++) dv.push_back((q.fwd[i] + q.fwd[i + 1]) * .5f);
    for (size_t i = 0; i + 1 < q.back.size(); i++) dv.push_back(-(q.back[i] + q.back[i + 1]) * .5f);
    int lane0 = ave && (av == AMAD || av == ALEX || av == A3 || av == A5) ? 1 : 0;  // these avenues keep the right lane for buses
    for (size_t i = 0; i < dv.size(); i++) {
      bool bus = lane0 && !two && i + 1 == dv.size();
      float g = bus ? 7.5f : gap, h = bus ? 3.4f : dash;
      for (float s = s0 + h; s < s1 - h; s += g) bar(at(s, dv[i]), d, h, bus ? .10f : farView ? .11f : .07f);
    }
    if (two && av != APARK && av != A12) {
      m.st = yellow;
      for (float o : {-.14f, .14f})
        for (float s = s0 + 5; s < s1; s += 10) {
          float h = std::min(5.f, s1 - s);
          bar(at(s, o), d, h, farView ? .09f : .055f);
          if (farView) break;
        }
      if (farView)
        for (float s = s0 + 15; s < s1; s += 20) bar(at(s, 0), d, 9.9f, .12f);
      m.st = white;
    }
    if (av == A12) {
      m.st = yellow;
      for (float o : {-1.6f, 1.6f})
        for (float s = s0 + 9; s < s1 - 5; s += 10) bar(at(s, o), d, std::min(5.f, (s1 - 4 - s) * .5f + 2), farView ? .09f : .055f);
      m.st = white;
    }  // along the granite trough
    if (ave && lane0)
      for (float s = s0 + 16; s < s1 - 14; s += 30) stencil(at(s, 3.5f), d, 2.4f, 3.6f, tBusLane, false);
    if (!two && q.kind != RK_BROADWAY && sg1) {
      float s = s1 - 6;
      bool rt = false, lt = false;
      for (int l : gMap.node[q.n1].out) {
        vec3 e;
        gMap.at(l, 0, &e);
        float t = d.x * e.z - d.z * e.x;
        if (t > .8f) rt = true;
        if (t < -.8f) lt = true;
      }
      for (size_t i = 0; i < q.fwd.size(); i++) {
        int k = i == 0 && lt ? 1 : i + 1 == q.fwd.size() && rt ? 2 : 0;
        if (lane0 && i + 1 == q.fwd.size()) continue;
        stencil(at(s, q.fwd[i]), d, k ? 1.35f : .75f, 3.4f, tArrow[k], false);
      }
      if (!ave) stencil(at(s0 + 12, 0), d, .75f, 3.2f, tArrow[0], true);
    }
    // the planted median on Park Avenue, short of the crossings so that turning cars clear it (Twelfth has the shore's granite trough)
    if (av == APARK) {
      vec3 c = at((s0 + s1) * .5f, 0);
      if (mine(c)) median(c, (s1 - s0) * .5f - 6.5f, 1.7f);
    }
    if (farView) continue;  // wear and tear
    for (int i = 0; i < 4; i++) {
      float s = rg.r(s0, s1), o = rg.r(-q.hw + 1.6f, q.hw - 1.6f);
      vec3 c = at(s, o);
      if (!mine(c)) continue;
      if (i < 2) {
        manhole(c.x, c.z, i == 0 && rg.chance(.14f));
        continue;
      }
      float hl = rg.r(.8f, 4), hw = rg.r(.5f, 1.1f);
      m.st = S(rgb(0x3a3a3c) * rg.r(.55f, 1.3f), M_ASPHALT, .95f);
      vec3 e = d * hl, n = r * hw;
      c.y = .004f;
      m.quad(c - e + n, c + e + n, c + e - n, c - e - n);
      m.st = white;
    }
    {
      float s = lerp(s0, s1, .5f), o = q.hw - .5f;
      for (float k : {-1.f, 1.f}) {
        vec3 c = at(s + k * 20, k * o);
        if (!mine(c)) continue;
        m.st = S(0x1c1d1e, M_METAL, .7f);
        m.bbox({c.x - .45f, .001f, c.z - .45f}, {c.x + .45f, .008f, c.z + .45f}, 4);
        m.st = S(0x3e4042, M_METAL, .6f, 0, .4f);
        for (int j = 0; j < 6; j++) m.bbox({c.x - .4f, .008f, c.z - .38f + j * .14f}, {c.x + .4f, .014f, c.z - .32f + j * .14f}, 4);
        m.st = white;
      }
    }
  }
}

void Kit::median(vec3 c, float hl, float w) {  // Park Avenue's planted strip
  vec3 lo{c.x - w, 0, c.z - hl}, hi{c.x + w, .42f, c.z + hl};
  if (farView) {
    MB m = mb();
    m.st = S(0x9a948a, M_STONE, .8f, 0, 1);
    m.bbox(lo, hi, 4 | 8);
    m.st = S(0x4c5e2c, M_GRASS, .95f);
    m.quad({lo.x, hi.y, hi.z}, {hi.x, hi.y, hi.z}, {hi.x, hi.y, lo.z}, {lo.x, hi.y, lo.z});
    return;
  }
  ledge(lo, hi, S(0x9a948a, M_STONE, .8f, 0, 1), SF_CONCRETE, "Park Avenue Median", S(0xaaa49a, M_STONE, .7f, 0, 1), false);
  MB m = mb();
  m.st = S(0x55682e, M_GRASS, .95f);
  m.quad({lo.x + .25f, hi.y + .01f, hi.z - .25f}, {hi.x - .25f, hi.y + .01f, hi.z - .25f}, {hi.x - .25f, hi.y + .01f, lo.z + .25f},
         {lo.x + .25f, hi.y + .01f, lo.z + .25f});
  Rng r((int)(c.x + c.z * 3));
  for (float z = lo.z + 4; z < hi.z - 3; z += 8.5f) {
    prop(PR_TREE_A + r.i(3), {c.x, hi.y, z}, r.r(0, 6));
    m.st = S(0x3f5a26, M_LEAF, .8f);
    foliage(m, {c.x, hi.y + .22f, z + 4.2f}, {.75f, .22f, 2.0f}, 230, r, .075f, .08f);
    for (int i = 0; i < 130; i++) {
      vec3 p{c.x + r.r(-1.35f, 1.35f), hi.y + r.r(.10f, .30f), z + 4.2f + r.r(-2.1f, 2.1f)}, n = norm(r.dir() + vec3{0, .9f, 0}), u = norm(cross(n, r.dir())),
                                                                                             v = cross(n, u);
      float s = r.r(.050f, .085f);
      static const unsigned fc[] = {0xe0b020, 0xc84a2a, 0xd8d0c0, 0x55702c};
      m.st = S(fc[r.i(4)], M_LEAF);
      m.quadUV(p - u * s - v * s, p + u * s - v * s, p + u * s + v * s, p - u * s + v * s, {0, 0, 1, 1});
    }
  }
}
