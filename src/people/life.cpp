// GRIDLOCK '02 - street life: who is about and where they go
#include "people/life.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/view.h"
#include "map/layout.h"
#include "map/jersey.h"
#include "map/blocks.h"
#include "map/roads.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/world.h"
#include "people/skeleton.h"
#include "people/looks.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "people/walk_net.h"
#include "people/carry.h"

void Life::init() {
  for (int &i : ragOf) i = -1;
  net.build();
  nestAt = me;
  for (Bird &b : bird) b.st = -1;
}

// ---- who is about, and how they get around ----------------------------------
float Life::hourly(float h, float day, float eve, float dead) {
  float n = smooth(20.5f, 23.5f, h) + smooth(6.5f, 4.5f, h) * (h < 12), e = smooth(17, 19.5f, h) * (1 - smooth(21.5f, 24, h)),
        rush = expf(-(h - 8.4f) * (h - 8.4f)) + expf(-(h - 12.7f) * (h - 12.7f)) + expf(-(h - 17.6f) * (h - 17.6f));
  float w = lerp(lerp(day, eve, e), dead, sat(n));
  return w * (1 + .22f * rush * (1 - sat(n)));
}

// How busy the pavement is around p, 0..1 of the whole crowd.
float Life::bustle(vec3 p) {
  const float h = gEnv.hour;
  float a;
  if (p.x > 262 && p.x < 640 && p.z > -10 && p.z < 400)
    a = hourly(h, .97f, 1.1f, .55f);
  else if (p.x > -96 && p.x < 80 && fabsf(p.z) < 75)
    a = hourly(h, .74f, .74f, .40f);
  else
    switch (districtAt(p)) {
      case DS_THEATER:
        a = hourly(h, .85f, 1.f, .38f);
        break;
      case DS_MIDTOWN:
        a = hourly(h, .95f, .75f, .20f);
        break;
      case DS_GARMENT:
        a = hourly(h, .88f, .6f, .16f);
        break;
      case DS_EAST:
        a = hourly(h, .74f, .62f, .16f);
        break;
      case DS_TURTLE:
        a = hourly(h, .52f, .46f, .14f);
        break;
      case DS_UPPER:
        a = hourly(h, .56f, .5f, .14f);
        break;
      case DS_HELLS:
        a = hourly(h, .50f, .56f, .20f);
        break;
      case DS_PARK:
        a = hourly(h, .62f, .4f, .07f);
        break;
      case DS_PIERS:
        a = hourly(h, .22f, .18f, .05f);
        break;
      case DS_BRIDGE:
        a = hourly(h, .20f, .16f, .04f);
        break;
      case DS_JERSEY:
        a = hourly(h, .16f, .14f, .04f);
        break;
      default:
        a = hourly(h, .2f, .15f, .05f);
    }
  return a * (1 - .28f * gEnv.rain);
}

void Life::leave(Npc &n) {
  if (n.site >= 0 && n.site < (int)sites.size()) {
    sites[n.site].who = -1;
    sites[n.site].cool = r.r(4, 20);
  }
  n.site = -1;
}

void Life::part(int i) {
  Npc &n = npc[i];
  if (n.mate >= 0) {
    npc[n.mate].mate = -1;
    npc[n.mate].lead = true;
  }
  n.mate = -1;
  n.lead = true;
}

void Life::drop(int i) {
  Npc &n = npc[i];
  leave(n);
  part(i);
  if (n.rag >= 0) ragOf[n.rag] = -1;
  n = Npc();
}

void Life::reset() {
  for (int i = 0; i < NPC_N; i++)
    if (npc[i].on && !((npc[i].want == 0 || npc[i].mode == M_PUPPET) && len(npc[i].p - me) < 60)) drop(i);
  sites.clear();
  seenVer = -1;
  for (Bird &b : bird) b.st = -1;
}

bool Life::seen(vec3 p) const {
  vec3 d = p - me;
  float L = len(d);
  if (L > 130) return false;
  if (L > 13 && dot(flat(d) / L, norm(flat(hero.look))) < .05f) return false;
  return W.clear(me + vec3{0, 2.2f, 0}, p + vec3{0, 1.3f, 0});
}

bool Life::crowded(vec3 p, float rad, int skip) const {
  for (int i = 0; i < NPC_N; i++)
    if (i != skip && npc[i].on && len(npc[i].p - p) < rad) return true;
  return false;
}

int Life::slot() const {
  for (int i = NPC_N; i-- > 0;)
    if (!npc[i].on) return i;
  return -1;
}

