// GRIDLOCK '02 - cross hairs, telescope, marks for hits, ammunition, the row of classes
#include "weapons/sights.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "core/random.h"
#include "game/snapshot.h"
#include "player/player.h"
#include "player/player_step.h"
#include "render/view.h"
#include "ui/hud.h"
#include "ui/hud_tricks.h"
#include "ui/ink.h"
#include "ui/ink_draw.h"
#include "weapons/projectiles.h"
#include "world/world.h"

vec3 tossSpeed(vec3 from, vec3 at, float most);

// Cross hairs, or brackets round whoever is locked on. Drawn over the finished picture.
void Player::sight(const View &v, float a) const {
  if (hero.mode != PM_FOOT || hero.dead) return;
  const int w = held();
  const float W_ = ink.W, H = ink.H, k = H * .5f / tanf(v.fov * .5f);
  const vec3 f = norm(v.at - v.eye), rt = norm(cross(f, vec3{0, 1, 0})), up = cross(rt, f);
  auto on = [&](vec3 p, float &x, float &y) {
    const vec3 d = p - v.eye;
    const float z = dot(d, f);
    if (z < .3f) return false;
    x = W_ * .5f + dot(d, rt) / z * k;
    y = H * .5f - dot(d, up) / z * k;
    return true;
  };
  auto C = [](unsigned h, float q) { return Ink::C(h, q); };
  auto hair = [&](vec2 p, vec2 q, float t, vec4 c, float s) {  // with a dark rim, to be seen on anything
    ink.line(p, q, t + 2.8f, vec4{0, 0, 0, .66f * s});
    ink.line(p, q, t * 1.2f, c);
  };

  // through the telescope
  if (scope > .02f) {
    const float s = smooth(.3f, .9f, scope), R0 = H * .44f, X = W_ * .5f, Y = H * .5f;
    ink.ring(X, Y, R0 + 1000, 2000, C(0x050506, s));
    ink.shade(X - R0, Y - R0, 2 * R0, 2 * R0, R0, 1, C(0x0a1420, .10f * s));
    for (int i = 0; i < 5; i++) ink.ring(X, Y, R0 - 3 - i * 5.f, 6, C(0x000000, s * (.55f - .1f * i)));
    const vec4 c = C(0x0a0a0c, .95f * s);
    const float q = 9 * kick;
    ink.line({X - R0, Y - q}, {X - R0 * .42f, Y - q}, 4.2f, c);
    ink.line({X + R0 * .42f, Y - q}, {X + R0, Y - q}, 4.2f, c);
    ink.line({X, Y + R0 * .42f - q}, {X, Y + R0}, 4.2f, c);
    ink.line({X - R0 * .42f, Y - q}, {X + R0 * .42f, Y - q}, 1.1f, c);
    ink.line({X, Y - R0}, {X, Y + R0 * .42f - q}, 1.1f, c);
    for (int i = 1; i < 6; i++) {
      const float u = R0 * .07f * i;
      ink.line({X - u, Y - 4 - q}, {X - u, Y + 4 - q}, 1.2f, c);
      ink.line({X + u, Y - 4 - q}, {X + u, Y + 4 - q}, 1.2f, c);
      ink.line({X - 4, Y + u - q}, {X + 4, Y + u - q}, 1.2f, c);
    }
    ink.disc(X, Y - q, 1.6f, C(0xff3020, s));
    ink.text(FN_DIN, 15, X + R0 * .55f, Y + R0 * .60f, C(0xff6a4a, .8f * s), fmt("%d M", (int)len(aimAt - v.eye)), 0);
  }
  const float A = a * smooth(.3f, .9f, aimW) * (1 - smooth(.2f, .7f, scope));
  float x = W_ * .5f, y = H * .5f;
  const bool seen = aimW > .3f && on(aimAt, x, y);
  const bool lock = lockNpc >= 0 || lockCar >= 0 || lockZom >= 0;
  if (seen && A > .02f) {
    const vec4 c = lock ? vec4{1, .30f, .22f, .95f * A} : vec4{1, 1, 1, .92f * A};
    const float wide = tanf(std::min(.4f, arsenal.spread(std::max(1, w)) * (len(hv) > 1 ? 1.7f : 1) * (steady ? .75f : 1.15f) * (1 + bloom))) * k, g = std::max(5.f, wide) + 7 * kick;
    if (lock) {
      const float z = std::max(1.f, dot(aimAt - v.eye, f)), q = clampf(k * (lockCar >= 0 ? 1.1f : .42f) / z, 11, 70), L = 9;
      for (int i = 0; i < 4; i++) {
        const float sx = i & 1 ? 1.f : -1.f, sy = i & 2 ? 1.f : -1.f;
        hair({x + sx * q, y + sy * q}, {x + sx * (q - L), y + sy * q}, 2, c, A);
        hair({x + sx * q, y + sy * q}, {x + sx * q, y + sy * (q - L)}, 2, c, A);
      }
    } else
      switch (WEAPON[w].cls) {
        case WC_SHOTGUN:  // the circle the pellets fall into
          ink.ring(x, y, g + 1, 4.4f, vec4{0, 0, 0, .35f * A});
          for (int i = 0; i < 4; i++) ink.arc(x, y, g, 2.2f, TAU * i / 4 + .22f, TAU * (i + 1) / 4 - .22f, c);
          ink.disc(x, y, 1.8f, c);
          break;
        case WC_HAND:
          if (w == WP_CHAINSAW) ink.arc(x, y, 13, 3, PI * .15f, PI * .85f, c);
          ink.disc(x, y, 2.2f, c, 1, {0, 0, 0, .5f * A});
          break;
        case WC_SIDEARM:
          for (int i = 0; i < 4; i++) {
            const float t = TAU * i / 4;
            const vec2 d{cosf(t), sinf(t)};
            hair(vec2{x, y} + d * g, vec2{x, y} + d * (g + 6), 2, c, A);
          }
          ink.disc(x, y, 1.6f, c);
          break;
        case WC_HEAVY: {  // a ring that fills as the barrels run up
          ink.ring(x, y, g + 4, 2, vec4{1, 1, 1, .25f * A});
          ink.arc(x, y, g + 4, 2.6f, -PI / 2, -PI / 2 + TAU * std::min(.999f, spinV), spinV > .93f ? vec4{1, .75f, .2f, A} : c);
          for (int i = 0; i < 3; i++) {
            const float t = PI / 2 + TAU * i / 3;
            hair(vec2{x, y} + vec2{cosf(t), sinf(t)} * (g - 3), vec2{x, y} + vec2{cosf(t), sinf(t)} * (g + 1), 2, c, A);
          }
          break;
        }
        case WC_BOOM:
          hair({x - 12, y + 5}, {x, y - 6}, 2, c, A);
          hair({x + 12, y + 5}, {x, y - 6}, 2, c, A);
          if (w == WP_ROCKET) ink.ring(x, y, 17, 2, c);
          ink.disc(x, y, 1.7f, c);
          break;
        case WC_LAB:
          if (w == WP_ARC) {
            for (float s : {-1.f, 1.f}) {
              hair({x + s * 15, y - 9}, {x + s * 9, y - 1}, 2, vec4{.65f, .85f, 1, A}, A);
              hair({x + s * 9, y - 1}, {x + s * 14, y + 1}, 2, vec4{.65f, .85f, 1, A}, A);
              hair({x + s * 14, y + 1}, {x + s * 8, y + 10}, 2, vec4{.65f, .85f, 1, A}, A);
            }
          } else if (w == WP_FLAMER) {
            ink.arc(x, y, 12, 2.4f, PI * .1f, PI * .9f, vec4{1, .72f, .3f, A});
            ink.arc(x, y, 17, 2, PI * .2f, PI * .8f, vec4{1, .5f, .2f, .7f * A});
          } else
            for (float s : {-1.f, 1.f}) hair({x + s * g, y - 5}, {x + s * g, y + 5}, 2, c, A);
          ink.disc(x, y, 1.8f, c);
          break;
        default:  // rifles and the like
          for (int i = 0; i < 4; i++) {
            const float t = TAU * i / 4;
            const vec2 d{cosf(t), sinf(t)};
            if (i != 3) hair(vec2{x, y} + d * g, vec2{x, y} + d * (g + 8), 2, c, A);
          }
          ink.disc(x, y, 1.4f, c);
          break;
      }
    if (reloadT >= 0) {
      const float R0 = std::max(24.f, g + 12);
      ink.ring(x, y, R0, 4.5f, vec4{0, 0, 0, .40f * A});
      ink.arc(x, y, R0, 3, -PI / 2, -PI / 2 + TAU * std::min(.999f, reloadT / reloadD), vec4{1, .78f, .22f, A});
    } else if (cock > 0 && tossArm == WP_GRENADE && fuseT > 0) {
      const float u = sat(1 - fuseT / 3.3f);
      ink.arc(x, y, 24, 4, -PI / 2, -PI / 2 + TAU * std::max(.002f, u * .999f), vec4{1, .2f + .6f * u, .12f, A});
    }
    // where a thrown or lobbed thing will come down
    const bool lob = (cock > 0 && tossT < 0) || (w == WP_LAUNCHER && steady);
    if (lob) {
      const bool shell = w == WP_LAUNCHER && cock <= 0;
      vec3 p = shell ? muzzle() : sk.j[J_HAR] + aimDir * .1f, vv;
      if (shell) {
        const float X = len(flat(aimAt - p));
        vv = X < 25 ? norm(norm(aimAt - p) + vec3{0, .02f + X * .004f, 0}) * 34.f : tossSpeed(p, aimAt, 34);
      } else
        vv = tossSpeed(p, aimAt, sqrtf(WEAPON[w].range * 9.8f) * (1 + .1f * hero.up[w].v[UP_HANDS])) + flat(hero.v) * .35f;
      vec3 q = p;
      float px = 0, py = 0;
      bool was = on(q, px, py) && len(q - v.eye) > 1.2f;
      for (int i = 1; i < 60; i++) {
        vec3 n = shots.path(shell ? PJ_SHELL : PJ_GRENADE, p, vv, i * .045f);
        const vec3 d = n - q;
        const float L = len(d), t = W.sight(q, d / L, L, true);
        const bool end = t < L - .01f;
        if (end) n = q + d * (t / L);
        float nx, ny;
        const bool is = on(n, nx, ny) && len(n - v.eye) > 1.2f;
        if (was && is && (i & 1)) ink.line({px, py}, {nx, ny}, 2.6f, vec4{1, .85f, .45f, A * (.75f - .010f * i)});
        if (end) {
          const float r_ = shell || tossArm == WP_GRENADE ? 1.4f : 1.9f;  // a ring on the ground, seen from here
          vec2 o[25];
          bool ok = true;
          for (int j = 0; j <= 24 && ok; j++) ok = on(n + vec3{cosf(TAU * j / 24) * r_, .03f, sinf(TAU * j / 24) * r_}, o[j].x, o[j].y);
          if (ok)
            for (int j = 0; j < 24; j++) ink.line(o[j], o[j + 1], 2.4f, vec4{1, .62f, .2f, A});
          break;
        }
        q = n;
        px = nx;
        py = ny;
        was = is;
      }
    }
  }
  // it told: four strokes, gold and with a dot for the head, red when that was the end of it
  if (hitT < .26f && (seen || scope > .5f || act == A_HIT || isMelee(w))) {
    if (scope > .5f) x = W_ * .5f, y = H * .5f;
    const bool dead_ = killT < .3f;
    const float s = sat(1 - hitT / .26f), q = 7 + 7 * (1 - s) + (dead_ ? 3 : 0), L = hitHead ? 10.f : 7.f;
    const vec4 c = dead_ ? vec4{1, .20f, .12f, s} : hitHead ? vec4{1, .80f, .2f, s} : vec4{1, 1, 1, s};
    for (int i = 0; i < 4; i++) {
      const vec2 d{(i & 1 ? 1.f : -1.f) * .7071f, (i & 2 ? 1.f : -1.f) * .7071f};
      hair(vec2{x, y} + d * q, vec2{x, y} + d * (q + L), hitHead ? 3.f : 2.2f, c, s);
    }
    if (hitHead) ink.icon(IC_SKULL, x + 26, y - 22, 17, c);
  }
}

