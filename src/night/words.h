// GRIDLOCK '02 - what is said, sprayed and broadcast about it. Nobody explains anything.
#pragma once

#include "../people/lines.h"

extern const Lines L_NIGHTFALL;  // while everybody runs home
extern const Lines L_RUMOUR;     // ordinary days, before the first one and after a few

#define WORDS(name) \
  extern const char *const name[]; \
  extern const int name##_N;
WORDS(W_RADIO_SOON)
WORDS(W_RADIO_BEGIN)
WORDS(W_RADIO_NIGHT)
WORDS(W_RADIO_DAWN)
WORDS(W_SENSE)    // what he feels when it comes nearer: no speaker
WORDS(W_PAGER)    // number unknown
WORDS(W_LOST)     // under the headline when the night has been lost
WORDS(W_WON)
#undef WORDS
