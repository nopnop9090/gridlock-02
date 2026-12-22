// GRIDLOCK '02 - the HUD: figures, keys, dials
#include "night/night_hud.h"
#include "ui/hud.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "render/view.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "map/roads.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "physics/hulls.h"
#include "skate/skater.h"
#include "player/player.h"
#include "player/player_step.h"
#include "ui/ink.h"
#include "ui/ink_draw.h"
#include "ui/key_sheet.h"

Hud::Fx Hud::ol(float w, unsigned c, float drop) {
  Fx f;
  f.ol = w;
  f.oc = C(c);
  f.drop = drop;
  return f;
}

bool Hud::project(vec3 p, float &x, float &y) const {
  const float *m = VP.m;
  float w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
  if (w < .1f) return false;
  vec3 c = xform(VP, p);
  x = (c.x / w * .5f + .5f) * ink.W;
  y = (.5f - c.y / w * .5f) * ink.H;
  return true;
}

int Hud::guide(int mode, int veh) {
  return mode == PM_BOARD  ? GU_BOARD
         : mode == PM_CAR  ? GU_CAR
         : mode == PM_SWIM ? GU_SWIM
         : mode == PM_BIKE ? (veh >= 0 && cars.v[veh].s().cls == VC_BICYCLE ? GU_BMX : GU_MOTO)
                           : GU_FOOT;
}

// ---- figures that roll like a meter's ---------------------------------------
float Hud::digitW(Face f, float z) {
  float w = 0;
  for (char c = '0'; c <= '9'; c++) w = std::max(w, ink.gl[f][c - 32].adv * z);
  return w;
}

float Hud::roll(Face f, float z, float xr, float y, double v, vec4 c, const Fx &fx, const char *sign) {  // right-aligned; returns the width
  float dw = digitW(f, z), x = xr, h = z * .98f;
  v = std::max(0.0, v);
  int n = 1;
  for (double p = 10; p <= v && n < 9; p *= 10) n++;
  ink.y0 = y - z * .52f;
  ink.y1 = y + z * .52f;
  double p = 1;
  for (int i = 0; i < n; i++, p *= 10) {
    if (i && i % 3 == 0) {
      float w = ink.width(f, z, ",");
      x -= w;
      ink.y1 = y + z;
      ink.text(f, z, x, y, c, ",", -1, fx);
      ink.y1 = y + z * .52f;
    }
    double q = v / p;
    int d = (int)fmod(q, 10);
    float u = (float)(q - floor(q));
    u = i ? std::max(0.f, (u - 1 + (float)(1 / p)) * (float)p) : u;
    x -= dw;
    char a[2] = {(char)('0' + d), 0}, b[2] = {(char)('0' + (d + 1) % 10), 0};
    bool blank = i == n - 1 && d == 0 && n > 1;
    if (!blank) ink.text(f, z, x + dw * .5f, y - h * u, c, a, 0, fx);
    if (u > .004f) ink.text(f, z, x + dw * .5f, y + h * (1 - u), c, b, 0, fx);
  }
  ink.y0 = -1e9f;
  ink.y1 = 1e9f;
  if (*sign) {
    x -= ink.width(f, z, sign) + z * .06f;
    ink.text(f, z, x, y, c, sign, -1, fx);
  }
  return xr - x;
}

void Hud::segments(float x, float y, float w, float h, float v, int n, vec4 on, vec4 off) {
  float s = w / n, g = 2.6f, k = h * .42f;
  for (int i = 0; i < n; i++) {
    float a = x + i * s, u = sat(v * n - i);
    auto part = [&](float p, float q, vec4 c) {
      float l = lerp(a, a + s - g, p), r = lerp(a, a + s - g, q);
      ink.poly({{l + k, y}, {r + k, y}, {r, y + h}, {l, y + h}}, c);
    };
    if (u < 1) part(u, 1, off);
    if (u > .02f) part(0, u, on);
  }
}  // a bar of slanted pieces

