// GRIDLOCK '02 - gestures, dogs, pigeons and the things people carry
#include "people/carry.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/math.h"
#include "core/keys.h"
#include "render/mesh.h"
#include "world/solids.h"
#include "world/world.h"
#include "people/skeleton.h"
#include "people/looks.h"
#include "people/poses.h"
#include "game/snapshot.h"
#include "people/npc_pose.h"

int Wardrobe::put(const Look &k) {
  for (int i = 0; i < N; i++) {
    at = (at + 1) % N;
    if (gTime - worn[at] > 30 || gTime < worn[at]) break;
  }
  l[at] = k;
  worn[at] = gTime;
  return at;
}

// ---- gestures, and the things people carry ----------------------------------
// Somebody a long way off: a coat, four sticks and a hat, a third of the work of drawPerson's coarsest level.
void drawFar(MB &b, const Skel &s, const Look &L) {
  const vec3 *j = s.j;
  const vec3 up = norm(j[J_CHEST] - j[J_PELVIS]), hr = norm(j[J_HIPR] - j[J_HIPL]), sr = norm(j[J_SHR] - j[J_SHL]), f = norm(cross(up, hr)),
             T = L.top * std::min(1.f, .62f / std::max(L.top.x, std::max(L.top.y, L.top.z)));
  const float w = L.bulk * (L.topT == 0 ? 1 : 1.1f);
  const bool longs = L.topT == 3 || L.skirt, bare = L.wear & WR_SHORTS;
  vec3 lo = j[J_PELVIS] - up * (longs ? .50f : .14f), c = L.wear & WR_VEST ? vec3{.80f, .30f, .04f} : T, leg = L.skirt ? L.trim : L.pants,
       arm = L.topT == 0 && !L.longS ? L.skin : T;
  Ring r[] = {{lo, f * (.13f * w), hr * (.185f * w), L.skirt ? L.pants : c * .85f, M_CLOTH},
              {j[J_PELVIS] + up * .13f, f * (.115f * w), hr * (.165f * w), c, M_CLOTH},
              {j[J_CHEST] + up * .02f, f * (.125f * w), sr * (.20f * w), c, M_CLOTH},
              {j[J_NECK] - up * .01f, f * .055f, sr * .075f, c * .9f, M_CLOTH}};
  b.loft(r, 4, 5);
  for (int q = 0; q < 2; q++) {
    int h = q ? J_HIPR : J_HIPL, a = q ? J_SHR : J_SHL;
    b.st = S(leg, M_CLOTH, .9f);
    b.cyl(j[h], j[h + 1], .085f, .068f, 4, false);
    b.st = S(bare ? L.skin : leg, M_CLOTH, .9f);
    b.cyl(j[h + 1], j[h + 2], .066f, .054f, 4, false);
    b.st = S(L.shoe, M_CLOTH, .7f);
    b.cyl(j[h + 2] - vec3{0, .035f, 0}, j[q ? J_TOER : J_TOEL], .050f, .030f, 3, false);
    b.st = S(T, M_CLOTH, .9f);
    b.cyl(j[a], j[a + 1], .056f * w, .050f * w, 3, false);
    b.st = S(arm, M_CLOTH, .9f);
    b.cyl(j[a + 1], j[a + 2], .048f, .036f, 3, false);
  }
  vec3 fw = norm(j[J_LOOK] - j[J_HEAD]);
  b.st = S(L.skin, M_SKIN, .55f);
  b.ball(j[J_HEAD] + fw * .012f, {.088f, .122f, .088f}, 5, 4);
  b.st = S(L.hatT ? L.hat : L.hair, M_CLOTH, .9f);
  b.ball(j[J_HEAD] - fw * .025f + vec3{0, .045f, 0}, {.098f, .100f, .098f}, 5, 3);
  if (L.bag == 1) {
    b.st = S(L.bagC, M_CLOTH, .9f);
    b.box(j[J_CHEST] - f * .19f - up * .06f, {.09f, .19f, .09f});
  }
}

static vec3 petCoat(int id) {
  static const unsigned c[] = {0x8a5c34, 0x2a2420, 0xb09468, 0xc8bca8, 0x5a4030, 0xa8743c};
  return rgb(c[(unsigned)id % 6]);
}

