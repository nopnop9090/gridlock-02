// GRIDLOCK '02 - menus, options, title and credits
#include "night/night.h"
#include "night/night_hud.h"
#include "night/progress.h"
#include "night/shop_pages.h"
#include "ui/front.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "platform/gl.h"
#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/program.h"
#include "render/view.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "ui/canvas.h"
#include "map/layout.h"
#include "world/world.h"
#include "game/snapshot.h"
#include "ui/dash.h"
#include "audio/synth.h"
#include "audio/mixer.h"
#include "audio/audio.h"
#include "skate/skater.h"
#include "skate/skater_step.h"
#include "player/player.h"
#include "player/player_step.h"
#include "replay/replay_edit.h"
#include "places/where.h"
#include "places/places.h"
#include "missions/missions.h"
#include "missions/side_jobs.h"
#include "ui/ink.h"
#include "ui/ink_draw.h"
#include "ui/key_sheet.h"
#include "ui/hud.h"
#include "ui/hud_tricks.h"
#include "ui/chart.h"
#include "ui/chart_views.h"
#include "save/save_data.h"
#include "save/saves.h"
#include "ui/tally.h"

void Front::point(float x, float y) {
  vec2 q{x * ink.H * ink.pw / std::max(1, ink.ph), y * ink.H};
  if (len(q - mouse) > .3f) {
    mouse = q;
    moved = true;
  }
}  // x and y as shares of the picture

// ---- a flight over the city -------------------------------------------------
const std::vector<Front::Leg> &Front::legs() {
  static const std::vector<Leg> L = {
      {{-812, 21, 420}, {-742, 33, -150}, {-330, 74, 90}, {-140, 92, -420}, .92f, 18.75f, 13},  // up the Hudson, past the ship and the piers
      {{bwayX(330) + 6, 9, 372}, {bwayX(60), 26, 96}, {bwayX(60) - 2, 32, 60}, {bwayX(-160) - 8, 34, -170}, 1.05f, 21.3f, 12},  // Times Square after dark
      {{-452, 60, -694}, {-905, 80, -728}, {-900, 58, -775}, {-1500, 72, -772}, .95f, 18.95f, 13},                              // the bridge, into the sunset
      {{505, 74, -1290}, {600, 112, -960}, {620, 66, -700}, {700, 84, 100}, .90f, 18.4f, 12},  // the park and the wall of towers behind it
      {{1120, 34, 384}, {700, 11, 381}, {500, 26, 380}, {-300, 34, 376}, .82f, 18.9f, 12}};    // 42nd Street, straight into the sun
  return L;
}

// Called once per frame on the title. Cuts happen in the dark, where a moment's wait for the new surroundings does not show.
View Front::fly(float dt) {
  const auto &L = legs();
  legT += dt;
  if (leg < 0 || legT >= L[leg].len) {
    leg = (leg + 1) % (int)L.size();
    legT = 0;
    const Leg &l = L[leg];
    focus = {(l.e0.x + l.a0.x) * .5f, 0, (l.e0.z + l.a0.z) * .5f};
    gEnv.hour = l.hour;
    W.stream(focus, {0, 0, 0}, true);
  }
  const Leg &l = L[leg];
  float u = legT / l.len, w = u + .06f * sinf(u * TAU);
  View v;
  v.eye = lerp(l.e0, l.e1, w);
  v.at = lerp(l.a0, l.a1, w) + vec3{0, 1.2f * sinf(t * .5f), 0};
  v.fov = l.fov;
  v.roll = .012f * sinf(t * .37f);
  v.fade = sat(legT * 1.5f) * sat((l.len - legT) * 1.8f);
  vec3 d = norm(flat(v.at - v.eye));
  focus = flat(v.eye) + d * std::min(70.f, len(flat(v.at - v.eye)) * .5f);
  gEnv.hour = l.hour;
  return v;
}

void Front::leave() {
  title = false;
  leg = -1;
  gEnv.hour = startHour;
  W.stream(hero.p, {0, 0, 0}, true);
  hud.t = hud.playT = 0;
  hud.guideWas = -1;
}  // from the title into the game

// ---- what the options do ----------------------------------------------------
void Front::apply(float dt) {
  t += dt;
  if (!sky) return;
  auto to = [&](float &v, float w, float k) { v = v < w ? std::min(w, v + k * dt) : std::max(w, v - k * dt); };
  to(gEnv.rain, sky == 2 ? .85f : 0, .25f);
  to(gEnv.wet, sky == 2 ? 1.f : 0, sky == 2 ? .10f : .03f);
  to(gEnv.fog, sky == 3 ? .75f : 0, .15f);
}