// The walks near the player, weighted by how many people use them, and from that how far out he meets people and how far out figures.
void Life::poll() {
  struct Run {
    int link;
    float w, c, off;
  };
  std::vector<Run> v;
  poolAt = me;
  net.near(me, 160, [&](int i) {
    const auto &l = at(i);
    if (l.kind == WalkNet::CROSS) return;
    float q = dot(me - l.p, l.d);
    vec3 c = l.p + l.d * clampf(q, 0, l.len);
    float off = len(flat(me - l.p - l.d * q));
    if (off > 158 || fabsf(c.y - me.y) > 14) return;
    const bool ave = fabsf(l.d.x) < .5f;
    float w = l.kind == WalkNet::SIDE    ? (ave ? 1.25f : .55f)
              : l.kind == WalkNet::PLAZA ? 1.5f
              : l.kind == WalkNet::DRIVE ? .8f
              : l.kind == WalkNet::PIER  ? .6f
              : l.kind == WalkNet::TOWN  ? .7f
                                         : 1.f;
    const int ds = districtAt(c + vec3{0, 5, 0});
    if (l.kind == WalkNet::SIDE && inPark(l.p.x, l.p.z)) w = .6f;
    if (ds == DS_THEATER && c.x > 264 && c.x < 616 && ave) w = c.z > -90 ? 3.2f : 2.2f;
    if (c.x < -98 && l.kind == WalkNet::SIDE) w *= .7f;
    v.push_back({i, w * bustle(c), q, off});
  });
  auto span = [&](const Run &u, float R) {
    if (u.off >= R) return 0.f;
    float h = sqrtf(R * R - u.off * u.off);
    return std::max(0.f, std::min(at(u.link).len, u.c + h) - std::max(0.f, u.c - h));
  };
  auto mass = [&](float R) {
    float m = 0;
    for (auto &u : v) m += u.w * span(u, R);
    return m * .18f;
  };
  for (rIn = 74; rIn > 34 && mass(rIn) > 58; rIn -= 4) {
  }
  wantIn = std::min(60.f, mass(rIn));
  for (rOut = 150; rOut > 90 && mass(rOut) - wantIn > FAR_N - 14; rOut -= 6) {
  }
  wantFar = std::min(FAR_N - 14.f, mass(rOut) - wantIn);
  wantIn *= 1 - hush;
  wantFar *= 1 - hush;
  pool.clear();
  float sum = 0;
  for (auto &u : v)
    if (float m = u.w * span(u, rOut); m > 0) pool.push_back({sum += m, u.link});
}

// A place on the pavement between r0 and r1 metres from the player, busy streets first.
int Life::somewhere(float r0, float r1, float &s, float &lat, vec3 &p) {
  if (pool.empty()) return -1;
  size_t k = std::lower_bound(pool.begin(), pool.end(), std::make_pair(r.f() * pool.back().first, -1)) - pool.begin();
  if (k >= pool.size()) return -1;
  int id = r.chance(.5f) ? pool[k].second : at(pool[k].second).rev;
  const auto &l = at(id);
  float c = dot(me - l.p, l.d), a = std::max(0.f, c - r1), b = std::min(l.len, c + r1);
  if (b <= a) return -1;
  s = r.r(a, b);
  lat = r.r(l.lo, l.hi) * .85f;
  p = l.p + l.d * s + side(l.d) * lat;
  float d = len(p - me);
  return d < r0 || d > r1 ? -1 : id;
}

// Puts a new person on the pavement close by. now: at once and anywhere, for a fresh start; otherwise only where the player cannot see it happen.
int Life::arrive(bool now) {
  int i = slot();
  if (i < 0) return -1;
  float s, lat;
  vec3 p;
  int id = somewhere(now ? 3.5f : 16, rIn, s, lat, p);
  if (id < 0 || crowded(p, .9f) || (!now && seen(p)) || !stand(p) || carAt(p, .5f) >= 0) return -1;
  const auto &l = at(id);
  Npc &n = npc[i];
  n = Npc();
  n.on = true;
  n.id = ++ids & 0x7fff;
  n.link = id;
  n.lat = lat;
  n.p = p;
  n.dir = l.d;
  n.yaw = toYaw(l.d);
  cast(n);
  n.sp = n.want;
  n.v = l.d * n.want;
  n.gy = p.y;
  if (n.jog || n.kit || n.tourist || !r.chance(.24f)) return i;
  int m = slot();
  vec3 e = p + side(l.d) * (lat > 0 ? -.72f : .72f);
  if (m < 0 || !stand(e)) return i;
  Npc &o = npc[m];
  o = Npc();
  o.on = true;
  o.id = ++ids & 0x7fff;
  o.link = id;
  o.p = e;
  o.gy = e.y;
  o.dir = l.d;
  o.yaw = n.yaw;
  o.look = randomLook(r);
  if (o.look.bag > 1) o.look.bag = 0;
  o.look.hold = 0;
  o.want = n.want = std::min(n.want, 1.25f);
  pair(i, m, lat > 0 ? -.68f : .68f);
  o.v = n.v;
  o.sp = n.sp;
  o.guts = r.f();
  o.lk = gWardrobe.put(o.look);
  if (gEnv.rain > .3f && r.chance(.6f)) shelter(o);
  return i;
}

void Life::pair(int i, int m, float lat) {
  npc[m].lead = false;
  npc[m].mate = i;
  npc[i].mate = m;
  npc[m].lat = lat;
}

// Room to stand at p? Moves p onto the floor and clear of what is close.
bool Life::stand(vec3 &p) {
  Ground g = W.ground(p.x, p.z, p.y + .9f);
  if (g.y < p.y - .9f || (g.y > p.y + .4f && solidNear(p, .1f, [](const Solid &s) { return s.thin; }))) return false;
  vec3 q{p.x, g.y, p.z}, nn;
  W.collide(q, .30f, .34f, 1.7f, nn);
  if (len(flat(q - p)) > .5f) return false;
  p = {q.x, W.ground(q.x, q.z, g.y + .4f).y, q.z};
  return !blocked(p, .2f);
}

