// GRIDLOCK '02 - the game played from a script, for tests
#include "tools/bench.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "platform/app.h"
#include "platform/gl.h"
#include "platform/paint.h"
#include "platform/system.h"
#include "tools/script.h"
#include "tools/bot.h"
#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/gpu_mesh.h"
#include "render/view.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "world/world.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "audio/radio.h"
#include "audio/mixer.h"
#include "audio/audio.h"
#include "police/police.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "player/player.h"
#include "player/player_step.h"
#include "player/chase_cam.h"
#include "player/mode_cam.h"
#include "places/beacons.h"
#include "missions/missions.h"
#include "save/saves.h"
#include "game/game.h"
#include "game/window.h"

void Bench::step(bool draw) {
  view = game.advance(STEP, true);
  if (fixed.on) view = View(), view.eye = fixed.eye, view.at = fixed.at, view.fov = fixed.fov;
  game.mix();
  if (!opt.mute) {
    float l[735], r[735];
    snd.Mixer::render(l, r, 735);
    for (int i = 0; i < 735; i++) {
      tape.push_back(l[i]);
      tape.push_back(r[i]);
    }
  }
  if (closeFov > 0) {  // a camera that stands by him, for looking at something closely
    const vec3 f = yawDir(hero.yaw), rt = norm(cross(f, vec3{0, 1, 0})), o = hero.p + vec3{0, 1.15f, 0};
    view = View();
    view.at = o + rt * closeAt.x + vec3{0, closeAt.y, 0} + f * closeAt.z;
    view.eye = o + rt * closeEye.x + vec3{0, closeEye.y, 0} + f * closeEye.z;
    view.fov = closeFov;
  }
  warm = draw ? warm + 1 : 0;
  if (tripod) view.eye = tripodEye, view.at = tripodAt, view.fov = .9f, view.live = false;
  if (draw) game.draw(view, STEP * pace, fbo, opt.w, opt.h, 1);
}

std::string Bench::steps(double n, bool draw) {
  if (!(n >= 0 && n < 1e6)) return "how many?";
  for (int i = 0; i < (int)n; i++) step(draw);
  return "";
}

std::vector<uint8_t> Bench::look() {
  std::vector<uint8_t> px((size_t)opt.w * opt.h * 4);
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, opt.w, opt.h, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
  return px;
}

int Bench::source(const std::string &s) {  // a key's name to its place, or -1
  static const std::pair<const char *, int> k[] = {{"UP", 82},    {"DOWN", 81}, {"LEFT", 80},         {"RIGHT", 79},       {"SPACE", 44},
                                                   {"RETURN", 40}, {"ENTER", 40}, {"ESC", 41},         {"TAB", 43},         {"SHIFT", SRC_SHIFT},
                                                   {"CTRL", SRC_CTRL}, {"LMB", SRC_LEFT}, {"RMB", SRC_RIGHT}, {"0", 39}, {"COMMA", 54}};
  for (auto &q : k)
    if (s == q.first) return q.second;
  if (s.size() != 1) return -1;
  const char c = (char)toupper(s[0]);
  return c >= 'A' && c <= 'Z' ? c - 'A' + 4 : c >= '1' && c <= '9' ? c - '1' + 30 : -1;
}

void Bench::warp(float x, float z, float yaw) {
  vec3 p{x, 0, z};
  W.stream(p, {0, 0, 0}, true);
  p.y = 1000;
  p = onLand(p);
  if (p.y > 30) p = onLand({x, 3, z});  // the street, not the roof
  W.stream(p, {0, 0, 0}, true);
  player.toFoot(Player::freeNear(p, p.y + .5f), yaw);
  player.board = true;
  mcam.yaw = cam.yaw = yaw;
  mcam.pitch = 0;
}