void Front::option(int i, int d) {
  static const float H[] = {6.2f, 9, 12.5f, 16, 18.4f, 21.3f, .5f};
  if (!d) d = 1;
  tick_(d > 0 ? 1.8f : 1.5f);
  switch (i) {
    case 0:
      snd.music = !snd.music;
      break;
    case 1:
      shake = !shake;
      break;
    case 2:
      invert = !invert;
      break;
    case 3:
      gain = (gain + d + 5) % 5;
      break;
    case 4: {
      float &h = title ? startHour : gEnv.hour;
      h = H[(dayPart(h) + d + 7) % 7];
    } break;
    case 5:
      sky = (sky + d + 4) % 4;
      break;
    case 6:
      night.every = (night.every + d + Night::EVERY_N) % Night::EVERY_N;
      night.rearm();
      break;
    case 7:
      night.length = (night.length + d + Night::LENGTH_N) % Night::LENGTH_N;
      break;
    case 8:
      night.gore = (night.gore + d + Night::GORE_N) % Night::GORE_N;
      break;
  }
}

std::string Front::optValue(int i) const {
  static const char *D[] = {"DAWN", "MORNING", "NOON", "AFTERNOON", "GOLDEN HOUR", "NIGHT", "MIDNIGHT"}, *S[] = {"AS IT COMES", "CLEAR", "RAIN", "FOG"},
                    *G[] = {"SLOW", "EASY", "NORMAL", "QUICK", "FAST"}, *B[] = {"DUST AND ASH", "SOME", "ALL OF IT"};
  if (i == 6) return Night::EVERY[night.every] ? fmt("EVERY %d MIN", Night::EVERY[night.every]) : "BY HAND ONLY";
  if (i == 7) return fmt("%d MIN", Night::LENGTH[night.length]);
  if (i == 8) return B[night.gore];
  return i == 0   ? snd.music ? "ON" : "OFF"
         : i == 1 ? shake ? "ON" : "OFF"
         : i == 2 ? invert ? "ON" : "OFF"
         : i == 3 ? G[gain]
         : i == 4 ? D[dayPart(title ? startHour : gEnv.hour)]
                  : S[sky];
}

// ---- handling. Returns what the game should do ------------------------------
std::vector<std::pair<const char *, int>> Front::items() const {
  if (!title)
    return {{"RESUME", 0}, {"MAP", 1}, {night.on() ? "IT IS NIGHT NOW" : "START ZOMBIE TIME", 8}, {"CONTROLS", 2},
            {"STATS", 3},  {"OPTIONS", 4}, {!asked ? "QUIT" : saves.lost ? "QUIT AND LOSE IT?" : "SAVE AND QUIT?", 5}};
  if (saves.held.begun()) return {{"CONTINUE", 6}, {asked ? "START OVER?" : "NEW GAME", 7}, {"CONTROLS", 2}, {"OPTIONS", 4}, {"QUIT", 5}};
  return {{"PLAY", 0}, {"CONTROLS", 2}, {"OPTIONS", 4}, {"QUIT", 5}};
}

// The small print under an entry of the column.
std::string Front::note(int id) const {
  if (page != HOME) return "";
  if (id == 6) return Saves::line(saves.held);
  if (id == 8 && sel == 2) {
    if (night.on()) return fmt("%d:%02d until it is light.", (int)night.left / 60, (int)night.left % 60);
    const std::string w = night.blocked();
    return !w.empty() ? w.substr(0, 1) + [&] {
      std::string s = w.substr(1);
      for (char &c : s) c = (char)tolower(c);
      return s;
    }() + "." : fmt("%d minutes. Clinics and depots close. Or hold %s in the street.", Night::LENGTH[night.length], ink.mark("Y").c_str());
  }
  if (!asked) return "";
  if (id == 7) return "The new game takes the place of the saved one.";
  if (id == 5 && !title)
    return saves.lost          ? "The save file cannot be written on this computer."
           : missions.cur >= 0 ? "The job you are on starts over next time."
                               : "Next time you start at home, with all you have.";
  return "";
}

void Front::go(Page p) {
  page = p;
  pageT = 0;
  opt = 0;
  asked = false;
  if (p == KEYS) tab = title ? GU_FOOT : hud.guide(hero.mode, hero.veh) % GU_N;
}

