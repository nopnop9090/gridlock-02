// GRIDLOCK '02 - particles, tyre marks, smoke, splashes, contact shadows
#include "render/fx.h"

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
#include "map/jersey.h"
#include "world/solids.h"
#include "world/world.h"
#include "people/skeleton.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"

// ---- effects other systems ask for ------------------------------------------
void Fx::ask(Ask what, vec3 a, vec3 b, float x, float y, float z, int n, vec3 c, float w, float u, int kind) {
  if (past) return;
  if (log.empty()) log.resize(LOG);
  Call q{gTime, what, n, kind, (uint32_t)asked * 7919u + 17u, a, b, c, x, y, z, w, u};
  log[asked++ % LOG] = q;
  run(q);
}

void Fx::wake(vec3 p, vec3 v, float half) {
  ask(A_WAKE, p, v, half);
  vec3 d = norm(v), s{-d.z, 0, d.x};
  for (float q : {-1.f, 1.f}) foam(p + s * (q * half * r.r(.9f, 1.5f)) - d * r.r(0, 1.4f), r.r(.25f, .6f), .17f);
  foam(p - d * r.r(.6f, 2.2f) + s * (half * r.r(-.8f, .8f)), r.r(.4f, .9f), .11f);
}                                                                                              // something ploughing through water at the surface

void Fx::litter(vec3 p, float rad, float k, vec3 col) {
  if (past) return;
  mark(p, col, 0, k, SF_ASPHALT, rad);
  Mark &m = marks[(marked - 1) % MARKS];
  m.kind = 4;
  m.sb = col;
}  // glass and bits of trim left lying where something was hit; col: its paint

