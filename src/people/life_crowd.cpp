// GRIDLOCK '02 - street life: pigeons and the crowd beyond
#include "people/life_crowd.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/mesh.h"
#include "render/view.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "map/layout.h"
#include "map/jersey.h"
#include "map/roads.h"
#include "world/solids.h"
#include "world/world.h"
#include "world/events.h"
#include "people/skeleton.h"
#include "people/skinning.h"
#include "people/looks.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "render/fx.h"
#include "people/ragdoll.h"
#include "audio/synth.h"
#include "physics/debris.h"
#include "people/walk_net.h"
#include "people/carry.h"
#include "people/life.h"

// ---- pigeons ----------------------------------------------------------------
bool Life::openGround(vec3 p) {
  return !solidNear(p, .4f, [&](const Solid &s) {
    float u, v;
    return !(s.thin && s.yb > p.y + 40) && s.local(p.x, p.z, u, v, .16f) && s.y0 < p.y + .3f && s.top(clampf(u, -s.hx, s.hx)) > p.y + .05f;
  });
}

vec3 Life::roost(vec3 c) {
  for (int k = 0; k < 14; k++) {
    vec3 p = c + vec3{r.r(-2.8f, 2.8f), 0, r.r(-1.8f, 1.8f)};
    Ground g = W.ground(p.x, p.z, c.y + .6f);
    p.y = g.y;
    if (fabsf(p.y - c.y) < .8f && g.n.y > .97f && openGround(p)) return p;
  }
  return c;
}

// Finds two or three spots with room for a flock: the plaza first, then lawns, piers and quiet stretches of pavement.
void Life::nest() {
  vec3 h[3];
  int n = 0;
  if (len(me - vec3{-14, 0, 24}) < 60) {
    h[n++] = {-24, CURB, 24.2f};
    h[n++] = {-3, CURB, 31};
    h[n++] = {-14, CURB, 24.6f};
  }
  for (int k = 0; k < 60 && n < 3; k++) {
    vec3 p = me + yawDir(r.r(0, TAU)) * r.r(9, 48);
    int l = net.find(p, 14);
    if (l < 0) continue;
    const auto &q = at(l);
    bool green = q.kind == WalkNet::PATH || q.kind == WalkNet::PIER || q.kind == WalkNet::PLAZA;
    if (q.kind == WalkNet::CROSS || q.kind == WalkNet::DRIVE || q.kind == WalkNet::DECK || (!green && k < 30)) continue;
    p.y = q.p.y;
    if (!green) p = q.p + q.d * clampf(dot(p - q.p, q.d), 0, q.len) + side(q.d) * r.r(q.lo, q.hi);
    Ground g = W.ground(p.x, p.z, p.y + 1);
    if (fabsf(g.y - p.y) > 1.2f || g.y < waterY(p.x, p.z) + .1f) continue;
    p.y = g.y;
    if (!openGround(p) || carAt(p, 1.5f) >= 0) continue;
    bool far = true;
    for (int i = 0; i < n; i++) far &= len(h[i] - p) > 9;
    if (far) h[n++] = p;
  }
  for (int i = 0; i < BIRD_N; i++) {
    Bird &b = bird[i];
    if (b.st > 0 && len(b.p - me) < 60) continue;
    if (!n || gEnv.night() > .7f || gEnv.rain > .6f) {
      b.st = -1;
      continue;
    }
    vec3 c = h[i < 10 ? 0 : i < 15 ? std::min(1, n - 1) : n - 1];
    if (b.st == 0 && len(b.p - me) < 30 && len(b.home - c) < 60) continue;
    b = Bird();
    b.home = b.p = b.tgt = roost(c);
    b.yaw = r.r(0, 6);
    b.t = r.r(0, 5);
  }
  nestAt = me;
}