void Life::shelter(Npc &n) {
  if (n.kit) return;
  n.kit |= KT_UMBRELLA;
  if (n.look.bag == 2 || n.look.bag == 3) {
    n.kit |= KT_LEFT;
    if (n.look.hold) {
      n.look.hold = 0;
      n.lk = gWardrobe.put(n.look);
    }
  }
  n.hold = HD_NONE;
}

// Makes somebody of him: clothes, pace, temper and what he carries, by place and hour.
void Life::cast(Npc &n) {
  const vec3 p = n.p;
  const int ds = districtAt(p), kind = at(n.link).kind;
  const float h = gEnv.hour, u = r.f();
  const bool light = h > 6.2f && h < 20, times = ds == DS_THEATER && p.x > 200;
  n.want = r.r(1.05f, 1.62f);
  n.lat = clampf(n.lat, at(n.link).lo, at(n.link).hi);
  n.look = randomLook(r);
  const bool green = kind == WalkNet::PATH || kind == WalkNet::DRIVE || kind == WalkNet::PIER,
             home = kind == WalkNet::TOWN || ds == DS_HELLS || ds == DS_TURTLE || ds == DS_UPPER;
  if ((times || ds == DS_BRIDGE) && u < .34f) {
    n.look = roleLook(RL_TOURIST, r);
    n.tourist = true;
  } else if (ds == DS_MIDTOWN && light && u < .30f)
    n.look = roleLook(RL_CLERK, r);
  else if (light && u < (kind == WalkNet::DRIVE ? .55f : green ? .20f : home ? .05f : ds == DS_BRIDGE ? .5f : .012f)) {
    Look &l = n.look;
    l = citizenLook(r);
    l.topT = r.chance(.5f) ? 0 : 6;
    l.stripes = l.topT == 6;
    l.longS = l.topT == 6;
    l.open = l.skirt = false;
    l.wear = r.chance(.65f) ? WR_SHORTS : 0;
    l.bag = l.hold = 0;
    l.hatT = r.chance(.25f) ? 2 : 0;
    l.shoeT = 0;
    l.shoe = rgb(0xd8d4ca);
    l.baggy = 1.1f;
    l.phones = !l.hatT && r.chance(.6f);
    l.belly = 0;
    l.bulk = std::min(l.bulk, 1.02f);
    n.jog = true;
    n.want = r.r(2.7f, 3.5f);
  } else if (u > (green || home ? .84f : .965f) && light) {
    n.kit = KT_DOG;
    n.look.bag = n.look.bag > 1 ? 0 : n.look.bag;
    n.look.hold = 0;
    n.pet = n.p + n.dir * .8f;
    n.petYaw = n.yaw;
    n.want = r.r(.95f, 1.2f);
  } else if (u > (green || home ? .74f : .945f) && light) {
    n.kit = KT_PRAM;
    n.look = citizenLook(r);
    n.look.bag = n.look.hold = 0;
    n.want = r.r(.95f, 1.2f);
  }
  n.guts = r.f();
  n.jay = r.chance(.42f);
  n.stopT = r.r(3, 38);
  n.phase = r.r(0, 6);
  if (n.look.bag == 2 || n.look.bag == 3) n.kit |= KT_LEFT;
  if (gEnv.rain > .3f && !n.jog) {
    if (r.chance(.68f))
      shelter(n);
    else
      n.want = std::min(2.05f, n.want * 1.4f);
  }
  if (!n.kit && !n.look.hold && r.chance(.07f)) {
    n.hold = HD_CALL;
    n.phone = 1;
    n.act = AC_CALL;
    n.t = r.r(15, 60);
  } else if (!n.kit && !n.look.hold && r.chance(.03f)) {
    n.hold = HD_SMOKE;
    n.phone = 1;
  }
  n.lk = gWardrobe.put(n.look);
}

