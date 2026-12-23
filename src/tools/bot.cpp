// GRIDLOCK '02 - see bot.h
#include "tools/bot.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "game/game.h"
#include "game/snapshot.h"
#include "night/clinics.h"
#include "night/depots.h"
#include "night/night.h"
#include "night/progress.h"
#include "platform/system.h"
#include "player/mode_cam.h"
#include "player/player.h"
#include "player/player_step.h"
#include "tools/script.h"
#include "ui/front.h"
#include "vehicles/garage.h"
#include "weapons/arsenal.h"
#include "world/world.h"
#include "zombies/horde.h"
#include "zombies/zombies.h"

namespace {
enum Style { FIGHT, STILL, CLUB, RUN };

struct Bot {
  std::function<void(bool)> step;
  Rng r{4242};
  Style style = FIGHT;
  // ---- what he is at ----
  int foe = -1, foeId = 0;
  float seenT = 0, thinkT = 0, throwT = 0, armT = 0, stuckT = 0, bolt = 0;
  vec3 err, go, was;
  // ---- what it has brought ----
  float least = 1, hurt = 0, secs = 0, worst = 0;
  int hits = 0, vain = 0, shots = 0, thrown = 0, kits = 0, most = 0;
  bool lived = true;
  int rounds[WP_N] = {};

  void begin() {
    least = hero.hp;
    hurt = secs = worst = 0;
    hits = vain = shots = thrown = kits = most = 0;
    lived = true;
    foe = -1;
    seenT = thinkT = throwT = armT = stuckT = bolt = 0;
    was = hero.p;
    for (int i = 0; i < WP_N; i++) rounds[i] = arsenal.rounds(i);
  }

  static float room(vec3 p, vec3 d, float most_) { return std::min(W.ray(p + vec3{0, .7f, 0}, d, most_), W.ray(p + vec3{0, 1.3f, 0}, d, most_)); }

  // Where to put the feet: away from the many, along what is open, a little around them rather than straight back.
  vec3 wayOut(float &danger) const {
    danger = 0;
    vec3 best;
    float most_ = -1e9f;
    for (int k = 0; k < 16; k++) {
      const vec3 d = yawDir(k * TAU / 16);
      const float open = room(hero.p, d, 45);
      float s = std::min(open, 12.f) * .55f + .11f * open + (bolt > 0 ? 5.f : 2.f) * dot(d, go);
      if (open < 2.5f) s -= 9;
      const vec3 there = hero.p + d * std::min(open, 7.f);
      if (W.ground(there.x, there.z, hero.p.y + 1).y < hero.p.y - 2) s -= 12;  // not into the river
      for (const Zom &z : horde.z) {
        if (!z.walks() || z.st == ZS_DOWN) continue;
        const vec3 e = flat(z.p - hero.p);
        const float l = len(e);
        if (l > 24) continue;
        s -= 26.f / (2 + l) * (.25f + std::max(-.2f, dot(d, e / std::max(l, .1f)))) + 5.f / (1.2f + len(flat(z.p - there)));
      }
      if (s > most_) most_ = s, best = d;
    }
    for (const Zom &z : horde.z)
      if (z.walks() && z.st != ZS_DOWN) danger += 1 / (1 + dot(z.p - hero.p, z.p - hero.p) * .06f);
    return best;
  }

  // What he would reach for now: something that suits the distance and the number, and has something in it.
  int weapon(float d, int many) const {
    int best = WP_FISTS;
    float top = -1;
    for (int w = 0; w < WP_N; w++) {
      if (!hero.has[w] || isThrown(w)) continue;
      if (style == CLUB && !isMelee(w)) continue;
      const WeaponSpec &q = WEAPON[w];
      const int n = arsenal.rounds(w);
      if (!isMelee(w) && n <= 0) continue;
      if (w == WP_CHAINSAW && n <= 0) continue;
      float s = arsenal.damage(w) * q.pellets / std::max(.05f, q.shot == WS_FLAME || q.shot == WS_ARC || w == WP_CHAINSAW ? 1.f : arsenal.rate(w));
      s = std::min(s, 9.f) * (q.pierce > 0 ? 1.15f : 1.f);
      if (isMelee(w)) s *= d < 3.2f && many <= 2 ? 1.3f : .12f;
      else if (d > q.range * .7f) s *= .1f;
      if (w == WP_ROCKET || w == WP_LAUNCHER) s = d < 8 ? 0 : many >= 4 ? 8 : .8f;
      if (!isMelee(w)) s *= .55f + .45f * std::min(1.f, n / (float)std::max(1, 2 * arsenal.magSize(w)));
      if (w == hero.weapon) s *= 1.25f;  // changing costs time as well
      if (s > top) top = s, best = w;
    }
    return best;
  }