void Front::openPause() {
  title = false;
  direct = false;
  sel = 0;
  go(HOME);
  hud.help = false;
}

void Front::openMap(bool fromGame) {
  hud.book[Hud::L_MAP].done = true;
  title = false;
  direct = fromGame;
  go(CHART);
  chart.open(hero.p);
  mouse = {-1, -1};
}

void Front::enter(Page p) {
  title = false;
  direct = called = true;
  go(p);
  shopPages.enter(p == DEPOT_);
  mouse = {-1, -1};
}

int Front::over() const {
  for (auto &s : spots)
    if (mouse.x >= s.x && mouse.x < s.x + s.w && mouse.y >= s.y && mouse.y < s.y + s.h) return s.id;
  return -1;
}

Front::Act Front::steer(Input &in, float dt) {
  pageT += dt;
  const bool mv = moved, ck = click;
  const float wh = wheel;
  moved = click = false;
  wheel = 0;
  bool ok = in.hit[K_OK] || (in.hit[K_OLLIE] && page != CHART) || (in.hit[K_ACT] && page != CHART),
       esc = in.hit[K_PAUSE] || (page != HOME && page != CHART && in.hit[K_HELP]);
  int dy = in.hit[K_DOWN] - in.hit[K_UP], dx = in.hit[K_RIGHT] - in.hit[K_LEFT];
  Act act = NOTHING;
  if (in.hit[K_MUSIC]) option(0, 1);
  int at = over();
  if (page == DEPOT_ || page == CLINIC_) {
    static const Key N[8] = {K_1, K_2, K_3, K_4, K_5, K_6, K_7, K_8};
    int num = -1;
    for (int i = 0; i < 8; i++)
      if (in.hit[N[i]]) num = i;
    if (!shopPages.steer(page == DEPOT_, in, at, mv, ck, num)) return NOTHING;
    in.down[K_OLLIE] = false;
    page = HOME;
    return RESUME;
  }
  if (page == CHART) {
    if (esc || in.hit[K_METHOD] || in.hit[K_HELP]) {
      tick_(1.3f);
      if (direct) return RESUME;
      go(HOME);
      return NOTHING;
    }
    if (in.hit[K_RESET]) {
      chart.look = {hero.p.x, hero.p.z};
      chart.cur = {ink.W * .5f, ink.H * .5f};
    }
    vec2 m{(float)(in.down[K_RIGHT] - in.down[K_LEFT]), (float)(in.down[K_DOWN] - in.down[K_UP])};
    int s = chart.steer(dt, m, (float)(in.down[K_ACT] - in.down[K_Q]), wh, mouse, mv, press, ck, in.hit[K_OK] || in.hit[K_OLLIE]);
    if (s) snd.play(SX_CLICK, .5f, 0, s == 1 ? 1.2f : .8f);
    return NOTHING;
  }
  if (page == HOME) {
    auto it = items();
    int n = (int)it.size();
    if (dy) {
      sel = (sel + dy + n) % n;
      asked = false;
      tick_();
    }
    if (mv && at >= 0 && at < n && at != sel) {
      sel = at;
      asked = false;
      tick_();
    }
    sel = std::min(sel, n - 1);
    if (ck && at >= 0 && at < n) {
      asked = asked && at == sel;
      sel = at;
      ok = true;
    }
    if (esc && !title) return RESUME;
    if (esc) asked = false;
    if (ok) {
      in.down[K_OLLIE] = false;
      snd.play(SX_TAPE, .35f, 0, 1.5f);
      switch (it[sel].second) {
        case 0:
          act = RESUME;
          break;
        case 1:
          openMap(false);
          break;
        case 2:
          go(KEYS);
          break;
        case 3:
          go(STATS);
          break;
        case 4:
          go(OPTIONS);
          break;
        case 8:
          if (night.ask(NW_HAND)) act = RESUME;
          break;
        case 6:
          saves.resume();
          act = RESUME;
          break;
        case 7:
          if (asked) {
            saves.anew();
            act = RESUME;
          }
          asked = true;
          break;
        default:
          quit = title || asked;
          asked = true;
      }
    }
    return act;
  }
  if (page == KEYS) {
    if (dx) {
      tab = (tab + dx + GU_N) % GU_N;
      tick_();
    }
    if (ck && at >= 100 && at < 100 + GU_N) {
      tab = at - 100;
      tick_();
    }
  }
  if (page == OPTIONS) {
    if (dy) {
      opt = (opt + dy + OPT_N) % OPT_N;
      tick_();
    }
    if (mv && at >= 200 && at < 200 + OPT_N) opt = at - 200;
    if (dx)
      option(opt, dx);
    else if (ok)
      option(opt, 1);
    else if (ck && at >= 200 && at < 200 + OPT_N) {
      opt = at - 200;
      option(opt, mouse.x < valueX ? -1 : 1);
    }
  }
  if (esc || (ck && at == 99) || (page != OPTIONS && ok)) {
    go(HOME);
    tick_(1.3f);
  }
  return NOTHING;
}

