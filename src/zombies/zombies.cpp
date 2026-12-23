// GRIDLOCK '02 - the dead: what the rest of the game asks of them, their day from tick to tick, and how they get into the picture
#include "zombies/zombies.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>

#include "audio/audio.h"
#include "game/snapshot.h"
#include "map/jersey.h"
#include "night/night.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "physics/debris.h"
#include "player/player_step.h"
#include "police/police.h"
#include "render/fx.h"
#include "render/renderer.h"
#include "render/view.h"
#include "skate/skater.h"
#include "tools/script.h"
#include "vehicles/car_solid.h"
#include "vehicles/garage.h"
#include "world/world.h"
#include "zombies/horde.h"

namespace {
typedef std::chrono::steady_clock Clock;
struct Watch {  // a running mean of what something costs, in milliseconds
  float &ms;
  Clock::time_point t = Clock::now();
  float *top;
  float k;
  explicit Watch(float &m, float *most = nullptr, float k_ = .02f) : ms(m), top(most), k(k_) {}
  ~Watch() {
    const float d = std::chrono::duration<float, std::milli>(Clock::now() - t).count();
    ms += (d - ms) * k;
    if (top) *top = std::max(*top * .998f, d);
  }
};
}  // namespace

// ---- how each stands at this moment --------------------------------------------
ZomPose Horde::poseOf(const Zom &a) const {
  ZomPose q;
  q.kind = a.kind;
  q.body = a.dress.body;
  q.lost = a.lost;
  q.seed = a.seed;
  q.p = a.p;
  q.flinch = a.flinch;
  q.yaw = a.yaw;
  q.phase = a.phase;
  q.speed = a.sp;
  q.reach = a.reach;
  q.lean = a.lean;
  q.scale = a.scale;
  q.t = gTime;
  q.shock = a.shock;
  const float u = sat(a.t / std::max(.01f, a.span));
  switch (a.st) {
    case ZS_STRIKE: q.move = ZM_STRIKE, q.a = u, q.b = (float)a.blow; break;
    case ZS_HOLD: q.move = ZM_HOLD; break;
    case ZS_RISE: q.move = a.wall ? ZM_CLIMB : ZM_RISE, q.a = u, q.b = a.wall ? 1.4f : 0; break;
    case ZS_CLIMB: q.move = ZM_CLIMB, q.a = u, q.b = a.rise; break;
    case ZS_AIR: q.move = ZM_AIR; break;
    case ZS_FEED: q.move = ZM_FEED; break;
    case ZS_SCREAM: q.move = ZM_SCREAM, q.a = u; break;
    case ZS_THROW: q.move = ZM_THROW, q.a = u; break;
    case ZS_CHARGE: q.move = ZM_CHARGE; break;
    case ZS_SPEAK: q.move = ZM_SPEAK, q.a = u; break;
    case ZS_DOWN:
    case ZS_GETUP:
    case ZS_DEAD:
    case ZS_CORPSE: q.move = ZM_LIMP; break;
    case ZS_ASH: q.move = a.skel >= 0 || a.air ? ZM_LIMP : ZM_WALK; break;
    default:
      if (a.kind == ZK_SKATER) q.a = a.vy > 0 ? sat(a.rise / .62f) : 0;
      break;
  }
  return q;
}

Skel Horde::skelOf(const Zom &a) const {
  const ZomPose q = poseOf(a);
  return q.move == ZM_LIMP ? a.limp : zomSkel(q, zomBodies.look[a.dress.body]);
}

void Horde::cry(int sfx, vec3 p, float vol, float pitch) {
  const float d2 = dot(p - hero.p, p - hero.p);
  if (sfx >= SX_Z_GROAN && sfx <= SX_Z_DIE) {  // throats: so many at a time, some places are kept for those that are near
    const int most = d2 < 12 * 12 || sfx == SX_Z_SCREAM || sfx == SX_Z_HERALD ? 9 : 6;
    for (int i = 0; i < most; i++)
      if (gTime > throat[i] || throat[i] > gTime + 8) {  // time runs backwards after a replay
        throat[i] = gTime + 1.5f;
        noiseAt(sfx, p, vol, pitch);
        return;
      }
    return;
  }
  if (blows > (d2 < 10 * 10 ? 12 : 6)) return;
  blows += 1;
  noiseAt(sfx, p, vol, pitch);
}