void Bench::learn() {
  using tools::Args;
  typedef std::string Str;
  auto on = [](const char *n, std::function<Str(const Args &)> f) { tools::command(n, std::move(f)); };
  on("play", [this](const Args &) -> Str {
    for (int i = 0; i < 10 && game.mode == Game::TITLE; i++) {
      game.in.hit[K_OK] = true;
      step(false);
    }
    return game.mode == Game::PLAY ? "" : "the title does not go away";
  });
  on("wait", [this](const Args &a) { return steps(a.num(0), false); });
  on("run", [this](const Args &a) { return steps(a.num(0), true); });
  on("time", [this](const Args &a) -> Str {  // time n [label]: n steps without and n with a picture, and what they took
    const double n = std::max(1., a.num(0)), t0 = sys::now();
    steps(n, false);
    glFinish();
    const double t1 = sys::now();
    steps(n, true);
    glFinish();
    printf("time %s: %.3f ms a step, %.1f ms a picture\n", a.str(1, "").c_str(), (t1 - t0) / n * 1000, (sys::now() - t1) / n * 1000);
    return "";
  });
  on("spikes", [this](const Args &a) -> Str {  // spikes n: n steps without pictures one by one: the middle one, one in a hundred, the longest
    std::vector<double> ms;
    for (int i = 0; i < (int)a.num(0); i++) {
      const double t0 = sys::now();
      step(false);
      ms.push_back((sys::now() - t0) * 1000);
    }
    if (ms.empty()) return "how many?";
    std::vector<double> o = ms;
    std::sort(o.begin(), o.end());
    printf("spikes: %.2f ms, one in a hundred over %.2f, the longest %.2f (step %d)\n", o[o.size() / 2], o[o.size() * 99 / 100], o.back(), (int)(std::max_element(ms.begin(), ms.end()) - ms.begin()));
    return "";
  });
  on("key", [this](const Args &a) -> Str {
    const int s = source(a.str(0));
    const Str how = a.str(1, "tap");
    if (s < 0) return "no such key";
    if (how == "up" || how == "down") {
      held.set(s, how == "down", game.in);
      return "";
    }
    if (how != "tap") return "up, down or tap";
    held.set(s, true, game.in);
    steps(2, false);
    held.set(s, false, game.in);
    steps(1, false);
    return "";
  });
  on("camera", [this](const Args &a) -> Str {  // camera x y z  x y z [fov]: from where, at what; camera off
    fixed.on = a.str(0) != "off";
    if (!fixed.on) return "";
    fixed.eye = {(float)a.num(0), (float)a.num(1), (float)a.num(2)};
    fixed.at = {(float)a.num(3), (float)a.num(4), (float)a.num(5)};
    fixed.fov = (float)a.num(6, .9);
    return "";
  });
  on("mouse", [](const Args &a) -> Str {
    game.in.mx += (float)a.num(0);
    game.in.my += (float)a.num(1);
    return "";
  });
  on("hour", [](const Args &a) -> Str {
    gEnv.hour = fmodf((float)a.num(0) + 48, 24.f);
    return "";
  });
  on("tripod", [this](const Args &a) -> Str {  // tripod x y z  atx aty atz: a camera that stands; tripod alone takes it away
    tripod = a.size() > 0;
    if (tripod) tripodEye = {(float)a.num(0), (float)a.num(1), (float)a.num(2)}, tripodAt = {(float)a.num(3), (float)a.num(4), (float)a.num(5)};
    return "";
  });
  on("rain", [](const Args &a) -> Str {
    gEnv.rain = gEnv.wet = sat((float)a.num(0));
    return "";
  });
  on("warp", [](const Args &a) -> Str {
    const float x = (float)a.num(0), z = (float)a.num(1), yaw = (float)a.num(2, 0);
    if (!a.bad) warp(x, z, yaw * PI / 180);
    return "";
  });
  on("place", [](const Args &a) -> Str {  // place x y z: exactly there, or on what is below it; for roofs
    const vec3 p{(float)a.num(0), (float)a.num(1), (float)a.num(2)};
    if (a.bad) return "";
    W.stream(p, {0, 0, 0}, true);
    player.toFoot({p.x, Player::floorAt(p, p.y + .5f), p.z}, 0);
    mcam.init = false;
    return "";
  });
  on("eye", [this](const Args &a) -> Str {  // eye right up ahead [fov] [right up ahead of what it looks at], from his chest; eye off
    warm = 0;  // the next picture is taken anew
    if (a.str(0) == "off") return closeFov = 0, "";
    closeEye = {(float)a.num(0), (float)a.num(1), (float)a.num(2)};
    closeFov = (float)a.num(3, .6);
    closeAt = {(float)a.num(4, 0), (float)a.num(5, 0), (float)a.num(6, 0)};
    return "";
  });
  on("noboard", [](const Args &) -> Str {  // the skateboard stays at home, so that it hides nothing
    player.board = false;
    return "";
  });
  on("folk", [](const Args &a) -> Str {  // folk <ahead> [right] [thug weapon]: somebody to stand there
    const vec3 f = yawDir(hero.yaw), rt = norm(cross(f, vec3{0, 1, 0}));
    vec3 p = onLand(hero.p + f * (float)a.num(0) + rt * (float)a.num(1, 0) + vec3{0, 1, 0});
    const float yaw = hero.yaw + PI;
    return (a.size() > 2 ? police.thug(p, yaw, (int)a.num(2), randomLook(life.r), true, 1) : life.settle(p, yaw, Life::M_STAND, 0)) < 0 ? "no room for one more" : "";
  });
  on("wheel", [this](const Args &a) -> Str {  // wheel <notches>: up (as to the previous weapon) when positive
    const int n = (int)a.num(0);
    for (int i = 0; i < std::abs(n); i++) {
      game.in.hit[n > 0 ? K_PREV : K_NEXT] = true;
      steps(2, false);
    }
    return "";
  });
  on("alone", [](const Args &a) -> Str {  // alone [metres]: takes away everybody and every car round him, to try things without bystanders
    const float R = (float)a.num(0, 45);
    for (int i = 0; i < NPC_ALL; i++)
      if (life.npc[i].on && len(flat(life.npc[i].p - hero.p)) < R) i < NPC_N ? life.drop(i) : police.drop(i - NPC_N);
    for (int i = 0; i < VEH_MAX; i++)
      if (cars.v[i].on && i != hero.veh && len(flat(cars.v[i].p - hero.p)) < R) cars.remove(i);
    return "";
  });
  on("near", [](const Args &a) -> Str {  // near [metres]: one line about who and what is round him. ahead and right are from where he faces
    const float R = (float)a.num(0, 25);
    const vec3 f = yawDir(hero.yaw), rt = norm(cross(f, vec3{0, 1, 0}));
    auto where = [&](vec3 p) { return fmt("\"ahead\":%.1f,\"right\":%.1f", dot(p - hero.p, f), dot(p - hero.p, rt)); };
    Str o = fmt("{\"hero\":%.3f,\"people\":[", hero.hp), c;
    for (int i = 0; i < NPC_ALL; i++) {
      if (!life.npc[i].on || len(flat(life.npc[i].p - hero.p)) > R) continue;
      const bool law = i >= NPC_N;
      o += fmt("%s{\"i\":%d,%s,\"hp\":%.3f,\"down\":%s}", o.back() == '[' ? "" : ",", i, where(life.npc[i].p).c_str(), law ? police.a[i - NPC_N].hp : life.npc[i].hp,
               (law ? police.a[i - NPC_N].rag : life.npc[i].rag) >= 0 ? "true" : "false");
    }
    for (int i = 0; i < VEH_MAX; i++)
      if (cars.v[i].on && len(flat(cars.v[i].p - hero.p)) <= R)
        c += fmt("%s{\"i\":%d,%s,\"health\":%.3f,\"wrecked\":%s}", c.empty() ? "" : ",", i, where(cars.v[i].p).c_str(), cars.v[i].health, cars.v[i].wrecked ? "true" : "false");
    printf("%s],\"cars\":[%s]}\n", o.c_str(), c.c_str());
    fflush(stdout);
    return "";
  });
  on("nojob", [](const Args &) -> Str {  // drops the job the story starts with, so that the police may care and nothing interferes
    missions.clean();
    missions.cur = -1;
    missions.story = false;
    missions.restT = 1e9f;
    return "";
  });
  on("car", [this](const Args &a) -> Str {  // car <number or part of the name>: puts him at the wheel of a new one where he stands
    const Str n = a.str(0);
    int k = -1;
    if (!n.empty() && isdigit((uint8_t)n[0])) k = atoi(n.c_str());
    auto low = [](Str s) {
      for (char &c : s) c = (char)tolower(c);
      return s;
    };
    for (int i = 0; i < VK_N && k < 0; i++)
      if (low(VEH[i].name).find(low(n)) != Str::npos) k = i;
    if (k < 0 || k >= VK_N) return "no such vehicle";
    const int i = cars.spawn(k, hero.p, hero.yaw);
    if (i < 0) return "no room for another vehicle";
    player.enter(i);
    steps(60, false);
    return "";
  });
  on("save", [this](const Args &a) -> Str {  // save <name>: the game as it stands, into name.sav in --out
    const Str n = a.str(0);
    return a.bad || sys::write(opt.out, n + ".sav", Saves::text(saves.take())) ? "" : "it cannot be written";
  });
  on("load", [this](const Args &a) -> Str {  // load <name | file with a slash in it>: takes up a saved game
    Str n = a.str(0), text;
    if (a.bad) return "";
    if (n.find('/') == Str::npos) n = opt.out + "/" + n + ".sav";
    SaveData d;
    if (sys::read(n, text, 1 << 20) != sys::READ || !Saves::parse(text, d)) return "it cannot be read";
    saves.apply(d);
    steps(30, false);
    return "";
  });
  on("shot", [this](const Args &a) -> Str {
    while (warm < SETTLE) {
      R.lastEye = {1e9f, 0, 0};  // as after a cut: the eye is used to the light at once
      step(true);
    }
    const Str f = a.str(0);
    if (GLenum e = glGetError()) fprintf(stderr, "OpenGL reports %x before %s\n", e, f.c_str());
    return a.bad || tools::png(opt.out + "/" + f + ".png", opt.w, opt.h, look().data(), true) ? "" : "the picture cannot be written";
  });
  on("icon", [this](const Args &) -> Str {  // the program's own picture, for cmake/gridlock.ico
    CGContextRef g = Window::plate(512);
    const bool ok = tools::png(opt.out + "/icon.png", 512, 512, CGBitmapContextGetData(g), false, true);
    CGContextRelease(g);
    return ok ? "" : "the picture cannot be written";
  });
  botCommands([this](bool draw) { step(draw); });
  tools::variable("cash", [](double v) { hero.cash = (long)v; });
  tools::variable("health", [](double v) { hero.hp = sat((float)v); });
  tools::variable("armor", [](double v) { hero.armor = sat((float)v); });
  tools::variable("heat", [](double v) { hero.heat = clampf((float)v, 0, 5); });
  tools::variable("pace", [this](double v) { pace = (float)v; });  // how much faster than the world the figures on the screen move, for slow machines
  tools::variable("rate", [](double v) { gEnv.rate = (float)v; });
  tools::variable("fog", [](double v) { gEnv.fog = sat((float)v); });
  tools::variable("weapon", [](double v) {
    const int w = std::max(0, std::min(WP_N - 1, (int)v));
    hero.has[w] = true;
    hero.ammo[w] = std::max(hero.ammo[w], isMelee(w) ? 0 : 100);
    hero.mag[w] = arsenal.magSize(w);
    hero.weapon = w;
  });
  auto num = [](const char *n, std::function<double()> f) { tools::report(n, [f] { return fmt("%.6g", f()); }); };
  tools::report("game", [] {
    static const char *n[] = {"title", "play", "replay", "pause"};
    return tools::quote(n[game.mode]);
  });
  tools::report("mode", [] {
    static const char *n[] = {"foot", "board"};
    return tools::quote(hero.mode < 2 ? n[hero.mode] : hero.mode == PM_CAR ? "car" : hero.mode == PM_BIKE ? "bike" : hero.mode == PM_RAGDOLL ? "ragdoll" : "other");
  });
  tools::report("pos", [] { return fmt("[%.3f,%.3f,%.3f]", hero.p.x, hero.p.y, hero.p.z); });
  num("yaw", [] { return hero.yaw * 180 / PI; });
  num("speed", [] { return len(hero.v); });
  num("health", [] { return hero.hp; });
  num("armor", [] { return hero.armor; });
  tools::report("dead", [] { return std::string(hero.dead ? "true" : "false"); });
  num("money", [] { return (double)hero.cash; });
  num("wanted", [] { return hero.stars(); });
  num("weapon", [] { return hero.weapon; });
  num("ammo", [] { return arsenal.rounds(hero.weapon); });
  num("reserve", [] { return hero.ammo[hero.weapon]; });
  tools::report("name", [] { return tools::quote(WEAPON[hero.weapon].id); });
  num("reloading", [] { return player.reloadT < 0 ? -1 : player.reloadT / player.reloadD; });
  tools::report("veh", [] { return hero.veh < 0 ? std::string("null") : tools::quote(VEH[cars.v[hero.veh].kind].name); });
  num("hour", [] { return gEnv.hour; });
  num("rain", [] { return gEnv.rain; });
  num("mission", [] { return missions.cur; });
  num("people", [] { return (double)std::count_if(std::begin(life.npc), std::end(life.npc), [](const auto &n) { return n.on; }); });
  num("cars", [] { return (double)std::count_if(std::begin(cars.v), std::end(cars.v), [](const auto &c) { return c.on; }); });
  num("time", [] { return gTime; });
}