void Fx::run(const Call &q) {
  Rng keep = r;
  r = Rng(q.seed);
  vec3 p = q.a, v = q.b;
  float k = q.x;
  switch (q.what) {
    case A_BURST:
      spray(p, v, q.n, q.x, q.c, q.y, q.z, q.kind, q.u, q.w);
      break;
    case A_SMOKE: {
      float g = 1 - q.y * .93f;
      add(p, v, q.z, q.x * .34f, q.x, vec3{g, g * .985f, g * .96f}, lerp(.26f, .60f, q.y), VAPOUR, -.35f, .75f);
      break;
    }
    case A_FIRE:
      add(p, v, q.y, q.x * .7f, q.x * .28f, {1, .62f, .22f}, .9f, FLAME, -2.2f, .9f);
      shine(p + vec3{0, .3f, 0}, vec3{3.4f, 1.5f, .45f} * std::min(1.6f, q.x + .3f), 5 + 5 * q.x, .22f);
      break;
    case A_SPARKS: {
      float l = len(v);
      for (int i = 0; i < q.n; i++)
        add(p + r.dir() * .04f, v * r.r(.15f, .75f) + r.dir() * r.r(.6f, 2.2f + l * .22f) + vec3{0, r.r(.2f, 1.6f + l * .05f), 0}, r.r(.12f, .62f),
            r.r(.003f, .007f), .002f, {9, 5.2f, 2}, 1, SPARK, 9, .7f);
      break;
    }
    case A_SHARDS:
      for (int i = 0; i < q.n; i++)
        add(p + r.dir() * r.r(0, .25f), v * r.r(.3f, .8f) + r.dir() * r.r(.5f, 3.4f) + vec3{0, r.r(0, 1.6f), 0}, r.r(.7f, 1.6f), r.r(.006f, .017f),
            r.r(.006f, .014f), {.74f, .92f, .95f}, .92f, DROP, 9.8f, .25f);
      break;
    case A_SPLASH: {  // a crown of heavy drops, a column behind it, and mist
      const vec3 w{.88f, .94f, 1};
      float u = sqrtf(k);
      for (int i = 0; i < (int)(120 * k); i++) {
        float a = r.r(0, TAU), o = r.r(.2f, 1);
        add(p + vec3{cosf(a), 0, sinf(a)} * (o * (.5f + .6f * k)),
            vec3{cosf(a) * o * (1 + 1.5f * k), r.r(2, 6.5f) * u * (1.25f - .5f * o), sinf(a) * o * (1 + 1.5f * k)} + v * r.r(.1f, .5f), r.r(.7f, 1.6f),
            r.r(.012f, .05f), .03f, w, .75f, DROP, 9.8f, .3f);
      }
      for (int i = 0; i < (int)(26 * k); i++) {
        float a = r.r(0, TAU), o = r.r(0, 1);
        add(p + vec3{cosf(a) * o, .1f, sinf(a) * o} * (.3f + .5f * k),
            vec3{cosf(a) * o * k * 1.5f, r.r(2, 6.2f) * u, sinf(a) * o * k * 1.5f} + v * r.r(.1f, .4f), r.r(.6f, 1.3f), .22f + .10f * k, .7f + .5f * k, w,
            .34f, VAPOUR, 7, .8f);
      }
      break;
    }
    case A_BOOM: {
      for (int i = 0; i < 54; i++) {
        vec3 d = r.dir();
        d.y = fabsf(d.y) * .8f + .1f;
        add(p + d * .4f, d * (r.r(2, 11) * k), r.r(.35f, 1.05f), r.r(.6f, 1.2f) * k, r.r(1.2f, 2.4f) * k, {1, r.r(.5f, .72f), r.r(.16f, .34f)}, 1, FLAME, -2,
            2.6f);
      }
      for (int i = 0; i < 64; i++) {
        vec3 d = r.dir();
        d.y = fabsf(d.y);
        float g = r.r(.035f, .12f);
        add(p + d * .7f, d * (r.r(1, 4.6f) * k) + vec3{0, r.r(1.5f, 5.5f), 0}, r.r(2.2f, 6.0f), 1.0f * k, r.r(2.2f, 3.8f) * k, {g * 1.06f, g, g * .92f}, 1,
            VAPOUR, -.7f, 1.3f);
      }
      for (int i = 0; i < 30; i++) {
        float a = r.r(0, TAU);
        add({p.x + cosf(a), p.y - .5f, p.z + sinf(a)}, {cosf(a) * r.r(5, 12) * k, r.r(.2f, 1.2f), sinf(a) * r.r(5, 12) * k}, r.r(.8f, 1.9f), .5f,
            r.r(1.4f, 2.6f), {.60f, .56f, .50f}, .30f, VAPOUR, -.1f, 2.4f);
      }
      for (int i = 0; i < 130; i++) {
        vec3 d = r.dir();
        d.y = fabsf(d.y);
        add(p, d * r.r(4, 19) * k, r.r(.4f, 1.7f), r.r(.006f, .016f), .003f, {9, 4.6f, 1.6f}, 1, SPARK, 9, .5f);
      }
      shine(p + vec3{0, 1.6f, 0}, vec3{13, 6.2f, 2.2f} * k, 32 * k, .7f);
      break;
    }
    case A_FLASH:
      add(p + v * .07f, v * 2.5f, .055f, .10f, .17f, {1, .78f, .4f}, 1, FLAME, 0);
      add(p + v * .2f, v * 5.f, .045f, .05f, .10f, {1, .7f, .3f}, 1, FLAME, 0);
      add(p + v * .1f, v * 1.4f + vec3{0, .3f, 0}, .7f, .04f, .30f, {.75f, .74f, .72f}, .16f, VAPOUR, -.3f, 2);
      shine(p + v * .2f, {2.4f, 1.5f, .6f}, 5, .06f);
      break;
    case A_TYRE:
      if (q.y > .5f) {
        add(p + vec3{0, .1f, 0}, v + vec3{r.r(-.7f, .7f), r.r(.5f, 1.8f), r.r(-.7f, .7f)}, r.r(.7f, 1.6f), .16f, r.r(.7f, 1.5f), {.50f, .42f, .30f},
            .16f + .18f * k, VAPOUR, .2f, 1.6f);
        if (k > .4f) spray(p, v * 1.4f + vec3{0, 2, 0}, 3, 1.6f, {.16f, .12f, .07f}, 1, .018f, DROP, 9.8f, .8f);
      } else
        add(p + vec3{0, .10f, 0}, v + vec3{r.r(-.6f, .6f), r.r(.25f, .9f), r.r(-.6f, .6f)}, r.r(.8f, 1.9f), .20f, r.r(.9f, 1.8f), {.86f, .87f, .89f},
            .10f + .20f * k, VAPOUR, -.22f, 1.5f);
      break;
    case A_DUST:
      for (int i = 0; i < 5 + (int)(16 * k); i++)
        add(p + r.dir() * .3f, v + r.dir() * r.r(.4f, 2.4f) + vec3{0, .5f, 0}, r.r(.6f, 1.6f), .16f, r.r(.5f, 1.3f), {.66f, .62f, .56f}, .14f + .12f * k,
            VAPOUR, 0, 2.2f);
      break;
    case A_EXHAUST:
      add(p, v + r.dir() * (.2f + .35f * k), r.r(.5f, 1.1f), .05f, .25f + .55f * k, {.50f, .50f, .53f}, .040f - .010f * k, VAPOUR, -.35f, 1.4f);
      break;
    case A_WAKE: {
      float l = len(v);
      vec3 d = v / std::max(l, .1f), s{-d.z, 0, d.x};
      for (int i = 0; i < 6; i++) {
        float o = r.chance(.5f) ? 1.f : -1.f;
        add(p + d * r.r(-.2f, .5f) + s * (o * q.x), s * (o * r.r(.4f, 1.6f)) + d * l * .3f + vec3{0, r.r(.6f, 1.7f), 0}, r.r(.3f, .7f), r.r(.01f, .03f), .02f,
            {.9f, .95f, 1}, .7f, DROP, 9.8f);
      }
      break;
    }
  }
  r = keep;
}

void Fx::shine(vec3 p, vec3 c, float rad, float life) {
  for (Glow &g : glow)
    if (len(g.p - p) < 1.6f && g.r <= rad * 1.6f) {
      g = {lerp(g.p, p, .2f), lerp(g.c, c, .3f), std::max(g.r, rad), 0, life};
      return;
    }
  if (glow.size() < 24) glow.push_back({p, c, rad, 0, life});
}

