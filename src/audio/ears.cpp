// GRIDLOCK '02 - what the listener hears of the world
#include "audio/ears.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>

#include "core/math.h"
#include "core/random.h"
#include "render/view.h"
#include "map/layout.h"
#include "map/jersey.h"
#include "map/blocks.h"
#include "world/solids.h"
#include "world/props.h"
#include "world/world.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"
#include "vehicles/bike_build.h"
#include "audio/synth.h"
#include "audio/noises.h"
#include "audio/engines.h"
#include "audio/horns.h"
#include "audio/sirens.h"
#include "audio/band.h"
#include "audio/mixer.h"
#include "audio/audio.h"

float Ears::hidden(vec3 p) const {
  vec3 d = p - eye;
  float L = len(d);
  return L < 3 ? 0.f : W.ray(eye, d / L, L - 1.6f) < L - 1.7f ? 1.f : 0.f;
}

// How far a one-shot carries, in metres to half its loudness.
float Ears::reach(int s) {
  switch (s) {
    case SX_BOOM:
      return 65;
    case SX_SHOT:
      return 38;
    case SX_SMG:
      return 32;
    case SX_WAIL:
      return 170;
    case SX_BLAST:
      return 70;
    case SX_HUNTING:
    case SX_ROCKET:
      return 60;
    case SX_MAGNUM:
    case SX_SHOTGUN:
    case SX_AUTOSHOT:
      return 46;
    case SX_RIFLE:
    case SX_MINIGUN:
      return 38;
    case SX_THUMP:
    case SX_FWOOM:
    case SX_SAW_REV:
      return 20;
    case SX_NAIL:
    case SX_FLAME:
    case SX_ARC:
      return 14;
    case SX_CASING:
      return 2.5f;
    case SX_PUMP:
    case SX_SHELL:
    case SX_CLIP_OUT:
    case SX_CLIP_IN:
    case SX_BOLT:
    case SX_CYLINDER:
    case SX_PIN:
    case SX_BOUNCE:
    case SX_SPIN:
      return 5;
    case SX_ROLLDOWN:
    case SX_CRASH:
      return 22;
    case SX_GLASS:
    case SX_SCREAM:
    case SX_WHISTLE:
      return 15;
    case SX_BACKFIRE:
      return 18;
    case SX_HORN:
      return 30;
    case SX_STEP:
    case SX_STEP_SOFT:
    case SX_STEP_METAL:
    case SX_STEP_WOOD:
    case SX_STEP_WET:
      return 3.2f;
    case SX_CLICK:
    case SX_RELOAD:
    case SX_SWING:
      return 5;
    case SX_BLOWOUT:
    case SX_BREAK_BRICK:
    case SX_BREAK_STONE:
    case SX_BREAK_WOOD:
      return 20;
    case SX_TIMBER:
      return 28;
    case SX_CHATTER:
      return 7;
    case SX_PHONE:
      return 14;
    default:
      return 11;
  }
}

