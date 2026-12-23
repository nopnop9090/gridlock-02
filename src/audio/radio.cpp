// GRIDLOCK '02 - on the air
#include "audio/radio.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <thread>

#include "audio/studio.h"
#include "audio/band.h"

// Studio side: makes and queues one block. Returns false when there is nothing to do.
bool Radio::pump() {
  const int w = want.load(std::memory_order_acquire), st = w & 255;
  if (st == ST_OFF || st == ST_TAPE) return false;
  uint32_t h = head.load(std::memory_order_relaxed);
  if (h - tail.load(std::memory_order_acquire) >= QN) return false;
  if (w != have) {
    have = w;
    if (!band) band.reset(new Band);
    band->wipe();
    static const int8_t LEAD[ST_N] = {0, 14, 28, 26, 30, 0, 0, 0};
    double into, now = clock.load() + st * 61.7;
    Band::tune(st, now + boot, v, b, into);
    if (first && LEAD[st]) {
      boot += (LEAD[st] - b) * (double)Band::barLen(st, v) - into;
      Band::tune(st, now + boot, v, b, into);
    }
    first = false;  // the very first tune comes on just before its chorus
    band->bar(st, v, b, bar);
    at = std::min(bar.size() / 2, (size_t)(into * 44100));
  }
  if (at >= bar.size() / 2) {
    Band::Form f = Band::form(st, v);
    if (++b >= f.bars + f.brk) {
      b = 0;
      v = (v + 1) % 12;
    }
    band->bar(st, v, b, bar);
    at = 0;
  }
  Blk &o = q[h % QN];
  o.serial = w;
  o.n = (int)std::min<size_t>(BLK, bar.size() / 2 - at);
  memcpy(o.s, &bar[at * 2], o.n * 2 * sizeof(float));
  at += o.n;
  head.store(h + 1, std::memory_order_release);
  return true;
}

void Radio::start(double t0) {
  boot = t0;
  live = true;
  th = std::thread([this] {
    while (!quit)
      if (!pump()) std::this_thread::sleep_for(std::chrono::milliseconds((want & 255) == ST_OFF ? 30 : 8));
  });
}

bool Radio::fetch() {
  const int w = want.load(std::memory_order_relaxed);
  for (;;) {
    uint32_t t = tail.load(std::memory_order_relaxed);
    if (t == head.load(std::memory_order_acquire)) return false;
    Blk &k = q[t % QN];
    if (k.serial != w || pos >= k.n) {
      pos = 0;
      tail.store(t + 1, std::memory_order_release);
      continue;
    }
    c[0] = k.s[pos * 2];
    c[1] = k.s[pos * 2 + 1];
    pos++;
    return true;
  }
}

void Radio::read(float *l, float *r, int n, float step) {
  if (!live)
    while (pump()) {
    }
  for (int i = 0; i < n; i++) {
    fr += step;
    while (fr >= 1) {
      fr -= 1;
      p[0] = c[0];
      p[1] = c[1];
      if (!fetch()) {
        dry = true;
        c[0] *= .98f;
        c[1] *= .98f;
      } else if (dry) {
        dry = false;
        on = 0;
      }
    }
    on += (1 - on) * .002f;
    l[i] = (p[0] + (c[0] - p[0]) * fr) * on;
    r[i] = (p[1] + (c[1] - p[1]) * fr) * on;
  }
}