// How long pictures of a ride take, with the graphics waited for.
void Bench::bench() {
  game.in.hit[K_OK] = true;
  steps(60, false);
  struct Leg {
    const char *name;
    float hour, rain;
  };
  for (const Leg &l : {Leg{"day", 14, 0}, Leg{"night and rain", 22, 1}}) {
    gEnv.hour = l.hour;
    gEnv.rain = gEnv.wet = l.rain;
    steps(SETTLE, true);
    held.set(26, true, game.in);
    std::vector<double> sim, all;
    const double from = sys::now();
    for (int i = 0; i < 240 && (i < 10 || sys::now() - from < 15); i++) {
      const double a = sys::now();
      view = game.advance(STEP, true);
      game.mix();
      const double b = sys::now();
      game.draw(view, STEP, fbo, opt.w, opt.h, 1);
      glFinish();
      sim.push_back((b - a) * 1000);
      all.push_back((sys::now() - a) * 1000);
    }
    held.set(26, false, game.in);
    std::sort(sim.begin(), sim.end());
    std::sort(all.begin(), all.end());
    const size_t mid = all.size() / 2, bad = all.size() * 98 / 100;
    printf("%-16s %dx%d, %d pictures  world %.2f ms (one in fifty over %.2f)  with the picture %.2f ms (%.2f)\n", l.name, opt.w, opt.h, (int)all.size(),
           sim[mid], sim[bad], all[mid], all[bad]);
  }
  fflush(stdout);
}

