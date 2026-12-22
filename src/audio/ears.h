// GRIDLOCK '02 - what the listener hears of the world
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>

#include "core/math.h"
#include "core/random.h"
#include "map/layout.h"
#include "vehicles/vehicle.h"
#include "game/snapshot.h"
#include "audio/mixer.h"
#include "audio/audio.h"

// ---- the ears ---------------------------------------------------------------
// Once a picture this looks at the Snap on screen and writes down what can be heard from the camera: which engines, how far, behind which walls, what the place
// sounds like. It reads the live world only for things that do not move, so a replay sounds as it looks.
struct Ears {
  struct Track {
    uint32_t gen = 0;
    vec3 p, v;
    float acc = 0, load = 0, rpm = 0, crank = 0, pedal = 0, skid = 0, scrape = 0, wall = 0, score = 0, d = 0, sp = 0, still = 0, lean = 0;
    int gear = 0, horn = 0;
    bool seen = false, shift = false;
  };  // skid, scrape: fed by the diary, they die away by themselves. wall: 1 when something solid stands between. horn: 1 heard, -1 left out, 0 silent. still:
      // seconds at rest, lean: seconds of this honk, a long one is a stuck horn and always heard
  struct Person {
    int id = -1, pose = 0;
    float ph = 0, quiet = 0, cry = -1;
  };  // cry: seconds until a frightened person finds his voice, so a crowd does not scream as one
  Track tr[VEH_MAX];
  Person who[NPC_N];
  float lastT = -1, wall[6] = {60, 60, 60, 60, 60, 60}, street = .8f, strokeT = 0, screamT = 0, dive = 0;
  int tick = 0, look_ = 0, ground = 0, radioCar = -1, wasIn = -1;
  uint32_t radioGen = 0;
  int dial[VEH_MAX] = {};
  uint32_t dialGen[VEH_MAX] = {};
  bool mute = false, rode = false, wasReplay = false;
  vec3 eye, right{0, 0, 1}, lastPos;
  Rng r{606};
  // Some sounds are rationed. A few horns, voices and wings are a city; forty a minute from the same six samples are a machine. rate: per second; urgent ones
  // may run into debt.
  struct Ration {
    float n, most, rate;
    void fill(float dt) { n = std::min(most, n + rate * dt); }
    bool take(float urgent = 0) {
      if (n < 1 - urgent) return false;
      n -= 1;
      return true;
    }
  } horns{2, 2, .28f}, voices{3, 3, .55f}, wings{1, 1, .35f}, sparks{2, 2, 5}, bangs{4, 4, 9};
  Audio::Note lately[8];
  int late = 0;
  float busy = 0, airWall = 0, copT = 4;
  bool title = false, away = false;
  vec3 airP, airV;  // busy: how much has just gone off; the more, the less each new bang adds
  struct Spot {
    float g = 0, pan = 0;
  } near_[3], works;
  float grate = 0, water = 0, height = 0;
  int site = -1;

  static float fall(float d, float ref) { return 1 / (1 + (d / ref) * (d / ref)); }
  float pan(vec3 p, float soft = 3) const {
    vec3 d = p - eye;
    return clampf(dot(d, right) / (len(d) + soft), -.85f, .85f);
  }
  float hidden(vec3 p) const;
  static float reach(int s);

  void tell(const Audio::Note &q, const Snap &s, float slow, bool rp);

  void drive(Track &t, const VehS &v, float dt);

  void hear(const Snap &s, vec3 from, vec3 look, bool rp, bool paused, float rate, const std::function<bool(int)> &woman);

  void rides(Scene &o, const Snap &s, bool own, bool rp, float slow, float cold);
  static bool onBridge(vec3 p) { return p.x < BR_X0 - 60 && p.x > BR_X2 && fabsf(p.z - BR_Z) < BR_OUT && p.y > 6; }

  void people(Scene &o, const Snap &s, float dt, float slow, bool own, const std::function<bool(int)> &woman);

  void overhead(Scene &o, const Snap &s, float dt, float slow, bool own, float cold);

  void place(Scene &o, const Snap &s, bool brd, float cold);
  void survey(vec3 p);

  void wireless(Scene &o, const Snap &s, bool own, bool rp);
};

inline Ears ears;
