// GRIDLOCK '02 - every weapon there is: what it does, what it costs, what the player has made of his own
// One table row per weapon; whatever tells weapons apart asks the row, not the name. The first four keep their numbers: old saves and the police know them.
#pragma once
#include <cstdint>

#include "core/math.h"

enum Weapon {
  WP_FISTS,
  WP_BAT,
  WP_PISTOL,
  WP_SMG,
  WP_AXE,
  WP_MACHETE,
  WP_CHAINSAW,
  WP_MAGNUM,
  WP_SHOTGUN,
  WP_AUTOSHOT,
  WP_RIFLE,
  WP_HUNTING,
  WP_MINIGUN,
  WP_GRENADE,
  WP_MOLOTOV,
  WP_LAUNCHER,
  WP_ROCKET,
  WP_FLAMER,
  WP_ARC,
  WP_NAILGUN,
  WP_N
};
static_assert(WP_N <= 32, "Snap::item keeps the weapon in its low bits and the saves a set of 64");

// The keys 1 to 8, in this order.
enum WeaponClass { WC_HAND, WC_SIDEARM, WC_SMG, WC_SHOTGUN, WC_RIFLE, WC_HEAVY, WC_BOOM, WC_LAB, WC_N };
// How it is carried, aimed and reloaded, see weapons/hold.
enum WeaponHold { WH_NONE, WH_CLUB, WH_BLADE, WH_AXE, WH_SAW, WH_PISTOL, WH_SHORT, WH_LONG, WH_HIP, WH_SHOULDER, WH_THROW };
// What leaves the muzzle.
enum WeaponShot { WS_BLOW, WS_BULLET, WS_NAIL, WS_THROW, WS_SHELL, WS_ROCKET, WS_FLAME, WS_ARC };
enum WeaponReload { WL_NONE, WL_CLIP, WL_CYLINDER, WL_SINGLE, WL_BELT, WL_TUBE, WL_TANK };  // SINGLE: one shell at a time

struct WeaponSpec {
  const char *name, *id;  // for the player, for scripts
  WeaponClass cls;
  WeaponHold hold;
  WeaponShot shot;
  WeaponReload load;
  int rank, price, ammoPrice, box;  // box: rounds that ammoPrice buys
  int mag, reserve;                 // mag 0: no magazine, everything is in the reserve
  float damage;                     // a shambler falls to 1, a passer-by has 1; per pellet, blow, or second for flame, arc and saw
  int pellets, pierce;              // pierce: bodies one bullet goes through
  float spread, rate, range;        // radians; seconds between two; metres
  bool automatic;
  float recoil, reload, noise, force;  // recoil: degrees the view climbs; reload: seconds (per shell for WL_SINGLE); noise: metres; force: on walls and props, 1 a pistol
  float reach, arc;                    // blows: metres, and half the angle in radians
  vec3 muzzle, fore;                   // in the frame of the mesh: x ahead, z up, the fist at 0. fore: where the left hand goes
  float zoom;                          // field of view while aiming
  int icon, sfx;
};
extern const WeaponSpec WEAPON[WP_N];
extern const char *const CLASS_NAME[WC_N];

inline bool isMelee(int w) { return w <= WP_BAT || (w >= WP_AXE && w <= WP_CHAINSAW); }
inline bool isThrown(int w) { return w == WP_GRENADE || w == WP_MOLOTOV; }
inline bool isGun(int w) { return w > WP_FISTS && w < WP_N && !isMelee(w) && !isThrown(w); }  // whoever sees it puts his hands up
inline bool isAimed(int w) { return isGun(w) || isThrown(w) || w == WP_CHAINSAW; }             // held out in front of him while the trigger is pulled
inline bool isLong(int w) { return WEAPON[w].hold >= WH_LONG && WEAPON[w].hold <= WH_SHOULDER; }

// What a workshop has done to one weapon, each 0..3.
enum UpKind { UP_POWER, UP_MAG, UP_HANDS, UP_N };
extern const char *const UP_NAME[UP_N];
struct Upgrades {
  uint8_t v[UP_N] = {0, 0, 0};
  int pack() const { return v[0] | v[1] << 2 | v[2] << 4; }
  void unpack(int k) {
    for (int i = 0; i < UP_N; i++) v[i] = (uint8_t)(k >> (2 * i) & 3);
  }
};

// Bits of Snap::item and NpcS::item: the weapon in hand, and whether it is flashing.
inline const int ITEM_WEAPON = 31, ITEM_FLASH = 64;

// What the hero owns and what it costs him. Money is taken by whoever sells: these only say how much and hand the goods over.
struct Arsenal {
  static const int UP_MAX = 3;
  void init();  // script commands: give <weapon|all>, ammo, upgrade [weapon] [power|mag|hands]

  bool owned(int w) const;
  bool unlocked(int w) const { return unlocked(w, rank()); }
  static bool unlocked(int w, int rank) { return WEAPON[w].rank <= rank; }
  static int rank();                       // of the player
  void give(int w, bool keep = true);      // with a full magazine and one box. keep: bought, so it outlives a stay in hospital
  void draw(int w);                        // takes it in hand
  bool add(int w, int rounds);             // to the reserve; false when there was no room for any
  bool box(int w) { return add(w, WEAPON[w].box); }
  bool fill(int w);                        // everything full; false when it was
  bool full(int w) const { return rounds(w) >= roundsMax(w); }
  int rounds(int w) const;                 // loaded and in the pockets
  int roundsMax(int w) const { return magSize(w) + reserveMax(w); }
  static long price(int w) { return WEAPON[w].price; }
  static long ammoPrice(int w) { return WEAPON[w].ammoPrice; }  // of one box, 0 when it needs none
  long fillPrice(int w) const;                                  // of everything that is missing
  long upgradePrice(int w, UpKind k) const;                     // of the next step, -1 when there is none
  bool upgrade(int w, UpKind k);

  // ---- what his own weapon does, upgrades included ----
  float damage(int w) const;
  int magSize(int w) const;
  int reserveMax(int w) const;
  float reloadTime(int w) const;
  float rate(int w) const;    // seconds between two shots
  float spread(int w) const;  // radians
  float recoil(int w) const;

  // ---- going from one to the other ----
  int next(int w, int step) const;          // the next one he has, in the order of the keys
  int inClass(WeaponClass c, int w) const;  // key pressed while holding w: -1 when he has none of the class
  void died(bool byNight);                  // what is left of it in hospital. byNight: in zombie time only half the ammunition goes, else all of it
};
inline Arsenal arsenal;
int weaponCalled(const char *id);  // -1: none