// ---- how it looks -----------------------------------------------------------
void Front::foot(const std::vector<KeyRow> &r) {
  float x = 60, y = ink.H - 36;
  for (auto &e : r) {
    x += ink.keys(x, y, e.k, 13) + 8;
    ink.text(FN_BODY, 16, x, y, C(Ink::PAPER), e.d, -1, Hud::ol(1.6f));
    x += ink.width(FN_BODY, 16, e.d) + 22;
  }
}

void Front::logo(float x, float y, float z, float in) {  // the name of the game
  Ink::Turn r(ink, x, y, -.045f);
  const float w = ink.width(FN_STEN, z, "GRIDLOCK"), a = sat(in * 2);
  ink.spray(x + w + z * .72f, y - z * .02f, z * 1.30f, C(Ink::STOP, a), .35f);
  ink.spray(x + w + z * 1.5f, y + z * .34f, z * .62f, C(Ink::STOP, .9f * a), .8f);
  ink.brush(x - z * .28f, y - z * .60f, w + z * .62f, z * 1.16f, C(Ink::NIGHT, .88f * a), .58f, .99f * smooth(0, .45f, in));
  Ink::Fx f;
  f.ol = z * .052f;
  f.oc = C(Ink::NIGHT);
  f.drop = z * .055f;
  f.wear = z * .011f;
  f.low = C(0xf08c12);
  ink.text(FN_STEN, z, x, y, C(0xffd23e, smooth(.12f, .5f, in)), "GRIDLOCK", -1, f);
  {
    Ink::Turn q(ink, x + w, y, -.09f, lerp(1.5f, 1, smooth(.4f, .7f, in)));
    Ink::Fx g;
    g.ol = z * .055f;
    g.oc = C(Ink::NIGHT);
    g.drop = z * .05f;
    ink.text(FN_MARK, z * .90f, x + w * 1.03f, y + z * .10f, C(0xffffff, smooth(.4f, .6f, in)), "'02", -1, g);
  }
  float cw = (w + z * .1f) * smooth(.3f, .9f, in);
  ink.checkRow(x - 2, y + z * .60f, std::max(2.f, cw), z * .058f, a);
}

void Front::column(float x, float y, float a) {
  Ink::Dim d(ink, a);
  auto it = items();
  float yy = y;
  for (int i = 0; i < (int)it.size(); i++) {
    const std::string small = note(it[i].second);
    bool on = i == sel && page == HOME, here = i == sel && page != HOME;
    float w = ink.width(FN_STEN, 36, it[i].first), in = smooth(.03f * i, .18f + .03f * i, title ? t - .7f : pageT + (page == HOME ? 0 : 9)),
          xx = x - 36 * (1 - in);
    Ink::Dim q(ink, in);
    if (on) {
      ink.brush(xx - 88, yy - 28, w + 186, 56, C(Ink::CAB), .13f + i * .17f, .98f);
      ink.fit(FN_STEN, 38, xx, yy, C(Ink::NIGHT), it[i].first, 400);
    } else
      ink.fit(FN_STEN, 36, xx, yy, C(here ? Ink::CAB : Ink::PAPER, page == HOME || here ? 1 : .55f), it[i].first, page == HOME ? 400.f : 300.f, -1,
              Hud::ol(2.6f, Ink::NIGHT, 2));
    if (page == HOME) spots.push_back({x - 26, yy - 25, std::max(260.f, w + 50), 50, i});
    if (!small.empty()) {
      ink.fit(FN_BODY, 17, xx, yy + 38, C(Ink::PAPER, .92f), small, ink.W - x - 20, -1, Hud::ol(2));
      yy += 26;
    }
    yy += 50;
  }
}

void Front::header(const char *s, float x, float y) {
  Ink::Turn r(ink, x, y, -.03f);
  float w = ink.width(FN_STEN, 58, s);
  ink.brush(x - 96, y - 43, w + 226, 86, C(Ink::CAB), .37f, .98f * smooth(0, .16f, pageT + .06f));
  ink.text(FN_STEN, 58, x, y, C(Ink::NIGHT), s);
}

