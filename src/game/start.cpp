// GRIDLOCK '02 - where the program begins
//
//  GRIDLOCK '02  -  an open-world driving, stealing and skating game
//
//  Midtown Manhattan in the fall of 2002, a suspension bridge and a piece of New
//  Jersey. Steal any car, ride motorcycles and BMX bikes, skate the old block,
//  wreck soft-body cars, run from the police, or work through twelve jobs.
//
//  CONTROLS (always listed at the bottom of the screen; TAB shows all of them)
//    W A S D / arrows  walk, drive, ride, steer      MOUSE ... look around
//    F ............... get in, steal it, get out     G ....... skateboard on / off
//    SPACE ........... jump, handbrake, ollie, hop   SHIFT ... sprint, manual, wheelie
//    J K L U I O N M . tricks on board, BMX and motorcycle
//    J or left click . punch, swing, fire            Q or right click ... aim
//    1 2 3 4 ......... fists, bat, pistol, SMG       X ....... crouch
//    E ............... talk, buy, answer the phone, grab a bumper on the board
//    Z ............... cinematic replay of the last trick, stunt or crash
//    H horn, siren     B radio, music     V look back     C camera     R back on the wheels
//    M city map        P or ESC pause     F11 full screen (CMD F on a Mac)

#include "platform/app.h"
#include "tools/script.h"
#include "game/window.h"
#include "tools/bench.h"

int gridlock(int argc, char **argv) {
  tools::Options opt;
  if (tools::parse(argc, argv, opt)) return Bench::run(opt);
  window.run();
  return 0;
}