// ---- marks on the ground: tyre rubber, ruts, scorched road and foam. They carry their time, so a replay of the past does not show marks made later ----
void Fx::mark(vec3 a, vec3 b, float w, float k, int surf, float disc) {
  if (past) return;
  if (marks.empty()) marks.resize(MARKS);
  Mark m;
  m.a = a;
  m.b = b;
  m.ka = m.kb = k;
  m.t = gTime;
  m.kind = surf == SF_WATER ? 2 : surf == SF_GRASS || surf == SF_DIRT ? 1 : 0;
  m.disc = disc > 0;
  if (m.disc) {
    float y = m.kind == 2 ? a.y : W.ground(a.x, a.z, a.y + .3f).y + .02f;
    m.a = {a.x - disc, y, a.z};
    m.b = {a.x + disc, y, a.z};
    m.sa = m.sb = {0, 0, disc};
    if (m.kind != 2) m.kind = 3;
  } else {
    vec3 d = norm(b - a), s = norm(cross(d, vec3{0, 1, 0})) * (w * .5f);
    m.sa = m.sb = s;
    for (long i = marked - 1; i >= 0 && i > marked - 14; i--) {
      const Mark &o = marks[i % MARKS];
      if (len(o.b - a) < .004f && dot(o.sb, s) > 0) {
        m.sa = o.sb;
        m.ka = o.kb;
        break;
      }
    }
  }
  marks[marked++ % MARKS] = m;
}

void Fx::blood(vec3 p, float rad, float k, bool pool) {  // kinds 5: a splash, 6: a pool
  if (past) return;
  if (marks.empty()) marks.resize(MARKS);
  const float y = W.ground(p.x, p.z, p.y + .3f).y + .016f + .004f * r.f();
  const float a = r.r(0, TAU);
  const vec3 u{cosf(a) * rad, 0, sinf(a) * rad}, v{-u.z, 0, u.x};
  Mark m;
  m.a = vec3{p.x, y, p.z} - u;
  m.b = vec3{p.x, y, p.z} + u;
  m.sa = m.sb = v;
  m.ka = m.kb = k;
  m.t = gTime;
  m.kind = pool ? 6 : 5;
  m.disc = true;
  marks[marked++ % MARKS] = m;
}

void Fx::bloodWall(vec3 p, vec3 along, float rad, float k) {
  if (past) return;
  if (marks.empty()) marks.resize(MARKS);
  Mark m;
  m.a = p - vec3{0, rad * 1.25f, 0};
  m.b = p + vec3{0, rad * 1.25f, 0};
  m.sa = m.sb = along * rad;
  m.ka = m.kb = k;
  m.t = gTime;
  m.kind = 7;
  m.disc = true;
  marks[marked++ % MARKS] = m;
}

// ---- contact shadows: the dark right under a thing that stands on the ground, whatever the light. Filled while people and vehicles are drawn, emptied by ----
void Fx::feet(const Skel &s, float d) {  // under a person: standing, in the air or lying down. d: distance to the eye
  if (d > 70) return;
  const vec3 l = s.j[J_SOL], r_ = s.j[J_SOR], m = (l + r_) * .5f, ch = s.j[J_CHEST];
  const float far = smooth(70, 45, d);
  float y = std::min(std::min(l.y, r_.y), s.j[J_PELVIS].y - .12f);
  Ground g = W.ground(m.x, m.z, y + .35f);
  const float h = std::max(0.f, y - g.y), k = far * expf(-2.2f * h);
  if (h > 2.5f) return;
  y = g.y + .012f;
  if (ch.y - g.y < .62f) {
    vec3 a = flat(s.j[J_HEAD] - m) * .5f;
    float L = len(a);
    if (L < .2f) a = {.2f, 0, 0}, L = .2f;
    const vec3 u = a / L;
    shade({(s.j[J_HEAD].x + m.x) * .5f, y, (s.j[J_HEAD].z + m.z) * .5f}, a, vec3{-u.z, 0, u.x} * .16f, .28f, .62f * k);
    return;
  }
  vec3 w = flat(r_ - l);
  const float W_ = len(w);
  const vec3 u = W_ > .02f ? w / W_ : vec3{1, 0, 0};
  shade({m.x, y, m.z}, u * (W_ * .5f + .06f), vec3{-u.z, 0, u.x} * .10f, .42f + .3f * h, .50f * k);
  if (d > 16) return;
  for (int q = 0; q < 2; q++) {
    const vec3 f = q ? r_ : l, t = flat(s.j[q ? J_TOER : J_TOEL] - f), n = len(t) > .02f ? norm(t) : vec3{1, 0, 0};
    shade({f.x + n.x * .05f, y + .002f, f.z + n.z * .05f}, n * .13f, vec3{-n.z, 0, n.x} * .035f, .075f, .55f * k * expf(-9 * std::max(0.f, f.y - g.y)));
  }
}