Skel personSkel(const NpcS &n, const Look &L, const Snap &s) {
  if (n.hold == HD_DIVE) return clipSkel(n.p, n.yaw, CL_ROLL, n.a, L);
  if (n.pose == PK_SIT && n.a < .98f) {
    vec3 f = yawDir(n.yaw), g = n.p + f * ((n.b < 0 ? -.55f : .55f) * (1 - n.a));
    g.y = std::max(W.ground(g.x, g.z, n.p.y + .05f).y, n.p.y - .52f);
    return blendSkel(walkSkel(g, n.yaw, n.phase, 0, 0, 0, false, L, 0), walkSkel(n.p, n.yaw, n.phase, 0, 0, 0, true, L, 0), smooth(0, 1, n.a));
  }
  Skel k = npcSkel(n, L, s);
  if (n.pose == PK_SIT)
    for (int h : {(int)J_HIPL, (int)J_HIPR})
      if (float g = W.ground(k.j[h + 2].x, k.j[h + 2].z, n.p.y).y + .085f - k.j[h + 2].y; g > .005f && g < .5f) {
        for (int q : {h + 2, (int)(h == J_HIPL ? J_TOEL : J_TOER), (int)(h == J_HIPL ? J_SOL : J_SOR)}) k.j[q].y += g;
        k.j[h + 1] = ik2(k.j[h], k.j[h + 2], THIGH * L.scale, SHIN * L.scale, yawDir(n.yaw) + vec3{0, .3f, 0});
      }  // feet up on a step
  if (n.pose == PK_RAGDOLL || n.pose == PK_FALLEN || n.pose == PK_COWER || n.pose == PK_PUNCH || n.pose == PK_HANDSUP || n.pose == PK_AIM) return k;
  const vec3 F = yawDir(n.yaw), U{0, 1, 0}, Rt{-F.z, 0, F.x};
  vec3 *j = k.j;
  const float sc = L.scale, t0 = s.t;
  const int id = n.id;
  const bool left = n.kit & KT_LEFT;
  const float S0 = left ? -1.f : 1.f;
  auto reach = [&](int q, vec3 h, float w, vec3 pole, vec3 palm) {
    int a = q ? J_SHR : J_SHL;
    vec3 e = lerp(j[a + 2], h, w);
    j[a + 1] = ik2(j[a], e, UARM * sc, FARM * sc, pole);
    j[a + 2] = e;
    int pm = q ? J_PMR : J_PML;
    j[pm] = lerp(j[pm] - j[a + 2] + e, e + palm, w);
  };
  const int fr = left ? 0 : 1;
  vec3 lk = norm(j[J_LOOK] - j[J_HEAD]);
  if (fabsf(n.gaze) > .01f) lk = qrot(qaxis(U, -n.gaze), lk);
  const vec3 ch = j[J_CHEST], hd = j[J_HEAD];
  float w = smooth(0, 1, n.phone);
  const vec3 out = Rt * S0;
  if (w > .01f) switch (n.hold) {
      case HD_CALL:
      case HD_BOOTH:
        reach(fr, hd + out * .145f + F * .015f - U * .065f, w, out * .55f - U - F * .1f, out * -.075f);
        break;
      case HD_TEXT:
        reach(fr, ch + F * .25f - U * .05f + out * .05f, w, out * .5f - U, U * -.075f);
        lk = lerp(lk, norm(F * .75f - U * .7f), w);
        break;
      case HD_SMOKE: {
        float u = fmodf(t0 * .16f + id * .37f, 1.f), up = smooth(0, .12f, u) * smooth(.38f, .26f, u);
        reach(fr, lerp(j[left ? J_HIPL : J_HIPR] + out * .16f + F * .10f - U * .02f, hd + F * .125f + out * .02f - U * .085f, up), w, out - U * .8f, F * -.07f);
        break;
      }
      case HD_EAT: {
        float u = fmodf(t0 * .30f + id * .61f, 1.f), up = smooth(0, .18f, u) * smooth(.45f, .32f, u);
        reach(fr, lerp(ch + F * .24f + out * .08f - U * .14f, hd + F * .135f - U * .08f, up), w, out * .6f - U, F * -.05f + U * -.05f);
        break;
      }
      case HD_CAMERA:
      case HD_PAPER:
      case HD_MAP: {
        bool cam = n.hold == HD_CAMERA;
        vec3 c = cam ? hd + F * .175f - U * .02f : ch + F * .34f + U * (n.pose == PK_SIT ? .02f : .06f);
        float g = cam ? .055f : .25f;
        for (int q = 0; q < 2; q++) {
          if (!q && L.hold) continue;
          if (q && left && !cam) continue;
          float z = q ? 1.f : -1.f;
          reach(q, c + Rt * (z * g), w, Rt * z * .8f - U, cam ? Rt * (z * -.06f) : Rt * (z * -.03f) + U * .07f);
        }
        if (!cam) lk = lerp(lk, norm(F * .8f - U * .45f), w * .9f);
        break;
      }
      case HD_HAIL:
        reach(fr, j[fr ? J_SHR : J_SHL] + U * (.46f + .03f * sinf(t0 * 5 + id)) + F * .20f + out * .06f, w, out + F * .2f, F * .07f);
        break;
      case HD_POINT:
        reach(fr, j[fr ? J_SHR : J_SHL] + yawDir(n.yaw + n.gaze) * .52f + U * .10f, w, out - U * .4f, U * -.07f);
        break;
      case HD_FOLD:
        reach(1, ch - Rt * .115f + F * .185f - U * .145f, w, Rt * .7f - U, F * -.07f);
        reach(0, ch + Rt * .085f + F * .165f - U * .205f, w, Rt * -.7f - U, F * -.07f);
        break;
      case HD_TONGS: {
        float a = t0 * 1.4f + id;
        for (int q = 0; q < 2; q++) {
          float z = q ? 1.f : -1.f;
          reach(q, ch + F * (.36f + .05f * sinf(a * (q ? 1.f : .7f))) + Rt * (z * .15f + .06f * sinf(a * .6f)) - U * (.26f - .03f * sinf(a * 2.1f)), w,
                Rt * z * .8f - U, U * -.07f);
        }
        lk = lerp(lk, norm(F * .8f - U * .5f), w * .5f * (1 + sinf(a * .3f)));
        break;
      }
      case HD_LIMP: {
        float d = .5f + .5f * sinf(n.phase);
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR})
          j[q] += (F * .10f - U * (.05f + .03f * d) + out * .03f) * w;
        reach(fr, j[left ? J_HIPL : J_HIPR] + out * .11f + F * .06f + U * .06f, w, out - F * .4f, out * -.07f);
        lk = norm(lk - U * .35f);
        break;
      }
      case HD_NOD: {
        float t = t0 * TAU * 1.5f, nod = .5f + .5f * cosf(t), sw = sinf(t * .5f) * .022f;
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR}) j[q] += Rt * (sw * w);
        lk = norm(lk - U * (.25f * nod * w));
        j[J_HEAD] += (F * .018f - U * .010f) * (nod * w);
        break;
      }
      case HD_DANCE: {  // two-step on the beat, arms by style
        float t = t0 * TAU * 1.5f * .5f, b = sinf(t), dip = fabsf(cosf(t));
        int kind = (int)(n.b + .5f);
        vec3 mv = Rt * (.085f * b * w) - U * (.06f * dip * w);
        for (int q : {J_PELVIS, J_HIPL, J_HIPR}) j[q] += mv;
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR}) j[q] += mv * 1.25f + F * (.03f * sinf(t * 2) * w);
        for (int q = 0; q < 2; q++) {
          int h = q ? J_HIPR : J_HIPL, an = h + 2;
          float z = q ? 1.f : -1.f, lift = std::max(0.f, z * -b) * .10f * w;
          vec3 d = Rt * (z * .05f * w) + F * (.10f * z * b * w) + U * lift;
          j[an] += d;
          j[q ? J_TOER : J_TOEL] += d;
          j[q ? J_SOR : J_SOL] += d;
          j[h + 1] = ik2(j[h], j[an], THIGH * sc, SHIN * sc, F + Rt * (z * .35f));
        }
        for (int q = 0; q < 2; q++) {
          float z = q ? 1.f : -1.f, a = t * 2 + (q ? 0 : PI);
          vec3 sh = j[q ? J_SHR : J_SHL], h = kind == 0   ? sh + F * (.30f + .08f * sinf(a)) + U * (-.10f + .16f * cosf(a)) + Rt * (z * .08f)
                                              : kind == 1 ? sh + U * (.36f + .10f * sinf(a)) + Rt * (z * .20f) + F * .10f
                                                          : sh + Rt * (z * (.40f + .06f * b)) + U * (.10f * sinf(t + z)) + F * (.12f * b * z);
          reach(q, h, w, Rt * z - U * (kind == 1 ? -.2f : .6f), U * -.06f);
        }
        break;
      }
      default:
        break;
    }
  if (n.talk > .05f && n.hold != HD_PAPER && n.hold != HD_CAMERA) {
    float t = t0 * 2.3f + id;
    for (int q = 0; q < 2; q++) {
      if ((q == fr && w > .3f) || (!q && L.hold) || (q && left)) continue;
      float z = q ? 1.f : -1.f, e = n.talk * smooth(-.2f, .5f, sinf(t * (q ? 1.f : .8f) + (q ? 0 : 2)));
      int a = q ? J_SHR : J_SHL;
      reach(q, j[a] + F * (.30f + .05f * sinf(t * 2.1f)) + U * (-.20f + .10f * sinf(t * 1.7f + q)) - Rt * (z * .04f), e * .9f, Rt * z * .6f - U, U * .07f);
    }
    lk = norm(lk + U * (.09f * n.talk * sinf(t * 2.7f)));
  }
  if (n.clap > .02f && n.cheer < .3f && !left && !L.hold) {
    float e = smooth(0, .3f, n.clap), g = .03f + .08f * fabsf(sinf(t0 * 13 + id * 2));
    vec3 c = ch + F * .32f + U * .02f;
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      reach(q, c + Rt * (z * g), e, Rt * (z * .8f) - U, Rt * (z * -.07f));
    }
  }
  if (n.cheer > .04f && n.react < .5f && w < .5f) {
    float e = smooth(0, .3f, n.cheer), t = t0 * 9 + id * 1.9f;
    int kind = id % 3;
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      if ((kind == 1 && !q) || (q && left) || (!q && L.hold)) continue;
      vec3 h = kind == 2 ? hd + U * .10f + Rt * (z * .13f) - F * .02f
                         : j[q ? J_SHR : J_SHL] + U * (.40f + .11f * sinf(t + q * kind * 2.f)) + Rt * (z * .13f) + F * .12f;
      reach(q, h, e, Rt * z + F * .3f - U * (kind == 2 ? -.3f : .4f), F * .06f);
    }
  }  // both arms up, one fist pumping, or hands on the head in disbelief
  if (n.kit & KT_PRAM)
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      reach(q, n.p + F * .46f + U * 1.0f + Rt * (z * .17f), 1, Rt * z * .6f - U, U * -.075f);
    }
  else if (n.kit & KT_UMBRELLA)
    reach(fr, ch + F * .20f + out * .13f - U * .06f, 1, out * .6f - U, out * -.08f);
  if ((n.kit & KT_DOG) && !(n.kit & KT_UMBRELLA && left)) {
    vec3 d = norm(n.pet - n.p);
    reach(0, j[J_HIPL] - Rt * .12f + d * .16f + U * .05f, 1, -F - U * .4f - Rt * .4f, Rt * .07f);
  }
  j[J_LOOK] = j[J_HEAD] + norm(lk) * (.2f * sc);
  return k;
}