// ---- places to do something: benches, telephones, food carts, bus stops -----
// Low walls, fountain rims and steps that people like to sit on. Tells where along a rail there is a face to dangle the legs from and room in front of it.
void Life::perches(const Rail &q, const Rail *twin) {
  if (twin) {
    vec3 a = (q.p[0] + twin->p[0]) * .5f, b = (q.p[1] + twin->p[1]) * .5f;
    if (a.y > b.y) std::swap(a, b);
    vec3 u = norm(flat(b - a)), s = side(u);
    const float base = W.ground(a.x - u.x * .6f, a.z - u.z * .6f, a.y + .1f).y;
    for (float o : {-.32f, .32f})
      for (float t = -.3f; t < 1.4f; t += .07f) {
        vec3 p = a + u * t + s * o;
        p.y = W.ground(p.x, p.z, base + .7f).y;
        if (p.y < base + .40f || p.y > base + .66f) continue;
        sites.push_back({ST_SEAT, p + u * .10f, toYaw(-u)});
        break;
      }
    return;
  }
  for (size_t i = 0; i + 1 < q.p.size(); i++) {
    vec3 a = q.p[i], e = q.p[i + 1] - a;
    float L = len(e);
    if (L < .5f || fabsf(e.y) > .1f * L) continue;
    e = e / L;
    for (float t = std::min(.8f, L * .5f); t < L - .2f; t += 1.9f) {
      vec3 m = a + e * t;
      if (((int)floorf(m.x * 3) * 7 + (int)floorf(m.z * 3) * 13) % 3 == 0 || len(m - me) > 70 || sites.size() > 90) continue;
      bool tight = false;
      for (auto &s : sites) tight |= len(s.p - m) < 1.1f;
      if (tight) continue;
      for (float o : {1.f, -1.f}) {
        if (o * q.side > 0) continue;
        vec3 d = flat(side(e)) * o, f = m + d * .75f;
        float g = W.ground(f.x, f.z, m.y - .1f).y, h = m.y - g;
        if (h < .34f || h > .68f || g < waterY(f.x, f.z)) continue;
        f.y = g;
        if (blocked(f, .2f)) continue;
        float r_ = W.ray({m.x + d.x * .8f, m.y - .12f, m.z + d.z * .8f}, -d, .95f, true);
        if (r_ > .9f) continue;
        vec3 p = m + d * (.8f - r_ - .15f);
        if (fabsf(W.ground(p.x, p.z, m.y + .2f).y - m.y) > .12f || W.ray(p + vec3{0, .5f, 0}, -d, .35f) < .3f) continue;
        p.y = m.y;
        if (net.find(p, 13) >= 0) sites.push_back({ST_LEDGE, p, toYaw(d)});
        break;
      }
    }
  }
}

void Life::survey() {
  std::vector<Site> old;
  old.swap(sites);
  seenAt = me;
  seenVer = W.version;
  auto put = [&](int k, vec3 p, float yaw) { sites.push_back({k, p, yaw}); };
  const float R = 92;
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE && t->dist(me) < R) {
      for (int i = t->rail0; i < t->rail0 + t->nrail; i++) {
        const Rail &q = W.rails[i];
        if (!q.name || q.p.size() < 2 || q.p[0].y < -100) continue;
        if (strstr(q.name, "Fountain") || (strstr(q.name, "Ledge") && strcmp(q.name, "Stoop Ledge") && strcmp(q.name, "Hubba Ledge")) ||
            !strcmp(q.name, "Circle Bench") || !strcmp(q.name, "Park Wall") || !strcmp(q.name, "Monument Ring") || !strcmp(q.name, "Square Stage")) {
          perches(q, nullptr);
          continue;
        }
        if (q.p.size() != 2) continue;
        vec3 f = norm(q.p[1] - q.p[0]), m = (q.p[0] + q.p[1]) * .5f;
        if (len(m - me) > R) continue;
        if (!strcmp(q.name, "Park Bench") || !strcmp(q.name, "Dugout Bench")) {
          vec3 b = m + side(f) * .20f;
          for (float o : {-.55f, .45f}) put(ST_SEAT, b + f * o, toYaw(side(f) * -1.f));
        } else if (!strcmp(q.name, "Picnic Table") && i + 1 < t->rail0 + t->nrail && W.rails[i + 1].name == q.name) {
          vec3 m2 = (W.rails[i + 1].p[0] + W.rails[i + 1].p[1]) * .5f;
          if (len(m2 - m) > .9f || len(m2 - m) < .5f) continue;
          vec3 u = norm(m2 - m), c = (m + m2) * .5f;
          c.y -= .305f;
          put(ST_PICNIC, c - u * .74f + f * .3f, toYaw(u));
          put(ST_PICNIC, c + u * .74f - f * .1f, toYaw(u * -1.f));
        } else if (!strcmp(q.name, "Stoop Ledge")) {
          if (i + 3 < t->rail0 + t->nrail && !strcmp(W.rails[i + 3].name ? W.rails[i + 3].name : "", "Stoop Ledge") &&
              len(W.rails[i + 3].p[0] - q.p[0]) < 4) {
            perches(W.rails[i + 1], &W.rails[i + 2]);
            i += 3;
          }
        }
      }
      for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
        const Prop &q = W.props[i];
        if (q.broken || len(q.p - me) > R) continue;
        vec3 f = yawDir(q.yaw), s = side(f);
        if (q.kind == PR_PHONE)
          put(ST_BOOTH, q.p + f * .74f, wrapPi(q.yaw + PI));
        else if (q.kind == PR_HOTDOG) {
          put(ST_VEND, q.p + f * .1f - s * .86f, wrapPi(q.yaw + PI / 2));
          for (float x : {-.35f, .45f}) put(ST_COUNTER, q.p + f * x + s * 1.02f, wrapPi(q.yaw - PI / 2));
        } else if (q.kind == PR_CART) {
          put(ST_VEND, q.p + f * .1f + s * .10f, wrapPi(q.yaw - PI / 2));
          for (float x : {-.4f, .45f}) put(ST_COUNTER, q.p + f * x - s * 1.42f, wrapPi(q.yaw + PI / 2));
        } else if (q.kind == PR_NEWSSTAND)
          for (float z : {-1.f, .2f, 1.2f}) put(ST_NEWS, q.p + f * 1.15f + s * z, wrapPi(q.yaw + PI));
        else if (q.kind == PR_SHELTER) {
          for (float x : {-.6f, .5f}) put(ST_BUSSEAT, q.p + f * x + s * .33f + vec3{0, .53f, 0}, wrapPi(q.yaw - PI / 2));
          for (float x : {-1.5f, 1.3f}) put(ST_BUS, q.p + f * x - s * .15f, wrapPi(q.yaw - PI / 2));
        }
      }
    }
  std::vector<int> to(old.size(), -1);
  for (size_t i = 0; i < old.size(); i++)
    if (old[i].who >= 0 || old[i].cool > 0)
      for (size_t k = 0; k < sites.size(); k++)
        if (sites[k].kind == old[i].kind && len(sites[k].p - old[i].p) < .05f) {
          sites[k].who = old[i].who;
          sites[k].cool = old[i].cool;
          to[i] = (int)k;
          break;
        }
  for (auto &n : folk())
    if (n.on && n.site >= 0) {
      n.site = n.site < (int)to.size() ? to[n.site] : -1;
      if (n.site < 0 && n.mode != M_WALK) resume(n);
    }
}