void Fx::under(const VehS &o, float d) {  // under a vehicle: a dark box as wide as its body, which loosens as it leaves the ground
  if (d > 150) return;
  const VehSpec &s = VEH[o.kind];
  const vec3 f = qrot(o.q, {1, 0, 0}), up = qrot(o.q, {0, 1, 0});
  vec3 c = o.p, n = up;
  float h = 0;
  const bool bike = s.cls != VC_CAR;
  if (d < 60) {
    const Ground g = W.ground(o.p.x, o.p.z, o.p.y + .6f);
    h = std::max(0.f, o.p.y - g.y);
    if (h > .10f || up.y < .85f || fabsf(o.p.y - g.y) < .10f) {
      c.y = g.y;
      n = h > .10f || up.y < .85f ? g.n : up;
      if (up.y < .5f) h = 0;
    }
  }
  if (h > 6 || n.y < .3f) return;
  const vec3 a = norm(projPlane(f, n)), b = cross(a, n);
  const float lie = 1 - fabsf(up.y), hx = s.half.x * (bike ? .80f : .95f), hz = bike ? lerp(.10f, .42f, lie) : lerp(s.half.z * .93f, s.half.y, lie);
  shade(c + n * .014f, a * hx, b * hz, (bike ? .40f : .55f + .25f * s.half.y) + .5f * h, (bike ? .60f : .86f) * expf(-.75f * h) * smooth(150, 100, d));
}

int Fx::rate(int k, float perSec, float dt) {
  acc[k] += perSec * dt;
  int n = (int)acc[k];
  acc[k] -= n;
  return n;
}

// Advances everything to the moment of s. During a replay s comes from the past: the requests logged for the time in between are played back.
void Fx::step(const Snap &s, float dt) {
  if (dt <= 0) return;
  bool old = s.t < live - .004f;
  if (old != past) {
    past = old;
    ps.swap(kept);
    if (past) ps.clear();
    glow.clear();
    shown = 1e9f;
  }
  if (!past) {
    live = s.t;
    sim(s, dt);
    return;
  }
  if (s.t < shown || s.t > shown + .15f) {
    ps.clear();
    glow.clear();
    static Snap z;
    z = s;
    z.flags = 0;
    z.vel = {0, 0, 0};
    for (int i = 0; i < 75; i++) {
      z.t = s.t - (74 - i) / 30.f;
      again(z.t - 1 / 30.f, z.t);
      sim(z, 1 / 30.f);
    }
  } else {
    again(shown, s.t);
    sim(s, dt);
  }
  shown = s.t;  // after a cut, two and a half seconds of smoke are caught up with first
}

void Fx::again(float a, float b) {
  for (long i = std::max(0L, asked - LOG); i < asked; i++) {
    const Call &q = log[i % LOG];
    if (q.t > a && q.t <= b) run(q);
  }
}

