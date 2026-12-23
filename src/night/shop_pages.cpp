// GRIDLOCK '02 - see shop_pages.h
#include "night/shop_pages.h"

#include <algorithm>
#include <cmath>

#include "audio/audio.h"
#include "game/snapshot.h"
#include "night/clinics.h"
#include "night/depots.h"
#include "night/night.h"
#include "night/progress.h"
#include "night/stands.h"
#include "ui/front.h"
#include "ui/hud.h"
#include "ui/ink.h"
#include "ui/ink_draw.h"
#include "weapons/arsenal.h"

namespace {
vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
const unsigned STEEL = 0x34313b, DEEP = 0x211f27, MOSS = 0x35e08a;
// what the man behind the counter says about it
const char *const BLURB[] = {"", "Louisville. Rounds the corners off an argument.", "Nine millimetres of second thoughts.", "Empties itself before you have made up your mind.",
                             "Property of Engine 54. They were in a hurry.", "For vines, officially.", "Loud, thirsty, thorough. Bring fuel and an apron.",
                             "Six rounds. You will not need the sixth.", "Opens doors, and whoever is behind them.", "Twelve shells and no patience.", "Sensible. Boring. Works.",
                             "Goes through one and asks for the next.", "Burns money at three thousand a minute.", "Count to three. Out loud, if it helps.",
                             "One part beer bottle, two parts bad mood.", "For across the street.", "For across the neighbourhood. Mind the wall behind you.",
                             "Con Ed wants it back. The other one, too.", "Made from parts the power company says do not exist.", "Hangs things up. Pictures, for instance."};
static_assert(sizeof BLURB / sizeof *BLURB == WP_N, "one line for each weapon");
std::string money(long c) { return "$" + commas(c); }
}  // namespace

void ShopPages::enter(bool depot) {
  col = act = good = 0;
  nope = done = 0;
  cash = (double)hero.cash;
  if (depot) {
    cls = hero.weapon ? WEAPON[hero.weapon].cls : WC_SIDEARM;
    gun = 0;
    fill();
    for (int i = 0; i < shelfN; i++)
      if (shelf[i] == hero.weapon) gun = i;
  }
}

void ShopPages::fill() {
  shelfN = 0;
  for (int w = 1; w < WP_N && shelfN < 8; w++)
    if (WEAPON[w].cls == cls) shelf[shelfN++] = w;
  std::sort(shelf, shelf + shelfN, [](int a, int b) { return WEAPON[a].rank != WEAPON[b].rank ? WEAPON[a].rank < WEAPON[b].rank : a < b; });
  gun = std::max(0, std::min(gun, shelfN - 1));
}

// Anything that can be paid for goes through here.
bool ShopPages::press(int id) {
  bool ok = false;
  const int w = shelfN ? shelf[gun] : 0;
  if (id == ID_VEST) ok = depots.vest();
  if (id == ID_FILL) ok = depots.fill();
  if (id == ID_DO) ok = arsenal.owned(w) && (hero.kept >> w & 1) ? depots.ammo(w) : depots.buy(w);
  if (id > ID_DO && id <= ID_DO + UP_N) ok = depots.better(w, id - ID_DO - 1);
  if (id >= ID_GOOD && id < ID_GOOD + Clinics::GOODS) ok = clinics.buy(id - ID_GOOD);
  if (ok)
    done = .5f;
  else {
    nope = .4f;
    snd.play(SX_CLICK, .6f, 0, .6f);
  }
  return ok;
}