// Turns one entry of the diary into something to play.
void Ears::tell(const Audio::Note &q, const Snap &s, float slow, bool rp) {
  if (!isShotSound(q.sfx) && !(q.sfx >= SX_FLAME && q.sfx <= SX_SPIN) && q.where != Audio::AT_SCREEN) {
    for (Audio::Note &o : lately)
      if (o.sfx == q.sfx && fabsf(q.t - o.t) < .07f && dot(o.p - q.p, o.p - q.p) < 4) {
        if (q.vol < o.vol * 1.4f) {
          o.t = q.t;
          return;
        }
        o.t = -9;
      }
    lately[late++ & 7] = q;
  }  // the same thing knocking again at once is one knock
  float vol = q.vol, pn = q.pan, dull = 0, wait = 0, pitch = q.pitch;
  int sfx = q.sfx, var = -1;
  const bool world = q.where == Audio::AT_PLACE || (rp && q.where == Audio::AT_HERO);
  if (world && isShotSound(sfx)) vol *= .8f;
  if (world) {
    float d = std::max(0.f, len(q.p - eye) - (rp ? 2.f : 4.f)), rf = reach(sfx);
    vol *= fall(d, rf);
    if (vol < .004f) return;
    pn = pan(q.p) * smooth(1, 8, d + 2);
    dull = sat((d - 12) / 260) * .8f;
    if (d > 5 && hidden(q.p + vec3{0, .6f, 0}) > 0) {
      dull += .30f;
      vol *= .72f;
    }
    if (d > 12) wait = d / 340;
  }
  if (sfx == SX_SKID || sfx == SX_SCRAPE_CAR || sfx == SX_SCRAPE) {
    int b = -1;
    float bd = 6;
    for (int i = 0; i < VEH_MAX; i++)
      if (tr[i].seen) {
        float d = len(s.veh_[i].p - q.p);
        if (d < bd) {
          bd = d;
          b = i;
        }
      }
    if (sfx != SX_SCRAPE || (b >= 0 && q.where == Audio::AT_PLACE)) {
      if (b >= 0) {
        float &e = sfx == SX_SKID ? tr[b].skid : tr[b].scrape;
        e = std::max(e, sat(q.vol * (sfx == SX_SKID ? 1.7f : 1.5f)));
      }
      return;
    }
  }  // sliding and scraping are kept up by the vehicle itself
  if (world && (sfx == SX_HORN || sfx == SX_SHOUT || sfx == SX_SCREAM || sfx == SX_FLUTTER)) {
    if (sfx == SX_HORN)
      for (const Track &t : tr)
        if (t.seen && t.d < 60 && dot(t.p - q.p, t.p - q.p) < 30) return;  // this near the car blows its own
    if (sfx == SX_SCREAM)
      for (int i = 0; i < NPC_N; i++)
        if (who[i].id >= 0 && dot(s.npc[i].p - q.p, s.npc[i].p - q.p) < 2) {
          who[i].cry = -1;
          who[i].quiet = 5;
          screamT = .6f;
        }  // and does not cry out a second time by himself
    if (!(sfx == SX_HORN ? horns : sfx == SX_FLUTTER ? wings : voices).take(vol > .28f ? 1.5f : 0)) return;
  } else if (world && (sfx == SX_CRASH || sfx == SX_THUD || sfx == SX_GLASS) && !bangs.take(vol > .4f ? 3.f : 0))
    return;
  else if (sfx == SX_RICO && !sparks.take())
    return;
  const float lp = slow * pitch;
  auto go = [&](int f, float v, float pa, float pi, float w, int k) {
    if (world) {
      v /= sqrtf(1 + busy);
      busy += v * v * 1.6f;
    }
    snd.push({f, k, v, pa, pi, dull, (int)((wait + w) / slow * Audio::SR), !world});
  };
  switch (sfx) {
    case SX_CHEER:
    case SX_OOH:
      go(sfx, vol, clampf(pn - .7f, -1, 1), lp, 0, 0);
      go(sfx, vol, clampf(pn + .7f, -1, 1), lp * .97f, .011f, 1);
      return;
    case SX_SHOUT:
    case SX_SCREAM: {
      const bool hi = pitch > 1.2f;
      const int n = sfx == SX_SHOUT ? Noises::VOX : 4;
      var = (hi ? n : 0) + r.i(n);
      go(sfx, vol, pn, (hi ? pitch / 1.6f : pitch) * slow * r.r(.95f, 1.06f), 0, var);
      return;
    }
    case SX_CRASH: {
      const int c = q.vol < .5f ? 0 : q.vol < .85f ? 2 : 4;
      go(sfx, vol * (c == 0 ? .75f : c == 2 ? 1.f : 1.25f), pn, lp, 0, c + r.i(2));
      if (c >= 2) {
        go(SX_DEBRIS, vol * .45f, pn, r.r(.9f, 1.1f) * slow, .12f, -1);
        if (r.chance(c == 4 ? .9f : .45f)) go(SX_GLASS, vol * .5f, pn, r.r(.9f, 1.1f) * slow, .015f, -1);
      }
      return;
    }
    case SX_RICO:
      go(sfx, vol, pn, lp, 0, r.chance(.22f) ? 3 + r.i(2) : r.i(3));
      return;  // most bullets only chip the wall, one in five sings
    case SX_BOOM:
      go(sfx, vol, pn, lp, 0, -1);
      go(SX_DEBRIS, vol * .5f, pn - .2f, .8f * slow, .55f, -1);
      go(SX_DEBRIS, vol * .35f, pn + .25f, 1.05f * slow, 1.1f, -1);
      go(SX_GLASS, vol * .4f, pn, .9f * slow, .05f, -1);
      return;
    default:
      go(sfx, vol, pn, lp, 0, var);
  }
}

// A vehicle's state from two pictures of it. Cars on rails have no engine of their own, so they get a gearbox here.
void Ears::drive(Track &t, const VehS &v, float dt) {
  const VehSpec &q = VEH[v.kind];
  const MotorSpec &m = MOTOR[v.kind];
  if (t.gen != v.gen || !t.seen) {
    t = Track();
    t.gen = v.gen;
    t.p = v.p;
    t.rpm = m.idle;
  }
  t.seen = true;
  if (dt > 1e-4f) {
    vec3 nv = (v.p - t.p) / dt;
    if (len(nv) > 120) nv = t.v;
    const float k = 1 - expf(-14 * dt), o = t.sp;
    t.v = lerp(t.v, nv, k);
    t.sp = len(flat(t.v));
    t.still = t.sp < 1.5f ? t.still + dt : 0;
    t.lean = v.lights & VL_HORN ? t.lean + dt : 0;
    t.acc = damp(t.acc, (t.sp - o) / dt, 5, dt);
    t.p = v.p;
    t.pedal = damp(t.pedal, fabsf(v.ex[BX_CRANK] - t.crank) / dt, 6, dt);
    t.crank = v.ex[BX_CRANK];
    t.skid = std::max(0.f, t.skid - dt * 3);
    t.scrape = std::max(0.f, t.scrape - dt * 3.5f);
  }
  if (v.gear >= 0) {
    t.shift = t.gear != v.gear && t.gear > 0 && v.gear > 1;
    t.gear = v.gear;
    t.rpm = v.rpm;
    t.load = v.engine ? sat(fabsf(v.thr)) : 0;
    return;
  }
  const float want = t.acc > .25f ? .34f + t.acc * .20f : t.acc < -.6f ? 0 : .13f + .22f * sat(t.sp / q.vmax);
  t.load = damp(t.load, sat(want), 5, dt);
  static const float G[6] = {.15f, .28f, .44f, .63f, .82f, 1.05f};
  auto at = [&](int g) { return m.red * t.sp / (q.vmax * G[g]); };
  if (t.gear < 5 && at(t.gear) > m.red * lerp(.44f, .74f, t.load))
    t.gear++;
  else if (t.gear > 0 && at(t.gear - 1) < m.red * lerp(.34f, .52f, t.load))
    t.gear--;
  t.rpm = damp(t.rpm, std::max(m.idle * (1 + .5f * t.load * (t.sp < 2)), at(t.gear)), 9, dt);
}