void Life::flock(float dt) {
  if (tick % 120 == 0 && (len(me - nestAt) > 34 || bird[0].st < 0)) nest();
  bool scared = false;
  vec3 rise;
  vec3 loud;
  float boom = 0;
  for (const Event &e : gEvents.last)
    if (e.type == EV_SHOT || e.type == EV_EXPLODE || (e.type == EV_CRASH && e.mag > 4)) {
      loud = e.p;
      boom = 40;
    }
  for (int i = 0; i < BIRD_N; i++) {
    Bird &b = bird[i];
    if (b.st < 0) continue;
    b.t -= dt;
    const float ds = len(b.p - me);
    if (b.scare > 0) b.scare -= dt;
    if (b.st == 0) {  // on the ground: potter about, peck, look up
      b.pt += dt;
      float pk = 0;
      if (b.t < 0) {
        b.t = r.r(.7f, 2.6f);
        b.pt = 0;
        float c = r.f();
        b.v = {0, 0, 0};
        if (c < .45f)
          b.peck = std::max(b.peck, .01f);
        else if (c < .85f) {
          b.peck = 0;
          for (int k = 0; k < 6; k++) {
            vec3 h = b.home - b.p;
            float a = len(flat(h)) > 2.2f && k < 4 ? toYaw(h) + r.r(-.5f, .5f) : b.yaw + r.r(-1.3f, 1.3f) * (1 + k * .3f);
            vec3 u = yawDir(a);
            float L = r.r(.3f, .8f);
            if (openGround(b.p + u * (L * .5f)) && openGround(b.p + u * (L + .15f)) &&
                fabsf(W.ground(b.p.x + u.x * L, b.p.z + u.z * L, b.p.y + .3f).y - b.p.y) < .2f) {
              b.v = u * .34f;
              b.t = L / .34f;
              break;
            }
          }
        } else
          b.peck = 0;
      }
      bool eat = b.peck > 0;
      if (eat) pk = std::max(0.f, sinf(b.pt * 13)) * (sinf(b.pt * 3.1f + i) > -.35f ? 1.f : 0.f);
      b.peck = eat ? std::max(.01f, damp(b.peck, pk, 30, dt)) : damp(b.peck, 0, 20, dt);
      if (len(b.v) > .05f) b.yaw += wrapPi(toYaw(b.v) - b.yaw) * (1 - expf(-9 * dt));
      if ((tick + i) % 6 == 0) {
        for (auto &n : folk())
          if (n.on && n.sp > .3f) {
            vec3 a = flat(b.p - n.p);
            float L = len(a), m = n.kit & KT_DOG ? 1.7f : n.sp > 2 ? 1.5f : .95f;
            if (L < m && L > .01f && fabsf(n.p.y - b.p.y) < .5f) {
              if ((L < .45f || n.sp > 2 || n.kit & KT_DOG) && b.scare <= 0)
                b.scare = .05f;
              else {
                vec3 u = a / L;
                if (openGround(b.p + u * .3f)) {
                  b.v = u * .75f;
                  b.t = std::max(b.t, .3f);
                  b.peck = 0;
                }
              }
            }
          }
        for (auto &c : cars.v)
          if (c.on && fabsf(c.p.x - b.p.x) < 12 && fabsf(c.p.z - b.p.z) < 12 && len(c.v) > 1.5f && len(c.p - b.p) < 3.2f + len(c.v) * .45f && b.scare <= 0)
            b.scare = r.r(.01f, .2f);
      }
      b.p += b.v * dt;
      if ((tick + i) % 4 == 0) b.home.y = W.ground(b.p.x, b.p.z, b.p.y + .3f).y;
      b.p.y = damp(b.p.y, b.home.y, 12, dt);
      b.fly = damp(b.fly, 0, 9, dt);
      b.flap += len(b.v) * 42 * dt;
      if (ds < 1.6f + spd * .28f && spd > 1.2f && fabsf(b.p.y - me.y) < 2.5f && b.scare <= 0) b.scare = .01f + r.r(0, .10f) * ds;
      if (len(b.p - loud) < boom && b.scare <= 0) b.scare = r.r(.02f, .3f);
      if (b.scare > 0 && b.scare - dt <= 0) {
        b.scare = -1;
        vec3 aw = norm(flat(b.p - me) + flat(r.dir()) * 1.2f);
        b.v = {aw.x * 3.2f, r.r(3.6f, 5.2f), aw.z * 3.2f};
        b.st = 1;
        b.t = r.r(4.5f, 8.5f);
        b.tgt = roost(b.home);
        b.peck = 0;
        if (ds < 40) scared = true, rise = b.p;
        for (auto &o : bird)
          if (o.st == 0 && o.scare <= 0 && len(o.p - b.p) < 1.6f) o.scare = r.r(.06f, .35f);
      }
    } else {  // in the air: wheel around together, then glide back down
      bool down = b.t < 0;
      if (down && b.t > -.1f && len(b.tgt - me) < 5 && spd > 1) b.t = 1.5f;
      float a = gTime * .55f + (i % 7) * .16f + b.home.x, rad = 9 + (i % 5) * .8f;
      vec3 tgt = down ? b.tgt + vec3{0, std::max(0.f, len(flat(b.tgt - b.p)) * .55f - .4f), 0}
                      : b.home + vec3{cosf(a) * rad, 8.5f + (i % 4) * .7f, sinf(a) * rad * .7f},
           to = tgt - b.p;
      float L = len(to), vm = down ? std::min(6.5f, L * 1.7f + .5f) : 7.f;
      b.v = damp(b.v, norm(to) * vm, down ? 3.2f : 1.5f, dt);
      if ((tick + i) % 5 == 0) {
        float top = W.ground(b.p.x + b.v.x * .2f, b.p.z + b.v.z * .2f, b.p.y + 6).y;
        b.top = b.p.y < top + .25f && len(flat(b.tgt - b.p)) > .3f ? 26.f : 0;
        b.low = W.ground(b.p.x, b.p.z, b.p.y + .2f).y;
      }
      b.v.y += b.top * dt;
      b.p += b.v * dt;
      b.yaw += wrapPi(toYaw(b.v) - b.yaw) * (1 - expf(-8 * dt));
      bool glide = !down && b.v.y < .4f && sinf(gTime * .9f + i) > .2f;
      b.flap += dt * (glide ? 6 : 36);
      b.fly = damp(b.fly, 1, 14, dt);
      b.p.y = std::max(b.p.y, b.low);
      if (down && len(b.p - b.tgt) < .12f) {
        b.st = 0;
        b.home.y = b.p.y;
        b.v = {0, 0, 0};
        b.t = r.r(.4f, 1.4f);
        b.peck = 0;
        b.scare = -1;
      }
    }
  }
  if (scared) {
    const float p = r.r(.92f, 1.1f);
    if (fabsf(gTime - wingT) > .35f) {
      wingT = gTime;
      noiseAt(SX_FLUTTER, rise, .55f, p);
    }
  }  // they go up one after another, but it is one rush of wings
}