void Fx::sim(const Snap &s, float dt) {
  for (auto &q : R.rip)
    if (q.w > 0) {
      q.z += dt;
      q.w -= dt * .55f;
    }
  size_t ng = 0;
  for (Glow &g : glow) {
    g.t += dt;
    if (g.t < g.life) glow[ng++] = g;
  }
  glow.resize(ng);
  for (const Spout &q : spout)
    if (s.t > q.t && s.t < q.t + 45 && len(q.p - s.pos) < 110) {  // the main under a broken hydrant blows for a while
      float k = smooth(45, 38, s.t - q.t);
      for (int i = rate(13, 330 * k, dt); i > 0; i--) {
        float a = r.r(0, TAU), o = r.r(0, 1.5f);
        add(q.p + vec3{0, r.r(.2f, 2.5f), 0}, {cosf(a) * o, r.r(6, 11.5f) * sqrtf(k), sinf(a) * o}, r.r(1.2f, 2.1f), r.r(.008f, .026f), .016f,
            {.90f, .95f, 1}, .75f, DROP, 9.8f, .35f);
      }
      for (int i = rate(14, 26 * k, dt); i > 0; i--) {
        float a = r.r(0, TAU);
        add(q.p + vec3{r.r(-.3f, .3f), r.r(1.5f, 5), r.r(-.3f, .3f)}, {cosf(a) * .8f, r.r(.5f, 2), sinf(a) * .8f}, r.r(.8f, 1.7f), .4f, 1.6f, {.92f, .96f, 1},
            .10f, VAPOUR, 1.6f, .8f);
      }
    }
  const vec3 water{.90f, .95f, 1.f}, steam{1.f, .985f, .965f};
  for (auto &e : W.emit) {
    if (len(e.p - s.pos) > 95) continue;
    if (e.kind == 0) {  // open hydrant: loose drops around the jet, mist, and the splash on the road
      for (int i = rate(0, 420, dt); i > 0; i--) {
        vec3 v{r.r(-.50f, .50f), r.r(1.2f, 2.6f), r.r(4.4f, 6.1f)};
        add(e.p + v * r.r(0, .3f), v, r.r(.7f, 1.05f), r.r(.003f, .010f), .008f, water, .7f, DROP, 9.8f, .2f);
      }
      for (int i = rate(13, 20, dt); i > 0; i--) {
        vec3 v{r.r(-.4f, .4f), r.r(.2f, .7f), r.r(.4f, 1.3f)};
        add(e.p + vec3{r.r(-.4f, .4f), r.r(-.35f, .0f), r.r(1.8f, 3.6f)}, v, r.r(.6f, 1.3f), .18f, .65f, water, .085f, VAPOUR, .2f, 1.2f);
      }
      for (int i = rate(14, 420, dt); i > 0; i--) {
        float a = r.r(0, TAU), q = sqrtf(r.f());
        add({e.p.x + cosf(a) * q * .50f, .03f, e.p.z + 3.05f + sinf(a) * q * .75f}, {cosf(a) * r.r(.1f, 1.3f), r.r(.6f, 2.2f), sinf(a) * .7f + r.r(0, 1.1f)},
            r.r(.2f, .45f), r.r(.003f, .009f), .006f, water, .75f, DROP, 9.8f);
      }
    }
    if (e.kind == 1) {  // fountain: spray off the plume, drops shaken from the rim jets, splashes in the pool
      for (int i = rate(1, 170, dt); i > 0; i--) {
        float a = r.r(0, TAU), q = r.r(.5f, 1.3f);
        add(e.p, {cosf(a) * q, r.r(2.5f, 3.4f), sinf(a) * q}, .95f, r.r(.006f, .012f), .010f, water, .8f, DROP, 9.8f);
      }
      for (int i = rate(3, 190, dt); i > 0; i--) {
        float a = TAU * r.i(10) / 10 + r.r(-.04f, .04f);
        vec3 q{cosf(a), 0, sinf(a)};
        add(vec3{e.p.x, .5f, e.p.z} + q * 3.0f, q * -r.r(1.2f, 1.6f) + vec3{0, r.r(3.9f, 4.4f), 0}, .9f, r.r(.005f, .011f), .010f, water, .8f, DROP, 9.8f);
      }
      for (int i = rate(2, 330, dt); i > 0; i--) {
        bool rim = r.chance(.6f);
        float a = rim ? TAU * r.i(10) / 10 + r.r(-.07f, .07f) : r.r(0, TAU), q = rim ? r.r(1.65f, 1.95f) : r.r(1.36f, 1.5f);
        add({e.p.x + cosf(a) * q, .44f, e.p.z + sinf(a) * q}, {r.r(-.5f, .5f), r.r(.6f, 1.7f), r.r(-.5f, .5f)}, r.r(.15f, .35f), r.r(.005f, .010f), .007f,
            water, .75f, DROP, 9.8f);
      }
      for (int i = rate(15, 5, dt); i > 0; i--) {
        float a = r.r(0, TAU);
        add({e.p.x + cosf(a) * 1.6f, .7f, e.p.z + sinf(a) * 1.6f}, {r.r(-.1f, .3f), .15f, r.r(-.2f, .2f)}, r.r(1, 2), .3f, .8f, water, .05f, VAPOUR, 0, .6f);
      }
    }
    if (e.kind == 2) {
      int k = 4 + (int)(&e - &W.emit[0]) % 4;
      for (int i = rate(k, 15, dt); i > 0; i--) {
        float a = r.r(0, TAU), q = sqrtf(r.f()) * .34f;
        add(e.p + vec3{cosf(a) * q, -.05f, sinf(a) * q}, {cosf(a) * q * .6f + r.r(.0f, .5f), r.r(.6f, 2.3f), sinf(a) * q * .6f + r.r(-.25f, .1f)},
            r.r(1.2f, 4.2f), r.r(.08f, .16f), r.r(.7f, 1.5f), steam, .16f, VAPOUR, -.05f, .45f);
      }
    }
    if (e.kind == 4 && len(e.p - s.pos) < 60)
      for (int i = (int)(70 * dt + r.f()); i > 0; i--) {
        float a = r.r(0, TAU), q = r.r(.2f, .7f);
        add(e.p + vec3{0, r.r(0, .9f), 0}, {cosf(a) * q, r.r(1.5f, 3.4f), sinf(a) * q}, r.r(.4f, .8f), r.r(.005f, .011f), .009f, water, .75f, DROP, 9.8f);
      }  // plain fountain plume
    if (e.kind == 3)
      for (int i = rate(8, 6, dt); i > 0; i--)
        add(e.p, {r.r(-.05f, .25f), r.r(.45f, .85f), r.r(-.1f, .1f)}, 2.0f, .06f, .50f, steam, .20f, VAPOUR, -.1f, .4f);
  }
  for (int i = rate(9, 5, dt); i > 0; i--) {
    vec3 p{r.r(-45, 45), r.r(5, 8), r.r(8, 44)};
    static const unsigned lc[] = {0xc98f24, 0xb0651f, 0xa3942c, 0x94401f};
    add(p, {r.r(-.8f, .1f), -.5f, r.r(-.4f, .3f)}, 11, .050f, .050f, rgb(lc[r.i(4)]) * r.r(.75f, 1), 1, LEAF, .1f, .9f);
  }
  float sp = len(s.vel);
  if (s.flags & SNF_GRIND) {
    bool mt = s.flags & SNF_METAL;
    for (int i = rate(10, mt ? 260 : 60, dt); i > 0; i--) {
      vec3 v = s.vel * r.r(-.15f, .55f) + r.dir() * r.r(.4f, 1.9f) + vec3{0, r.r(.3f, 1.7f), 0};
      if (mt)
        add(s.boardP + vec3{0, .01f, 0} + r.dir() * .05f, v, r.r(.10f, .55f), r.r(.003f, .006f), .002f, {9.f, 5.2f, 2.0f}, 1, SPARK, 7.5f, .6f);
      else
        add(s.boardP, v * .4f, .7f, .03f, .20f, {.78f, .74f, .68f}, .24f, VAPOUR, .5f, 2);
    }
  }
  if ((s.flags & SNF_WET) && sp > 1) {  // rooster tail off the wheels, and rings in the puddle
    vec3 side = norm(cross(norm(s.vel), {0, 1, 0}));
    for (int i = rate(11, 60 * sp, dt); i > 0; i--) {
      float q = r.chance(.5f) ? 1.f : -1.f;
      add(s.boardP + side * q * .08f - norm(s.vel) * r.r(-.2f, .3f) + vec3{0, -.03f, 0},
          s.vel * r.r(.05f, .55f) + side * q * r.r(.1f, 1.5f) + vec3{0, r.r(.5f, 2.0f), 0}, r.r(.25f, .55f), r.r(.005f, .012f), .008f, water, .8f, DROP,
          9.8f);
    }
    trail += sp * dt;
    if (trail > .55f) {
      trail = 0;
      ripple(s.boardP.x, s.boardP.z);
    }
  }
  if ((s.flags & SNF_BRAKE) && sp > 2)
    for (int i = rate(12, 30, dt); i > 0; i--) add(s.boardP, s.vel * .2f + r.dir() * .3f, .6f, .05f, .32f, {.72f, .68f, .62f}, .18f, VAPOUR, -.1f, 2);
  size_t n = 0;
  for (auto &p : ps) {
    p.life -= dt;
    if (p.life <= 0) continue;
    p.v.y -= p.grav * dt;
    p.v *= expf(-p.drag * dt);
    if (p.kind == LEAF) {
      if (p.rot >= 100) {
        ps[n++] = p;
        continue;
      }
      p.v.x += sinf(p.life * 3 + p.rot) * dt * 1.2f;
      p.v.z += cosf(p.life * 2.6f + p.rot) * dt * 1.2f;
      p.v.y = std::max(p.v.y, -.9f);
    }
    p.p += p.v * dt;
    if (p.kind == LEAF && p.p.y < 2) {
      float g = W.ground(p.p.x, p.p.z, p.p.y + .1f).y + .012f;
      if (p.p.y < g) {
        p.p.y = g;
        p.v = {0, 0, 0};
        p.rot += 100;
        p.life = std::min(p.life, 6.f);
      }
    }  // settled leaves lie flat
    if (p.kind != VAPOUR && p.kind != LEAF && p.kind != FLAME) {
      float g = terrainY(p.p.x, p.p.z) + .02f;
      if (p.p.y < g || p.p.y < waterY(p.p.x, p.p.z)) {
        if (p.kind != SPARK) continue;
        p.v.y = fabsf(p.v.y) * .4f;
        p.p.y = std::max(p.p.y, g);
      }
    }
    ps[n++] = p;
  }
  ps.resize(n);
}