void Ears::hear(const Snap &s, vec3 from, vec3 look, bool rp, bool paused, float rate, const std::function<bool(int)> &woman) {
  Scene &o = snd.post.put();
  o = Scene();
  eye = from;
  vec3 f = norm(flat(look));
  right = {-f.z, 0, f.x};
  float dt = s.t - lastT;
  const float t0 = lastT;
  if (dt < 0 || dt > .25f) dt = 0;
  lastT = s.t;
  tick++;
  for (Ration *q : {&horns, &voices, &wings, &bangs, &sparks}) q->fill(dt);
  busy *= expf(-2.2f * dt);
  const float slow = rp ? clampf(powf(rate, .62f), .34f, 1) : 1, cold = paused ? 0.f : 1.f;
  o.slow = slow;
  o.tape = rp ? .72f : paused ? .5f : 1;
  o.dread = paused || away ? 0.f : gEnv.dread * (.35f + .65f * gEnv.dark);
  o.faint = rp || paused || away || hero.dead ? 0.f : smooth(.34f, .08f, hero.hp);
  o.master = away ? 0 : paused ? .36f : .85f;
  const bool own = (s.mode == PM_CAR || s.mode == PM_BIKE) && s.veh >= 0 && s.veh_[s.veh].kind >= 0, brd = s.mode == PM_BOARD;
  const float sp = len(s.vel);

  // vehicles
  for (int i = 0; i < VEH_MAX; i++) {
    const VehS &c = s.veh_[i];
    if (c.kind < 0 || len(c.p - eye) > 480) {
      tr[i].seen = false;
      continue;
    }
    drive(tr[i], c, dt);
  }
  if (rp != wasReplay) {
    wasReplay = rp;
    snd.told = rp ? snd.told : snd.notes;
  }
  if (!rp) {
    for (long i = std::max(snd.told, snd.notes - Audio::NOTES); i < snd.notes; i++) tell(snd.note[i % Audio::NOTES], s, slow, false);
    snd.told = snd.notes;
  } else {
    for (long i = std::max(snd.told, snd.notes - Audio::NOTES); i < snd.notes; i++)
      if (snd.note[i % Audio::NOTES].where == Audio::AT_SCREEN) tell(snd.note[i % Audio::NOTES], s, 1, false);
    snd.told = snd.notes;
    if (dt > 0)
      for (long i = std::max(0L, snd.notes - Audio::NOTES); i < snd.notes; i++) {
        const Audio::Note &q = snd.note[i % Audio::NOTES];
        if (q.t > t0 && q.t <= s.t && q.where != Audio::AT_SCREEN) tell(q, s, slow, true);
      }
  }
  rides(o, s, own, rp, slow, cold);
  people(o, s, dt, slow, own, woman);
  place(o, s, brd, cold);
  wireless(o, s, own, rp);
  overhead(o, s, dt, slow, own && !rp, cold);
  if (own) {
    o.hum *= .55f;
    o.crowd *= .40f;
    o.subway = 0;
    for (float *q : {&o.birds, &o.leaves, &o.pigeons, &o.gulls, &o.crickets}) *q *= .6f;
  }
  if (title) {
    o.theme = 1;
    o.boom = 0;
    o.hum *= .6f;
    o.crowd *= .5f;
  }  // at the wheel the engine and the radio come first

  // the board, as it always sounded: speed, ground and grinding
  if (brd && !paused) {
    const bool gr = s.flags & SNF_GROUND;
    o.roll = gr ? sp * slow : 0;
    const Ground g = W.ground(s.pos.x, s.pos.z, s.pos.y + .1f);
    const bool plaza = fabsf(s.pos.x) < 44 && s.pos.z > 11 && s.pos.z < 45.5f;
    if (gr)
      ground = g.surf == SF_WOOD                                                      ? 3
               : g.surf == SF_METAL                                                   ? 4
               : g.surf == SF_BRICK                                                   ? 5
               : g.surf != SF_CONCRETE && g.surf != SF_ASPHALT                        ? 0
               : plaza                                                                ? s.pos.x < 0 ? 2 : 0
               : s.pos.y > terrainY(s.pos.x, s.pos.z) + .05f || g.surf == SF_CONCRETE ? 1
                                                                                      : 0;
    o.under = ground;
    o.grind = s.flags & SNF_GRIND ? sat(sp / 6) * slow + .2f : 0;
    o.grindMetal = s.flags & SNF_METAL ? 1.f : 0.f;
    o.air = !(s.flags & (SNF_GROUND | SNF_GRIND | SNF_BAIL)) ? sat(sp / 8) : 0;
  }
  // wind in the ears: falling, flying off a ramp, or a motorcycle at speed
  dive = damp(dive, s.mode == PM_FOOT || s.mode == PM_RAGDOLL || (own && s.mode == PM_BIKE) ? sat((-s.vel.y - 5) / 22) : 0, 6, dt);
  o.fall = (dive + (own && s.mode == PM_BIKE ? .35f * sat((sp - 9) / 40) * sat((sp - 9) / 40) : 0)) * cold;
  if (s.mode == PM_SWIM && !paused) {
    strokeT -= dt * (.55f + sp * .5f);
    if (strokeT < 0) {
      strokeT = .80f;
      snd.push({SX_STROKE, -1, .20f + .10f * sat(sp / 2), r.r(-.3f, .3f), r.r(.9f, 1.12f) * slow, 0, 0, true});
    }
  }
  snd.post.send();
}