// ---- in the corner --------------------------------------------------------------------
void ammoSticker(float xr, float y) {
  const int w = hero.weapon;
  if (!WEAPON[w].box) return;
  Ink::Fx o;
  o.ol = 2.6f;
  o.oc = Ink::C(Ink::NIGHT);
  o.drop = 1;
  if (!WEAPON[w].mag) {
    ink.text(FN_STEN, 23, xr, y, Ink::C(hero.ammo[w] > 0 ? 0xffffff : Ink::STOP), fmt("%d", hero.ammo[w]), 1, o);
    return;
  }
  const std::string rest = fmt("%d", hero.ammo[w]);
  const int m = hero.mag[w];
  const bool low = m <= arsenal.magSize(w) / 5;
  const float wd = ink.width(FN_STEN, 15, rest);
  ink.text(FN_STEN, 15, xr, y + 3, Ink::C(hero.ammo[w] > 0 ? 0xd8d2c0 : Ink::STOP), rest, 1, o);
  if (player.reloadT >= 0) {
    ink.ring(xr - wd - 16, y, 7.5f, 5, Ink::C(Ink::NIGHT, .8f));
    ink.arc(xr - wd - 16, y, 7.5f, 3.2f, -PI / 2, -PI / 2 + TAU * std::min(.999f, player.reloadT / player.reloadD), Ink::C(Ink::CAB));
    return;
  }
  ink.text(FN_STEN, 25, xr - wd - 5, y, Ink::C(m <= 0 ? Ink::STOP : low ? 0xffb03a : 0xffffff), fmt("%d", m), 1, o);
}