// ---- text with keycaps in it: "Press F to get in", or [SPACE] anywhere ------
bool Hud::isKey(const std::string &w, const std::string &before) {
  static const char *big[] = {"SPACE", "SHIFT", "TAB", "ENTER", "ESC", "WASD", "CTRL"};
  for (auto k : big)
    if (w == k) return true;
  if (w.size() != 1 || !(isupper((unsigned char)w[0]) || isdigit((unsigned char)w[0]))) return false;
  static const char *cue[] = {"press", "hold", "tap", "hit", "or", "and", "use", "with", "then"};
  std::string b;
  for (char c : before)
    if (isalpha((unsigned char)c)) b += (char)tolower(c);
  for (auto k : cue)
    if (b == k) return true;
  return before.size() == 1 && isKey(before, "press") && !isdigit((unsigned char)w[0]);
}

std::vector<std::vector<Hud::Tok>> Hud::set(float z, const std::string &s, float room) {
  std::vector<std::vector<Tok>> o(1);
  std::string w, before;
  float x = 0;
  auto put = [&] {
    if (w.empty()) return;
    bool br = w.size() > 2 && w[0] == '[' && w.find(']') != std::string::npos;
    std::string tail, k = w;
    if (before.empty() && w.size() == 2 && w[1] == ':' && isupper((unsigned char)w[0])) {
      k = w.substr(0, 1);
      br = true;
    } else if (br) {
      size_t e = w.find(']');
      tail = w.substr(e + 1);
      k = w.substr(1, e - 1);
    } else
      while (!k.empty() && strchr(".,:;!?)", k.back())) {
        tail = k.back() + tail;
        k.pop_back();
      }
    bool key = br || isKey(k, before);
    Tok q{key ? k : w, key, key ? ink.keyW(k, z * .74f) + z * .1f : ink.width(FN_BODY, z, w)};
    if (x > 0 && x + q.w > room) {
      o.push_back({});
      x = 0;
    }
    o.back().push_back(q);
    x += q.w + z * .26f;
    if (key && !tail.empty()) {
      o.back().push_back({tail, false, ink.width(FN_BODY, z, tail)});
      x += o.back().back().w;
    }
    before = k;
    w.clear();
  };
  for (size_t i = 0; i < s.size(); i++) {
    const char c = i == 3 && s[1] == ':' ? (char)toupper(s[3]) : s[i];
    if (c == ' ')
      put();
    else
      w += c;
  }
  put();
  return o;
}

float Hud::lineW(const std::vector<Tok> &l, float z) {
  float w = 0;
  for (auto &q : l) w += q.w + z * .26f;
  return std::max(0.f, w - z * .26f);
}

void Hud::lay(const std::vector<Tok> &l, float x, float y, float z, vec4 c, const Fx &fx) {
  for (auto &q : l) {
    if (q.key)
      ink.key(x, y, q.s, z * .74f);
    else
      ink.text(FN_BODY, z, x, y, c, q.s, -1, fx);
    x += q.w + z * .26f;
  }
}

// ---- the strip of keys, and the whole list ----------------------------------
float Hud::strip(float cx, float y, float room, const std::vector<KeyRow> &row, float z) {
  const float gap = 15;
  auto wide = [&](const KeyRow &r) { return ink.keysW(r.k, z) + 6 + ink.width(FN_BODY, z * 1.2f, r.d) + gap; };
  const KeyRow last{"TAB", "All keys"};
  float w = wide(last) - gap;
  std::vector<KeyRow> show;
  for (auto &r : row) {
    float q = wide(r);
    if (w + q > room - 28) break;
    w += q;
    show.push_back(r);
  }
  show.push_back(last);
  ink.plate(cx - w * .5f - 14, y - 15, w + 28, 30, .72f, 8);
  take(cx - w * .5f - 14, y - 15, w + 28, 30);
  float x = cx - w * .5f;
  for (auto &r : show) {
    x += ink.keys(x, y, r.k, z) + 6;
    ink.text(FN_BODY, z * 1.2f, x, y, C(Ink::PAPER), r.d);
    x += ink.width(FN_BODY, z * 1.2f, r.d) + gap;
  }
  return w;
}