void Ears::rides(Scene &o, const Snap &s, bool own, bool rp, float slow, float cold) {
  for (int i = 0; i < VEH_MAX; i++) {
    Track &t = tr[i];
    if (!t.seen) {
      t.score = 0;
      continue;
    }
    const VehS &c = s.veh_[i];
    const bool big = c.kind == VK_TRUCK || c.kind == VK_BUS;
    t.d = len(c.p + vec3{0, .8f, 0} - eye);
    const float d = std::max(0.f, t.d - VEH[c.kind].half.x), a = fall(d, big                                           ? 11.f
                                                                         : c.kind == VK_MUSCLE || c.kind == VK_CHOPPER ? 10.f
                                                                                                                       : 7.5f) *
                                                                 smooth(170, 110, d);
    if ((i + tick) % 7 == 0) t.wall = t.d < 180 ? hidden(c.p + vec3{0, 1, 0}) : 1;
    const bool lit = c.lights & VL_HORN;
    if (!lit)
      t.horn = 0;
    else if (t.lean > 1.2f && t.d < 60)
      t.horn = 1;
    else if (!t.horn)
      t.horn = (own && i == s.veh) || (t.d < 60 && (!c.engine || (c.lights & VL_LEFT && c.lights & VL_RIGHT) || horns.take(t.d < 16 ? 1.5f : 0))) ? 1 : -1;
    t.score = a * (1 - .45f * t.wall) *
              ((c.engine ? .35f + .65f * std::max(t.load, sat(t.sp / 14)) : .15f * sat(t.sp / 3)) + (t.horn > 0 ? 2.f : 0) + t.skid + t.scrape);
    t.p = c.p;
  }
  static uint32_t slot[Audio::RIDES] = {};
  const int me = own ? s.veh : -1;
  slot[0] = me >= 0 ? s.veh_[me].gen : 0;
  auto idx = [&](uint32_t g) {
    if (g)
      for (int i = 0; i < VEH_MAX; i++)
        if (tr[i].seen && tr[i].gen == g) return i;
    return -1;
  };
  int best[Audio::RIDES - 1];
  int nb = 0;
  for (int k = 1; k < Audio::RIDES; k++)
    if (int i = idx(slot[k]); i >= 0) tr[i].score *= 1.4f;
  for (int n = 0; n < Audio::RIDES - 1; n++) {
    int b = -1;
    for (int i = 0; i < VEH_MAX; i++) {
      if (!tr[i].seen || i == me || tr[i].score < .0012f || (b >= 0 && tr[i].score <= tr[b].score)) continue;
      bool had = false;
      for (int j = 0; j < nb; j++) had |= best[j] == i;
      if (!had) b = i;
    }
    if (b < 0) break;
    best[nb++] = b;
  }
  for (int k = 1; k < Audio::RIDES; k++) {
    bool keep = false;
    for (int j = 0; j < nb; j++) keep |= slot[k] == tr[best[j]].gen;
    if (!keep) slot[k] = 0;
  }
  for (int j = 0; j < nb; j++) {
    bool in = false;
    for (int k = 1; k < Audio::RIDES; k++) in |= slot[k] == tr[best[j]].gen;
    for (int k = 1; !in && k < Audio::RIDES; k++)
      if (!slot[k]) {
        slot[k] = tr[best[j]].gen;
        in = true;
      }
  }
  const float wet = gEnv.wet;
  for (int k = 0; k < Audio::RIDES; k++) {
    const int i = idx(slot[k]);
    if (i < 0) continue;
    const Track &t = tr[i];
    const VehS &c = s.veh_[i];
    const bool mine = k == 0;
    RideIn &q = o.ride[k];
    q.key = t.gen;
    q.kind = c.kind;
    q.own = mine && !rp;
    q.engine = c.engine && waterY(c.p.x, c.p.z) < c.p.y + .5f;
    q.rpm = t.rpm;
    q.load = t.load;
    q.speed = t.sp;
    q.slip = std::max(t.skid, smooth(.30f, 1.0f, c.slide) * sat(t.sp / 4 + sat((t.rpm - 2500) / 3000)) * (VEH[c.kind].cls == VC_CAR));
    q.scrape = t.scrape;
    q.pedal = t.pedal;
    q.spray = wet;
    q.horn = t.horn > 0;
    q.beep = c.lights & VL_REVERSE;
    if (mine && !rp) {
      q.gain = c.kind == VK_SPORTBIKE ? .44f : c.kind == VK_SPORT ? .50f : c.kind == VK_MUSCLE ? .60f : .85f;
      q.dull = 0;
      if (tr[i].shift && VEH[c.kind].cls == VC_CAR && cold > 0) snd.push({SX_SHIFT, -1, .10f + .10f * t.load, r.r(-.15f, .15f), r.r(.8f, .95f), 0, 0, true});
    } else {
      float d = std::max(0.f, t.d - VEH[c.kind].half.x), big = c.kind == VK_TRUCK || c.kind == VK_BUS        ? 11.f
                                                               : c.kind == VK_MUSCLE || c.kind == VK_CHOPPER ? 10.f
                                                                                                             : 7.5f;
      q.gain = .85f * fall(d, q.horn ? 16.f : big) * smooth(170, 110, d);
      q.pan = pan(c.p);
      q.dull = sat(sat((d - 10) / 200) * .7f + .28f * t.wall);
    }
    q.gain *= cold * (mine && !rp ? .72f + .28f * powf(cold, 2) : 1);
    vec3 u = norm(c.p - eye);
    const float away = q.own ? 0 : dot(t.v - (own && !rp ? s.vel : vec3{}), u);
    q.dop = clampf(340 / (340 + away), .75f, 1.35f) * slow;
    if (mine || t.d < 25) {
      Ground g = W.ground(c.p.x, c.p.z, c.p.y + .4f);
      q.soft = g.surf == SF_GRASS || g.surf == SF_DIRT ? 1.f : 0.f;
    }
    q.deck = onBridge(c.p) ? 1.f : 0.f;
  }
  {
    float sum = 0;
    for (int k = 1; k < Audio::RIDES; k++) sum += o.ride[k].gain * o.ride[k].gain;
    if (const float most = me >= 0 && !rp ? .78f : 1.2f; (sum = sqrtf(sum)) > most)
      for (int k = 1; k < Audio::RIDES; k++) o.ride[k].gain *= most / sum;
  }  // a pack of cars at his bumper never covers his own engine
  int sb[3] = {-1, -1, -1};
  for (int n = 0; n < 3; n++)
    for (int i = 0; i < VEH_MAX; i++)
      if (tr[i].seen && s.veh_[i].lights & VL_SIREN && i != sb[0] && i != sb[1] && (sb[n] < 0 || tr[i].d < tr[sb[n]].d)) sb[n] = i;
  static uint32_t wail[3] = {};
  for (uint32_t &w : wail) {
    bool in = false;
    for (int n = 0; n < 3; n++)
      if (sb[n] >= 0 && tr[sb[n]].gen == w) {
        in = true;
        sb[n] = -1;
      }
    if (!in) w = 0;
  }
  for (int n = 0; n < 3; n++)
    if (sb[n] >= 0)
      for (uint32_t &w : wail)
        if (!w) {
          w = tr[sb[n]].gen;
          break;
        }
  float all = 0;
  for (int k = 0; k < 3; k++)
    if (int i = idx(wail[k]); i >= 0) {
      const Track &t = tr[i];
      SirenIn &q = o.siren[k];
      const bool mine = i == me && !rp;
      q.key = t.gen;
      q.gain = (mine ? .075f : .085f * powf(fall(t.d, 30), .6f)) * (1 - .8f * smooth(2, 5, t.still)) * cold;
      all += q.gain * q.gain;
      q.pan = mine ? 0 : pan(t.p);
      q.near = mine ? s.veh_[i].lights & VL_HORN : t.d < 42 && t.still < 1;
      q.dull = mine ? .12f : sat(sat(t.d / 420) * .7f + .30f * t.wall);
      q.dop = clampf(340 / (340 + (mine ? 0 : dot(t.v - (own ? s.vel : vec3{}), norm(t.p - eye)))), .75f, 1.35f) * slow;
    }
  if (all = sqrtf(all) / .075f; all > 1)
    for (SirenIn &q : o.siren) q.gain /= all;  // three of them wail together, not three times as loud
}

