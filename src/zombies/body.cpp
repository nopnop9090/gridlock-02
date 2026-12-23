// GRIDLOCK '02 - the bodies of the dead. They start as ordinary citizens from the city's wardrobe; then come the wounds.
#include "zombies/body.h"

#include <algorithm>
#include <cmath>
#include <functional>

#include "core/random.h"
#include "people/body_parts.h"
#include "people/gait.h"
#include "people/looks.h"
#include "people/skinning.h"
#include "render/mesh.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"

ZomBodies zomBodies;

static const vec3 HAIR0{.66f, .54f, .54f};  // the hue tells hair from cloth when the tints are given out
static const vec3 GORE{.30f, .045f, .035f}, MEAT{.46f, .13f, .10f}, DARK{.13f, .02f, .02f}, BONE{.72f, .66f, .50f}, HIDE{.56f, .57f, .47f};

bool zomFem(int b) { return zomBodies.look[b].fem; }

Skel ZomBodies::rest(const Look &l) {  // arms well away from the body, legs apart
  BodyIn b;
  b.shW = l.fem ? .158f : .185f;
  b.pelvis = {0, .940f, 0};
  b.up = b.spine = {0, 1, 0};
  b.hipR = b.shR = {0, 0, 1};
  b.look = {1, 0, 0};
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f;
    (q ? b.anR : b.anL) = {-.01f, ANKLE, o * .16f};
    (q ? b.toeR : b.toeL) = {.14f, ANKLE, o * .17f};
    (q ? b.kneeR : b.kneeL) = {1, 0, 0};
    (q ? b.haR : b.haL) = shoulderAt(b, q) + vec3{.02f, -.40f, o * .355f};
    (q ? b.elbR : b.elbL) = {-1, 0, 0};
  }
  Skel s = solveBody(b);
  for (int q = 0; q < 2; q++) {  // palms to the thighs, fingers loose
    vec3 ha = s.j[q ? J_HAR : J_HAL], fd = norm(ha - s.j[q ? J_ELR : J_ELL]);
    s.j[q ? J_PMR : J_PML] = ha + restPalm(fd, {1, 0, 0}, {0, 1, 0}, q) * .07f;
  }
  return s;
}

// ---- frames of the bones -----------------------------------------------------
struct M34 {
  vec3 x, y, z, p;  // axes and origin
};

static M34 axes(vec3 y, vec3 z, vec3 p) {  // y stays, z is made square to it
  z = norm(projPlane(z, y));
  return {cross(y, z), y, z, p};
}

static void rig(const Skel &s, float jaw, M34 *B) {
  const vec3 *j = s.j;
  const vec3 hr = norm(j[J_HIPR] - j[J_HIPL]), sr = norm(j[J_SHR] - j[J_SHL]), up = norm(j[J_CHEST] - j[J_PELVIS]), nu = norm(j[J_NECK] - j[J_CHEST]);
  B[ZB_PELVIS] = axes(up, hr, j[J_PELVIS]);
  B[ZB_CHEST] = axes(nu, sr, j[J_CHEST]);
  B[ZB_SPINE] = axes(norm(up * 1.2f + nu), norm(hr + sr), lerp(j[J_PELVIS], j[J_CHEST], .5f));
  const vec3 hd = j[J_HEAD], fw = norm(j[J_LOOK] - hd), hu = norm(projPlane(norm(hd - j[J_NECK]), fw)), rt = cross(fw, hu);
  B[ZB_HEAD] = {fw, hu, rt, hd};
  B[ZB_NECK] = axes(norm(hd - j[J_CHEST]), norm(rt + sr * .8f), j[J_NECK]);
  {
    const vec3 h = hd + fw * -.004f + hu * -.028f;  // the jaw turns about a line just in front of the ears
    const float c = cosf(jaw), n = sinf(jaw);
    B[ZB_JAW] = {fw * c - hu * n, hu * c + fw * n, rt, h};
  }
  const vec3 sf = B[ZB_CHEST].x;
  for (int q = 0; q < 2; q++) {
    const vec3 sh = j[q ? J_SHR : J_SHL], el = j[q ? J_ELR : J_ELL], ha = j[q ? J_HAR : J_HAL], pm = norm(j[q ? J_PMR : J_PML] - ha), ref = sr + sf * .12f;
    const vec3 fd = norm(ha - el);
    B[q ? ZB_UAR : ZB_UAL] = axes(norm(sh - el), ref, sh);
    B[q ? ZB_FAR : ZB_FAL] = axes(-fd, ref, el);
    B[q ? ZB_HAR : ZB_HAL] = axes(-norm(projPlane(fd, pm)), pm, ha);
    const vec3 hp = j[q ? J_HIPR : J_HIPL], kn = j[q ? J_KNR : J_KNL], an = j[q ? J_ANR : J_ANL], so = j[q ? J_SOR : J_SOL], to = j[q ? J_TOER : J_TOEL];
    B[q ? ZB_THR : ZB_THL] = axes(norm(hp - kn), hr, hp);
    B[q ? ZB_SHR : ZB_SHL] = axes(norm(kn - an), hr, kn);
    vec3 uf = an - so;
    if (dot(uf, uf) < 1e-5f) uf = kn - an;
    uf = norm(uf);
    vec3 f = projPlane(to - an, uf);
    f = dot(f, f) < 1e-6f ? cross(uf, hr) : norm(f);
    B[q ? ZB_FTR : ZB_FTL] = {f, uf, cross(f, uf), an};
  }
}

static M34 gBind[ZY_N][ZB_N];

static int hostOf(int b) {  // gear and stumps move with a part of the body
  switch (b) {
    case ZB_HAT: return ZB_HEAD;
    case ZB_VEST: return ZB_CHEST;
    case ZB_PAD_L: return ZB_UAL;
    case ZB_PAD_R: return ZB_UAR;
    case ZB_ST_NECK: return ZB_NECK;
    case ZB_ST_AL:
    case ZB_ST_AR: return ZB_CHEST;
    case ZB_ST_LL:
    case ZB_ST_LR: return ZB_PELVIS;
  }
  return b;
}

void ZomBodies::put(const ZomDress &d, const Skel &k, vec3 at, float scale, const ZomLooks &z, unsigned only) const {
  int row;
  vec4 *o = R.boneRow(row);
  if (!o) return;
  Skel l;
  for (int i = 0; i < J_N; i++) l.j[i] = (k.j[i] - at) / scale;
  M34 B[ZB_N];
  rig(l, z.jaw, B);
  const M34 *A = gBind[d.body];
  const int L = z.lost;
  unsigned gone = 0;
  auto off = [&](std::initializer_list<int> b) {
    for (int i : b) gone |= 1u << i;
  };
  if (L & ZL_HEAD) off({ZB_HEAD, ZB_JAW, ZB_HAT});
  if (L & ZL_JAW) off({ZB_JAW});
  if (L & ZL_HAT) off({ZB_HAT});
  if (L & ZL_VEST) off({ZB_VEST});
  if (L & ZL_PADS) off({ZB_PAD_L, ZB_PAD_R});
  if (L & ZL_ARM_L) off({ZB_UAL, ZB_FAL, ZB_HAL, ZB_PAD_L});
  if (L & ZL_ARM_R) off({ZB_UAR, ZB_FAR, ZB_HAR, ZB_PAD_R});
  if (L & ZL_FORE_L) off({ZB_FAL, ZB_HAL});
  if (L & ZL_FORE_R) off({ZB_FAR, ZB_HAR});
  if (L & ZL_LEG_L) off({ZB_THL, ZB_SHL, ZB_FTL});
  if (L & ZL_LEG_R) off({ZB_THR, ZB_SHR, ZB_FTR});
  if (L & ZL_SHIN_L) off({ZB_SHL, ZB_FTL});
  if (L & ZL_SHIN_R) off({ZB_SHR, ZB_FTR});
  for (int s = 0; s < 5; s++)
    if (!(L & (s == 0 ? ZL_HEAD : s == 1 ? ZL_ARM_L : s == 2 ? ZL_ARM_R : s == 3 ? ZL_LEG_L : ZL_LEG_R))) gone |= 1u << (ZB_ST_NECK + s);
  gone |= ~only;
  // where the parts that are missing are drawn together to
  auto tip = [&](int b) -> vec3 {
    switch (b) {
      case ZB_HEAD:
      case ZB_JAW:
      case ZB_HAT: return only == ~0u && (L & ZL_HEAD) ? B[ZB_NECK].p : B[ZB_HEAD].p;
      case ZB_UAL:
      case ZB_PAD_L: return B[ZB_UAL].p;
      case ZB_UAR:
      case ZB_PAD_R: return B[ZB_UAR].p;
      case ZB_FAL:
      case ZB_HAL: return gone >> ZB_UAL & 1 ? B[ZB_UAL].p : B[ZB_FAL].p;
      case ZB_FAR:
      case ZB_HAR: return gone >> ZB_UAR & 1 ? B[ZB_UAR].p : B[ZB_FAR].p;
      case ZB_THL: return B[ZB_THL].p;
      case ZB_THR: return B[ZB_THR].p;
      case ZB_SHL:
      case ZB_FTL: return gone >> ZB_THL & 1 ? B[ZB_THL].p : B[ZB_SHL].p;
      case ZB_SHR:
      case ZB_FTR: return gone >> ZB_THR & 1 ? B[ZB_THR].p : B[ZB_SHR].p;
    }
    return B[hostOf(b)].p;
  };
  vec3 heart = B[ZB_CHEST].p;
  if (only != ~0u)
    for (int b = 0; b < ZB_ST_NECK; b++)
      if (only >> b & 1) {
        heart = B[hostOf(b)].p;
        break;
      }
  for (int b = 0; b < ZB_N; b++) {
    vec4 *t = o + b * 3;
    if (gone >> b & 1) {
      vec3 p = only == ~0u ? tip(b) : heart;
      t[0] = {0, 0, 0, p.x};
      t[1] = {0, 0, 0, p.y};
      t[2] = {0, 0, 0, p.z};
      continue;
    }
    const int h = hostOf(b);
    const M34 &w = B[h], &a = A[h];  // w * inverse(a)
    const vec3 r0 = a.x * w.x.x + a.y * w.y.x + a.z * w.z.x, r1 = a.x * w.x.y + a.y * w.y.y + a.z * w.z.y, r2 = a.x * w.x.z + a.y * w.y.z + a.z * w.z.z;
    t[0] = {r0.x, r0.y, r0.z, w.p.x - dot(r0, a.p)};
    t[1] = {r1.x, r1.y, r1.z, w.p.y - dot(r1, a.p)};
    t[2] = {r2.x, r2.y, r2.z, w.p.z - dot(r2, a.p)};
  }
  o[81] = {d.top.x, d.top.y, d.top.z, z.blood};
  o[82] = {d.pants.x, d.pants.y, d.pants.z, z.char_};
  o[83] = {d.skin.x, d.skin.y, d.skin.z, z.ash};
  o[84] = {d.hair.x, d.hair.y, d.hair.z, z.glow};
  mat4 X = mTrans(at);
  X.m[0] = X.m[5] = X.m[10] = scale;
  R.inst(&mesh[d.body], X, {1, 1, 1, 0}, Renderer::SKINNED + row);
}