// ---- the crowd beyond -------------------------------------------------------
int Life::blank() const {
  for (int i = 0; i < FAR_N; i++)
    if (fig[i].link < 0) return i;
  return -1;
}

void Life::lose(int i) {
  for (Fig &o : fig)
    if (o.mate == i) o.mate = -1;
  fig[i].link = -1;
}

void Life::newcomer(bool now) {
  int i = blank();
  float s, lat;
  vec3 p;
  if (i < 0) return;
  int id = somewhere(now ? rIn : spd > 6 ? rIn + 25 : rIn, rOut, s, lat, p);
  if (id < 0 || (!now && len(p - me) < rOut - 9 && (seen(p) || (spd > 8 && len(p - me) < 80)))) return;
  Npc n;
  n.link = id;
  n.p = p;
  n.dir = at(id).d;
  n.yaw = toYaw(n.dir);
  n.lat = lat;
  cast(n);
  Fig &f = fig[i];
  f = Fig();
  f.link = id;
  f.s = s;
  f.lat = f.to = n.lat;
  f.want = n.jog ? 3.1f : n.want;
  f.look = n.lk;
  f.kit = n.kit | (n.jog ? FG_JOG : 0) | (n.tourist ? FG_TOUR : 0);
  f.id = ++ids & 0x7fff;
  figs++;
  if (n.jog || n.kit || n.tourist || !r.chance(.24f)) return;
  int m = blank();
  if (m < 0) return;
  Look k = randomLook(r);
  if (k.bag > 1) k.bag = 0;
  k.hold = 0;
  f.want = std::min(f.want, 1.25f);
  Fig &o = fig[m];
  o = f;
  o.look = gWardrobe.put(k);
  o.id = ++ids & 0x7fff;
  o.mate = i;
  o.lat = o.to = f.lat + (f.lat > 0 ? -.68f : .68f);
  if (gEnv.rain > .3f) o.kit |= KT_UMBRELLA;
  figs++;
}

