// GRIDLOCK '02 - see night_hud.h
#include "night/night_hud.h"

#include <algorithm>
#include <cmath>

#include "game/snapshot.h"
#include "night/atmosphere.h"
#include "night/night.h"
#include "night/progress.h"
#include "night/words.h"
#include "missions/missions.h"
#include "render/view.h"
#include "ui/front.h"
#include "ui/hud.h"
#include "ui/hud_tricks.h"
#include "ui/ink.h"
#include "ui/ink_draw.h"
#include "zombies/zombies.h"

namespace {
vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
std::string clock(float s) { return fmt("%d:%02d", (int)ceilf(s) / 60, (int)ceilf(s) % 60); }
const unsigned BLOOD = 0xd9281c, BILE = 0x9fd62a;

// The moon as a clock: it fills up with darkness from the right as the night goes by. k: 0 full .. 1 gone
void moon(float x, float y, float r, float k, float dread, float t) {
  ink.disc(x, y, r + 4.5f, C(0x0b0a0e, .9f));
  ink.arc(x, y, r + 2.6f, 2.2f, -PI / 2, -PI / 2 + TAU * std::max(.002f, 1 - k), C(k > .75f ? BLOOD : 0xd8cfae));
  const vec3 c = lerp(rgb(0xe9e2c6), rgb(0xd0553a), sat(dread * 1.1f));
  ink.disc(x, y, r - 1.5f, {c.x, c.y, c.z, 1});
  for (int i = 0; i < 4; i++) {
    static const float M[4][3] = {{-.35f, -.25f, .24f}, {.22f, .30f, .17f}, {-.10f, .42f, .12f}, {.30f, -.32f, .13f}};
    ink.disc(x + M[i][0] * r, y + M[i][1] * r, M[i][2] * r, {c.x * .72f, c.y * .72f, c.z * .72f, 1});
  }
  // the shadow creeps in as upright slices, so its edge is round
  const int n = 22;
  for (int i = 0; i < n; i++) {
    const float v = (i + .5f) / n * 2 - 1, half = sqrtf(std::max(0.f, 1 - v * v)) * (r - 1.2f), edge = lerp(half, -half, k) * 1.f;
    ink.box(x + edge, y + v * (r - 1.2f) - (r / n) - .25f, std::max(0.f, half - edge), 2 * r / n + .5f, 0, C(0x15131b, .93f));
  }
  if (dread > .5f) ink.disc(x, y, r + 7 + 2 * sinf(t * 5), C(BLOOD, .10f * (dread - .5f) * 2));
}
}  // namespace