// Fills a box with a mode's keys in columns; returns the height used.
float Hud::list(int g, float x, float y, float w, float h, float z, bool draw) {
  const KeySheet &k = keySheet(g);
  const float rh = z * 1.5f, hh = z * 1.75f;
  size_t rows = 0;
  for (auto &q : k.all) rows += q.row.size();
  int cols = rows > 11 ? 3 : 2;
  float cw = w / cols, X = x, Y = y, low = y;
  int col = 0;
  float total = 0;
  for (auto &q : k.all) total += hh + q.row.size() * rh + 8;
  float want = total / cols + rh;
  for (auto &q : k.all) {
    float need = hh + q.row.size() * rh;
    if (Y > y && col < cols - 1 && (Y + need * .62f > y + want || Y + need > y + h)) {
      col++;
      X = x + col * cw;
      Y = y;
    }
    if (draw) {
      ink.text(FN_STEN, z * .98f, X, Y + hh * .42f, C(Ink::CAB), q.name);
    }
    Y += hh;
    float kw = 0;
    for (auto &r : q.row) kw = std::max(kw, ink.keysW(r.k, z * .74f));
    kw = std::max(kw, z * 2.6f);
    for (auto &r : q.row) {
      if (draw) {
        ink.keys(X, Y + rh * .42f, r.k, z * .74f);
        ink.fit(FN_BODY, z, X + kw + 10, Y + rh * .42f, C(Ink::PAPER), r.d, cw - kw - 26);
      }
      Y += rh;
    }
    Y += 8;
    low = std::max(low, Y);
  }
  return low - y;
}

void Hud::sheet(int g, float a) {  // the panel behind TAB
  if (a < .01f) return;
  Ink::Dim d(ink, a);
  const float w = std::min(ink.W - 64, 900.f), x = (ink.W - w) * .5f, top = 122 + 10 * (1 - a), h = list(g, 0, 0, w - 56, 400, 16, false) + 74;
  const KeySheet &k = keySheet(g);
  ink.plate(x, top, w, h, .92f, 12);
  ink.checkRow(x + 12, top + 54, w - 24, 3.6f, .85f);
  ink.icon(k.icon, x + 40, top + 29, 32, C(Ink::CAB));
  ink.text(FN_STEN, 30, x + 66, top + 29, C(Ink::PAPER), k.name);
  float q = x + w - 26 - ink.width(FN_BODY, 15, "Hide");
  ink.text(FN_BODY, 15, q, top + 29, C(Ink::PAPER, .8f), "Hide");
  ink.key(q - 8 - ink.keyW("TAB", 12), top + 29, "TAB", 12);
  list(g, x + 28, top + 72, w - 56, 400, 16);
  take(x, top, w, h);
}