// ---- building ----------------------------------------------------------------
enum Wound { WD_RIBS_L = 1, WD_RIBS_R = 2, WD_GUTS = 4, WD_JAW = 8, WD_SKULL = 16, WD_CHEEK = 32, WD_HAND_L = 64, WD_EYE = 128, WD_THIGH = 256, WD_NECK = 512, WD_BACK = 1024 };

static float seg(vec3 p, vec3 a, vec3 b, float &t) {  // distance to a bone; t: metres along it, may run past either end
  vec3 d = b - a;
  float l = len(d);
  d = d / l;
  t = dot(p - a, d);
  return len(p - a - d * clampf(t, 0, l));
}

struct Maker {  // one body being made
  Mesh m;
  MB b{&m};
  Look L;
  Skel s;
  Rng r{1};
  int wounds = 0;
  size_t own = 0;  // vertices from here on already know their bone
  std::vector<uint8_t> bone, tint, lean;

  vec3 head(vec3 q) const { return s.j[J_HEAD] + q; }
  void know(int bn, int tn = ZT_NONE) {  // everything added since the last call belongs to this bone
    bone.resize(m.v.size(), (uint8_t)bn);
    tint.resize(m.v.size(), (uint8_t)tn);
    lean.resize(m.v.size(), 0);
  }

  void flesh() {  // the body under the clothes, seen where they are torn
    const vec3 *j = s.j;
    for (int q = 0; q < 2; q++) {
      b.st = S(HIDE * .75f, M_SKIN, .55f);
      const vec3 h = j[q ? J_HIPR : J_HIPL], k = j[q ? J_KNR : J_KNL], a = j[q ? J_ANR : J_ANL];
      b.cyl(h, lerp(h, k, .5f), .066f, .060f, 10, false);
      b.cyl(lerp(h, k, .5f), k, .060f, .044f, 10, false);
      b.cyl(k, lerp(k, a, .35f), .044f, .046f, 10, false);
      b.cyl(lerp(k, a, .35f), a, .046f, .030f, 10, false);
      b.ball(k, {.045f, .045f, .045f}, 10, 6);
      const vec3 u = j[q ? J_SHR : J_SHL], e = j[q ? J_ELR : J_ELL], w = j[q ? J_HAR : J_HAL];
      b.cyl(u, e, .038f, .030f, 9, false);
      b.cyl(e, w, .031f, .021f, 9, false);
    }
    Ring g[9];
    static const float Y[9] = {-.08f, .0f, .08f, .16f, .24f, .32f, .38f, .43f, .47f}, WX[9] = {.13f, .142f, .130f, .118f, .128f, .140f, .142f, .120f, .07f},
                       DX[9] = {.085f, .092f, .080f, .076f, .088f, .096f, .092f, .072f, .05f};
    const float f = L.fem ? .88f : 1;
    for (int i = 0; i < 9; i++) g[i] = {{0, .940f + Y[i], 0}, {0, 0, WX[i] * f}, {DX[i] * f, 0, 0}, (i & 1 ? MEAT : GORE) * .75f, M_SKIN, .4f};
    b.loft(g, 9, 14);
  }

  // Takes away what lies inside an egg, except the flesh below index keep. Returns how much went.
  int cut(vec3 c, vec3 e, uint32_t keep, float rough_ = .25f) {
    std::vector<uint32_t> o;
    int n = 0;
    for (size_t t = 0; t < m.i.size(); t += 3) {
      const vec3 p = (m.v[m.i[t]].p + m.v[m.i[t + 1]].p + m.v[m.i[t + 2]].p) / 3;
      vec3 d = p - c;
      d = {d.x / e.x, d.y / e.y, d.z / e.z};
      const float w = 1 + rough_ * sinf(p.y * 71 + p.z * 53) + rough_ * .6f * sinf(p.z * 113 - p.y * 37 + p.x * 29);
      if (m.i[t] >= keep && dot(d, d) < w * w)
        n++;
      else
        for (int k = 0; k < 3; k++) o.push_back(m.i[t + k]);
    }
    m.i.swap(o);
    return n;
  }
  void stain(vec3 c, float R_, vec3 col, float k) {  // soaks the cloth and skin around a wound
    for (size_t i = 0; i < m.v.size(); i++) {
      Vtx &v = m.v[i];
      if (i < tint.size() && tint[i] == ZT_EYE) continue;
      float d = len(v.p - c), w = k * smooth(R_, R_ * .3f, d + .02f * sinf(v.p.y * 90 + v.p.z * 60));
      if (w <= 0) continue;
      const float q[3] = {col.x, col.y, col.z};
      for (int a = 0; a < 3; a++) v.c[a] = MB::b8(lerp(v.c[a] / 255.f, q[a], w));
      v.m[1] = MB::b8(lerp(v.m[1] / 255.f, .35f, w));
    }
  }
  void rag(vec3 at, vec3 d, vec3 n, float w, vec3 col) {  // a strip of torn cloth
    const vec3 z = norm(cross(d, n)) * w;
    b.st = S(col, M_CLOTH, .95f);
    vec3 e = at + d * .55f + n * .012f, f = at + d + n * .004f;
    b.quad(at - z, at + z, e + z * .7f, e - z * .8f);
    b.quad(e - z * .8f, e + z * .7f, f + z * .15f, f - z * .1f);
  }
};

static void ribs(Maker &k, float sd, uint32_t keep, vec3 cloth) {  // a hole in the side, with the cage showing
  const vec3 c{.075f, 1.215f, sd * .085f};
  k.stain(c, .24f, {.17f, .015f, .012f}, .95f);
  k.cut(c, {.13f, .135f, .085f}, keep);
  k.b.st = S(DARK, M_PLAIN, .3f);
  k.b.ball({.010f, 1.21f, sd * .06f}, {.055f, .13f, .070f}, 10, 7);
  k.know(ZB_CHEST);
  for (int i = 0; i < 6; i++) {
    const float y = 1.325f - .040f * i, w = .137f - .004f * abs(i - 2), d = .101f - .003f * abs(i - 2);
    vec3 q[8];
    const int end = i == 2 ? 5 : i == 4 ? 6 : 7;  // two are broken
    for (int s = 0; s <= end; s++) {
      const float a = lerp(.10f, 2.15f, s / 7.f);
      q[s] = {cosf(a) * d, y - .032f * sinf(a * .9f) + .018f * (s / 7.f), sd * sinf(a) * w};
    }
    k.b.st = S(BONE * (.85f + .05f * (i % 3)), M_PLAIN, .45f);
    for (int s = 0; s < end; s++) k.b.cyl(q[s], q[s + 1], .0092f, .0088f, 6, s == end - 1);
    k.b.st = S(MEAT * .7f, M_PLAIN, .25f);
    if (i < 5) k.b.cyl(q[1] - vec3{.012f, .02f, 0}, q[4] - vec3{.0f, .02f, 0} * 1.0f, .010f, .007f, 5, false);
  }
  k.know(ZB_CHEST);
  for (int i = 0; i < 5; i++) {
    const float a = -1.4f + i * .75f;
    const vec3 p = c + vec3{.028f - .03f * fabsf(sinf(a)), .125f * sinf(a), sd * .085f * cosf(a)};
    k.rag(p, vec3{.012f, -.055f - .02f * (i & 1), sd * .012f}, norm(vec3{.8f, .1f, sd * .5f}), .014f, cloth);
  }
  k.know(ZB_CHEST, ZT_TOP);
}

