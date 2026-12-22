// GRIDLOCK '02 - the body and its clothes
#include "people/skinning.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>

#include "core/math.h"
#include "render/mesh.h"
#include "world/kit.h"
#include "people/skeleton.h"
#include "people/body_parts.h"

struct Sec {
  vec3 c, a, b;
  float f = 1, k = 1;
  vec3 col;
  Mat mat = M_CLOTH;
  float sq = 0;
};             // cross-section: a = half width, b = half depth, f and k scale the front and back halves, sq squares off the front

struct Skin {  // lofted cloth and limbs, plus trim laid on the last tube
  MB *mb = nullptr;
  int n = 0, sg = 0, lap = 0;
  vec3 P[34 * 33], N[34 * 33], la[2], ld[2];
  float lr = 0, ll = 0;  // the first lap rows of a tube are kept off the thighs: start, direction, radius and length of each
  static const vec2 *circle(int seg, bool box) {
    static vec2 T[2][33][33];
    vec2 *t = T[box][seg];
    if (t[0].x == 0)
      for (int i = 0; i <= seg; i++) {
        float a = TAU * (i % seg) / seg, c = cosf(a), s = sinf(a), p = box ? .58f : 1;
        t[i] = {sgn(c) * powf(fabsf(c), p) + 1e-6f, sgn(s) * powf(fabsf(s), p)};
      }
    return t;
  }
  uint32_t put(vec3 p, vec3 nn, vec2 uv, vec3 c, Mat mt) {
    mb->out->v.push_back({p, nn, uv, {MB::b8(c.x), MB::b8(c.y), MB::b8(c.z), 255}, {mt, mt == M_SKIN ? (uint8_t)140 : (uint8_t)235, 0, 0}});
    return (uint32_t)mb->out->v.size() - 1;
  }
  void tube(const Sec *s, int n_, int seg, int c0 = 1, int c1 = 1) {  // caps: 0 open, 1 flat, 2 hollow and dark like a sleeve end
    n = n_;
    sg = seg;
    const vec2 *t = circle(seg, false), *t2 = circle(seg, true);
    int w = seg + 1;
    for (int j = 0; j < n; j++)
      for (int i = 0; i <= seg; i++) {
        float q = t[i].y > 0 ? s[j].sq : 0, x = lerp(t[i].x, t2[i].x, q), y = lerp(t[i].y, t2[i].y, q);
        P[j * w + i] = s[j].c + s[j].a * x + s[j].b * (y * (y > 0 ? s[j].f : s[j].k));
      }
    for (int k = 0; k < lap * w; k++) {
      const Sec &c = s[k / w];
      vec3 o = P[k] - c.c, u = norm(cross(c.b, c.a));
      for (int q = 0; q < 2; q++) {
        vec3 d = P[k] - la[q];
        float t = clampf(dot(d, ld[q]), 0, ll), e;
        d -= ld[q] * t;
        e = len(d);
        if (e < lr)
          P[k] = la[q] + ld[q] * t + norm(projPlane(d + norm(o) * .05f - u * (.10f * std::max(0.f, dot(ld[q], c.b) / (len(c.b) + 1e-6f))), ld[q])) * lr;
      }
    }
    uint32_t base = (uint32_t)mb->out->v.size();
    for (int j = 0; j < n; j++)
      for (int i = 0; i <= seg; i++) {
        int jp = std::min(j + 1, n - 1), jm = std::max(j - 1, 0);
        vec3 q = P[j * w + i], nn = cross(P[j * w + (i + 1) % seg] - P[j * w + (i + seg - 1) % seg], P[jp * w + i] - P[jm * w + i]), rad = q - s[j].c;
        if (dot(nn, nn) < 1e-16f) nn = rad;
        if (dot(nn, rad) < 0) nn = -nn;
        N[j * w + i] = nn = norm(nn);
        put(q, nn, {.9f * i / seg, .35f * j}, s[j].col, s[j].mat);
      }
    for (int j = 0; j + 1 < n; j++)
      for (int i = 0; i < seg; i++) {
        uint32_t k = base + j * w + i;
        mb->tri(k, k + w, k + w + 1);
        mb->tri(k, k + w + 1, k + 1);
      }
    for (int e = 0; e < 2; e++)
      if (int c = e ? c1 : c0) {
        int j = e ? n - 1 : 0;
        vec3 nn = norm(s[j].c - s[e ? n - 2 : 1].c), col = c == 2 ? s[j].col * .34f : s[j].col;
        uint32_t k = put(s[j].c - nn * (c == 2 ? .03f : -.004f), nn, {0, 0}, col, s[j].mat);
        for (int i = 0; i <= seg; i++) put(P[j * w + i], nn, {0, 0}, col, s[j].mat);
        for (int i = 0; i < seg; i++) mb->tri(k, k + 1 + i, k + 2 + i);
      }
  }
  vec3 at(int j, float u, vec3 &nn) const {
    float x = (u - floorf(u)) * sg;
    int i = std::min(sg - 1, (int)x), k = j * (sg + 1) + i;
    x -= i;
    nn = norm(lerp(N[k], N[k + 1], x));
    return lerp(P[k], P[k + 1], x);
  }
  void ribbon(int j0, int j1, float u0, float u1, float w0, float w1, vec3 col, float lift = .004f,
              Mat mt = M_CLOTH) {  // strip along the tube; u 0 right, .25 front, .5 left, .75 back
    uint32_t b = 0;
    for (int j = j0; j <= j1; j++) {
      float t = (float)(j - j0) / std::max(1, j1 - j0), u = lerp(u0, u1, t);
      vec3 nn, x, p = at(j, u, nn), q = at(std::min(j + 1, n - 1), u, x) - at(std::max(j - 1, 0), u, x), sd = norm(cross(nn, q)) * lerp(w0, w1, t);
      uint32_t k = put(p + sd + nn * lift, nn, {.1f, t}, col, mt);
      put(p - sd + nn * lift, nn, {.2f, t}, col, mt);
      if (j == j0) b = k;
    }
    for (int j = 0; j < j1 - j0; j++) {
      uint32_t k = b + j * 2;
      mb->tri(k, k + 1, k + 3);
      mb->tri(k, k + 3, k + 2);
    }
  }
  void apron(int top, const Sec *low, int nl, vec3 col) {  // bib laid on rows top..0 of the shirt, then down over the lap along the sections low
    const int K = 8, m = top + 1 + nl;
    vec3 q[12][K + 1];
    for (int j = 0; j < m; j++)
      for (int i = 0; i <= K; i++) {
        float x = 2.f * i / K - 1;
        if (j <= top) {
          vec3 nn;
          q[j][i] = at(top - j, .25f - x * lerp(.075f, .20f, smooth(0, .55f, (float)j / top)), nn);
          q[j][i] += nn * (.012f + (j == top) * .016f);
        } else {
          const Sec &c = low[j - top - 1];
          float a = x * 1.2f;
          q[j][i] = c.c + c.a * sinf(a) + c.b * (c.f * cosf(a));
        }
      }
    uint32_t b = (uint32_t)mb->out->v.size();
    for (int j = 0; j < m; j++)
      for (int i = 0; i <= K; i++)
        put(q[j][i], norm(cross(q[j][std::min(i + 1, K)] - q[j][std::max(i - 1, 0)], q[std::max(j - 1, 0)][i] - q[std::min(j + 1, m - 1)][i])),
            {.5f * i / K, .12f * j}, col, M_CLOTH);
    for (int j = 0; j + 1 < m; j++)
      for (int i = 0; i < K; i++) {
        uint32_t k = b + j * (K + 1) + i;
        mb->tri(k, k + K + 1, k + K + 2);
        mb->tri(k, k + K + 2, k + 1);
      }
  }
  void print(int j0, int j1, float u0, float u1, vec4 uv) {  // picture from the sign atlas wrapped onto the cloth
    const int K = 8;
    uint32_t b = 0;
    for (int j = j0; j <= j1; j++)
      for (int i = 0; i <= K; i++) {
        vec3 nn, p = at(j, lerp(u0, u1, (float)i / K), nn);
        uint32_t k = put(p + nn * .004f, nn, {lerp(uv.x, uv.z, (float)i / K), lerp(uv.y, uv.w, (float)(j - j0) / (j1 - j0))}, {.92f, .92f, .92f}, M_SIGN);
        if (j == j0 && !i) b = k;
      }
    for (int j = 0; j < j1 - j0; j++)
      for (int i = 0; i < K; i++) {
        uint32_t k = b + j * (K + 1) + i;
        mb->tri(k, k + 1, k + K + 2);
        mb->tri(k, k + K + 2, k + K + 1);
      }
  }
};