  void press(Key k, bool d) {
    Input &in = game.in;
    if (d && !in.down[k]) in.hit[k] = true;
    in.down[k] = d;
  }
  void tap(Key k) {
    game.in.down[k] = false;
    press(k, true);
  }

  void play(float dt) {  // one sixtieth of a second of it
    Input &in = game.in;
    if (game.mode == Game::REPLAY || game.mode == Game::PAUSE) return;
    secs += dt;
    if (style == STILL || hero.dead) {
      for (bool &d : in.down) d = false;
      return;
    }
    const float k = Front::gainOf(front.gain) * (player.aimW > .5f ? .6f : 1);
    // ---- who
    thinkT -= dt;
    armT -= dt;
    throwT -= dt;
    float near_ = 1e9f;
    int many = 0;
    for (const Zom &z : horde.z) {
      if (!z.walks() || z.st == ZS_DOWN) continue;
      const float d = len(z.p - hero.p);
      near_ = std::min(near_, d);
      many += d < 11;
    }
    most = std::max(most, horde.alive);
    const bool gone = foe < 0 || !horde.z[foe].walks() || horde.z[foe].id != foeId;
    if (gone || thinkT < 0) {
      const vec3 eye = hero.p + vec3{0, 1.5f, 0};
      int o = -1;
      float best = 1e9f;
      for (int i = 0; i < Horde::ALL; i++) {
        const Zom &z = horde.z[i];
        if (!z.walks() || z.st == ZS_RISE) continue;
        const vec3 c = zombies.at(i), e = c - eye;
        const float d = len(e);
        if (d > 45) continue;
        if (i == foe && vain > 5 + WEAPON[hero.weapon].automatic * 12) continue;  // there must be something in between
        float s = d * (z.st == ZS_DOWN ? 1.8f : z.kind == ZK_RUNNER || z.kind == ZK_SKATER ? .6f : z.kind == ZK_SCREAMER ? .7f : z.kind == ZK_BRUTE ? 1.3f : 1.f);
        s *= 1.35f - .35f * dot(e / std::max(d, .1f), hero.look);  // what he sees rather than what is behind him
        if (i == foe) s *= .75f;
        if (s < best && W.ray(eye, e / std::max(d, .1f), d) > d - .6f) best = s, o = i;
      }
      if (o != foe || gone) seenT = r.r(.16f, .34f);  // a moment until the hand follows
      if (o != foe) vain = 0;
      foe = o;
      foeId = o >= 0 ? horde.z[o].id : 0;
      thinkT = r.r(.25f, .5f);
      err = r.dir() * r.r(.0f, .24f);
    }
    seenT -= dt;
    const vec3 eye = hero.p + vec3{0, 1.5f, 0};
    const float d = foe >= 0 ? len(zombies.at(foe) - eye) : 1e9f;
    // ---- too many, too near: he turns round and runs until there is room again
    int close = 0;
    for (const Zom &z : horde.z) close += z.walks() && z.st != ZS_DOWN && z.st != ZS_RISE && len(z.p - hero.p) < 5;
    bolt -= dt;
    if (bolt < -1.5f && (close >= 3 || (close >= 1 && hero.hp < .35f) || (close && isGun(hero.weapon) && player.reloadT >= 0))) bolt = r.r(2.2f, 4.f);
    if (bolt > 0 && near_ > 14) bolt = 0;
    const bool away = bolt > 0 || (style == RUN && near_ < 30);
    // ---- with what
    const bool busy = progress.use >= 0;
    if (armT < 0 && !busy && player.cock <= 0 && player.tossT < 0) {
      armT = .5f;
      const int w = foe >= 0 ? weapon(d, many) : hero.weapon;
      if (w != hero.weapon && (player.reloadT < 0 || near_ < 3)) {
        tap((Key)(K_1 + WEAPON[w].cls));  // the key of the class, again until it is the right one
        armT = .12f;
      }
    }
    const int w = hero.weapon;
    // ---- the eyes
    bool on = false;
    vec3 want;
    if (foe >= 0 && seenT < 0 && !away) {
      const Zom &z = horde.z[foe];
      vec3 at = zombies.at(foe) + vec3{0, z.kind == ZK_RIOT || z.legless() ? 0.f : .16f, 0} + z.v * (d / 90.f) + err * std::min(1.6f, .35f + d * .05f);
      if (w == WP_FLAMER) at.y -= .1f;
      const vec3 e = at - player.camEye;
      want = norm(e);
      if (isMelee(w)) want = norm(flat(at - hero.p));
      const float dy = wrapPi(atan2f(want.z, want.x) - mcam.yaw), dp = -asinf(clampf(want.y, -1, 1)) - mcam.pitch;
      const float turn = 6.5f * dt, a = clampf(dy * std::min(1.f, 11 * dt), -turn, turn), b = clampf(dp * std::min(1.f, 11 * dt), -turn, turn);
      in.mx += a / (.0032f * k);
      in.my += b / (.0028f * k);
      const float off = sqrtf(dy * dy * std::max(.2f, 1 - want.y * want.y) + dp * dp);
      on = off < std::max(.012f, .28f / std::max(1.f, d)) || (w == WP_FLAMER && off < .2f);
    } else if ((away || foe < 0) && len(go) > .5f) {
      const float dy = wrapPi(atan2f(go.z, go.x) - mcam.yaw);
      in.mx += clampf(dy * 7 * dt, -5.f * dt, 5.f * dt) / (.0032f * k);
    }
    // ---- the feet
    float danger = 0;
    if (((int)(secs / dt) % 12) == 0) {
      go = wayOut(danger);
      worst = std::max(worst, danger);
      if (near_ > 9)
        for (const ZomPick &q : horde.pick)  // what lies about, as long as nobody stands on it
          if (q.on && len(flat(q.p - hero.p)) < 9 && fabsf(q.p.y - hero.p.y) < 1) {
            const vec3 e = norm(flat(q.p - hero.p));
            if (room(hero.p, e, 9) > len(flat(q.p - hero.p)) - .3f) go = e;
          }
    }
    const bool gun = isGun(w), empty = gun && hero.mag[w] <= 0;
    const float shy = style == RUN ? 30.f : isMelee(w) ? (many > 2 ? 3.f : 0.f) : gun && WEAPON[w].range < 45 ? 5.5f : 8.f;
    vec3 walk;
    if (away)
      walk = go;
    else if (isMelee(w) && foe >= 0 && many <= 2 && d < 8 && style != RUN && hero.hp > .3f)
      walk = d > WEAPON[w].reach * .85f ? norm(flat(horde.z[foe].p - hero.p)) : vec3{};
    else if (near_ < shy || busy || empty || (near_ < 14 && hero.hp < .4f))
      walk = go;
    else if (near_ > 16)
      walk = go * .99f;
    const vec3 F = yawDir(mcam.yaw), Rt{-F.z, 0, F.x};
    const bool any = len(walk) > .3f;
    press(K_UP, any && dot(walk, F) > .35f);
    press(K_DOWN, any && dot(walk, F) < -.35f);
    press(K_RIGHT, any && dot(walk, Rt) > .35f);
    press(K_LEFT, any && dot(walk, Rt) < -.35f);
    const bool flee = any && (away || near_ < 2.6f || (hero.hp < .35f && near_ < 9)) && hero.stamina > .05f && !(gun && on && near_ > 1.7f);
    press(K_MANUAL, flee);
    if (any && len(flat(hero.p - was)) < .012f) stuckT += dt;
    else stuckT = std::max(0.f, stuckT - dt);
    was = hero.p;
    press(K_OLLIE, false);
    if (stuckT > .5f) tap(K_OLLIE), stuckT = 0;
    // ---- the hands
    press(K_ACT, false);
    if (horde.holders && ((int)(secs / dt) % 9) == 0) tap(K_ACT);
    press(K_HORN, false);
    if (progress.medkits > 0 && !busy && near_ > 3.5f && (hero.hp < std::min(.42f, progress.cap() - .15f) || (progress.infection > .45f && near_ > 8))) tap(K_HORN);
    press(K_RESET, false);
    if (gun && player.reloadT < 0 && hero.ammo[w] > 0 && (empty || (near_ > 12 && hero.mag[w] < arsenal.magSize(w) * .45f))) tap(K_RESET);
    // something to throw, when there is a crowd of them
    const bool bomb = (hero.has[WP_GRENADE] && hero.ammo[WP_GRENADE] > 0) || (hero.has[WP_MOLOTOV] && hero.ammo[WP_MOLOTOV] > 0);
    if (in.down[K_THROW]) {
      if (throwT < 0) press(K_THROW, false), throwT = r.r(2.5f, 5);
    } else if (bomb && style == FIGHT && throwT < 0 && foe >= 0 && d > 8 && d < 24 && on) {
      int round = 0;
      for (const Zom &z : horde.z) round += z.walks() && len(z.p - horde.z[foe].p) < 4.2f;
      if (round >= 4) press(K_THROW, true), throwT = .45f, thrown++;
    }
    const bool fire = !busy && !away && !in.down[K_THROW] && foe >= 0 && on && (isMelee(w) ? d < WEAPON[w].reach + .55f : d < std::min(w == WP_HUNTING ? 45.f : 27.f, WEAPON[w].range * .8f) && !(d < 6 && (w == WP_ROCKET || w == WP_LAUNCHER)));
    press(K_AIM, gun && foe >= 0 && !away && !flee && !busy);
    if (WEAPON[w].automatic)
      press(K_FIRE, fire || (w == WP_MINIGUN && foe >= 0 && !busy && near_ < 24 && !away));  // that one is not let go of
    else if (fire && !in.down[K_FIRE] && player.fireT < .02f && r.chance(.45f))
      press(K_FIRE, true);
    else
      press(K_FIRE, false);
  }

