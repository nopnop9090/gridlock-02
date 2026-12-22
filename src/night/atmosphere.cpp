// GRIDLOCK '02 - see atmosphere.h
#include "night/atmosphere.h"

#include <algorithm>
#include <cmath>

#include "ai/streets.h"
#include "audio/audio.h"
#include "game/snapshot.h"
#include "map/layout.h"
#include "night/night.h"
#include "night/progress.h"
#include "night/words.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "places/beacons.h"
#include "render/fx.h"
#include "render/paint.h"
#include "render/renderer.h"
#include "render/view.h"
#include "replay/replay.h"
#include "replay/replay_edit.h"
#include "ui/dash.h"
#include "world/world.h"

// ---- painted once ---------------------------------------------------------------
void paintNight() {
  tName = gAtlas.add(512, 128, [](Paint &p) {
    p.all(0x000000);
    p.text("THE BIJAN", F_IMPACT, 104, 256, 62, 0xffffff, 492);
  });
  R.nameInAtlas = tName;
  auto spray = [](Paint &p, const char *s, float z, float y, unsigned c, float rot = 0) {
    for (int i = 0; i < 7; i++) p.text(s, F_BRUSH, z, p.w * .5f + (i % 3 - 1) * 1.6f, y + (i / 3 - 1) * 1.6f, c, p.w * .94f, 0, c, 3.5f, rot);
  };
  auto drip = [](Paint &p, unsigned c, uint64_t seed, int n, float y) {
    Rng q(seed);
    for (int i = 0; i < n; i++) {
      const float x = p.w * q.r(.1f, .9f), l = q.r(.06f, .30f) * p.h, w = q.r(1.6f, 3.6f);
      p.fill(c, x, y - l, w, l);
      p.disc(c, x + w * .5f, y - l, w * .8f);
    }
  };
  tWords[0] = gAtlas.add(384, 144, [&](Paint &p) {
    drip(p, 0xa8160f, 3, 9, 62);
    p.text("THE BIJAN", F_MARK, 82, 192, 88, 0xb81a10, 366, 0, 0xb81a10, 6, .04f);
  });
  tWords[1] = gAtlas.add(384, 144, [&](Paint &p) {
    p.text("THE BIJAN", F_MARK, 76, 192, 74, 0x17171a, 366, 0, 0x17171a, 5, -.03f);
    for (int i = 0; i < 4; i++) p.line(0xc8241a, 14 + i * 6.f, 44 + i * 15.f, 366 - i * 9.f, 96 - i * 9.f, 9);
  });
  tWords[2] = gAtlas.add(384, 112, [&](Paint &p) { p.text("DO NOT SAY IT", F_MARK, 58, 192, 56, 0xf0ece0, 370, 0, 0xf0ece0, 4, .02f); });
  tWords[3] = gAtlas.add(384, 176, [&](Paint &p) {
    drip(p, 0x141416, 8, 7, 46);
    p.text("IT IS CLOSER", F_MARK, 62, 192, 126, 0x141416, 366, 0, 0x141416, 5);
    p.text("THAN YESTERDAY", F_MARK, 52, 192, 62, 0x141416, 366, 0, 0x141416, 5);
  });
  tWords[4] = gAtlas.add(320, 192, [&](Paint &p) {
    drip(p, 0xb81a10, 21, 8, 60);
    p.text("DON'T", F_MARK, 84, 160, 140, 0xb81a10, 300, 0, 0xb81a10, 6);
    p.text("LOOK UP", F_MARK, 74, 160, 66, 0xb81a10, 300, 0, 0xb81a10, 6);
  });
  tWords[5] = gAtlas.add(192, 256, [](Paint &p) {  // a photocopied sheet
    p.all(0xe9e4d2);
    p.text("HAVE YOU", F_IMPACT, 40, 96, 224, 0x161616, 170);
    p.text("SEEN IT?", F_IMPACT, 46, 96, 184, 0x161616, 170);
    p.fill(0x161616, 26, 74, 140, 84);
    for (int i = 0; i < 26; i++) p.disc(i & 1 ? 0x2a2a2a : 0x0b0b0b, 96 + 34 * cosf(i * 2.4f) * i / 26, 116 + 26 * sinf(i * 2.4f) * i / 26, 20 - i * .6f);
    p.text("NO?  GOOD.", F_HELV, 24, 96, 52, 0x161616, 170);
    p.text("KEEP IT THAT WAY", F_HELV, 15, 96, 28, 0x161616, 170);
    p.text("DO NOT CALL THIS NUMBER", F_HELV, 10, 96, 12, 0x161616, 170);
  });
  tWords[6] = gAtlas.add(224, 224, [](Paint &p) {  // somebody has tried to draw it, again and again
    Rng q(5);
    vec2 a{112, 112};
    for (int i = 1; i < 230; i++) {
      const float u = i / 230.f, th = i * .31f, rr = 8 + 86 * u + q.r(-7, 7);
      const vec2 b{112 + cosf(th) * rr, 112 + sinf(th) * rr * .82f};
      p.line(i % 9 ? 0x101012 : 0x8a130d, a.x, a.y, b.x, b.y, q.r(1.5f, 5));
      a = b;
    }
  });
  tWords[7] = gAtlas.add(320, 112, [&](Paint &p) { p.text("IT TURNED", F_MARK, 70, 160, 56, 0x9fb82a, 304, 0, 0x9fb82a, 5, -.03f); });
  tClinic = gAtlas.add(512, 112, [](Paint &p) {
    p.all(0x0d4a34);
    p.frame(0xe8f4ea, 5, 4);
    p.fill(0x5fe39a, 36, 44, 56, 22);
    p.fill(0x5fe39a, 53, 27, 22, 56);
    p.text("STREET CLINIC", F_FUTURA, 52, 300, 68, 0xf2fbf4, 380);
    p.text("WALK IN  *  LIMP IN  *  NO QUESTIONS", F_HELV, 18, 300, 26, 0x9fe8bd, 380);
  });
  tClosed = gAtlas.add(384, 192, [](Paint &p) {
    p.all(0x8c8f92);
    for (int i = 0; i < 12; i++) p.fill(i & 1 ? 0x7d8083 : 0x989b9e, 0, i * 16.f, 384, 16);
    p.text("CLOSED.", F_MARK, 70, 192, 148, 0xb81a10, 350, 0, 0xb81a10, 4);
    p.text("GO HOME.", F_MARK, 44, 192, 92, 0xb81a10, 350, 0, 0xb81a10, 3);
    p.text("LOCK THE DOOR.", F_MARK, 44, 192, 42, 0xb81a10, 350, 0, 0xb81a10, 3);
  });
  struct Name {
    const char *a, *b;
    unsigned bg, fg;
  };
  static const Name D[8] = {{"SAL'S SURPLUS", "FELL OFF AN ARMY", 0x3d4a2c, 0xe8dfb8},     {"BRONKOWSKI ARMY & NAVY", "SINCE KOREA", 0x23324a, 0xf0e6c8},
                            {"MOTOR POOL 14", "OFFICIALLY EMPTY", 0x1d2f55, 0xe9edf4},     {"PIER 86 STORES", "CONTAINER 7. KNOCK TWICE.", 0x5a2a20, 0xf2e2c4},
                            {"THE BRIDGE ARSENAL", "TOLL PAYERS WELCOME", 0x33363a, 0xffc531}, {"EAST SIDE GUN & BAGEL", "EVERYTHING ON IT", 0x6a1c1c, 0xf6eeda},
                            {"PALISADE PAWN", "NO REFUNDS. NO RETURNS.", 0x39244f, 0xf0dcff}, {"TURTLE BAY LOCKSMITH", "AND SO ON", 0x1f4040, 0xe6f4ea}};
  for (int i = 0; i < 8; i++)
    tDepot[i] = gAtlas.add(512, 112, [&](Paint &p) {
      p.all(D[i].bg);
      p.frame(D[i].fg, 5, 4);
      p.text(D[i].a, F_IMPACT, 54, 256, 68, D[i].fg, 474);
      p.text(D[i].b, F_HELV, 20, 256, 25, 0xe0b84a, 470);
    });
}

