// GRIDLOCK '02 - names of the sounds, filters and noise
// Every sound is synthesised at start-up or live. One-shots, voices and the 48-bar
// boom-bap tape are rendered into memory by worker threads at start-up;
// engines, tyres, sirens, wheels, grinds, water, weather and the city are
// generated live in the audio callback, which never locks, allocates
// or does unbounded work. The radio stations are played by a small studio
// on a thread of its own, a bar ahead of what is heard.
#pragma once
#include <cmath>
#include <cstdint>
#include <vector>

enum Sfx {
  SX_POP,
  SX_LAND,
  SX_CATCH,
  SX_PUSH,
  SX_CLANK,
  SX_SCRAPE,
  SX_BAIL,
  SX_SPLASH,
  SX_CHEER,
  SX_HORN,
  SX_WHOOSH,
  SX_TAPE,
  SX_FLUTTER,
  SX_BANK,
  SX_CURB,
  SX_SHOUT,
  SX_OOH,
  SX_JOINT,
  SX_DROP,
  SX_CRASH,
  SX_THUD,
  SX_SCRAPE_CAR,
  SX_GLASS,
  SX_BOOM,
  SX_SHOT,
  SX_SMG,
  SX_PUNCH,
  SX_SWING,
  SX_DOOR,
  SX_START,
  SX_SHIFT,
  SX_SKID,
  SX_CASH,
  SX_STAR,
  SX_RICO,
  SX_RELOAD,
  SX_BELL,
  SX_CLICK,
  SX_SCREAM,
  SX_STEP,
  SX_STEP_SOFT,
  SX_STEP_METAL,
  SX_STEP_WOOD,
  SX_STEP_WET,
  SX_STROKE,
  SX_DEBRIS,
  SX_AIRBRAKE,
  SX_BACKFIRE,
  SX_WHISTLE,
  SX_TAXI,
  SX_GULL,
  SX_PIGEON,
  SX_BIRD,
  SX_FERRY,
  SX_JACKHAMMER,
  SX_HAMMER,
  SX_SAW,
  SX_THUNDER,
  SX_BARK,
  SX_PAGER,
  SX_PASSED,
  SX_FAILED,
  SX_CHECKPOINT,
  SX_SPRAY,
  SX_BLOWER,
  SX_BLOWOUT,
  SX_CHATTER,
  SX_SHUTTER,
  SX_PHONE,
  // destruction/ (audio/breakage.cpp)
  SX_BREAK_BRICK,
  SX_BREAK_STONE,
  SX_BREAK_WOOD,
  SX_BREAK_METAL,
  SX_TIMBER,
  SX_LEAK,
  // weapons/, rendered in audio/weapon_sounds.cpp. The ones up to SX_NAIL are shots: they carry far and echo between the houses
  SX_MAGNUM,
  SX_SHOTGUN,
  SX_AUTOSHOT,
  SX_RIFLE,
  SX_HUNTING,
  SX_MINIGUN,
  SX_THUMP,
  SX_ROCKET,
  SX_NAIL,
  SX_BLAST,     // a hand grenade; SX_BOOM is a car
  SX_FWOOM,     // petrol catching fire
  SX_ARC,
  SX_FLAME,     // this and the next three: grains, asked for again before they have faded
  SX_SAW_IDLE,
  SX_SAW_REV,
  SX_SPIN,
  SX_PUMP,
  SX_SHELL,
  SX_CLIP_OUT,
  SX_CLIP_IN,
  SX_BOLT,
  SX_CYLINDER,
  SX_PIN,
  SX_BOUNCE,
  SX_CASING,
  SX_CHOP,
  SX_HITMARK,
  // the dead (audio/zombie_voices.cpp)
  SX_Z_GROAN,
  SX_Z_GROWL,
  SX_Z_SCREECH,
  SX_Z_SCREAM,
  SX_Z_GURGLE,
  SX_Z_ROAR,
  SX_Z_HOWL,
  SX_Z_MURMUR,
  SX_Z_HERALD,
  SX_Z_DIE,
  SX_Z_BITE,
  SX_Z_FLESH,
  SX_Z_RIP,
  SX_Z_BONE,
  SX_Z_POP,
  SX_Z_ARMOR,
  SX_Z_HAMMER,
  SX_Z_SHUFFLE,
  SX_Z_LID,
  SX_Z_EARTH,
  // night/, rendered in audio/night_sounds.cpp. SX_ALERT up to SX_NIGHT_UI belong to the screen
  SX_ALERT,      // three notes of our own, falling
  SX_POWERDOWN,
  SX_DAWN,
  SX_RANKUP,
  SX_TILL,
  SX_TASK,       // something new to do, or done
  SX_NIGHT_UI = SX_TASK,
  SX_STATIC,
  SX_WHISPER,
  SX_THREAT,     // it has turned round
  SX_WAIL,       // a siren on a roof far away
  SX_MEDKIT,
  SX_COUGH,
  SX_SHOPBELL,
  SX_ROLLDOWN,
  SX_GENERATOR,  // a grain of one that runs
  SX_N
};

inline bool isShotSound(int s) { return s == SX_SHOT || s == SX_SMG || (s >= SX_MAGNUM && s <= SX_NAIL); }

struct Svf {  // state-variable filter, stable while its cutoff moves
  float s1 = 0, s2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;
  Svf &set(float f, float q, float sr = 44100);
  float bp(float x);
  float lp(float x) {
    bp(x);
    return s2;
  }
  float hp(float x);
};

struct Hiss {
  uint32_t s;
  explicit Hiss(uint32_t q = 12345) : s(q) {}
  float operator()();
};

inline float osc(float cycles) {
  float x = cycles - floorf(cycles + .5f);
  float y = x * (8 - 16 * fabsf(x));
  return y * (.775f + .225f * fabsf(y));
}  // sine of a phase in turns

typedef std::vector<float> Wave;