// ---- the corner that says how you are doing ---------------------------------
void Hud::corner(float dt) {
  const float xr = ink.W - 28;
  float y = 24;
  if ((double)hero.cash != cashFrom && fabs((double)hero.cash - cashFrom) > .5) {
    gain = (long)((double)hero.cash - cashFrom);
    cashFrom = (double)hero.cash;
    cashT = 0;
  }
  cashT += dt;
  cash = chase(cash, (double)hero.cash, dt, 30);
  if (hero.hp < hpA - .004f) hurtT = 0;
  hurtT += dt;
  hpA = damp(hpA, hero.hp, 7, dt);
  // weapon sticker
  if (hero.weapon != weapWas) {
    weapWas = hero.weapon;
    weapT = 0;
  }
  weapT += dt;
  {
    float pop = 1 + .22f * sat(1 - weapT * 4);
    Ink::Turn r(ink, xr - 32, y + 32, .075f, pop);
    ink.shade(xr - 65, y, 66, 68, 13, 6, C(0, .45f));
    ink.box(xr - 64, y, 64, 64, 13, C(0xffffff));
    ink.box(xr - 60.5f, y + 3.5f, 57, 57, 10, C(Ink::CAB), C(0xf09a12), 2.2f, C(Ink::NIGHT));
    ink.icon(WEAPON[hero.weapon].icon, xr - 32, y + 32, 43, C(Ink::NIGHT));
  }
  if (isGun(hero.weapon)) {
    int n = arsenal.rounds(hero.weapon);
    ink.text(FN_STEN, 23, xr - 3, y + 62, C(n > 0 ? 0xffffff : Ink::STOP), fmt("%d", n), 1, ol(2.6f, Ink::NIGHT, 1));
  }
  // time and money, on a soft shade that keeps them readable over bright signs
  ink.shade(xr - 196, y - 2, 132, 62, 30, 44, C(Ink::NIGHT, .15f));
  ink.shade(xr - 166, y + 68, 168, hero.heat > .05f ? 56 : 26, 14, 30, C(Ink::NIGHT, .15f));
  float x = xr - 78;
  int m = (int)(fmodf(gEnv.hour + 24, 24.f) * 60), hh = m / 60 % 12;
  std::string clk = fmt("%d:%02d %s", hh ? hh : 12, m % 60, m >= 720 ? "PM" : "AM");
  const float ga = cashT < 2.6f && gain ? sat(cashT * 8) * sat((2.6f - cashT) * 5) : 0;
  {
    Ink::Dim d(ink, 1 - ga);
    ink.text(FN_DIN, 25, x, y + 11, C(Ink::PAPER), clk, 1, ol(2, Ink::NIGHT, 1));
    ink.icon(gEnv.rain > .1f ? IC_RAIN : gEnv.night() > .5f ? IC_MOON : IC_SUN, x - ink.width(FN_DIN, 25, clk) - 15, y + 10.5f, 18, C(Ink::PAPER), ol(1.8f));
  }  // what came in or went out takes the place of the clock for a moment
  bool up = gain > 0;
  float fl = sat(1 - cashT / 1.2f);
  vec3 cc = lerp(rgb(Ink::PAPER), rgb(up ? Ink::GO : Ink::STOP), fl);
  roll(FN_STEN, 37, x, y + 43, cash, {cc.x, cc.y, cc.z, 1}, ol(2.6f, Ink::NIGHT, 2), "$");
  if (ga > 0)
    ink.text(FN_STEN, 23, x, y + 9 + 6 * (1 - sat(cashT * 6)), C(up ? Ink::GO : Ink::STOP, ga), std::string(up ? "+$" : "-$") + commas(labs(gain)), 1,
             ol(2.4f, Ink::NIGHT, 1));
  // health and armour
  y += 80;
  const float bw = 156;
  auto bar = [&](int icon, float v, unsigned on, float h, bool warn) {
    float q = xr - bw;
    ink.shade(q - 27, y - 5, bw + 31, h + 10, 6, 5, C(0, .34f));
    bool hot = warn && fmodf(t, .5f) < .25f;
    ink.icon(icon, q - 16, y + h * .5f, h + 6, C(hot ? 0xffffff : on), ol(1.8f));
    segments(q, y, bw - h * .42f, h, v, 12, C(hot ? 0xffffff : on), C(Ink::NIGHT, .74f));
    y += h + 8;
  };
  bar(IC_HEART, hpA, 0xff5546, 11.5f, hero.hp < .28f || hurtT < .3f);
  nightHud.bite(xr - bw, y - 19.5f, bw - 5, 11.5f);
  if (hero.armor > .005f) bar(IC_SHIELD, hero.armor, 0x86c8ff, 11.5f, false);
  if (hero.stamina < .97f && !hero.riding()) {
    ink.box(xr - bw, y - 2, bw, 4, 2, C(Ink::NIGHT, .7f));
    ink.box(xr - bw, y - 2, bw * hero.stamina, 4, 2, C(Ink::CAB));
    y += 9;
  }
  // wanted
  int st = hero.stars();
  if (st > starsWas) {
    starK = 1;
    wantT = 0;
  }
  if (!st && starsWas && player.black() < .5f) clearT = 0;
  starsWas = st;
  wantT += dt;
  clearT += dt;
  starK = damp(starK, 0, 4, dt);
  coolT = hero.heat < heatWas - 1e-6f ? 0 : coolT + dt;
  heatWas = hero.heat;
  heatA = damp(heatA, st ? 1.f : 0.f, 6, dt);
  if (heatA > .02f) {
    bool lost = coolT < .3f, off = lost && fmodf(t, .62f) > .34f;
    for (int i = 0; i < 5; i++) {
      bool on = i >= 5 - st;
      float z = 25 + (on ? 12 * starK : 0), sx = xr - 13 - (4 - i) * 28.f;
      ink.icon(IC_STAR, sx, y + 15, z, on ? C(off ? 0x8a6a22 : 0xffc531, heatA) : C(0x35323c, .62f * heatA), ol(on ? 2.6f : 1.8f, Ink::NIGHT, on ? 1.5f : 0),
               on ? .06f * sinf(t * 3 + i) : 0);
    }
    y += 34 * heatA;
  }
  y += nightHud.kits(xr, y);
  y += nightHud.later(xr, y);
  take(xr - 205, 16, 220, y - 12);
  cornerY = y;
}