bool ShopPages::steer(bool depot, const Input &in, int at, bool moved, bool click, int classKey) {
  auto tick = [](float p = 1.6f) { snd.play(SX_CLICK, .30f, 0, p); };
  const bool ok = in.hit[K_OK] || in.hit[K_OLLIE] || in.hit[K_ACT];
  if (in.hit[K_PAUSE] || in.hit[K_HELP] || (click && at == ID_BACK)) {
    if (depot && col > 0 && !click) {
      col--;
      tick(1.3f);
      return false;
    }
    tick(1.3f);
    return true;
  }
  const int dy = in.hit[K_DOWN] - in.hit[K_UP], dx = in.hit[K_RIGHT] - in.hit[K_LEFT];
  if (!depot) {
    if (dy) good = (good + dy + Clinics::GOODS) % Clinics::GOODS, tick();
    if (moved && at >= ID_GOOD && at < ID_GOOD + Clinics::GOODS) good = at - ID_GOOD;
    if (ok || (click && at >= ID_GOOD && at < ID_GOOD + Clinics::GOODS)) press(ID_GOOD + good);
    return false;
  }
  const int rows = WC_N + 2;  // the classes, a vest, everything full
  auto choose = [&](int c) {
    if (c == cls) return;
    cls = c;
    gun = 0;
    act = 0;
    if (c < WC_N) fill();
  };
  if (classKey >= 0 && classKey < WC_N) choose(classKey), col = 0, tick();
  if (dy) {
    tick();
    if (col == 0) choose((cls + dy + rows) % rows);
    if (col == 1) gun = (gun + dy + shelfN) % shelfN;
    if (col == 2) act = (act + dy + UP_N + 1) % (UP_N + 1);
  }
  if (dx > 0 && col < 2 && cls < WC_N && shelfN) col++, act = 0, tick();
  if (dx < 0 && col > 0) col--, tick();
  if (click) {
    if (at >= ID && at < ID + WC_N) choose(at - ID), col = 0, tick();
    if (at == ID_VEST || at == ID_FILL) choose(at == ID_VEST ? WC_N : WC_N + 1), col = 0, press(at);
    if (at >= ID_WEAPON && at < ID_WEAPON + shelfN) gun = at - ID_WEAPON, col = 1, tick();
    if (at >= ID_DO && at <= ID_DO + UP_N) act = at - ID_DO, col = 2, press(at);
  }
  if (ok) {
    if (cls >= WC_N)
      press(cls == WC_N ? ID_VEST : ID_FILL);
    else if (col == 0)
      col = 1, tick();
    else if (col == 1)
      col = 2, act = 0, tick();
    else
      press(ID_DO + act);
  }
  return false;
}

void ShopPages::purse(float dt) {
  cash = Hud::chase(cash, (double)hero.cash, dt, 60);
  const std::string s = money((long)cash);
  const float w = ink.width(FN_STEN, 34, s);
  ink.plate(ink.W - 44 - w - 32, 44, w + 32, 50, .88f, 8);
  ink.text(FN_STEN, 34, ink.W - 60, 70, C(nope > 0 ? Ink::STOP : Ink::GO), s, 1);
}

void ShopPages::draw(bool depot, float t, float dt) {
  nope = std::max(0.f, nope - dt);
  done = std::max(0.f, done - dt);
  ink.box(0, 0, ink.W, ink.H, 0, C(Ink::NIGHT, .45f));
  if (depot)
    depotPage(t, dt);
  else
    clinicPage(t);
  purse(dt);
}

