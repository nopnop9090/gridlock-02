// GRIDLOCK '02 - what is kept
#include "save/save_data.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "core/random.h"
#include "vehicles/specs.h"
#include "game/snapshot.h"
#include "places/where.h"

// What fits by itself but not together.
void SaveData::mend() {
  guns |= 1;
  for (int i = 0; i < WP_N; i++)
    if (!(guns >> i & 1)) ammo[i] = mag[i] = up[i] = 0;
  kept &= guns;
  if (!(guns >> weapon & 1)) weapon = WP_FISTS;
  if (pick >= (int)rides.size()) pick = 0;
}

static_assert(TAPE_N <= 64 && JUMP_N <= 64, "a set has 64 places");

void SaveOut::put(const char *k, const std::string &v) {
  s += k;
  s += v;
  s += '\n';
}

void SaveOut::set(const char *k, uint64_t &v, int n) {
  std::string o;
  for (int i = 0; i < n; i++)
    if (v >> i & 1) o += " " + std::to_string(i);
  put(k, o);
}

void SaveOut::cars(const char *k, std::vector<std::pair<int, unsigned>> &v) {
  std::string o;
  for (auto &q : v) o += fmt(" %d 0x%06x", q.first, q.second);
  put(k, o);
}

bool SaveIn::next(double &v) {
  char *e;
  v = strtod(p, &e);
  if (e == p || (*e && !isspace((unsigned char)*e)) || !(fabs(v) < 1e300)) return false;
  p = e;
  return true;
}

void SaveIn::set(const char *k, uint64_t &v, int n) {
  if (!mine(k)) return;
  v = 0;
  for (double q; next(q);)
    if (q >= 0 && q < n && q == floor(q)) v |= 1ull << (int)q;
}

void SaveIn::cars(const char *k, std::vector<std::pair<int, unsigned>> &v) {
  if (!mine(k)) return;
  v.clear();
  for (double a, b; v.size() < 32 && next(a) && next(b);)
    if (a >= 0 && a < VK_N && b >= 0 && b <= 0xffffff) v.push_back({(int)a, (unsigned)b});
}

void SaveIn::names(const char *k, std::vector<std::string> &v) {
  if (!mine(k)) return;
  std::string o;
  while (*p && (*p <= 32 || *p == 127)) p++;
  for (; *p && o.size() < 48; p++)
    if (*p >= 32 && *p < 127) o += *p;
  if (!o.empty() && v.size() < 200 && std::find(v.begin(), v.end(), o) == v.end()) v.push_back(o);
}