// Feet, voices and the murmur of everybody around.
void Ears::people(Scene &o, const Snap &s, float dt, float slow, bool own, const std::function<bool(int)> &woman) {
  float sum = 0, side = 0;
  int steps = 0, a = -1, b = -1;
  screamT -= dt;
  const bool deaf = own || len(s.vel) > 4.5f;
  for (int i = 0; i < NPC_N; i++) {
    const NpcS &n = s.npc[i];
    Person &w = who[i];
    if (n.id < 0) {
      w.id = -1;
      continue;
    }
    const vec3 h = n.p + vec3{0, 1.5f, 0};
    const float d = len(h - eye);
    w.quiet -= dt;
    if (w.id != n.id) {
      w = {n.id, n.pose == PK_RAGDOLL ? 2 : 0, n.phase, r.r(0, 4), -1};
      continue;
    }
    const float k = 1 / (1 + (d / 13) * (d / 13));
    sum += k * (1 + .8f * n.talk + n.cheer);
    side += k * pan(h);
    if (n.talk > .3f && d < 16 && n.pose == PK_NONE) {
      if (a < 0 || d < len(s.npc[a].p - eye)) {
        b = a;
        a = i;
      } else if (b < 0 || d < len(s.npc[b].p - eye))
        b = i;
    }
    const bool fear = (n.pose == PK_RUN && n.b > .05f) || n.pose == PK_COWER;
    const int state = n.pose == PK_RAGDOLL ? 2 : fear ? 1 : 0;
    if (state != w.pose) {
      if (n.pose == PK_RAGDOLL && d < 60) snd.push({SX_THUD, -1, .5f * fall(d, 9), pan(h), r.r(1, 1.2f) * slow, 0, (int)(.28f * Audio::SR), false});
      if (fear || n.pose == PK_RAGDOLL) w.cry = n.pose == PK_RAGDOLL ? .05f : r.r(.1f, 1.6f);
      w.pose = state;
    }
    if (fear && w.cry < 0 && w.quiet < 0 && r.chance(dt * .3f)) w.cry = 0;
    if (w.cry >= 0 && (w.cry -= dt) < 0) {
      if (w.quiet < 0 && screamT < 0 && d < 60 && state && voices.take(d < 10 ? 1.f : 0)) {
        const bool hi = woman(i), loud = fear && r.chance(hi ? .75f : .35f);
        const int n4 = loud ? 4 : Noises::VOX;
        snd.push({loud ? SX_SCREAM : SX_SHOUT, (hi ? n4 : 0) + r.i(n4), (loud ? .85f : .6f) * fall(d, 24), pan(h), r.r(.94f, 1.08f) * slow, sat(d / 200),
                  (int)(d / 340 * Audio::SR), false});
        w.quiet = r.r(3, 8);
        screamT = r.r(.15f, .7f);
      }
    }
    const float step = PI;
    if (!deaf && d < 9 && n.speed > .4f && steps < 3 && n.pose != PK_RAGDOLL && floorf(n.phase / step) != floorf(w.ph / step) && fabsf(n.phase - w.ph) < 2) {
      steps++;
      const bool heel = woman(i) && n.id % 3 == 0 && n.speed < 2.5f;
      const Ground g = W.ground(n.p.x, n.p.z, n.p.y + .3f);
      snd.push({Audio::stepSfx(g.surf, gEnv.wet > .6f), -1, (.15f + .05f * n.speed) * fall(d, 3) * (heel ? 1.2f : 1), pan(n.p, 1),
                (heel ? 1.45f : r.r(.92f, 1.1f)) * slow, 0, 0, false});
    }
    w.ph = n.phase;
  }
  o.crowd = .30f * sum / (sum + 11);
  o.crowdPan = sum > .01f ? clampf(side / sum, -.6f, .6f) * smooth(6, 1, sum) : 0;
  const int c[2] = {a, b};
  for (int k = 0; k < 2; k++)
    if (c[k] >= 0 && !own) {
      const NpcS &n = s.npc[c[k]];
      float d = len(n.p + vec3{0, 1.5f, 0} - eye);
      o.chat[k] = {(uint32_t)n.id + 1, woman(c[k]), .75f * fall(d, 2.6f) * sat(n.talk * 1.5f), pan(n.p, 1)};
    }
}