// ---- the depot ------------------------------------------------------------------
void ShopPages::depotPage(float t, float) {
  const float L = 44, R_ = ink.W - 44, T = 128, B = ink.H - 66;
  front.header(depots.near_ >= 0 ? DEPOT[depots.near_].name : "WEAPON DEPOT", 66, 70);
  Ink::Dim in(ink, smooth(0, .12f, t));
  // classes
  const float cw = std::min(268.f, ink.W * .24f);
  ink.plate(L, T, cw, B - T, .90f, 10);
  const float rh = (B - T - 24) / (WC_N + 2.35f);
  for (int i = 0; i < WC_N + 2; i++) {
    const float y = T + 12 + i * rh + (i >= WC_N ? rh * .3f : 0), my = y + rh * .5f;
    const bool on = i == cls;
    if (on) ink.box(L + 8, y + 2, cw - 16, rh - 4, 7, C(col == 0 ? Ink::CAB : STEEL));
    const vec4 c = C(on && col == 0 ? Ink::NIGHT : Ink::PAPER);
    int icon = IC_SHIELD, own = 0, open = 0, best = -1;
    if (i == WC_N + 1) icon = IC_CASH;
    if (i < WC_N) {
      for (int w = 1; w < WP_N; w++)
        if (WEAPON[w].cls == i) {
          if (best < 0 || WEAPON[w].rank < WEAPON[best].rank) best = w;
          own += arsenal.owned(w);
          open += arsenal.unlocked(w);
        }
      icon = best >= 0 ? WEAPON[best].icon : (int)IC_FIST;
    }
    Ink::Dim d(ink, i < WC_N && !open ? .45f : 1);
    if (i < WC_N) ink.text(FN_DIN, 13, L + 19, my, on && col == 0 ? C(Ink::NIGHT, .6f) : C(Ink::DUST), fmt("%d", i + 1), 0);
    ink.icon(icon, L + 46, my, 27, c);
    const char *name = i < WC_N ? CLASS_NAME[i] : i == WC_N ? "KEVLAR VEST" : "FILL EVERYTHING";
    const std::string tail = i < WC_N ? (own ? fmt("%d", own) : "") : i == WC_N ? (hero.armor > .99f ? "WORN" : money(Depots::VEST)) : depots.fillPrice() ? money(depots.fillPrice()) : "FULL";
    const float tw = tail.empty() ? 0 : ink.width(FN_STEN, 16, tail) + 8;
    ink.fit(FN_STEN, 18, L + 68, my, c, name, cw - 84 - tw);
    if (!tail.empty()) ink.text(FN_STEN, 16, L + cw - 16, my, i < WC_N ? c : on && col == 0 ? C(Ink::NIGHT) : C(Ink::GO), tail, 1);
    front.spots.push_back({L + 8, y, cw - 16, rh, i < WC_N ? ID + i : i == WC_N ? ID_VEST : ID_FILL});
  }
  // rank, under the purse's shoulder
  {
    const float w = 210, x = R_ - 210 - 200, y = 52;
    if (x > 66 + 420) {
      ink.text(FN_CAPS, 13, x, y + 2, C(Ink::PAPER, .9f), fmt("RANK %d  ", progress.rank) + Progress::title(progress.rank));
      ink.box(x, y + 16, w - 20, 8, 4, C(DEEP));
      ink.box(x, y + 16, std::max(8.f, (w - 20) * progress.share()), 8, 4, C(0x9fe04a));
    }
  }
  const float X = L + cw + 14, W_ = R_ - X;
  ink.plate(X, T, W_, B - T, .90f, 10);
  if (cls >= WC_N) {
    const bool vest = cls == WC_N;
    ink.icon(vest ? IC_SHIELD : IC_CASH, X + W_ * .5f, T + 120, 130, C(vest ? 0x86c8ffu : +Ink::GO));
    ink.text(FN_STEN, 34, X + W_ * .5f, T + 220, C(Ink::PAPER), vest ? "KEVLAR VEST" : "FILL EVERYTHING", 0);
    const char *a = vest ? "Stops what comes from the front. Teeth, mostly, do not." : "Every magazine, every pocket, for all you own. As far as the money goes.";
    ink.fit(FN_BODY, 18, X + W_ * .5f, T + 256, C(Ink::PAPER, .8f), a, W_ - 50, 0);
    const long c = vest ? hero.armor > .99f ? -1 : Depots::VEST : depots.fillPrice() ? depots.fillPrice() : -1;
    const std::string s = c < 0 ? vest ? "YOU ARE WEARING ONE" : "NOTHING IS MISSING" : fmt("ENTER    %s", money(c).c_str());
    const float w = ink.width(FN_STEN, 24, s) + 60;
    ink.box(X + (W_ - w) * .5f, T + 290, w, 50, 8, C(c < 0 ? STEEL : nope > 0 ? +Ink::STOP : +Ink::CAB));
    ink.text(FN_STEN, 24, X + W_ * .5f, T + 316, C(c < 0 ? +Ink::PAPER : +Ink::NIGHT), s, 0);
    front.spots.push_back({X + (W_ - w) * .5f, T + 290, w, 50, vest ? ID_VEST : ID_FILL});
  } else {
    // what is on the shelf
    const float row = 56;
    for (int i = 0; i < shelfN; i++) {
      const int w = shelf[i];
      const WeaponSpec &q = WEAPON[w];
      const float y = T + 12 + i * (row + 4), my = y + row * .5f;
      const bool on = i == gun, open = arsenal.unlocked(w) || arsenal.owned(w), bright = on && col == 1;
      ink.box(X + 12, y, W_ - 24, row, 8, C(bright ? Ink::CAB : on ? 0x4a4652 : DEEP, bright || on ? 1.f : .8f));
      const vec4 c = C(bright ? Ink::NIGHT : Ink::PAPER, open ? 1 : .5f);
      ink.icon(q.icon, X + 52, my, 50, c);
      const std::string tail = arsenal.owned(w) && (hero.kept >> w & 1) ? "OWNED" : arsenal.owned(w) ? "KEEP IT  " + money(q.price) : open ? money(q.price) : fmt("RANK %d", q.rank);
      const vec4 tc = arsenal.owned(w) ? c : open ? hero.cash >= q.price ? bright ? c : C(Ink::GO) : C(bright ? 0xa01810u : +Ink::STOP) : C(bright ? +Ink::NIGHT : +Ink::DUST);
      const float tw = ink.text(FN_STEN, 21, X + W_ - 28, my, tc, tail, 1);
      ink.fit(FN_STEN, 24, X + 92, q.box ? my - 9 : my, c, q.name, W_ - 150 - std::max(tw, ink.width(FN_STEN, 21, tail)));
      if (q.box) ink.text(FN_BODY, 15, X + 92, my + 14, bright ? C(Ink::NIGHT, .75f) : C(Ink::PAPER, .6f), arsenal.owned(w) ? fmt("%d of %d rounds", arsenal.rounds(w), arsenal.roundsMax(w)) : fmt("%d for %s", q.box, money(q.ammoPrice).c_str()));
      front.spots.push_back({X + 12, y, W_ - 24, row, ID_WEAPON + i});
    }
    if (shelfN && shelfN < 4) {  // the empty part of the shelf: the thing itself, large, and what is said about it
      const int w = shelf[gun];
      const float top = T + 12 + shelfN * (row + 4), room = (4 - shelfN) * (row + 4), my = top + room * .5f, z = std::min(150.f, room * 1.15f);
      ink.icon(WEAPON[w].icon, X + 30 + z * .5f, my, z, C(arsenal.unlocked(w) || arsenal.owned(w) ? 0xe9e2d0u : 0x5a5663u, .92f));
      const float tx = X + 54 + z, tw = R_ - 24 - tx;
      const auto l = ink.wrap(FN_BODY, 18, BLURB[w], tw);
      for (size_t i = 0; i < l.size(); i++) ink.text(FN_BODY, 18, tx, my + (i - (l.size() - 1) * .5f) * 23, C(Ink::PAPER, .8f), l[i]);
    }
    // the one he looks at
    if (shelfN) {
      const int w = shelf[gun];
      const WeaponSpec &q = WEAPON[w];
      const float y0 = T + 12 + 4 * (row + 4) + 8, half = W_ * .5f;
      ink.box(X + 18, y0 - 4, W_ - 36, 1.4f, 0, C(Ink::DUST, .4f));
      const bool has = arsenal.owned(w), mine = has && (hero.kept >> w & 1);
      struct Bar {
        const char *n;
        float v;
        std::string s;
      };
      const float hit = (has ? arsenal.damage(w) : q.damage) * std::max(1, q.pellets), every = std::max(.03f, has ? arsenal.rate(w) : q.rate);
      const int mag = q.mag ? has ? arsenal.magSize(w) : q.mag : q.reserve;
      const Bar bar[4] = {{"DAMAGE", sqrtf(sat(hit / 6)), fmt("%.0f", hit * 100)},
                          {"RATE", powf(sat(.04f / every), .55f), fmt("%.0f / MIN", 60 / every)},
                          {"MAGAZINE", mag ? powf(sat(mag / 250.f), .45f) : 0, mag ? fmt("%d", mag) : "NONE"},
                          {"RANGE", isMelee(w) ? .04f : powf(sat(q.range / 320), .5f), isMelee(w) ? "ARM'S LENGTH" : fmt("%.0f FT", q.range * 3.28f)}};
      const float bh = std::min(44.f, (B - y0 - 12) / 4);
      for (int i = 0; i < 4; i++) {
        const float y = y0 + 20 + i * bh, bw = half - 46;
        ink.text(FN_CAPS, 13, X + 24, y, C(Ink::PAPER, .75f), bar[i].n);
        ink.text(FN_STEN, 16, X + 24 + bw, y, C(0xffffff), bar[i].s, 1);
        Hud::segments(X + 24, y + 10, bw, 9, bar[i].v, 16, C(Ink::CAB), C(DEEP));
      }
      // buy or fill, and the workbench
      const float ax = X + half + 6, aw = half - 24;
      for (int i = 0; i <= UP_N; i++) {
        const float y = y0 + 8 + i * bh, h = bh - 5;
        const bool on = col == 2 && act == i;
        std::string name, tail;
        bool can = true;
        long c = 0;
        if (!i) {
          c = mine ? q.ammoPrice : q.price;
          name = mine ? q.box ? fmt("%d ROUNDS", q.box) : "IT IS YOURS" : has ? "KEEP IT FOR GOOD" : "BUY";
          if (q.box && mine && isThrown(w)) name = "ONE MORE";
          can = mine ? q.box && !arsenal.full(w) : arsenal.unlocked(w);
          tail = mine ? !q.box ? "" : arsenal.full(w) ? "FULL" : money(c) : can ? money(c) : fmt("RANK %d", q.rank);
        } else {
          const long p = arsenal.upgradePrice(w, (UpKind)(i - 1));
          name = UP_NAME[i - 1];
          can = has && p >= 0;
          c = p;
          tail = !has ? "" : p < 0 ? hero.up[w].v[i - 1] >= Arsenal::UP_MAX ? "DONE" : "-" : money(p);
        }
        const bool bad = on && nope > 0, good_ = on && done > 0;
        ink.box(ax, y, aw, h, 7, C(bad ? Ink::STOP : good_ ? Ink::GO : on ? Ink::CAB : STEEL, can || on ? 1.f : .55f));
        const vec4 c_ = on ? C(Ink::NIGHT, can ? 1 : .6f) : C(Ink::PAPER, can ? 1 : .5f);
        const float pips = i ? 52.f : 0.f, tw = ink.width(FN_STEN, 18, tail);
        ink.fit(FN_STEN, 18, ax + 14, y + h * .5f, c_, name, aw - 40 - tw - pips);
        ink.text(FN_STEN, 18, ax + aw - 12, y + h * .5f, on ? c_ : can ? C(hero.cash >= c ? Ink::GO : Ink::STOP) : c_, tail, 1);
        if (i)
          for (int k = 0; k < Arsenal::UP_MAX; k++) {
            const bool full = has && hero.up[w].v[i - 1] > k;
            ink.box(ax + aw - 88 - pips + k * 15, y + h * .5f - 6, 11, 12, 3, C(full ? on ? Ink::NIGHT : Ink::CAB : on ? 0xc08a10 : 0x18161d));
          }
        front.spots.push_back({ax, y, aw, h, ID_DO + i});
      }
    }
  }
  Front::foot({{"W S", "Choose"}, {"A D", "Shelf, workbench"}, {"ENTER", "Take it"}, {"1 .. 8", "Class"}, {"ESC", "Back"}});
  const float bx = ink.W - 128;
  front.spots.push_back({bx, ink.H - 56, 110, 40, ID_BACK});
}

