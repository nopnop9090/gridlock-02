// GRIDLOCK '02 - one tick of every vehicle
#pragma once
#include <vector>

#include "physics/hulls.h"
#include "physics/contacts.h"

struct Crash {
  std::vector<Shell> sh;
  std::vector<int> act;
  Contacts con;
};

// ---- one tick of every vehicle ----------------------------------------------
inline Crash crash;