static void dog(MB &b, const NpcS &n, bool fine) {
  const int id = n.id;
  const float s = petSize(id), ph = n.petPh;
  const vec3 c = petCoat(id), dk = c * .7f;
  const bool small = s < .7f;
  b.X = mAt(n.pet, n.petYaw) * mQuat({0, 0, 0, 1});
  for (int k = 0; k < 12; k++) b.X.m[k] *= s;
  auto G = [&](float x, float y, float h, float w, vec3 col) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, col, M_CLOTH, .9f}; };
  const int seg = fine ? 9 : 5;
  float bob = .008f * sinf(ph * 2), nod = .02f * sinf(ph);
  Ring body[] = {G(-.33f, .46f + bob, .03f, .04f, dk),  G(-.29f, .455f + bob, .085f, .075f, c), G(-.10f, .45f + bob, .09f, .085f, c),
                 G(.12f, .445f - bob, .115f, .095f, c), G(.26f, .475f - bob, .095f, .080f, c),  G(.36f, .56f - bob + nod * .4f, .070f, .055f, c)};
  b.loft(body, 6, seg);
  float hy = .64f - bob + nod;
  Ring head[] = {G(.34f, hy, .05f, .05f, c), G(.40f, hy + .01f, .072f, .064f, c), G(.47f, hy, .062f, .055f, c),
                 G(.51f, hy - .025f, .036f, .036f, small ? c : dk), G(.60f, hy - .035f, .028f, .028f, dk)};
  b.loft(head, 5, seg);
  if (fine) {
    b.st = S(0x141210, M_PLAIN, .3f);
    b.ball({.61f, hy - .02f, 0}, {.014f, .012f, .014f}, 6, 4);
    for (float z : {-.036f, .036f}) b.ball({.485f, hy + .03f, z}, {.009f, .009f, .007f}, 5, 4);
  }
  for (float z : {-1.f, 1.f}) {
    b.st = S(dk, M_CLOTH, .9f);
    vec3 r{.39f, hy + .06f, z * .045f};
    if (id & 1)
      b.quad(r, r + vec3{.05f, 0, z * .012f}, r + vec3{.035f, -.10f, z * .035f}, r + vec3{-.01f, -.08f, z * .03f});
    else
      b.cyl(r - vec3{0, .02f, 0}, r + vec3{-.012f, .075f, z * .012f}, .024f, .003f, 4, false);
  }
  for (int q = 0; q < 4; q++) {
    bool front = q < 2;
    float z = q & 1 ? .055f : -.055f, a = ph + (q == 0 || q == 3 ? 0 : PI), x = front ? .23f : -.24f, sw = sinf(a) * .11f, up = std::max(0.f, cosf(a)) * .05f;
    b.st = S(c * .92f, M_CLOTH, .9f);
    vec3 h{x, .42f, z}, f{x + sw, .02f + up, z}, k{x + sw * .5f + (front ? .015f : -.045f), .22f + up * .5f, z};
    b.cyl(h, k, .042f, .026f, fine ? 6 : 4, false);
    b.cyl(k, f, .026f, .018f, fine ? 6 : 4, false);
    if (fine) b.box(f + vec3{.012f, -.005f, 0}, {.028f, .014f, .019f});
  }
  b.st = S(c, M_CLOTH, .9f);
  float wag = sinf(ph * .9f + n.phase * 3) * .06f;
  b.cyl({-.32f, .49f, 0}, {-.46f, .60f, wag}, .022f, .010f, 5, false);
  b.st = S(0xa02a20, M_CLOTH, .6f);
  b.cyl({.315f, .53f, 0}, {.345f, .57f, 0}, .078f, .072f, 8, false);
  b.X = mat4();
}