// A figure is close enough to be looked at: gives him a body. The two of a pair come together.
bool Life::promote(int i) {
  Fig &f = fig[i];
  if (f.mate >= 0 && fig[f.mate].link >= 0) return promote(f.mate);
  int m = -1;
  for (int k = 0; k < FAR_N; k++)
    if (fig[k].link >= 0 && fig[k].mate == i) m = k;
  int a[2] = {i, m}, who[2] = {-1, -1};
  for (int k = 0; k < 2; k++) {
    if (a[k] < 0) continue;
    Fig &g = fig[a[k]];
    int q = slot();
    if (q < 0) break;
    const auto &l = at(g.link);
    vec3 p = spot(l, g.s, g.lat);
    if (!stand(p)) {
      p = spot(l, g.s, 0);
      if (!stand(p)) break;
    }
    if (carAt(p, .3f) >= 0 || crowded(p, .45f)) break;
    Npc &n = npc[q];
    n = Npc();
    n.on = true;
    n.id = g.id;
    n.lk = g.look;
    n.look = gWardrobe[g.look];
    n.link = g.link;
    n.lat = g.lat;
    n.p = p;
    n.gy = p.y;
    n.dir = l.d;
    n.yaw = n.face = toYaw(l.d);
    n.want = g.want;
    n.v = l.d * g.v;
    n.sp = g.v;
    n.phase = figPhase(g.kit, g.s, n.look.scale);
    n.kit = g.kit & 15;
    n.jog = g.kit & FG_JOG;
    n.tourist = g.kit & FG_TOUR;
    n.guts = r.f();
    n.jay = r.chance(.42f);
    n.stopT = r.r(2, 30);
    if (n.kit & KT_DOG) {
      n.pet = p + l.d * .8f;
      n.petYaw = n.yaw;
    }
    if (g.kit & FG_RUN) {
      n.dread = .05f;
      n.from = p - l.d * 9;
      n.fuss = 5;
    }
    who[k] = q;
  }
  if (who[0] < 0) return false;
  if (who[1] >= 0) pair(who[0], who[1], fig[m].lat - f.lat);
  if (who[1] >= 0) fig[m].link = -1, figs--;
  lose(i);
  figs--;
  return true;
}

// And back again. Only somebody who is simply walking along.
bool Life::demote(int i) {
  Npc &n = npc[i];
  if (n.mode != M_WALK || n.link < 0 || n.rag >= 0 || n.dread > 0 || n.stun > 0 || n.limp > 0 || n.puppet || n.vendor || n.post >= 0 || n.car >= 0 ||
      n.want == 0 || n.hp < .7f || n.cheer > .1f)
    return false;
  if (n.mate >= 0 && !n.lead) return demote(n.mate);
  int m = n.mate, a = blank();
  if (a < 0) return false;
  if (m >= 0 && (npc[m].mode != M_WALK || npc[m].rag >= 0)) return false;
  auto put = [&](int k, const Npc &q) {
    Fig &f = fig[k];
    const auto &l = at(n.link);
    f = Fig();
    f.link = n.link;
    f.s = clampf(dot(q.p - l.p, l.d), 0, l.len);
    f.lat = clampf(dot(q.p - l.p, side(l.d)), l.lo - 1, l.hi + 1);
    f.want = q.want;
    f.to = f.lat;
    f.v = q.sp;
    f.look = q.lk;
    f.id = q.id;
    f.kit = q.kit | (q.jog ? FG_JOG : 0) | (q.tourist ? FG_TOUR : 0);
    figs++;
  };
  put(a, n);
  if (m >= 0) {
    int b = blank();
    if (b >= 0) {
      put(b, npc[m]);
      fig[b].mate = a;
    }
    drop(m);
  }
  drop(i);
  return true;
}

