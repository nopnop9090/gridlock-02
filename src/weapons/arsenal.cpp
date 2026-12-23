// GRIDLOCK '02 - every weapon there is
#include "weapons/arsenal.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "audio/audio.h"
#include "audio/synth.h"
#include "game/snapshot.h"
#include "night/progress.h"
#include "tools/script.h"
#include "ui/ink.h"

const char *const CLASS_NAME[WC_N] = {"HANDS & STEEL", "SIDEARMS", "SUBMACHINE GUNS", "SHOTGUNS", "RIFLES", "HEAVY", "EXPLOSIVES", "EXPERIMENTAL"};
const char *const UP_NAME[UP_N] = {"HITS HARDER", "BIGGER MAGAZINE", "FASTER HANDS"};

// clang-format off
const WeaponSpec WEAPON[WP_N] = {
    // name, id, class, hold, shot, reload,    rank price ammo box   mag reserve  damage pellets pierce   spread rate range auto   recoil reload noise force   reach arc   muzzle, fore, zoom, icon, sound
    {"FISTS", "fists", WC_HAND, WH_NONE, WS_BLOW, WL_NONE, 0, 0, 0, 0, 0, 0, .15f, 1, 0, 0, .3f, 1, false, 0, 0, 4, .4f, 1.05f, 1.2f, {}, {}, 1, IC_FIST, SX_PUNCH},
    {"BASEBALL BAT", "bat", WC_HAND, WH_CLUB, WS_BLOW, WL_NONE, 0, 40, 0, 0, 0, 0, .5f, 1, 0, 0, .5f, 1, false, 0, 0, 7, 3, 1.55f, 1.2f, {}, {}, 1, IC_BAT, SX_PUNCH},
    {"PISTOL", "pistol", WC_SIDEARM, WH_PISTOL, WS_BULLET, WL_CLIP, 0, 220, 30, 24, 12, 180, .35f, 1, 0, .007f, .20f, 90, false, .7f, 1.25f, 45, 1, 0, 0, {.165f, 0, .070f}, {}, .80f, IC_PISTOL, SX_SHOT},
    {"SUBMACHINE GUN", "smg", WC_SMG, WH_SHORT, WS_BULLET, WL_CLIP, 1, 1500, 60, 64, 32, 320, .22f, 1, 0, .022f, .085f, 80, true, .38f, 1.7f, 45, .8f, 0, 0, {.40f, 0, .080f}, {.165f, 0, .034f}, .80f, IC_SMG, SX_SMG},
    {"FIRE AXE", "axe", WC_HAND, WH_AXE, WS_BLOW, WL_NONE, 1, 250, 0, 0, 0, 0, 1.15f, 1, 0, 0, .8f, 1, false, 0, 0, 8, 7, 1.75f, 1.0f, {}, {}, 1, IC_AXE, SX_CHOP},
    {"MACHETE", "machete", WC_HAND, WH_BLADE, WS_BLOW, WL_NONE, 2, 380, 0, 0, 0, 0, .72f, 1, 0, 0, .4f, 1, false, 0, 0, 5, 2, 1.45f, 1.25f, {}, {}, 1, IC_MACHETE, SX_CHOP},
    {"CHAINSAW", "chainsaw", WC_HAND, WH_SAW, WS_BLOW, WL_TANK, 5, 1900, 40, 60, 60, 120, 5.5f, 1, 0, 0, .10f, 1, true, .05f, 2.4f, 55, 3, 1.55f, .75f, {.66f, 0, .045f}, {.16f, -.045f, .185f}, .95f, IC_CHAINSAW, SX_SAW_REV},
    {".44 MAGNUM", "magnum", WC_SIDEARM, WH_PISTOL, WS_BULLET, WL_CYLINDER, 2, 950, 60, 12, 6, 60, 1.05f, 1, 1, .005f, .46f, 110, false, 3.2f, 2.3f, 60, 3, 0, 0, {.245f, 0, .082f}, {}, .74f, IC_MAGNUM, SX_MAGNUM},
    {"PUMP SHOTGUN", "shotgun", WC_SHOTGUN, WH_LONG, WS_BULLET, WL_SINGLE, 2, 1300, 50, 14, 7, 63, .19f, 9, 0, .055f, .82f, 42, false, 3.6f, .46f, 60, .9f, 0, 0, {.655f, 0, .080f}, {.37f, 0, .048f}, .84f, IC_SHOTGUN, SX_SHOTGUN},
    {"STREETSWEEPER", "autoshot", WC_SHOTGUN, WH_LONG, WS_BULLET, WL_CLIP, 6, 5600, 90, 20, 12, 96, .16f, 8, 0, .068f, .235f, 36, true, 1.9f, 2.6f, 60, .8f, 0, 0, {.50f, 0, .080f}, {.30f, 0, .038f}, .86f, IC_AUTOSHOT, SX_AUTOSHOT},
    {"ASSAULT RIFLE", "rifle", WC_RIFLE, WH_LONG, WS_BULLET, WL_CLIP, 4, 3400, 90, 60, 30, 270, .42f, 1, 1, .011f, .092f, 160, true, .72f, 1.9f, 60, 2, 0, 0, {.585f, 0, .074f}, {.31f, 0, .056f}, .68f, IC_RIFLE, SX_RIFLE},
    {"HUNTING RIFLE", "hunting", WC_RIFLE, WH_LONG, WS_BULLET, WL_SINGLE, 5, 4400, 80, 10, 5, 45, 2.6f, 1, 4, .001f, 1.25f, 320, false, 5.0f, .62f, 80, 5, 0, 0, {.735f, 0, .070f}, {.31f, 0, .042f}, .20f, IC_HUNTING, SX_HUNTING},
    {"MINIGUN", "minigun", WC_HEAVY, WH_HIP, WS_BULLET, WL_BELT, 9, 15000, 400, 250, 250, 1000, .34f, 1, 1, .026f, .042f, 120, true, .22f, 4.6f, 70, 1.6f, 0, 0, {.71f, 0, -.085f}, {.20f, 0, .115f}, .92f, IC_MINIGUN, SX_MINIGUN},
    {"HAND GRENADE", "grenade", WC_BOOM, WH_THROW, WS_THROW, WL_NONE, 3, 320, 90, 1, 0, 8, 1.6f, 1, 0, .01f, .9f, 34, false, 0, 0, 80, 8, 0, 0, {}, {}, .92f, IC_GRENADE, SX_SWING},
    {"MOLOTOV", "molotov", WC_BOOM, WH_THROW, WS_THROW, WL_NONE, 1, 130, 40, 1, 0, 8, .9f, 1, 0, .01f, .9f, 28, false, 0, 0, 25, 1, 0, 0, {}, {}, .92f, IC_MOLOTOV, SX_SWING},
    {"GRENADE LAUNCHER", "launcher", WC_BOOM, WH_LONG, WS_SHELL, WL_CYLINDER, 7, 7800, 260, 6, 6, 30, 1.35f, 1, 0, .008f, .52f, 90, false, 3.4f, 3.4f, 75, 7, 0, 0, {.46f, 0, .070f}, {.27f, 0, -.015f}, .82f, IC_LAUNCHER, SX_THUMP},
    {"ROCKET LAUNCHER", "rocket", WC_BOOM, WH_SHOULDER, WS_ROCKET, WL_TUBE, 10, 17500, 420, 1, 1, 9, 3.2f, 1, 0, .002f, .7f, 260, false, 4.2f, 2.7f, 110, 14, 0, 0, {.66f, 0, .125f}, {.21f, 0, .012f}, .66f, IC_ROCKET, SX_ROCKET},
    {"FLAMETHROWER", "flamer", WC_LAB, WH_HIP, WS_FLAME, WL_TANK, 8, 9500, 150, 100, 100, 300, 3.4f, 1, 0, .05f, .05f, 11, true, .05f, 3.6f, 35, .5f, 0, 0, {.70f, 0, .066f}, {.33f, 0, .020f}, .92f, IC_FLAMER, SX_FLAME},
    {"CON-ARC", "arc", WC_LAB, WH_HIP, WS_ARC, WL_CLIP, 11, 24000, 300, 40, 40, 160, 6.5f, 1, 0, 0, .10f, 17, true, .12f, 2.8f, 45, 1, 0, 0, {.60f, 0, .070f}, {.27f, 0, .012f}, .90f, IC_ARC, SX_ARC},
    {"NAIL GUN", "nailgun", WC_LAB, WH_SHORT, WS_NAIL, WL_CLIP, 3, 820, 40, 48, 24, 192, .52f, 1, 0, .012f, .15f, 60, true, .5f, 1.7f, 22, .8f, 0, 0, {.225f, 0, .062f}, {.10f, 0, -.085f}, .80f, IC_NAILGUN, SX_NAIL},
};
// clang-format on