float NightHud::top(float dt) {
  const bool dawn = night.phase == NP_DAWN && night.t < 5;
  topA = damp(topA, night.on() || dawn ? 1.f : 0.f, 7, dt);
  if (topA < .02f) return 0;
  if (night.kills != kills) kick = 1;
  kills = night.kills;
  kick = damp(kick, 0, 7, dt);
  const float X = ink.W * .5f, y = 16 - 70 * (1 - topA);
  Ink::Dim d(ink, topA);
  const std::string tm = clock(std::max(0.f, night.left)), kl = fmt("%d", night.kills);
  const float tw = Hud::digitW(FN_STEN, 30) * (night.left > 599 ? 4 : 3) + 12, kw = ink.width(FN_STEN, 24, kl), w = 66 + tw + 20 + 28 + kw + 18, x = X - w * .5f;
  const bool hot = night.phase == NP_FRENZY;
  ink.box(x, y, w, 50, 25, C(0x0e0c12, .84f), {0, 0, 0, -1}, 1.6f, C(hot ? BLOOD : 0x4b4450, .9f));
  hud.take(x, y, w, 50);
  moon(x + 28, y + 25, 17, night.on() ? 1 - night.left / std::max(1.f, night.total) : 1, night.dread, hud.t);
  const bool last = night.left < 10.5f && night.on();
  ink.text(FN_STEN, 30 * (last ? 1 + .1f * (1 - fmodf(night.left, 1.f)) : 1), x + 58 + tw * .5f, y + 25.5f, C(dawn ? 0xffd9a0 : hot ? 0xff5a46 : 0xf7f0de), dawn ? "DAWN" : tm, 0);
  ink.box(x + 58 + tw + 8, y + 12, 1.6f, 26, 0, C(0x4b4450));
  ink.icon(IC_SKULL, x + 58 + tw + 28, y + 25, 22 * (1 + .3f * kick), C(0xcfc8b4));
  ink.text(FN_STEN, 24 * (1 + .18f * kick), x + 58 + tw + 46 + kw * .5f, y + 25.5f, C(0xffffff), kl, 0);
  // the streak hangs under it and burns down
  streakA = damp(streakA, night.streak >= 3 ? 1.f : 0.f, 10, dt);
  if (night.streak >= 3) streak = night.streak;
  if (streakA > .03f) {
    Ink::Dim q(ink, streakA);
    const std::string a = fmt("%d IN A ROW", streak), b = night.times() > 1 ? fmt("x%.1f", night.times()) : "";
    const float wa = ink.width(FN_CAPS, 15, a), wb = b.empty() ? 0 : ink.width(FN_STEN, 20, b) + 12, ww = wa + wb + 26, xx = X - ww * .5f, yy = y + 54;
    ink.box(xx, yy, ww, 27, 7, C(0x0e0c12, .80f));
    ink.text(FN_CAPS, 15, xx + 13, yy + 12, C(0xf7f0de), a);
    if (!b.empty()) ink.text(FN_STEN, 20, xx + ww - 13, yy + 12, C(0xffb02a), b, 1);
    ink.box(xx + 8, yy + 22.5f, (ww - 16) * sat(night.streakT / Night::STREAK), 2.6f, 1.3f, C(night.streakT < 2 ? BLOOD : 0xffb02a));
    hud.take(xx, yy, ww, 27);
  }
  return (58 + 30 * streakA) * topA;
}

void NightHud::bite(float x, float y, float w, float h) {
  const float k = sat(.75f * progress.infection);
  if (k < .004f) return;
  const float q = std::max(3.f, k * w);
  ink.box(x + w - q, y, q, h, 2, C(0x26380a, .95f));
  ink.stripes(x + w - q, y, q, h, 2, 6, C(BILE, .85f), C(0x3c5312, .9f), fmodf(hud.t * 5, 12.f));
}

float NightHud::kits(float xr, float y) {
  if (progress.medkits <= 0 && progress.use < 0) return 0;
  const int n = progress.medkits;
  float x = xr - 11;
  for (int i = 0; i < n; i++) {
    const bool going = progress.use >= 0 && i == n - 1;
    ink.box(x - 11, y, 22, 20, 5, C(0x14593c, .95f), {0, 0, 0, -1}, 1.2f, C(0x35e08a, .7f));
    if (going) ink.box(x - 11, y, 22 * sat(progress.use / (Progress::USE * .7f)), 20, 5, C(0x35e08a));
    ink.icon(IC_CROSS, x, y + 10, 14, C(0xffffff));
    x -= 27;
  }
  const std::string key = hero.mode == PM_FOOT ? "H" : "9";  // H is the horn at the wheel
  ink.key(x + 9 - ink.keyW(key, 10.5f), y + 10, key, 10.5f);
  return 28;
}

float NightHud::later(float xr, float y) {
  const float left = night.untilNext();
  laterA = left >= 0 && !night.on() ? 1.f : 0.f;
  if (laterA <= 0) return 0;
  const bool soon = left < 60, wait = left <= 0;
  const std::string s = wait ? "WAITING" : clock(left);
  const float z = soon ? 21.f : 17.f, w = ink.width(FN_STEN, z, s);
  const float glow = soon ? .5f + .5f * sinf(hud.t * (left < 10 ? 12.f : 5.f)) : 0;
  const vec3 c = lerp(rgb(0xd9d2c0), rgb(0xff4a36), soon ? .55f + .45f * glow : 0);
  ink.shade(xr - w - 34, y - 1, w + 38, z + 7, 8, 10, C(Ink::NIGHT, .30f));
  ink.icon(IC_MOON, xr - w - 15, y + z * .5f + 1, z, {c.x, c.y, c.z, 1}, Hud::ol(1.6f));
  ink.text(FN_STEN, z, xr, y + z * .5f + 1.5f, {c.x, c.y, c.z, 1}, s, 1, Hud::ol(2, Ink::NIGHT, 1));
  return z + 12;
}