// The helicopter of the police, a car on fire, and the voices in a patrol car's radio.
void Ears::overhead(Scene &o, const Snap &s, float dt, float slow, bool own, float cold) {
  if (s.law.heli) {
    if (dt > 1e-4f) {
      const vec3 v = (s.law.p - airP) / dt;
      airV = len(v) < 90 ? damp(airV, v, 6, dt) : vec3{};
      airP = s.law.p;
    }
    if (tick % 7 == 0) airWall = hidden(s.law.p);
    const vec3 d = s.law.p - eye;
    const float L = len(d);
    o.rotor = .30f * fall(L, 62) * (1 - .45f * airWall) * cold;
    o.rotorPan = pan(s.law.p) * .8f;
    o.rotorNear = sat(fall(L, 70) * (1 - .6f * airWall) * 1.4f);
    o.rotorDop = clampf(340 / (340 + dot(airV - (own ? s.vel : vec3{}), norm(d))), .8f, 1.25f) * slow;
  } else
    airP = eye;
  int cop = -1;
  for (int i = 0; i < VEH_MAX; i++)
    if (const Track &t = tr[i]; t.seen) {
      const VehS &c = s.veh_[i];
      if (c.lights & VL_FIRE) {
        const float a = fall(t.d, 9) * cold;
        if (a > o.fire) {
          o.fire = a;
          o.firePan = pan(c.p);
        }
      }
      if (c.kind == VK_POLICE && c.burn < .3f && t.d < 26 && (cop < 0 || t.d < tr[cop].d)) cop = i;
    }
  if (cop >= 0 && cold > 0 && (copT -= dt) < 0) {
    const bool mine = own && cop == s.veh;
    const float d = tr[cop].d;
    copT = r.r(5, 13);
    snd.push({SX_CHATTER, r.i(6), mine ? .30f : .34f * fall(std::max(0.f, d - 4), 7), mine ? .1f : pan(s.veh_[cop].p), r.r(.95f, 1.05f) * slow,
              mine ? 0 : .12f, 0, mine});
  }
}