int weaponCalled(const char *id) {
  for (int i = 0; i < WP_N; i++)
    if (std::string(WEAPON[i].id) == id) return i;
  return -1;
}

static bool good(int w) { return w >= 0 && w < WP_N; }
int Arsenal::rank() { return progress.rank; }
bool Arsenal::owned(int w) const { return good(w) && hero.has[w]; }
int Arsenal::rounds(int w) const { return good(w) ? hero.mag[w] + hero.ammo[w] : 0; }

void Arsenal::give(int w, bool keep) {
  if (!good(w)) return;
  hero.has[w] = true;
  if (keep) hero.kept |= 1u << w;
  hero.mag[w] = std::max(hero.mag[w], magSize(w));
  if (WEAPON[w].box) box(w);
}

void Arsenal::draw(int w) {
  if (owned(w)) hero.weapon = w;
}

bool Arsenal::add(int w, int n) {
  if (!good(w) || n <= 0) return false;
  const int most = std::max(hero.ammo[w], reserveMax(w)), was = hero.ammo[w];
  hero.ammo[w] = std::min(most, was + n);
  if (isThrown(w) && hero.ammo[w] > 0) hero.has[w] = true;
  return hero.ammo[w] > was;
}

bool Arsenal::fill(int w) {
  if (!good(w) || full(w)) return false;
  hero.mag[w] = std::max(hero.mag[w], magSize(w));
  hero.ammo[w] = std::max(hero.ammo[w], reserveMax(w));
  if (isThrown(w)) hero.has[w] = true;
  return true;
}

