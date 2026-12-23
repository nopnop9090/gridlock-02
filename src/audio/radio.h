// GRIDLOCK '02 - on the air
#pragma once
#include <atomic>
#include <cstdint>
#include <memory>
#include <thread>
#include <vector>

#include "audio/band.h"

// ---- on the air -------------------------------------------------------------
// The studio works on its own thread and hands finished blocks over through a ring that needs no lock. Stations keep to the clock whether anybody listens or
// not, so coming back finds the tune further on.
struct Radio {
  enum { BLK = 1024, QN = 160 };
  struct Blk {
    int serial, n;
    float s[BLK * 2];
  };
  std::unique_ptr<Blk[]> q{new Blk[QN]};
  std::atomic<uint32_t> head{0}, tail{0};
  std::atomic<int> want{0};
  std::atomic<bool> quit{false};
  std::atomic<double> clock{0};
  std::thread th;
  bool live = false;
  bool first = true;
  double boot = 0;  // want: station in the low byte, a serial number above it
  std::unique_ptr<Band> band;
  int have = 0, v = 0, b = 0;
  std::vector<float> bar;
  size_t at = 0;
  double spent = 0;
  bool pump();
  void start(double t0);
  void stop() {
    quit = true;
    if (th.joinable()) th.join();
  }
  // Listener side, audio thread only.
  int pos = 0;
  float c[2] = {}, p[2] = {}, fr = 0, on = 0;
  bool dry = true;
  bool fetch();
  void read(float *l, float *r, int n, float step);
};