void Atmosphere::init() {
  static const float shape[8] = {144 / 384.f, 144 / 384.f, 112 / 384.f, 176 / 384.f, 192 / 320.f, 256 / 192.f, 1, 112 / 320.f};
  for (int i = 0; i < 8; i++) {
    Mesh m;
    MB b(&m);
    const float w = .5f, h = shape[i] * .5f;
    b.st = S(0xffffff, M_SIGN, .8f, .02f, i == 5 ? 1.f : 0.f);
    b.quadUV({0, -h, w}, {0, -h, -w}, {0, h, -w}, {0, h, w}, tWords[i]);
    art[i].upload(m);
  }
}

// ---- where it is ----------------------------------------------------------------
void Atmosphere::choose(bool first) {  // most of the time at the end of one of the streets, so that it can be seen between the houses
  const float look = atan2f(hero.look.z, hero.look.x), k = floorf(look / (PI / 2) + .5f) * (PI / 2);
  toBearing = pinned >= 0 ? pinned * PI / 180 : k + (first ? 0.f : (r.i(3) + 1) * PI / 2) + r.r(-.10f, .10f);
  if (first || wideNow < .01f) bearing = toBearing;
}

void Atmosphere::start() {
  away = 5;
  stare = wideNow = 0;
  cutT = 24;
  choose(true);
}