  void look(float hpWas, float armorWas) {
    hurt += std::max(0.f, hpWas - hero.hp) + std::max(0.f, armorWas - hero.armor);
    if (!hero.dead) least = std::min(least, hero.hp);
    else least = 0, lived = false;
    if (player.hitT < 1 / 70.f && !isMelee(hero.weapon)) hits++, vain = 0;
    for (int i = 0; i < WP_N; i++) {
      const int n = arsenal.rounds(i);
      if (n < rounds[i] && !hero.dead) shots += rounds[i] - n, vain += rounds[i] - n;
      rounds[i] = n;
    }
  }

  void run(double s, bool draw) {
    begin();
    const double from = sys::now();
    double slow = 0;
    const int nights = night.nights, lost = progress.lost;
    for (int i = 0; i < s * 60; i++) {
      const float hp = hero.hp, armor = hero.armor;
      const int had = progress.medkits;
      play(1 / 60.f);
      const double a = sys::now();
      step(draw);
      slow = std::max(slow, sys::now() - a);
      kits += progress.medkits < had;
      look(hp, armor);
      if (progress.lost > lost) lived = false;
      if (!lived || night.nights > nights) break;
    }
    ms = (sys::now() - from) * 1000 / std::max(1.f, secs * 60);
    msMost = slow * 1000;
    game.in = Input();
  }
  double ms = 0, msMost = 0;