int Bench::run(const tools::Options &o) {
  static Bench b;
  b.opt = o;
  sys::console();
  app::open("Gridlock '02", 64, 64, true);
  printf("OpenGL %s, %s\n", (const char *)glGetString(GL_VERSION), (const char *)glGetString(GL_RENDERER));
  b.col = makeTex(o.w, o.h, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
  glGenFramebuffers(1, &b.fbo);
  glBindFramebuffer(GL_FRAMEBUFFER, b.fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, b.col, 0);
  if (!o.bench) {  // a player who has never been here
    const std::string dir = o.out + "/save";
    sys::remove(dir + "/save.txt");
    saves.open(dir);
  }
  W.steady = true;
  R.budget = 1e9f;
  const double t0 = sys::now();
  game.init([&](float k) {
    if (o.bench) printf("%4.0f%% after %.2f s\n", k * 100, sys::now() - t0);
  });
  game.warm(b.fbo, o.w, o.h, 1);
  R.budget = 1e9f;
  game.in = Input();
  if (!o.mute) {
    while (!snd.settled()) sys::nap(.01);
    snd.radio.start(0);
  }
  printf("ready after %.1f s\n", sys::now() - t0);
  fflush(stdout);
  b.learn();
  bool ok = true;
  if (o.bench)
    b.bench();
  else
    ok = tools::perform(o.script);
  if (!o.mute && !b.tape.empty()) ok = tools::wav(o.out + "/sound.wav", (int)Audio::SR, b.tape) && ok;
  window.leave();
  return ok ? 0 : 1;
}