// What the place itself sounds like.
void Ears::place(Scene &o, const Snap &s, bool brd, float cold) {
  const vec3 p = eye;
  if (tick % 3 == 0 || tick < 8) {
    const int k = look_++ % 6;
    const float a = k * TAU / 6 + .35f;
    const float d = W.ray(p + vec3{0, 1.4f, 0}, yawDir(a), 120);
    wall[k] = d > 119 ? 200 : d;
    int in = 0;
    for (float w : wall) in += w < 45;
    street += (in / 6.f - street) * .2f;
  }
  for (int k = 0; k < 6; k++) o.wall[k] = wall[k];
  o.street = street;
  if (tick % 5 == 1) survey(p);
  const int ds = districtAt(s.pos);
  static const float CORE[] = {.80f, 1.0f, .90f, .95f, .82f, .75f, .72f, .55f, .30f, .32f, .45f, .35f},
                     FOLK[] = {.04f, .22f, .10f, .11f, .07f, .04f, .04f, .02f, .02f, 0, 0, 0};
  const float h = gEnv.hour, night = gEnv.night(), day = 1 - night, late = h > 12 ? 0 : smooth(.2f, 2.2f, h) * smooth(6.5f, 5, h);
  int moving = 0;
  for (const Track &t : tr) moving += t.seen && t.sp > 1.5f && t.d < 130;
  o.day = day;
  o.core = CORE[ds];
  o.hum = CORE[ds] * (1.12f - .22f * night - .32f * late) * (.80f + .030f * std::min(moving, 18)) * (1 + .35f * gEnv.wet) * lerp(1, .8f, smooth(8, 60, p.y)) *
          cold;
  o.crowd = (o.crowd + FOLK[ds] * (1 - .30f * night) * (1 - .8f * late) * (1 - .8f * gEnv.rain)) * cold;
  const float north = smooth(PARK_Z1 + 30, PARK_Z1 - 60, p.z) * smooth(PARK_X0 - 30, PARK_X0 + 40, p.x) * smooth(PARK_X1 + 30, PARK_X1 - 40, p.x),
              jersey = ds == DS_JERSEY ? smooth(NJ_SHORE, NJ_TOP - 80, p.x) : 0,
              dw = std::min(std::min(fabsf(p.x - SHORE_W), fabsf(p.x - SHORE_E)), fabsf(p.x - NJ_SHORE)), over = inRiver(p.x) ? 1.f : 0.f,
              shore = std::max(over, smooth(170, 15, dw));
  const bool bridge = onBridge(p);
  const float dry = 1 - gEnv.rain, dawn = 1 + .8f * smooth(4.5f, 5.8f, h) * smooth(9.5f, 7, h);
  o.birds = std::min(2.2f, 1.6f * (north * 1.0f + jersey * .7f + .07f) * std::max(day, smooth(4.3f, 5.2f, h) * smooth(12, 11, h)) * dawn * dry);
  o.leaves = (.10f + north * 1.05f + jersey * .75f) * (.6f + .4f * day) * (1 + .8f * gEnv.rain);
  o.gulls = shore * day * dry;
  o.water =
      std::max(1.4f * shore * smooth(75, 8, over > 0 ? 0 : dw) * smooth(26, 4, p.y), north * smooth(POND_R + 25, POND_R, len(vec2{p.x, p.z} - POND)) * .5f);
  o.crickets = (north + jersey * .9f) * smooth(.6f, 1, night) * dry;
  o.wind = .05f + .30f * over + (bridge ? .35f * smooth(5, 40, p.y) : 0) + .35f * smooth(12, 60, p.y) + .22f * gEnv.rain;
  o.rain = gEnv.rain;
  o.wet = gEnv.wet;
  int pg = 0;
  for (const BirdS &b : s.bird) pg += dot(b.p - p, b.p - p) < 30 * 30 && b.p.y > -50 && len(b.p) > .1f;
  o.pigeons = sat(pg / 7.f) * day * cold;
  o.hydrant = near_[0].g;
  o.hydrantPan = near_[0].pan;
  o.fountain = near_[1].g;
  o.fountainPan = near_[1].pan;
  o.steam = near_[2].g;
  o.steamPan = near_[2].pan;
  o.subway = grate;
  const bool shift = h > 7.2f && h < 17.8f;
  o.works = shift ? works.g * cold : 0;
  o.worksPan = works.pan;
  const vec3 bb{-10, 1, 22.8f};
  const float d = len(bb - eye), box = fall(d, 9);
  o.boom = brd ? std::max(.02f + .98f * box, .55f * smooth(6, 26, d)) : .85f * box * smooth(75, 30, d);
  vec3 q = bb - eye;
  o.boomPan =
      clampf(dot(q, right) / (len(q) + 4), -.7f, .7f) * (brd ? smooth(60, 26, d) : 1);  // the tape: the boom box in the plaza, and a walkman further away
}