// ---- after the end ---------------------------------------------------------------
void Horde::fade(Zom &a, int i, float dt) {
  a.t += dt;
  if (a.st == ZS_DEAD) return;
  if (a.st == ZS_ASH) {
    if (a.t < 0) return;  // not everybody at once
    a.ash = sat(a.t / a.span);
    a.glow = std::min(a.glow, 1 - a.ash);
    if (dot(a.p - hero.p, a.p - hero.p) < 60 * 60 && r.chance(dt * 34)) {
      const Skel &k = a.limp;
      const vec3 q = k.j[r.i(J_N)];
      fx.burst(q, {.25f, .5f, .1f}, 2, .5f, {.16f, .15f, .14f}, .7f, .035f, Fx::VAPOUR, -.15f, 1.6f);
      if (a.ash > .25f && r.chance(.6f)) fx.burst(q, {.2f, .7f, .1f}, 1, .7f, {1.5f, .5f, .10f}, .7f, .010f, Fx::SPARK, -.3f, 1.2f);
    }
    if (a.t > a.span) {
      if (dot(a.p - hero.p, a.p - hero.p) < 60 * 60) fx.dust(a.p + vec3{0, .2f, 0}, {0, .5f, 0}, .8f);
      drop(i);
    }
    return;
  }
  // a corpse: first it bleeds, in the end the street takes it
  if (a.spill == 0 && a.t > .4f) {
    a.spill = 1;
    if (zombies.gore > 0 && !a.wet && a.char_ < .8f) fx.blood(a.limp.j[a.lost & ZL_HEAD ? J_NECK : J_CHEST], r.r(.45f, .85f) * a.scale * (zombies.gore > 1 ? 1.f : .6f), .9f, true);
  }
  const float stay = 34.f - std::min(22.f, alive * .25f);
  if (a.t > stay) {
    const float dy = dt * .11f;
    for (vec3 &q : a.limp.j) q.y -= dy;
    a.p.y -= dy;
    if (tick % 4 == 0) a.skel = -1;  // the tape needs its joints anew, once for each of its pictures: it has not room for more
    if (a.t > stay + 6 || a.wet) drop(i);
  }
}

void Horde::turn(float dt) {  // who was bitten to death gets up again
  for (size_t k = 0; k < turned.size();) {
    Turned &q = turned[k];
    Life::Npc &n = life.npc[q.npc];
    bool gone = !n.on || n.id != q.id;
    if (!gone && (q.t -= dt) < 0) {
      gone = true;
      if (night.on() || hand) {
        const Look lk = n.look;
        const bool limp = n.rag >= 0;
        const Skel s = q.npc >= NPC_N ? (police.a[q.npc - NPC_N].rag >= 0 ? police.rag[police.a[q.npc - NPC_N].rag].skel(lk) : walkSkel(n.p, n.yaw, 0, 0, 1, 0, false, lk, n.id)) : limp ? life.rag[n.rag].skel(lk) : clipSkel(n.p, n.yaw, CL_COWER, .3f, lk);
        const int body = q.npc >= NPC_N ? ZY_COP : lk.wear & WR_APRON ? ZY_VENDOR : lk.wear & WR_CAMERA ? ZY_TOURIST : lk.wear & WR_VEST ? ZY_WORKER : lk.fem ? (lk.skirt ? ZY_SECRETARY : ZY_GIRL)
                       : lk.belly > .3f ? ZY_FAT : lk.topT == 1 ? ZY_HOODIE : lk.topT == 2 || lk.topT == 5 ? ZY_JACKET : lk.topT == 3 ? ZY_COAT : lk.topT == 4 ? ZY_OFFICE : lk.topT == 6 ? ZY_JOGGER : ZY_TEE;
        const int kind = r.chance(.12f + .3f * night.heat) ? ZK_RUNNER : ZK_SHAMBLER;
        const vec3 p = n.p;
        const float yaw = n.yaw;
        if (Zom *a = spawn(kind, p, yaw, body)) {
          if (body <= ZY_GIRL) {  // in what he wore this morning
            auto lift = [](vec3 c) { return vec3{std::max(c.x, .02f), std::max(c.y, .02f), std::max(c.z, .02f)} * (1 / .78f); };
            a->dress.top = lift(lk.top);
            a->dress.pants = lift(lk.pants);
            a->worn = zomTape.wear(a->dress);
          }
          a->blood = .75f;
          a->hunts = true;
          a->limp = s;
          limpen(*a, {0, 0, 0}, {0, 0, 0}, false);
          a->limp = s;
          rag[a->rag].start(s, {0, 0, 0}, {0, 0, 0}, -1, 1 / 60.f);
          cry(SX_Z_GROAN, p, .9f, lk.fem ? 1.25f : .95f);
          if (q.npc >= NPC_N) police.drop(q.npc - NPC_N);
          else life.drop(q.npc);
        }
      }
    }
    if (gone) turned.erase(turned.begin() + (long)k);
    else k++;
  }
}

// ---- the rest of the game asks ------------------------------------------------------
void Zombies::clear() {
  for (int i = 0; i < Horde::ALL; i++) horde.drop(i);
  for (ZomBit &b : horde.bit) b.on = false;
  for (ZomPick &b : horde.pick) b.on = false;
  for (ZomGas &g : horde.gas) g.t = -1;
  for (int &q : horde.ragOf) q = -1;
  for (Ragdoll &g : horde.rag) g.on = false;
  horde.turned.clear();
  horde.told.clear();
  horde.alive = horde.holders = 0;
  horde.hand = horde.still = horde.alone = false;
  horde.debt = horde.wait = horde.spoke = 0;
  zomNav.reset();  // it may all begin again somewhere else
}