void Life::figures(float dt) {
  const float rain = gEnv.rain;
  for (int i = (int)(tick & 1); i < FAR_N; i += 2) {
    Fig &f = fig[i];
    if (f.link < 0) continue;
    const auto *l = &at(f.link);
    const float h = dt * 2;
    if (f.mate >= 0) {
      const Fig &o = fig[f.mate];
      if (o.link < 0)
        f.mate = -1;
      else {
        f.link = o.link;
        f.s = o.s;
        f.v = o.v;
        f.kit = (f.kit & ~(FG_STILL | FG_RUN)) | (o.kit & (FG_STILL | FG_RUN));
      }
    } else {
      float want = f.kit & FG_RUN ? 4.5f : f.want;
      if (l->kind == WalkNet::CROSS) want = std::max(want, 1.5f);
      if (f.s > l->len - .1f) {
        if (f.next < 0) {
          f.next = choose(f.kit & FG_JOG, f.link);
          if (at(f.next).kind == WalkNet::CROSS && at(f.next).nd < 0 && l->kind == WalkNet::CROSS) f.next = l->rev;
          f.wait = 0;
        }
        const auto &x = at(f.next);
        bool go = x.kind != WalkNet::CROSS || x.nd < 0 || f.kit & FG_RUN || gMap.walk(x.nd, x.ph, gTime, clampf(x.len / 1.6f - 2, 4, 8));
        if (go) {
          f.link = f.next;
          f.next = -1;
          f.s = 0;
          l = &x;
          f.to = clampf(f.to, x.lo, x.hi);
        } else {
          want = 0;
          if ((f.wait += h) > 50) f.next = -1;
        }
      }
      if (want == 0) f.v = 0;
      f.v = damp(f.v, want, 5, h);
      f.s += f.v * h;
      f.lat += clampf(f.to - f.lat, -.6f * h, .6f * h);
      f.kit = f.v < .1f ? f.kit | FG_STILL : f.kit & ~FG_STILL;
      if (f.kit & FG_RUN && (f.wait += h) > 9) f.kit &= ~FG_RUN, f.wait = 0;
    }
    if ((tick / 2 + i) % 16 == 0) {
      const auto &q = at(f.link);
      if (f.v > .5f && f.mate < 0 && q.kind != WalkNet::CROSS && blocked(spot(q, std::min(q.len, f.s + 2), f.to), .3f))
        for (float o : {.7f, -.7f, 1.4f, -1.4f, 2.1f, -2.1f})
          if (f.to + o > q.lo && f.to + o < q.hi && !blocked(spot(q, std::min(q.len, f.s + 2), f.to + o), .3f)) {
            f.to += o;
            break;
          }
      float d = len(flat(spot(at(f.link), f.s, f.lat) - me));
      if (rain > .3f && !(f.kit & (15 | FG_JOG)) && f.id % 3) f.kit |= KT_UMBRELLA;
      if (rain < .1f) f.kit &= ~KT_UMBRELLA;
      if (d > rOut + 7 || fabsf(at(f.link).p.y - me.y) > 30) {
        lose(i);
        figs--;
      } else if (d < rIn && f.mate < 0 && !promote(i) && d < rIn - 9 && f.s > 1 && at(f.link).kind != WalkNet::CROSS && !makeRoom()) {
        f.link = at(f.link).rev;
        f.s = at(f.link).len - f.s;
        f.lat = -f.lat;
        f.to = -f.to;
        f.next = -1;
      }
    }
  }
}

// All bodies are taken and one more is needed: somebody strolling at the edge gives his up.
bool Life::makeRoom() {
  int b = -1;
  float bd = rIn - 12;
  for (int i = 0; i < NPC_N; i++)
    if (npc[i].on && npc[i].mode == M_WALK) {
      float d = len(npc[i].p - me) + (seen(npc[i].p) ? 0 : 20);
      if (d > bd) {
        bd = d;
        b = i;
      }
    }
  return b >= 0 && slot() < 0 && demote(b);
}

int Life::tally() {
  count = 0;
  for (auto &n : folk()) count += n.on;
  return count;
}

void Life::fill() {
  for (Fig &f : fig) f.link = -1;
  figs = 0;
  staff(true);
  for (int k = 0; k < 900 && tally() < wantIn; k++) arrive(true);
  for (Npc &n : folk())
    if (n.on && n.mode == M_WALK) n.stopT *= r.f();
  for (int k = 0; k < 2400 && figs < wantFar; k++) newcomer(true);
}