void Fx::quad(float d, const vec3 *k, const float (*q)[2], vec3 c, float a, int kind, float seed, float size) {
  Quad o;
  o.d = d;
  uint8_t col[4] = {MB::b8(c.x), MB::b8(c.y), MB::b8(c.z), MB::b8(a)};
  for (int i = 0; i < 4; i++) o.v[i] = {k[i].x, k[i].y, k[i].z, size, {col[0], col[1], col[2], col[3]}, q[i][0], q[i][1], (float)kind, seed};
  qs.push_back(o);
}

// A coherent stream: camera-facing strip along a ballistic arc. The shader scrolls streaks along it and breaks it up.
void Fx::jet(const View &v, vec3 f, vec3 p0, vec3 v0, float T, float w0, float w1, float a, float seed, int seg) {
  vec3 pa, sa;
  float ta = 0;
  for (int i = 0; i <= seg; i++) {
    float t = T * i / seg;
    vec3 p = p0 + v0 * t + vec3{0, -4.9f * t * t, 0}, sd = norm(cross(v0 + vec3{0, -9.8f * t, 0}, p - v.eye)) * lerp(w0, w1, t / T);
    if (i) {
      vec3 k[4] = {pa - sa, pa + sa, p + sd, p - sd};
      float q[4][2] = {{-1, ta}, {1, ta}, {1, t}, {-1, t}};
      float d = dot((pa + p) * .5f - v.eye, f);
      if (d > .2f) quad(d, k, q, {.90f, .95f, 1.f}, a, JET, seed, w0);
    }
    pa = p;
    sa = sd;
    ta = t;
  }
}

