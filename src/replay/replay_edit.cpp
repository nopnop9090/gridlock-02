// GRIDLOCK '02 - replays: the edit
#include "replay/replay_edit.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#include "core/math.h"
#include "render/view.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "skate/skater.h"
#include "replay/recorder.h"
#include "replay/replay.h"

// ---- the edit ---------------------------------------------------------------
int Replay::actor(double a, double b, const Star &w) {
  for (size_t i = 0; i < cast.size(); i++)
    if (cast[i].who.veh == w.veh && (w.veh != -2 || len(cast[i].who.at - w.at) < .1f)) return (int)i;
  cast.push_back(Motion());
  cast.back().build(a, b, w);
  return (int)cast.size() - 1;
}

bool Replay::start(const Moment &m, int var) {
  if (recd.count < 90) return false;
  if (m.id != shown)
    memset(worn, 0, sizeof worn);
  else
    for (auto &r : worn)
      for (float &w : r) w *= .72f;
  variant = var;
  shots.clear();
  slow.clear();
  cast.clear();
  bump.clear();
  rec = TrickRec();
  film = !m.trick;
  if (!(m.trick ? editTrick(m.rec) : editBeats(m)) || shots.empty()) return false;
  if (!m.trick) {
    rec.valid = true;
    rec.bail = m.bad;
  }
  for (auto &s : shots) worn[s.type][s.v] += 1;
  rec.title = m.title;
  tag = m.tag;
  shown = m.id;
  on = true;
  started++;
  cur = 0;
  t = shots[0].a;
  shotT = total = 0;
  jolt = 9;
  back = 0;
  seed = (float)(m.t1 % 97);
  return true;
}

