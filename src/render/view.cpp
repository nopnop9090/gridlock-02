// GRIDLOCK '02 - one camera, and the light and weather it looks through
#include "render/view.h"

#include <cmath>

#include "core/math.h"

// Towards the sun (or, half a day behind it, the moon) as seen from the turned Manhattan grid in late summer: it sets over New Jersey. In the afternoon it
// lags a little to the south, so that it still reaches into the cross streets.
vec3 Env::orb(float hour, float dec) {
  float ha = (hour - 12.9f) * PI / 12, la = 40.7f * PI / 180;
  dec *= PI / 180;
  float up = sinf(la) * sinf(dec) + cosf(la) * cosf(dec) * cosf(ha), east = -cosf(dec) * sinf(ha),
        north = cosf(la) * sinf(dec) - sinf(la) * cosf(dec) * cosf(ha),
        g = (29 + (dec > 0 ? 38 * smooth(12.5f, 16.5f, hour) * smooth(19.8f, 17.3f, hour) : 0)) * PI / 180;
  return norm(vec3{east * cosf(g) - north * sinf(g), up, -(north * cosf(g) + east * sinf(g))});
}
