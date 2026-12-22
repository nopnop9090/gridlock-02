// GRIDLOCK '02 - how the dead move
#include "zombies/pose.h"

#include <algorithm>
#include <cmath>

#include "people/gait.h"
#include "zombies/body.h"
#include "zombies/zombies.h"

static float dice(uint32_t s, int k) {  // 0..1, always the same for one body
  uint32_t h = s * 2654435761u + (uint32_t)k * 40503u * 65537u;
  h ^= h >> 15;
  h *= 2246822519u;
  h ^= h >> 13;
  return (h & 0xffffff) / 16777216.f;
}
static float jerk(float t, float seed) {  // still, still, then a twitch
  const float c = t * .9f + seed * 17, i = floorf(c), f = c - i, r = sinf(i * 127.1f + seed * 311.7f) * 43758.5f, h = r - floorf(r);
  return h > .55f ? sinf(f * PI) * sinf(f * 38) * (h - .4f) * 1.8f : 0.f;
}

struct Stage {  // the body in progress and its own directions
  BodyIn b;
  vec3 F, U{0, 1, 0}, R;
  uint32_t s;
  vec3 sh(int q) const { return shoulderAt(b, q); }
  void hand(int q, vec3 off, float w, vec3 palm, vec3 pole) {  // off: from the shoulder, forward / up / outward
    const float o = q ? 1.f : -1.f;
    const vec3 at = sh(q) + F * off.x + U * off.y + R * (o * off.z);
    vec3 &h = q ? b.haR : b.haL, &e = q ? b.elbR : b.elbL;
    h = lerp(h, at, w);
    e = norm(lerp(norm(e), norm(F * pole.x + U * pole.y + R * (o * pole.z)), w));
    if (w > .4f) (q ? b.pmR : b.pmL) = norm(F * palm.x + U * palm.y + R * (o * palm.z)) * .07f;
  }
  void foot(int q, vec3 at, vec3 toe, vec3 up, vec3 pole) {
    (q ? b.anR : b.anL) = at;
    (q ? b.toeR : b.toeL) = at + norm(toe) * .15f;
    (q ? b.upR : b.upL) = norm(up);
    (q ? b.kneeR : b.kneeL) = norm(pole);
  }
};

static void crawl(Stage &g, const ZomPose &q) {
  BodyIn &b = g.b;
  const vec3 F = g.F, U = g.U, R = g.R;
  const float w = sinf(q.phase), v = sat(q.speed * 1.4f), up = .20f + .16f * q.reach + .05f * sinf(q.t * 1.3f + q.seed);
  b.pelvis = U * (.145f + .012f * fabsf(w)) + R * (.03f * w * v) - F * .25f;
  b.up = norm(F + U * .05f + R * (.12f * w * v));
  b.spine = norm(F + U * up - R * (.14f * w * v));
  b.hipR = norm(R + U * (.22f * w * v));
  b.shR = norm(R + F * (.32f * w * v) - U * (.12f * w * v));
  b.look = norm(F + U * (.10f + .25f * q.reach) + R * (.35f * sinf(q.t * .9f + q.seed) * (1 - q.reach)));
  for (int k = 0; k < 2; k++) {
    const float o = k ? 1.f : -1.f;
    float c = q.phase / TAU + (k ? .25f : .75f);
    c -= floorf(c);
    float x, y;
    if (c < .62f)
      x = lerp(.46f, .02f, c / .62f), y = 0;
    else {
      const float u = (c - .62f) / .38f;
      x = lerp(.02f, .46f, smooth(0, 1, u)), y = .13f * sinf(PI * u);
    }
    x = lerp(k ? .30f : .22f, x, v);
    vec3 at = shoulderAt(b, k) + F * x + R * (o * .10f);
    at.y = .035f + y * v;
    (k ? b.haR : b.haL) = at;
    (k ? b.elbR : b.elbL) = norm(U * .8f + R * (o * .9f) - F * .3f);
    (k ? b.pmR : b.pmL) = norm(-U + F * .25f) * .07f;
    const float push = q.lost & ZL_LEGS ? .25f * std::max(0.f, sinf(q.phase + (k ? 0 : PI))) * v : .04f * sinf(q.phase + k * PI) * v;
    const vec3 hip = b.pelvis + b.hipR * (o * .095f);
    vec3 an = hip - F * (.80f - push) + R * (o * (.06f + .4f * push));
    an.y = .075f;
    g.foot(k, an, -F + U * -.25f + R * (o * .3f), -U + F * .35f, -U * .15f + R * o + F * .2f);
  }
}

