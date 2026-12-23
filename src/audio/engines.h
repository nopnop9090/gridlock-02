// GRIDLOCK '02 - engines
#pragma once
#include <cstdint>

#include "vehicles/specs.h"
#include "audio/synth.h"

// ---- engines ----------------------------------------------------------------
// An engine is a train of explosions blown down a pipe. Each cylinder fires at its own place in the two turns of the crank, a little stronger or weaker than
// its neighbours; the pulse is rounded by the valve (sharper with the throttle open), rings in the exhaust, and leaves through the silencer. Uneven firing
// gives a V8 its burble and a V-twin its limp.
struct MotorSpec {
  int cyl;
  float at[8];
  int bank;
  float uneven, idle, red;  // at: when each cylinder fires, 0..1 over two turns. bank: bit set = second exhaust pipe. uneven: how much the cylinders differ
  float pipe, back, shut, open, silOff, silOn;  // pipe: length in milliseconds there and back, and how much returns. shut, open: corner of the pulse in Hz off
                                                // and on the throttle. sil: corner of the silencer
  float body, bodyG, intake, intakeG, knock, knockF, whine, teeth, lope, rasp,
      gain;  // resonance of the box, roar of the air filter, rattle and its pitch, gear whine and its order, wandering idle, distortion
};

extern const MotorSpec MOTOR[VK_N];

struct Motor {
  enum { CAP = 1024 };
  float ph = 0, carry[2] = {}, p1[2] = {}, p2[2] = {}, ret[2] = {}, line[2][CAP] = {}, tilt[8] = {}, env = 0, kn = 0, s1 = 0, s2 = 0, dc = 0, walk = 0, wob = 0;
  int w = 0, k = 0;
  Svf box, air, tap, shell;
  Hiss nz{4711};
  void reset(uint32_t seed);
  void run(const MotorSpec &m, float *o, int n, float r0, float r1, float load, float g0, float g1, float dop);
};