// A line on the skateboard or a bike: the run is cut at every pop, grind, manual and landing.
bool Replay::editTrick(const TrickRec &tr) {
  double lo = (double)recd.oldest() + 30, hi = (double)recd.count - 2, p1 = (double)tr.t1;
  if (tr.bail)
    for (auto &e : tr.ev)
      if (e.type == 4) p1 = std::min(p1, (double)e.t);  // a fall is told around the blow, not around the moment he lies still
  p1 = std::min(hi, p1);
  double p0 = std::max(lo, std::min((double)tr.t0, p1 - (tr.bail ? 60 : 0)));
  if (p1 - p0 < 4) return false;
  double a = std::max(lo, p0 - 130), b = std::min(hi, p1 + (tr.bail ? 230 : 112));
  double ma = std::max(lo, a - 40), mb = std::min(hi, b + 40);
  for (long i = (long)p0; i > (long)ma; i--)
    if (jump(i)) {
      ma = i + 2;
      a = std::max(a, ma);
      break;
    }
  for (long i = (long)p1 + 1; i <= (long)mb; i++)
    if (jump(i)) {
      mb = i - 2;
      b = std::min(b, mb);
      break;
    }  // never show a respawn
  rec = tr;
  const Motion &mo = cast[actor(ma, mb, Star())];
  for (auto &e : tr.ev)
    if (e.type == 3 || e.type == 4) bump.push_back({e.t, 1.f});
  struct Seg {
    int k;
    double a, b;
  };
  std::vector<Seg> sg;  // 0 roll 1 air 2 grind 3 manual 4 bail
  for (long i = (long)p0; i <= (long)p1; i++) {
    int f = recd.head(i).flags, k = f & SNF_BAIL ? 4 : f & SNF_GRIND ? 2 : f & SNF_MANUAL ? 3 : f & SNF_GROUND ? 0 : 1;
    if (sg.empty() || sg.back().k != k) sg.push_back({k, (double)i, (double)i});
    sg.back().b = (double)i;
  }
  for (size_t i = 1; i < sg.size();)
    if (sg[i].b - sg[i].a < 9) {
      sg[i - 1].b = sg[i].b;
      sg.erase(sg.begin() + i);
      if (i < sg.size() && sg[i].k == sg[i - 1].k) {
        sg[i - 1].b = sg[i].b;
        sg.erase(sg.begin() + i);
      }
    } else
      i++;
  int airs = 0, held = 0;
  double air0 = p0, air1 = p1;
  for (auto &s : sg) {
    if (s.k == 1 && s.b - s.a > 30) {
      airs++;
      air0 = s.a;
      air1 = s.b;
    }
    held += s.k == 2 || s.k == 3;
  }
  bool solo = airs == 1 && !held && !tr.bail, lip = len(flat(mo.body.at(air0) - mo.body.at(air1))) < 1.6f;  // lip: straight up and down a quarter pipe
  for (auto &s : sg) {
    float T = (float)(s.b - s.a) / 120;
    if (s.k == 1 && T > .28f) slow.push_back({s.a + 4, s.b - 3, solo ? T / clampf(T * 3.8f, 2.f, 4.4f) : T > .6f ? .38f : .55f});
    if (s.k == 2) slow.push_back({s.a - 4, s.a + 12, .42f});
    if (s.k == 2 || s.k == 3) slow.push_back({s.a, s.b, held == 1 && T < 4 ? .62f : .85f});
  }
  if (tr.bail)
    slow.push_back({p1 - 10, p1 + 62, .30f});
  else if (b - p1 < 150)
    slow.push_back({p1 + 14, b + 60, clampf((float)(b - p1) / 170, .3f, 1)});  // little footage after the landing: let it breathe
  static const ShotT LIST[7][4] = {{SH_FOLLOW, SH_LEAD, SH_DOLLY, SH_LONG}, {SH_ORBIT, SH_KERB, SH_LEAD, SH_DOLLY},  {SH_DOLLY, SH_LEAD, SH_LONG, SH_ORBIT},
                                   {SH_DOLLY, SH_FOLLOW, SH_LEAD, SH_LONG}, {SH_KERB, SH_ORBIT, SH_DOLLY, SH_CRANE}, {SH_LONG, SH_KERB, SH_CRANE, SH_DOLLY},
                                   {SH_FOLLOW, SH_LONG, SH_LEAD, SH_DOLLY}};
  auto list = [&](int k, size_t i) {
    std::vector<ShotT> v(LIST[k], LIST[k] + 4);
    std::rotate(v.begin(), v.begin() + (variant + i) % 3, v.begin() + 3);
    return v;
  };
  bool drop = mo.floor.at(air0 - 6).y - mo.floor.at(p1 + 10).y > .45f;
  if (solo && !lip && variant % 4 == 1) {
    add(0, {SH_DOLLY, SH_LEAD, SH_FOLLOW}, std::max(a, p0 - 80), std::min(b, air1 + 30), (air0 + air1) * .5, slow);
    add(0, {SH_LONG, SH_KERB, SH_CRANE}, std::max(a, p0 - 26), b, air1, slow, .55f);
  } else if (solo && !lip && variant % 4 == 3) {
    add(0, {SH_LEAD, SH_FOLLOW}, a, std::min(b, air1 + 24), air1, slow);
    add(0, {SH_KERB, SH_CRANE, SH_LONG}, lerp((float)air0, (float)air1, .3f), b, air1, slow, .7f);
  } else {
    struct Cut {
      double t;
      int k;
    };
    std::vector<Cut> c{{a, 6}};
    float gap = clampf((float)(p1 - p0) / 120 / 7, 1.15f, 2.4f);
    for (auto &s : sg) {
      double q = s.k == 1 ? s.a + 3 : s.a - 2;
      if (s.k && !(s.k == 1 && s.b - s.a < 34) && playLen(c.back().t, q) > (c.size() == 1 ? .55f : gap) && playLen(q, p1) > .7f) c.push_back({q, s.k});
      double L = s.b - s.a;
      if (L > 400) c.push_back({s.a + L * .5, s.k});
    }
    double q = tr.bail ? p1 - 24 : p1 - 5;
    if (playLen(c.back().t, q) > .7f) c.push_back({q, tr.bail ? 4 : 5});
    if (tr.bail && b - p1 > 130) c.push_back({p1 + 84, 5});
    c.push_back({b, 0});
    double over;
    std::vector<double> end;
    for (size_t i = 0; i + 1 < c.size(); i++) end.push_back(c[i + 1].t);
    for (int it = 0; it < 12 && playLen(a, b) < 5.4f; it++)
      for (auto &s : slow) s.s = std::max(.2f, s.s * .93f);  // short tricks: savour them
    for (int it = 0; it < 40; it++) {
      over = -14.5;
      size_t w = 0;
      float wl = 0;
      for (size_t i = 0; i < end.size(); i++) {
        float L = playLen(c[i].t, end[i]);
        over += L;
        if (L > wl && i + 1 < end.size()) {
          wl = L;
          w = i;
        }
      }
      if (over <= 0 || wl < 1.5f) break;
      for (auto &s : slow) s.s = std::min(1.f, s.s * 1.03f);
      if (it > 5) end[w] -= std::min(24.0, end[w] - c[w].t - 60);
    }  // long combos: less slow motion, then jump cuts
    for (size_t i = 0; i < end.size(); i++) {
      int k = c[i].k;
      auto v = list(k, end.size() > 5 ? i / 2 : 0);
      double key = k == 5 ? (tr.bail ? p1 + 90 : p1 + 6) : k == 4 ? p1 + 20 : k == 6 ? end[i] : (c[i].t + end[i]) * .5;
      wide = k == 1;
      if (solo && drop && k == 1 && variant % 3 == 0) {
        v = {SH_KERB, SH_LONG, SH_ORBIT};
        key = air1 - 6;
      }
      if (solo && drop && k == 5 && variant % 3 == 0) v = {SH_CRANE, SH_LONG, SH_DOLLY};
      add(0, v, c[i].t, end[i], std::min(key, end[i]), slow);
    }
  }
  wide = false;
  if (shots.size() > 1 && judge(shots[0]) < .4f) shots.erase(shots.begin());
  return true;  // a run-up nobody can see is no loss
}