// ---- the instrument on the right when riding --------------------------------
void Hud::dial(const Snap &s, float dt) {
  const Vehicle *c = s.veh >= 0 && s.veh < VEH_MAX ? &cars.v[s.veh] : nullptr;
  bool on = c && c->on && (s.mode == PM_CAR || s.mode == PM_BIKE);
  dialA = damp(dialA, on ? 1.f : 0.f, 9, dt);
  if (on && (s.veh != dialVeh || c->gen != dialGen)) {
    dialVeh = s.veh;
    dialGen = c->gen;
    dialName = c->s().name;
    nameT = 0;
  }
  if (!on) {
    if (s.mode != PM_ENTER) dialVeh = -1;
  }
  nameT += dt;
  if (dialA < .02f || !c || !c->on) return;
  const VehSpec &q = c->s();
  const float r = 84, cx = ink.W - 28 - r, cy = ink.H - 28 - r + 50 * (1 - dialA), mph = len(c->v) * 2.237f;
  bool pedal = q.cls == VC_BICYCLE;
  Ink::Dim dim(ink, dialA);
  int top = pedal ? 40 : (int)ceilf(q.vmax * 2.237f * 1.08f / 20) * 20, step = top > 160 ? 40 : top > 60 ? 20 : 10;
  const float a0 = PI * .76f, sp = PI * 1.48f;
  needle = damp(needle, mph, 14, dt);
  ink.shade(cx - r - 5, cy - r - 2, 2 * r + 10, 2 * r + 12, r + 6, 9, C(0, .45f));
  ink.disc(cx, cy, r + 5, C(Ink::NIGHT, .92f));
  ink.disc(cx, cy, r, C(0x1b1920, .90f));
  ink.ring(cx, cy, r + 3.4f, 1.3f, C(Ink::CAB, .95f));
  if (!pedal) {
    float red = c->kind < VK_SPORTBIKE    ? FEEL[c->kind].red
                : c->kind == VK_SPORTBIKE ? 11500.f
                : c->kind == VK_CHOPPER   ? 5600.f
                                          : 8200.f,
          u = sat(c->rpm / red);
    ink.arc(cx, cy, r - 5, 6, a0, a0 + sp * .86f, C(0x3a3741));
    ink.arc(cx, cy, r - 5, 6, a0 + sp * .86f, a0 + sp, C(0x7a2318));
    ink.arc(cx, cy, r - 5, 6, a0, a0 + sp * std::min(u, .86f), C(Ink::PAPER));
    if (u > .86f) ink.arc(cx, cy, r - 5, 6, a0 + sp * .86f, a0 + sp * u, C(Ink::STOP));
  }
  for (int v = 0; v <= top; v += step / 2) {
    float a = a0 + sp * v / top;
    bool big = v % step == 0;
    vec2 d{cosf(a), sinf(a)}, o{cx, cy};
    ink.line(o + d * (r - 11.f), o + d * (big ? r - 20.f : r - 16.f), big ? 2.2f : 1.4f, C(Ink::PAPER, big ? .95f : .55f));
    if (big) ink.text(FN_DIN, 14.5f, cx + d.x * (r - 31), cy + d.y * (r - 31), C(Ink::PAPER, .92f), fmt("%d", v), 0);
  }
  {
    float a = a0 + sp * sat(needle / top);
    vec2 d{cosf(a), sinf(a)}, n{-d.y, d.x}, o{cx, cy};
    ink.poly({o - d * 12.f + n * 3.2f, o + d * (r - 14.f) + n * .9f, o + d * (r - 14.f) - n * .9f, o - d * 12.f - n * 3.2f}, C(Ink::STOP));
    ink.disc(cx, cy, 9, C(0x2b2932), 1.4f, C(0x5b5762));
  }
  ink.text(FN_STEN, 35, cx, cy + 35, C(0xffffff), fmt("%.0f", mph), 0, ol(2.4f, 0x1b1920));
  ink.text(FN_CAPS, 10.5f, cx, cy + 57, C(Ink::CAB), "MPH", 0);
  if (!pedal) {
    float back = dot(c->v, c->fwd());
    std::string g = back < -.6f ? "R" : len(c->v) < .4f && c->thr == 0 ? "N" : fmt("%d", c->gear);
    ink.box(cx - 10, cy + 65, 20, 18, 4, C(back < -.6f ? Ink::STOP : Ink::CAB));
    ink.text(FN_CAPS, 14, cx, cy + 74.5f, C(Ink::NIGHT), g, 0);
  }
  if (q.cls == VC_CAR)
    shape(*c, cx - r - 37, cy + 42);
  else if (c->health < .75f && !pedal)
    ink.icon(c->health < .3f ? IC_FLAME : IC_WRENCH, cx - r - 20, cy + 62, 24,
             C(c->health < .3f && fmodf(t, .4f) < .2f ? 0xffffff
               : c->health < .3f                      ? Ink::STOP
                                                      : Ink::CAB),
             ol(2));
  take(cx - r - 8, cy - r - 8, 2 * r + 40, 2 * r + 40);
  if (q.cls == VC_CAR) take(cx - r - 60, cy, 60, 100);
}