void Front::draw(const Snap &s, float dt) {
  const float W_ = ink.W, H = ink.H;
  spots.clear();
  if (page == CHART) {
    chart.big(s, dt);
    return;
  }
  if (page == DEPOT_ || page == CLINIC_) {
    shopPages.draw(page == DEPOT_, pageT, dt);
    return;
  }
  if (title) {
    float a = smooth(0, .8f, t);
    ink.side(0, 0, W_ * .62f, H, C(Ink::NIGHT, .66f * a), C(Ink::NIGHT, 0));
    ink.grad(0, H - 150, W_, 150, C(Ink::NIGHT, 0), C(Ink::NIGHT, .7f * a));
  } else {
    ink.box(0, 0, W_, H, 0, C(Ink::NIGHT, .40f));
    ink.side(0, 0, W_ * .75f, H, C(Ink::NIGHT, .72f), C(Ink::NIGHT, 0));
  }
  const float bx = 392, bw = std::min(W_ - bx - 44, 900.f), by = title ? 262 : 160,
              bh = std::min(H - by - 74, page == OPTIONS ? 94 + OPT_N * 46 - 10.f
                                         : page == STATS ? 474.f
                                                         : 999.f);
  if (title) {
    float z = std::min(142.f, W_ * .105f);
    if (page == HOME) {
      logo(66, 152, z, t * .8f);
      Hud::Fx f = Hud::ol(2);
      f.track = .06f;
      ink.text(FN_CAPS, 19, 70, 152 + z * .60f + 42, C(Ink::PAPER, smooth(.9f, 1.3f, t)), "MIDTOWN MANHATTAN.  ANY SET OF WHEELS.", -1, f);
    } else
      logo(66, 104, z * .72f, 9);
    column(74, page == HOME ? 356 : 300, 1);
  } else {
    header(page == HOME ? "PAUSED" : page == KEYS ? "CONTROLS" : page == STATS ? "STATS" : "OPTIONS", 66, 88);
    column(74, 200, 1);
  }
  if (page == HOME) {
    foot({{"W S", "Choose"}, {"ENTER", "Select"}, title ? KeyRow{"MOUSE", "Works too"} : KeyRow{"ESC", "Back to the street"}});
    if (W_ < 660) return;
    if (!title)
      summary(W_ - 340, 200, 296);
    else {
      Hud::Fx f = Hud::ol(2, 0x101010, 1);
      ink.text(FN_TAPE, 19, W_ - 44, H - 36, C(0xf4f4ee, .8f * smooth(1, 1.5f, t)), "OCT 12 2002", 1, f);
    }
    return;
  }
  Ink::Dim in(ink, smooth(0, .12f, pageT));
  ink.plate(bx, by, bw, bh, .88f, 12);
  if (page == KEYS) keys(bx, by, bw, bh);
  if (page == OPTIONS) options(bx, by, bw);
  if (page == STATS) stats(bx, by, bw);
  const float ex = bx + bw - 96;
  ink.text(FN_BODY, 15, ex + 40, by + 24, C(Ink::PAPER, .8f), "Back");
  ink.key(ex, by + 24, "ESC", 11.5f);
  spots.push_back({ex - 8, by + 6, 84, 36, 99});
  if (page == KEYS)
    foot({{"A D", "Other vehicles"}, {"ESC", "Back"}});
  else if (page == OPTIONS)
    foot({{"W S", "Choose"}, {"A D", "Change"}, {"ESC", "Back"}});
  else
    foot({{"ESC", "Back"}});
}

void Front::keys(float x, float y, float w, float h) {
  const KeySheet &k = keySheet(tab);
  float q = x + 22;
  for (int i = 0; i < GU_N; i++) {
    bool on = i == tab;
    ink.box(q, y + 12, 46, 40, 8, C(on ? Ink::CAB : 0x34313b));
    ink.icon(keySheet(i).icon, q + 23, y + 32, 27, C(on ? Ink::NIGHT : Ink::PAPER));
    spots.push_back({q, y + 10, 50, 44, 100 + i});
    q += 52;
  }
  ink.fit(FN_STEN, 25, q + 14, y + 33, C(Ink::PAPER), k.name, x + w - 100 - q);
  ink.checkRow(x + 22, y + 62, w - 44, 3.6f, .85f);
  float z = 16.5f;
  while (z > 11 && Hud::list(tab, 0, 0, w - 50, h - 92, z, false) > h - 92) z -= .5f;
  Hud::list(tab, x + 26, y + 84, w - 50, h - 92, z);
}