// Everything else: each beat has its own way of being told, and big ones are shown twice.
bool Replay::editBeats(const Moment &m) {
  if (m.beat.empty()) return false;
  const double lo = (double)recd.oldest() + 12, hi = (double)recd.count - 2;
  double a = hi, b = lo;
  for (auto &q : m.beat) a = std::min(a, (double)q.a - 170), b = std::max(b, (double)q.b + 260);
  a = std::max(a, lo);
  b = std::min(b, hi);
  if (b - a < 60) return false;
  for (long i = (long)m.beat[0].t; i > (long)a; i--)
    if (jump(i)) {
      a = i + 2;
      break;
    }
  for (long i = (long)m.beat.back().b + 1; i <= (long)b; i++)
    if (jump(i)) {
      b = i - 2;
      break;
    }
  rec.t0 = m.beat[0].t;
  double from = a;
  auto pick = [&](std::vector<ShotT> v) {
    std::rotate(v.begin(), v.begin() + variant % v.size(), v.end());
    return v;
  };
  for (size_t i = 0; i < m.beat.size(); i++) {
    const Beat &q = m.beat[i];
    const double T = (double)q.t, next = i + 1 < m.beat.size() ? std::max(T + 30, (double)m.beat[i + 1].t - 70) : b;
    int me = actor(a, b, q.veh < 0 ? Star() : Star{q.veh, q.p, {1, 0, 0}, 1});
    auto shoot = [&](int who, std::vector<ShotT> v, double x, double y, double key, std::vector<Ramp> r, bool flash = false) {
      x = std::max(a, x);
      y = std::min(b, y);
      if (y - x < 16) return;
      add(who, pick(v), x, y, clampf((float)key, (float)x, (float)y), r, 1, flash);
      from = y;
    };
    bool close = T - from < 50 && !shots.empty();
    const bool flung = i + 1 < m.beat.size() && m.beat[i + 1].kind == BT_THROWN && m.beat[i + 1].t - q.t < 30,
               was = i && m.beat[i - 1].kind == BT_HIT && q.t - m.beat[i - 1].t < 30;
    switch (q.kind) {
      case BT_LEAP: {
        double A = (double)q.a, B = (double)q.b, L = B - A;
        float s = clampf((float)(L / 120 / clampf((float)L / 120 * 2.3f, 1.9f, 4.2f)), .25f, 1);
        if (!close) shoot(me, {SH_KERB, SH_WHEEL, SH_FOLLOW, SH_NOSE}, std::max(from, A - 130), A + std::min(26.0, L * .2), A + 4, {{A - 8, A + 60, .5f}});
        shoot(me, {SH_ORBIT, SH_LONG, SH_HELI, SH_DOLLY}, std::max(from, A + 4), B - 12, T, {{A, B, s}, {T - 12, T + 12, s * .3f, 22, 22}});
        bump.push_back({q.b, 1.3f});
        shoot(me, {SH_KERB, SH_CRANE, SH_LONG, SH_DOLLY}, B - 30, std::min(next, B + 150), B + 10, {{B - 14, B + 22, .32f}});
      } break;
      case BT_HIT: {
        vec3 d = flat(bodyAt(cast[me].who, q.t - 5).v);
        int spot = actor(a, b, {-2, q.p + vec3{0, .1f, 0}, len(d) > 1 ? norm(d) : vec3{1, 0, 0}, 1.7f, flung ? -1 : q.veh});
        bump.push_back({q.t, 1 + q.mag / 14});
        bool big = q.mag > 11;
        if (!close) shoot(me, {SH_DOLLY, SH_CABIN, SH_LEAD, SH_NOSE, SH_WHEEL}, std::max(from, T - 150), T, T - 10, {{T - 16, T + 9, .6f}});
        if (big) {
          shoot(spot, {SH_ORBIT, SH_KERB, SH_ORBIT, SH_CRANE}, T - 6, T + (flung ? 24 : 46), T, {{T - 5, T + 15, .075f, 5, 16}, {T + 12, T + 60, .30f}},
                true);
          if (!flung) shoot(me, {SH_HELI, SH_CRANE, SH_LONG, SH_TOP}, T - 44, std::min(next, std::max((double)q.b, T + 190)), T + 14, {{T - 4, T + 46, .5f}});
        } else if (!flung)
          shoot(me, {SH_KERB, SH_CRANE, SH_LONG, SH_DOLLY}, T - 8, std::min(next, T + 150), T + 6, {{T - 5, T + 34, .28f, 8}}, true);
      } break;
      case BT_MISS:
        if (!close) shoot(me, {SH_LEAD, SH_CABIN, SH_DOLLY, SH_WHEEL, SH_NOSE}, std::max(from, T - 190), T - 20, T - 20, {});
        shoot(me, {SH_ORBIT, SH_KERB, SH_LONG, SH_HELI, SH_CRANE}, T - 26, std::min(next, T + 110), T,
              {{T - 10, T + 12, .16f, 14, 16}, {T - 26, T + 40, .6f}});
        break;
      case BT_SLIDE: {
        double A = (double)q.a, B = (double)q.b;
        if (!close) shoot(me, {SH_KERB, SH_LONG, SH_FOLLOW}, std::max(from, A - 70), lerp((float)A, (float)B, .32f), A + 10, {{A, B, .75f}});
        shoot(me, {SH_WHEEL, SH_DOLLY, SH_ORBIT}, from, lerp((float)A, (float)B, .7f), T, {{A, B, .5f}});
        shoot(me, {SH_HELI, SH_LEAD, SH_LONG}, from, std::min(next, B + 80), B, {{A, B, .7f}});
      } break;
      case BT_BOOM: {
        int spot = actor(a, b, {-2, q.p + vec3{0, .5f, 0}, norm(flat(q.p - recd.head(q.t).pos) + vec3{.01f, 0, 0}), 4.3f});
        bump.push_back({q.t, 2.4f});
        if (!close) shoot(spot, {SH_LONG, SH_CRANE, SH_KERB}, std::max(from, T - 130), T - 3, T - 20, {});
        shoot(spot, {SH_KERB, SH_ORBIT, SH_LONG}, T - 4, T + 80, T + 6, {{T - 2, T + 16, .10f, 4, 18}, {T + 10, T + 90, .34f}}, true);
        shoot(spot, {SH_HELI, SH_CRANE, SH_LONG}, T - 24, std::min(next, T + 220), T + 40, {{T, T + 60, .7f}});
      } break;
      case BT_THROWN:
        bump.push_back({q.t, 1.5f});
        if (!close) shoot(me, {SH_FOLLOW, SH_DOLLY, SH_LEAD, SH_WHEEL}, std::max(from, T - 140), T, T, {{T - 14, T + 9, .6f}});
        shoot(me, {SH_ORBIT, SH_KERB, SH_LONG, SH_CRANE}, was ? T + 6 : T - 6, T + 66, T + 24,
              {{T - 4, T + 20, was ? .2f : .10f, 6, 18}, {T + 14, T + 80, .32f}}, true);
        shoot(me, {SH_LONG, SH_KERB, SH_CRANE, SH_HELI}, from, std::min(next, T + 270), T + 90, {{T + 40, T + 120, .55f}});
        break;
      case BT_FALL: {
        double A = (double)q.a, B = (double)q.b, L = B - A;
        if (!close) shoot(me, {SH_HELI, SH_TOP, SH_FOLLOW}, std::max(from, A - 90), A + L * .4, A, {{A - 6, A + 40, .5f}});
        shoot(me, {SH_LONG, SH_ORBIT, SH_KERB}, from, B - 10, lerp((float)A, (float)B, .7f), {{A, B, .4f}});
        bump.push_back({q.b, 1.6f});
        shoot(me, {SH_KERB, SH_CRANE, SH_LONG}, B - 26, std::min(next, B + 170), B + 8, {{B - 8, B + 24, .22f}});
      } break;
      case BT_SPLASH:
        if (!close) shoot(me, {SH_HELI, SH_LONG, SH_FOLLOW}, std::max(from, T - 110), T + 4, T, {});
        bump.push_back({q.t, 1.2f});
        shoot(me, {SH_LONG, SH_CRANE, SH_HELI}, T - 16, std::min(next, T + 230), T + 20, {{T - 6, T + 50, .32f}});
        break;
      default: {
        double A = std::max(from, (double)q.a), n = std::max(2.0, floor((q.b - A) / 230));
        for (int k = 0; k < (int)n; k++)
          shoot(me, {SH_DOLLY, SH_HELI, SH_LONG, SH_LEAD, SH_FOLLOW}, A + (q.b - A) * k / n, A + (q.b - A) * (k + 1) / n, A + (q.b - A) * (k + .5) / n, {});
      }
    }
  }
  if (shots.empty()) return false;
  if (Shot &z = shots.back(); z.b - z.a < 150)
    z.ramp.push_back({z.a + 20, z.b + 99, clampf((float)(z.b - z.a) / 170, .3f, 1)});  // little was recorded after it: make it last
  for (int it = 0; it < 30; it++) {
    float L = 0;
    for (auto &s : shots) L += playLen(s.a, s.b, s.ramp);
    if (L < 15.5f) break;
    for (auto &s : shots)
      for (auto &r : s.ramp) r.s = std::min(1.f, r.s * 1.05f);
  }
  return true;
}