// The car from above: each part takes the colour of its state.
void Hud::shape(const Vehicle &c, float cx, float cy) {
  const float L = clampf(c.s().half.x * 11.5f, 27, 42), B = clampf(c.s().half.z * 14.5f, 12, 17);
  bool wag = c.kind == VK_VAN || c.kind == VK_TRUCK || c.kind == VK_BUS;
  ink.shade(cx - B - 9, cy - L - 9, 2 * B + 18, 2 * L + 18, 12, 6, C(0, .34f));
  ink.box(cx - B - 7, cy - L - 7, 2 * B + 14, 2 * L + 14, 10, C(Ink::NIGHT, .80f));
  auto worn = [&](float x0, float x1, float z0, float z1) {
    float m = 0;
    for (int i = 0; i < LX; i++)
      for (int j = 0; j < LY; j++)
        for (int k = 0; k < LZ; k++) {
          float x = (float)i / (LX - 1), z = (float)k / (LZ - 1);
          if (x >= x0 && x <= x1 && z >= z0 && z <= z1) m = std::max(m, len(c.d[(i * LY + j) * LZ + k]));
        }
    return sat(m / .5f);
  };
  auto col = [&](float w, int part) {
    bool gone = part >= 0 && (c.broken >> part & 1);
    if (gone) return C(Ink::STOP, .30f);
    vec3 q = w < .5f ? lerp(rgb(0xc9c3b4), rgb(Ink::CAB), w * 2) : lerp(rgb(Ink::CAB), rgb(Ink::STOP), w * 2 - 1);
    return vec4{q.x, q.y, q.z, 1};
  };
  float f0 = cy - L, h = L * (wag ? .30f : .58f), k = L * (wag ? .06f : .34f);
  ink.poly({{cx - B * .8f, f0 + 2}, {cx + B * .8f, f0 + 2}, {cx + B * .94f, f0 + h - 1}, {cx - B * .94f, f0 + h - 1}}, col(worn(.72f, 1, 0, 1), VP_HOOD));
  ink.poly({{cx - B * .94f, cy + L - k + 1}, {cx + B * .94f, cy + L - k + 1}, {cx + B * .86f, cy + L - 1}, {cx - B * .86f, cy + L - 1}},
           col(worn(0, .25f, 0, 1), VP_TRUNK));
  float y0 = f0 + h + 1, y1 = cy + L - k - 1;
  ink.poly({{cx - B, y0}, {cx - B * .62f, y0 + 3}, {cx - B * .62f, y1 - 3}, {cx - B, y1}}, col(worn(.25f, .75f, 0, .2f), VP_DOOR_FL));
  ink.poly({{cx + B * .62f, y0 + 3}, {cx + B, y0}, {cx + B, y1}, {cx + B * .62f, y1 - 3}}, col(worn(.25f, .75f, .8f, 1), VP_DOOR_FR));
  ink.box(cx - B * .52f, y0 + 4, B * 1.04f, y1 - y0 - 8, 3, Ink::lit(col(worn(.35f, .65f, .3f, .7f) * .8f, -1), .8f));
  for (int i = 0; i < 4; i++) {
    bool gone = c.broken >> (VP_WHEEL_FL + i) & 1;
    float x = cx + (i & 1 ? B + 1 : -B - 4), y = i < 2 ? cy - L * .60f : cy + L * .62f;
    ink.box(x, y - 5, 3, 10, 1.4f, C(gone ? Ink::STOP : 0xc9c3b4, gone && fmodf(t, .5f) < .25f ? .3f : 1));
  }
  if (c.lights & VL_FIRE || c.health < .3f) ink.icon(IC_FLAME, cx, cy - L * .55f, 25, C(fmodf(t, .36f) < .18f ? 0xffffff : 0xff7a1f), ol(2.2f));
}