const std::vector<Life::Post> &Life::posts() {
  static const std::vector<Post> o = {{{-9.3f, CURB, 21.0f}, 2.3f, AC_NOD, M_STAND, true},      {{-8.0f, CURB, 22.4f}, 2.8f, AC_DANCE, M_STAND, true},
                                      {{-8.6f, CURB, 24.3f}, -2.4f, AC_NOD, M_STAND, true},     {{-11.9f, CURB, 20.6f}, .9f, AC_DANCE, M_STAND, true},
                                      {{11.0f, CURB, 19.5f}, .7f, AC_WATCH, M_STAND, true},     {{13.0f, CURB, 34.6f}, -.6f, AC_WATCH, M_STAND, true},
                                      {{-22.5f, CURB, 15.2f}, 1.2f, AC_WATCH, M_STAND, true},   {{-24.6f, CURB, 24.6f}, -.5f, AC_PHOTO, M_STAND, true},
                                      {{31.4f, CURB, 20.2f}, 2.6f, AC_WATCH, M_STAND, true},    {{32.3f, CURB, 21.1f}, 2.9f, AC_WATCH, M_STAND, true},
                                      {{-30.4f, CURB, 9.8f}, -PI / 2, AC_WATCH, M_STAND, true}, {{4.4f, CURB, -8.0f}, PI / 2, AC_WATCH, M_STAND, true}};
  return o;
}

int Life::settle(vec3 p, float yaw, int mode, int act) {
  int i = slot();
  if (i < 0) return -1;
  Npc &n = npc[i];
  n = Npc();
  n.on = true;
  n.id = ++ids & 0x7fff;
  n.look = randomLook(r);
  if (n.look.bag == 2 || n.look.bag == 3) n.look.bag = 0;
  n.p = n.home = n.goal = p;
  n.yaw = n.face = yaw;
  n.dir = yawDir(yaw);
  n.mode = mode;
  n.act = act;
  n.guts = r.f();
  n.phase = r.r(0, 6);
  n.link = net.find(p, 14);
  n.a = mode == M_SIT ? 1 : 0;
  return i;
}

// Fills the fixed places: vendors at their carts, the skate block's regulars, some of the seats.
void Life::staff(bool now) {
  auto free_ = [&](vec3 p) {
    float d = len(p - me);
    return d < 85 && !crowded(p, .6f) && (now || d > 60 || !seen(p));
  };
  const auto &ps = posts();
  if (len(me - vec3{-10, 0, 10}) < 110)
    for (size_t k = 0; k < ps.size(); k++) {
      bool has = false;
      for (auto &n : folk()) has |= n.on && n.post == (int)k;
      if (has || !free_(ps[k].p)) continue;
      int i = settle(ps[k].p, ps[k].yaw, ps[k].mode, ps[k].act);
      if (i < 0) return;
      Npc &n = npc[i];
      n.post = (int)k;
      n.fan = ps[k].fan;
      n.look.hold = 0;
      n.b = (float)(k % 3);
      n.lk = gWardrobe.put(n.look);
    }
  const float busy = sat(bustle(me)), h = gEnv.hour;
  int sat_ = 0;
  for (auto &n : folk()) sat_ += n.on && n.site >= 0 && n.mode == M_SIT;
  for (size_t k = 0; k < sites.size(); k++) {
    Site &s = sites[k];
    if (s.who >= 0 || (s.cool > 0 && (s.cool -= 1) > 0) || !free_(s.p)) continue;
    if (s.kind == ST_VEND) {
      if (h < 6 || (h > 23 && busy < .5f)) continue;
      int i = settle(s.p, s.yaw, M_STAND, AC_VEND);
      if (i < 0) return;
      Npc &n = npc[i];
      Look &l = n.look;
      l = roleLook(RL_COOK, r);
      l.top = rgb(r.chance(.5f) ? 0xf0ede4 : 0x3a5a8a);
      l.topT = 0;
      l.longS = r.chance(.5f);
      l.hatT = 2;
      l.hat = rgb(r.chance(.5f) ? 0xc21d1d : 0xe0b020);
      l.wear = WR_APRON;
      n.vendor = true;
      n.hold = HD_TONGS;
      n.phone = 1;
      n.site = (int)k;
      s.who = i;
      n.lk = gWardrobe.put(l);
    } else if ((s.kind == ST_SEAT || s.kind == ST_LEDGE || s.kind == ST_PICNIC || s.kind == ST_BUSSEAT) && sat_ < 16 && gEnv.rain < .4f &&
               r.chance((now ? .55f : .03f) * busy * (s.kind == ST_LEDGE ? .45f : 1.f))) {
      int i = settle(s.p, s.yaw, M_SIT, r.chance(.25f) ? AC_PAPER : r.chance(.2f) ? AC_BUY : AC_REST);
      if (i < 0) return;
      Npc &n = npc[i];
      n.look.bag = n.look.bag == 1 ? 0 : n.look.bag;
      n.site = (int)k;
      s.who = i;
      n.t = r.r(30, 160);
      n.fan = s.p.x > -48 && s.p.x < 46 && s.p.z > 6 && s.p.z < 46;
      n.lk = gWardrobe.put(n.look);
      sat_++;
      if (n.act == AC_PAPER) n.look.hold = 0, n.hold = HD_PAPER, n.lk = gWardrobe.put(n.look);
    }
  }
}