void Zombies::crumble() {
  Rng &r = horde.r;
  for (int i = 0; i < Horde::ALL; i++) {
    Zom &a = horde.z[i];
    if (!a.on || a.st == ZS_ASH) continue;
    a.limp = horde.skelOf(a);
    if (a.rag >= 0) horde.ragOf[a.rag] = -1, horde.rag[a.rag].on = false;
    a.rag = -1;
    a.skel = -1;
    a.air = true;  // from now on the joints are where they are
    if (a.st < ZS_DEAD && dot(a.p - hero.p, a.p - hero.p) < 40 * 40 && r.chance(.4f)) horde.cry(SX_Z_DIE, a.p, .7f, r.r(.7f, 1.f));
    a.st = ZS_ASH;
    a.t = -r.r(0, 2.6f);
    a.span = r.r(1.6f, 3.2f);
    a.burn = 0;
  }
  for (ZomGas &g : horde.gas) g.t = -1;
  horde.turned.clear();
  horde.hand = false;
  horde.spoke = 0;
}

void Zombies::step(float dt) {
  Watch w(horde.ms[0], &horde.ms[2]);
  Horde &h = horde;
  h.tick++;
  h.sore = std::max(0.f, h.sore * (1 - 1.1f * dt) - .01f * dt);
  h.blows = std::max(0.f, h.blows - dt * 40);
  h.hear();
  h.told.erase(std::remove_if(h.told.begin(), h.told.end(), [](const vec4 &q) { return gTime - q.w > .25f || gTime < q.w; }), h.told.end());
  h.alive = 0;
  int bodies = 0;
  for (const Zom &a : h.z) h.alive += a.walks(), bodies += a.on;
  h.people(dt);
  h.turn(dt);
  if ((h.alive || night.hunting()) && !h.still) {  // the first ones need to know the way too, or nobody could ever be put anywhere
    zomNav.step(hero.p, dt);
    h.apart(dt);
    h.traffic(dt);
    for (int i = 0; i < Horde::ALL; i++) {
      Zom &a = h.z[i];
      if (!a.walks()) continue;
      if (a.st == ZS_DOWN || a.st == ZS_GETUP) {
        a.t += dt;
        a.shock = std::max(0.f, a.shock - dt);
        h.feelFire(a, i, dt);
        continue;
      }
      // Sixty decisions a second are plenty; far away thirty.
      const int every = dot(a.p - hero.p, a.p - hero.p) > 45 * 45 ? 4 : 2;
      if ((h.tick + i) % every == 0) h.think(a, i, dt * every);
    }
    h.grab(dt);
  }
  if (bodies) {
    h.limps(dt);
    for (int i = 0; i < Horde::ALL; i++)
      if (h.z[i].on && h.z[i].st >= ZS_DEAD) {
        h.fade(h.z[i], i, dt);
        if (h.z[i].on && h.z[i].burn > 0) h.feelFire(h.z[i], i, dt);
      }
  }
  h.bits(dt);
  h.gases(dt);
  h.picks(dt);
  if (h.alive > 7 && (h.murmur -= dt) < 0) {  // from farther off they are one single sound, coming from where most of them are
    vec3 mid;
    float n = 0;
    for (const Zom &a : h.z)
      if (a.walks() && a.st != ZS_RISE) {
        const float k = 1 / (6 + len(a.p - hero.p));
        mid += a.p * k;
        n += k;
      }
    if (n > 0) h.cry(h.r.chance(night.phase == NP_FRENZY ? .4f : .10f) ? SX_Z_HOWL : SX_Z_MURMUR, mid / n + vec3{0, 1, 0}, .30f + .5f * sat(h.alive / 60.f), h.r.r(.9f, 1.08f));
    h.murmur = h.r.r(2.4f, 3.8f);
  }
  zomTape.write(gTime);
}

// ---- hits ------------------------------------------------------------------------------
static float capsule(vec3 o, vec3 d, vec3 a, vec3 b, float r, float most) {  // where a ray meets a rounded stick, or most
  const vec3 ba = b - a, oa = o - a;
  const float bb = dot(ba, ba), bd = dot(ba, d), bo = dot(ba, oa), od = dot(d, oa), oo = dot(oa, oa);
  const float A = bb - bd * bd;
  float B = bb * od - bo * bd, C = bb * oo - bo * bo - r * r * bb, D = B * B - A * C;
  float t = most;
  if (A > 1e-9f && D >= 0) {
    t = (-B - sqrtf(D)) / A;
    const float y = bo + t * bd;
    if (y > 0 && y < bb) return t > 0 && t < most ? t : most;
  } else if (A > 1e-9f)
    return most;
  float best = most;
  for (const vec3 &c : {a, b}) {
    const vec3 q = o - c;
    const float e = dot(d, q), f = e * e - dot(q, q) + r * r;
    if (f < 0) continue;
    const float s = -e - sqrtf(f);
    if (s > 0 && s < best) best = s;
  }
  return best;
}