void Life::populate(float dt) {
  if (tick % 60 == 0) {
    tally();
    if (hush < .5f) staff(false);
    for (auto &q : folk())
      if (q.on && q.lk >= 0) gWardrobe.worn[q.lk] = gTime;
    for (auto &q : fig)
      if (q.link >= 0) gWardrobe.worn[q.look] = gTime;
  }
  int i = (int)(tick % NPC_N);
  Npc &n = npc[i];
  if (hush > .9f) {  // whoever is still about gets home the moment nobody looks
    if (n.on && !n.puppet && (n.downT > 4 || len(flat(n.p - me)) > 45 || !seen(n.p))) {
      drop(i);
      count--;
    }
    for (int k = (int)(tick % FAR_N), e = std::min(FAR_N, k + 3); k < e; k++)
      if (fig[k].link >= 0 && (fig[k].kit & FG_RUN || !seen(spot(net.link[fig[k].link], fig[k].s, fig[k].lat)))) lose(k), figs--;
    figures(dt);
    return;
  }
  if (n.on && !n.puppet) {
    vec3 d = n.p - me;
    float L = len(flat(d));
    const bool hid = L > 24 && !seen(n.p);
    if (L > rIn + 5 && demote(i))
      count--;
    else if (L > rIn + 45 || fabsf(d.y) > 40 || (hid && (L > rIn + 8 || (spd > 7 && L > 45) || count > wantIn + 14 || n.downT > 40))) {
      drop(i);
      count--;
    } else if (n.on && gEnv.rain > .3f && !n.kit && !n.jog && n.mode == M_WALK && !n.look.hold && r.chance(.08f))
      shelter(n);
    else if (gEnv.rain < .1f)
      n.kit &= ~KT_UMBRELLA;
  }
  if (count < wantIn * .7f && count < NPC_N - 4 && arrive(false) >= 0) count++;
  if (figs < wantFar)
    for (int k = 0; k < (spd > 8 ? 4 : 2); k++) newcomer(false);
  figures(dt);
}

// One tick of everybody. Returns the slot of someone the player ran into, or -1.
int Life::step(float dt, vec3 sp, vec3 sv, bool bailed) {
  tick++;
  float jump = len(sp - me);
  me = sp;
  mv = sv;
  spd = len(flat(sv));
  bool fresh = jump > 30;
  if (fresh) reset();
  if (fresh || ((W.version != seenVer || len(flat(me - seenAt)) > 28) && tick % 12 == 0)) survey();
  if (fresh || len(flat(me - poolAt)) > 14) poll();
  hear(dt, bailed);
  if (tick % 3 == 0) threats(dt * 3);
  if (fresh)
    fill();
  else
    populate(dt);
  hushT -= dt;
  fightT -= dt;
  chatter();
  int hit = -1;
  for (int i = 0; i < NPC_N; i++)
    if (npc[i].on && person(i, dt, bailed)) hit = i;
  apart(dt);
  flock(dt);
  return hit;
}

void Life::write(Snap &s) const {
  for (int i = 0; i < NPC_N; i++) {
    const Npc &n = npc[i];
    NpcS o;
    if (!n.on) {
      s.npc[i] = o;
      continue;
    }
    o.id = (int16_t)n.id;
    o.look = (int16_t)n.lk;
    o.p = n.p;
    o.yaw = n.yaw;
    o.phase = n.phase;
    o.speed = n.sp;
    o.react = n.react;
    o.cheer = n.cheer;
    o.phone = n.phone;
    o.talk = n.talk;
    o.clap = n.clap;
    o.gaze = n.gaze;
    o.hold = (int8_t)n.hold;
    o.kit = (int8_t)n.kit;
    o.pet = n.pet;
    o.petYaw = n.petYaw;
    o.petPh = n.petPh;
    o.a = n.a;
    o.b = n.b;
    if (n.rag >= 0) {
      o.pose = PK_RAGDOLL;
      o.a = (float)n.rag;
      s.rag[n.rag].npc = (int16_t)i;
      s.rag[n.rag].k = rag[n.rag].skel(n.look);
      s.npc[i] = o;
      continue;
    }
    switch (n.mode) {
      case M_FLEE:
      case M_CHASE:
        o.pose = PK_RUN;
        o.b = n.mode == M_FLEE && n.limp <= 0 ? .85f * sat(n.t) * (n.id % 3 ? 1.f : 0.f) : 0;
        if (n.limp > 0 || n.sp < 2) o.pose = PK_NONE;
        break;
      case M_COWER:
        o.pose = PK_COWER;
        break;
      case M_HANDS:
        o.pose = PK_HANDSUP;
        break;
      case M_SIT:
        o.pose = PK_SIT;
        break;
      case M_DOWN:
        o.pose = PK_FALLEN;
        o.a = .5f;
        break;
      case M_FIGHT:
        o.pose = n.sp > 1.2f ? PK_RUN : PK_PUNCH;
        if (n.sp > 1.2f) o.b = 0;
        break;
      case M_DIVE:
        o.hold = HD_DIVE;
        break;
      case M_PUPPET:
        o.pose = (int16_t)n.pose;
        break;
      default:
        if (n.sp > 2.1f) {
          o.pose = PK_RUN;
          o.b = 0;
        }
    }
    s.npc[i] = o;
  }
  for (int i = 0; i < FAR_N; i++) {
    const Fig &f = fig[i];
    FarS &o = s.far[i];
    if (f.link < 0) continue;
    o.link = (int16_t)f.link;
    o.look = (int16_t)f.look;
    o.id = (int16_t)f.id;
    o.lat = (int8_t)clampf(f.lat * 16, -127, 127);
    o.kit = (uint8_t)f.kit;
    o.s = f.s;
  }
  for (int i = 0; i < BIRD_N; i++) {
    const Bird &b = bird[i];
    s.bird[i] = {b.st < 0 ? vec3{0, -50, 0} : b.p, b.yaw, b.flap, b.fly, b.peck};
  }
}

