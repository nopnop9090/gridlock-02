// GRIDLOCK '02 - see depots.h
#include "night/depots.h"

#include <algorithm>

#include "audio/audio.h"
#include "game/snapshot.h"
#include "night/clinics.h"
#include "night/night.h"
#include "night/stands.h"
#include "places/beacons.h"
#include "places/places.h"
#include "ui/dash.h"
#include "ui/front.h"
#include "weapons/arsenal.h"

bool Depots::shut() const { return clinics.shut(); }

void Depots::open() {
  for (auto &q : DEPOT)
    if (len2(q.p - hero.p) < 120 * 120) snd.at(SX_ROLLDOWN, q.p + vec3{0, 1, 0}, .7f, 1.1f);
}
void Depots::close() {
  for (auto &q : DEPOT)
    if (len2(q.p - hero.p) < 160 * 160) snd.at(SX_ROLLDOWN, q.p + vec3{0, 1, 0}, 1, .92f);
}

void Depots::step(float) {
  near_ = -1;
  const bool closed = shut();
  for (int i = 0; i < DEPOT_N; i++) {
    const Stand &q = DEPOT[i];
    gDash.blip(q.p, closed ? 0x7a5a3a : 0xffa24a, BI_GUN, false, q.name);
    if (len2(flat(q.p - hero.p)) > 90 * 90 || hero.dead) continue;
    const vec3 at = i ? frontOf(q) : q.p + yawDir(q.yaw) * 1.2f;
    if (!closed) beacons.add(at, .7f, 0xffa24a, false);
    if (hero.veh >= 0 || !near2(at, hero.p, 1.8f)) continue;
    if (closed) {
      gDash.hint("CLOSED. GO HOME. LOCK THE DOOR.", .2f);
      continue;
    }
    if (hero.heat > 0) {
      gDash.hint("Not with the police behind you", .2f);
      continue;
    }
    near_ = i;
    gDash.hint("E: weapon depot", .2f);
    if (gKeys.act) {
      gKeys.act = false;
      snd.play(SX_SHOPBELL, .7f, 0, .8f);
      front.enter(Front::DEPOT_);
    }
  }
}

bool Depots::pay(long c) {
  if (c < 0 || hero.cash < c) {
    snd.play(SX_CLICK, .6f, 0, .6f);
    return false;
  }
  hero.cash -= c;
  places.spent += c;
  snd.play(SX_TILL, .6f);
  return true;
}

bool Depots::vest() {
  if (hero.armor > .99f || !pay(VEST)) return false;
  hero.armor = 1;
  return true;
}
bool Depots::buy(int w) {
  if (arsenal.owned(w) && (hero.kept >> w & 1)) return false;
  if (!arsenal.unlocked(w) || !pay(arsenal.price(w))) return false;
  arsenal.give(w);
  arsenal.draw(w);
  snd.play(SX_RELOAD, .7f);
  return true;
}
bool Depots::ammo(int w) {
  if (!arsenal.owned(w) || !arsenal.ammoPrice(w) || arsenal.full(w) || !pay(arsenal.ammoPrice(w))) return false;
  arsenal.box(w);
  return true;
}
long Depots::fillPrice() const {
  long c = 0;
  for (int w = 1; w < WP_N; w++)
    if (arsenal.owned(w)) c += arsenal.fillPrice(w);
  return c;
}
bool Depots::fill() {
  // as far as the money goes, the one in hand first
  bool any = false;
  for (int k = 0; k < WP_N; k++) {
    const int w = k ? k : hero.weapon;
    if (!w || !arsenal.owned(w)) continue;
    const long c = arsenal.fillPrice(w);
    if (c > 0 && c <= hero.cash) {
      hero.cash -= c;
      places.spent += c;
      arsenal.fill(w);
      any = true;
    } else
      while (c > 0 && hero.cash >= arsenal.ammoPrice(w) && arsenal.box(w)) {
        hero.cash -= arsenal.ammoPrice(w);
        places.spent += arsenal.ammoPrice(w);
        any = true;
      }
  }
  snd.play(any ? SX_TILL : SX_CLICK, .6f, 0, any ? 1.f : .6f);
  return any;
}
bool Depots::better(int w, int up) {
  if (!arsenal.owned(w)) return false;
  const long c = arsenal.upgradePrice(w, (UpKind)up);
  if (c < 0 || !pay(c)) return false;
  arsenal.upgrade(w, (UpKind)up);
  snd.play(SX_CLANK, .4f);
  return true;
}