// ---- walking ----------------------------------------------------------------
int Life::carAt(vec3 p, float pad) const {
  for (auto &c : cars.v)
    if (c.on && fabsf(c.p.x - p.x) < 8 && fabsf(c.p.z - p.z) < 8) {
      vec3 q = c.local(p);
      const vec3 h = c.s().half;
      if (fabsf(q.x) < h.x + pad && fabsf(q.z) < h.z + pad && q.y > -1.6f && q.y < 2.6f) return c.id;
    }
  return -1;
}

// Is the stretch of road under a crosswalk free of cars that would get there before him?
bool Life::roadClear(const WalkNet::Link &l, float need) const {
  vec3 rt = side(l.d);
  for (auto &c : cars.v) {
    if (!c.on || fabsf(c.p.x - l.p.x) > 60 || fabsf(c.p.z - l.p.z) > 60 || fabsf(c.p.y - l.p.y) > 4) continue;
    vec3 q = c.p - l.p;
    float s = dot(q, l.d), o = dot(q, rt);
    if (s < -1 || s > l.len + 1) continue;
    float v = -dot(c.v, rt) * sgn(o), gap = fabsf(o) - c.s().half.x - 1.8f;
    if (gap < 0 && len(c.v) > .6f) return false;
    if (l.nd >= 0 && c.mode == VM_RAIL && c.lane >= 0 && gap > -2 * c.s().half.x &&
        gMap.light(l.nd, l.ph, gTime - 10) != SG_RED) {  // whom the lights have caught in the middle is let out first, for ten seconds
      const Lane &q = gMap.lane[c.lane];
      const vec3 e = q.p.back() - l.p;
      if (q.link && q.n0 == l.nd && gMap.light(q.n0, q.phase, gTime) != SG_GREEN &&
          (gap < 0 || (fabsf(dot(e, rt)) < 5 && dot(e, l.d) > 0 && dot(e, l.d) < l.len && o * dot(gMap.node[l.nd].p - l.p, rt) > 0)))
        return false;
    }
    if (gap < 0 && gap > -2 * c.s().half.x) continue;
    if (v > .8f && gap / v < need) return false;
  }
  return true;
}

bool Life::mayCross(const Npc &n, const WalkNet::Link &l) const {
  float T = l.len / 1.9f;
  if (l.nd >= 0) {
    if (gMap.walk(l.nd, l.ph, gTime, clampf(T - 2, 4, 8)) && roadClear(l, 2.2f)) return true;
    return n.jay && len(l.p - me) < 70 && gMap.light(l.nd, l.ph, gTime) != SG_GREEN && roadClear(l, T + 1.5f);
  }
  return roadClear(l, T * .8f);
}

// Which way at the next corner: seldom back, gladly over the road when the light allows it. away: the danger he runs from.
int Life::choose(bool jog, int from, const vec3 *away) {
  const auto &l = at(from);
  const auto &out = net.node[l.b].out;
  int best = l.rev;
  float bw = -1;
  for (int o : out) {
    if (o == l.rev && out.size() > 1) continue;
    const auto &q = at(o);
    float w = r.f() + .25f * std::max(0.f, dot(q.d, l.d));
    if (away)
      w = dot(q.d, norm(flat(q.p - *away))) + .2f * r.f() - (q.kind == WalkNet::CROSS && !roadClear(q, 3) ? 2.f : 0.f);
    else {
      if (q.kind == WalkNet::CROSS) {
        w *= q.nd < 0 ? .6f : .45f;
        if (q.nd >= 0 && gMap.walk(q.nd, q.ph, gTime, 6)) w += .55f;
        if (len(q.p + q.d * q.len - me) > 100) w *= .5f;
      }
      if (jog && (q.kind == WalkNet::DRIVE || q.kind == WalkNet::PIER || q.kind == WalkNet::DECK)) w += .8f;
      if (jog && q.kind == WalkNet::CROSS) w -= .5f;
      if (l.kind == WalkNet::DRIVE && q.kind != WalkNet::DRIVE && !jog) w += .2f;
      if (l.kind == WalkNet::PLAZA && q.kind == WalkNet::PLAZA) w += .5f;
    }
    if (w > bw) {
      bw = w;
      best = o;
    }
  }
  return best;
}