// ---- where you are, and what you got into -----------------------------------
std::string Hud::address(const char *n, vec3 p) {
  std::string s = n;
  if (!s.empty() && isdigit((unsigned char)s[0]) && s.find("ST") != std::string::npos) s = (p.x < avX(A5) ? "W " : "E ") + s;
  return s;
}

void Hud::place(const Snap &s, float dt) {
  askT -= dt;
  if (askT <= 0) {
    askT = .25f;
    distNew = districtAt(s.pos);
    streetNew = address(gMap.nameAt(s.pos), s.pos);
    if (distNew == DS_PARK || streetNew == DS_NAME[distNew]) streetNew.clear();
    if (distNew != dist || streetNew != street)
      newT += .25f;
    else
      newT = 0;
    if (newT > .6f || dist < 0) {
      if (distNew != dist) distT = 0;
      if (streetNew != street && !streetNew.empty()) streetT = 0;
      dist = distNew;
      street = streetNew;
      newT = 0;
    }
  }
  distT += dt;
  streetT += dt;
  float y = ink.H - 28 - 168 - 26;
  float a = sat(distT * 3) * sat((5.2f - distT) * 1.5f), b = sat(streetT * 4) * sat((4 - streetT) * 1.8f);
  if (b > .01f && !street.empty()) {
    Ink::Dim d(ink, b);
    float w = ink.width(FN_DIN, 19, street, .04f) + 24, x = 30 - 16 * (1 - sat(streetT * 4));
    ink.shade(x - 1, y - 12, w + 2, 27, 4, 4, C(0, .4f));
    ink.box(x, y - 13, w, 26, 4, C(Ink::SIGN), {0, 0, 0, -1}, 1.6f, C(0xeaf4ec));
    Fx f;
    f.track = .04f;
    ink.text(FN_DIN, 19, x + 12, y + .5f, C(0xffffff), street, -1, f);
    take(x, y - 13, w, 26);
  }
  if (a > .01f && dist >= 0) {
    const float up = b > .01f ? 1.f : 0.f;
    lift = a < .3f ? up : damp(lift, up, 16, dt);
    y -= 32 * lift;
    std::string n = DS_NAME[dist];
    Fx f = ol(2.8f, Ink::NIGHT, 2);
    f.track = .02f;
    Ink::Turn r(ink, 30, y, -.03f);
    ink.text(FN_MARK, 30, 30 - 20 * (1 - sat(distT * 3)), y, C(0xffffff, a), n, -1, f);
    take(28, y - 24, ink.width(FN_MARK, 30, n, .02f), 42);
  }
  if (nameT < 3.6f && dialA > .1f) {
    float q = sat(nameT * 4) * sat((3.6f - nameT) * 2.4f), z = 29;
    const std::string &n = dialName;
    float w = ink.width(FN_MARK, z, n), x = ink.W - 30, yy = ink.H - 28 - 168 - 30;
    Ink::Dim d(ink, q);
    Ink::Turn r(ink, x, yy, -.045f);
    {
      Ink::Turn back(ink, x - 6 - w * .5f, yy, PI);
      ink.brush(x - w - 108, yy - 25, w + 162, 50, C(Ink::CAB), .61f, .98f * smooth(0, .22f, nameT));
    }
    ink.text(FN_MARK, z, x - 6, yy, C(Ink::NIGHT), n, 1);
    take(x - w - 26, yy - 26, w + 40, 54);
  }
}