long Arsenal::fillPrice(int w) const {
  if (!good(w) || !WEAPON[w].box) return 0;
  const int n = std::max(0, roundsMax(w) - rounds(w));
  return n ? std::max(1L, (long)ceilf((float)n * WEAPON[w].ammoPrice / WEAPON[w].box)) : 0;
}

long Arsenal::upgradePrice(int w, UpKind k) const {
  if (!good(w) || w == WP_FISTS || hero.up[w].v[k] >= UP_MAX || (k != UP_POWER && isMelee(w) && w != WP_CHAINSAW)) return -1;
  static const float share[UP_MAX] = {.35f, .6f, 1.f};
  return std::max(60L, (long)(WEAPON[w].price * share[hero.up[w].v[k]] / 10) * 10);
}

bool Arsenal::upgrade(int w, UpKind k) {
  if (upgradePrice(w, k) < 0) return false;
  hero.up[w].v[k]++;
  return true;
}

float Arsenal::damage(int w) const { return WEAPON[w].damage * (1 + .28f * hero.up[w].v[UP_POWER]); }
int Arsenal::magSize(int w) const {
  const int m = WEAPON[w].mag, k = hero.up[w].v[UP_MAG];
  return m == 0 ? 0 : m == 1 ? 1 : m + std::max(k, (int)(m * .34f * k + .5f));
}  // a tube holds one rocket whatever is done to it, but he carries more
int Arsenal::reserveMax(int w) const { return (int)(WEAPON[w].reserve * (1 + .25f * hero.up[w].v[UP_MAG]) + .5f); }
float Arsenal::reloadTime(int w) const { return WEAPON[w].reload * (1 - .17f * hero.up[w].v[UP_HANDS]); }
float Arsenal::rate(int w) const { return WEAPON[w].rate * (1 - .06f * hero.up[w].v[UP_HANDS]); }
float Arsenal::spread(int w) const { return WEAPON[w].spread * (1 - (WEAPON[w].pellets > 1 ? .04f : .12f) * hero.up[w].v[UP_HANDS]); }
float Arsenal::recoil(int w) const { return WEAPON[w].recoil * (1 - .12f * hero.up[w].v[UP_HANDS]); }

