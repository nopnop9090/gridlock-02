// GRIDLOCK '02 - the game's side of the sound
#pragma once
#include <atomic>
#include <chrono>
#include <cstdint>
#include <thread>
#include <vector>

#include "core/math.h"
#include "core/keys.h"
#include "world/solids.h"
#include "game/snapshot.h"
#include "audio/synth.h"
#include "audio/band.h"
#include "audio/mixer.h"

// ---- the game's side of the sound -------------------------------------------
// Runs on the main thread. Every sound the simulation asks for is written into a diary with its time and place; once a picture the new entries are placed
// around the camera and handed to the mixer (45h_ears). A replay reads the same entries again at its own pace.
struct Audio : Mixer {
  enum Where { AT_HERO, AT_PLACE, AT_SCREEN };
  struct Note {
    float t = 0;
    vec3 p;
    float vol = 0, pan = 0, pitch = 1;
    int16_t sfx = 0;
    int8_t where = 0;
  };
  enum { NOTES = 2048 };  // AT_SCREEN: menus and money, no place in the world and not part of a replay
  std::vector<Note> note = std::vector<Note>(NOTES);
  long notes = 0, told = 0;
  std::vector<std::thread> crew;
  std::atomic<int> job{0}, left{1};
  bool begun = false;
  int serial = 0;
  float tuned = -99, genMs = 0;  // tuned: when the dial was last touched

  // Sounds the player makes himself, or that belong to the screen. Volume 1 is loud.
  void play(int sfx, float vol = 1, float pan = 0, float pitch = 1) {
    bool ui = sfx == SX_BANK || sfx == SX_CASH || sfx == SX_STAR || sfx == SX_TAPE || (sfx >= SX_PAGER && sfx <= SX_CHECKPOINT) || sfx == SX_HITMARK ||
              (sfx >= SX_ALERT && sfx <= SX_NIGHT_UI);
    jot({gTime, hero.p, vol, pan, pitch, (int16_t)sfx, (int8_t)(ui ? AT_SCREEN : AT_HERO)});
  }
  // Sounds that happen somewhere. vol is how loud it is from a few steps away; distance, direction, walls and the time sound takes to arrive are worked out
  // here.
  void at(int sfx, vec3 p, float vol = 1, float pitch = 1) {
    if (vol > .01f && dot(p - hero.p, p - hero.p) < 700 * 700) jot({gTime, p, vol, 0, pitch, (int16_t)sfx, AT_PLACE});
  }
  // A footfall at speed v on a kind of ground.
  void step(int surf, bool wet, float v) { play(stepSfx(surf, wet), .21f + .045f * v, 0, .94f + .012f * v); }
  static int stepSfx(int surf, bool wet) {
    return wet ? SX_STEP_WET : surf == SF_METAL ? SX_STEP_METAL : surf == SF_WOOD ? SX_STEP_WOOD : surf == SF_GRASS || surf == SF_DIRT ? SX_STEP_SOFT : SX_STEP;
  }
  void jot(const Note &q) { note[notes++ % NOTES] = q; }
  void push(const Ev &e);

  // The dial. Station 0 is off, the last one is the skate tape.
  const char *stationName() const { return ST_NAME[station]; }
  const char *stationStyle() const { return ST_STYLE[station]; }
  void tune(int st);
  void button();

  void prepare();
  void make(int k);
  std::atomic<int> halves{0};
  float cost[SX_N] = {};
  std::chrono::steady_clock::time_point born;
  void murmur(int half);
  bool settled() const { return left <= 0; }
  void join() {
    for (auto &t : crew) t.join();
    crew.clear();
  }
  void render(float *L, float *Rr, int n) {
    while (!unit && !settled()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    Mixer::render(L, Rr, n);
  }  // offline: waits for the sounds to be made
  // The device is told 44.1 kHz and converts them to whatever it runs at, also when the player plugs in something else.
  static void feed(void *self, float *l, float *r, int n) { ((Audio *)self)->Mixer::render(l, r, n); }
  void start();
  void stop();
  ~Audio() { stop(); }
};

inline Audio snd;