ZomHit Zombies::ray(vec3 o, vec3 d, float range) const {
  ZomHit h;
  h.t = range;
  struct Limb {
    ZomPart part;
    int a, b, lost;
    float r;
  };
  static const Limb T[] = {{ZP_CHEST, J_PELVIS, J_CHEST, 0, .175f}, {ZP_CHEST, J_CHEST, J_NECK, 0, .150f},
                           {ZP_ARM_L, J_SHL, J_ELL, ZL_ARM_L, .065f}, {ZP_ARM_L, J_ELL, J_HAL, ZL_ARM_L | ZL_FORE_L, .055f},
                           {ZP_ARM_R, J_SHR, J_ELR, ZL_ARM_R, .065f}, {ZP_ARM_R, J_ELR, J_HAR, ZL_ARM_R | ZL_FORE_R, .055f},
                           {ZP_LEG_L, J_HIPL, J_KNL, ZL_LEG_L, .095f}, {ZP_LEG_L, J_KNL, J_ANL, ZL_LEG_L | ZL_SHIN_L, .070f},
                           {ZP_LEG_R, J_HIPR, J_KNR, ZL_LEG_R, .095f}, {ZP_LEG_R, J_KNR, J_ANR, ZL_LEG_R | ZL_SHIN_R, .070f}};
  for (int i = 0; i < Horde::ALL; i++) {
    const Zom &a = horde.z[i];
    if (!a.on || a.st >= ZS_CORPSE) continue;
    const vec3 c = a.p + vec3{0, .95f * a.scale, 0}, q = c - o;
    const float along = dot(q, d), R2 = 1.55f * a.scale;
    if (along < -R2 || along > h.t + R2 || dot(q, q) - along * along > R2 * R2) continue;
    const Skel k = horde.skelOf(a);
    const float s = a.scale, fat = a.kind == ZK_BLOATER ? 1.9f : a.dress.body == ZY_FAT ? 1.35f : 1.f;
    if (!(a.lost & ZL_HEAD)) {
      const vec3 up = norm(k.j[J_HEAD] - k.j[J_NECK]);
      const float t = capsule(o, d, k.j[J_HEAD] - up * (.03f * s), k.j[J_HEAD] + up * (.07f * s), .115f * s, h.t);
      if (t < h.t) h.i = i, h.t = t, h.part = ZP_HEAD;
    }
    for (const Limb &l : T) {
      if (a.lost & l.lost) continue;
      const float t = capsule(o, d, k.j[l.a], k.j[l.b], l.r * s * (l.part == ZP_CHEST ? fat : 1), h.t);
      if (t < h.t) h.i = i, h.t = t, h.part = l.part;
    }
  }
  if (h.i < 0) h.t = 1e9f;
  else h.p = o + d * h.t;
  return h;
}

bool Zombies::hit(int i, ZomPart part, vec3 at_, vec3 dv, float dmg, int weapon, int by) { return horde.harm(i, part, at_, dv, dmg, weapon, by); }

void Zombies::blast(vec3 p, float radius, float power, int by) {
  Horde &h = horde;
  if (h.told.size() < 32) h.told.push_back({p.x, p.y, p.z, gTime});
  for (int i = 0; i < Horde::ALL; i++) {
    Zom &a = h.z[i];
    if (!a.on || a.st == ZS_ASH) continue;
    const vec3 c = h.chest(a), q = c - p;
    const float d = len(q);
    if (d > radius) continue;
    float k = 1 - d / radius;
    if (d > 1.2f && W.ray(p + vec3{0, .3f, 0}, norm(c - p - vec3{0, .3f, 0}), d, true) < d - .5f) k *= .25f;  // something stood in between
    const float dmg = power * k * (1.2f + 4.5f * k);
    const vec3 f = norm(q + vec3{0, .35f, 0}), dv = f * (power * (3.f + 12.f * k)) + vec3{0, 2.2f * k * power, 0};
    if (a.st == ZS_CORPSE) {  // even the dead dead
      if (k > .5f && gore > 1)
        for (int w : {ZL_ARM_L, ZL_LEG_R, ZL_HEAD}) if (h.r.chance(k * .6f)) h.sever(a, w, dv);
      if (k > .25f) h.limpen(a, dv * .6f, h.r.dir() * 3.f, true);
      continue;
    }
    a.char_ = std::min(1.f, a.char_ + k * power * .8f);
    if (k > .45f && gore > 1 && a.kind != ZK_BRUTE)
      for (int w : {ZL_ARM_L, ZL_ARM_R, ZL_LEG_L, ZL_LEG_R}) if (h.r.chance((k - .3f) * power * .9f)) h.sever(a, w, dv * .8f);
    if (k * power > .3f && h.r.chance(.5f)) a.burn = std::max(a.burn, h.r.r(3, 7)), a.by = by;
    const bool was = a.walks();
    const int kind = a.kind;
    // armour is no help against this
    a.hat -= dmg, a.vest -= dmg * .8f;
    if (!h.harm(i, ZP_CHEST, c, dv, dmg, WP_GRENADE, by) && was && a.on && a.walks() && k * power * 75 / ZOMS[kind].mass > .15f && a.st != ZS_DOWN && a.st != ZS_RISE) h.limpen(a, dv * std::min(1.f, 75 / a.s().mass), h.r.dir() * 3.f, false);
  }
}