static void guts(Maker &k, uint32_t keep, float belly) {
  const float fx_ = .10f + belly * .08f;
  const vec3 c{fx_ - .02f, 1.045f, .02f};
  k.stain(c, .27f, {.18f, .014f, .012f}, .95f);
  k.cut(c, {.10f + .06f * belly, .088f, .105f}, keep);
  k.b.st = S(DARK, M_PLAIN, .28f);
  k.b.ball({fx_ - .075f, 1.045f, .02f}, {.05f, .085f, .10f}, 10, 7);
  k.know(ZB_SPINE);
  std::vector<vec3> q;
  for (int i = 0; i < 26; i++) {
    const float t = i / 25.f, a = i * .62f;
    q.push_back(t < .62f ? vec3{fx_ - .03f + .016f * sinf(a * 1.7f), 1.10f - .13f * t, .02f + .068f * sinf(a)}
                         : vec3{fx_ + .012f + .012f * sinf(a), 1.02f - .52f * (t - .62f), .03f + .022f * sinf(a * 1.3f)});
  }
  for (size_t i = 0; i + 1 < q.size(); i++) {
    k.b.st = S(lerp(vec3{.52f, .22f, .19f}, vec3{.40f, .12f, .13f}, .5f + .5f * sinf(i * 2.3f)), M_PLAIN, .22f);
    k.b.cyl(q[i], q[i + 1], .0155f, .0155f, 7, false);
    k.b.ball(q[i + 1], {.0165f, .0165f, .0165f}, 7, 4);
  }
  k.know(ZB_SPINE);
}

static void letters(MB &b, const char *w, vec3 o, vec3 x, vec3 y, float h, float t) {  // scrawled by hand
  static const struct {
    char c;
    int n;
    float p[14];
  } F[] = {{'B', 7, {0, 0, 0, 1, .5f, .85f, .1f, .52f, .6f, .3f, .4f, .02f, 0, 0}},
           {'I', 2, {.25f, 0, .25f, 1}},
           {'J', 4, {.5f, 1, .5f, .15f, .3f, 0, 0, .2f}},
           {'A', 5, {0, 0, .3f, 1, .6f, 0, .48f, .4f, .12f, .4f}},
           {'N', 4, {0, 0, 0, 1, .5f, .05f, .5f, 1}},
           {'T', 4, {.0f, 1, .6f, 1, .3f, 1, .3f, 0}},
           {'H', 6, {0, 1, 0, 0, 0, .5f, .5f, .5f, .5f, 1, .5f, 0}},
           {'E', 7, {.5f, 1, 0, 1, 0, .5f, .4f, .5f, 0, .5f, 0, 0, .5f, 0}}};
  const vec3 n = norm(cross(x, y));
  for (; *w; w++) {
    for (auto &f : F)
      if (f.c == *w)
        for (int i = 0; i + 1 < f.n; i++) {
          const vec3 a = o + x * (f.p[i * 2] * h * .9f) + y * (f.p[i * 2 + 1] * h), c = o + x * (f.p[i * 2 + 2] * h * .9f) + y * (f.p[i * 2 + 3] * h),
                     s = norm(cross(n, c - a)) * (t * (.8f + .4f * (i & 1)));
          if (len(c - a) > .001f) b.quad(a - s, a + s, c + s * .7f, c - s * .7f);
        }
    o += x * (h * (*w == ' ' ? .45f : .80f));
  }
}

struct Plan {
  int role;
  bool fem;
  int wounds;
  float gaunt;
  const char *note;
};
static const Plan PLAN[ZY_N] = {{RL_ANY, false, WD_RIBS_L | WD_CHEEK, 1, "tee"},
                                {RL_ANY, false, WD_JAW | WD_NECK, 1, "hoodie"},
                                {RL_CLERK, false, WD_GUTS | WD_EYE, .8f, "office"},
                                {RL_CLERK, true, WD_CHEEK | WD_THIGH, 1, "secretary"},
                                {RL_ANY, true, WD_HAND_L | WD_THIGH | WD_NECK, 1.1f, "jogger"},
                                {RL_ANY, false, WD_SKULL | WD_CHEEK, 1, "jacket"},
                                {RL_ANY, true, WD_RIBS_R | WD_EYE, 1, "coat"},
                                {RL_ANY, false, WD_GUTS | WD_CHEEK | WD_THIGH, .4f, "fat"},
                                {RL_ANY, false, WD_SKULL | WD_NECK | WD_EYE, 1.3f, "old"},
                                {RL_ANY, true, WD_JAW | WD_GUTS, 1, "girl"},
                                {RL_COP, false, WD_CHEEK | WD_NECK | WD_RIBS_R, .8f, "cop"},
                                {RL_NURSE, true, WD_CHEEK | WD_NECK | WD_GUTS, 1, "nurse"},
                                {RL_WORKER, false, WD_HAND_L | WD_EYE | WD_THIGH, .8f, "worker"},
                                {RL_COOK, false, WD_JAW | WD_GUTS, .6f, "vendor"},
                                {RL_TOURIST, false, WD_RIBS_L | WD_THIGH | WD_CHEEK, .7f, "tourist"},
                                {RL_ANY, true, WD_RIBS_L | WD_EYE | WD_CHEEK, 1.2f, "bride"},
                                {RL_ANY, false, WD_GUTS | WD_THIGH, .5f, "mascot"},
                                {RL_ANY, true, WD_CHEEK | WD_HAND_L, .9f, "liberty"},
                                {RL_ANY, false, WD_CHEEK | WD_THIGH | WD_NECK, 1, "skater"},
                                {RL_ANY, false, WD_CHEEK, -.5f, "bloater"},
                                {RL_ANY, false, WD_CHEEK | WD_NECK | WD_THIGH, .9f, "riot"},
                                {RL_WORKER, false, WD_CHEEK | WD_EYE | WD_RIBS_R, .5f, "brute"},
                                {RL_NURSE, true, WD_NECK | WD_RIBS_L, 1.7f, "screamer"},
                                {RL_ANY, false, WD_EYE | WD_SKULL, 1.5f, "herald"}};

static Look lookOf(int y) {
  Rng r(900 + y * 17);
  const Plan &p = PLAN[y];
  Look l;
  for (int i = 0; i < 300; i++) {
    l = roleLook(p.role, r);
    if (l.fem == p.fem) break;
  }
  l.bag = l.hold = 0;
  l.phones = l.glasses = l.stripes = l.open = false;
  l.scale = 1;
  l.hero = true;  // the finest meshes: there is only one of each
  l.skin = HIDE;
  if (p.role == RL_ANY || p.role == RL_CLERK) {
    l.wear = p.role == RL_CLERK && !l.fem ? WR_TIE | WR_BELT : 0;
    l.hatT = 0;
    l.skirt = false;
    l.belly = 0;
    l.bulk = 1;
    l.top = l.top2 = {.78f, .76f, .76f};
    l.pants = {.76f, .78f, .76f};
    l.hair = y <= ZY_GIRL ? HAIR0 : rgb(0x2a201a);
    l.shoe = rgb(0x2a2622);
    l.sole = rgb(0x8a8578);
    l.baggy = 1.2f;
    l.longS = true;
    l.beard = 0;
  }
  switch (y) {
    case ZY_TEE: l.topT = 0, l.longS = false, l.hairT = 0, l.shoe = rgb(0x6a6862), l.beard = 3; break;
    case ZY_HOODIE: l.topT = 1, l.hairT = 6, l.baggy = 1.45f, l.shoe = rgb(0x50565e); break;
    case ZY_OFFICE: l.hairT = 8, l.shoeT = 1, l.trim = rgb(0x7a1a1e); break;
    case ZY_SECRETARY: l.topT = 0, l.skirt = true, l.hairT = 9, l.shoeT = 1; break;
    case ZY_JOGGER: l.topT = 6, l.hairT = 4, l.wear = WR_SHORTS, l.trim = rgb(0xc8c4b8), l.shoe = rgb(0x9a968a); break;
    case ZY_JACKET: l.topT = 2, l.open = true, l.beard = 2, l.hairT = 1, l.shoeT = 2; break;
    case ZY_COAT: l.topT = 3, l.hairT = 5, l.wear = WR_SCARF, l.shoeT = 1; break;
    case ZY_FAT: l.topT = 0, l.longS = false, l.belly = 1.35f, l.bulk = 1.22f, l.hairT = 8, l.wear = WR_SHORTS; break;
    case ZY_OLD: l.topT = 5, l.hairT = 8, l.shoeT = 1, l.beard = 3; break;
    case ZY_GIRL: l.topT = 0, l.longS = false, l.hairT = 1; break;
    case ZY_BRIDE:
      l.topT = 0, l.longS = false, l.skirt = true, l.hairT = 9, l.top = l.top2 = l.pants = {.70f, .69f, .64f}, l.hair = rgb(0x4a3420), l.shoeT = 1, l.shoe = rgb(0xb0aca0);
      break;
    case ZY_MASCOT: l.topT = 0, l.belly = 1.6f, l.bulk = 1.30f, l.baggy = 1.7f, l.top = l.top2 = l.pants = rgb(0x6e655c), l.shoe = rgb(0x8a5a60), l.hairT = 3; break;
    case ZY_LIBERTY:
      l.topT = 3, l.top = l.top2 = rgb(0x5f8f7c), l.pants = rgb(0x55806f), l.hair = rgb(0x4f7a69), l.hairT = 5, l.skin = rgb(0x7fa38c), l.shoe = rgb(0x4a6f60), l.skirt = true;
      break;
    case ZY_SKATER: l.topT = 0, l.longS = false, l.baggy = 1.5f, l.hatT = 2, l.capBack = true, l.hat = rgb(0x7a2222), l.hairT = 1, l.top = rgb(0x2c2c30), l.top2 = l.top, l.pants = rgb(0x5d5640), l.shoe = rgb(0x8a8578), l.hair = rgb(0x5a4024); break;
    case ZY_BLOATER: l.topT = 0, l.longS = false, l.belly = 2.6f, l.bulk = 1.42f, l.hairT = 3, l.wear = WR_SHORTS, l.top = l.top2 = rgb(0x8a8468), l.pants = rgb(0x3c4350), l.skin = rgb(0x8f9a66); break;
    case ZY_RIOT: l.topT = 2, l.hairT = 3, l.top = rgb(0x171b26), l.pants = rgb(0x14171f), l.shoeT = 2, l.shoe = rgb(0x111114), l.wear = WR_BELT | WR_PATCH, l.bulk = 1.10f; break;
    case ZY_BRUTE: l.topT = 0, l.longS = false, l.bulk = 1.50f, l.belly = .5f, l.top = l.top2 = rgb(0x5a5348), l.pants = rgb(0x35405a), l.hat = rgb(0xb88a14), l.hairT = 3, l.wear = WR_VEST, l.shoe = rgb(0x5a4024); break;
    case ZY_SCREAMER: l.topT = 0, l.longS = false, l.skirt = true, l.bulk = .84f, l.top = l.top2 = l.pants = rgb(0x7f938c), l.hairT = 1, l.hair = rgb(0x1a1614), l.wear = 0, l.skin = rgb(0xa3a28c), l.shoe = l.skin * .8f, l.sole = l.skin * .7f; break;
    case ZY_HERALD: l.topT = 3, l.hatT = 5, l.hat = l.top = l.top2 = rgb(0x1c1a18), l.pants = rgb(0x121110), l.hairT = 1, l.hair = rgb(0x5a564c), l.beard = 2, l.bulk = .92f, l.skin = rgb(0x8a8a7c), l.shoeT = 2, l.shoe = rgb(0x14110e); break;
    default: break;
  }
  return l;
}