void Front::options(float x, float y, float w) {
  static const char *N[OPT_N] = {"Music", "Camera shake", "Invert look", "Mouse speed", "Time of day", "Weather", "Zombie timer", "Zombie time", "Blood"};
  static const int I[OPT_N] = {IC_RADIO, IC_TAPE, IC_CHEV, IC_ARROW, IC_SUN, IC_RAIN, IC_MOON, IC_SKULL, IC_HEART};
  ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "HOW YOU LIKE IT");
  ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
  const float vw = 236, vx = x + w - vw - 30;
  valueX = vx + vw * .5f;
  for (int i = 0; i < OPT_N; i++) {
    float yy = y + 94 + i * 46;
    bool on = i == opt;
    if (on) ink.box(x + 18, yy - 21, w - 36, 42, 8, C(0x34313b));
    ink.icon(I[i], x + 46, yy, 23, C(on ? Ink::CAB : Ink::PAPER));
    ink.text(FN_BODY, 21, x + 74, yy, C(Ink::PAPER), N[i]);
    ink.box(vx, yy - 15, vw, 30, 6, C(on ? Ink::CAB : 0x24222a));
    ink.text(FN_CAPS, 17, vx + vw * .5f, yy + .5f, C(on ? Ink::NIGHT : Ink::PAPER), optValue(i), 0);
    for (float s : {-1.f, 1.f}) ink.icon(IC_CHEV, vx + vw * .5f + s * (vw * .5f - 15), yy, 12, C(on ? Ink::NIGHT : Ink::DUST), Ink::Fx(), s * PI / 2);
    spots.push_back({x + 18, yy - 23, w - 36, 46, 200 + i});
  }
}

std::vector<std::pair<const char *, std::string>> Front::figures() const {
  const Tally &q = tally;
  int sec = (int)q.secs;
  return {{"Time on the street", sec >= 3600 ? fmt("%d:%02d:%02d", sec / 3600, sec / 60 % 60, sec % 60) : fmt("%d:%02d", sec / 60, sec % 60)},
          {"Cash", "$" + commas(hero.cash)},
          {"Money made", "$" + commas(q.earned)},
          {"Best combo", commas(sk8.best)},
          {"Biggest jump", fmt("%.1f s", q.air)},
          {"Top speed", fmt("%.0f mph", q.top)},
          {"Rides taken", fmt("%d", q.stolen)},
          {"Crashes", fmt("%d", q.crashes)},
          {"Wrecks", fmt("%d", q.wrecks)},
          {"Busted", fmt("%d", q.busts)},
          {"Wiped out", fmt("%d", q.wipes)},
          {"Trick score", commas(sk8.score)}};
}

void Front::summary(float x, float y, float w) {
  auto f = figures();
  const int pick[] = {0, 1, 3, 4, 6, 7};
  float h = 58 + 6 * 29.f;
  ink.plate(x, y - 28, w, h, .80f, 10);
  ink.text(FN_STEN, 20, x + 18, y - 6, C(Ink::CAB), "SO FAR");
  ink.checkRow(x + 16, y + 10, w - 32, 3, .8f);
  for (int i = 0; i < 6; i++) {
    float yy = y + 34 + i * 29;
    ink.text(FN_BODY, 17, x + 18, yy, C(Ink::PAPER), f[pick[i]].first);
    ink.text(FN_STEN, 20, x + w - 18, yy, C(0xffffff), f[pick[i]].second, 1);
  }
  if (!gDash.task.empty()) {
    auto l = ink.wrap(FN_BODY, 18, gDash.task, w - 60);
    float yy = y - 28 + h + 12, hh = 16 + l.size() * 22.f;
    ink.plate(x, yy, w, hh, .80f, 7);
    ink.stripes(x, yy, 9, hh, 0, 11, C(Ink::CAB), C(Ink::NIGHT));
    for (size_t i = 0; i < l.size(); i++) ink.text(FN_BODY, 18, x + 24, yy + 19 + i * 22, C(Ink::PAPER), l[i]);
  }
}