float classRow(float yb) {
  const float t = player.switchT;
  if (t > 2.4f || hero.mode != PM_FOOT || hero.dead) return 0;
  const float a = sat(t * 9) * sat((2.4f - t) * 3.5f), cw = 74, gap = 6, w8 = 8 * cw + 7 * gap, x0 = (ink.W - w8) * .5f, y = yb - 52;
  Ink::Dim d(ink, a);
  const int w = hero.weapon;
  Ink::Fx o;
  o.ol = 2.4f;
  o.oc = Ink::C(Ink::NIGHT);
  o.drop = 1;
  ink.text(FN_CAPS, 25, ink.W * .5f, y - 30, Ink::C(Ink::PAPER), WEAPON[w].name, 0, o);
  const Upgrades &u = hero.up[w];
  if (u.v[0] + u.v[1] + u.v[2]) {  // what a workshop has done to it, as rivets
    const int n = u.v[0] + u.v[1] + u.v[2];
    for (int i = 0; i < n; i++) ink.disc(ink.W * .5f + (i - (n - 1) * .5f) * 11, y - 12, 3.4f, Ink::C(Ink::CAB), 1.2f, Ink::C(Ink::NIGHT));
  }
  for (int c = 0; c < WC_N; c++) {
    const float x = x0 + c * (cw + gap);
    const bool own = WEAPON[w].cls == c;
    const int show = own ? w : arsenal.inClass((WeaponClass)c, w);
    int many = 0;
    for (int i = 0; i < WP_N; i++) many += WEAPON[i].cls == c && hero.has[i];
    if (own) {
      ink.shade(x - 1, y, cw + 2, 52, 10, 7, Ink::C(0, .5f));
      ink.box(x, y - 3, cw, 52, 9, Ink::C(Ink::CAB), Ink::C(0xf09a12), 2, Ink::C(Ink::NIGHT));
    } else
      ink.plate(x, y, cw, 46, show >= 0 ? .78f : .42f, 8);
    if (show >= 0) ink.icon(WEAPON[show].icon, x + cw * .5f + 3, y + (own ? 22 : 23), own ? 44 : 36, own ? Ink::C(Ink::NIGHT) : Ink::C(Ink::PAPER, .88f));
    ink.text(FN_DIN, 15, x + 6, y + (own ? 7 : 10), own ? Ink::C(Ink::NIGHT) : Ink::C(Ink::PAPER, show >= 0 ? .9f : .4f), fmt("%d", c + 1));
    for (int i = 0; i < many && many > 1; i++) ink.disc(x + cw - 8 - i * 7, y + (own ? 42 : 39), 2, own ? Ink::C(Ink::NIGHT) : Ink::C(Ink::CAB, .9f));
  }
  return (yb - y + 48) * sat((2.4f - t) * 3.5f);  // what stands on it sinks as it fades
}
