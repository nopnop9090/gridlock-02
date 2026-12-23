// GRIDLOCK '02 - the last minutes, kept
#include "replay/recorder.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "core/math.h"
#include "render/mesh.h"
#include "render/view.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"

template <class F>
void Recorder::slots(F &&f) {
  int k = 0;
  auto run = [&](size_t at, size_t size, int n) {
    for (int i = 0; i < n; i++) f(k++, at + size * i, size, i);
  };
  run(HEAD, sizeof(NpcS), NPC_ALL);
  run(offsetof(Snap, bird), sizeof(BirdS), BIRD_N);
  run(offsetof(Snap, veh_), sizeof(VehS), VEH_MAX);
  run(offsetof(Snap, deb), sizeof(DebS), DEB_N);
  run(offsetof(Snap, rag), sizeof(RagS), RAG_ALL);
  run(offsetof(Snap, far), sizeof(FarS) * CLUMP, FAR_N / CLUMP);
}

bool Recorder::away(const Snap &s, int k, int i) {
  vec3 d;
  float r;
  if (k < NPC_ALL)
    d = s.npc[i].p - s.pos, r = 26;
  else if (k < NPC_ALL + BIRD_N)
    d = s.bird[i].p - s.pos, r = 12;
  else if (k < NPC_ALL + BIRD_N + VEH_MAX)
    d = s.veh_[i].p - s.pos, r = 48;
  else
    return k >= SLOTS - FAR_N / CLUMP;
  return dot(d, d) > r * r;
}

uint32_t Recorder::store(const uint8_t *p, size_t n, const uint8_t *more, size_t m) {
  size_t at = pos % BYTES;
  if (at + n + m > BYTES) pos += BYTES - at, at = 0;
  memcpy(&ring[at], p, n);
  if (m) memcpy(&ring[at + n], more, m);
  pos += n + m;
  return (uint32_t)at;
}

void Recorder::push(const Snap &s) {
  if (ring.empty()) {
    ring.resize(BYTES);
    tab.resize((size_t)CAP * SLOTS);
    tick_.resize(CAP);
  }
  Tick &t = tick_[count % CAP];
  t = {pos, 0, gDents.puts, gEnv.rain, gEnv.wet, gEnv.fog, gEnv.dark, gEnv.dread, gEnv.glitch, gEnv.crawl, gEnv.wide, gEnv.it};
  const uint8_t *src = (const uint8_t *)&s;
  uint8_t *old = (uint8_t *)&held;
  t.head = store(src, HEAD, src + TAIL, sizeof(Snap) - TAIL);
  uint32_t *row = &tab[count % CAP * SLOTS];
  slots([&](int k, size_t at, size_t size, int i) {
    bool far = away(s, k, i),
         keep = count && pos - born[k] < BYTES / 4 && (!memcmp(src + at, old + at, size) || (far && count % FAR && !other(s, held, k, i)));
    if (!keep) {
      size_t p0 = pos;
      last[k] = store(src + at, size);
      born[k] = p0;
      memcpy(old + at, src + at, size);
    }
    row[k] = last[k] | far;
  });
  now = s;
  count++;
  while (low < count - CAP + 1 || pos - tick_[low % CAP].from > BYTES * 3 / 4 - sizeof(Snap) || gDents.puts - tick_[low % CAP].dents > DentPool::N * 3 / 5)
    low++;  // dented shapes live in a ring of their own
}

void Recorder::load(Snap &o, long i, long far, const uint32_t *flag) const {
  i = in(i);
  far = in(far);
  uint8_t *dst = (uint8_t *)&o;
  const uint32_t *a = &tab[i % CAP * SLOTS], *b = &tab[far % CAP * SLOTS];
  const uint8_t *h = &ring[tick_[i % CAP].head];
  memcpy(dst, h, HEAD);
  if (sizeof(Snap) > TAIL) memcpy(dst + TAIL, h + HEAD, sizeof(Snap) - TAIL);
  slots([&](int k, size_t at, size_t size, int) { memcpy(dst + at, &ring[(flag[k] & 1 ? b[k] : a[k]) & ~1u], size); });
}

const Snap &Recorder::at(long i) const {
  if (i >= count - 1) return now;
  static Snap s[2];
  static int n = 0;
  n ^= 1;
  load(s[n], i, i, &tab[in(i) % CAP * SLOTS]);
  return s[n];
}

// The world at a moment between two ticks.
void Recorder::sample(double t, Snap &o) const {
  static Snap a, b, c;
  long i = in((long)floor(t)), j = std::max(low, i - i % FAR), e = std::min(j + FAR, count - 1);
  const uint32_t *flag = &tab[i % CAP * SLOTS];
  float f = sat((float)(t - i)), g = sat((float)(t - j) / std::max(1L, e - j));
  load(a, i, j, flag);
  load(b, i + 1, e, flag);
  if (e == count - 1 && e % FAR)
    slots([&](int k, size_t at, size_t size, int) {
      if (flag[k] & 1) memcpy((uint8_t *)&b + at, (const uint8_t *)&now + at, size);
    });
  mixSnap(o, a, b, f);
  mixSnap(c, a, b, g);
  slots([&](int k, size_t at, size_t size, int) {
    if (flag[k] & 1) memcpy((uint8_t *)&o + at, (uint8_t *)&c + at, size);
  });
  if ((int)gDents.d.size() < DentPool::N + VEH_MAX)
    gDents.d.resize(DentPool::N + VEH_MAX);  // bodies bend smoothly in slow motion: shapes between two ticks go into spare rows behind the ring
  for (int k = 0; k < VEH_MAX; k++) {
    const VehS &x = a.veh_[k], &y = b.veh_[k];
    if (x.kind < 0 || y.kind < 0 || x.gen != y.gen || x.dent == y.dent) continue;
    float u = flag[NPC_ALL + BIRD_N + k] & 1 ? g : f;
    Dent &d = gDents.d[DentPool::N + k];
    for (int n = 0; n < LN; n++) d.d[n] = lerp(x.dent >= 0 ? gDents.d[x.dent].d[n] : vec3{0, 0, 0}, y.dent >= 0 ? gDents.d[y.dent].d[n] : vec3{0, 0, 0}, u);
    o.veh_[k].dent = (int16_t)(DentPool::N + k);
  }
}
