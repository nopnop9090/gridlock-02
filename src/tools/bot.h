// GRIDLOCK '02 - somebody who plays through zombie time by himself, for tests and for the balance
#pragma once
#include <functional>

// bot survive <seconds> [fight|still|club|run]     plays until the time is up, the night is over or he is dead; one line of JSON about it
// bot career <nights> [a day's wages]                  nights one after the other, with a visit to clinic and depot in between, one line each
// All he has is the keyboard and the mouse, like everybody else, and eyes that need a moment.
void botCommands(std::function<void(bool draw)> step);