// Something is close and out of the picture: a tooth at the edge of it, on the side where it stands.
void NightHud::arrows(const View &v, float dt) {
  const vec3 f = norm(flat(v.at - v.eye));
  const float yaw = atan2f(f.z, f.x);
  static const float A[5] = {PI, .62f * PI, -.62f * PI, .36f * PI, -.36f * PI};
  const bool look = night.hunting() && !hero.dead;
  for (int i = 0; i < 5; i++) {
    float want = 0;
    if (look) {
      const int z = zombies.nearest(hero.p, 11, yawDir(yaw + A[i]), i == 0 ? .84f : .88f);
      float x, y;
      if (z >= 0 && zombies.alive(z)) {
        const vec3 at = zombies.at(z);
        const bool seen = hud.project(at, x, y) && x > 0 && x < ink.W && y > 0 && y < ink.H;
        if (!seen) want = sat(1.25f - len(flat(at - hero.p)) / 11);
      }
    }
    near_[i] = damp(near_[i], want, want > near_[i] ? 16 : 6, dt);
    if (near_[i] < .03f) continue;
    const float a = A[i], sx = sinf(a), sy = -cosf(a), k = near_[i];
    const float R_ = ink.H * .39f, x = ink.W * .5f + sx * R_ * 1.12f, y = ink.H * .52f + sy * R_ * .92f, rot = atan2f(sx, -sy);
    const float z = 26 + 12 * k + 3 * sinf(hud.t * 11 + i);
    ink.icon(IC_CHEV, x, y, z, C(BLOOD, .35f + .6f * k), Hud::ol(2.4f), rot);
    ink.icon(IC_CHEV, x + sx * 11, y + sy * 11, z * .8f, C(BLOOD, .5f * k), Hud::ol(1.6f), rot);
  }
}

void NightHud::figures(float) {
  for (auto &q : atmosphere.pops) {
    float x, y;
    if (!hud.project(q.p + vec3{0, .5f + .7f * smooth(0, .8f, q.t), 0}, x, y)) continue;
    const float a = sat(q.t * 12) * sat((1.15f - q.t) * 4);
    ink.text(FN_STEN, q.strong ? 21.f : 17.f, x, y, C(q.strong ? 0xffb02a : 0xf0ead8, a), q.s, 0, Hud::ol(2, Ink::NIGHT, 1));
  }
}

void NightHud::ring(float dt) {
  holdA = damp(holdA, night.hold > .02f && !night.on() ? 1.f : 0.f, 14, dt);
  if (holdA < .03f) return;
  Ink::Dim d(ink, holdA);
  const float X = ink.W * .5f, Y = ink.H * .60f, k = sat(night.hold);
  ink.disc(X, Y, 39, C(0x0b0a0e, .78f));
  ink.ring(X, Y, 33, 6, C(0x38323e));
  ink.arc(X, Y, 33, 6, -PI / 2, -PI / 2 + TAU * std::max(.002f, k), C(BLOOD));
  ink.icon(IC_MOON, X, Y, 28 + 8 * k, C(k > .6f ? 0xff6a50 : 0xf0e8cc));
  ink.text(FN_STEN, 21, X, Y + 60, C(0xf7f0de), "START ZOMBIE TIME", 0, Hud::ol(2.6f, Ink::NIGHT, 1));
}

