// GRIDLOCK '02 - the game's side of the sound
#include "audio/audio.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <string>
#include <thread>
#include <utility>

#include "platform/audio.h"
#include "core/random.h"
#include "core/keys.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "audio/synth.h"
#include "audio/foley.h"
#include "audio/tape.h"
#include "audio/mouth.h"
#include "audio/noises.h"
#include "audio/band.h"
#include "audio/radio.h"
#include "audio/mixer.h"

void Audio::push(const Ev &e) {
  uint32_t h = head.load(std::memory_order_relaxed);
  if (h - tail.load(std::memory_order_acquire) >= QN) return;
  ring[h % QN] = e;
  head.store(h + 1, std::memory_order_release);
}

void Audio::tune(int st) {
  station = st;
  tuned = gTime;
  radio.want.store(++serial << 8 | st, std::memory_order_release);
}

// The B key: the next station at the wheel, the tape on or off anywhere else.
void Audio::button() {
  if (hero.riding() && hero.veh >= 0 && cars.v[hero.veh].s().cls != VC_BICYCLE) {
    tune((station + 1) % ST_N);
    play(SX_CLICK, .25f, 0, 1.3f);
  } else
    music = !music;
}

// Hands the work of making every sound to a few threads and returns at once; each kind can be heard as soon as it is done.
void Audio::prepare() {
  if (begun) return;
  begun = true;
  born = std::chrono::steady_clock::now();
  left = SX_N + 3;
  int n = std::max(3, std::min(8, (int)std::thread::hardware_concurrency() - 2));
  for (int i = 0; i < n; i++)
    crew.emplace_back([this] {
      for (int k; (k = job++) < SX_N + 3;) {
        make(k);
        if (--left == 0) genMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - born).count();
      }
    });
}

void Audio::make(int k) {
  if (k == 0) {
    Tape t;
    t.build();
    song = std::move(t.out);
    songUp.store(true, std::memory_order_release);
  } else if (k < 3) {
    murmur(k - 1);
    if (++halves == 2) talkUp.store(true, std::memory_order_release);
  } else {
    k -= 3;
    auto t0 = std::chrono::steady_clock::now();
    Noises f;
    f.nz = Hiss(777 + k * 131);
    f.r = Rng(31 + k);
    bank[k] = f.get(k);
    up[k].store(true, std::memory_order_release);
    cost[k] = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
  }
}

// Many people talking at once (two loops, one for each ear) and one person talking to another (a low and a high voice). The words are nonsense.
void Audio::murmur(int half) {
  static const char *B[] = {"b'a", "d'e", "g'o", "m'I", "n'U", "s'o", "t'e", "k'a", "l'u", "r'i",
                            "w'e", "y'a", "f'o", "T'I", "v'e", "h'A", "S'u", "z'O", "p'E", "C'i"};
  static const char *E[] = {"", "n", "s", "m", "t", "l", "N", "r", "", ""};
  Rng r(71 + half);
  auto line = [&](int n) {
    std::string s;
    for (int i = 0; i < n; i++) {
      const char *b = B[r.i(20)];
      s += r.chance(.35f) ? b : std::string(1, b[0]) + b[2];
      s += E[r.i(10)];
      if (r.chance(.4f)) s += ' ';
    }
    return s;
  };
  auto lay = [&](Wave &w, float at, const Wave &x) {
    size_t i0 = (size_t)(at * SR);
    for (size_t i = 0; i < x.size(); i++) w[(i0 + i) % w.size()] += x[i];
  };  // loops: what runs over the end begins again at the start
  for (int k = 0; k < 2; k++) {
    Mouth m(900 + half * 10 + k);
    Wave w((size_t)((k ? 13.f : 7.3f - half * .6f) * SR), 0.f);
    const float D = w.size() / SR;
    const int crowd = k ? 1 : 11;
    for (int c = 0; c < crowd; c++) {
      bool hi = k ? half == 1 : r.chance(.5f);
      Mouth::Voice q{hi ? r.r(185, 255) : r.r(95, 145), hi ? r.r(1.12f, 1.2f) : r.r(.92f, 1.04f), r.r(.95f, 1.35f), .05f, 1.5f};
      float t = k ? .1f : r.r(0, 1.5f);
      while (t < D - (k ? 1.7f : 0)) {
        Wave x((size_t)(4 * SR), 0.f);
        float e = m.say(x, 0, line(3 + r.i(9)).c_str(), q, r.r(.5f, 1));
        lay(w, t, x);
        t += e + r.r(.25f, k ? 1.6f : .9f);
      }
    }
    float s = 0;
    for (float x : w) s += x * x;
    s = .11f / sqrtf(s / w.size() + 1e-9f);
    for (float &x : w) x = tanhf(x * s * .9f);
    babble[k * 2 + half] = std::move(w);
  }
}

void Audio::start() {
  prepare();
  radio.start((double)(time(nullptr) % 90000));
  unit = audioStart(SR, feed, this);
}

void Audio::stop() {
  if (unit) {
    audioStop(unit);
    unit = nullptr;
  }
  job = SX_N + 3;
  join();
  radio.stop();
}
