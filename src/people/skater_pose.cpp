// GRIDLOCK '02 - the board, and the pose of who stands on it
#include "people/skater_pose.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/math.h"
#include "render/mesh.h"
#include "people/skeleton.h"

// ---- the board: deck with kicks and concave, grip, graphic, trucks, wheels ----
void buildBoard(MB &m, vec4 graphic) {
  const int N = 26, K = 8;
  auto prof = [](float x) {
    float a = fabsf(x);
    return a > .245f ? powf((a - .245f) / .16f, 1.5f) * .062f : 0.f;
  };
  auto wid = [](float x) {
    float a = fabsf(x), e = .30f;
    return a > e ? .103f * sqrtf(std::max(0.f, 1 - powf((a - e) / (BOARD_HALF - e), 2.3f))) : .103f;
  };
  for (int side = 0; side < 2; side++)
    for (int i = 0; i < N; i++)
      for (int k = 0; k < K; k++) {
        float x0 = lerp(-BOARD_HALF, BOARD_HALF, (float)i / N), x1 = lerp(-BOARD_HALF, BOARD_HALF, (float)(i + 1) / N);
        float v0 = -1 + 2.f * k / K, v1 = v0 + 2.f / K;
        auto P = [&](float x, float v) { return vec3{x, DECK_Y + prof(x) + .007f * v * v - (side ? .012f : 0), v * wid(x)}; };
        vec3 a = P(x0, v0), b = P(x1, v0), c = P(x1, v1), d = P(x0, v1);
        if (side) {
          m.st = S({1, 1, 1}, M_SIGN, .3f, 0, 1);
          auto U = [&](vec3 p) { return vec2{lerp(graphic.x, graphic.z, p.x / (2 * BOARD_HALF) + .5f), lerp(graphic.y, graphic.w, p.z / .206f + .5f)}; };
          vec3 n{0, -1, 0};
          uint32_t q = m.vert(a, n, U(a));
          m.vert(b, n, U(b));
          m.vert(c, n, U(c));
          m.vert(d, n, U(d));
          m.tri(q, q + 1, q + 2);
          m.tri(q, q + 2, q + 3);
        } else {
          m.st = S(0x1a1a1c, M_GRIP, .95f);
          m.quad(d, c, b, a);
        }
      }
  m.st = S(0xd8a860, M_PLAIN, .6f);
  for (int s = -1; s <= 1; s += 2)
    for (int i = 0; i < N; i++) {
      float x0 = lerp(-BOARD_HALF, BOARD_HALF, (float)i / N), x1 = lerp(-BOARD_HALF, BOARD_HALF, (float)(i + 1) / N);
      vec3 a{x0, DECK_Y + prof(x0) + .007f, s * wid(x0)}, b{x1, DECK_Y + prof(x1) + .007f, s * wid(x1)}, dn{0, -.012f, 0};
      m.quad(a + dn, b + dn, b, a);
    }
  for (float s : {-.215f, .215f}) {
    m.st = S(0xb8bcc2, M_METAL, .3f, 0, .95f);
    m.box({s, DECK_Y - .018f, 0}, {.042f, .006f, .028f});
    m.box({s - sgn(s) * .008f, DECK_Y - .038f, 0}, {.018f, .02f, .016f});
    m.cyl({s, .030f, -.07f}, {s, .030f, .07f}, .012f, .012f, 8);
    m.st = S(0xf2efe6, M_PLAIN, .35f);
    for (float w : {-.086f, .086f}) {
      m.cyl({s, .0275f, w - .017f}, {s, .0275f, w + .017f}, .0275f, .0275f, 16);
      m.st = S(0xb8bcc2, M_METAL, .3f, 0, .9f);
      m.cyl({s, .0275f, w - .019f}, {s, .0275f, w + .019f}, .011f, .011f, 8);
      m.st = S(0xf2efe6, M_PLAIN, .35f);
    }
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
    for (float a : {-.03f, .03f})
      for (float b : {-.018f, .018f}) m.box({s + a, DECK_Y + .002f, b}, {.004f, .0015f, .004f});
  }
}

// ---- skater pose: a vector of parameters, every one eased toward a target ----
Pose restPose() {
  Pose p;
  p[P_CROUCH] = .15f;
  p[P_BEND] = .20f;
  p[P_TWIST] = .55f;
  p[P_HIPTW] = .12f;
  p[P_LX] = .20f;
  p[P_RX] = -.25f;
  p[P_LYAW] = .50f;
  p[P_RYAW] = .06f;
  p[P_ALX] = .14f;
  p[P_ALY] = -.46f;
  p[P_ALZ] = .12f;
  p[P_ARX] = -.12f;
  p[P_ARY] = -.47f;
  p[P_ARZ] = .10f;
  return p;
}

static float deckRise(float x) {
  float a = fabsf(x);
  return a > .245f ? powf((std::min(a, BOARD_HALF) - .245f) / .16f, 1.5f) * .062f : 0.f;
}