void Fx::streams(const View &v, vec3 f) {
  for (auto &e : W.emit) {
    vec3 d = e.p - v.eye;
    float L = len(d);
    if (L > 110 || dot(d, f) < -5) continue;
    int hi = L < 30 ? 2 : 1;
    float T = gTime;
    if (e.kind == 0)
      for (int i = 0; i < 12; i++) {
        float q = (i - 5.5f) / 5.5f, h = sinf(i * 2.4f);
        vec3 u{q * .34f + sinf(T * 7 + i) * .03f, 1.95f + h * .34f + sinf(T * 9 + i * 1.7f) * .05f, 5.3f + cosf(i * 1.9f) * .40f};
        float t1 = (u.y + sqrtf(u.y * u.y + 19.6f * (e.p.y - .02f))) / 9.8f;
        jet(v, f, e.p, u, t1, .045f, .19f, .55f, i * .173f, 7 * hi);
      }
    if (e.kind == 4)
      for (int i = 0; i < 7; i++) {
        float a = TAU * i / 7, q = .16f + .12f * sinf(i * 2.7f);
        jet(v, f, e.p, {cosf(a) * q, 4.3f + .5f * sinf(i * 1.9f + T * 2.5f), sinf(a) * q}, .92f, .018f, .06f, .5f, i * .137f, 5 * hi);
      }
    if (e.kind == 1) {
      for (int i = 0; i < 13; i++) {
        float a = TAU * i / 13 + sinf(i * 5.f) * .2f, q = .80f + .32f * sinf(i * 2.7f);
        jet(v, f, e.p, {cosf(a) * q, 2.75f + .3f * sinf(i * 1.9f + T * 3), sinf(a) * q}, .70f, .020f, .050f, .62f, i * .137f, 6 * hi);
      }
      for (int i = 0; i < 10; i++) {
        float a = TAU * i / 10;
        vec3 q{cosf(a), 0, sinf(a)};
        jet(v, f, vec3{e.p.x, .47f, e.p.z} + q * 3.02f, q * -1.42f + vec3{0, 4.15f + .05f * sinf(T * 5 + i * 2.f), 0}, .85f, .016f, .040f, .72f,
            .5f + i * .091f, 7 * hi);
      }
      const int N = 20 * hi, V = 4;
      for (int i = 0; i < N; i++)
        for (int j = 0; j < V; j++) {  // the bowl overflowing
          vec3 k[4];
          float q[4][2];
          for (int c = 0; c < 4; c++) {
            float a = TAU * (i + (c == 1 || c == 2)) / N, t = .44f * (j + (c > 1)) / V, r2 = 1.27f + .34f * t;
            k[c] = {e.p.x + cosf(a) * r2, 1.355f - 4.9f * t * t, e.p.z + sinf(a) * r2};
            q[c][0] = a * 1.27f;
            q[c][1] = t;
          }
          vec3 m = (k[0] + k[2]) * .5f - v.eye;
          float dd = dot(m, f);
          if (dd > .2f) quad(dd, k, q, {.90f, .95f, 1.f}, .50f, SHEET, 0, .1f);
        }
    }
  }
  for (const Spout &q : spout) {
    float t = gTime - q.t;
    if (t < 0 || t > 45 || len(q.p - v.eye) > 100) continue;
    float k = smooth(45, 38, t);
    for (int i = 0; i < 11; i++) {
      float a = i * 2.4f + sinf(gTime * 3 + i), o = .25f + .55f * fabsf(sinf(i * 1.9f));
      jet(v, f, q.p + vec3{0, .05f, 0}, {cosf(a) * o, (10.5f + 1.6f * sinf(i * 1.3f + gTime * 6)) * sqrtf(k), sinf(a) * o}, .82f, .07f, .30f, .6f, i * .173f,
          10);
    }
  }
}

