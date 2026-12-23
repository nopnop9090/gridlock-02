// GRIDLOCK '02 - the dead on tape, for replays: 30 pictures a second, only what cannot be worked out again
#include <algorithm>
#include <cmath>

#include "render/fx.h"
#include "zombies/horde.h"

void ZomTape::clear() {
  frame.assign(FRAMES, Frame());
  body.assign(BODIES, ZomFrameBody());
  bit.assign(BITS, ZomFrameBit());
  skel.assign((size_t)SKELS * J_N * 3, 0);
  skelP.assign(SKELS, vec3());
  dress.assign(DRESSES, ZomDress());
  frames = bodies = bits = skels = 0;
}

int ZomTape::put(const Skel &k, int at) {  // at: where the newest version of this body lies if it may be written over, else -1
  if (at < 0) at = (int)(skels++ % SKELS);
  const vec3 o = k.j[J_PELVIS];
  skelP[at] = o;
  int16_t *q = &skel[(size_t)at * J_N * 3];
  for (const vec3 &p : k.j) {
    const vec3 d = (p - o) * 8000.f;
    *q++ = (int16_t)clampf(d.x, -32000, 32000);
    *q++ = (int16_t)clampf(d.y, -32000, 32000);
    *q++ = (int16_t)clampf(d.z, -32000, 32000);
  }
  return at;
}

Skel ZomTape::get(int at) const {
  Skel k;
  const int16_t *q = &skel[(size_t)at * J_N * 3];
  for (vec3 &p : k.j) {
    p = skelP[at] + vec3{q[0] / 8000.f, q[1] / 8000.f, q[2] / 8000.f};
    q += 3;
  }
  return k;
}

// The newest frame is written over until a thirtieth of a second has passed since the one before, so that the live picture is never late.
void ZomTape::write(float t) {
  if (frame.empty()) clear();
  bool over = false;
  if (frames && t < frame[(frames - 1) % FRAMES].t) frames = 0;  // time was set back: what was recorded lies in a future that never came
  if (frames > 1) {
    const Frame &a = frame[(frames - 1) % FRAMES], &b = frame[(frames - 2) % FRAMES];
    over = a.t - b.t < STEP - .002f;
  }
  if (over) {
    frames--;
    bodies = frame[frames % FRAMES].body;
    bits = frame[frames % FRAMES].bit;
  }
  Frame &f = frame[frames++ % FRAMES];
  f.t = t;
  f.body = bodies;
  f.bit = bits;
  f.bodies = f.bits = 0;
  std::copy(horde.gas, horde.gas + Horde::GAS, f.gas);
  auto u8 = [](float v) { return (uint8_t)(sat(v) * 255 + .5f); };
  auto i8 = [](float v) { return (int8_t)(clampf(v, -1, 1) * 127); };
  for (int i = 0; i < Horde::ALL; i++) {
    Zom &a = horde.z[i];
    if (!a.on) continue;
    const ZomPose q = horde.poseOf(a);
    if (q.move == ZM_LIMP) {
      const bool lies = a.st == ZS_CORPSE || a.st == ZS_ASH;
      if (a.skel < 0 || !lies || skels - a.skelAt > SKELS / 2) {
        a.skel = put(a.limp, over && a.skel >= 0 && !lies ? a.skel : -1);
        a.skelAt = skels;
      }
    } else
      a.skel = -1;
    ZomFrameBody &o = body[bodies++ % BODIES];
    o.slot = (int16_t)i;
    o.kind = (uint8_t)a.kind;
    o.move = q.move;
    o.reach = u8(q.reach);
    o.blood = u8(a.blood);
    o.char_ = u8(a.char_);
    o.ash = u8(a.ash);
    o.glow = u8(a.glow * .5f);
    o.shock = u8(a.shock * 4);
    o.a = u8(q.a);
    o.lost = (int16_t)a.lost;
    o.lean = i8(q.lean);
    o.fx = i8(q.flinch.x);
    o.fz = i8(q.flinch.z);
    o.id = a.id;
    o.seed = a.seed;
    o.dress = a.worn;
    o.skel = a.skel;
    o.p = q.p;
    o.yaw = q.yaw;
    o.phase = q.phase;
    o.speed = q.speed;
    o.b = q.b;
    o.scale = a.scale;
    f.bodies++;
  }
  for (const ZomBit &b : horde.bit)
    if (b.on) {
      bit[bits++ % BITS] = {b.id, b.what, 0, u8(b.char_), 0, b.worn, b.only, b.c, b.p, b.q, b.scale};
      f.bits++;
    }
  for (const ZomPick &b : horde.pick)
    if (b.on) {
      bit[bits++ % BITS] = {b.id, (uint8_t)b.what, 1, 0, 0, 0, 0, {}, b.p, qaxis({0, 1, 0}, t * 1.4f), 1};
      f.bits++;
    }
}

bool ZomTape::find(float t, const Frame *&a, const Frame *&b, float &k) const {
  if (!frames) return false;
  long hi = frames - 1, lo = std::max(0L, frames - FRAMES + 1);
  if (t < frame[lo % FRAMES].t - .05f) return false;
  while (hi - lo > 1) {
    const long m = (hi + lo) / 2;
    (frame[m % FRAMES].t <= t ? lo : hi) = m;
  }
  a = &frame[lo % FRAMES];
  b = &frame[hi % FRAMES];
  k = b->t > a->t ? sat((t - a->t) / (b->t - a->t)) : 1;
  return bodies - a->body < BODIES && bits - a->bit < BITS;
}
