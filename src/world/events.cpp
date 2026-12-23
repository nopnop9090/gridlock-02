// GRIDLOCK '02 - what just happened, for everybody who listens
#include "world/events.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "core/math.h"
#include "render/view.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "world/solids.h"
#include "world/world.h"

// ---- what just happened -----------------------------------------------------
// After dark: pools of warm light under the lantern posts nearest the camera. The posts are baked into the tiles; each leaves an emitter of kind 5 at its bell.
void lanternLights(vec3 eye) {
  if (!gEnv.lamps()) return;
  std::vector<std::pair<float, vec3>> v;
  for (auto &e : W.emit)
    if (e.kind == 5) {
      float d = len(e.p - eye);
      if (d < 75) v.push_back({d, e.p});
    }
  size_t n = std::min<size_t>(v.size(), 12);
  std::partial_sort(v.begin(), v.begin() + n, v.end(), [](auto &a, auto &b) { return a.first < b.first; });
  for (size_t i = 0; i < n; i++) R.light(v[i].second, vec3{1.f, .80f, .52f} * (2.2f * smooth(75, 55, v[i].first)), 13);
}
