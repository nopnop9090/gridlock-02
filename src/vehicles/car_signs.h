// GRIDLOCK '02 - lettering for vehicles
#pragma once
#include <string>

#include "core/math.h"
#include "core/random.h"
#include "render/paint.h"

// ---- printing for vehicles --------------------------------------------------
// Plates, liveries, badges, dials and cracked glass, painted once into the shared atlas before the meshes are built.
struct CarSigns {
  inline static const int PLATES = 16;
  inline static vec4 plate[PLATES], cabDoor, cabRoof[2], cabMedal, cabAd[3], copDoor, copRear, copRoof, truck[4], truckRear, van[4], busAd[4], busDest[3],
      busNum, dials, radio, crack, shard, badge[8];
  static std::string serial(Rng &r, const char *f);
  static void paint();
};

struct LawSigns {
  inline static vec4 side, tail;
  static void paint() {
    side = gAtlas.add(620, 150, [](Paint &p) { p.text("POLICE", F_FUTURA, 132, 310, 34, 0xf2f4f8, 600); });
    tail = gAtlas.add(300, 110, [](Paint &p) { p.text("AIR 4", F_HELV, 84, 150, 28, 0xf2f4f8, 280); });
  }
};