// The slower questions: grates, hydrants, building sites. A few times a second is enough.
void Ears::survey(vec3 p) {
  float g[3] = {};
  vec3 at[3];
  for (const Emitter &e : W.emit) {
    int k = e.kind == 0 ? 0 : e.kind == 1 || e.kind == 4 ? 1 : e.kind == 2 ? 2 : -1;
    if (k < 0) continue;
    vec3 d = e.p - p;
    if (fabsf(d.x) + fabsf(d.z) > 90) continue;
    float a = fall(len(d), k == 2 ? 3.2f : e.kind == 4 ? 4.f : 6.f);
    if (a > g[k]) {
      g[k] = a;
      at[k] = e.p;
    }
  }
  for (int k = 0; k < 3; k++) near_[k] = {g[k] < .004f ? 0 : g[k], g[k] > 0 ? pan(at[k]) : 0};
  float b = 0;
  vec3 w;
  for (const Prop &q : W.props)
    if (q.kind == PR_SHED || q.kind == PR_SAWHORSE) {
      vec3 d = q.p - p;
      if (fabsf(d.x) + fabsf(d.z) > 170) continue;
      const uint32_t h = (uint32_t)(int)(q.p.x * .02f) * 73856093u ^ (uint32_t)(int)(q.p.z * .02f) * 19349663u;
      if (h % 5 > 1) continue;
      float a = fall(len(d), 20);
      if (a > b) {
        b = a;
        w = q.p;
      }
    }
  works = {b < .03f ? 0 : b, b > 0 ? pan(w) : 0};  // two sheds in five have somebody at work behind them
  float dx = 99;
  if (p.x > SHORE_W && p.x < SHORE_E && p.z > PARK_Z1 && p.y < 12)
    dx = std::min(std::min(fabsf(p.x - avX(A8)), fabsf(p.x - avX(A6))), std::min(fabsf(p.x - avX(ALEX)), fabsf(p.x - bwayX(p.z))));
  grate = smooth(24, 7, dx);
}

// The set in the player's car: loud at the wheel, muffled through the doors when he has got out.
void Ears::wireless(Scene &o, const Snap &s, bool own, bool rp) {
  if (!rp) {
    const int in = own && VEH[s.veh_[s.veh].kind].cls != VC_BICYCLE ? s.veh : -1;
    if (in >= 0 && in == wasIn && dialGen[in] == s.veh_[in].gen) {
      if (dial[in] != snd.station) {
        dial[in] = snd.station;
        mute = snd.station == ST_OFF;
      }
    }
    if (in >= 0 && (in != wasIn || s.veh_[in].gen != radioGen)) {
      const VehS &c = s.veh_[in];
      radioCar = in;
      radioGen = c.gen;
      if (dialGen[in] != c.gen) {
        static const int8_t TASTE[VK_N][3] = {{ST_CANDELA, ST_CHATTER, ST_CRATE},  {ST_CHATTER, ST_BLUE, ST_MIRROR},    {ST_MIRROR, ST_GUTTER, ST_CANDELA},
                                              {ST_MIRROR, ST_CRATE, ST_MIRROR},    {ST_GUTTER, ST_CRATE, ST_GUTTER},    {ST_CRATE, ST_CANDELA, ST_CHATTER},
                                              {ST_BLUE, ST_MIRROR, ST_BLUE},       {ST_CHATTER, ST_BLUE, ST_CRATE},     {ST_CANDELA, ST_GUTTER, ST_CHATTER},
                                              {ST_CHATTER, ST_CANDELA, ST_GUTTER}, {ST_BLUE, ST_CHATTER, ST_CANDELA},   {ST_MIRROR, ST_GUTTER, ST_CRATE},
                                              {ST_GUTTER, ST_GUTTER, ST_BLUE},     {ST_CANDELA, ST_MIRROR, ST_CANDELA}, {}};
        dialGen[in] = c.gen;
        dial[in] = mute ? (int)ST_OFF : rode ? TASTE[c.kind][c.gen % 3] : (int)ST_MIRROR;
        rode = true;
      }
      snd.tune(dial[in]);
    }
    wasIn = in;
  }
  if (radioCar < 0 || !tr[radioCar].seen || tr[radioCar].gen != radioGen) return;
  const VehS &c = s.veh_[radioCar];
  if (c.burn > .5f || waterY(c.p.x, c.p.z) > c.p.y + .9f) return;
  const bool closed = VEH[c.kind].cls == VC_CAR;
  int holes = 0;
  for (int g : {VP_GLASS_F, VP_GLASS_R, VP_GLASS_L, VP_GLASS_RT, VP_DOOR_FL, VP_DOOR_FR}) holes += c.broken >> g & 1;
  const float open = std::min(1.f, holes * .25f + sat(fabsf(c.door)) * .7f);
  if (own && s.veh == radioCar) {
    const bool hood = !rp && tr[radioCar].d < VEH[c.kind].half.x + .4f;  // the camera on the bonnet hears what the driver hears
    o.radio = closed ? hood ? 1.f : .85f : .62f;
    o.radioDull = closed ? rp ? .16f : 0 : .10f;
    if (closed) {
      o.inside = (hood ? .72f : .24f) * (1 - .8f * open);
      o.roof = gEnv.rain * (hood ? 1.f : .5f);
    }
    if (rp) o.radio *= .45f;
  } else {
    const float d = std::max(0.f, len(c.p + vec3{0, 1, 0} - eye) - 2);
    o.radio = d > 60 ? 0 : (.50f + .3f * open) * fall(d, 7) * smooth(60, 40, d);
    o.radioPan = pan(c.p) * smooth(1, 6, d);
    o.radioDull = sat((closed ? .62f : .25f) - .38f * open + d * .004f + .15f * tr[radioCar].wall);
  }
}