// ---- meters around the rider ------------------------------------------------
void Hud::balance(float cx, float cy, float r, float b, bool side, const char *lo, const char *hi) {  // arc over the head for grinds, beside the body for manuals
  const float mid = side ? 0 : -PI / 2, span = side ? -.80f : .92f;
  auto ang = [&](float q) { return mid + q * span; };
  auto seg = [&](float rad, float th, float p, float q, vec4 c) {
    float u = ang(p), v = ang(q);
    ink.arc(cx, cy, rad, th, std::min(u, v), std::max(u, v), c);
  };
  seg(r, 17, -1.05f, 1.05f, C(Ink::NIGHT, .72f));
  seg(r, 8, -1, -.72f, C(Ink::STOP));
  seg(r, 8, .72f, 1, C(Ink::STOP));
  seg(r, 8, -.71f, -.42f, C(Ink::CAB));
  seg(r, 8, .42f, .71f, C(Ink::CAB));
  seg(r, 8, -.41f, .41f, C(Ink::GO));
  float n = clampf(b, -1, 1);
  seg(r, 27, n - 4.4f / r, n + 4.4f / r, C(Ink::NIGHT));
  seg(r, 23, n - 2.2f / r, n + 2.2f / r, C(0xffffff));
  for (int k = 0; k < 2; k++) {
    float g = ang(k ? 1.25f : -1.25f), w = ink.keyW(k ? hi : lo, 14);
    bool hot = k ? b < -.28f : b > .28f;
    Ink::Dim d(ink, hot ? 1.f : .62f);
    ink.key(cx + cosf(g) * r - w * .5f, cy + sinf(g) * r, k ? hi : lo, 14, hot && fmodf(t, .24f) < .15f ? Ink::CAB : Ink::PAPER);
  }  // the key that saves you lights up
}

void Hud::around(const Skater &k, const Snap &s) {
  float px, py, hx, hy;
  if (project(s.pos + vec3{0, .95f, 0}, px, py) && project(s.pos + vec3{0, 2.25f, 0}, hx, hy)) {
    float r = clampf(py - hy, 78, 140);
    px = clampf(px, ink.W * .28f, ink.W * .72f);
    if (k.st == SK_GRIND || k.tow >= 0) balance(px, std::max(py, r + 40), r, k.bal, false, "A", "D");
    if (k.manual) balance(px, py, r * .95f, k.mBal, true, "S", "W");
  }
  if (s.mode == PM_BOARD && k.charging && k.st != SK_AIR && project(s.boardP, px, py)) {
    float q = k.crouch, w = 84;
    bool full = q > .98f;
    py = std::min(py + 26, ink.H - 200);
    ink.box(px - w / 2 - 3, py - 7, w + 6, 14, 7, C(Ink::NIGHT, .74f));
    if (q > .05f) ink.box(px - w / 2, py - 4, w * q, 8, 4, C(full ? (fmodf(t, .2f) < .1f ? 0xffffff : Ink::CAB) : Ink::PAPER));
  }
}