// ---- skinning ---------------------------------------------------------------
static vec3 limbAt(vec3 a, vec3 k, vec3 c, float t, vec3 &d) {  // t 0..1 along the first bone, 1..2 along the second, rounded at the joint
  const float w = .30f;
  if (t < 1 - w) {
    d = norm(k - a);
    return lerp(a, k, t);
  }
  if (t > 1 + w) {
    d = norm(c - k);
    return lerp(k, c, t - 1);
  }
  vec3 k0 = lerp(a, k, 1 - w), k1 = lerp(k, c, w);
  float q = (t - 1 + w) / (2 * w);
  d = norm(lerp(k - k0, k1 - k, q));
  return lerp(lerp(k0, k, q), lerp(k, k1, q), q);
}

struct LSec {
  float t, r, f, k;
  vec3 col;
  Mat mat;
};  // limb section: position along the limb, radius, front and back bulge

static void limb(Skin &sk, vec3 a, vec3 k, vec3 c, vec3 s0, vec3 s1, const LSec *q, int n, int seg, int c0, int c1) {
  Sec g[34];
  vec3 prev = s0;
  for (int i = 0; i < n; i++) {
    vec3 d, p = limbAt(a, k, c, q[i].t, d);
    vec3 s = norm(projPlane(q[i].t > 1.2f ? lerp(prev, s1, .35f) : prev, d));
    prev = s;
    g[i] = {p, s * q[i].r, cross(s, d) * q[i].r, q[i].f, q[i].k, q[i].col, q[i].mat};
  }
  sk.tube(g, n, seg, c0, c1);
}

mat4 frame(vec3 x, vec3 y, vec3 z, vec3 p, float s) {
  mat4 r;
  r.m[0] = x.x * s;
  r.m[1] = x.y * s;
  r.m[2] = x.z * s;
  r.m[4] = y.x * s;
  r.m[5] = y.y * s;
  r.m[6] = y.z * s;
  r.m[8] = z.x * s;
  r.m[9] = z.y * s;
  r.m[10] = z.z * s;
  r.m[12] = p.x;
  r.m[13] = p.y;
  r.m[14] = p.z;
  return r;
}

// Body silhouette by height above the pelvis: half width, front depth, back depth.
static vec3 torso(float v, bool fem) {
  static const float M_[][4] = {{-.17f, .080f, .050f, .055f}, {-.10f, .155f, .098f, .122f}, {0, .166f, .106f, .128f},    {.09f, .154f, .104f, .100f},
                                {.18f, .152f, .108f, .094f},  {.28f, .163f, .121f, .106f},  {.36f, .174f, .126f, .114f}, {.41f, .176f, .112f, .110f},
                                {.45f, .158f, .088f, .092f},  {.483f, .106f, .068f, .076f}, {.512f, .066f, .060f, .060f}},
                     F_[][4] = {{-.17f, .080f, .050f, .058f}, {-.10f, .165f, .094f, .128f}, {0, .164f, .094f, .126f},    {.09f, .138f, .088f, .092f},
                                {.18f, .128f, .092f, .083f},  {.28f, .142f, .128f, .092f},  {.36f, .150f, .118f, .100f}, {.41f, .150f, .098f, .098f},
                                {.45f, .134f, .078f, .084f},  {.483f, .090f, .060f, .068f}, {.512f, .055f, .050f, .052f}};
  const float(*t)[4] = fem ? F_ : M_;
  if (v <= t[0][0]) return {t[0][1], t[0][2], t[0][3]};
  for (int i = 1; i < 11; i++)
    if (v <= t[i][0]) {
      float k = (v - t[i - 1][0]) / (t[i][0] - t[i - 1][0]);
      return {lerp(t[i - 1][1], t[i][1], k), lerp(t[i - 1][2], t[i][2], k), lerp(t[i - 1][3], t[i][3], k)};
    }
  return {t[10][1], t[10][2], t[10][3]};
}