static void rise(Stage &g, const ZomPose &q) {  // first the hands, then the head, then out with the elbows and up
  BodyIn &b = g.b;
  const vec3 F = g.F, U = g.U, R = g.R;
  const float a = q.a, h1 = smooth(0, .42f, a), h2 = smooth(.40f, .74f, a), h3 = smooth(.70f, 1, a), tug = sinf(a * 34) * .03f * (1 - h3);
  const float dy = lerp(lerp(-2.05f, -1.02f, h1), lerp(-.52f, 0.f, h3), h2) + tug;
  const float bend = lerp(.12f, 1.05f, h2) * (1 - h3) + .22f * h3;
  b.pelvis = U * (.93f + dy - .10f * sinf(PI * h3)) + F * (-.10f + .10f * h3 - .18f * h2 * (1 - h3));
  b.up = norm(U + F * (bend * .5f));
  b.spine = norm(U + F * bend + R * (.12f * sinf(a * 21)));
  b.shR = norm(R + F * (.35f * sinf(a * 17) * (1 - h3)));
  b.hipR = norm(R - F * (.2f * sinf(a * 17) * (1 - h3)));
  b.look = norm(F + U * lerp(.8f, -.1f, h1) + R * (.3f * sinf(a * 13)));
  for (int k = 0; k < 2; k++) {
    const float o = k ? 1.f : -1.f, c = sinf(a * 26 + k * PI);
    const vec3 s = shoulderAt(b, k), claw = s + U * (.46f + .06f * c) + F * (.12f * c + .05f) + R * (o * .12f);
    vec3 prop = F * (.34f + .05f * k) + R * (o * .34f) + U * .04f;
    if (len(prop - s) > .54f) prop = s + norm(prop - s) * .54f;
    vec3 hang = s + F * (.22f) - U * .42f + R * (o * .10f);
    vec3 h = lerp(lerp(claw, prop, smooth(.20f, .44f, a)), hang, h3);
    (k ? b.haR : b.haL) = h;
    (k ? b.elbR : b.elbL) = norm(-F * .6f + R * o + U * (.5f * (1 - h1)));
    (k ? b.pmR : b.pmL) = norm(lerp(F, -U, h1) + R * (o * -.2f)) * .07f;
    const float st = smooth(k ? .55f : .70f, k ? .80f : .95f, a);  // one leg after the other comes over the edge
    const vec3 low = b.pelvis - U * .80f + R * (o * .11f), on = U * (ANKLE + .16f * sinf(PI * st)) + F * lerp(.22f, k ? .04f : -.10f, h3) + R * (o * .12f);
    g.foot(k, lerp(low, on, st), F - U * (.5f * (1 - st)) + R * (o * .3f), U + F * (.3f * (1 - st)), F + R * (o * .3f));
  }
}

static void feed(Stage &g, const ZomPose &q) {
  BodyIn &b = g.b;
  const vec3 F = g.F, U = g.U, R = g.R;
  const float t = q.t * 2.1f + q.seed, tear = powf(std::max(0.f, sinf(t)), 6), n = sinf(t * 2.3f);
  b.pelvis = U * .43f - F * .28f;
  b.up = norm(U + F * .45f);
  b.spine = norm(U * (.42f + .35f * tear) + F + R * (.12f * n));
  b.shR = norm(R + F * (.30f * n) + U * (.2f * tear));
  b.hipR = R;
  b.look = norm(F * .7f + U * (-1.f + 1.0f * tear) + R * (.4f * n * tear));
  for (int k = 0; k < 2; k++) {
    const float o = k ? 1.f : -1.f, w = k ? tear : .4f * std::max(0.f, -n);
    const vec3 s = shoulderAt(b, k);
    (k ? b.haR : b.haL) = lerp(F * .30f + R * (o * .13f) + U * .14f, s + F * .28f - U * .10f, w);
    (k ? b.elbR : b.elbL) = norm(R * o + U * .3f - F * .4f);
    (k ? b.pmR : b.pmL) = norm(-U - F * .3f) * .10f;
    g.foot(k, b.pelvis * vec3{1, 0, 1} + U * .07f - F * .28f + R * (o * .15f), -F * .3f - U, F * -1.f - U * .2f, F - U * .5f + R * (o * .35f));
  }
}