static void leash(MB &b, vec3 a, vec3 c) {
  b.st = S(0x7a2420, M_CLOTH, .7f);
  vec3 p = a;
  const float L = len(c - a), sag = std::max(0.f, 1.35f - L) * .3f + .03f;
  for (int i = 1; i <= 5; i++) {
    float t = i / 5.f;
    vec3 q = lerp(a, c, t) - vec3{0, sag * 4 * t * (1 - t), 0};
    b.cyl(p, q, .006f, .006f, 3, false);
    p = q;
  }
}

// What n has in his hands. k is his skeleton after personSkel.
void carry(MB &b, const NpcS &n, const Look &L, const Skel &k, const Snap &s, bool fine) {
  const vec3 F = yawDir(n.yaw), U{0, 1, 0}, Rt{-F.z, 0, F.x}, *j = k.j;
  const bool left = n.kit & KT_LEFT;
  const int ha = left ? J_HAL : J_HAR;
  const float S0 = left ? -1.f : 1.f;
  const bool up = n.pose == PK_NONE || n.pose == PK_SIT;
  if (n.phone > .5f && up) switch (n.hold) {
      case HD_CALL:
      case HD_BOOTH: {
        vec3 h = j[ha], fc = Rt * -S0, d = norm(U * .95f - F * .30f);
        mat4 X = b.X;
        b.X = mTrans(h + d * .05f + fc * .035f) * mQuat(qbasis(d, fc));
        if (n.hold == HD_BOOTH) {
          b.st = S(0x101112, M_RUBBER, .5f);
          b.cyl({-.10f, 0, 0}, {.10f, 0, 0}, .014f, .014f, 6);
          for (float x : {-.10f, .10f}) b.cyl({x, 0, 0}, {x, .028f, 0}, .030f, .030f, 8);
          b.X = X;
          vec3 a = h - d * .05f, c = n.p + F * .52f + U * 1.30f;
          b.st = S(0x9aa0a4, M_METAL, .35f, 0, .8f);
          vec3 p = a;
          for (int i = 1; i <= 5; i++) {
            float t = i / 5.f;
            vec3 q = lerp(a, c, t) - U * (.30f * 4 * t * (1 - t) * .5f);
            b.cyl(p, q, .007f, .007f, 4, false);
            p = q;
          }
        } else {
          b.st = S(0x9aa2ac, M_METAL, .35f, 0, .5f);
          b.box({0, 0, 0}, {.048f, .009f, .022f});
          b.X = X;
        }
        break;
      }
      case HD_TEXT: {
        vec3 c = j[ha] + F * .05f + U * .035f, d = norm(U * .75f + F * .65f), f = norm(U * .65f - F * .75f);
        mat4 X = b.X;
        b.X = mTrans(c) * mQuat(qbasis(d, f));
        b.st = S(0x5a6474, M_METAL, .35f, 0, .5f);
        b.box({0, 0, 0}, {.048f, .009f, .022f});
        b.st = S(0x8fd0f0, M_GLOW, .4f, .05f);
        b.box({.020f, .0098f, 0}, {.018f, .001f, .015f});
        b.X = X;
        break;
      }
      case HD_SMOKE: {
        vec3 c = j[ha] + F * .07f + U * .02f;
        b.st = S(0xf0ece2, M_PLAIN, .7f);
        b.cyl(c, c + F * .05f, .0042f, .0042f, 4);
        b.st = S(0xff6a20, M_GLOW, .5f, 1.2f);
        b.cyl(c + F * .05f, c + F * .056f, .0045f, .004f, 4);
        break;
      }
      case HD_EAT: {
        vec3 c = j[ha] + F * .05f + U * .045f;
        b.st = S(0xc8904c, M_PLAIN, .8f);
        for (float z : {-.018f, .018f}) b.cyl(c - Rt * .065f + F * z, c + Rt * .065f + F * z, .020f, .020f, 6);
        b.st = S(0x9a3a20, M_PLAIN, .4f);
        b.cyl(c - Rt * .080f + U * .014f, c + Rt * .080f + U * .014f, .015f, .015f, 6);
        b.st = S(0xe0b020, M_PLAIN, .4f);
        b.cyl(c - Rt * .060f + U * .029f, c + Rt * .060f + U * .029f, .004f, .004f, 4);
        break;
      }
      case HD_CAMERA: {
        vec3 c = (j[J_HAL] + j[J_HAR]) * .5f;
        c = lerp(c, j[J_HEAD] + F * .17f, .6f);
        mat4 X = b.X;
        b.X = mTrans(c) * mQuat(qbasis(F, U));
        b.st = S(0x202226, M_PLAIN, .4f);
        b.box({0, 0, 0}, {.030f, .040f, .065f});
        b.st = S(0xb8bcc0, M_METAL, .3f, 0, .7f);
        b.cyl({.03f, 0, 0}, {.065f, 0, 0}, .028f, .026f, 8);
        float u = fmodf(s.t * .29f + n.id * .43f, 1.f);
        if (u < .02f) {
          b.st = S(0xffffff, M_GLOW, .5f, 9);
          b.box({.034f, .032f, .04f}, {.006f, .02f, .03f});
        }
        b.X = X;
        break;
      }
      case HD_PAPER:
      case HD_MAP: {
        bool map = n.hold == HD_MAP;
        vec3 a = j[J_HAL], c = j[J_HAR];
        if (len(c - a) < .3f) {
          a = lerp(a, c, .5f) - Rt * .24f;
          c = a + Rt * .48f;
        }
        vec3 m = (a + c) * .5f + F * .07f, u = norm(U * .9f + F * .40f) * (map ? .20f : .29f), lo = u * -.62f;
        a += u * .1f;
        c += u * .1f;
        m += u * .1f;
        for (int q = 0; q < 2; q++) {
          vec3 e = q ? c + Rt * .07f : a - Rt * .07f;
          b.st = S(map ? 0xd8dcb0 : 0xd6d0c0, M_PLAIN, .9f);
          if (q)
            b.quad(m + lo, e + lo, e + u, m + u);
          else
            b.quad(e + lo, m + lo, m + u, e + u);
          if (fine) {
            vec3 nn = norm(cross(q ? e - m : m - e, u));
            b.st = S(map ? 0x5a9a6a : 0x5a5850, M_PLAIN, .9f);
            for (float sd : {-1.f, 1.f})
              for (int i = 0; i < 6; i++) {
                float v0 = -.52f + i * .235f, x0 = .10f + .12f * ((i * 7 + n.id) % 3);
                vec3 o = nn * (.004f * sd), g0 = lerp(m, e, x0) + u * v0 + o, g1 = lerp(m, e, .92f) + u * v0 + o, h = u * (i == 5 ? .16f : .06f);
                if ((dot(nn, F) * sd > 0) == (q == 1))
                  b.quad(g0, g1, g1 + h, g0 + h);
                else
                  b.quad(g1, g0, g0 + h, g1 + h);
              }
          }
        }
        break;
      }
      case HD_TONGS: {
        vec3 c = j[J_HAR] + F * .04f;
        b.st = S(0xc0c4c8, M_METAL, .3f, 0, .9f);
        for (float z : {-.012f, .012f}) b.cyl(c, c + F * .20f - U * .06f + Rt * z, .005f, .005f, 4, false);
        break;
      }
      default:
        break;
    }
  if (n.kit & KT_UMBRELLA && up) {  // eight ribs, tipped a little forward
    static const unsigned col[] = {0x17181c, 0x17181c, 0x1c2438, 0x6a1a20, 0x1f3a2c, 0xc8a020, 0x24407a, 0x2a2a2e};
    vec3 ax = norm(U + F * .12f), h = j[ha] - ax * .10f, t = h + ax * .92f;
    if (t.y < j[J_HEAD].y + .30f) t = t + ax * (j[J_HEAD].y + .30f - t.y);
    b.st = S(0x9a9ea2, M_METAL, .3f, 0, .8f);
    b.cyl(h, t + ax * .05f, .007f, .006f, 5, false);
    b.st = S(0x2a1a12, M_WOOD, .5f);
    b.cyl(h, h + ax * .10f, .013f, .013f, 6);
    vec3 e = norm(cross(ax, F)), f = cross(e, ax);
    b.st = S(col[(unsigned)n.id * 5 % 8], M_CLOTH, .55f);
    const int N = fine ? 8 : 6;
    for (int i = 0; i < N; i++) {
      float p = TAU * i / N, q = TAU * (i + 1) / N;
      auto R0 = [&](float a, float r, float d) { return t + (e * cosf(a) + f * sinf(a)) * r - ax * d; };
      vec3 a0 = R0(p, .32f, .05f), a1 = R0(q, .32f, .05f), c0 = R0(p, .56f, .19f), c1 = R0(q, .56f, .19f);
      uint32_t v = b.vert(t, ax, {0, 0});
      b.vert(a0, a0 - h, {0, 0});
      b.vert(a1, a1 - h, {0, 0});
      b.tri(v, v + 2, v + 1);
      b.quad(a0, a1, c1, c0);
    }
  }
  if (n.kit & KT_PRAM && up) {
    static const unsigned col[] = {0x24407a, 0x6a1a20, 0x2f4a3a, 0x26262c};
    mat4 X = b.X;
    b.X = mAt(n.p, n.yaw);
    vec3 c = rgb(col[(unsigned)n.id % 4]);
    b.st = S(c, M_CLOTH, .8f);
    b.roundBox({.88f, .56f, 0}, {.34f, .13f, .20f}, .05f);
    Ring hood[] = {{{.60f, .72f, 0}, {.04f, .26f, 0}, {0, 0, .21f}, c, M_CLOTH, .8f},
                   {{.74f, .74f, 0}, {.10f, .24f, 0}, {0, 0, .21f}, c * .9f, M_CLOTH, .8f},
                   {{.86f, .70f, 0}, {.12f, .14f, 0}, {0, 0, .21f}, c * .8f, M_CLOTH, .8f}};
    b.loft(hood, 3, 8);
    b.st = S(0xb8bcc0, M_METAL, .3f, 0, .8f);
    for (float z : {-.17f, .17f}) {
      b.cyl({.46f, 1.0f, z}, {.70f, .50f, z}, .010f, .010f, 5, false);
      b.cyl({.70f, .46f, z}, {1.12f, .13f, z}, .009f, .009f, 5, false);
      b.cyl({1.04f, .46f, z}, {.62f, .13f, z}, .009f, .009f, 5, false);
    }
    b.cyl({.46f, 1.0f, -.20f}, {.46f, 1.0f, .20f}, .013f, .013f, 6);
    b.st = S(0x18181a, M_RUBBER, .8f);
    for (float x : {.62f, 1.12f})
      for (float z : {-.19f, .19f}) b.cyl({x, .12f, z - .015f}, {x, .12f, z + .015f}, .12f, .12f, fine ? 14 : 9);
    b.X = X;
  }
  if (n.kit & KT_DOG && n.pose != PK_RAGDOLL && n.pose != PK_FALLEN) {
    dog(b, n, fine);
    if (fine) {
      float z = petSize(n.id);
      leash(b, j[J_HAL], n.pet + yawDir(n.petYaw) * (.33f * z) + vec3{0, .60f * z, 0});
    }
  }
  (void)L;
}

