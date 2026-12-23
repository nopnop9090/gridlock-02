// GRIDLOCK '02 - what people say
#pragma once

// ---- what people say --------------------------------------------------------
// One table for each situation. Life::speak picks a line nobody nearby is using and that has not been heard lately.
struct Lines {
  const char *const *v;
  int n;
};

extern const Lines L_NEAR;
extern const Lines L_BUMP;
extern const Lines L_GASP;
extern const Lines L_CHEER;
extern const Lines L_STUNT;
extern const Lines L_WATCH;
extern const Lines L_DODGE;
extern const Lines L_HORN;
extern const Lines L_CRASH;
extern const Lines L_LOOK;
extern const Lines L_ROAD;
extern const Lines L_GUN;
extern const Lines L_BOOM;
extern const Lines L_FIGHT;
extern const Lines L_ANGRY;
extern const Lines L_HURT;
extern const Lines L_RISE;
extern const Lines L_JACKED;
extern const Lines L_JACKBIKE;
extern const Lines L_JACKBUS;
extern const Lines L_JACKTRUCK;
extern const Lines L_JACKCOP;
extern const Lines L_YANK;
extern const Lines L_COPS;
extern const Lines L_AIMED;
extern const Lines L_FLEE;
extern const Lines L_PHONE;
extern const Lines L_CHAT;
extern const Lines L_TOURIST;
extern const Lines L_BIZ;
extern const Lines L_WALK;
extern const Lines L_VEND;
extern const Lines L_BUY;
extern const Lines L_HAIL;
extern const Lines L_PAPER;
extern const Lines L_PIC;
extern const Lines L_JOG;
extern const Lines L_DOG;
extern const Lines L_RAIN;
extern const Lines L_NIGHT;
extern const Lines L_PARK;
extern const Lines L_BRIDGE;
extern const Lines L_JERSEY;
extern const Lines L_DANCE;
extern const Lines L_STARE;
extern const Lines L_THANKS;
extern const Lines L_SPLASH;