// Advances playback; returns false when the edit is over. sdt receives the slowed-down time step for particles.
bool Replay::step(float dt, float &sdt) {
  Shot &s = shots[cur];
  total += dt;
  shotT += dt;
  jolt += dt;
  s.speed = rate(t, s.ramp, s.pace);
  double t0 = t;
  t += dt * 120 * s.speed;
  sdt = dt * s.speed;
  for (auto &e : bump)
    if (t0 < e.first && t >= e.first) jolt = 0, joltK = e.second;
  bool cut = t >= s.b;
  if (cut) {
    if (cur + 1 >= shots.size()) {
      t = s.b;
      back = 0;
      return false;
    }
    double c = shots[cur + 1].a;
    t = fabs(c - s.b) < 1 ? t : c;
    cur++;
    shotT = 0;
    shots[cur].speed = rate(t, shots[cur].ramp, shots[cur].pace);
    if (shots[cur].whip) snd.play(SX_WHOOSH, .5f, 0, .8f);
  }
  recd.sample(t, snap);
  return true;
}

View Replay::view() {
  const Shot &s = shots[cur];
  const Motion &mo = cast[s.who];
  float n = total * 1.5f + seed;
  vec3 e, a, c = mo.body.at(t);
  View v;
  int id = bodyAt(mo.who, (long)t).veh;
  bool rig = bolted(s.type) && id >= 0 && snap.veh_[id].kind >= 0;
  if (rig) {
    mount(s, snap.veh_[id], e, a);
    v.up = norm(lerp(vec3{0, 1, 0}, qrot(snap.veh_[id].q, {0, 1, 0}), .92f));
    c = a;
  } else
    e = s.eye.at(t), a = s.aim.at(t);
  if (s.type == SH_TOP) v.up = s.dir;
  float left = (float)(s.b - t) / (120 * s.speed), w = 0;
  if (s.whip && shotT < .20f)
    w = -(1 - shotT / .20f);
  else if (cur + 1 < shots.size() && shots[cur + 1].whip && left < .13f)
    w = 1 - left / .13f;
  if (w != 0) a = e + qrot(qaxis(v.up, w * fabsf(w) * .95f * (cur & 1 ? 1 : -1)), a - e);
  vec3 f = norm(a - e), r = norm(cross(f, v.up)), up = cross(r, f);
  float L = len(a - e), z = std::min(1.f, lens(s, t, e) * 1.2f);
  float hx = sinf(n * 1.1f) + .6f * sinf(n * 2.7f + 1) + .25f * sinf(n * 6.1f),
        hy = sinf(n * 1.3f + 2) + .6f * sinf(n * 3.1f + 4) + .25f * sinf(n * 7.3f + 2), hit = jolt < .7f ? expf(-9 * jolt) * sinf(jolt * 44) * joltK : 0;
  if (rig) {
    float q = total * 38, k = sat(len(snap.vel) / 30) * .30f;
    hx += (sinf(q) + sinf(q * 1.7f + 1)) * k;
    hy += (sinf(q * 1.3f + 2) + sinf(q * 2.1f)) * k;
  }
  a += (r * hx + up * (hy + hit * 2.4f)) * (L * .0085f * s.shake * (s.type == SH_LONG || s.type == SH_HELI ? z : 1));
  e += (r * hy + up * hx) * (.012f * s.shake * (rig ? .3f : 1));
  eye = e;
  at = a;
  v.eye = e;
  v.at = a;
  v.fov = lens(s, t, e);
  v.roll = (sinf(n * .7f) * .012f + (s.fov > 1.2f && !rig && s.type != SH_KERB ? -.03f * s.side : 0)) * std::min(1.f, s.shake + .3f);
  v.vhs = film ? .16f : .45f;
  v.dof = s.dof;
  v.focus = dot(c - e, f);
  if (w != 0) v.dof = std::max(v.dof, fabsf(w) * 1.4f), v.focus = lerp(v.focus, .35f, sat(fabsf(w) * 3));
  v.sat = film ? 1.08f : 1.04f;
  v.fade = smooth(0, .16f, total) * (cur + 1 == shots.size() ? smooth(0, .24f, (float)(s.b - t) / (120 * s.speed)) : 1);
  if (s.flash) v.fade *= 1 + 1.6f * expf(-shotT * 26);
  return v;
}