// What the night has brought, on the right where nothing else is. It goes away by itself.
void NightHud::card() {
  if (night.card <= 0) return;
  const float a = smooth(0, .4f, night.card) * smooth(Night::CARD, Night::CARD - .5f, night.card);
  if (a < .01f || missions.talking()) return;
  Ink::Dim d(ink, a);
  const bool lost = night.lost;
  const std::string opened = [] {
    std::string o;
    for (int k = night.rankWas + 1; k <= progress.rank; k++) {
      const std::string s = Progress::opens(k);
      if (!s.empty()) o += (o.empty() ? "" : ", ") + s;
    }
    return o;
  }();
  const float w = 344, x = ink.W - w - 26 + 60 * (1 - smooth(0, .5f, night.card)), y = std::max(176.f, hud.cornerY + 14);
  auto news = opened.empty() ? std::vector<std::string>() : ink.wrap(FN_BODY, 16, opened, w - 44);
  const float h = 306 + (news.empty() ? 0 : 26 + news.size() * 19.f);
  ink.plate(x, y, w, h, .90f, 10);
  hud.take(x, y, w, h);
  ink.text(FN_STEN, 30, x + 20, y + 30, C(lost ? 0xe5463a : 0xffd27a), lost ? "THE NIGHT TOOK YOU" : fmt("NIGHT %d IS OVER", night.nights));
  const char *say = lost ? W_LOST[progress.lost % W_LOST_N] : W_WON[night.nights % W_WON_N];
  ink.fit(FN_BODY, 16, x + 20, y + 56, C(Ink::PAPER, .8f), say, w - 40);
  ink.checkRow(x + 18, y + 72, w - 36, 3.2f, .7f);
  const std::pair<const char *, std::string> row[] = {{"Laid to rest", fmt("%d", night.kills)},
                                                      {"By the head", fmt("%d", night.heads)},
                                                      {"Best streak", fmt("%d", night.best)},
                                                      {"Money", "$" + commas(night.cash)}};
  for (int i = 0; i < 4; i++) {
    const float in = smooth(.35f + .22f * i, .6f + .22f * i, night.card), yy = y + 100 + i * 31;
    Ink::Dim q(ink, in);
    ink.text(FN_BODY, 18, x + 20, yy, C(Ink::PAPER), row[i].first);
    ink.text(FN_STEN, 23, x + w - 20, yy, C(0xffffff), row[i].second, 1);
  }
  // the bar fills from where he was
  const float yy = y + 236, grow = smooth(1.3f, 3.0f, night.card);
  const int before = std::max(0, progress.xp - night.xp), at = (int)lerp((float)before, (float)progress.xp, grow);
  int rk = 0;
  while (rk < Progress::RANK_MAX && at >= Progress::need(rk + 1)) rk++;
  const float share = rk >= Progress::RANK_MAX ? 1.f : sat((float)(at - Progress::need(rk)) / (Progress::need(rk + 1) - Progress::need(rk)));
  ink.text(FN_STEN, 19, x + 20, yy, C(BILE), fmt("RANK %d", rk));
  ink.fit(FN_BODY, 15, x + 100, yy, C(Ink::PAPER, .8f), Progress::title(rk), w - 200);
  ink.text(FN_STEN, 19, x + w - 20, yy, C(0xffffff), fmt("+%d", night.xp), 1);
  ink.box(x + 20, yy + 17, w - 40, 13, 6.5f, C(0x211f27));
  ink.box(x + 20, yy + 17, std::max(13.f, (w - 40) * share), 13, 6.5f, C(rk > night.rankWas ? 0xffb02a : BILE));
  if (rk < Progress::RANK_MAX) ink.text(FN_BODY, 14, x + w - 20, yy + 43, C(Ink::PAPER, .65f), fmt("%d to the next", Progress::need(rk + 1) - at), 1);
  if (!news.empty()) {
    Ink::Dim q(ink, smooth(2.6f, 3.1f, night.card));
    ink.text(FN_CAPS, 14, x + 20, yy + 68, C(0xffb02a), "NEW AT THE DEPOT");
    for (size_t i = 0; i < news.size(); i++) ink.text(FN_BODY, 16, x + 20, yy + 90 + i * 19, C(0xffffff), news[i]);
  }
}

void NightHud::paint(const Snap &, const View &v, float dt) {
  if (hud.sceneA > .5f) return;
  Ink::Dim d(ink, (hero.dead || hero.busted ? sat(1 - hero.deadT * 2.5f) : 1.f) * (1 - hud.helpA));
  figures(dt);
  arrows(v, dt);
  ring(dt);
  card();
}