void Zombies::burn(vec3 p, float radius, float dps, int by) {
  for (int i = 0; i < Horde::ALL; i++) {
    Zom &a = horde.z[i];
    if (!a.on || a.st == ZS_ASH) continue;
    const vec3 q = a.p - p;
    if (dot(flat(q), flat(q)) > radius * radius || q.y > 2.2f || q.y < -2.4f) continue;
    a.by = by;
    if (a.burn < 3) a.burn = horde.r.r(4.5f, 8);
    if (!a.walks()) continue;
    a.hp -= dps * DT;
    if (a.hp <= 0) horde.die(i, a.p + vec3{0, 1, 0}, a.v * .2f, WP_MOLOTOV, by, false);
  }
}

void Zombies::shock(int i, float seconds) {
  if (alive(i)) horde.z[i].shock = std::max(horde.z[i].shock, seconds);
}

int Zombies::nearest(vec3 p, float range, vec3 dir, float cone) const {
  int o = -1;
  float best = range;
  for (int i = 0; i < Horde::ALL; i++) {
    if (!horde.z[i].walks()) continue;
    const vec3 q = at(i) - p;
    const float d = len(q);
    if (d < best && (cone <= -1 || dot(q, dir) >= cone * d)) best = d, o = i;
  }
  return o;
}

vec3 Zombies::at(int i) const { return i < 0 || i >= Horde::ALL ? vec3{} : horde.chest(horde.z[i]); }
bool Zombies::alive(int i) const { return i >= 0 && i < Horde::ALL && horde.z[i].walks(); }
int Zombies::count() const { return horde.alive; }

void Zombies::noise(vec3 p, float loud) {
  if (!horde.alive) return;
  for (Zom &a : horde.z) {
    if (!a.walks() || dot(a.p - p, a.p - p) > loud * loud) continue;
    a.goal = p + vec3{horde.r.r(-2, 2), 0, horde.r.r(-2, 2)};
    a.goalT = 14;
    if (dot(p - hero.p, p - hero.p) < 5 * 5) a.hunts = true;
  }
}

// ---- the picture --------------------------------------------------------------------------
static float turnTo(float a, float b, float k) { return a + wrapPi(b - a) * k; }