static void board(Stage &g, const ZomPose &q) {  // sideways on a skateboard; a hop when a > 0
  BodyIn &b = g.b;
  const vec3 F = g.F, U = g.U, R = g.R;  // F: the way he rolls
  const float hop = q.a > 0 ? sinf(PI * q.a) : 0, cr = .13f + .05f * sinf(q.t * 2.2f + q.seed) + .16f * hop + .05f * fabsf(q.lean), sway = sinf(q.t * 1.7f + q.seed);
  const vec3 face = norm(R * -1.f + F * .55f), side = cross(face, U);
  b.pelvis = U * (.115f + .93f - cr * 1.25f + .10f * hop) + face * -.06f + R * (q.lean * .25f);
  b.up = norm(U + face * .22f + R * (q.lean * .8f));
  b.spine = norm(U + face * (.42f + cr) + F * (.10f + .06f * sway) + R * (q.lean * .9f));
  b.hipR = norm(side);
  b.shR = norm(side + F * (.35f + .1f * sway));
  b.look = norm(F + U * -.05f + face * .15f);
  const float push = q.b;  // 0..1 through a kick against the road
  for (int k = 0; k < 2; k++) {
    const float d = dot(side, F) > 0 ? (k ? 1.f : -1.f) : (k ? -1.f : 1.f);
    vec3 an = F * (d * .26f) + U * (ANKLE + .108f + .22f * hop) + face * -.02f;
    vec3 up = U;
    if (push > 0 && d < 0) an = lerp(an, F * (.30f - .75f * push) + U * (ANKLE + .05f * sinf(PI * push)) - face * -.24f, smooth(0, .2f, push) * smooth(1, .8f, push));
    g.foot(k, an, face + F * .2f, up, face + F * (d * .5f));
    const float o = d;
    const vec3 s = shoulderAt(b, k);
    vec3 h = s + F * (o * (.30f + .12f * hop)) - U * (.30f - .25f * hop - .06f * sinf(q.t * 3.1f + k * 2.f)) + face * .16f;
    if (q.reach > 0 && d > 0) h = lerp(h, s + F * .5f + U * .04f, q.reach);
    (k ? b.haR : b.haL) = h;
    (k ? b.elbR : b.elbL) = norm(-face - U * .5f);
    (k ? b.pmR : b.pmL) = norm(-U - F * (.6f * o)) * .07f;
  }
}