void Front::stats(float x, float y, float w) {
  auto f = figures();
  ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "THE STORY SO FAR");
  ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
  float cw = (w - 56) / 2;
  for (size_t i = 0; i < f.size(); i++) {
    float xx = x + 28 + (i % 2) * cw, yy = y + 86 + (i / 2) * 32;
    ink.fit(FN_BODY, 18, xx, yy, C(Ink::PAPER), f[i].first, cw * .56f);
    ink.text(FN_STEN, 24, xx + cw - 26, yy, C(0xffffff), f[i].second, 1);
    ink.box(xx, yy + 15, cw - 26, 1.2f, 0, C(Ink::DUST, .35f));
  }
  float yy = y + 86 + 6 * 32 + 12;
  ink.text(FN_STEN, 21, x + 28, yy + 4, C(0xe5463a), "WHEN IT IS DARK");
  ink.text(FN_BODY, 16, x + w - 30, yy + 4, C(Ink::PAPER, .85f), fmt("Rank %d, ", progress.rank) + Progress::title(progress.rank), 1);
  {
    const std::pair<const char *, std::string> z[] = {{"Nights survived", fmt("%d", night.nights)},     {"Nights lost", fmt("%d", progress.lost)},
                                                      {"Laid to rest", commas(progress.dead)},          {"By the head", commas(progress.heads)},
                                                      {"Best streak", fmt("%d", progress.bestStreak)}, {"Most in one night", fmt("%d", progress.bestNight)}};
    const float cw3 = (w - 56) / 3;
    for (int i = 0; i < 6; i++) {
      const float xx = x + 28 + (i % 3) * cw3, zy = yy + 36 + (i / 3) * 34;
      ink.fit(FN_BODY, 16, xx, zy, C(Ink::PAPER), z[i].first, cw3 * .66f);
      ink.text(FN_STEN, 21, xx + cw3 - 22, zy, C(0xffffff), z[i].second, 1);
      ink.box(xx, zy + 15, cw3 - 22, 1.2f, 0, C(Ink::DUST, .35f));
    }
  }
  yy += 108;
  double all = 1;
  for (double q : tally.way) all += q;
  static const char *N[4] = {"On foot", "On the board", "At the wheel", "On two wheels"};
  static const unsigned K[4] = {0x86c8ff, Ink::GO, Ink::CAB, 0xff7a4a};
  static const int I[4] = {IC_WALK, IC_BOARD, IC_CAR, IC_MOTO};
  float xx = x + 28, bw = w - 56;
  ink.box(xx, yy, bw, 12, 6, C(0x34313b));
  for (int i = 0; i < 4; i++) {
    float q = (float)(tally.way[i] / all) * bw;
    if (q > 1) ink.box(xx, yy, q, 12, 3, C(K[i]));
    xx += q;
  }
  float qw = bw / 4;
  for (int i = 0; i < 4; i++) {
    float px = x + 28 + i * qw;
    ink.icon(I[i], px + 11, yy + 40, 22, C(K[i]));
    ink.fit(FN_BODY, 15, px + 28, yy + 32, C(Ink::PAPER, .85f), N[i], qw - 34);
    ink.text(FN_STEN, 18, px + 28, yy + 50, C(0xffffff), miles(tally.way[i]));
  }
}