void Zombies::draw(MB &, const Snap &s, const View &v) {
  Watch w(horde.ms[1], nullptr, .3f);
  const ZomTape::Frame *fa, *fb;
  float k;
  if (!zomTape.find(s.t, fa, fb, k)) return;
  const vec3 f = norm(v.at - v.eye);
  const float wide = std::min(.2f, cosf(std::min(1.5f, v.fov * 1.05f)));  // a generous cone; the renderer looks closer
  int ia = 0;
  for (int n = 0; n < fb->bodies; n++) {
    const ZomFrameBody &b = zomTape.body[(fb->body + n) % ZomTape::BODIES];
    while (ia < fa->bodies && zomTape.body[(fa->body + ia) % ZomTape::BODIES].slot < b.slot) ia++;
    const ZomFrameBody *a = &b;
    if (ia < fa->bodies)
      if (const ZomFrameBody &q = zomTape.body[(fa->body + ia) % ZomTape::BODIES]; q.slot == b.slot && q.id == b.id) a = &q;
    const float u = a == &b ? 1 : k;
    const vec3 p = lerp(a->p, b.p, u), e = p + vec3{0, 1, 0} - v.eye;
    const float d = len(e);
    if (d > 170 || (d > 4 && dot(e, f) < wide * d)) continue;
    const ZomDress &dress = zomTape.dress[b.dress];
    const Look &look = zomBodies.look[dress.body];
    auto mix = [u](uint8_t x, uint8_t y) { return lerp((float)x, (float)y, u) / 255; };
    ZomPose q;
    q.kind = b.kind;
    q.body = dress.body;
    q.lost = b.lost;
    q.seed = b.seed;
    q.move = (ZomMove)b.move;
    q.p = p;
    q.flinch = {b.fx / 127.f, 0, b.fz / 127.f};
    q.yaw = turnTo(a->yaw, b.yaw, u);
    q.phase = b.phase < a->phase - 100 ? b.phase : lerp(a->phase, b.phase, u);
    q.speed = lerp(a->speed, b.speed, u);
    q.reach = mix(a->reach, b.reach);
    q.lean = lerp((float)a->lean, (float)b.lean, u) / 127;
    q.a = a->move == b.move && a->a <= b.a ? mix(a->a, b.a) : b.a / 255.f;
    q.b = b.b;
    q.scale = b.scale;
    q.t = s.t;
    q.shock = b.shock / 1020.f;
    Skel sk;
    if (b.skel >= 0) {
      sk = zomTape.get(b.skel);
      if (a->skel >= 0 && a->skel != b.skel) {
        const Skel o = zomTape.get(a->skel);
        for (int i = 0; i < J_N; i++) sk.j[i] = lerp(o.j[i], sk.j[i], u);
      }
    } else
      sk = zomSkel(q, look);
    ZomLooks l;
    l.lost = b.lost;
    l.jaw = zomJaw(q);
    l.blood = gore <= 0 ? .06f : mix(a->blood, b.blood) * (gore > 1 ? 1 : .6f);
    l.char_ = mix(a->char_, b.char_);
    l.ash = mix(a->ash, b.ash);
    l.glow = mix(a->glow, b.glow) * 2;
    R.thin = 0;
    if (v.live && d < 7) {  // between the camera and the player: let him be seen through it
      const vec3 k = v.keep - v.eye, m = sk.j[J_CHEST] - v.eye;
      const float K = std::max(.1f, len(k)), at_ = dot(m, k) / K, off = len(m - k * (at_ / K));
      R.thin = at_ > K - .35f ? 0 : (int)(3.99f * smooth(.95f * b.scale, .55f * b.scale, off) * smooth(K - .35f, K - .8f, at_));
    }
    zomBodies.put(dress, sk, q.move == ZM_LIMP ? sk.j[J_PELVIS] : p, b.scale, l);
    R.thin = 0;
    if (b.move != ZM_RISE && b.ash < 128) fx.feet(sk, d);
    if (l.glow > .1f && !(b.lost & ZL_HEAD) && d > 7) {  // from farther off, two points
      const vec3 h = sk.j[J_HEAD], g = norm(sk.j[J_LOOK] - h);
      const float facing = dot(g, norm(v.eye - h));
      if (facing > .15f) {
        const vec3 col = b.kind == ZK_HERALD ? vec3{.12f, 1.1f, .35f} : b.kind == ZK_RUNNER || b.kind == ZK_SCREAMER ? vec3{1.1f, .30f, .06f} : vec3{.75f, .62f, .30f};
        const float night_ = smooth(.15f, .7f, gEnv.night()), g_ = l.glow * smooth(.15f, .6f, facing) * smooth(7, 13, d) * smooth(110, 60, d) * night_;
        const vec3 side = norm(cross(g, vec3{0, 1, 0})) * (.034f * b.scale);
        if (g_ > .02f)
          for (float o : {-1.f, 1.f}) fx.glint(h + g * (.115f * b.scale) + side * o + vec3{0, .02f * b.scale, 0}, .015f * b.scale, col * g_);
      }
    }
    if (b.kind == ZK_SKATER && b.move != ZM_LIMP && !(b.lost & ZL_LEGS)) {
      const float hop = q.a > 0 && b.move == ZM_WALK ? sinf(PI * q.a) : 0;
      R.inst(&life.boardMesh, mTrans(p + vec3{0, .105f + .24f * hop, 0}) * mQuat(qmul(qaxis({0, 1, 0}, -q.yaw), qaxis({0, 0, 1}, .5f * hop * cosf(q.a * PI)))));
    }
    if (b.kind == ZK_BRUTE && b.move == ZM_THROW && q.a < .58f && q.a > .16f) {  // the piece of street in his hands
      mat4 X = mTrans((sk.j[J_HAL] + sk.j[J_HAR]) * .5f + vec3{0, .12f, 0});
      X.m[0] = X.m[5] = X.m[10] = 2.9f;
      R.inst(&zomBodies.clod, X, {1.35f, 1.4f, 1.5f, 0});
    }
  }
  ia = 0;
  for (int n = 0; n < fb->bits; n++) {
    const ZomFrameBit &b = zomTape.bit[(fb->bit + n) % ZomTape::BITS];
    const ZomFrameBit *a = &b;
    for (int m = 0; m < fa->bits; m++) {  // nearly always the same place
      const ZomFrameBit &q = zomTape.bit[(fa->bit + (ia + m) % fa->bits) % ZomTape::BITS];
      if (q.id == b.id) {
        a = &q;
        ia = (ia + m + 1) % fa->bits;
        break;
      }
    }
    const float u = a == &b ? 1 : k;
    const vec3 p = lerp(a->p, b.p, u), e = p - v.eye;
    const float d = len(e);
    if (d > 80 || (d > 3 && dot(e, f) < wide * d)) continue;
    quat q = b.q;
    if (a != &b) {
      const float c = a->q.x * b.q.x + a->q.y * b.q.y + a->q.z * b.q.z + a->q.w * b.q.w, m = c < 0 ? -u : u;
      q = qnorm({a->q.x * (1 - u) + b.q.x * m, a->q.y * (1 - u) + b.q.y * m, a->q.z * (1 - u) + b.q.z * m, a->q.w * (1 - u) + b.q.w * m});
    }
    mat4 X = mTrans(p) * mQuat(q);
    if (b.pick) {
      const GpuMesh *m = b.what == ZomPick::AMMO ? &zomBodies.ammo : b.what == ZomPick::CASH ? &zomBodies.cash : &zomBodies.med;
      R.inst(m, mTrans(p + vec3{0, .10f + .05f * sinf(s.t * 2.6f + b.id), 0}) * mQuat(q));
      if (d < 30) fx.glint(p + vec3{0, .30f, 0}, .03f, vec3{.9f, .8f, .5f} * (.35f + .25f * sinf(s.t * 4 + b.id)));
      continue;
    }
    if (b.what == ZomBit::LIMB) {
      const ZomDress &dress = zomTape.dress[b.dress];
      Skel r = ZomBodies::rest(zomBodies.look[dress.body]);
      for (vec3 &j : r.j) j = p + qrot(q, (j - b.c) * b.scale);
      ZomLooks l;
      l.lost = 0;
      l.jaw = .5f;
      l.blood = gore > 1 ? .8f : .3f;
      l.char_ = b.char_ / 255.f;
      l.glow = 0;
      zomBodies.put(dress, r, p, b.scale, l, b.only);
    } else if (b.what == ZomBit::LID)
      R.inst(&zomBodies.lid, X);
    else if (b.what == ZomBit::BOARD)
      R.inst(&life.boardMesh, X);
    else {
      const float z = fabsf(b.scale);
      for (int i = 0; i < 12; i++)
        if (i % 4 != 3) X.m[i] *= z;
      R.inst(&zomBodies.clod, X, b.scale < 0 ? vec4{3.2f, 2.4f, 2.2f, 0} : b.what == ZomBit::ROCK ? vec4{1.35f, 1.4f, 1.5f, 0} : vec4{1, 1, 1, 0});
    }
  }
}

