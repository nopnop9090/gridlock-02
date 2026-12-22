// GRIDLOCK '02 - police and gangsters: what they are
#include "police/police.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/math.h"
#include "core/random.h"
#include "people/skeleton.h"
#include "people/looks.h"
#include "game/snapshot.h"

// ---- for everyone else ------------------------------------------------------
void Police::bribe() {
  if (hero.heat > 0) {
    hero.heat = std::max(0.f, ceilf(hero.heat - .01f) - 1);
    shown = hero.heat;
    if (hero.heat <= 0) clear();
  }
}

void Police::rouse(int who, const char *s) {
  if (alive(who)) {
    Actor &n = a[who - NPC_N];
    if (!n.hostile) {
      n.hostile = true;
      n.job = Actor::HUNT;
      n.sayT = 0;
      say(n, s, 2.2f);
    }
  }
}                // somebody hired by thug() has seen enough

void Police::dismiss(int who) {
  if (who >= NPC_N && who < NPC_ALL) drop(who - NPC_N);
}

// ---- inside -----------------------------------------------------------------
int Police::insiders(int i) const {
  int n = 0;
  for (auto &q : a) n += q.on && !q.out && q.unit == i;
  return n;
}

// Somebody you would rather not meet: dark hood or track top, no tourist's camera. gang 0..3 gives a crew its colour.
Look thugLook(Rng &r, int gang) {
  static const uint32_t C[] = {0x7a1a1c, 0x1f4a2c, 0x23346e, 0x4a2a66};
  Look l = randomLook(r);
  l.fem = l.skirt = l.phones = l.open = false;
  l.bag = l.hold = l.wear = 0;
  l.topT = r.chance(.45f) ? 1 : r.chance(.5f) ? 6 : 2;
  l.top = r.chance(.55f) ? rgb(C[gang & 3]) : rgb(r.chance(.5f) ? 0x202227 : 0x2c2a28);
  l.top2 = rgb(C[gang & 3]);
  l.pants = rgb(r.chance(.5f) ? 0x1b1d22 : 0x2f3a4e);
  l.baggy = r.r(1.1f, 1.4f);
  l.shoeT = 0;
  l.shoe = rgb(0xd8d8d4);
  l.hatT = l.topT == 1 && r.chance(.5f) ? 5 : r.chance(.6f) ? 1 : 0;
  l.hat = l.hatT == 5 ? l.top : rgb(C[gang & 3]);
  if (l.hairT == 1 || l.hairT == 4 || l.hairT == 5 || l.hairT == 9) l.hairT = 3;
  l.beard = r.i(4);
  l.belly = 0;
  l.bulk = r.r(1.0f, 1.16f);
  l.glasses = r.chance(.2f);
  return l;
}

// Lott's men: helmet, reflective vest, big yellow boots.
Look bootLook(Rng &r) {
  Look l = thugLook(r);
  l.topT = 2;
  l.top = l.top2 = l.hat = rgb(0xf5c518);
  l.pants = rgb(0x26282c);
  l.hatT = 7;
  l.wear = WR_VEST | WR_BELT;
  l.shoeT = 2;
  l.shoe = rgb(0xe8b81a);
  l.belly = r.r(0, .5f);
  return l;
}

void lawHit(int i, vec3 at, vec3 dv, float dmg) { police.hit(i - NPC_N, at, dv, dmg); }
