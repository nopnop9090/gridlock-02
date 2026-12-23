// GRIDLOCK '02 - traffic: what is drawn, signals
#pragma once
#include <vector>

#include "render/view.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"
#include "traffic/traffic.h"

// ---- what is drawn ----------------------------------------------------------
// vehicles that are not in the pool: distant traffic and parked cars, from the traffic module
inline const std::vector<VehS> &farTraffic(const Snap &s, const View &v) {
  traffic.gather(s, v);
  return traffic.extra;
}