// ---- scripts ---------------------------------------------------------------------------------
static std::string scripted(const tools::Args &a) {
  Horde &h = horde;
  const std::string what = a.str(0);
  Rng &r = h.r;
  auto kindOf = [](const std::string &s) {
    for (int k = 0; k < ZK_N; k++)
      if (s == ZOMS[k].name) return k;
    return -1;
  };
  if (what == "clear") return zombies.clear(), "";
  if (what == "crumble") return zombies.crumble(), "";
  if (what == "freeze") return h.still = a.num(1, 1) > 0, "";
  if (what == "alone") return h.alone = a.num(1, 1) > 0, "";
  if (what == "gore") return zombies.gore = (float)a.num(1), "";
  if (what == "gas") return h.gas[0].p = hero.p + yawDir(hero.yaw) * 4.f, h.gas[0].t = 0, h.gas[0].r = 3.1f, "";
  if (what == "hit") {  // zombies hit <head|chest|arml|armr|legl|legr> <damage> [how many, the nearest first]
    static const char *P[] = {"head", "chest", "arml", "armr", "legl", "legr"};
    int part = -1;
    for (int k = 0; k < ZP_N; k++)
      if (a.str(1) == P[k]) part = k;
    if (part < 0) return "no such part";
    static std::vector<int> done;
    done.clear();
    for (int n = (int)a.num(3, 1); n > 0; n--) {
      int o = -1;
      float best = 1e9f;
      for (int i = 0; i < Horde::ALL; i++)
        if (const float d = len(h.z[i].p - hero.p); h.z[i].walks() && d < best && std::find(done.begin(), done.end(), i) == done.end()) best = d, o = i;
      if (o < 0) break;
      done.push_back(o);
      const Skel k = h.skelOf(h.z[o]);
      static const int J[] = {J_HEAD, J_CHEST, J_ELL, J_ELR, J_KNL, J_KNR};
      zombies.hit(o, (ZomPart)part, k.j[J[part]], norm(flat(h.z[o].p - hero.p)) * 2.2f, (float)a.num(2), WP_PISTOL, DR_PLAYER);
    }
    return "";
  }
  if (what == "burn") {
    for (Zom &q : h.z)
      if (q.walks()) q.burn = r.r(6, 9), q.by = DR_PLAYER;
    return "";
  }
  if (what == "blast") return zombies.blast(hero.p + yawDir(hero.yaw) * (float)a.num(1, 8), (float)a.num(2, 6), (float)a.num(3, 1), DR_PLAYER), "";
  if (what == "parade") {  // zombies parade <first body> <how many> <dist>: next to each other, standing still
    const vec3 f = yawDir(hero.yaw), s = vec3{-f.z, 0, f.x};
    const int n = (int)a.num(2, 8), b0 = (int)a.num(1, 0);
    for (int i = 0; i < n && b0 + i < ZY_N; i++) {
      const int b = b0 + i, kind = b == ZY_SKATER ? ZK_SKATER : b == ZY_BLOATER ? ZK_BLOATER : b == ZY_RIOT ? ZK_RIOT : b == ZY_BRUTE ? ZK_BRUTE : b == ZY_SCREAMER ? ZK_SCREAMER : b == ZY_HERALD ? ZK_HERALD : ZK_SHAMBLER;
      vec3 p = hero.p + f * (float)a.num(3, 6) + s * ((i - (n - 1) * .5f) * (float)a.num(4, 1.25));
      p.y = W.ground(p.x, p.z, hero.p.y + 1).y;
      if (Zom *q = h.spawn(kind, p, hero.yaw + PI, b)) q->reach = (i & 1) * .7f, q->sees = true;
    }
    h.hand = h.still = true;
    return "";
  }
  if (what == "rise") {  // zombies rise <kind> <dist> <0 manhole, 1 earth, 2 stairs, 3 over an edge>
    vec3 p = hero.p + yawDir(hero.yaw) * (float)a.num(2, 5);
    p.y = W.ground(p.x, p.z, hero.p.y + 1).y;
    const int k = kindOf(a.str(1));
    if (k < 0) return "no such kind of zombie";
    if (Zom *q = h.spawn(k, p, hero.yaw + PI)) h.burstOut(*q, (int)a.num(3, 0));
    h.hand = true;
    return "";
  }
  if (what == "hunt") {  // zombies hunt <heat>: they come by themselves, as far as the night lets them
    const float heat = (float)a.num(1);  // below 0: no more
    night.phase = heat < 0 ? NP_DAY : NP_HUNT;
    night.t = 45;
    night.heat = std::max(0.f, heat);
    return "";
  }
  if (what == "aim") {  // zombies aim <n>: does a shot at a part of the nearest n hit that part, or at least that one?
    std::string bad;
    int left = (int)a.num(1, 1);
    for (int i = 0; i < Horde::ALL && left > 0; i++) {
      if (!h.z[i].walks()) continue;
      left--;
      const Skel k = h.skelOf(h.z[i]);
      static const int J[] = {J_HEAD, J_CHEST};
      for (int q = 0; q < 2; q++) {
        const vec3 o = k.j[J[q]] + r.dir() * 3.f, d = norm(k.j[J[q]] - o);
        const ZomHit x = zombies.ray(o, d, 10);
        if (x.i < 0 || (x.i == i && x.t > 3.2f) || !(len(x.p - o) <= 3.2f)) bad += fmt(" %d:%d>%d %.2f", i, q, x.i, x.t);
      }
    }
    return bad.empty() ? "" : "shots went past:" + bad;
  }
  if (what == "come") {  // the way they would at night
    int k = kindOf(a.str(1));
    for (int n = (int)a.num(2), t = 0; n > 0 && t < 4000; t++) {
      const int was = h.ids;
      h.arrive(k < 0 ? h.pickKind() : k);
      if (h.ids != was) n--;
    }
    h.hand = true;
    return "";
  }
  const int kind = kindOf(what);
  if (kind < 0 && what != "mix") return "no such kind of zombie";
  const int n = (int)a.num(1);
  const float dist = (float)a.num(2, 12);
  for (int i = 0; i < n; i++) {
    static const int Q[] = {ZK_SHAMBLER, ZK_RUNNER, ZK_CRAWLER, ZK_SHAMBLER, ZK_BLOATER, ZK_SCREAMER, ZK_SHAMBLER, ZK_RIOT, ZK_SKATER, ZK_SHAMBLER, ZK_RUNNER, ZK_BRUTE, ZK_SHAMBLER, ZK_HERALD, ZK_SHAMBLER, ZK_RIOT};
    const int k = kind >= 0 ? kind : i >= 16 && (Q[i % 16] == ZK_HERALD || (Q[i % 16] == ZK_BRUTE && i >= 32)) ? (int)ZK_SHAMBLER : Q[i % 16];
    for (int t = 0; t < 40; t++) {
      const float w = n == 1 || h.alone ? r.r(-.02f, .02f) * std::min(n, 8) : r.r(-.55f, .55f) * (1 + t * .06f), d = n == 1 ? dist : dist * r.r(.75f, 1.3f) + i * .10f;
      vec3 p = hero.p + yawDir(hero.yaw + w) * d, nn;
      p.y = W.ground(p.x, p.z, hero.p.y + 1.5f).y;
      vec3 q = p;
      if (t < 39 && W.collide(q, .4f, .4f, 1.7f, nn)) continue;
      if (Zom *z = h.spawn(k, p, atan2f(hero.p.z - p.z, hero.p.x - p.x))) z->hunts = true;
      break;
    }
  }
  h.hand = true;
  return "";
}