// ---- the end of the story: names, numbers and what is left, rolling past on the right while the game goes on ----
void Front::credits(float t) {
  struct Row {
    int kind;
    std::string a, b;
  };
  std::vector<Row> l;
  auto big = [&](const char *s) { l.push_back({0, s, ""}); };
  auto row = [&](const std::string &a, const std::string &b) { l.push_back({1, a, b}); };
  auto one = [&](const char *s) { l.push_back({2, s, ""}); };
  auto gap = [&] { l.push_back({3, "", ""}); };
  big("THE BLOCK STAYS");
  one("Four parking spaces. One half pipe.");
  one("No bulldozers.");
  gap();
  big("WITH");
  row("Dex", "as the driver");
  row("Mina", "was right");
  row("Murray", "cried nine times");
  row("Mo", "still short two guys");
  row("Lorraine", "adopted a ferry");
  row("Vic Lazlo", "is editing. Do not call");
  row("Bea, Dot & Fay", "banned from bridge");
  row("Chip", "is learning to push");
  row("Preston Lott", "is looking for a space");
  gap();
  big("THE BILL");
  auto f = figures();
  for (int i : {0, 2, 4, 5, 6, 7, 8, 9, 10, 3}) row(f[i].first, f[i].second);
  gap();
  big("STILL OUT THERE");
  auto left = [&](const char *n, int a, int b) { row(n, a >= b ? "all of them!" : fmt("%d of %d", a, b)); };
  left("Lost tapes", places.tapes, TAPE_N);
  left("Stunt jumps", places.jumps, JUMP_N);
  left("Skate spots", bitCount(missions.beaten), SPOT_N);
  left("Street races", bitCount(missions.raced), RACE_N);
  left("Murray's Motors", missions.bought, STOCK_N);
  if (!missions.wanted.empty()) left("Adoption list", LIST_N - (int)missions.wanted.size(), LIST_N);
  gap();
  one("No quarters were harmed.");
  one("Several were spent.");
  gap();
  big("THANK YOU FOR PLAYING");
  one("The city is yours now.");
  one("Somebody has to skate it.");
  const float w = 390, x = ink.W - w - 26, y0 = 168, y1 = ink.H - 250;
  float y = y1 + 20 - t * 40, a = sat(t * .8f), end = y;
  for (auto &r : l) end += r.kind == 0 ? 46 : r.kind == 3 ? 34 : 28;
  a *= sat((end - y0) / 60);
  if (a <= 0) {
    missions.roll = -1;
    return;
  }
  ink.plate(x, y0 - 10, w, y1 - y0 + 20, .62f * a, 9);
  for (auto &r : l) {
    float h = r.kind == 0 ? 46 : r.kind == 3 ? 34 : 28, m = y + h * .5f, k = a * sat((m - y0 - 8) / 34) * sat((y1 - 8 - m) / 34);
    y += h;
    if (k <= .01f || r.kind == 3) continue;
    if (r.kind == 0)
      ink.fit(FN_STEN, 29, x + w * .5f, m, C(Ink::CAB, k), r.a, w - 40, 0);
    else if (r.kind == 2)
      ink.fit(FN_BODY, 18, x + w * .5f, m, C(Ink::PAPER, k), r.a, w - 40, 0);
    else {
      ink.text(FN_BODY, 17, x + 22, m, C(Ink::PAPER, .8f * k), r.a);
      ink.fit(FN_STEN, 18, x + w - 22, m, C(0xffffff, k), r.b, w - 60 - ink.width(FN_BODY, 17, r.a), 1);
    }
  }
}

// The picture that stands while the city is being put up; k: how much of it is done. The name is where the title will have it.
void Front::loading(float k, GLuint fb, int pw, int ph) {
  Renderer::tex(TU_NOISE, GL_TEXTURE_2D, R.noise);
  ink.begin(fb, pw, ph);
  const float z = std::min(142.f, ink.W * .105f);
  ink.box(0, 0, ink.W, ink.H, 0, C(0x14131a), C(0x2a2430));
  ink.box(0, ink.H - 86, ink.W, 86, 0, C(0x0d0c11));
  logo(66, 152, z, 1);
  Hud::Fx f;
  f.track = .06f;
  ink.text(FN_CAPS, 19, 70, ink.H - 112, C(Ink::PAPER),
           k < .55f   ? "MIXING PAINT"
           : k < .76f ? "POURING ASPHALT"
           : k < .92f ? "WAXING CARS"
                      : "WAKING EVERYBODY UP",
           -1, f);
  const int n = 24;
  const float w = (ink.W - 140) / n;
  for (int i = 0; i < n; i++) {
    const float a = sat(k * n - i);
    ink.box(70 + i * w, ink.H - 50, w * .56f, 14, 2, C(Ink::CAB, .16f + .84f * a));
  }
  ink.flush();  // the dashes of a road
}

// ---- everything flat, once per frame ----------------------------------------
void Front::paint(bool play, bool tape, const Snap &s, const View &v, float dt, GLuint fb, int pw, int ph) {
  ink.begin(fb, pw, ph);
  if (play) {
    ui.begin(pw, ph);
    player.sight(v);
    ui.flush(fb, pw, ph);
    hud.live(sk8, s, v, dt);
    hud.take(20, ink.H - 206, 184, 206);
    Ink::Dim d(ink, (hero.dead || hero.busted ? sat(1 - hero.deadT * 2.5f) : 1.f) * (1 - hud.sceneA));
    chart.radar(s, v, dt, 28 + 84, ink.H - 28 - 84, 84, ink.dim);
    nightHud.paint(s, v, dt);
  }
  if (play && places.dark() > 0) ink.box(0, 0, ink.W, ink.H, 0, Ink::C(0x000000, places.dark()));
  if (play && missions.roll > 5 && !missions.talking()) credits(missions.roll - 5);
  if (play) {
    saves.mark();
    hud.ending();
  }
  if (tape) hud.tape(replay, dt);
  if (!play && !tape) draw(s, dt);
  ink.flush();
}