Skel zomSkel(const ZomPose &q, const Look &l) {
  Stage g;
  g.s = q.seed;
  g.F = yawDir(q.yaw);
  g.R = cross(g.F, g.U);
  const vec3 F = g.F, U = g.U, R = g.R;
  const float d0 = dice(q.seed, 1), d1 = dice(q.seed, 2), d2 = dice(q.seed, 3), d3 = dice(q.seed, 4), t = q.t + d0 * 40;
  const bool legless = q.lost & ZL_LEGS || q.kind == ZK_CRAWLER;
  g.b.shW = l.fem ? .158f : .185f;
  g.b.girth = l.belly > 1 ? 1.5f : 1.15f;
  float tilt = 0;
  if (q.move == ZM_RISE && !legless)
    rise(g, q);
  else if (q.move == ZM_FEED && !legless)
    feed(g, q);
  else if (legless)
    crawl(g, q);
  else if (q.kind == ZK_SKATER && q.move == ZM_WALK)
    board(g, q);
  else {
    Move m;
    m.phase = q.phase;
    m.speed = q.speed;
    m.lean = q.lean;
    const bool run = q.speed > 2.7f, brute = q.kind == ZK_BRUTE, fat = q.kind == ZK_BLOATER, herald = q.kind == ZK_HERALD, scream = q.kind == ZK_SCREAMER;
    m.crouch = brute ? .30f : run ? .12f : herald ? 0 : .12f + .16f * d1;
    BodyIn &b = g.b;
    const float shw = b.shW, gi = b.girth;
    b = moveBody({0, 0, 0}, q.yaw, m, l, q.t);
    b.shW = shw * (brute ? 1.12f : 1);
    b.girth = gi;
    const float st = smooth(.05f, .5f, q.speed), sw = sinf(q.phase), sl = sinf(t * .83f), sl2 = sinf(t * 1.31f + 2);
    if (!run && !brute && !herald) {  // one foot is dragged behind, turned out, and the body falls over the other
      const int k = q.seed & 1;
      const float o = k ? 1.f : -1.f, bad = (fat ? .25f : .55f + .45f * d2) * st;
      vec3 &an = k ? b.anR : b.anL, &toe = k ? b.toeR : b.toeL, &up = k ? b.upR : b.upL;
      const float x = dot(an, F);
      an += F * ((x * .5f - .15f - x) * bad) + R * (o * .05f * bad);
      an.y = lerp(an.y, ANKLE + .012f + .02f * std::max(0.f, an.y - ANKLE - .03f), bad);
      const vec3 td = norm(lerp(norm(toe - (k ? b.anR : b.anL) + F * .001f), F * .55f + R * (o * .85f) - U * .18f, bad));
      toe = an + td * .15f;
      up = norm(lerp(up, U - R * (o * .35f) + F * .15f, bad));
      const float dip = (.5f - .5f * cosf(q.phase + (k ? PI : 0.f)));
      b.pelvis += R * (-o * .045f * bad * dip) - U * (.045f * bad * dip);
      b.up = norm(b.up + R * (o * .13f * bad * (dip - .3f)));
      b.spine = norm(b.spine + R * (-o * .22f * bad * (dip - .35f)));
      // even at rest nobody stands straight
      b.kneeL = norm(b.kneeL + R * (.35f * (d1 - .3f)));
      b.kneeR = norm(b.kneeR - R * (.35f * (d2 - .3f)));
    }
    const float fall = brute ? .42f : fat ? -.06f : herald ? .02f : scream ? .16f : run ? .34f : .12f + .30f * d1;
    b.spine = norm(b.spine + F * (fall + .05f * sl) + R * ((herald ? .02f : .16f) * (d2 - .5f) * 2 + .07f * sl2 + (fat ? .16f * sw * st : 0)));
    b.shR = norm(b.shR + U * ((d3 - .5f) * (herald ? .06f : .34f)) + F * (.12f * sl));
    b.look = norm(F + U * (herald ? -.42f + .25f * jerk(t, d1) : run ? .10f : -.12f + .20f * q.reach + .12f * sl) + R * ((.30f * sl2 + .5f * jerk(t, d0)) * (1 - .8f * q.reach)));
    tilt = herald ? .35f * jerk(t * .7f, d2) : (d0 - .5f) * 1.5f + .35f * sl + .8f * jerk(t, d3);
    for (int k = 0; k < 2; k++) {
      const float o = k ? 1.f : -1.f, dk = dice(q.seed, 10 + k), c = sinf(q.phase + k * PI + dk);
      if (run && !brute) {  // arms thrown about, as if they belonged to somebody else
        g.hand(k, {.26f + .26f * c, .02f + .20f * sinf(q.phase * 2 + dk * 6), .20f + .14f * sinf(q.phase + dk * 4)}, .92f, {-.5f, -.8f, 0}, {-.6f, -.5f, .8f});
        if (q.reach > .05f) g.hand(k, {.46f, .06f + .07f * sinf(t * 9 + k * 2), .06f}, q.reach, {-.6f, -.8f, 0}, {-.3f, -.8f, .7f});
      } else if (brute)
        g.hand(k, {.10f + .20f * c * st, -.44f + .03f * sl, .24f}, .95f, {-.3f, 0, -1}, {-.8f, -.1f, .8f});
      else if (fat)
        g.hand(k, {.10f + .06f * c, -.34f, .34f + .03f * sw}, .9f, {-.2f, -.8f, -.4f}, {-.7f, -.2f, .7f});
      else if (herald)
        g.hand(k, {.10f + .03f * sl, -.40f, .22f}, .9f, {.9f, .2f, -.2f}, {-.9f, -.2f, .5f});
      else if (scream)
        g.hand(k, {.20f + .05f * jerk(t, dk), -.10f + .10f * jerk(t * 1.3f, dk + 1), .05f}, .9f, {-.7f, -.7f, 0}, {-.4f, -1, .8f});
      else {  // one arm hangs dead, the other already reaches
        const bool dead = k == (int)(q.seed >> 1 & 1);
        const float w = std::max(q.reach * (dead ? .85f : 1.f), dead ? 0.f : .35f * d3);
        g.hand(k, {.05f + .05f * c * st, -.50f + .03f * sl, .07f}, .55f, {-.2f, 0, -1}, {-1, 0, .4f});
        g.hand(k, {.44f - .10f * dk, (dead ? -.12f : .03f) + .06f * sinf(t * 1.9f + k * 2.4f) + .05f * jerk(t, dk), .09f - .05f * dk}, w, {-.75f, -.66f, 0}, {-.2f, -.9f, .6f});
      }
    }
    if (q.move == ZM_STRIKE) {
      const float a = q.a, wind = smooth(0, .40f, a) * smooth(.62f, .44f, a), hit = smooth(.40f, .52f, a) * smooth(1, .66f, a);
      const int kind = (int)q.b;
      b.spine = norm(b.spine + F * (.75f * hit - .32f * wind) + R * ((kind == 0 ? .25f : kind == 1 ? -.25f : 0) * (wind - hit)));
      b.pelvis += F * (.14f * hit - .06f * wind) - U * (.05f * hit);
      b.shR = norm(b.shR + F * ((kind == 0 ? 1 : kind == 1 ? -1 : 0) * (.7f * hit - .5f * wind)));
      b.look = norm(b.look + F * .6f + U * (kind == 3 ? .1f * wind - .25f * hit : 0));
      for (int k = 0; k < 2; k++) {
        if (kind < 2 && k != 1 - kind) continue;
        if (kind == 3) {  // the bite: grabs with both hands and brings the teeth
          g.hand(k, {.42f - .16f * hit, .06f - .02f * hit, .10f}, std::max(wind, hit), {-.3f, -.3f, -.9f}, {-.2f, -.6f, .9f});
          continue;
        }
        g.hand(k, {.02f - .05f * wind, .40f, .22f}, wind, {.5f, .3f, 0}, {.2f, .1f, 1});
        g.hand(k, {.50f, brute ? -.36f : -.08f - .10f * hit, -.06f}, hit, {-.5f, -.8f, 0}, {-.1f, -.6f, .9f});
      }
    } else if (q.move == ZM_HOLD) {
      const float j = sinf(t * 13) * .03f;
      b.spine = norm(b.spine + F * .45f + R * (.12f * sinf(t * 5)));
      b.look = norm(F + U * (-.1f + .2f * sinf(t * 7)));
      for (int k = 0; k < 2; k++) g.hand(k, {.36f + j, .02f - .16f * k + j, -.02f}, 1, {-.2f, -.2f, -1}, {-.1f, -.7f, .9f});
    } else if (q.move == ZM_CLIMB) {
      const float a = q.a, up = smooth(.05f, .62f, a), over = smooth(.55f, .95f, a);
      b.spine = norm(U + F * (.30f + 1.1f * up * (1 - over)));
      b.pelvis += F * (-.22f * (1 - over)) - U * (.28f * sinf(PI * sat(a * 1.2f)));
      for (int k = 0; k < 2; k++) {
        g.hand(k, {.30f, lerp(.42f, -.42f, up), .10f}, 1 - over, {-.3f, -.9f, 0}, {-.6f, .2f, 1});
        const vec3 an = b.pelvis - U * (.62f - .32f * std::max(0.f, sinf(a * 15 + k * PI))) + F * .16f + R * ((k ? 1.f : -1.f) * .13f);
        if (over < .9f) g.foot(k, lerp(an, k ? b.anR : b.anL, over), F - U * .4f, U + F * .3f, F + R * (k ? .5f : -.5f));
      }
    } else if (q.move == ZM_AIR) {
      b.spine = norm(U + F * .2f);
      for (int k = 0; k < 2; k++) {
        g.hand(k, {.14f + .1f * sinf(t * 11 + k), .30f + .1f * sinf(t * 13 + k * 2), .36f}, 1, {.2f, -.6f, 0}, {-.6f, -.2f, .7f});
        g.foot(k, b.pelvis - U * .72f + F * (k ? .16f : -.2f) + R * (k ? .13f : -.13f), F - U * .5f, U, F);
      }
    } else if (q.move == ZM_SCREAM) {
      const float a = smooth(0, .22f, q.a) * smooth(1, .88f, q.a), v = sinf(q.t * 47) * .035f * a;
      b.spine = norm(U - F * (.38f * a) + R * v);
      b.pelvis += F * (.10f * a);
      b.look = norm(F * (1 - .45f * a) + U * (.95f * a) + R * v);
      tilt = v * 6;
      for (int k = 0; k < 2; k++) g.hand(k, {-.22f, -.38f + v, .30f}, a, {.7f, .5f, 0}, {-.8f, -.1f, .5f});
    } else if (q.move == ZM_THROW) {
      const float w = smooth(0, .5f, q.a) * smooth(.72f, .55f, q.a), h = smooth(.52f, .66f, q.a) * smooth(1, .8f, q.a);
      b.spine = norm(b.spine + F * (.7f * h - .5f * w));
      for (int k = 0; k < 2; k++) {
        g.hand(k, {-.02f, .46f, .10f}, w, {.4f, -.6f, 0}, {.4f, .2f, 1});
        g.hand(k, {.46f, .02f, .06f}, h, {-.5f, -.7f, 0}, {-.1f, -.6f, .9f});
      }
    } else if (q.move == ZM_CHARGE) {
      b.spine = norm(b.spine + F * .85f + R * (.10f * sw));
      b.look = norm(F + U * .25f);
      g.hand(0, {.38f, -.02f, -.10f}, .9f, {-.6f, -.5f, 0}, {.2f, .4f, 1});
      g.hand(1, {-.10f, -.30f + .1f * sw, .34f}, .9f, {-.4f, 0, -1}, {-.8f, .1f, .8f});
    } else if (q.move == ZM_SPEAK) {
      const float a = smooth(0, .25f, q.a) * smooth(1, .8f, q.a);
      b.look = norm(b.look + F * .4f + U * (.75f * a));
      for (int k = 0; k < 2; k++) g.hand(k, {.18f, -.08f + .30f * a + .02f * sinf(t * 3 + k), .40f}, a, {.4f, .9f, 0}, {-.7f, -.5f, .3f});
    }
  }
  if (float f = len(q.flinch); f > .01f) {  // the part above gives way to the blow
    g.b.spine = norm(g.b.spine + q.flinch * .62f);
    g.b.look = norm(g.b.look - q.flinch * .5f);
    g.b.shR = norm(g.b.shR + F * (dot(q.flinch, R) * .5f) - R * 0.f);
    const vec3 s = q.flinch * .10f;
    g.b.pelvis += s;
    g.b.haL += s * 2.6f + R * (-.10f * f);
    g.b.haR += s * 2.6f + R * (.10f * f);
  }
  if (q.shock > 0) {
    const float a = q.shock, z = q.t * 61 + d0 * 30;
    g.b.spine = norm(g.b.spine + vec3{sinf(z), 0, cosf(z * 1.3f)} * (.16f * a));
    for (int k = 0; k < 2; k++) g.hand(k, {.12f + .12f * sinf(z + k), -.16f + .16f * sinf(z * 1.7f + k * 2), .26f}, .8f * a, {-.5f, -.6f, 0}, {-.5f, -.3f, .8f});
    g.b.look = norm(g.b.look + U * (.5f * a) + R * (.4f * a * sinf(z * .8f)));
  }
  Skel k = solveBody(g.b);
  if (tilt != 0) {
    const vec3 s = norm(k.j[J_SHR] - k.j[J_SHL]) * (clampf(tilt, -1.2f, 1.2f) * .052f);
    k.j[J_HEAD] += s;
    k.j[J_LOOK] += s;
  }
  for (vec3 &p : k.j) p = q.p + p * q.scale;
  return k;
}

float zomJaw(const ZomPose &q) {
  const float d = dice(q.seed, 7), t = q.t + d * 50;
  if (q.move == ZM_SCREAM) return .95f * smooth(0, .15f, q.a) * smooth(1, .9f, q.a) + .06f * sinf(q.t * 60);
  if (q.move == ZM_FEED) return .25f + .25f * sinf(t * 7);
  if (q.move == ZM_STRIKE) return .15f + .55f * smooth(0, .35f, q.a) * smooth(.62f, .5f, q.a);
  if (q.move == ZM_SPEAK) return .12f + .14f * fabsf(sinf(q.t * 7.3f)) * fabsf(sinf(q.t * 2.9f));
  if (q.move == ZM_LIMP) return .32f + .2f * d;
  return .10f + .16f * d + .16f * std::max(0.f, sinf(t * .9f)) + .26f * q.reach * (.6f + .4f * sinf(t * 5)) + (q.speed > 2.7f ? .18f : 0);
}