// Everybody in view, from a snapshot. The nearest get every detail; how near counts by their size on the screen.
void Life::draw(MB &b, const Snap &s, const View &v) {
  const vec3 f = norm(v.at - v.eye), rt = norm(cross(f, vec3{0, 1, 0})), up = cross(rt, f);
  const float ty = tanf(v.fov * .5f), tx = ty * R.W / std::max(1, R.H), zoom = ty / tanf(.5f);
  struct D {
    float d;
    int i;
  };
  D q[NPC_N];
  int n = 0;
  for (int i = 0; i < NPC_N; i++) {
    const NpcS &o = s.npc[i];
    if (o.id < 0) continue;
    vec3 d = o.p + vec3{0, .9f, 0} - v.eye;
    float L = len(d), z = dot(d, f), m = L < 25 ? 3.2f : 1.4f;
    if (L > 135 || z < -m || fabsf(dot(d, rt)) > std::max(z, 0.f) * tx * 1.03f + m || fabsf(dot(d, up)) > std::max(z, 0.f) * ty * 1.03f + m + 1) continue;
    q[n++] = {L * zoom, i};
  }
  std::sort(q, q + n, [](const D &a, const D &c) { return a.d < c.d; });
  for (int k = 0; k < n; k++) {
    const NpcS &o = s.npc[q[k].i];
    const Look &l = gWardrobe[o.look];
    int lod = q[k].d < 8.5f && k < 7 ? 0 : q[k].d < 25 && k < 30 ? 1 : 2;
    Skel sk = personSkel(o, l, s);
    drawPerson(b, sk, l, lod);
    fx.feet(sk, len(o.p - v.eye));
    if (q[k].d < 60 && (o.hold || o.kit)) carry(b, o, l, sk, s, lod == 0);
  }
  for (const FarS &o : s.far) {
    if (o.link < 0) continue;
    const auto &l = net.link[o.link];
    NpcS k;
    k.p = spot(l, o.s, o.lat / 16.f);
    vec3 d = k.p + vec3{0, .9f, 0} - v.eye;
    float L = len(d), z = dot(d, f);
    if (z < 0 || fabsf(dot(d, rt)) > z * tx + 1.5f || fabsf(dot(d, up)) > z * ty + 2) continue;
    k.yaw = toYaw(l.d);
    k.id = o.id;
    k.kit = o.kit & 15;
    const Look &w = gWardrobe[o.look];
    k.phase = figPhase(o.kit, o.s, w.scale);
    k.speed = o.kit & FG_STILL ? 0 : o.kit & FG_RUN ? 4.5f : o.kit & FG_JOG ? 3.1f : 1.4f;
    k.pet = k.p + l.d * .9f - side(l.d) * .5f;
    k.petYaw = k.yaw;
    k.petPh = o.s * 7.6f;
    Skel sk = personSkel(k, w, s);
    if (L * zoom < 58)
      drawPerson(b, sk, w, 2), fx.feet(sk, L);
    else
      drawFar(b, sk, w);
    if (k.kit && L * zoom < 80) carry(b, k, w, sk, s, false);
  }
  for (int i = 0; i < BIRD_N; i++) {
    const BirdS &o = s.bird[i];
    vec3 d = o.p - v.eye;
    float L = len(d);
    if (L < 55 && dot(d, f) > -1) pigeon(b, o, i, L * zoom < 12);
  }
}