// Board frame: F toward the front (left) foot, U out of the deck, T = toe side. `body` is the up axis the rider balances around.
Skel skaterSkel(const Pose &p, vec3 board, quat bq, vec3 body, vec3 look, vec3 grabPt) {
  vec3 F = qrot(bq, {1, 0, 0}), U = qrot(bq, {0, 1, 0}), T = qrot(bq, {0, 0, 1});
  BodyIn b;
  vec3 top = board + U * DECK_Y;
  vec3 Bt = norm(projPlane(T, body)), Bf = norm(cross(body, Bt));
  if (dot(Bf, F) < 0) Bf = -Bf;
  auto foot = [&](const float *q, vec3 &an, vec3 &toe, vec3 &up) {  // pitching pivots on the ball or the heel; a standing foot follows the kick of the deck
    float on = smooth(.09f, .01f, fabsf(q[1])), r0 = deckRise(q[0] - .035f), r1 = deckRise(q[0] + .035f), rl = q[5] - on * atanf((r1 - r0) / .07f),
          sp = sinf(q[4]), cp = cosf(q[4]);
    vec3 d0 = norm(T * cosf(q[3]) + F * sinf(q[3])), n = norm(U * cosf(rl) + F * sinf(rl));
    d0 = norm(projPlane(d0, n));
    vec3 c = top + F * q[0] + U * (q[1] + on * (.006f + std::max(r0, r1) * .8f)) + T * q[2], d = d0 * cp + n * sp;
    up = n * cp - d0 * sp;
    float pv = q[4] < 0 ? .065f : -.105f;
    vec3 at = c + d0 * pv;
    an = at - d * (pv + .055f) + up * ANKLE;
    toe = an + d * .15f;
  };
  foot(&p.v[P_LX], b.anL, b.toeL, b.upL);
  foot(&p.v[P_RX], b.anR, b.toeR, b.upR);
  float cr = p[P_CROUCH], h = lerp(.845f, .36f, cr);
  vec3 mid = top + U * ANKLE;
  float ht = p[P_HIPTW], tw = p[P_TWIST], bd = p[P_BEND];
  b.up = norm(body - Bf * p[P_TILT] * .6f);
  b.hipR = norm(-Bf * cosf(ht) + Bt * sinf(ht));
  b.pelvis = mid + body * h - (Bt * cosf(ht) + Bf * sinf(ht)) * (.04f + .19f * cr) + Bf * p[P_SHX] + Bt * p[P_SHZ];
  for (int it = 0; it < 4; it++)
    for (int q = 0; q < 2; q++) {
      vec3 hp = b.pelvis + b.hipR * (q ? .095f : -.095f) - b.up * .03f, d = (q ? b.anR : b.anL) - hp;
      float l = len(d);
      if (l > .842f) b.pelvis += d * (1 - .842f / l);
    }  // never leave a foot out of reach
  vec3 fd = norm(Bt * cosf(tw * .8f) + Bf * sinf(tw * .8f));
  b.spine = norm(body * cosf(bd) + fd * sinf(bd) - Bf * p[P_TILT]);
  b.shR = norm(projPlane(-Bf * cosf(tw) + Bt * sinf(tw), b.spine));
  float g = sat(fabsf(p[P_GRAB])), go = sgn(dot(grabPt - board, T));
  bool rt = p[P_GRAB] > 0;
  vec3 gw = grabPt + T * (go * .024f) + U * .060f;  // wrist just outside the edge, fingers under the deck
  for (int it = 0; it < 6 && g > .01f; it++) {
    vec3 sh = b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f + b.shR * (rt ? .185f : -.185f), d = gw - sh;
    float e = std::max(0.f, len(d) - .535f) * g;
    d = norm(d);
    b.pelvis += d * (e * .55f);
    b.spine = norm(b.spine + projPlane(d, b.spine) * (e * 1.5f));
    b.shR = norm(projPlane(b.shR + d * (rt ? e : -e), b.spine));
  }  // the body folds until the arm is long enough
  {
    vec3 f = norm(cross(body, b.shR)), v = norm(projPlane(look, body));
    float a = atan2f(dot(cross(v, f), body), dot(f, v)), m = clampf(a, -1.25f, 1.25f);
    b.look = norm((f * cosf(m) + cross(f, body) * sinf(m)) * len(projPlane(look, body)) + body * dot(look, body));
  }  // the neck only turns so far
  vec3 ch = b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f, sl = ch - b.shR * .185f, sr = ch + b.shR * .185f;
  b.haL = sl + Bf * p[P_ALX] + body * p[P_ALY] + Bt * p[P_ALZ];
  b.haR = sr + Bf * p[P_ARX] + body * p[P_ARY] + Bt * p[P_ARZ];
  if (g > .01f) {
    vec3 &ha = rt ? b.haR : b.haL;
    ha = lerp(ha, gw, g);
    if (g > .5f) (rt ? b.pmR : b.pmL) = T * (-go * .118f);
  }
  vec3 tl = norm(b.toeL - b.anL), trr = norm(b.toeR - b.anR);
  b.kneeL = projPlane(tl, U) - Bf * .12f + body * .1f;
  b.kneeR = projPlane(trr, U) + Bf * .02f + body * .1f;
  b.elbL = -Bt * .7f - body * .7f + Bf * .35f;
  b.elbR = -Bt * .7f - body * .7f - Bf * .35f;
  return solveBody(b);
}
