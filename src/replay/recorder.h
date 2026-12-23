// GRIDLOCK '02 - the last minutes, kept
// Every simulation tick is recorded. Z turns the last trick into a short
// edit: the run is split into beats, each beat gets the clearest of many
// planned camera moves, and time ramps in and out of slow motion.
#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "core/math.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"

// The last half minute of the world, tick by tick. Little of a Snap changes from one tick to the next, so every person, bird, vehicle, loose piece and limp
// body is stored on its own, when it has changed, in one ring of bytes; a tick is a table saying where the newest version of each lies. Whatever is far from
// the player is stored every fourth tick only. Everything in Snap before npc[] and after far[] is kept as it is, so new fields there need nothing here.
struct Recorder {
  inline static const int CAP = 120 * 30, CLUMP = 32, SLOTS = NPC_ALL + BIRD_N + VEH_MAX + DEB_N + RAG_ALL + FAR_N / CLUMP, FAR = 4;
  inline static const size_t BYTES = 30u << 20, HEAD = offsetof(Snap, npc), TAIL = offsetof(Snap, far) + sizeof(FarS) * FAR_N;
  static_assert(offsetof(Snap, bird) == HEAD + sizeof(NpcS) * NPC_ALL && offsetof(Snap, veh_) == offsetof(Snap, bird) + sizeof(BirdS) * BIRD_N &&
                    offsetof(Snap, deb) == offsetof(Snap, veh_) + sizeof(VehS) * VEH_MAX && offsetof(Snap, rag) == offsetof(Snap, deb) + sizeof(DebS) * DEB_N &&
                    offsetof(Snap, far) == offsetof(Snap, rag) + sizeof(RagS) * RAG_ALL,
                "the lists of a Snap must follow each other: npc, bird, veh_, deb, rag, far");
  struct Tick {
    uint64_t from;
    uint32_t head;
    long dents;
    float rain, wet, fog;
    float dark, dread, glitch, crawl, wide;  // zombie time, see Env
    vec3 it;
  };  // from: where in the ring this tick began. The rest is what a replay needs besides the Snap
  std::vector<uint8_t> ring;
  std::vector<uint32_t> tab;
  std::vector<Tick> tick_;
  Snap now, held;
  uint64_t pos = 0, born[SLOTS] = {};
  uint32_t last[SLOTS] = {};
  long count = 0,
       low = 0;  // now: the newest tick in full; held: the newest stored version of everything; tab: byte offset of each version, + 1 when it was far away
  template <class F>
  static void slots(F &&f);
  static bool away(const Snap &s, int k, int i);
  static bool other(const Snap &a, const Snap &b, int k, int i) {
    return k < NPC_ALL ? a.npc[i].id != b.npc[i].id || a.npc[i].pose != b.npc[i].pose
                       : k >= NPC_ALL + BIRD_N && k < NPC_ALL + BIRD_N + VEH_MAX && (a.veh_[i].kind != b.veh_[i].kind || a.veh_[i].gen != b.veh_[i].gen);
  }  // somebody else has taken the slot
  uint32_t store(const uint8_t *p, size_t n, const uint8_t *more = nullptr, size_t m = 0);
  void push(const Snap &s);
  long oldest() const { return low; }
  long in(long i) const { return std::max(low, std::min(i, count - 1)); }
  const Tick &extra(long i) const { return tick_[in(i) % CAP]; }
  const Snap &head(long i) const { return *(const Snap *)&ring[tick_[in(i) % CAP].head]; }  // the player only: everything before npc[]
  template <class T>
  const T &item(long i, int k) const {
    return *(const T *)&ring[tab[in(i) % CAP * SLOTS + k] & ~1u];
  }
  const NpcS &npc(long i, int k) const { return item<NpcS>(i, k); }
  const VehS &veh(long i, int k) const { return item<VehS>(i, NPC_ALL + BIRD_N + k); }
  void load(Snap &o, long i, long far, const uint32_t *flag) const;
  const Snap &at(long i) const;
  void sample(double t, Snap &o) const;
};

inline Recorder recd;

inline vec3 rightOf(vec3 d) { return {-d.z, 0, d.x}; }