void Fx::emitQuads(const View &v) {  // everything translucent, sorted back to front
  R.parts.clear();
  qs.clear();
  vec3 f = norm(v.at - v.eye), rt = norm(cross(f, {0, 1, 0})), up = cross(rt, f);
  for (const Glow &g : glow) {
    float k = 1 - g.t / g.life;
    R.light(g.p, g.c * (k * (.85f + .15f * sinf(gTime * 31 + g.p.x))), g.r);
  }
  for (const Shade &q : shades) {
    const vec3 e = q.c - v.eye;
    const float L = len(e), A = len(q.a), B = len(q.b), ma = 1 + q.rim / A, mb = 1 + q.rim / B;
    if (dot(e, f) < -(A + B + q.rim)) continue;
    const vec3 a = q.a * ma, b = q.b * mb, m = q.c + vec3{0, L * .0006f, 0}, k[4] = {m - a - b, m + a - b, m + a + b, m - a + b};
    const float x = A * ma, z = B * mb, u[4][2] = {{-x, -z}, {x, -z}, {x, z}, {-x, z}};
    quad(0, k, u, {std::min(1.f, q.rim), 0, 0}, q.k, SHADE, B, A);
    for (int i : {0, 1, 2, 0, 2, 3}) R.parts.push_back(qs.back().v[i]);
  }
  shades.clear();
  for (long i = std::max(0L, marked - MARKS); i < marked; i++) {  // marks lie under everything else, so they go first
    const Mark &m = marks[i % MARKS];
    float age = gTime - m.t, last = m.kind == 2 ? 5.f : 150.f;
    const bool gore = m.kind >= 5;
    vec3 c = (m.a + m.b) * .5f - v.eye;
    if (age < 0 || age > last || dot(c, c) > 95 * 95 || dot(c, f) < -4) continue;
    float k = std::min(1.f, 1.6f * (1 - age / last)), d = m.disc;
    if (m.kind == 3 && m.t < scrubbed) k *= 1 - sat((gTime - scrubbed) / 5);
    if (k <= 0) continue;
    static const vec3 col[4] = {{.030f, .030f, .034f}, {.15f, .11f, .07f}, {.9f, .95f, 1}, {.022f, .020f, .018f}};
    const bool bits = m.kind == 4;
    if (bits && dot(c, c) > 45 * 45) continue;
    float lift = len(c) * .0006f;
    const vec3 sb = bits ? m.sa : m.sb;
    vec3 q[4] = {m.a - m.sa, m.b - sb, m.b + sb, m.a + m.sa};
    if (m.kind == 6) {  // spreads
      const float g = .25f + .75f * smooth(0, 9, age);
      const vec3 o = (m.a + m.b) * .5f;
      for (vec3 &p : q) p = o + (p - o) * g;
    }
    if (m.kind != 7)
      for (vec3 &p : q) p.y += lift;
    const float u[4][2] = {{-1, d ? -1.f : 0.f}, {-1, d ? 1.f : 0.f}, {1, d ? 1.f : 0.f}, {1, d ? -1.f : 0.f}};
    static const vec3 red{.058f, .005f, .004f};
    quad(0, q, u, bits ? m.sb : gore ? lerp(red, red * .45f, sat(age / 60)) : col[m.kind], 1, bits ? CRUMBS : gore ? BLOOD : MARK, (float)(i % 97), 0);
    float ka = m.ka * k * (bits || gore ? 1 : d ? .82f : .74f), kb = m.kb * k * (bits || gore ? 1 : d ? .82f : .74f);
    Quad &o = qs.back();
    o.v[0].c[3] = o.v[3].c[3] = MB::b8(ka);
    o.v[1].c[3] = o.v[2].c[3] = MB::b8(kb);
    for (int n : {0, 1, 2, 0, 2, 3}) R.parts.push_back(o.v[n]);
  }
  qs.clear();
  streams(v, f);
  for (const Particle &p : ps) {
    float d = dot(p.p - v.eye, f);
    if (d < .15f || d > 120) continue;
    float t = 1 - p.life / p.max, s = lerp(p.s0, p.s1, sqrtf(t));
    vec3 a, b;
    float al = p.a * (p.kind == VAPOUR ? smooth(0, .12f, t) * (1 - t) * sat(d * .45f - .4f) : p.kind == LEAF ? sat(p.life) : 1 - t * t);
    if (p.kind == DROP || p.kind == SPARK) {  // stretched along its motion on screen, never thinner than about a pixel
      float mn = d * (p.kind == SPARK ? .0011f : .0008f);
      if (s < mn) {
        al *= std::max(.35f, s / mn);
        s = mn;
      }
      vec3 q = projPlane(p.v, f);
      float l = len(q);
      if (l > .3f) {
        vec3 u = q / l;
        a = u * (s + l * (p.kind == SPARK ? .020f : .0065f));
        b = cross(f, u) * s;
      } else {
        a = rt * s;
        b = up * s;
      }
    } else if (p.kind == LEAF) {
      bool lie = p.rot >= 100;
      float r1 = lie ? p.rot * 7 : p.rot + p.life * 2.2f;
      if (lie) {
        a = vec3{cosf(r1), 0, sinf(r1)} * s;
        b = vec3{-sinf(r1), .25f, cosf(r1)} * s;
      } else {
        a = (rt * cosf(r1) + vec3{0, sinf(r1), 0}) * s;
        b = norm(cross(a, f) + f * sinf(r1 * 1.3f)) * s;
      }
    } else if (p.kind == FLAME) {
      al = p.a * sat(t * 12) * (1 - t) * (1 + .4f * t);
      a = rt * s;
      b = up * (s * 1.3f);
    } else {
      float r1 = p.rot + t * .5f;
      a = (rt * cosf(r1) + up * sinf(r1)) * s;
      b = (up * cosf(r1) - rt * sinf(r1)) * s;
    }
    vec3 k[4] = {p.p - a - b, p.p + a - b, p.p + a + b, p.p - a + b};
    static const float q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    quad(d, k, q,
         p.kind == SPARK   ? lerp(p.c, {6, 1.5f, .3f}, t) * .1f
         : p.kind == FLAME ? p.c * lerp(vec3{1, 1, 1}, {.42f, .20f, .12f}, t)
                           : p.c,
         al, p.kind, p.rot, s);
  }
  for (auto &e : eyes) {
    const vec3 p{e.first.x, e.first.y, e.first.z};
    const float d = dot(p - v.eye, f);
    if (d < .3f || d > 130) continue;
    const float z = std::max(e.first.w, d * .0016f);
    const vec3 a = rt * z, b = up * (z * .55f), k[4] = {p - a - b, p + a - b, p + a + b, p - a + b};
    static const float q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
    quad(d - .12f, k, q, e.second, 1, SPARK, 0, z);
  }
  eyes.clear();
  ord.clear();
  for (int i = 0; i < (int)qs.size(); i++) ord.push_back({-qs[i].d, i});
  std::sort(ord.begin(), ord.end());
  for (auto &o : ord)
    for (int i : {0, 1, 2, 0, 2, 3}) R.parts.push_back(qs[o.second].v[i]);
}