  void tell(const char *head) const {
    std::string k;
    for (int i = 0; i < ZK_N; i++)
      if (night.byKind[i]) k += fmt("%s\"%s\":%d", k.empty() ? "" : ",", ZOMS[i].name, night.byKind[i]);
    printf("%s{\"at\":[%.0f,%.0f],\"seconds\":%.0f,\"survived\":%s,\"kills\":%d,\"heads\":%d,\"kinds\":{%s},\"hurt\":%.2f,\"least\":%.2f,\"health\":%.2f,\"infection\":%.2f,\"rounds\":%d,\"hits\":%d,\"thrown\":%d,"
           "\"kits\":%d,\"cash\":%ld,\"xp\":%d,\"rank\":%d,\"heat\":%.2f,\"most\":%d,\"ms\":%.2f,\"msMost\":%.1f}\n",
           head, hero.p.x, hero.p.z, secs, lived ? "true" : "false", night.kills, night.heads, k.c_str(), hurt, least, hero.hp, progress.infection, shots, hits, thrown, kits, night.cash, night.xp, progress.rank, night.heat,
           most, ms, msMost);
    fflush(stdout);
  }

  // ---- between the nights: what a sensible person does with the money
  std::string shop() {
    std::string got;
    auto pay = [&](long c) { return c >= 0 && hero.cash >= c ? hero.cash -= c, true : false; };
    for (int g : {0, 1, 2, 2, 2})
      while (clinics.buy(g) && g == 2) {
      }
    if (!hero.has[WP_BAT] && pay(WEAPON[WP_BAT].price)) arsenal.give(WP_BAT), got += " bat";
    if (hero.armor < .3f && hero.cash > Depots::VEST * 3 && pay(Depots::VEST)) hero.armor = 1, got += " vest";
    if (!hero.has[WP_PISTOL] && pay(WEAPON[WP_PISTOL].price)) arsenal.give(WP_PISTOL), got += " pistol";
    auto feed = [&] {  // the dearest three first
      int o[WP_N], n = 0;
      for (int w = 0; w < WP_N; w++)
        if (hero.has[w] && WEAPON[w].box) o[n++] = w;
      std::sort(o, o + n, [](int a, int b) { return WEAPON[a].price > WEAPON[b].price; });
      for (int i = 0; i < std::min(n, 3); i++)
        while (!arsenal.full(o[i]) && arsenal.rounds(o[i]) < arsenal.roundsMax(o[i]) * .8f && pay(WEAPON[o[i]].ammoPrice)) arsenal.box(o[i]);
    };
    const long before = hero.cash;
    feed();
    fed = before - hero.cash;
    for (int w = WP_N - 1; w > 0; w--) {  // then the best thing he may have
      int b = -1;
      for (int i = 1; i < WP_N; i++)
        if (!hero.has[i] && arsenal.unlocked(i) && WEAPON[i].price <= hero.cash && (b < 0 || WEAPON[i].price > WEAPON[b].price)) b = i;
      if (b < 0 || !pay(WEAPON[b].price)) break;
      arsenal.give(b);
      got += fmt(" %s", WEAPON[b].id);
      feed();
    }
    int best = 0;
    for (int i = 1; i < WP_N; i++)
      if (hero.has[i] && isGun(i) && WEAPON[i].price > WEAPON[best].price) best = i;
    for (int u : {UP_POWER, UP_MAG, UP_HANDS})
      if (const long c = arsenal.upgradePrice(best, (UpKind)u); c > 0 && c < hero.cash / 2 && pay(c)) arsenal.upgrade(best, (UpKind)u), got += "+";
    return got;
  }
  long fed = 0;
};
Bot bot;
}  // namespace