// Moves n's goal along his link and over to the next one. Returns false while he has to wait at the kerb.
bool Life::follow(Npc &n, float ahead, bool panic) {
  const auto *l = &at(n.link);
  float s = dot(n.p - l->p, l->d);
  if (n.next < 0 || at(n.next).a != l->b) n.next = choose(n.jog, n.link, panic ? &n.from : nullptr);
  const auto *x = &at(n.next);
  bool cross = x->kind == WalkNet::CROSS && l->kind != WalkNet::CROSS,
       go = !cross || panic || (n.lead || n.mate < 0 ? s < l->len - 2.6f || mayCross(n, *x) : true);
  if (cross && go && !panic && s > l->len - 2.6f && n.bite <= 0) n.bite = 3;  // he has made up his mind and does not turn back for a few seconds
  if (cross && !go && n.bite > 0) go = true;
  float turn = x->a == l->b && dot(x->d, l->d) < .5f && !cross ? 1.5f : .8f;
  if (s > l->len - turn && go) {
    n.link = n.next;
    n.next = -1;
    l = &at(n.link);
    n.next = choose(n.jog, n.link, panic ? &n.from : nullptr);
    x = &at(n.next);
    s = dot(n.p - l->p, l->d);
    n.lat = clampf(n.lat, l->lo, l->hi);
    if (l->kind != WalkNet::CROSS && !panic) n.lat = damp(n.lat, r.r(l->lo, l->hi) * .8f, 1, .7f);
  }
  float t = s + ahead;
  vec3 rt = side(l->d);
  if (t <= l->len || (cross && !go)) {
    n.goal = l->p + l->d * std::min(t, l->len + (cross && !go ? 0.f : 9.f)) + rt * n.lat;
    if (cross && !go && s > l->len - 2.6f) {
      n.goal = l->p + l->d * l->len + x->d * 1.25f + side(x->d) * clampf(n.lat, -1.5f, 1.5f);
      return false;
    }
  } else
    n.goal = x->p + x->d * (t - l->len) + side(x->d) * clampf(n.lat, x->lo, x->hi);
  return true;
}

