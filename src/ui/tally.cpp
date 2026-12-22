// GRIDLOCK '02 - figures of a whole career
#include "ui/tally.h"

#include <algorithm>

#include "core/math.h"
#include "world/events.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "skate/skater.h"
#include "skate/skater_step.h"

void Tally::step(float dt) {
  secs += dt;
  hitT += dt;
  float d = len(flat(hero.p - last));
  if (seeded && d < 3) way[hero.mode == PM_BOARD ? 1 : hero.mode == PM_CAR ? 2 : hero.mode == PM_BIKE ? 3 : 0] += d;
  last = hero.p;
  seeded = true;
  if (hero.cash > cashWas) earned += hero.cash - cashWas;
  cashWas = hero.cash;
  if (hero.riding()) top = std::max(top, len(hero.v) * 2.237f);
  for (auto &e : gEvents.last) {
    if (e.type == EV_ENTER && e.by == 0 && e.who >= 0 && (e.who != takenVeh || cars.v[e.who].gen != takenGen)) {
      stolen++;
      takenVeh = e.who;
      takenGen = cars.v[e.who].gen;
    }
    if (e.type == EV_CRASH && hero.riding() && e.who == hero.veh && e.mag > 4 && hitT > .8f) {
      crashes++;
      hitT = 0;
    }
    if (e.type == EV_WRECKED && e.by == 0) wrecks++;
    if (e.type == EV_WASTED) wipes++;
    if (e.type == EV_BUSTED) busts++;
  }
  bool up = false;
  if (hero.mode == PM_BOARD)
    up = sk8.st == SK_AIR;
  else if (hero.riding() && hero.veh >= 0) {
    const Vehicle &c = cars.v[hero.veh];
    up = !(c.contact[0] || c.contact[1] || c.contact[2] || c.contact[3]) && len(c.v) > 3;
  }
  if (up) {
    airT += dt;
    if (airT > .35f) air = std::max(air, airT);
  } else
    airT = 0;
}