static void build(int y, GpuMesh &out) {
  static Maker k;
  const Plan &P = PLAN[y];
  const Look &L = zomBodies.look[y];
  k = Maker();
  k.b.out = &k.m;
  k.L = L;
  k.s = ZomBodies::rest(L);
  k.r = Rng(77 + y);
  k.wounds = P.wounds;
  const vec3 *j = k.s.j;
  rig(k.s, 0, gBind[y]);
  Mesh &m = k.m;

  k.flesh();
  const uint32_t keep = (uint32_t)m.v.size();
  drawPerson(k.b, k.s, L, 0);
  k.b.X = mat4();

  // ---- the head: hollow cheeks, sunken sockets, and no more eyes of the living
  auto isEye = [&](uint32_t i) {
    const Vtx &v = m.v[i];
    const vec3 q = v.p - j[J_HEAD];
    return i >= keep && v.m[0] == M_PLAIN && q.x > .045f && q.x < .086f && q.y > 0 && q.y < .034f && fabsf(q.z) < .055f && fabsf(q.z) > .012f;
  };
  {
    std::vector<uint32_t> o;
    for (size_t t = 0; t < m.i.size(); t += 3)
      if (!(isEye(m.i[t]) && isEye(m.i[t + 1]) && isEye(m.i[t + 2]))) o.insert(o.end(), {m.i[t], m.i[t + 1], m.i[t + 2]});
    m.i.swap(o);
  }
  const float hs = L.fem ? .95f : 1;
  for (size_t i = keep; i < m.v.size(); i++) {
    Vtx &v = m.v[i];
    vec3 q = (v.p - j[J_HEAD]) / hs;
    if (v.m[0] != M_SKIN || q.y < -.17f || q.y > .16f || fabsf(q.z) > .11f || fabsf(q.x) > .14f) continue;
    const float az = fabsf(q.z), front = smooth(.0f, .05f, q.x);
    auto g = [](float d, float w) { return expf(-d * d / (w * w)); };
    const float ck = g(q.y + .036f, .024f) * g(az - .053f, .020f) * front, so = g(q.y - .016f, .017f) * g(az - .031f, .021f) * front,
                te = g(q.y - .05f, .03f) * g(az - .07f, .015f), bone = g(q.y + .006f, .012f) * g(az - .056f, .018f) * front;
    v.p.x -= (.013f * ck + .006f * so) * P.gaunt * hs;
    v.p.z -= sgn(q.z) * (.009f * ck + .006f * te - .004f * bone) * P.gaunt * hs;
    const float dk = 1 - .42f * ck - .62f * so - .2f * te;
    const vec3 col = vec3{v.c[0] / 255.f, v.c[1] / 255.f, v.c[2] / 255.f} * dk;
    const vec3 w = lerp(col, col * vec3{.95f, .62f, .66f}, sat(so * 1.2f));
    v.c[0] = MB::b8(w.x);
    v.c[1] = MB::b8(w.y);
    v.c[2] = MB::b8(w.z);
  }

  // ---- who belongs to which bone, and what takes a tint
  k.bone.assign(m.v.size(), 0);
  k.tint.assign(m.v.size(), 0);
  k.lean.assign(m.v.size(), 0);
  const bool dyed = y <= ZY_GIRL;
  for (size_t i = 0; i < m.v.size(); i++) {
    Vtx &v = m.v[i];
    const vec3 p = v.p;
    int bn = ZB_SPINE;
    float w = 0;
    const int q = p.z > 0;
    const vec3 sh = j[q ? J_SHR : J_SHL], el = j[q ? J_ELR : J_ELL], ha = j[q ? J_HAR : J_HAL], hp = j[q ? J_HIPR : J_HIPL], kn = j[q ? J_KNR : J_KNL],
               an = j[q ? J_ANR : J_ANL];
    float ta, tf, tt;
    const float da = seg(p, sh, el, ta), df = seg(p, el, ha + (ha - el) * .7f, tf), dt = seg(p, {0, .80f, 0}, {0, 1.42f, 0}, tt), arm = std::min(da, df);
    const vec3 hq = p - j[J_HEAD];
    if (p.y > 1.43f && (hq.y > -.115f || (hq.x > .02f && hq.y > -.135f)) && fabsf(p.z) < .19f && fabsf(p.x) < .24f) {
      bn = ZB_HEAD;
      if (v.m[0] == M_SKIN || L.beard) {  // the lower jaw
        const vec3 h = hq / hs;
        const float line = lerp(-.030f, -.0595f, smooth(-.01f, .07f, h.x));
        const float u = smooth(line + .002f, line - .010f, h.y) * smooth(-.012f, .030f, h.x) * smooth(-.128f, -.112f, h.y);
        if (u > .01f && fabsf(h.z) < .078f) {
          bn = ZB_JAW;
          w = 1 - u;
        }
      }
      if (hq.y < -.06f && bn == ZB_HEAD && hq.x < .05f) {
        bn = ZB_HEAD;
        w = .6f * smooth(-.06f, -.12f, hq.y);
      }
    } else if (p.y > 1.415f && fabsf(p.z) < .075f && len(vec2{p.x, p.z}) < .13f) {
      bn = ZB_NECK;
      w = smooth(1.50f, 1.42f, p.y);
    } else if (p.y > .55f && arm / .055f < dt / (.165f * L.bulk) && fabsf(p.z) > .10f && arm < .20f) {
      if (df < da || ta > UARM - .001f) {
        if (tf > FARM - .02f) {
          bn = q ? ZB_HAR : ZB_HAL;
          w = .5f * smooth(FARM + .03f, FARM - .02f, tf);
          if (tf < FARM - .005f) w = std::max(w, .5f);
        } else {
          bn = q ? ZB_FAR : ZB_FAL;
          w = .5f * smooth(.055f, 0, tf);
        }
      } else if (ta > UARM - .055f) {
        bn = q ? ZB_FAR : ZB_FAL;
        w = .5f + .5f * smooth(UARM, UARM - .055f, ta);
      } else {
        bn = q ? ZB_UAR : ZB_UAL;
        w = .5f * smooth(.09f, -.01f, ta);
      }
    } else if (p.y < hp.y + .03f) {
      float tl, ts;
      const float dl = seg(p, hp, kn, tl), ds = seg(p, kn, an, ts);
      (void)dl;
      (void)ds;
      const float below = hp.y - p.y, mid = smooth(.055f, .0f, fabsf(p.z));
      if (p.y < an.y + .035f) {
        bn = q ? ZB_FTR : ZB_FTL;
        w = .5f * smooth(an.y - .01f, an.y + .035f, p.y);
      } else if (p.y < kn.y) {
        bn = q ? ZB_SHR : ZB_SHL;
        w = .5f * smooth(.06f, 0, kn.y - p.y);
      } else if (p.y < kn.y + .06f) {
        bn = q ? ZB_SHR : ZB_SHL;
        w = .5f + .5f * smooth(0, .06f, p.y - kn.y);
      } else {
        bn = q ? ZB_THR : ZB_THL;
        w = .62f * smooth(.13f, -.03f, below);
        w = std::max(w, mid * smooth(.45f, .05f, below) * .9f);
        const float loose = sat((fabsf(p.x) - .12f) / .06f);  // skirts and coat tails swing half with the hips
        w = std::max(w, .35f * loose);
      }
    } else {
      const float h = p.y - .940f;
      if (h < .06f) {
        bn = ZB_SPINE;
        w = lerp(.5f, 1.f, smooth(.12f, .02f, h));
      } else if (h < .20f) {
        bn = ZB_SPINE;
        w = .5f * smooth(.18f, .10f, h);
      } else if (h < .30f) {
        bn = ZB_CHEST;
        w = .6f * smooth(.30f, .20f, h);
      } else {
        const float ds = len(p - sh);
        bn = ZB_CHEST;
        if (ds < .11f) {
          bn = q ? ZB_UAR : ZB_UAL;
          w = lerp(.55f, 1.f, smooth(.03f, .11f, ds));
        }
      }
    }
    k.bone[i] = (uint8_t)bn;
    k.lean[i] = MB::b8(w);
    if (v.m[0] == M_SKIN && i >= keep)
      k.tint[i] = ZT_SKIN;
    else if (dyed && v.m[0] == M_CLOTH && i >= keep) {  // which cloth: told by the tiny difference in hue the clothes were given
      const vec3 c{v.c[0] / 255.f, v.c[1] / 255.f, v.c[2] / 255.f};
      const float n = len(c) + 1e-5f;
      auto like = [&](vec3 t) { return dot(c / n, norm(t)); };
      if (bn == ZB_HEAD || (p.y > 1.2f && like(L.hair) > .9985f))
        k.tint[i] = ZT_HAIR;
      else if (like({1, 1, 1}) > .9985f)
        k.tint[i] = p.y > .98f || (bn >= ZB_UAL && bn <= ZB_HAR) || (L.topT == 3 && p.y > .5f) ? ZT_TOP : ZT_PANTS;
    }
  }
  if (P.wounds & WD_JAW) {  // what hangs on the jaw goes
    std::vector<uint32_t> o;
    for (size_t t = 0; t < m.i.size(); t += 3) {
      bool jw = false;
      for (int c = 0; c < 3; c++) jw |= k.bone[m.i[t + c]] == ZB_JAW && k.lean[m.i[t + c]] < 128;
      if (!jw) o.insert(o.end(), {m.i[t], m.i[t + 1], m.i[t + 2]});
    }
    m.i.swap(o);
  } else {  // open the lips along the line of the mouth
    std::vector<uint32_t> o;
    for (size_t t = 0; t < m.i.size(); t += 3) {
      bool a = false, c = false, lip = true;
      for (int e = 0; e < 3; e++) {
        const uint32_t i = m.i[t + e];
        const vec3 h = (m.v[i].p - j[J_HEAD]) / hs;
        const bool jw = k.bone[i] == ZB_JAW && k.lean[i] < 128;
        a |= jw;
        c |= !jw;
        lip &= h.x > .052f && fabsf(h.z) < .036f && h.y < -.045f && h.y > -.075f && k.bone[i] >= ZB_HEAD && k.bone[i] <= ZB_JAW;
      }
      if (!(a && c && lip)) o.insert(o.end(), {m.i[t], m.i[t + 1], m.i[t + 2]});
    }
    m.i.swap(o);
  }

  // ---- inside the mouth, teeth, eyes
  auto hat = [&](vec3 q) { return j[J_HEAD] + q * hs; };
  k.b.st = S(DARK * .7f, M_PLAIN, .3f);
  k.b.ball(hat({.040f, -.052f, 0}), vec3{.032f, .016f, .030f} * hs, 10, 6);
  for (int i = 0; i < 9; i++) {  // upper teeth, long and brown at the roots
    const float a = (i - 4) * .27f;
    if (i == 6) continue;
    k.b.st = S(BONE * (.72f + .1f * (i % 3)), M_PLAIN, .35f);
    k.b.box(hat({.040f + .034f * cosf(a), -.0555f - .0015f * (i % 2), .031f * sinf(a)}), vec3{.0032f, .0072f + .002f * (i % 2), .0036f} * hs);
  }
  k.know(ZB_HEAD);
  if (!(P.wounds & WD_JAW)) {
    k.b.st = S(DARK, M_PLAIN, .3f);
    k.b.ball(hat({.034f, -.073f, 0}), vec3{.036f, .012f, .030f} * hs, 10, 5);
    k.b.st = S(vec3{.36f, .10f, .10f}, M_PLAIN, .25f);
    k.b.ball(hat({.046f, -.063f, 0}), vec3{.026f, .006f, .014f} * hs, 8, 5);
    for (int i = 0; i < 9; i++) {
      const float a = (i - 4) * .26f;
      if (i == 2) continue;
      k.b.st = S(BONE * (.66f + .1f * (i % 3)), M_PLAIN, .35f);
      k.b.box(hat({.037f + .033f * cosf(a), -.0655f, .030f * sinf(a)}), vec3{.0030f, .0060f + .002f * (i % 2), .0034f} * hs);
    }
    k.know(ZB_JAW);
  } else {  // a raw ledge under the upper teeth and the tongue hanging down the throat
    k.b.st = S(MEAT * .8f, M_PLAIN, .22f);
    k.b.ball(hat({.012f, -.075f, 0}), vec3{.050f, .026f, .052f} * hs, 12, 7);
    k.b.st = S(vec3{.42f, .10f, .11f}, M_PLAIN, .2f);
    const vec3 t[] = {hat({.045f, -.072f, .004f}), hat({.060f, -.100f, .008f}), hat({.058f, -.135f, .012f}), hat({.052f, -.160f, .012f})};
    for (int i = 0; i < 3; i++) {
      k.b.cyl(t[i], t[i + 1], .013f - .002f * i, .011f - .003f * i, 7, false);
      k.b.ball(t[i + 1], vec3{1, 1, 1} * (.011f - .003f * i), 7, 4);
    }
    k.b.st = S(BONE * .8f, M_PLAIN, .4f);
    for (float o : {-1.f, 1.f}) k.b.cyl(hat({-.002f, -.035f, o * .060f}), hat({.020f, -.070f, o * .052f}), .007f, .004f, 6, true);
    k.know(ZB_HEAD);
  }
  const uint32_t crown = keep + 1;
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f;
    const vec3 c = hat({.0605f, .0155f, o * .0310f});
    if ((P.wounds & WD_EYE) && q == 0) {  // an empty socket
      k.b.st = S(DARK * .5f, M_PLAIN, .25f);
      k.b.ball(c + vec3{-.001f, 0, 0}, vec3{.0125f, .0115f, .0165f} * hs, 10, 7);
      k.b.st = S(GORE, M_PLAIN, .2f);
      k.b.cyl(c + vec3{.010f, -.006f, 0}, c + vec3{.018f, -.045f, o * .008f}, .003f, .0015f, 5, false);
      k.know(ZB_HEAD);
      continue;
    }
    k.b.st = S(vec3{.20f, .10f, .10f}, M_PLAIN, .3f);
    k.b.ball(c + vec3{-.004f, 0, 0}, vec3{.0125f, .0118f, .0170f} * hs, 10, 7);  // red rims
    k.know(ZB_HEAD);
    k.b.st = S(vec3{.66f, .68f, .55f}, M_PLAIN, .25f, .030f);
    const uint32_t e0 = (uint32_t)m.v.size();
    k.b.ball(c, vec3{.0118f, .0092f, .0132f} * hs, 10, 8);
    k.know(ZB_HEAD, ZT_EYE);
    m.i.insert(m.i.end(), {e0, crown, crown});
    k.b.st = S(vec3{.44f, .47f, .42f}, M_PLAIN, .2f, .012f);  // clouded over, no pupil
    k.b.ball(c + vec3{.0066f, -.0004f, o * .0010f}, vec3{.0056f, .0056f, .0062f} * hs, 9, 7);
    k.know(ZB_HEAD);
  }

  // ---- wounds
  const vec3 topC = L.top, headC = j[J_HEAD];
  if (P.wounds & WD_RIBS_L) ribs(k, -1, keep, topC);
  if (P.wounds & WD_RIBS_R) ribs(k, 1, keep, topC);
  if (P.wounds & WD_GUTS) guts(k, keep, L.belly);
  if (P.wounds & WD_CHEEK) {  // the side of the face is gone down to the teeth
    const float o = y & 1 ? 1.f : -1.f;
    const vec3 c = hat({.058f, -.048f, o * .040f});
    k.stain(c, .060f, {.22f, .02f, .018f}, .95f);
    k.cut(c, vec3{.030f, .019f, .021f} * hs, keep, .12f);
    k.b.st = S(GORE * .7f, M_PLAIN, .22f);
    k.b.ball(hat({.040f, -.050f, o * .030f}), vec3{.030f, .028f, .020f} * hs, 9, 6);
    k.know(ZB_HEAD);
    for (int i = 0; i < 4; i++)
      for (int u = 0; u < 2; u++) {
        k.b.st = S(BONE * (.80f + .06f * (i % 2)), M_PLAIN, .35f);
        const float a = 1.0f + i * .25f;
        k.b.box(hat({.040f + .034f * cosf(a), u ? -.0675f : -.0545f, o * (.033f * sinf(a) + .003f)}), vec3{.0040f, .0062f, .0034f} * hs);
        k.know(u && !(P.wounds & WD_JAW) ? ZB_JAW : ZB_HEAD);
      }
    for (int i = 0; i < 4; i++) {  // strings of flesh across the hole
      const float x = .050f + i * .009f;
      k.b.st = S(MEAT * .8f, M_PLAIN, .25f);
      k.b.cyl(hat({x, -.033f, o * (.047f - i * .003f)}), hat({x - .004f, -.068f, o * (.044f - i * .003f)}), .0022f, .0016f, 4, false);
    }
    k.know(ZB_HEAD);
  }
  if (P.wounds & WD_SKULL) {
    const float o = y & 1 ? 1.f : -1.f;
    const vec3 c = hat({.035f, .098f, o * .045f});
    if (y != ZY_HERALD) {
      k.stain(c, .085f, {.20f, .015f, .012f}, .95f);
      k.cut(c, vec3{.055f, .055f, .050f} * hs, keep, .2f);
      k.b.st = S(BONE * .92f, M_PLAIN, .4f);
      k.b.ball(hat({-.005f, .040f, o * .006f}), vec3{.083f, .088f, .068f} * hs, 16, 12);
      k.b.st = S(DARK, M_PLAIN, .2f);
      k.b.ball(hat({.040f, .098f, o * .030f}), vec3{.017f, .014f, .014f} * hs, 8, 6);
      k.b.st = S(vec3{.50f, .28f, .27f}, M_PLAIN, .2f);
      k.b.ball(hat({.041f, .101f, o * .032f}), vec3{.012f, .010f, .010f} * hs, 8, 6);
      k.know(ZB_HEAD);
    }
  }
  if (P.wounds & WD_NECK) {
    const vec3 c = j[J_NECK] + vec3{.025f, .02f, .045f};
    k.stain(c, .15f, {.20f, .014f, .012f}, .95f);
    k.b.st = S(GORE, M_PLAIN, .2f);
    k.b.ball(c - vec3{.004f, 0, .008f}, {.026f, .034f, .016f}, 10, 6);
    k.b.st = S(BONE * .8f, M_PLAIN, .4f);
    k.b.ball(c + vec3{-.004f, .0f, .002f}, {.009f, .024f, .009f}, 7, 5);
    k.know(ZB_NECK);
  }
  if (P.wounds & WD_HAND_L) {  // the left hand is off and two bones stick out
    const vec3 ha = j[J_HAL], d = norm(ha - j[J_ELL]), e = ha - d * .06f;
    std::vector<uint32_t> o;
    for (size_t t = 0; t < m.i.size(); t += 3)
      if (dot(m.v[m.i[t]].p - e, d) < .005f || len(m.v[m.i[t]].p - ha) > .3f) o.insert(o.end(), {m.i[t], m.i[t + 1], m.i[t + 2]});
    m.i.swap(o);
    k.stain(e, .14f, {.20f, .015f, .012f}, .95f);
    k.b.st = S(GORE, M_PLAIN, .2f);
    k.b.ball(e, {.030f, .026f, .030f}, 9, 6);
    k.b.st = S(BONE, M_PLAIN, .4f);
    k.b.cyl(e, e + d * .085f + vec3{.012f, 0, 0}, .0085f, .0060f, 6, true);
    k.b.cyl(e + vec3{-.014f, 0, 0}, e + d * .055f + vec3{-.018f, 0, 0}, .0070f, .0030f, 6, true);
    k.know(ZB_FAL);
  }
  if (P.wounds & WD_THIGH) {  // a leg of the trousers is torn open over a bite
    const int q = y & 1;
    const vec3 a = lerp(j[q ? J_HIPR : J_HIPL], j[q ? J_KNR : J_KNL], .62f), c = a + vec3{.055f, 0, (q ? .02f : -.02f)};
    k.stain(c, .20f, {.18f, .015f, .012f}, .9f);
    k.cut(c, {.055f, .10f, .055f}, keep);
    k.b.st = S(MEAT * .8f, M_PLAIN, .22f);
    k.b.ball(a + vec3{.030f, 0, 0}, {.036f, .070f, .036f}, 10, 7);
    k.b.st = S(BONE * .8f, M_PLAIN, .4f);
    k.b.cyl(a + vec3{.055f, .045f, 0}, a + vec3{.057f, -.045f, .004f}, .009f, .008f, 6, true);
    for (int i = 0; i < 4; i++)
      k.rag(c + vec3{.012f, .085f - .05f * i, (i & 1 ? .04f : -.04f)}, {.02f, -.06f, 0}, {1, 0, 0}, .014f, L.pants);
    k.know(q ? ZB_THR : ZB_THL, dyed ? ZT_PANTS : ZT_NONE);
  }

  // torn hems and holes all over
  if (y != ZY_RIOT) {
    std::vector<uint32_t> o;
    for (size_t t = 0; t < m.i.size(); t += 3) {
      const uint32_t i = m.i[t];
      const Vtx &v = m.v[i];
      const vec3 p = (v.p + m.v[m.i[t + 1]].p + m.v[m.i[t + 2]].p) / 3;
      bool go = false;
      if (i >= keep && v.m[0] == M_CLOTH && k.bone[i] != ZB_HEAD && k.bone[i] != ZB_FTL && k.bone[i] != ZB_FTR) {
        const float n = sinf(p.x * 31 + p.y * 17 + y) + sinf(p.y * 23 - p.z * 29 + 2 * y) + sinf(p.z * 37 + p.x * 19 - y);
        float lim = 2.35f;
        if (p.y < .36f) lim = lerp(.2f, 2.0f, sat((p.y - .12f) / .24f));          // trouser legs
        if ((L.skirt || L.topT == 3) && p.y < .62f) lim = lerp(.7f, 2.2f, sat((p.y - .3f) / .3f));
        if ((k.bone[i] == ZB_FAL || k.bone[i] == ZB_FAR) && L.longS) lim = 1.5f;
        go = n > lim;
      }
      if (!go) o.insert(o.end(), {m.i[t], m.i[t + 1], m.i[t + 2]});
    }
    m.i.swap(o);
  }

  // ---- stumps, folded away until they are needed
  auto stump = [&](vec3 at, vec3 d, float R_, int bn) {
    k.b.st = S(GORE, M_PLAIN, .2f);
    const vec3 u = norm(cross(d, vec3{.3f, .2f, .9f})), w = cross(d, u);
    Ring g[] = {{at - d * .02f, u * R_, w * R_, GORE * .8f, M_PLAIN, .25f}, {at + d * .012f, u * R_ * .92f, w * R_ * .9f, GORE, M_PLAIN, .2f}, {at + d * .022f, u * R_ * .4f, w * R_ * .4f, MEAT, M_PLAIN, .2f}};
    k.b.loft(g, 3, 10);
    k.b.st = S(BONE, M_PLAIN, .4f);
    k.b.cyl(at, at + d * .055f + u * .006f, R_ * .26f, R_ * .20f, 7, true);
    k.b.st = S(MEAT * .7f, M_PLAIN, .22f);
    for (int i = 0; i < 6; i++) {
      const float a = i * 1.05f;
      const vec3 e = at + (u * cosf(a) + w * sinf(a)) * (R_ * .8f);
      k.b.cyl(e, e + d * (.03f + .02f * (i % 3)) - vec3{0, .02f, 0}, R_ * .16f, .002f, 5, false);
    }
    k.know(bn);
  };
  stump(j[J_NECK] + vec3{-.005f, .015f, 0}, {0, 1, 0}, .050f, ZB_ST_NECK);
  stump(j[J_SHL] + vec3{0, -.01f, .015f}, norm(vec3{0, -.35f, -1}), .062f, ZB_ST_AL);
  stump(j[J_SHR] + vec3{0, -.01f, -.015f}, norm(vec3{0, -.35f, 1}), .062f, ZB_ST_AR);
  stump(j[J_HIPL] + vec3{0, -.05f, 0}, {0, -1, 0}, .082f, ZB_ST_LL);
  stump(j[J_HIPR] + vec3{0, -.05f, 0}, {0, -1, 0}, .082f, ZB_ST_LR);

  // ---- what makes each of the special ones
  MB &b = k.b;
  switch (y) {
    case ZY_BRIDE: {  // veil, half torn, and a bouquet nobody will catch
      for (int i = 0; i < 9; i++) {
        const float a = PI * (.30f + 1.4f * i / 9), a1 = PI * (.30f + 1.4f * (i + 1) / 9);
        if (i == 3) continue;
        b.st = S(vec3{.72f, .71f, .68f}, M_CLOTH, .95f);
        const float l = .38f + .16f * sinf(i * 2.1f);
        const vec3 t0 = hat({cosf(a) * .09f - .01f, .10f, sinf(a) * .08f}), t1 = hat({cosf(a1) * .09f - .01f, .10f, sinf(a1) * .08f});
        const vec3 m0 = hat({cosf(a) * .13f - .02f, -.05f, sinf(a) * .12f}), m1 = hat({cosf(a1) * .13f - .02f, -.05f, sinf(a1) * .12f});
        b.quad(t0, t1, m1, m0);
        b.quad(m0, m1, m1 + vec3{-.05f, -l, .01f}, m0 + vec3{-.05f, -l * .8f, -.01f});
      }
      b.st = S(vec3{.75f, .73f, .66f}, M_CLOTH, .9f);
      for (int i = 0; i < 9; i++) b.ball(hat({.03f + .05f * cosf(i * .7f), .115f, .09f * sinf(i * .7f)}), {.014f, .012f, .014f}, 6, 4);
      k.know(ZB_HAT);
      const vec3 h = j[J_HAR] + vec3{.05f, -.06f, 0};
      for (int i = 0; i < 12; i++) {
        b.st = S(i % 3 ? vec3{.30f, .03f, .04f} : vec3{.42f, .38f, .30f}, M_CLOTH, .9f);
        b.ball(h + vec3{.03f * sinf(i * 2.f) + .02f, .02f * cosf(i * 3.f), .035f * cosf(i * 1.3f)}, {.018f, .018f, .018f}, 6, 5);
      }
      b.st = S(0x2f3a1c, M_CLOTH, .9f);
      for (int i = 0; i < 4; i++) b.cyl(h, h + vec3{-.12f, -.03f + .02f * i, .02f * i - .03f}, .004f, .003f, 4, false);
      k.know(ZB_HAR);
      break;
    }
    case ZY_MASCOT: {  // a rat of foam and plush, sponsor long gone
      const vec3 c = hat({.0f, .03f, 0}), G = rgb(0x6e655c);
      const uint32_t h0 = (uint32_t)m.v.size();
      b.st = S(G, M_CLOTH, .98f);
      b.ball(c + vec3{-.03f, .05f, 0}, {.20f, .21f, .20f}, 22, 14);
      b.ball(c + vec3{.17f, -.01f, 0}, {.13f, .085f, .09f}, 16, 10);
      k.know(ZB_HAT);
      k.cut(c + vec3{.12f, -.02f, -.10f}, {.16f, .14f, .11f}, h0, .2f);  // torn open: somebody is still in there
      for (float o : {-1.f, 1.f}) {
        b.st = S(G * .9f, M_CLOTH, .98f);
        b.cyl(c + vec3{-.05f, .20f, o * .13f}, c + vec3{-.02f, .20f, o * .135f}, .095f, .095f, 16, true);
        b.st = S(rgb(0x9a6a6c), M_CLOTH, .95f);
        b.cyl(c + vec3{-.02f, .20f, o * .135f}, c + vec3{-.012f, .20f, o * .135f}, .070f, .070f, 14, true);
      }
      b.st = S(rgb(0x15151a), M_PLAIN, .12f);
      b.ball(c + vec3{.13f, .11f, .085f}, {.03f, .038f, .03f}, 12, 8);
      b.cyl(c + vec3{.125f, .10f, -.09f}, c + vec3{.16f, .02f, -.115f}, .003f, .002f, 4, false);  // the other one hangs on its thread
      b.ball(c + vec3{.165f, -.005f, -.118f}, {.028f, .034f, .028f}, 12, 8);
      b.st = S(rgb(0x8a3a44), M_PLAIN, .35f);
      b.ball(c + vec3{.30f, .015f, 0}, {.028f, .024f, .032f}, 10, 7);
      b.st = S(rgb(0xc9c0a0), M_PLAIN, .4f);
      for (float o : {-1.f, 1.f}) b.box(c + vec3{.255f, -.085f, o * .017f}, {.007f, .032f, .014f});
      b.st = S(rgb(0x1a1a1a), M_PLAIN, .6f);
      for (float o : {-1.f, 1.f})
        for (int i = 0; i < 3; i++) b.cyl(c + vec3{.23f, -.005f - .015f * i, o * .06f}, c + vec3{.25f, .01f - .03f * i, o * .20f}, .0018f, .001f, 3, false);
      k.know(ZB_HAT);
      vec3 t{-.14f, .95f, 0};
      for (int i = 0; i < 12; i++) {
        vec3 n = t + vec3{-.045f, i < 6 ? -.055f : .008f, .035f * sinf(i * .6f)};
        b.st = S(rgb(0x8a5a5c), M_CLOTH, .9f);
        b.cyl(t, n, .022f - .0014f * i, .021f - .0014f * i, 7, false);
        t = n;
      }
      k.know(ZB_PELVIS);
      break;
    }
    case ZY_LIBERTY: {
      const vec3 C = rgb(0x6fa08a);
      for (int i = 0; i < 7; i++) {
        const float a = (i - 3) * .40f;
        const vec3 d{.25f, cosf(a), sinf(a)}, p = hat({.02f, .055f, 0}) + vec3{0, cosf(a) * .07f, sinf(a) * .085f};
        b.st = S(C, M_PLAIN, .6f);
        if (i == 5)
          b.cyl(p, p + d * .05f, .012f, .010f, 5, true);  // one ray is snapped
        else
          b.cyl(p, p + d * .17f, .012f, .002f, 5, true);
      }
      for (int i = 0; i < 12; i++) {
        const float a = (i - 5.5f) * .22f;
        b.st = S(C * .9f, M_PLAIN, .6f);
        b.box(hat({.085f - .05f * (1 - cosf(a)), .075f, .10f * sinf(a)}), {.010f, .020f, .012f});
      }
      k.know(ZB_HAT);
      const vec3 h = j[J_HAR];
      b.st = S(C, M_PLAIN, .55f);
      b.cyl(h + vec3{.05f, -.12f, .02f}, h + vec3{.03f, .16f, .02f}, .012f, .022f, 8, true);
      b.st = S(rgb(0xb89030), M_METAL, .3f, 0, 0);
      b.cyl(h + vec3{.03f, .16f, .02f}, h + vec3{.03f, .19f, .02f}, .045f, .050f, 10, true);
      b.st = S(rgb(0xe0a030), M_PLAIN, .4f, .02f);
      b.ball(h + vec3{.03f, .23f, .02f}, {.028f, .055f, .028f}, 9, 7);
      k.know(ZB_HAR);
      break;
    }
    case ZY_BLOATER: {
      std::vector<uint32_t> on;
      for (size_t i = keep; i < m.v.size(); i++) {
        const int bn = k.bone[i];
        if (bn > ZB_CHEST || m.v[i].p.y < .86f) continue;
        const float h = m.v[i].p.y - .94f, g = expf(-(h - .10f) * (h - .10f) * 18);
        m.v[i].p = m.v[i].p * vec3{1 + .12f * g, 1, 1 + .52f * g};
        if (h > -.05f && h < .42f && m.v[i].p.x > -.12f) on.push_back((uint32_t)i);
      }
      for (int i = 0; i < 60 && !on.empty(); i++) {  // boils
        const uint32_t v = on[k.r.i((int)on.size())];
        const vec3 p = m.v[v].p, n = m.v[v].n;
        const float s = k.r.r(.010f, .034f);
        b.st = S(lerp(vec3{.62f, .64f, .30f}, vec3{.52f, .22f, .18f}, k.r.f()), M_PLAIN, .16f, i % 4 == 0 ? .010f : 0);
        b.ball(p, {s, s, s}, 8, 6);
        if (i % 3 == 0) {
          b.st = S(vec3{.80f, .82f, .50f}, M_PLAIN, .12f, .016f);
          b.ball(p + n * s * .75f, {s * .42f, s * .42f, s * .42f}, 6, 4);
        }
        const uint8_t bn = k.bone[v], ln = k.lean[v];
        const size_t v0 = k.bone.size();
        k.know(bn);
        for (size_t q = v0; q < k.lean.size(); q++) k.lean[q] = ln;
      }
      for (int i = 0; i < 8; i++) {
        b.st = S(vec3{.52f, .55f, .28f}, M_PLAIN, .18f);
        b.ball(hat({.04f * cosf(i * 1.9f) + .01f, .02f * sinf(i * 3.f) - .06f, .068f * (i & 1 ? 1.f : -1.f)}), vec3{1, 1, 1} * k.r.r(.010f, .022f), 7, 5);
      }
      k.know(ZB_HEAD);
      break;
    }
    case ZY_RIOT: {
      const vec3 K{.045f, .05f, .062f};
      b.st = S(K, M_PLAIN, .28f);
      const vec3 c = hat({-.012f, .030f, 0});
      Ring g[] = {{c + vec3{-.035f, -.085f, 0}, {0, 0, .108f}, {.095f, 0, 0}, K, M_PLAIN, .3f}, {c + vec3{-.012f, -.02f, 0}, {0, 0, .122f}, {.128f, 0, 0}, K, M_PLAIN, .28f},
                  {c + vec3{-.005f, .04f, 0}, {0, 0, .120f}, {.132f, 0, 0}, K, M_PLAIN, .28f},   {c + vec3{-.006f, .09f, 0}, {0, 0, .100f}, {.112f, 0, 0}, K, M_PLAIN, .28f},
                  {c + vec3{-.008f, .125f, 0}, {0, 0, .055f}, {.062f, 0, 0}, K, M_PLAIN, .28f},   {c + vec3{-.008f, .134f, 0}, {0, 0, .01f}, {.01f, 0, 0}, K, M_PLAIN, .28f}};
      const uint32_t v0 = (uint32_t)m.v.size();
      b.loft(g, 6, 24);
      k.know(ZB_HAT);
      k.cut(c + vec3{.14f, -.055f, 0}, {.115f, .085f, .105f}, v0, .02f);
      b.st = S(vec3{.10f, .12f, .14f}, M_PLAIN, .08f);  // the visor, broken off on one side
      for (int i = 0; i < 9; i++) {
        const float a = -1.0f + i * .23f, a1 = a + .23f, l0 = i > 5 ? .02f + .012f * (i & 1) : .115f + .01f * (i & 1), l1 = i > 4 ? .02f : .115f;
        const vec3 p = c + vec3{.135f * cosf(a), .035f, .128f * sinf(a)}, q = c + vec3{.135f * cosf(a1), .035f, .128f * sinf(a1)};
        b.quad(p, q, q + vec3{.008f, -l1, 0}, p + vec3{.008f, -l0, 0});
      }
      b.st = S(vec3{.55f, .55f, .52f}, M_PLAIN, .5f);
      b.box(c + vec3{.121f, .080f, 0}, {.004f, .012f, .045f});
      k.know(ZB_HAT);
      b.st = S(K * 1.25f, M_PLAIN, .55f);  // chest and back plates over the jacket
      b.roundBox({.135f, 1.25f, 0}, {.028f, .150f, .150f}, .02f);
      b.roundBox({-.135f, 1.25f, 0}, {.024f, .155f, .150f}, .02f);
      b.roundBox({.118f, 1.055f, 0}, {.026f, .050f, .125f}, .016f);
      for (float o : {-1.f, 1.f}) b.roundBox({0, 1.415f, o * .125f}, {.125f, .014f, .030f}, .01f);
      b.st = S(vec3{.62f, .62f, .58f}, M_PLAIN, .6f);
      b.box({.1645f, 1.325f, 0}, {.002f, .018f, .085f});
      b.st = S(K * .8f, M_CLOTH, .9f);
      for (int i = 0; i < 4; i++) b.roundBox({.170f, 1.18f, -.09f + .06f * i}, {.018f, .036f, .024f}, .008f);
      k.know(ZB_VEST);
      for (int q = 0; q < 2; q++) {
        const vec3 s = j[q ? J_SHR : J_SHL], e = j[q ? J_ELR : J_ELL], n = j[q ? J_KNR : J_KNL], a = j[q ? J_ANR : J_ANL];
        b.st = S(K * 1.2f, M_PLAIN, .4f);
        b.ball(s + vec3{0, .02f, q ? .02f : -.02f}, {.088f, .070f, .082f}, 14, 9);
        b.ball(lerp(s, e, .55f) + vec3{0, .01f, q ? .012f : -.012f}, {.066f, .060f, .056f}, 12, 8);
        k.know(q ? ZB_PAD_R : ZB_PAD_L);
        b.roundBox(lerp(n, a, .45f) + vec3{.048f, 0, 0}, {.022f, .155f, .050f}, .014f);
        b.ball(n + vec3{.035f, .01f, 0}, {.042f, .062f, .058f}, 12, 8);
        k.know(q ? ZB_SHR : ZB_SHL);
      }
      break;
    }
    case ZY_BRUTE: {  // arms like gateposts, one of them grown into a lump of concrete and rebar
      for (size_t i = keep; i < m.v.size(); i++) {
        const int bn = k.bone[i];
        if (bn >= ZB_UAL && bn <= ZB_HAR) {
          const int q = bn >= ZB_UAR;
          const vec3 s = j[q ? J_SHR : J_SHL], e = j[q ? J_ELR : J_ELL], h = j[q ? J_HAR : J_HAL];
          float t;
          const bool up = bn == ZB_UAL || bn == ZB_UAR;
          vec3 a = up ? s : e, c = up ? e : h + (h - e) * .6f;
          seg(m.v[i].p, a, c, t);
          const vec3 ax = a + norm(c - a) * t, d = m.v[i].p - ax;
          m.v[i].p = ax + d * (bn == ZB_HAL || bn == ZB_HAR ? 1.7f : 1.65f);
        } else if (bn == ZB_CHEST && m.v[i].p.y > 1.2f)
          m.v[i].p = vec3{0, 0, 0} + m.v[i].p * vec3{1.10f + .5f * (m.v[i].p.x < 0) * smooth(1.2f, 1.4f, m.v[i].p.y), 1.0f, 1.10f};
      }
      const vec3 h = j[J_HAR] + norm(j[J_HAR] - j[J_ELR]) * .06f;
      b.st = S(rgb(0x8a857b), M_PLAIN, .95f);
      b.ball(h, {.13f, .15f, .12f}, 8, 6);
      b.ball(h + vec3{.05f, -.08f, .04f}, {.09f, .08f, .08f}, 7, 5);
      b.ball(h + vec3{-.05f, .08f, -.03f}, {.08f, .09f, .08f}, 7, 5);
      b.st = S(rgb(0x5a3420), M_METAL, .7f);
      for (int i = 0; i < 6; i++) {
        const vec3 d = norm(vec3{sinf(i * 2.4f), -.5f + .3f * cosf(i * 1.7f), cosf(i * 2.4f)});
        b.cyl(h + d * .08f, h + d * .25f, .008f, .008f, 5, true);
      }
      k.know(ZB_HAR);
      b.st = S(BONE, M_PLAIN, .4f);
      for (int i = 0; i < 5; i++) b.cyl({-.13f - .01f * i, 1.40f - .07f * i, 0}, {-.22f - .01f * i, 1.45f - .075f * i, .01f}, .022f, .004f, 7, true);
      k.know(ZB_CHEST);
      break;
    }
    case ZY_SCREAMER: {  // the throat has swollen
      b.st = S(vec3{.55f, .24f, .22f}, M_PLAIN, .22f, .006f);
      b.ball(j[J_NECK] + vec3{.040f, .005f, 0}, {.045f, .055f, .050f}, 14, 9);
      b.st = S(vec3{.30f, .06f, .10f}, M_PLAIN, .2f);
      for (int i = 0; i < 5; i++) b.cyl(j[J_NECK] + vec3{.075f, .045f, -.03f + .015f * i}, j[J_NECK] + vec3{.070f, -.045f, -.036f + .018f * i}, .003f, .003f, 4, false);
      k.know(ZB_NECK);
      break;
    }
    case ZY_HERALD: {  // two boards on straps, as worn by those who know how it ends
      for (float o : {1.f, -1.f}) {
        const vec3 c{o * .20f, 1.08f, 0}, tl{o * .05f, 0, 0};
        b.st = S(rgb(0x8f7f5e), M_PLAIN, .9f);
        const vec3 a = c + vec3{0, .33f, -.23f} - tl * .8f, e = c + vec3{0, .33f, .23f} - tl * .8f, f = c + vec3{0, -.34f, .24f} + tl, g = c + vec3{0, -.31f, -.23f} + tl, d{o * .010f, 0, 0};
        b.quad(a, e, f, g);
        b.quad(a + d, e + d, f + d, g + d);
        const vec3 x{0, 0, o > 0 ? -1.f : 1.f}, dn = norm(g - a), up = -dn, face = d * 1.35f, org = (o > 0 ? e : a) + face + x * .035f;
        b.st = S(vec3{.06f, .05f, .05f}, M_PLAIN, .9f);
        letters(b, "THE", org + dn * .17f + x * .10f, x, up, .11f, .008f);
        b.st = S(vec3{.34f, .02f, .02f}, M_PLAIN, .4f);
        letters(b, "BIJAN", org + dn * .39f, x, up, .155f, .012f);
        b.st = S(vec3{.05f, .04f, .04f}, M_PLAIN, .9f);
        const vec3 s0 = org + dn * .37f - x * .01f + face * .1f, s1 = org + dn * .25f + x * .38f + face * .1f;
        b.quad(s0 - up * .012f, s0 + up * .016f, s1 + up * .013f, s1 - up * .010f);
        for (int i = 0; i < 6; i++) {
          const vec3 q = org + dn * (.47f + .01f * (i % 2)) + x * (.03f + .062f * i) + face * .1f;
          b.quad(q, q + x * .004f, q + x * .003f + dn * (.03f + .025f * (i % 3)), q + x * .001f + dn * (.03f + .025f * (i % 3)));
        }
      }
      b.st = S(rgb(0x2a2018), M_CLOTH, .9f);
      for (float o : {-1.f, 1.f}) b.box({0, 1.435f, o * .11f}, {.165f, .006f, .022f});
      k.know(ZB_CHEST);
      break;
    }
    case ZY_WORKER:
    case ZY_COP:
    default:
      break;
  }
  k.know(ZB_CHEST);
  // hats of the ordinary ones come off as well
  if (L.hatT && y != ZY_HERALD)
    for (size_t i = keep; i < m.v.size(); i++) {
      const vec3 q = (m.v[i].p - headC) / hs;
      const Vtx &v = m.v[i];
      const vec3 c{v.c[0] / 255.f, v.c[1] / 255.f, v.c[2] / 255.f};
      if (k.bone[i] == ZB_HEAD && k.tint[i] != ZT_SKIN && q.y > .02f && (dot(norm(c), norm(L.hat)) > .999f && dot(norm(c), norm(L.hair)) < .998f)) k.bone[i] = ZB_HAT;
    }
  for (size_t i = 0; i < m.v.size(); i++) {
    m.v[i].c[3] = (uint8_t)(k.bone[i] | k.tint[i] << 5);
    m.v[i].m[3] = k.lean[i];
  }
  out.upload(m);
}