// Picks a heading towards the goal that is free of walls, things, cars and people, and slows him behind others. Called a few times a second for each person.
void Life::steer(Npc &n, int i, float speed, bool keep) {
  vec3 g = flat(n.goal - n.p);
  float D = len(g);
  if (D < .04f) {
    n.slow = 0;
    return;
  }
  g = g / D;
  const float base = toYaw(g), was = toYaw(n.dir);
  static const float off[] = {0, .3f, -.3f, .6f, -.6f, .95f, -.95f, 1.35f, -1.35f, 1.9f, -1.9f}, T[] = {.35f, .7f, 1.1f, 1.6f, 2.2f};
  const Solid *sol[64];
  int ns = 0;
  const float y = n.p.y, pad = n.kit & KT_PRAM ? .42f : .30f;
  W.near(n.p.x, n.p.z, 2.6f, [&](int, const Solid &s) {
    float u, v;
    if (ns < 64 && std::max(s.ya, s.yb) > y + .30f && s.y0 < y + 1.75f && s.local(n.p.x, n.p.z, u, v, 2.6f)) sol[ns++] = &s;
    return false;
  });
  const Vehicle *car[8];
  int nc = 0;
  for (auto &c : cars.v)
    if (nc < 8 && c.on && fabsf(c.p.x - n.p.x) < 9 && fabsf(c.p.z - n.p.z) < 9 && fabsf(c.p.y - y) < 3) car[nc++] = &c;
  const Npc *per[12];
  int np = 0;
  bool me_ = false;
  for (int k = 0; k < NPC_N && np < 12; k++)
    if (k != i && npc[k].on && k != n.mate && fabsf(npc[k].p.x - n.p.x) < 3.6f && fabsf(npc[k].p.z - n.p.z) < 3.6f && fabsf(npc[k].p.y - y) < 1.4f)
      per[np++] = &npc[k];
  me_ = len(me - n.p) < 4 && spd < 3 && hero.veh < 0;
  const auto *l = n.link >= 0 && keep ? &at(n.link) : nullptr;
  const bool edge = !l || l->kind == WalkNet::PLAZA || l->kind == WalkNet::PIER || l->kind == WalkNet::DECK || l->kind == WalkNet::PATH;
  float bc = 1e9f, bf = 0;
  vec3 bd = g;
  for (float o : off) {
    vec3 d = yawDir(base + o);
    float c = fabsf(o) * .60f - .05f * o + .14f * fabsf(wrapPi(base + o - was)), fr = 2.4f;
    for (float t : T) {
      if (t > D + .3f) break;
      vec3 q = n.p + d * t;
      bool hit = false;
      for (int k = 0; k < ns && !hit; k++) {
        float u, v;
        hit = sol[k]->local(q.x, q.z, u, v, pad) && sol[k]->top(clampf(u, -sol[k]->hx, sol[k]->hx)) > y + .36f;
      }
      for (int k = 0; k < nc && !hit; k++) {
        vec3 w = car[k]->local(q);
        const vec3 h = car[k]->s().half;
        hit = fabsf(w.x) < h.x + pad && fabsf(w.z) < h.z + pad;
      }
      if (!hit && edge && t > .6f && t < 1.7f) hit = W.ground(q.x, q.z, y + .6f).y < y - .55f;
      if (hit) {
        fr = t - .2f;
        break;
      }
    }
    if (fr < 2.3f) c += 9 * (1 - fr / 2.4f) + (fr < .3f ? 25 : 0);
    if (l) {
      vec3 q = n.p + d * std::min(1.7f, D) - l->p;
      float e = dot(q, side(l->d)), over = std::max(l->lo - .2f - e, e - l->hi - .2f), was_ = dot(n.p - l->p, side(l->d));
      if (over > 0 && dot(q, l->d) > 1 && dot(q, l->d) < l->len - 1) c += std::min(over, 2.f) * 4 + (was_ > l->lo - .3f && was_ < l->hi + .3f ? 1.f : 0.f);
    }
    for (int k = -1; k < np; k++) {
      if (k < 0 && !me_) continue;
      vec3 a = flat((k < 0 ? me : per[k]->p) - n.p), rel = d * speed - (k < 0 ? flat(mv) : per[k]->v);
      float ww = dot(rel, rel), t = ww > 1e-3f ? clampf(dot(a, rel) / ww, 0, 2.4f) : 0, md = len(a - rel * t),
            R = k < 0 ? .8f : .66f + (per[k]->kit & (KT_PRAM | KT_DOG) ? .3f : 0) + (n.kit & KT_PRAM ? .2f : 0);
      if (md < R) c += (R - md) / R * 2.4f / (.35f + t);
    }
    if (c < bc) {
      bc = c;
      bd = d;
      bf = fr;
    }
  }
  n.dir = bd;
  float sl = bf < .32f ? 0 : sat(bf / .8f);
  for (int k = 0; k < np; k++) {
    vec3 a = flat(per[k]->p - n.p);
    float ah = dot(a, bd);
    if (ah > .1f && ah < 1.25f && fabsf(dot(a, side(bd))) < .42f) {
      float vf = std::max(0.f, dot(per[k]->v, bd));
      sl = std::min(sl, clampf((vf + (ah - .72f) * 1.5f) / std::max(.3f, speed), .0f, 1.f));
    }
  }
  if (l && l->kind == WalkNet::CROSS && l->nd >= 0 && gMap.light(l->nd, l->ph, gTime - 6) != SG_RED)
    for (int k = 0; k < nc; k++) {  // he stops for a car the lights have caught in the junction
      const Vehicle &c = *car[k];
      if (c.mode != VM_RAIL || c.lane < 0 || len(c.v) > 2.5f || !gMap.lane[c.lane].link || gMap.lane[c.lane].n0 != l->nd ||
          gMap.light(l->nd, gMap.lane[c.lane].phase, gTime) == SG_GREEN)
        continue;
      const vec3 w = c.local(n.p), t = c.local(n.p + bd * 1.3f), h = c.s().half;
      if (!(w.x > 0 && fabsf(w.z) < h.z + .9f) && (fabsf(t.z) < h.z + .9f || w.z * t.z < 0) && t.x > h.x && t.x < h.x + 6) sl = 0;
    }
  n.slow = sl;
}

// Keeps people out of each other. Soft, so a crowd squeezes past.
void Life::apart(float dt) {
  static int id[NPC_N];
  int n = 0;
  for (int i = 0; i < NPC_N; i++)
    if (npc[i].on && npc[i].rag < 0 && npc[i].mode != M_DOWN) id[n++] = i;
  for (int a = 0; a < n; a++) {
    Npc &p = npc[id[a]];
    for (int b = a + 1; b < n; b++) {
      Npc &q = npc[id[b]];
      float dx = q.p.x - p.p.x, dz = q.p.z - p.p.z, m = dx * dx + dz * dz;
      if (m > .3f || fabsf(p.p.y - q.p.y) > 1.2f) continue;
      float L = sqrtf(m), R = p.mate == id[b] ? .46f : .54f;
      if (L >= R) continue;
      vec3 u = L > .01f ? vec3{dx / L, 0, dz / L} : yawDir((float)id[a]);
      bool fa = p.mode == M_SIT || p.mode == M_STAND || p.mode == M_PUPPET, fb = q.mode == M_SIT || q.mode == M_STAND || q.mode == M_PUPPET;
      if (fa && fb) continue;
      float k = (R - L) * std::min(1.f, 9 * dt);
      if (!fa) p.p -= u * (fb ? k : k * .5f);
      if (!fb) q.p += u * (fa ? k : k * .5f);
    }
  }
}