static double secsNow() { return sys::now(); }
void botCommands(std::function<void(bool)> step) {
  bot.step = std::move(step);
  using tools::Args;
  tools::command("bot", [](const Args &a) -> std::string {
    const std::string w = a.str(0);
    const double n = a.num(1, 300);
    if (w == "seed") return bot.r = Rng{(uint32_t)n}, "";
    if (w == "shop") return printf("bought:%s\n", bot.shop().c_str()), "";
    if (w == "survive" || w == "watch") {  // watch: with pictures
      const std::string s = a.str(2, "fight");
      bot.style = s == "still" ? STILL : s == "club" ? CLUB : s == "run" ? RUN : FIGHT;
      if (!night.on()) night.begin(NW_SCRIPT);
      bot.run(n, w == "watch");
      bot.tell("bot ");
      return "";
    }
    if (w == "still") {  // still s: he stands there and cannot die; how many came, how near, how fast
      const double from = secsNow();
      int most = 0, ever = horde.ids;
      float first = -1, near_ = 1e9f, touch = -1;
      for (int i = 0; i < n * 60; i++) {
        bot.step(false);
        hero.hp = 1;
        progress.infection = 0;
        most = std::max(most, horde.alive);
        if (first < 0 && horde.alive) first = i / 60.f;
        if (const int k = zombies.nearest(hero.p, 200); k >= 0) near_ = std::min(near_, len(zombies.at(k) - hero.p));
        if (touch < 0 && near_ < 2) touch = i / 60.f;
      }
      printf("still at %.0f %.1f %.0f: %d came, %d at once, the first after %.1f s, nearest %.1f m, at him after %.1f s  (%.2f ms)\n", hero.p.x, hero.p.y, hero.p.z, horde.ids - ever, most, first,
             near_, touch, (secsNow() - from) * 1000 / (n * 60));
      return fflush(stdout), "";
    }
    if (w == "map") {  // what the dead know of the way to him: # a wall, digits: tens of metres to go, ? never reached, Z one of them
      const ZomNav::Field &f = zomNav.f[zomNav.shown];
      for (int z = -28; z <= 28; z++) {
        std::string l;
        for (int x = -50; x < 50; x++) {
          const int cx = (int)floorf(hero.p.x) + x, cz = (int)floorf(hero.p.z) + z, i = cx - f.x0, k = cz - f.z0, n = ZomNav::N;
          const ZomNav::Cell &c = zomNav.cell[(size_t)(((cz % n) + n) % n) * n + ((cx % n) + n) % n];
          const float d = f.ok && i >= 0 && k >= 0 && i < n && k < n ? f.d[(size_t)k * n + i] : ZomNav::FAR;
          char q = c.x != cx || c.z != cz ? ' ' : c.wall ? '#' : d >= ZomNav::FAR ? '?' : (char)('0' + std::min(9, (int)(d / 10)));
          for (const Zom &a : horde.z)
            if (a.walks() && (int)floorf(a.p.x) == cx && (int)floorf(a.p.z) == cz) q = 'Z';
          l += !x && !z ? '@' : q;
        }
        printf("%s\n", l.c_str());
      }
      return fflush(stdout), "";
    }
    if (w == "career") {
      bot.style = FIGHT;
      for (int i = 0; i < (int)n; i++) {
        const long had = hero.cash;
        if (i) hero.cash += (long)a.num(2, 500);  // a day's work
        const std::string got = bot.shop();
        const long spent = had - hero.cash;
        for (int k = 0; k < 60 * 30 && (!night.blocked().empty() || hero.dead); k++) bot.step(false);
        if (night.on()) return "still dark";
        night.begin(NW_SCRIPT);
        bot.run(3600, false);
        bot.tell(fmt("night %d nights=%d had=%ld spent=%ld ammo=%ld buys=[%s] ", i + 1, night.nights, had, spent, bot.fed, got.c_str()).c_str());
        for (int k = 0; k < 60 * 30 && (hero.dead || night.phase != NP_DAY); k++) bot.step(false);
      }
      return "";
    }
    return "bot: survive s [fight|still|club|run], watch s, career nights, shop, seed n";
  });
  tools::report("botLived", [] { return std::string(bot.lived ? "true" : "false"); });
  tools::report("botLeast", [] { return fmt("%.2f", bot.least); });
  tools::report("botSeconds", [] { return fmt("%.0f", bot.secs); });
  tools::report("botRounds", [] { return fmt("%d", bot.shots); });
  tools::report("botMs", [] { return fmt("%.2f", bot.ms); });
}