// ---- the clinic -----------------------------------------------------------------
void ShopPages::clinicPage(float t) {
  const float T = 140;
  front.header(clinics.near_ >= 0 ? CLINIC[clinics.near_].name : "STREET CLINIC", 66, 70);
  Ink::Dim in(ink, smooth(0, .12f, t));
  const float side = std::min(320.f, ink.W * .30f), L = 44, R_ = ink.W - 44, W_ = R_ - L - side - 14, row = 92;
  ink.plate(L, T, W_, 4 * row + 28, .90f, 10);
  static const int I[Clinics::GOODS] = {IC_HEART, IC_SKULL, IC_CROSS, IC_WALK};
  static const unsigned K[Clinics::GOODS] = {0xff5546, 0x9fd62a, MOSS, 0xffc531};
  for (int i = 0; i < Clinics::GOODS; i++) {
    const float y = T + 14 + i * row, my = y + row * .5f - 4;
    const bool on = i == good, can = !*clinics.why(i), bad = on && nope > 0, fine_ = on && done > 0;
    ink.box(L + 12, y, W_ - 24, row - 8, 9, C(bad ? Ink::STOP : fine_ ? Ink::GO : on ? Ink::CAB : DEEP, on ? 1.f : .85f));
    const vec4 c = C(on ? Ink::NIGHT : Ink::PAPER, can || on ? 1 : .5f);
    ink.disc(L + 56, my, 27, C(on ? Ink::NIGHT : STEEL));
    ink.icon(I[i], L + 56, my, 32, C(K[i], can ? 1 : .5f));
    const long p = clinics.price(i);
    const std::string tail = can ? p ? money(p) : "FREE" : clinics.why(i);
    const float z = can ? 28.f : 17.f, tw = std::min(ink.width(FN_STEN, z, tail), W_ * .34f);
    ink.fit(FN_STEN, z, L + W_ - 30, my, on ? c : can ? C(Ink::GO) : C(Ink::DUST), tail, W_ * .34f, 1);
    ink.fit(FN_STEN, 26, L + 98, my - 13, c, Clinics::title(i), W_ - 145 - tw);
    ink.fit(FN_BODY, 17, L + 98, my + 15, on ? C(Ink::NIGHT, .8f) : C(Ink::PAPER, .65f), Clinics::about(i), W_ - 145 - tw);
    front.spots.push_back({L + 12, y, W_ - 24, row - 8, ID_GOOD + i});
  }
  // the chart at the foot of the bed
  const float X = L + W_ + 14;
  ink.plate(X, T, side, 4 * row + 28, .90f, 10);
  ink.text(FN_STEN, 21, X + 22, T + 30, C(Ink::CAB), "THE PATIENT");
  ink.checkRow(X + 18, T + 48, side - 36, 3.2f, .8f);
  auto bar = [&](float y, const char *n, const std::string &s, float v, unsigned c) {
    ink.text(FN_CAPS, 14, X + 22, y, C(Ink::PAPER, .8f), n);
    ink.text(FN_STEN, 19, X + side - 22, y, C(0xffffff), s, 1);
    Hud::segments(X + 22, y + 14, side - 44, 12, v, 14, C(c), C(DEEP));
  };
  bar(T + 80, "HEALTH", fmt("%.0f%%", hero.hp * 100), hero.hp, 0xff5546);
  bar(T + 140, "INFECTION", progress.infection > 0 ? fmt("%.0f%%", std::max(1.f, progress.infection * 100)) : "NONE", progress.infection, 0x9fd62a);
  bar(T + 200, "STAMINA", progress.tonic > 0 ? fmt("TONIC %d:%02d", (int)progress.tonic / 60, (int)progress.tonic % 60) : "", hero.stamina, 0xffc531);
  ink.text(FN_CAPS, 14, X + 22, T + 262, C(Ink::PAPER, .8f), "MEDKITS");
  for (int i = 0; i < Progress::MEDKITS; i++) {
    const bool has = i < progress.medkits;
    const float x = X + side - 40 - (Progress::MEDKITS - 1 - i) * 42;
    ink.box(x - 17, T + 245, 34, 34, 7, C(has ? 0x14593c : DEEP));
    ink.icon(IC_CROSS, x, T + 262, 22, C(has ? MOSS : STEEL));
  }
  const char *say = progress.infection > .5f ? "\"You should be lying down. Not like that.\"" : progress.infection > .01f ? "\"Is that a bite? No. Do not tell me.\"" : hero.hp < .5f ? "\"Sit. Hold this. Look at the wall.\"" : night.nights > 2 ? "\"You again. Good.\"" : "\"We close when it gets dark.\"";
  auto l = ink.wrap(FN_BODY, 17, say, side - 44);
  for (size_t i = 0; i < l.size(); i++) ink.text(FN_BODY, 17, X + 22, T + 316 + i * 22, C(Ink::PAPER, .8f), l[i]);
  if (night.worn) ink.fit(FN_BODY, 16, L + 20, T + 4 * row + 48, C(MOSS), "After the night you have had, this one is nearly on the house.", W_, -1, Hud::ol(2));
  Front::foot({{"W S", "Choose"}, {"ENTER", "Pay"}, {"ESC", "Back to the street"}});
  front.spots.push_back({ink.W - 128, ink.H - 56, 110, 40, ID_BACK});
}
