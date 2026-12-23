// GRIDLOCK '02 - zombie time: when it comes, how it runs, when it ends. The reason is THE BIJAN. Nobody says more than that.
#pragma once

#include <string>

#include "../core/keys.h"
#include "../core/math.h"
#include "../core/random.h"

struct Snap;
struct View;

// Ordinary time is DAY, whatever the clock says: dusk alone brings nobody. Zombie time is started by hand or by the timer, and it brings its own darkness.
enum NightPhase { NP_DAY, NP_DUSK, NP_HUNT, NP_FRENZY, NP_DAWN };
enum NightWhy { NW_HAND, NW_TIMER, NW_TIME_UP, NW_DEATH, NW_SCRIPT };

struct Night {
  NightPhase phase = NP_DAY;
  float t = 0;         // seconds in this phase
  float left = 0;      // seconds of zombie time left, 0 in ordinary time
  float dark = 0;      // 0..1 how far the blackness has come, for sky, lamps and picture
  float dread = 0;     // 0..1 how near THE BIJAN is; swells and ebbs, drives picture, sound and the horde
  float heat = 0;      // 0..1 how hard it is by now: grows during a night and from one night to the next
  int nights = 0;      // survived so far
  int kills = 0;       // tonight
  bool on() const { return phase == NP_DUSK || phase == NP_HUNT || phase == NP_FRENZY; }
  bool hunting() const { return phase == NP_HUNT || phase == NP_FRENZY; }  // the dead are about
  void begin(NightWhy why);
  void end(NightWhy why);
  void step(float dt);  // once per tick, only while the game is played
  // A zombie has died by the player's doing. kind: ZomKind, weapon: Weapon, WP_MOLOTOV for any fire, WP_GRENADE for any blast, -1 for cars, head: killed by a hit to the head
  void killed(int kind, vec3 p, int weapon, bool head);

  // ---- what the player can set. The lists hold minutes ----
  static constexpr int EVERY[] = {0, 5, 10, 15, 20, 30, 45, 60}, LENGTH[] = {3, 5, 8, 12, 15};
  inline static const int EVERY_N = 8, LENGTH_N = 5, GORE_N = 3;
  int every = 3, length = 1, gore = 2;  // the first two are places in the lists; every 0: never by itself. gore: 0 ash and dust only, 1 some, 2 all of it

  // ---- until the next one, and what this one has brought ----
  float next = 15 * 60;    // seconds of ordinary play until the timer starts it
  float total = 300;       // how long this zombie time was meant to be
  float hold = 0;          // 0..1 how long the key has been held, for the ring on the screen
  bool lived = false;      // he has seen one: wounds no longer close by themselves
  bool worn = false;       // the last one was lost: the first treatment afterwards is nearly free
  int streak = 0, best = 0, heads = 0;
  int byKind[9] = {};      // tonight's, by ZomKind
  float streakT = 0;
  long cash = 0;           // earned tonight, so far
  int xp = 0;
  float card = 0;          // seconds the card with the results has been up, 0 when it is not
  int rankWas = 0;
  bool lost = false;       // how the last one ended
  int bonus = 0;
  float times() const { return 1 + std::min(4, streak / 5) * .5f; }  // what the streak makes of every reward
  static constexpr float DUSK = 14, DAWN = 12, STREAK = 6.5f, CARD = 16;
  float untilNext() const { return EVERY[every] && phase == NP_DAY ? next : -1; }
  void rearm() { next = EVERY[every] * 60.f; }
  std::string blocked() const;   // why it cannot begin just now, "" when it can
  bool ask(NightWhy why);        // begins it, or says why not
  void keys(const Input &in, float dt);  // the player's own keys: hold to begin, medkit
  void died();                   // the player has been killed: in zombie time that is the end of it
  void clear();                  // a game is loaded or begun: back to ordinary time at once
  void jump(int p);              // straight to a phase, for tests
  float fix = -1, fixHeat = -1;  // dread and heat held at a value, for tests

 private:
  Rng r{666};
  float from = 0, way = 0, waitT = 0, swell = 0, surge = 0, surgeT = 40, sirenT = 0, warned = 99;
  int lines = 0;
  void go(NightPhase p);
  void hush(float dt);           // people, police and traffic leave, and come back
  void clock();
};
inline Night night;