// In the order of the keys, and within a class in the order of rank.
static int place(int w) { return WEAPON[w].cls * 1000 + WEAPON[w].rank * 32 + w; }

int Arsenal::next(int w, int step) const {
  int o = w, wrap = w;
  for (int i = 0; i < WP_N; i++) {
    if (!hero.has[i] || i == w || (isThrown(i) && !hero.ammo[i])) continue;
    const int d = (place(i) - place(w)) * step;
    if (d > 0 && (o == w || d < (place(o) - place(w)) * step)) o = i;
    if (d < 0 && (wrap == w || d < (place(wrap) - place(w)) * step)) wrap = i;
  }
  return o != w ? o : wrap;
}

int Arsenal::inClass(WeaponClass c, int w) const {
  int first = -1, after = -1;
  for (int i = 0; i < WP_N; i++) {
    if (WEAPON[i].cls != c || !hero.has[i] || (isThrown(i) && !hero.ammo[i])) continue;
    if (first < 0 || place(i) < place(first)) first = i;
    if (WEAPON[w].cls == c && place(i) > place(w) && (after < 0 || place(i) < place(after))) after = i;
  }
  return after >= 0 ? after : first;
}

void Arsenal::died(bool byNight) {
  for (int i = 1; i < WP_N; i++) {
    if (byNight) {
      const int half = (rounds(i) + 1) / 2;
      hero.mag[i] = std::min(hero.mag[i], half);
      hero.ammo[i] = half - hero.mag[i];
      continue;
    }
    hero.mag[i] = hero.ammo[i] = 0;
    if (!(hero.kept >> i & 1)) {
      hero.has[i] = false;
      hero.up[i] = Upgrades();
    }
  }
  hero.weapon = WP_FISTS;
}

void Arsenal::init() {
  using tools::Args;
  tools::command("give", [this](const Args &a) -> std::string {
    const std::string s = a.str(0);
    const int w = weaponCalled(s.c_str());
    if (w < 0 && s != "all") return "no such weapon";
    for (int i = 0; i < WP_N; i++)
      if (i == w || w < 0) give(i);
    if (w > 0) hero.weapon = w;
    return "";
  });
  tools::command("ammo", [this](const Args &) -> std::string {
    for (int i = 0; i < WP_N; i++)
      if (hero.has[i]) fill(i);
    return "";
  });
  tools::command("upgrade", [this](const Args &a) -> std::string {  // everything he has, or one weapon, or one thing about it, to the last step
    const std::string s = a.str(0, "all"), k = a.str(1, "all");
    const int w = weaponCalled(s.c_str()), u = k == "power" ? 0 : k == "mag" ? 1 : k == "hands" ? 2 : -1;
    if ((w < 0 && s != "all") || (u < 0 && k != "all")) return "upgrade [weapon|all] [power|mag|hands]";
    for (int i = 0; i < WP_N; i++)
      if (hero.has[i] && (i == w || w < 0))
        for (int j = 0; j < UP_N; j++)
          while ((j == u || u < 0) && upgrade(i, (UpKind)j)) {
          }
    return "";
  });
  tools::report("mag", [] { return std::to_string(hero.mag[hero.weapon]); });
  tools::report("grenades", [] { return std::to_string(hero.ammo[WP_GRENADE]); });
  tools::report("molotovs", [] { return std::to_string(hero.ammo[WP_MOLOTOV]); });
  tools::report("arms", [] {
    std::string o = "[";
    for (int i = 0; i < WP_N; i++)
      if (hero.has[i]) o += (o.size() > 1 ? "," : "") + tools::quote(WEAPON[i].id);
    return o + "]";
  });
}
