// GRIDLOCK '02 - what the game tells the player
#include "ui/dash.h"

void Dash::clearJob() {
  goalOn = false;
  task.clear();
  timer = -1;
  countName.clear();
  countMax = 0;
  meter = -1;
}
