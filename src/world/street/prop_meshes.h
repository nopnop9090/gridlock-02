// GRIDLOCK '02 - the loose things of the street
#pragma once
#include <functional>
#include <vector>

#include "core/math.h"
#include "render/paint.h"
#include "world/kit.h"

// Signs collected and packed tightly, tallest first, into whole sheets of the atlas. A painting function runs once to measure, once per sheet to paint, and
// once more to hand out the UVs.
struct Kit::Sheet {
  struct Item {
    int w, h, page, x, y;
  };
  inline static const int W = 2040;
  std::vector<Item> it;
  std::vector<int> high;
  std::vector<vec4> uv;
  size_t k = 0;
  int pass = -1;
  Paint *to = nullptr;
  vec4 add(int w, int h, const std::function<void(Paint &)> &fn);
  void layout(int first);
};