void ZomBodies::init() {
  for (int y = 0; y < ZY_N; y++) look[y] = lookOf(y);
  for (int y = 0; y < ZY_N; y++) build(y, mesh[y]);
  Mesh m;
  MB b(&m);
  b.st = S(rgb(0x3a3937), M_METAL, .6f, 0, .5f);
  b.cyl({0, -.02f, 0}, {0, .02f, 0}, .36f, .36f, 24, true);
  b.st = S(rgb(0x4a4946), M_METAL, .5f, 0, .6f);
  for (int i = -2; i <= 2; i++)
    for (int k = -2; k <= 2; k++)
      if (i * i + k * k < 7) b.box({i * .12f, .024f, k * .12f}, {.04f, .005f, .04f});
  lid.upload(m);
  m.clear();
  b.st = S(rgb(0x4a3a2a), M_PLAIN, .95f);
  b.ball({0, 0, 0}, {.10f, .07f, .09f}, 6, 4);
  b.st = S(rgb(0x6a675f), M_PLAIN, .95f);
  b.ball({.05f, .03f, .02f}, {.06f, .05f, .05f}, 5, 3);
  clod.upload(m);
  m.clear();
  b.st = S(rgb(0x4d5530), M_PLAIN, .6f);
  b.roundBox({0, .07f, 0}, {.12f, .07f, .07f}, .01f);
  b.st = S(rgb(0xd0a030), M_METAL, .3f, .02f, .9f);
  for (int i = 0; i < 6; i++) b.cyl({-.08f + .032f * i, .13f, 0}, {-.08f + .032f * i, .18f, 0}, .010f, .006f, 7, true);
  ammo.upload(m);
  m.clear();
  b.st = S(rgb(0xd8d4c8), M_PLAIN, .5f);
  b.roundBox({0, .08f, 0}, {.13f, .08f, .05f}, .015f);
  b.st = S(rgb(0xc01818), M_PLAIN, .5f, .05f);
  for (float o : {-1.f, 1.f}) {
    b.box({0, .08f, o * .051f}, {.045f, .014f, .003f});
    b.box({0, .08f, o * .051f}, {.014f, .045f, .003f});
  }
  med.upload(m);
  m.clear();
  b.st = S(rgb(0x5f8f5a), M_PLAIN, .8f, .02f);
  for (int i = 0; i < 3; i++) b.box({.01f * i, .012f + .02f * i, .012f * (i % 2)}, {.075f, .009f, .033f});
  b.st = S(rgb(0xd8d0b0), M_PLAIN, .8f);
  b.box({.01f, .035f, .006f}, {.014f, .034f, .036f});
  cash.upload(m);
}