void Atmosphere::stop() {
  away = stare = wideNow = 0;
  tearT = 0;
  gEnv.dark = gEnv.dread = gEnv.glitch = gEnv.crawl = gEnv.wide = 0;
}

void Atmosphere::tear(float k, float seconds) {
  if (k < tearK * (tearT > 0)) return;
  tearK = k;
  tearT = tearD = seconds;
  if (k > .3f) snd.play(SX_STATIC, .35f + .5f * k, 0, r.r(.9f, 1.15f));
}

void Atmosphere::sky(float dt) {
  if (night.dark < .55f || !night.on()) {
    wideNow = damp(wideNow, 0, 2, dt);
    stare = 0;
  } else {
    away -= dt;
    wideNow = damp(wideNow, away > 0 ? 0.f : 1.f, away > 0 ? 9.f : .45f, dt);
    if (pinned >= 0) toBearing = pinned * PI / 180;
    bearing += wrapPi(toBearing - bearing) * (1 - expf(-.25f * dt));
  }
  if (wideNow < .004f) {
    gEnv.wide = 0;
    return;
  }
  // nearer: larger, higher over the roofs, slower
  const float far_ = lerp(2700, 1200, night.dread), up = lerp(.40f, .60f, night.dread) + .02f * sinf(gTime * .11f), a = bearing + .03f * sinf(gTime * .07f);
  gEnv.it = hero.p + vec3{cosf(a) * cosf(up), sinf(up), sinf(a) * cosf(up)} * far_;
  gEnv.wide = far_ * lerp(.20f, .40f, night.dread) * smooth(0, 1, wideNow);
  // nobody looks at it for long
  if ((tick_ -= dt) < 0) {
    tick_ = .1f;
    const vec3 eye = hero.p + vec3{0, 1.7f, 0}, d = norm(gEnv.it - eye);
    const bool seen_ = wideNow > .5f && dot(d, norm(hero.look)) > cosf(.30f + .10f * night.dread) && W.sight(eye, d, 700) > 690;
    stare = seen_ ? stare + .1f : std::max(0.f, stare - .25f);
  }
  if (stare > 4.2f && pinned < 0) {
    stare = 0;
    tear(1, .75f);
    snd.play(SX_WHISPER, 1);
    away = r.r(12, 28);
    wideNow = 0;
    choose(false);
  }
}

// ---- small things on ordinary days ------------------------------------------------
void Atmosphere::hints(float dt) {
  if (night.on()) {
    if ((cutT -= dt) < 0) {
      cutT = r.r(26, 48);
      if (gDash.line.empty()) {
        snd.play(SX_STATIC, .4f);
        gDash.talk("RADIO", W_RADIO_NIGHT[r.i(W_RADIO_NIGHT_N)], 4.6f);
      }
    }
    return;
  }
  if (night.phase != NP_DAY) return;
  crawl = std::max(0.f, crawl - dt * .15f);
  if ((hintT -= dt) > 0 || hero.dead) return;
  hintT = r.r(150, 330) / (1 + .22f * std::min(night.nights, 8));  // it is thought of more after each night
  switch (r.i(night.nights ? 5 : 3)) {
    case 0:
    case 1:  // somebody passes on what somebody has heard
      for (int k = 0; k < 60; k++) {
        auto &n = life.npc[r.i(NPC_N)];
        if (!Life::up(n) || Life::upset(n) || n.puppet || len(n.p - hero.p) > 14) continue;
        life.speak(n, L_RUMOUR);
        break;
      }
      break;
    case 2:  // a video board loses its place
      crawl = .5f;
      break;
    case 3:
      if (missionsQuiet()) {
        snd.play(SX_PAGER, .5f);
        gDash.talk("", W_PAGER[r.i(W_PAGER_N)], 3.2f);
      }
      break;
    default:  // the picture blinks
      tear(.16f, .12f);
  }
}

bool Atmosphere::missionsQuiet() { return gDash.line.empty() && gDash.task.empty(); }