void Zombies::init() {
  zomBodies.init();
  zomTape.clear();
  zomNav.reset();
  clear();
  // zombies <kind|mix> <n> [dist] | clear | crumble | freeze 0/1 | alone 0/1 (nobody else interests them) | gore 0..2 | gas | burn | blast [dist radius power]
  // zombies hit <head|chest|arml|armr|legl|legr> <damage> [n] | parade <body> <n> [dist gap] | come <kind|mix> <n> | rise <kind> <dist> <how> | hunt <heat> | aim <n>
  tools::command("zombies", scripted);
  tools::report("zombies", [] { return fmt("%d", horde.alive); });
  tools::report("corpses", [] {
    int n = 0;
    for (const Zom &a : horde.z) n += a.on && a.st >= ZS_DEAD;
    return fmt("%d", n);
  });
  tools::report("zombie", [] {  // the nearest one
    static const char *S[] = {"rise", "roam", "strike", "hold", "climb", "air", "feed", "scream", "throw", "charge", "speak", "down", "getup", "dead", "corpse", "ash"};
    const int i = zombies.nearest(hero.p, 1e6f);
    if (i < 0) return std::string("null");
    const Zom &a = horde.z[i];
    return std::string(fmt("{\"kind\":\"%s\",\"state\":\"%s\",\"hp\":%.2f,\"lost\":%d,\"dist\":%.2f,\"x\":%.2f,\"y\":%.2f,\"z\":%.2f}", ZOMS[a.kind].name, S[a.st], a.hp, a.lost, len(a.p - hero.p), a.p.x, a.p.y, a.p.z));
  });
  tools::report("zombieMs", [] { return fmt("[%.3f,%.3f,%.3f]", horde.ms[0], horde.ms[1], horde.ms[2]); });
  tools::report("zombieHeld", [] { return fmt("%d", horde.holders); });
}