void drawPerson(MB &m, const Skel &s, const Look &L, int lod) {       // lod 0 near, 1 middle, 2 far
  const vec3 *j = s.j;
  static Skin sk;
  sk.mb = &m;
  const int Q = L.hero ? 2 : lod ? 0 : 1, sg = Q == 2 ? 20 : Q ? 14 : 8, tt = L.topT;
  const float bk = L.bulk;
  vec3 hr = norm(j[J_HIPR] - j[J_HIPL]), sr = norm(j[J_SHR] - j[J_SHL]), up = norm(j[J_CHEST] - j[J_PELVIS]), nu = norm(j[J_NECK] - j[J_CHEST]),
       hf = norm(cross(up, hr)), sf = norm(cross(nu, sr)), pv = j[J_PELVIS], ch = j[J_CHEST], hd = j[J_HEAD];
  auto ring = [&](float v, float lo, float ex, vec3 col, Mat mt = M_CLOTH) {  // body cross-section at height v, loosened by a factor plus a margin
    float t = smooth(0, .34f, v);
    vec3 r = norm(lerp(hr, sr, t)), f = norm(lerp(hf, sf, t)), w = torso(v, L.fem);
    w.y += L.belly * .085f * expf(-(v - .13f) * (v - .13f) * 60);
    vec3 c = v < .36f ? pv + up * v : ch + nu * (v - .36f);
    float b = v > .44f ? lerp(1.f, bk, .4f) : bk;
    return Sec{c, r * (w.x * lo * b + ex), f, w.y * lo * b + ex, w.z * lo * b + ex, col, mt};
  };
  float lift = .50f * sat(1 + dot(up, norm(j[J_KNL] + j[J_KNR] - j[J_HIPL] - j[J_HIPR])) - .15f);  // the front of a top rides up as the hips fold
  auto over = [&](Sec c, float v) {  // a hem below the hips hangs over the thighs instead of cutting into them
    if (tt == 3) return c;
    for (int q = 0; q < 2 && v < .03f; q++) {
      vec3 hp = j[q ? J_HIPR : J_HIPL], d = norm(j[q ? J_KNR : J_KNL] - hp),
           o = hp + d * std::min(.22f, std::max(0.f, -v + .01f) / std::max(.35f, -dot(d, up))) - c.c;
      float r = lerp(.090f, .103f, sat((L.baggy - 1) / .55f)) * lerp(1.f, bk, .7f) + .016f, fe = dot(o, hf) + r, w = len(c.a),
            we = std::min(fabsf(dot(o, hr)) + r, w + .05f);
      c.f = std::max(c.f, std::min(fe, c.f + .10f));
      if (we > w) c.a = c.a * (we / w);
    }
    c.sq = smooth(.06f, -.08f, v) * .9f;
    float up_ = lift * smooth(.10f, -.10f, v);
    c.b = c.b + up * up_;
    c.k *= 1 - .22f * up_;
    return c;
  };
  // a point on the pair of thighs and shins, for coats and skirts that hang around both
  auto drape = [&](float t, float r, vec3 col) {
    vec3 dl, dr, a = limbAt(j[J_HIPL], j[J_KNL], j[J_ANL], t, dl), b = limbAt(j[J_HIPR], j[J_KNR], j[J_ANR], t, dr), d = norm(dl + dr),
                 x = norm(projPlane(hr, d)), y = cross(x, d), q = b - a;
    float h = fabsf(dot(q, x)) * .5f + r, g = fabsf(dot(q, y)) * .5f + r * .92f;
    return Sec{(a + b) * .5f, x * h, y, g, g, col, M_CLOTH};
  };
  Sec g[34];
  LSec l[34];
  int n = 0;
  vec3 T = L.top * std::min(1.f, .62f / std::max(L.top.x, std::max(L.top.y, L.top.z))), dk = T * .82f;  // white cloth is kept below burning out in the sun
  sk.lr = lerp(.088f, .100f, sat((L.baggy - 1) / .55f)) * lerp(1.f, bk, .7f) + .012f;
  for (int q = 0; q < 2; q++) {
    sk.la[q] = j[q ? J_HIPR : J_HIPL];
    sk.ld[q] = norm(j[q ? J_KNR : J_KNL] - sk.la[q]);
  }

  if (lod > 1) {  // a small figure: six tubes, a head and whatever has a strong outline
    const bool bare_ = L.skirt || (L.wear & WR_SHORTS);
    vec3 body = L.wear & WR_VEST ? vec3{.80f, .30f, .04f} : T;
    const float lo = tt == 0 ? 1.06f : tt == 5 ? 1.24f : 1.13f, hem = tt == 3 ? -.10f : tt == 4 ? -.16f : L.skirt ? -.02f : -.09f;
    g[n++] = ring(-.16f, .8f, 0, L.pants);
    g[n++] = ring(-.07f, 1.05f, .004f, L.pants);
    g[n++] = ring(.05f, 1, 0, L.pants);
    if (L.skirt) {
      g[0] = ring(.05f, 1.02f, .004f, L.pants);
      g[1] = drape(.45f, .10f, L.pants);
      g[2] = drape(1.05f, .11f, L.pants * .9f);
    }
    if (tt != 3) sk.tube(g, n, 6, 1, 0);
    n = 0;
    if (tt == 3) {
      g[n++] = drape(.95f, .115f, T * .85f);
      g[n++] = drape(.45f, .115f, T);
    }
    g[n++] = ring(hem, lo, .010f, body * .92f);
    g[n++] = ring(.14f, lo, .010f, body);
    g[n++] = ring(.33f, lo, .010f, body);
    g[n++] = ring(.44f, lo, .006f, T);
    g[n++] = ring(.515f, 1, .002f, T * .9f);
    sk.tube(g, n, 6, 0, 1);
    for (int q = 0; q < 2; q++) {
      vec3 hp = j[q ? J_HIPR : J_HIPL], kn = j[q ? J_KNR : J_KNL], an = j[q ? J_ANR : J_ANL], f = norm(j[q ? J_TOER : J_TOEL] - an),
           u = norm(projPlane(kn - an, f)), sd = cross(f, u);
      float w = sat((L.baggy - 1) / .55f), r = lerp(1.f, bk, .7f);
      vec3 c = L.skirt ? L.trim : L.pants, c2 = bare_ ? (L.skirt ? L.trim : L.skin) : L.pants;
      const LSec e[] = {{0, .080f * r, 1, 1.2f, c, M_CLOTH},
                        {.5f, lerp(.080f, .098f, w) * r, 1, 1, c, M_CLOTH},
                        {1, lerp(.064f, .087f, w) * r * (bare_ ? .85f : 1), 1, 1, c2, M_CLOTH},
                        {1.95f, (bare_ ? .040f : lerp(.057f, .100f, w)) * r, 1.1f, 1, c2, M_CLOTH}};
      limb(sk, hp, kn, an - u * .02f, hr, sd, e, 4, 5, 0, 0);
      vec3 so = an - u * .045f;
      Sec b[] = {{so - f * .07f, sd * .042f, u * .038f, 1, 1, L.shoe, M_CLOTH}, {so + f * .17f - u * .012f, sd * .044f, u * .022f, 1, 1, L.shoe, M_CLOTH}};
      sk.tube(b, 2, 4);
    }
    for (int q = 0; q < 2; q++) {
      vec3 sh = j[q ? J_SHR : J_SHL] - nu * .02f, el = j[q ? J_ELR : J_ELL], ha = j[q ? J_HAR : J_HAL], in = sr * (q ? -1.f : 1.f);
      float r = (tt == 0 ? 1.05f : tt == 5 ? 1.4f : 1.2f) * (L.fem ? .88f : 1.f);
      vec3 c = tt == 0 ? (L.longS ? L.top2 : L.skin) : T;
      const LSec e[] = {{0, .050f * r, 1, 1, T, M_CLOTH},
                        {.6f, .054f * r, 1, 1, T, M_CLOTH},
                        {1, .044f * r, 1, 1, c, M_CLOTH},
                        {1.7f, .036f * r, 1, 1, c, M_CLOTH},
                        {1.76f, .034f, 1, 1, L.skin, M_SKIN}};
      limb(sk, sh + in * .03f, el, ha, nu, nu, e, 5, 4, 1, 0);
      vec3 d = norm(ha - el);
      Sec h[] = {{ha - d * .05f, nu * .030f, sf * .028f, 1, 1, L.skin, M_SKIN}, {ha + d * .11f, nu * .030f, sf * .022f, 1, 1, L.skin * .95f, M_SKIN}};
      for (Sec &x : h) {
        x.a = norm(projPlane(sf, d)) * .036f;
        x.b = norm(cross(d, x.a)) * .026f;
      }
      sk.tube(h, 2, 4, 0, 1);
    }
    vec3 fw = norm(j[J_LOOK] - hd), hu = norm(projPlane(norm(hd - j[J_NECK]), fw));
    m.X = frame(fw, hu, cross(fw, hu), hd, L.fem ? .95f : 1);
    m.st = S(L.skin, M_SKIN, .55f);
    m.ball({.004f, -.010f, 0}, {.090f, .125f, .074f}, 7, 4);
    m.cyl({-.02f, -.17f, 0}, {-.01f, -.07f, 0}, .055f, .050f, 5, false);
    const float th = L.hairT == 2 ? 1.35f : L.hairT == 3 ? .97f : 1.05f;
    if (L.hatT) {
      m.st = S(L.hat, M_CLOTH, .9f);
      m.ball({-.012f, .062f, 0}, {.110f, L.hatT == 8 ? .16f : .105f, .096f}, 6, 4);
      if (L.hatT > 1 && L.hatT != 5 && L.hatT != 8)
        m.box({L.capBack                    ? -.10f
               : L.hatT == 4 || L.hatT == 3 ? 0
                                            : .10f,
               .040f, 0},
              {L.hatT == 3 || L.hatT == 4 ? .15f : .07f, .006f, L.hatT == 3 || L.hatT == 4 ? .14f : .07f});
    }
    if (!L.hatT || L.fem) {
      m.st = S(L.hair, M_CLOTH, .9f);
      m.ball({-.026f, .030f, 0}, {.088f * th, .108f * th, .082f * th}, 6, 4);
      if (L.hairT == 1 || L.hairT == 5) m.ball({-.050f, -.09f, 0}, {.050f, .13f, .078f}, 5, 3);
    }
    m.X = mat4();
    if (L.bag == 1) {
      m.X = frame(sf, nu, sr, ch);
      m.st = S(L.bagC, M_CLOTH, .9f);
      m.box({-.175f * bk, -.07f, 0}, {.065f, .185f, .135f});
      m.X = mat4();
    } else if (L.bag > 1 && L.bag < 4) {
      m.X = mTrans(j[J_HAR]) * mQuat(qbasis(norm(flat(hf)), {0, 1, 0}));
      m.st = S(L.bagC, M_PLAIN, .6f);
      m.box({0, -.22f, 0}, {.17f, .14f, .045f});
      m.X = mat4();
    }
    return;
  }

  // ---- hips, legs and shoes
  bool bare = L.skirt;
  vec3 pc = tt == 3 ? T : L.pants;
  {  // what a long coat hides has the coat's colour, so nothing dark shows through it in mid stride
    const float V[] = {-.182f, -.165f, -.135f, -.09f, -.03f, .04f, .10f};
    for (float v : V)
      g[n++] = ring(v, (1.02f + lift * (bare || tt == 3 ? 0 : 1.6f) * smooth(-.105f, -.16f, v)) * (v < -.17f ? .72f : 1), .002f, pc * (v < -.17f ? .7f : 1));
    sk.tube(g, n, sg);
    if (!bare && L.topT != 3 && Q) {
      sk.ribbon(5, 6, 0, 0, .012f, .012f, pc * .7f);
    }
  }
  for (int q = 0; q < 2; q++) {
    vec3 hp = j[q ? J_HIPR : J_HIPL], kn = j[q ? J_KNR : J_KNL], an = j[q ? J_ANR : J_ANL], to = j[q ? J_TOER : J_TOEL], leg = norm(an - kn), f = norm(to - an),
         uf = an - j[q ? J_SOR : J_SOL];
    float ul = len(uf);
    uf = ul > .06f && ul < .105f ? uf / ul : -leg;
    uf = norm(projPlane(uf, f));
    vec3 sd = cross(f, uf);
    float b = L.baggy, w = sat((b - 1) / .55f), th = lerp(1.f, bk, .7f) * (L.fem ? 1.03f : 1.f);
    vec3 c = bare ? L.trim : L.pants;
    Mat mt = bare && L.trim.x == L.skin.x ? M_SKIN : M_CLOTH;
    float bend_ = 1 - dot(norm(kn - hp), leg);
    n = 0;
    auto sec = [&](float t, float r, float fr, float kr, float sh) { l[n++] = {t, r, fr, kr, (tt == 3 && t < .7f ? T : c) * sh, mt}; };
    vec3 a0 = hp - norm(kn - hp) * .05f + hf * -.004f, end = an - uf * (bare ? -.01f : lerp(.030f, .046f, w)) + f * (bare ? 0 : .012f * w);
    auto lr = [&](float x, float y) { return lerp(x, y, w) * th; };
    const bool sh_ = L.wear & WR_SHORTS;
    if (bare || sh_) {
      if (sh_) {
        c = L.skin;
        mt = M_SKIN;
        end = an + uf * .01f;
      }
      sec(0, .075f, 1, 1, 1);
      sec(.5f, .072f, 1, 1, 1);
      sec(.85f, .057f, 1, 1, 1);
      sec(1.02f, .052f, 1.1f, .95f, 1);
      sec(1.3f, .050f, .9f, 1.25f, 1);
      sec(1.6f, .043f, .95f, 1.1f, 1);
      sec(1.88f, .034f, 1, 1, 1);
      sec(2, .034f, 1, 1, 1);
      limb(sk, a0, kn, end, hr, sd, l, n, Q == 2 ? 16 : Q ? 11 : 7, 1, 1);
    }
    if (sh_) {
      n = 0;
      c = L.pants;
      mt = M_CLOTH;
      sec(0, .066f * th, 1, 1.35f, .96f);
      sec(.08f, .084f * th, .95f, 1.38f, 1);
      sec(.3f, lr(.090f, .098f), 1, 1.17f, 1);
      sec(.65f, lr(.086f, .104f), 1.05f, 1, 1);
      sec(.95f, lr(.082f, .110f), 1.08f, 1, .98f);
      sec(1.02f, lr(.083f, .112f), 1.08f, 1, .88f);
      limb(sk, a0, kn, end, hr, sd, l, n, Q ? 14 : 8, 1, 2);
    } else if (!bare) {
      sec(0, .066f * th, 1, 1.35f, .96f);
      sec(.08f, .083f * th, .95f, 1.38f, 1);
      sec(.26f, lr(.088f, .096f), 1.0f, 1.17f, 1);
      sec(.55f, lr(.080f, .098f), 1.05f, 1, 1);
      if (Q) sec(.80f, lr(.070f, .092f), 1.04f, 1, 1);
      sec(1.0f, lr(.064f, .087f), 1.08f + .1f * bend_, .95f - .2f * bend_, 1.04f);
      if (Q) sec(1.2f, lr(.062f, .088f), 1, 1.04f, .98f);
      sec(1.45f, lr(.059f, .092f), .96f, 1.1f, .98f);
      if (Q) {
        float z = w * .006f + .001f;
        sec(1.60f, lr(.057f, .095f), 1, 1.03f, 1);
        sec(1.70f, lr(.056f, .095f) + z * .6f, 1.02f, 1.05f, 1.02f);
        sec(1.745f, lr(.055f, .093f) - z, 1.05f, .97f, .88f);
        sec(1.80f, lr(.055f, .097f) + z * .3f, 1.0f, 1.08f, 1.02f);
        sec(1.85f, lr(.055f, .098f) + z * .3f, 1.10f, 1.02f, 1);
        sec(1.89f, lr(.055f, .096f) - z, 1.12f, .94f, .86f);
      }
      sec(1.95f, lr(.057f, .101f), 1.14f, 1.03f, 1);
      sec(2.0f, lr(.057f, .102f), 1.17f, 1.02f, .92f);
      limb(sk, a0, kn, end, hr, sd, l, n, Q == 2 ? 20 : Q ? 14 : 8, 1, 2);
      if (L.stripes && Q)
        for (float o : {-.022f, .022f}) sk.ribbon(2, n - 1, (q ? 0 : .5f) + o, (q ? 0 : .5f) + o, .008f, .008f, L.trim);
    }
    Finish pal[C_N];
    pal[C_SHOE] = S(L.shoe, L.shoeT == 1 ? M_PLAIN : M_CLOTH, L.shoeT == 1 ? .35f : .8f);
    pal[C_SOLE] = S(L.sole, M_PLAIN, .7f);
    pal[C_TRIM] = S(L.trim, M_CLOTH, .8f);
    pal[C_LACE] = S(L.shoe * .8f, M_CLOTH, .9f);
    pal[C_WHITE] = S(0xeee9dc, M_CLOTH, .9f);
    stamp(m, shoeMesh(L.shoeT, Q), frame(f, uf, sd, an, L.fem ? .90f : 1), pal);
  }
  if (L.skirt) {
    n = 0;
    g[n++] = ring(.10f, 1.03f, .008f, T * .8f);
    g[n++] = ring(.02f, 1.0f, .004f, L.pants);
    g[n++] = ring(-.06f, 1.04f, .010f, L.pants);
    for (float t : {.35f, .65f, .92f, 1.12f}) g[n++] = drape(t, .085f + .022f * t, L.pants * (t > 1.1f ? .9f : 1));
    sk.lap = Q ? n : 0;
    sk.ll = .42f;
    sk.tube(g, n, sg + 2, 1, 2);
    sk.lap = 0;
  }

  // ---- torso
  float lo = 1, ex = .008f;
  const float *V;
  int nv;
  static const float VT[] = {-.125f, -.09f, -.04f, .03f, .10f, .18f, .26f, .33f, .39f, .43f, .462f, .488f, .508f},
                     VS[] = {-.13f, -.06f, .03f, .12f, .22f, .32f, .40f, .45f, .485f, .508f};
  V = Q ? VT : VS;
  nv = Q ? 13 : 10;
  n = 0;
  float hem = tt == 0 ? (L.skirt ? -.02f : -.090f) : tt == 1 ? -.075f : tt == 2 || tt == 3 ? -.10f : tt == 4 ? -.17f : tt == 5 ? -.045f : tt == 6 ? -.055f : 0;
  lo = tt == 0 ? 1.05f : tt == 1 ? 1.10f : tt == 2 ? 1.11f : tt == 3 ? 1.10f : tt == 4 ? 1.07f : tt == 5 ? 1.16f : 1.09f;
  ex = tt == 5 ? .022f : tt == 0 ? .008f + .010f * (L.baggy > 1.3f) : .012f;
  if (tt == 3) {
    for (float t : {.98f, .72f, .46f}) g[n++] = drape(t, .108f * lerp(1.f, bk, .8f) + .014f * t, T * (t > .9f ? .85f : 1));
  }
  if (tt == 5 && Q) {
    const int K = 8;
    for (int i = 0; i <= K; i++) {
      float v = lerp(-.045f, .455f, (float)i / K);
      Sec c = ring(v, lo, i && i < K ? .012f : .004f, T * .74f);
      g[n++] = c;
      if (i < K) {
        for (float o : {.3f, .7f}) g[n++] = ring(v + .0625f * o, lo, ex, T * 1.03f);
      }
    }
    g[n++] = ring(.478f, 1.2f, .024f, T);
    g[n++] = ring(.520f, 1.25f, .030f, T);
    g[n++] = ring(.545f, 1.2f, .022f, T * .9f);
  } else {
    if ((tt == 1 || tt == 6) && Q) {
      g[n++] = over(ring(hem - .012f, 1.03f, .004f, dk), hem);
      g[n++] = over(ring(hem + .028f, 1.03f, .005f, dk), hem + .03f);
    }  // ribbed waistband
    for (int i = 0; i < nv; i++) {
      float v = std::max(V[i], hem + .012f * i * (V[i] < hem));
      if (i && V[i] < hem) continue;
      float r = ex;
      if (tt == 0) r += (.010f - .012f * lift) * smooth(.10f, -.10f, v);
      if (tt == 1 || tt == 6) r += .016f * expf(-(v - .02f) * (v - .02f) * 180);
      if (tt == 4) r += .014f * smooth(.02f, -.17f, v);
      if (v > .47f) r *= .45f;
      g[n++] = over(ring(v, v > .47f ? lerp(lo, 1.f, .7f) : lo, r, T * (v < hem + .01f && tt != 3 ? .88f : 1)), v);
    }
    if (tt == 2 || tt == 3 || tt == 6) {
      g[n++] = ring(.535f, 1.12f, .008f, T * .95f);
      g[n++] = ring(.548f, 1.05f, .003f, T * .8f);
    }  // stand-up collar
  }
  sk.lap = Q ? 6 : 0;
  sk.ll = tt == 3 ? .42f : .24f;
  sk.tube(g, n, sg + 2, tt == 1 || tt == 6 ? 1 : 2, 1);
  sk.lap = 0;
  if ((L.wear & WR_APRON) && Q) {
    Sec c[] = {drape(.30f, .152f, L.trim), drape(.74f, .134f, L.trim)};
    sk.apron(7, c, 2, L.trim);
  }
  int jt = n - 1, bot = tt == 3 ? 2 : 0;
  if (tt == 0 && L.hero) sk.print(6, 8, .75f - .115f, .75f + .115f, Kit::tBoard);
  if (Q) {
    if (tt == 0) {
      Sec c[] = {ring(.500f, 1.06f, .006f, dk), ring(.512f, 1.06f, .007f, dk), ring(.517f, .72f, 0, dk)};
      sk.tube(c, 3, sg);
    } else if (tt == 4) {
      int a = n - 6;
      sk.ribbon(a, jt, .25f, .25f, .004f, .062f, {.86f, .86f, .84f});
      sk.ribbon(a, jt, .25f, .25f, .013f, .012f, L.trim, .009f);
      for (float o : {-1.f, 1.f}) sk.ribbon(a - 1, jt, .25f + o * .004f, .25f + o * .080f, .008f, .016f, T * .72f, .010f);
      sk.ribbon(bot, a, .25f, .25f, .003f, .003f, T * .55f);
    } else if (L.open && tt != 1) {
      sk.ribbon(bot, jt, .25f, .25f, .030f, .050f, L.top2);
      for (float o : {-1.f, 1.f}) sk.ribbon(bot, jt, .25f + o * .038f, .25f + o * .085f, .006f, .012f, T * .74f, .008f);
    } else if (tt != 1) {
      sk.ribbon(bot, jt, .25f, .25f, .006f, .006f, tt == 3 ? T * .6f : vec3{.55f, .55f, .56f}, .005f);
    }
    if (tt == 1 && Q) {
      sk.ribbon(2, 5, .165f, .20f, .004f, .004f, T * .68f);
      sk.ribbon(2, 5, .335f, .30f, .004f, .004f, T * .68f);
    }
    if (tt == 3)
      for (float o : {.13f, .37f}) sk.ribbon(4, 5, o, o, .055f, .055f, T * .8f, .006f);
  }
  if (tt == 1 && L.hatT != 5) {  // hood lying on the shoulders
    static const float H[][4] = {
        {.030f, .478f, .092f, .010f}, {.078f, .500f, .058f, .020f}, {.098f, .518f, .0f, .030f}, {.080f, .512f, -.062f, .042f}, {0, .490f, -.112f, .052f}};
    n = 0;
    for (int i = 0; i < 9; i++) {
      int k = i < 5 ? i : 8 - i;
      float sx = i < 4 ? 1.f : i > 4 ? -1.f : 0;
      vec3 c = ch + sr * (H[k][0] * sx) + nu * (H[k][1] - .36f) + sf * H[k][2];
      g[n].c = c;
      g[n].col = T * (i == 4 ? .92f : 1);
      g[n].a = {H[k][3], 0, 0};
      n++;
    }
    for (int i = 0; i < 9; i++) {
      vec3 d = norm(g[std::min(8, i + 1)].c - g[std::max(0, i - 1)].c), o = norm(projPlane(nu, d));
      float r = g[i].a.x;
      g[i].a = norm(cross(d, o)) * r;
      g[i].b = o * r * .85f;
    }
    sk.tube(g, 9, Q ? 9 : 6);
    if (Q)
      for (float o : {-1.f, 1.f}) {
        vec3 nn = sf;
        m.st = S(0xdedace, M_CLOTH);
        m.cyl(ch + sr * (o * .034f) + nu * .10f + nn * .118f * bk, ch + sr * (o * .040f) - nu * .06f + nn * .150f * bk, .0035f, .0035f, 5);
      }
  }

  // ---- arms and hands
  vec3 slv = tt == 0 ? (L.longS ? L.top2 : L.skin) : T;
  Mat sm = tt == 0 && !L.longS ? M_SKIN : M_CLOTH;
  float am = lerp(1.f, bk, .6f) * (L.fem ? .88f : 1.f), wide = tt == 0              ? (L.longS ? 1.06f : .94f)
                                                               : tt == 5            ? 1.42f
                                                               : tt == 1 || tt == 6 ? 1.26f
                                                               : tt == 4            ? 1.16f
                                                                                    : 1.24f;
  Finish pal[C_N];
  pal[C_SKIN] = S(L.skin, M_SKIN, .55f);
  for (int q = 0; q < 2; q++) {
    vec3 sh = j[q ? J_SHR : J_SHL] - nu * .020f, el = j[q ? J_ELR : J_ELL], ha = j[q ? J_HAR : J_HAL], in = sr * (q ? -1.f : 1.f), a0 = sh + in * .040f;
    vec3 fd = norm(ha - el);
    n = 0;
    bool cuff = sm == M_CLOTH;
    auto sec = [&](float t, float r, float shd = 1, float x = 1) { l[n++] = {t, r * am * wide * x, 1, 1, slv * shd, sm}; };
    sec(0, .030f);
    sec(.07f, .052f);
    sec(.18f, .0605f);
    if (Q) sec(.32f, .0585f);
    sec(.55f, .052f);
    if (tt == 5 && Q) {
      for (float t : {.66f, .80f, .94f, 1.08f, 1.24f, 1.40f, 1.56f, 1.72f, 1.86f}) {
        sec(t - .05f, .044f, .76f, .93f);
        sec(t + .02f, .046f, 1.03f, 1.05f);
      }
      sec(1.95f, .034f, .8f);
    } else {
      if (Q) sec(.80f, .047f);
      sec(1.0f, .044f, 1, 1.03f);
      if (Q) sec(1.2f, .044f, .97f);
      sec(1.45f, .041f);
      sec(1.75f, .035f, 1, cuff ? 1.12f : 1);
      if (cuff && Q) {
        sec(1.88f, .032f, 1, 1.18f);
        sec(1.90f, .030f, .8f, 1.0f);
      }
      sec(1.985f, .0290f, cuff ? .8f : 1, cuff ? 1.02f : .95f);
    }
    limb(sk, a0, el, ha, nu, nu, l, n, Q == 2 ? 16 : Q ? 11 : 7, 1, cuff ? 2 : 1);
    if (L.stripes && Q && tt != 0)
      for (float o : {-.03f, .03f}) sk.ribbon(1, n - 2, .25f + o, .25f + o, .006f, .006f, L.trim);
    if (tt == 0) {
      n = 0;
      float z = L.baggy > 1.3f ? 1.f : .6f;
      for (vec2 v : {vec2{0, .034f}, vec2{.07f, .060f}, vec2{.18f, .069f}, vec2{.38f, .071f + .005f * z}, vec2{.60f, .072f + .010f * z},
                     vec2{.72f + .1f * z, .073f + .013f * z}})
        l[n++] = {v.x, v.y * am, 1, 1, T * (v.x > .7f ? .88f : 1), M_CLOTH};
      limb(sk, a0, el, ha, nu, nu, l, n, Q == 2 ? 18 : Q ? 12 : 8, 1, 2);
    }
    vec3 pm = j[q ? J_PMR : J_PML] - ha;
    float pl = len(pm), grip = sat((pl - .075f) / .04f);
    if (pl < .05f || pl > .135f) {
      pm = restPalm(fd, sf, nu, q);
      grip = 0;
    } else
      pm = pm / pl;
    if (L.bag > 1 && L.bag < 4 && q) grip = 1;
    if (L.hold && !q) grip = 1;
    vec3 hx = projPlane(fd, pm);
    if (len(hx) < .15f) hx = projPlane(-nu, pm);
    hx = norm(hx);
    stamp(m, handMesh(grip > .5f, Q), frame(hx, -pm, q ? cross(-pm, hx) : cross(hx, -pm), ha, L.fem ? .84f : .93f), pal);
    if (L.hold == 1 && !q) {
      m.X = frame(hx, -pm, cross(hx, -pm), ha);
      m.st = S(0x2a2c34, M_PLAIN, .4f);
      m.roundBox({.075f, -.034f, .01f}, {.055f, .011f, .022f}, .006f);
      m.st = S(0x9fb8a0, M_PLAIN, .3f, .1f);
      m.box({.095f, -.046f, .01f}, {.018f, .002f, .015f});
      m.X = mat4();
    }
    if (L.hold == 2 && !q) {
      vec3 c = ha + hx * .06f + pm * .045f;
      m.st = S(0x2f5fa8, M_PLAIN, .6f);
      m.cyl(c - vec3{0, .05f, 0}, c + vec3{0, .055f, 0}, .028f, .037f, 12);
      m.st = S(0xf2efe6, M_PLAIN, .5f);
      m.cyl(c + vec3{0, .055f, 0}, c + vec3{0, .064f, 0}, .040f, .038f, 12);
    }
    if (q && (L.bag == 2 || L.bag == 3)) {
      vec3 h = ha + hx * .085f + pm * .02f, f = norm(flat(hf)), e = L.fem ? vec3{0, .05f, 0} : vec3{};
      m.X = mTrans(h) * mQuat(qbasis(f, {0, 1, 0}));
      if (L.bag == 2) {
        m.st = S(L.bagC, M_PLAIN, .7f);
        Ring b[] = {{{0, -.40f, 0}, {.125f, 0, 0}, {0, 0, .055f}, L.bagC * .85f, M_PLAIN},
                    {{0, -.30f, 0}, {.135f, 0, 0}, {0, 0, .062f}, L.bagC, M_PLAIN},
                    {{0, -.10f, 0}, {.150f, 0, 0}, {0, 0, .050f}, L.bagC, M_PLAIN}};
        for (auto &r : b) r.c += e;
        m.loft(b, 3, 16, true, .35f);
        m.st = S(0xe8e2d2, M_PLAIN);
        for (float o : {-1.f, 1.f}) {
          m.cyl({-.055f, -.10f, o * .03f}, {-.015f, 0, 0}, .003f, .003f, 4, false);
          m.cyl({.055f, -.10f, o * .03f}, {.015f, 0, 0}, .003f, .003f, 4, false);
          m.box(vec3{0, -.24f, o * .062f} + e, {.055f, .035f, .002f});
        }
      } else {
        m.st = S(L.bagC, M_PLAIN, .45f);
        m.roundBox({0, -.185f, 0}, {.205f, .140f, .042f}, .014f);
        m.st = S(0xc9a24a, M_METAL, .3f, 0, .9f);
        for (float o : {-.11f, .11f}) m.box({o, -.085f, .0f}, {.012f, .012f, .044f});
        m.st = S(0x1a1a1c, M_PLAIN, .5f);
        m.box({0, -.012f, 0}, {.055f, .010f, .012f});
        for (float o : {-.048f, .048f}) m.box({o, -.03f, 0}, {.007f, .022f, .010f});
      }
      m.X = mat4();
    }
  }

  // ---- neck and head
  vec3 fw = norm(j[J_LOOK] - hd), hu = norm(projPlane(norm(hd - j[J_NECK]), fw)), rt = cross(fw, hu), nx = norm(projPlane(sr, hu)), nz = cross(hu, nx);
  float nr = (L.fem ? .043f : .053f) * lerp(1.f, bk, .35f);
  {
    Sec c[] = {{ch + nu * .115f, sr * (nr * 1.25f), sf * (nr * 1.2f), 1, 1, L.skin * .8f, M_SKIN},
               {ch + nu * .155f - sf * .004f, sr * nr, sf * nr, 1, 1.05f, L.skin * .88f, M_SKIN},
               {lerp(j[J_NECK], hd, .30f) - fw * .012f, nx * nr, nz * nr, 1, 1.0f, L.skin * .92f, M_SKIN},
               {hd - hu * .060f - fw * .014f, nx * (nr * 1.04f), nz * (nr * 1.02f), 1, 1.02f, L.skin * .95f, M_SKIN},
               {hd - hu * .025f - fw * .010f, nx * (nr * .9f), nz * (nr * .9f), 1, 1.1f, L.skin * .95f, M_SKIN}};
    sk.tube(c, 5, Q ? 14 : 7, 0, 0);
  }
  mat4 X = frame(fw, hu, rt, hd, L.fem ? .95f : 1);
  vec3 stub = lerp(L.skin, L.hair, .30f);
  pal[C_LIP] = S(lerp(L.skin * .88f, L.fem ? vec3{.62f, .18f, .18f} : vec3{.55f, .28f, .24f}, L.fem ? .42f : .20f), M_SKIN, .5f);
  pal[C_GOAT] = L.beard == 1 || L.beard == 2 ? S(L.hair, M_CLOTH, .9f) : S(L.beard == 3 ? stub : L.skin, M_SKIN, .55f);
  pal[C_BEARD] = L.beard == 2 ? S(L.hair, M_CLOTH, .9f) : S(L.beard == 3 ? stub : L.skin, M_SKIN, .55f);
  pal[C_WHITE] = S(0xe6e0d8, M_PLAIN, .4f);
  pal[C_IRIS] = S(0x1c120c, M_PLAIN, .3f);
  pal[C_HAIR] = S(L.hair, M_CLOTH, .8f);
  pal[C_HAT] = S(L.hat, M_CLOTH, .92f);
  pal[C_HAT2] = L.hatT == 6 ? S({.022f, .022f, .026f}, M_PLAIN, .28f) : S(L.hat * (L.hatT == 4 ? .4f : .75f), M_CLOTH, .9f);
  pal[C_TRIM] = L.hatT == 6 ? S(0xc9a24a, M_METAL, .3f, 0, .9f) : S(L.hat, M_CLOTH, .9f);
  if (L.hatT == 7) pal[C_HAT] = S(L.hat, M_PLAIN, .35f);
  pal[C_TIP] = S(lerp(L.hair, vec3{.88f, .74f, .42f}, .75f), M_CLOTH, .8f);
  stamp(m, headMesh(Q, L.fem), X, pal);
  if (L.hatT != 5 && !(L.hairT == 3 && L.hatT == 1)) stamp(m, hairMesh(L.hairT, L.hatT > 0, !Q), X, pal);
  if (L.hatT == 2 && L.capBack)
    stamp(m, hatMesh(2, Q), X * frame({-1, 0, 0}, {0, 1, 0}, {0, 0, -1}, {.004f, .008f, 0}), pal);
  else if (L.hatT)
    stamp(m, hatMesh(L.hatT, Q), X, pal);
  if (Q) {
    m.X = X;
    if (L.glasses) {
      m.st = S(0x15151a, M_PLAIN, .25f);
      for (float o : {-1.f, 1.f}) {
        m.roundBox({.088f, .014f, o * .032f}, {.004f, .015f, .023f}, .003f);
        m.box({.040f, .018f, o * .0765f}, {.050f, .003f, .002f});
      }
      m.box({.094f, .018f, 0}, {.003f, .003f, .012f});
    }
    if (L.phones) {
      m.st = S(0xb8bcc2, M_METAL, .35f, 0, .8f);
      vec3 a{-.01f, .0f, .088f};
      for (int i = 0; i < 10; i++) {
        float t = PI * (i + 1) / 10;
        float r = L.hatT == 1 || L.hairT == 2 ? 1.12f : 1;
        vec3 b{-.01f, .152f * sinf(t) * r, .088f * cosf(t) + 0.f};
        m.cyl(a, b, .005f, .005f, 5, false);
        a = b;
      }
      for (float o : {-1.f, 1.f}) {
        m.st = S(0x17171a, M_PLAIN, .6f);
        m.cyl({-.008f, .002f, o * .076f}, {-.008f, .002f, o * .098f}, .034f, .030f, 12);
        m.st = S(L.trim, M_PLAIN, .4f);
        m.cyl({-.008f, .002f, o * .098f}, {-.008f, .002f, o * .101f}, .018f, .016f, 10);
      }
    }
    m.X = mat4();
  }

  // ---- extras
  if (L.wear) {
    const int w = L.wear;
    auto band = [&](float v0, float v1, float lo_, float ex_, vec3 col) {
      Sec c[] = {ring(v0, lo_, ex_ - .003f, col * .8f), ring(v0 + .004f, lo_, ex_, col), ring(v1 - .004f, lo_, ex_, col),
                 ring(v1, lo_, ex_ - .003f, col * .8f)};
      sk.tube(c, 4, sg + 2, 0, 0);
    };
    auto front = [&](float v) {
      vec3 t = torso(v, L.fem);
      return t.y * lo * bk + ex + L.belly * .092f * lo * bk * expf(-(v - .13f) * (v - .13f) * 60);
    };
    auto on = [&](float x, float v, float z) { return pv + up * std::min(v, .36f) + nu * std::max(0.f, v - .36f) + sr * x + sf * (z * front(v)); };
    if (w & WR_VEST) {
      Sec c[9];
      int k = 0;
      for (float v : {-.075f, -.02f, .06f, .14f, .22f, .30f, .37f, .42f, .455f}) c[k++] = ring(v, lo * 1.03f, ex + .012f, {.80f, .27f, .03f});
      sk.tube(c, 9, sg + 2, 2, 2);
      if (Q) {
        for (float o : {-1.f, 1.f}) sk.ribbon(0, 8, .25f + o * .095f, .25f + o * .085f, .017f, .017f, {.62f, .64f, .62f});
        sk.ribbon(0, 8, .25f, .25f, .004f, .004f, {.12f, .12f, .10f});
      }
      band(.03f, .065f, lo * 1.03f, ex + .017f, {.62f, .64f, .62f});
    }
    if ((w & (WR_BELT | WR_POUCH)) && Q) {
      band(w & WR_BELT ? -.008f : .012f, w & WR_BELT ? .040f : .036f, tt == 0 ? 1.06f : 1.10f, ex + .012f, {.030f, .029f, .032f});
      mat4 B = frame(hf, up, hr, pv);
      vec3 t = torso(.02f, L.fem) * bk;
      m.X = B;
      if (w & WR_BELT) {
        m.st = S(0xb8bcc2, M_METAL, .3f, 0, .9f);
        m.box({t.y * 1.1f + .022f, .016f, 0}, {.004f, .017f, .024f});
        m.st = S(0x17171a, M_PLAIN, .45f);
        m.roundBox({.010f, -.055f, t.x * 1.1f + .036f}, {.038f, .078f, .017f}, .008f);
        m.st = S(0x0f0f11, M_PLAIN, .5f);
        m.roundBox({-.018f, .034f, t.x * 1.1f + .038f}, {.018f, .034f, .013f}, .004f);
        m.st = S(0x1c1c20, M_PLAIN, .5f);
        m.roundBox({-.035f, .018f, -t.x * 1.1f - .030f}, {.022f, .056f, .015f}, .004f);
        m.cyl({-.045f, .07f, -t.x * 1.1f - .030f}, {-.045f, .14f, -t.x * 1.1f - .030f}, .005f, .004f, 6);
        for (float o : {-1.f, 1.f}) m.roundBox({t.y * .9f + .016f, .008f, o * t.x * .62f}, {.012f, .026f, .024f}, .005f);
        m.roundBox({-t.z * 1.1f - .020f, .010f, .05f}, {.014f, .028f, .030f}, .005f);
      } else {
        m.st = S(L.bagC, M_CLOTH, .85f);
        m.roundBox({t.y * 1.1f + .052f + L.belly * .05f, .005f, .02f}, {.036f, .052f, .092f}, .022f);
        m.st = S(0xb8bcc2, M_METAL, .35f, 0, .8f);
        m.box({t.y * 1.1f + .088f + L.belly * .05f, .030f, .02f}, {.002f, .002f, .070f});
      }
      m.X = mat4();
    }
    if ((w & WR_BADGE) && Q) {
      vec3 c = on(-.072f, .365f, .97f);
      m.X = frame(sf, nu, sr, c);
      m.st = S(0xd2aa48, M_METAL, .25f, 0, .95f);
      m.ball({0, 0, 0}, {.007f, .024f, .019f}, 8, 6);
      m.box({-.002f, -.002f, .144f}, {.004f, .006f, .026f});
      m.X = mat4();
    }
    if ((w & WR_PATCH) && Q)
      for (int q = 0; q < 2; q++) {
        vec3 a = j[q ? J_SHR : J_SHL], b = j[q ? J_ELR : J_ELL], d = norm(b - a), o = norm(projPlane(sr * (q ? 1.f : -1.f) + sf * .15f, d));
        m.X = frame(o, -d, cross(o, -d), lerp(a, b, .36f) + o * (.0535f * am * wide));
        m.st = S(0x24427e, M_CLOTH, .8f);
        m.ball({0, 0, 0}, {.006f, .036f, .029f}, 8, 6);
        m.st = S(0xd2aa48, M_CLOTH, .7f);
        m.ball({.003f, .004f, 0}, {.005f, .018f, .014f}, 7, 5);
        m.X = mat4();
      }
    if ((w & WR_TIE) && Q) {
      vec3 a = on(0, .455f, 1.0f) + sf * .006f, e = on(0, .385f, 1.0f) + sf * .012f, b = on(0, .28f, 1.0f) + sf * .012f, c = on(0, .08f, 1.0f) + sf * .016f,
           d = on(0, .185f, 1.0f) + sf * .016f;
      Sec t[] = {{a, sr * .015f, sf * .010f, 1, 1, L.trim},
                 {lerp(a, e, .4f), sr * .009f, sf * .007f, 1, 1, L.trim * .85f},
                 {e, sr * .015f, sf * .005f, 1, 1, L.trim},
                 {b, sr * .021f, sf * .005f, 1, 1, L.trim},
                 {d, sr * .025f, sf * .005f, 1, 1, L.trim},
                 {c, sr * .029f, sf * .005f, 1, 1, L.trim},
                 {c - up * .035f, sr * .003f, sf * .004f, 1, 1, L.trim}};
      sk.tube(t, 7, 6);
      m.st = S(T * 1.08f, M_CLOTH, .9f);
      for (float o : {-1.f, 1.f}) {
        m.X =
            frame(norm(sf + sr * o * .5f), norm(nu + sr * o * .5f), norm(cross(norm(sf + sr * o * .5f), norm(nu + sr * o * .5f))), on(o * .036f, .470f, 1.0f));
        m.box({0, 0, 0}, {.004f, .016f, .028f});
      }
      m.X = mat4();
    }
    if ((w & WR_BRASS) && Q) {
      m.st = S(0xd2aa48, M_METAL, .25f, 0, .95f);
      for (float v : {.02f, .11f, .20f, .29f})
        for (float o : {-1.f, 1.f}) m.ball(on(o * (.040f + .06f * v), v, 1.02f), {.0085f, .0085f, .0085f}, 7, 5);
      for (float o : {-1.f, 1.f}) {
        vec3 a = j[o > 0 ? J_SHR : J_SHL];
        m.X = frame(sf, nu, sr, a + nu * (.040f * bk) - sr * (o * .035f));
        m.roundBox({0, 0, 0}, {.035f, .006f, .052f}, .005f);
        m.X = mat4();
      }
    }
    if ((w & WR_SCARF) && Q) {
      vec3 sc = L.top2;
      Sec c[] = {ring(.492f, 1.25f, .012f, sc * .8f), ring(.510f, 1.55f, .020f, sc), ring(.535f, 1.55f, .022f, sc), ring(.560f, 1.30f, .014f, sc * .9f),
                 ring(.566f, 1.10f, .004f, sc * .6f)};
      sk.tube(c, 5, sg, 0, 0);
      vec3 a = on(.030f, .47f, 1.10f), b = on(.045f, .28f, 1.10f), e = on(.050f, .10f, 1.10f);
      Sec t[] = {{a, sr * .030f, sf * .016f, 1, 1, sc}, {b, sr * .038f, sf * .010f, 1, 1, sc}, {e, sr * .040f, sf * .008f, 1, 1, sc * .9f}};
      sk.tube(t, 3, 8);
    }
    if ((w & WR_CAMERA) && Q) {
      vec3 c = on(0, .20f, 1) + sf * .040f, a = on(-.075f, .47f, .55f), b = on(.075f, .47f, .55f);
      for (float o : {-1.f, 1.f}) {
        vec3 p0 = c + sr * (o * .062f) + nu * .03f, p1 = o < 0 ? a : b;
        Sec t[] = {{p0, sr * .007f, sf * .003f, 1, 1, {.03f, .03f, .035f}},
                   {lerp(p0, p1, .5f) + sf * .015f, sr * .007f, sf * .003f, 1, 1, {.03f, .03f, .035f}},
                   {p1, sr * .007f, sf * .003f, 1, 1, {.03f, .03f, .035f}},
                   {ch + nu * .15f - sf * .06f + sr * (o * .02f), sr * .007f, sf * .003f, 1, 1, {.03f, .03f, .035f}}};
        sk.tube(t, 4, 5);
      }
      m.X = frame(sf, nu, sr, c);
      m.st = S(0x1a1a1e, M_PLAIN, .45f);
      m.roundBox({0, 0, 0}, {.024f, .036f, .064f}, .007f);
      m.st = S(0xa8acb2, M_METAL, .35f, 0, .8f);
      m.box({0, .038f, 0}, {.020f, .006f, .050f});
      m.st = S(0x101014, M_PLAIN, .3f);
      m.cyl({.02f, -.004f, .008f}, {.062f, -.004f, .008f}, .028f, .026f, 14);
      m.st = S(0x3a4a68, M_PLAIN, .1f);
      m.cyl({.0615f, -.004f, .008f}, {.063f, -.004f, .008f}, .020f, .020f, 12);
      m.X = mat4();
    }
  }

  // ---- bags worn on the body
  auto P3 = [&](float x, float y, float z) { return ch + sr * x + nu * y + sf * z; };
  float dp = bk * (tt == 5 ? 1.25f : tt == 0 ? 1.08f : 1.18f);
  auto strap = [&](std::initializer_list<vec3> p, vec3 col, float w) {
    n = 0;
    for (auto &q : p) g[n++].c = q;
    for (int i = 0; i < n; i++) {
      vec3 d = norm(p.begin()[std::min(n - 1, i + 1)] - p.begin()[std::max(0, i - 1)]), o = norm(projPlane(p.begin()[i] - (ch - nu * .02f), d));
      g[i].a = cross(d, o) * w;
      g[i].b = o * .007f;
      g[i].f = g[i].k = 1;
      g[i].col = col;
      g[i].mat = M_CLOTH;
    }
    sk.tube(g, n, 6);
  };
  if (L.bag == 1) {
    m.X = frame(sf, nu, sr, ch);
    float b = -.110f * dp;
    Ring r[] = {{{b - .06f, -.275f, 0}, {.050f, 0, 0}, {0, 0, .115f}, L.bagC * .8f}, {{b - .068f, -.24f, 0}, {.078f, 0, 0}, {0, 0, .140f}, L.bagC},
                {{b - .070f, -.08f, 0}, {.082f, 0, 0}, {0, 0, .146f}, L.bagC},       {{b - .060f, .06f, 0}, {.072f, 0, 0}, {0, 0, .138f}, L.bagC},
                {{b - .045f, .115f, 0}, {.045f, 0, 0}, {0, 0, .110f}, L.bagC},       {{b - .035f, .13f, 0}, {.012f, 0, 0}, {0, 0, .06f}, L.bagC * .9f}};
    m.loft(r, 6, Q ? 18 : 10, true, .62f);
    if (Q) {
      Ring k[] = {{{b - .120f, -.235f, 0}, {.030f, 0, 0}, {0, 0, .100f}, L.bagC * .85f},
                  {{b - .128f, -.20f, 0}, {.044f, 0, 0}, {0, 0, .112f}, L.bagC * .92f},
                  {{b - .128f, -.10f, 0}, {.042f, 0, 0}, {0, 0, .112f}, L.bagC * .92f},
                  {{b - .120f, -.065f, 0}, {.020f, 0, 0}, {0, 0, .100f}, L.bagC * .7f}};
      m.loft(k, 4, 14, true, .6f);
      m.st = S(0xc8ccd0, M_METAL, .3f, 0, .8f);
      m.box({b - .170f, -.10f, .05f}, {.004f, .016f, .004f});
    }
    m.X = mat4();
    for (float o : {-1.f, 1.f})
      strap({P3(o * .080f, .02f, -.115f * dp), P3(o * .092f, .106f, -.07f * dp), P3(o * .098f, .120f * lerp(1, bk, .3f), .015f),
             P3(o * .104f, .065f, .098f * dp), P3(o * .118f, -.02f, .128f * dp), P3(o * .150f, -.11f, .085f * dp), P3(o * .172f * bk, -.17f, .0f)},
            L.bagC * .8f, .021f);
  }
  if (L.bag == 4) {
    vec3 b = pv - hr * (.215f * bk) - up * .02f - hf * .02f;
    strap({P3(.070f, .11f, .0f) - sr * .15f, P3(-.10f, .10f, .07f * dp), P3(-.135f, -.05f, .115f * dp), b + hf * .09f + up * .10f}, L.bagC * .7f, .011f);
    strap({P3(.070f, .11f, .0f) - sr * .15f, P3(-.10f, .10f, -.07f * dp), P3(-.14f, -.08f, -.115f * dp), b - hf * .09f + up * .10f}, L.bagC * .7f, .011f);
    m.X = frame(hf, up, hr, b);
    m.st = S(L.bagC, M_PLAIN, .5f);
    m.roundBox({0, 0, 0}, {.130f, .095f, .042f}, .022f);
    m.st = S(L.bagC * .75f, M_PLAIN, .5f);
    m.roundBox({0, .035f, -.036f}, {.120f, .050f, .012f}, .008f);
    m.X = mat4();
  }
}