// ---- words on the walls -------------------------------------------------------------
void Atmosphere::walls() {
  static constexpr float C = 38;
  static const int NX = (int)((MAP_X1 - MAP_X0) / C) + 1, NZ = (int)((MAP_Z1 - MAP_Z0) / C) + 1;
  if (looked.empty()) looked.assign((size_t)NX * NZ, 0);
  static int turn = 0;
  const int cx = (int)((hero.p.x - MAP_X0) / C), cz = (int)((hero.p.z - MAP_Z0) / C);
  for (int n = 0; n < 2; n++) {  // two cells of the 7 x 7 around him in each tick
    turn = (turn + 1) % 49;
    const int a = cx + turn % 7 - 3, b = cz + turn / 7 - 3;
    if (a < 0 || b < 0 || a >= NX || b >= NZ || looked[(size_t)b * NX + a]) continue;
    const vec3 mid{MAP_X0 + (a + .5f) * C, hero.p.y, MAP_Z0 + (b + .5f) * C};
    if (!tileReady(mid)) continue;
    looked[(size_t)b * NX + a] = 1;
    Rng q((uint64_t)(b * NX + a) * 7919 + 13);
    int left = 1 + q.i(6), link = -1;
    life.net.near(mid, C * .5f, [&](int i) {
      const auto &l = life.net.link[i];
      if ((l.kind == WalkNet::SIDE || l.kind == WalkNet::TOWN) && l.len > 8 && left-- >= 0) link = i;
    });
    if (link < 0) continue;
    const auto &l = life.net.link[link];
    for (int t = 0; t < 5; t++) {
      const vec3 o = l.p + l.d * clampf(dot(mid - l.p, l.d) + q.r(-C, C) * .5f, 3, l.len - 3);
      Tag g;
      g.art = q.i(8);
      static const float SIZE[8] = {3.4f, 3.2f, 2.8f, 3.2f, 2.2f, .56f, 1.5f, 2.4f};
      g.size = SIZE[g.art] * q.r(.8f, 1.15f);
      g.need = q.f();
      const vec3 dir = WalkNet::side(l.d) * (q.chance(.5f) ? 1.f : -1.f);
      const float y = o.y + (g.art == 5 ? 1.5f : q.r(1.3f, 1.8f)), w = g.size * .46f;
      float d[5];
      int sol = -1;
      const vec3 base{o.x, y, o.z};
      bool flat_ = true;
      for (int i = 0; i < 5 && flat_; i++) {
        int s = -1;
        d[i] = W.ray(base + l.d * (i == 1 ? w : i == 2 ? -w : 0.f) + vec3{0, i == 3 ? .55f : i == 4 ? -.6f : 0.f, 0}, dir, 7, true, &s);
        flat_ = d[i] < 6.9f && s >= 0 && W.sol[s].prop < 0 && fabsf(d[i] - d[0]) < .02f;
        if (!i) sol = s;
      }
      if (!flat_ || d[0] < .5f || sol < 0) continue;
      g.p = base + dir * (d[0] - .035f);
      g.yaw = atan2f(-dir.z, -dir.x);
      g.cell = b * NX + a;
      tags.push_back(g);
      break;
    }
  }
}

// ---- one tick ---------------------------------------------------------------------
void Atmosphere::step(float dt) {
  sky(dt);
  hints(dt);
  walls();
  tearT = std::max(0.f, tearT - dt);
  gEnv.dark = night.dark;
  gEnv.dread = night.dread;
  gEnv.glitch = std::max(tearT > 0 ? tearK * smooth(0, .35f, tearT / tearD) : 0.f, stare > 1.6f ? .10f * smooth(1.6f, 4.2f, stare) : 0.f);
  gEnv.crawl = std::max(night.dark * (.42f + .5f * night.dread), crawl);
  for (auto &p : pops) {
    p.t += dt;
    p.p.y += dt * .55f;
  }
  while (!pops.empty() && pops.front().t > 1.25f) pops.pop_front();
}

void Atmosphere::pop(vec3 p, const std::string &s, bool strong) {
  if (pops.size() > 14) pops.pop_front();
  pops.push_back({p + vec3{0, .9f, 0}, s, 0, strong});
}

void Atmosphere::draw(MB &, const Snap &s, const View &v) {
  const float share = std::max(gEnv.dark, sat(.10f + .11f * night.nights));
  for (auto &g : tags)
    if (g.need < share && len2(g.p - v.eye) < 90 * 90) R.inst(&art[g.art], mTrans(g.p) * mYaw(g.yaw) * mScale(g.size));
  const bool rp = replay.on;
  R.ill = rp || hero.dead ? 0 : sat(progress.infection * 1.15f);
  const float low = rp || hero.dead ? 0 : smooth(.30f, .08f, hero.hp), beat = fmodf(s.t * (1.25f + .5f * low), 1.f);
  R.beat = low * (.35f + .65f * (expf(-beat * 9) + .7f * expf(-fabsf(beat - .22f) * 16)));
}