void pigeon(MB &b, const BirdS &q, int i, bool fine) {
  bool pale = i % 5 == 0;
  vec3 c = pale         ? rgb(0xd8d2c8)
           : i % 3 == 0 ? rgb(0x8a8f98)
                        : rgb(0x6d747e),
       dk = pale ? rgb(0x9a7a66) : rgb(0x363c46), nk = pale ? rgb(0xb8a494) : rgb(0x3d6a5e);
  float fl = q.fly, pk = q.peck * (1 - fl), walk = sinf(q.flap) * .012f * (1 - fl);
  b.X = mAt(q.p + vec3{0, .095f, 0}, q.yaw) * mQuat(qaxis({0, 0, 1}, lerp(.30f - pk * .98f, .05f, fl)));
  auto G = [&](float x, float y, float h, float w, vec3 col) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, col, M_CLOTH, .8f}; };
  Ring body[] = {G(-.200f, .004f, .004f, .030f + .035f * fl, dk),
                 G(-.125f, .006f, .013f, .032f, dk),
                 G(-.080f, .006f, .038f, .042f, c),
                 G(-.01f, .004f, .058f, .058f, c),
                 G(.045f, .014f, .054f, .050f, c),
                 G(.075f, .026f, .036f, .036f, c)};
  b.loft(body, 6, fine ? 9 : 5);
  vec3 hd = vec3{.092f + walk + pk * .030f, .096f - pk * .040f, 0};
  Ring neck[] = {{{.040f, .024f, 0}, {.024f, .036f, 0}, {0, 0, .044f}, c, M_CLOTH, .6f},
                 {{.070f + pk * .008f, .054f - pk * .008f, 0}, {.027f, .010f, 0}, {0, 0, .034f}, nk, M_CLOTH, .45f},
                 {hd - vec3{.007f, .016f, 0}, {.020f, .004f, 0}, {0, 0, .021f}, nk * 1.1f, M_CLOTH, .45f}};
  b.loft(neck, 3, fine ? 9 : 5);
  b.st = S(dk * 1.15f, M_CLOTH, .7f);
  b.ball(hd, {.026f, .022f, .020f}, fine ? 9 : 5, fine ? 6 : 4);
  if (fine) {
    b.st = S(0x2a2624, M_PLAIN, .5f);
    b.cyl(hd + vec3{.018f, -.003f, 0}, hd + vec3{.043f, -.011f, 0}, .007f, .002f, 5);
    b.st = S(0xe8842a, M_PLAIN, .3f);
    for (float s : {-.017f, .017f}) b.ball(hd + vec3{.008f, .004f, s}, {.004f, .004f, .003f}, 5, 4);
  }
  if (fl > .06f) {
    float a = sinf(q.flap) * .95f * fl + .15f, a2 = a + sinf(q.flap - .9f) * .5f * fl;
    for (float s : {-1.f, 1.f}) {
      auto P = [&](float x, float l1, float l2) { return vec3{x, .036f + sinf(a) * l1 + sinf(a2) * l2, s * (.03f + cosf(a) * l1 + cosf(a2) * l2)}; };
      for (int k = 0; k < 2; k++) {
        vec3 v[2][4] = {{P(-.07f, 0, 0), P(.055f, 0, 0), P(.065f, .13f * fl, 0), P(-.075f, .13f * fl, 0)},
                        {P(-.075f, .13f * fl, 0), P(.065f, .13f * fl, 0), P(.005f, .13f * fl, .17f * fl), P(-.055f, .13f * fl, .13f * fl)}};
        b.st = S(k ? dk : c * .92f, M_CLOTH);
        b.quad(v[k][0], v[k][1], v[k][2], v[k][3]);
      }
    }
  } else
    for (float s : {-1.f, 1.f}) {
      Ring wing[] = {{{.035f, .016f, s * .043f}, {0, .026f, 0}, {0, 0, .010f}, c * .95f},
                     {{-.03f, .018f, s * .047f}, {0, .032f, 0}, {0, 0, .012f}, c * .9f},
                     {{-.075f, .014f, s * .040f}, {0, .024f, 0}, {0, 0, .010f}, dk},
                     {{-.165f, .010f, s * .014f}, {0, .007f, 0}, {0, 0, .005f}, dk}};
      b.loft(wing, 4, fine ? 6 : 4);
    }
  b.X = mAt(q.p, q.yaw);
  b.st = S(0xc4604a, M_PLAIN, .6f);
  if (fl < .5f && fine)
    for (float s : {-1.f, 1.f}) {
      float st = s * sinf(q.flap * .5f) * .028f;
      b.cyl({.005f, .075f, s * .020f}, {.012f + st, .006f, s * .022f}, .0045f, .0035f, 5, false);
      b.box({.026f + st, .004f, s * .022f}, {.018f, .003f, .009f});
    }
  b.X = mat4();
}
