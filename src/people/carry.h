// GRIDLOCK '02 - gestures, dogs, pigeons and the things people carry
#pragma once
#include <vector>

#include "render/mesh.h"
#include "people/skeleton.h"
#include "game/snapshot.h"

// ---- gestures, and the things people carry ----------------------------------
// All of it works from the snapshot: NpcS::hold says what the free hand is busy with, NpcS::phone how far into it, NpcS::kit what comes along.
enum Hold {
  HD_NONE,
  HD_CALL,
  HD_TEXT,
  HD_BOOTH,
  HD_PAPER,
  HD_SMOKE,
  HD_CAMERA,
  HD_EAT,
  HD_MAP,
  HD_HAIL,
  HD_NOD,
  HD_DANCE,
  HD_DIVE,
  HD_TONGS,
  HD_POINT,
  HD_FOLD,
  HD_LIMP
};                                                                       // DIVE: rolling out of the way, NpcS::a seconds into it. DANCE: b which dance

enum KitBits { KT_UMBRELLA = 1, KT_DOG = 2, KT_PRAM = 4, KT_LEFT = 8 };  // LEFT: the right hand is loaded, so gestures use the left

// Everybody drawn lately, so that a snapshot can name its clothes even after its owner is gone.
struct Wardrobe {
  inline static const int N = 4096;
  std::vector<Look> l = std::vector<Look>(N);
  std::vector<float> worn = std::vector<float>(N, -100.f);
  int at = 0;
  int put(const Look &k);
  const Look &operator[](int i) const { return l[i & (N - 1)]; }
};  // worn: when somebody last had it on, so that a replay finds it

inline Wardrobe gWardrobe;

void drawFar(MB &b, const Skel &s, const Look &L);

inline float petSize(int id) {
  static const float s[] = {1.f, .92f, .55f, .62f, 1.12f, .5f};
  return s[(unsigned)id * 7 % 6];
}

Skel personSkel(const NpcS &n, const Look &L, const Snap &s);
void carry(MB &b, const NpcS &n, const Look &L, const Skel &k, const Snap &s, bool fine);
void pigeon(MB &b, const BirdS &q, int i, bool fine);
