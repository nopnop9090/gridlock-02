// GRIDLOCK '02 - the game loop
#include "game/game.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>

#include "platform/gl.h"
#include "night/night.h"
#include "night/progress.h"
#include "zombies/zombies.h"
#include "weapons/projectiles.h"
#include "destruction/destruction.h"
#include "core/math.h"
#include "core/keys.h"
#include "render/mesh.h"
#include "render/culling.h"
#include "render/gpu_mesh.h"
#include "render/view.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"
#include "ui/canvas.h"
#include "world/kit.h"
#include "world/world.h"
#include "world/events.h"
#include "people/skeleton.h"
#include "people/skater_pose.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "render/fx.h"
#include "ui/dash.h"
#include "vehicles/bike_art.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "audio/ears.h"
#include "physics/bike.h"
#include "vehicles/riders.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "traffic/traffic.h"
#include "police/police.h"
#include "skate/skater.h"
#include "skate/skater_step.h"
#include "player/player.h"
#include "player/player_step.h"
#include "places/harbor.h"
#include "replay/recorder.h"
#include "replay/replay.h"
#include "replay/replay_edit.h"
#include "player/chase_cam.h"
#include "player/mode_cam.h"
#include "player/stunts.h"
#include "replay/moments.h"
#include "missions/missions.h"
#include "ui/ink.h"
#include "ui/ink_draw.h"
#include "ui/hud.h"
#include "ui/hud_tricks.h"
#include "ui/chart.h"
#include "ui/chart_views.h"
#include "save/saves.h"
#include "ui/tally.h"
#include "ui/front.h"
#include "night/atmosphere.h"
#include "night/commands.h"
#include "night/errands.h"
#include "night/night.h"
#include "night/progress.h"
#include "night/stands.h"

// show is called between the stages with the share of the work that is done, so that the window can say something meanwhile.
void Game::init(const std::function<void(float)> &show) {
  ink.init();
  R.makeNoise();
  show(.1f);
  R.init(show);
  ui.init();
  show(.55f);
  W.init(show);
  chart.init();
  Kit().puddles();
  {
    Mesh m;
    MB b(&m);
    buildBoard(b, Kit::tBoard);
    life.boardMesh.upload(m);
  }
  W.stream({-33, 0, -1}, {0, 0, 0}, true);
  show(.75f);
  cars.init();
  show(.85f);
  bikeArt.init();
  helmetArt.init();
  show(.9f);
  life.init();
  traffic.init();
  police.init();
  arsenal.init();
  zombies.init();
  wreckage.init();
  atmosphere.init();
  stands.init();
  errands.init();
  nightCommands();
  missions.init();
  show(.95f);
  snd.prepare();
  sk8.respawn({-33, 0, -1}, 0);
  sk8.fade = 1;
  sk8.animate();
  for (int i = 0; i < 4; i++) tick(false);
  prev = cur;
  cam.snapTo(cur);
}

// One small thing of every kind in daylight, at night and in the rain, drawn behind the loading picture: the graphics driver finishes a shader when something
// is first drawn with it, and nobody should meet that pause in the street.
void Game::warm(GLuint fb, int pw, int ph, float scale, const std::function<void(float)> &show) {
  const Env sky = gEnv;
  const Puddle at = R.pud.empty() ? Puddle{-33, 0, 1, 1} : R.pud[0];
  View v;
  v.eye = {at.x - 5, 1.6f, at.z};
  v.at = {at.x, 1.4f, at.z};
  static const Mat mat[FM_N] = {M_METAL, M_ASPHALT, M_BRICK, M_SHOPWIN, M_SIGN, M_PANE};
  GpuMesh one[FM_N];
  for (int k = 0; k < 2 * FM_N; k++) {
    const int f = k % FM_N;
    Mesh m;
    MB b(&m);
    b.st = S(0x808080, mat[f]);
    b.quad({at.x, .3f, at.z - 1}, {at.x, .3f, at.z + 1}, {at.x, 2, at.z + 1}, {at.x, 2, at.z - 1});
    if (!one[f].vb) one[f].upload(m);
    show((k + 1.f) / (2 * FM_N));
    R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
    gEnv.hour = k < FM_N ? 16 : 21.5f;
    gEnv.rain = gEnv.wet = k < FM_N ? 0 : 1;
    R.insts.clear();
    R.lights.clear();
    R.statics.assign(1, &one[f]);
    R.glassy = R.statics;
    R.fades.assign(1, {&one[f], .25f + k % 4 * .25f, false});
    R.fades.push_back({&one[f], k % 4 * .25f, true});
    R.inst(&one[f], mat4());
    for (R.thin = 1; R.thin < 4; R.thin++) R.inst(&one[f], mat4());
    R.thin = 0;
    R.light(v.at, {1, 1, 1}, 30);
    R.parts.assign(3, PartV());
    R.dyn.upload(m, true);
    R.render(v, v.at, fb, pw, ph);
  }
  ui.begin(pw, ph);
  ui.rect(0, 0, 1, 1, {0, 0, 0, 1});
  ui.flush(fb, pw, ph);
  ink.begin(fb, pw, ph);
  ink.box(0, 0, 1, 1, 0, {0, 0, 0, 1});
  chart.render(Chart::Eye(), 9);
  for (auto &q : one) q.free();
  R.statics.clear();
  R.glassy.clear();
  R.fades.clear();
  R.insts.clear();
  R.parts.clear();
  gEnv = sky;
  for (auto &c : R.cs) c = Renderer::Casc();
  R.roofAt = {1e9f, 0, 0};
  R.lastEye = {1e9f, 0, 0};
  for (bool &q : R.tqOn) q = false;
  R.gpuMs = 0;
  R.calm = 0;
  R.scale = 1;
  R.lite = false;  // as if nothing had happened
}

void Game::sane() {
  static vec3 well{-33, 0, -1};
  static int n = 0;
  bool lost = false;
  for (auto &c : cars.v)
    if (c.on && !(fine(c.p) && fine(c.v) && fine(c.w) && fabsf(c.q.x) + fabsf(c.q.y) + fabsf(c.q.z) + fabsf(c.q.w) < 9)) {
      lost |= hero.veh == c.id;
      cars.remove(c.id);
    }
  for (auto &q : life.npc)
    if (q.on && !(fine(q.p) && fine(q.v))) q.on = false;
  if (lost || !(fine(hero.p) && fine(hero.v) && fabsf(hero.yaw) < 1e4f) ||
      (hero.mode == PM_BOARD && !(fine(sk8.pos) && fine(sk8.vel) && fabsf(sk8.yaw) < 1e4f))) {
    player.toFoot(Player::freeNear(well, well.y + 1), 0);
    player.board = true;
  } else if (++n % 60 == 0 && hero.mode != PM_RAGDOLL)
    well = hero.p;
}

// Cars that were the traffic's, a job's, a lot's or a police unit's and are nobody's now. The traffic takes them away once they are out of sight; else every
// one would stand about for ever in the place of another, and after hours of play the streets are empty.
void Game::nobodys() {
  static uint32_t had[VEH_MAX];
  static int n = 0;
  if (++n % 120) return;
  for (auto &c : cars.v) {
    if (!c.on) continue;
    if (traffic.slot[c.id]) had[c.id] = c.gen;
    if (traffic.slot[c.id] || c.id == hero.veh || c.id == player.target) continue;
    bool own = missions.gift.i == c.id && missions.gift.gen == c.gen;
    auto is = [&](int car, uint32_t gen) { own |= car == c.id && gen == c.gen; };
    for (auto &q : police.u)
      if (q.on) is(q.car, q.gen);
    for (auto &q : missions.car) is(q.i, q.gen);
    for (auto &q : lots.held) is(q.car, q.gen);
    if (own) {
      had[c.id] = c.gen;
      continue;
    }
    if (had[c.id] != c.gen) continue;
    c.mission = false;
    if (c.driver == DR_PLAYER) c.driver = DR_NONE;
    if (c.driver > DR_PLAYER) {
      c.driver = DR_CIVIL;
      if (traffic.adopt(c.id, true)) continue;
      c.in = VehCtl();
      c.in.brk = 1;
    }
    for (auto &q : traffic.stray) is(q.car, q.gen);
    if (!own) traffic.stray.push_back({c.id, c.gen, gTime});
  }
}

// One 120 Hz step of the whole world.
void Game::tick(bool control) {
  Input none;
  const Input &k = control && !missions.keys(in) ? in : none;
  static double clock = 0;
  if ((float)clock != gTime) clock = gTime;
  clock += DT;
  gTime = (float)clock;
  gEnv.hour = fmodf(gEnv.hour + gEnv.rate * DT / 60, 24.f);
  gEvents.flip();
  gDash.blips.clear();
  hero.look = norm(hero.mode == PM_BOARD ? yawDir(cam.yaw) : yawDir(mcam.yaw) + vec3{0, -sinf(mcam.pitch), 0});
  stuntStep(DT);
  player.step(k, DT);
  if (hero.mode == PM_BOARD) {
    sk8.step(k);
    hero.p = sk8.pos;
    hero.v = sk8.vel;
    hero.yaw = sk8.yaw;
    if (sk8.towCan >= 0)
      gDash.hint("[E] Grab the bumper", .25f);
    else if (sk8.tow >= 0 && sk8.towT < 4)
      gDash.hint("[A] [D] Swing, [SPACE] jump, [E] let go", .25f);
  }
  vec3 home = hero.p;
  if (mode == TITLE) hero.p = front.focus;  // on the title the city lives where the camera flies
  traffic.step(DT, hero.p);
  lots.step(hero.p);
  police.step(DT);
  cars.step(DT);
  int h = life.step(DT, hero.p, hero.v, hero.mode == PM_BOARD && sk8.st == SK_BAIL);
  if (h >= 0 && hero.mode == PM_BOARD) {
    sk8.bump(flat(life.npc[h].p - sk8.pos));
  }
  if (mode == TITLE)
    hero.p = home;
  else
    front.tally.step(DT);
  missions.step(DT);
  if (mode == PLAY) {
    night.keys(k, DT);
    night.step(DT);
    progress.step(DT);
    zombies.step(DT);
  }
  shots.step(DT);
  wreckage.step(DT);
  nobodys();
  sane();
  prev = cur;
  cur = Snap();
  cur.t = gTime;
  cur.hour = gEnv.hour;
  if (hero.mode == PM_BOARD) sk8.write(cur);
  player.write(cur);
  cars.write(cur);
  life.write(cur);
  police.write(cur);
  recd.push(cur);
  fx.step(cur, DT);
}

// Hands the audio thread everything that can be heard from the camera at this moment (45h_ears).
void Game::mix() {
  const bool rp = mode == REPLAY && replay.on, brd = shown.mode == PM_BOARD;
  const vec3 eye = rp ? replay.eye : brd ? cam.eye : mcam.oldEye;
  ears.title = mode == TITLE;
  ears.hear(shown, eye,
            rp    ? replay.at - eye
            : brd ? yawDir(cam.yaw)
                  : mcam.oldAt - eye,
            rp, mode == PAUSE, rp && replay.cur < replay.shots.size() ? replay.shots[replay.cur].speed : 1, [](int i) { return life.npc[i].look.fem; });
}

void Game::startReplay() {
  if (mode != REPLAY && hero.mode == PM_BOARD && sk8.st != SK_GROUND && sk8.st != SK_BAIL) return;
  if (mode != REPLAY) {
    const Moment *b = moments.best();
    again = b && b->id == clip.id;
    clip = b ? *b : moments.ride();
  } else
    again = true;
  if (clip.beat.empty() && !clip.trick) return;
  variant = again ? variant + 1 : (int)replay.started + 1;
  W.hold = true;
  W.stream(recd.head(clip.trick ? clip.rec.t0 : clip.beat[0].t).pos, {0, 0, 0}, true);  // the place may have been left behind
  if (!replay.start(clip, variant)) {
    if (mode == REPLAY) endReplay();
    W.hold = false;
    return;
  }
  if (mode != REPLAY) {
    liveTime = gTime;
    hour0 = gEnv.hour;
    rain0 = gEnv.rain;
    wet0 = gEnv.wet;
    fog0 = gEnv.fog;
    env0 = gEnv;
  }
  mode = REPLAY;
  snd.play(SX_TAPE, .8f);
}

void Game::endReplay() {
  replay.on = false;
  mode = PLAY;
  W.hold = false;
  gTime = liveTime;
  gEnv.hour = hour0;
  gEnv.rain = rain0;
  gEnv.wet = wet0;
  gEnv.fog = fog0;
  gEnv.dark = env0.dark, gEnv.dread = env0.dread, gEnv.glitch = env0.glitch, gEnv.crawl = env0.crawl, gEnv.wide = env0.wide, gEnv.it = env0.it;
  for (auto &q : R.rip) q.w = 0;
  fx.step(cur, 1e-4f);
  snd.play(SX_TAPE, .5f, 0, 1.2f);
  acc = 0;
  hud.t = 0;
}

// Keys that act on the game itself. Returns false when nothing below should see this frame's presses.
void Game::menu(float dt) {
  auto pressed = [&](Key k) {
    bool h = in.hit[k];
    in.hit[k] = false;
    return h;
  };  // consumed here, so a frame without a sim tick cannot toggle twice
  front.apply(dt);
  if (mode == TITLE || mode == PAUSE) {
    if (front.steer(in, dt) == Front::RESUME) {
      if (mode == TITLE) {
        front.leave();
        acc = DT;
      }
      mode = PLAY;
    }
    memset(in.hit, 0, sizeof in.hit);
    return;
  }  // the title, the pause menu and the big map
  const bool stunt = in.down[K_OLLIE] || (hero.mode == PM_BOARD ? sk8.st != SK_GROUND || sk8.charging
                                                                : hero.mode == PM_BIKE && hero.veh >= 0 && gBikes[hero.veh].mode != BM_ROLL);
  if (mode == PLAY && in.hit[K_METHOD] && !stunt && !hero.dead && !hero.busted) {
    in.hit[K_METHOD] = false;
    mode = PAUSE;
    front.openMap(true);
    return;
  }  // M is a grab in the air and the map everywhere else
  if (pressed(K_MUSIC)) snd.button();
  if (pressed(K_HELP)) hud.help = !hud.help;
  pressed(K_FULL);
  bool cam_ = pressed(K_CAM), pause = pressed(K_PAUSE), rep = pressed(K_REPLAY);
  if (mode == REPLAY) {
    if (pause || in.hit[K_OLLIE] || in.hit[K_OK] || in.hit[K_ENTER]) {
      endReplay();
      in.down[K_OLLIE] = false;
      memset(in.hit, 0, sizeof in.hit);
    } else if (cam_ || rep)
      startReplay();
  } else if (pause && mode == PLAY) {
    mode = PAUSE;
    front.openPause();
  } else if (mode == PLAY && rep) {
    startReplay();
    if (mode != REPLAY) wantRep = 1.8f;
  } else if (cam_ && mode == PLAY) {
    cam.mode = (cam.mode + 1) % 3;
    mcam.mode = (mcam.mode + 1) % 3;
  }
  if (mode == PLAY && wantRep > 0) {
    wantRep -= dt;
    if (hero.mode != PM_BOARD || (sk8.st == SK_GROUND && sk8.landT > .35f)) {
      wantRep = 0;
      startReplay();
    }
  }  // Z in the air is kept until the landing
}

// Advances the replay or the world by dt and returns the camera for this frame. The test harness calls this too.
View Game::advance(float dt, bool fixed) {
  View v;
  bool was = mode == REPLAY;
  menu(dt);
  if (mode == REPLAY) {
    float sdt = 0;
    if (!replay.step(dt, sdt))
      endReplay();
    else {
      shown = replay.snap;
      gTime = shown.t;
      gEnv.hour = shown.hour;
      const auto &x = recd.extra((long)replay.t);
      gEnv.rain = x.rain;
      gEnv.wet = x.wet;
      gEnv.fog = x.fog;
      gEnv.dark = x.dark;
      gEnv.dread = x.dread;
      gEnv.glitch = x.glitch;
      gEnv.crawl = x.crawl;
      gEnv.wide = x.wide;
      gEnv.it = x.it;
      W.stream(shown.pos, {0, 0, 0});
      fx.step(shown, sdt);
      v = replay.view();
    }
  }
  if (mode != REPLAY) {
    if (mode == PLAY) {
      float g = Front::gainOf(front.gain);
      mcam.look(in.mx * g, in.my * (front.invert ? -g : g));
    }
    if (mode != PAUSE && !was) acc += dt;
    int n = 0;
    while (acc >= DT * .999 && n < 8) {
      tick(mode == PLAY);
      acc -= DT;
      n++;
      memset(in.hit, 0, sizeof in.hit);
    }
    if (n == 8 || fixed) acc = 0;
    if (front.called && mode == PLAY) {  // he stands at a counter
      mode = PAUSE;
      acc = 0;
    }
    front.called = false;
    mixSnap(shown, prev, cur, fixed ? 1.f : (float)(acc / DT));
    if (!front.shake) shown.shake = sk8.shake = 0;
    float cd = mode == PAUSE ? 0 : dt;
    if (shown.mode == PM_BOARD) {
      v = cam.update(shown, sk8, cd, mode == TITLE);
      mcam.yaw = cam.yaw;
      mcam.init = true;
    } else {
      v = mcam.update(shown, cd);
      cam.yaw = mcam.yaw;
    }
    if (mode == TITLE) v = front.fly(dt);
    if (mode == PLAY) {
      missions.film(v);
      saves.step(dt);
    }
  }
  if (!(fine(v.eye) && fine(v.at) && fabsf(v.fov) < 4)) {
    cam = ChaseCam();
    mcam = ModeCam();
    cam.snapTo(cur);
    mcam.yaw = cam.yaw;
    v = View();
    v.at = hero.p + vec3{0, 1.2f, 0};
    v.eye = v.at + vec3{-3, 1, 0};
  }
  if (mode == REPLAY || mode == PAUSE) memset(in.hit, 0, sizeof in.hit);
  in.any = false;
  in.mx = in.my = 0;
  if (mode != REPLAY) W.stream(mode == TITLE ? front.focus : hero.p, hero.v);
  return v;
}

void Game::frame(float dt, GLuint fb, int pw, int ph, float scale) {
  dt = std::min(dt, .05f);
  View v = advance(dt);
  mix();
  draw(v, dt, fb, pw, ph, scale);
}

void Game::draw(const View &v, float dt, GLuint fb, int pw, int ph, float scale) {
  R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
  R.insts.clear();
  R.lights.clear();
  W.draw(v.eye, norm(v.at - v.eye));
  lanternLights(v.eye);
  static Mesh m;
  m.clear();
  MB b(&m);
  const Snap &s = shown;
  Kit::westLive(b, v.eye);
  player.draw(b, s, v);
  if ((s.flags & SNF_BOARD) && (s.mode == PM_BOARD || (len(s.boardP - v.eye) > .62f && len(v.eye - s.sk.j[J_HEAD]) > .42f)))
    R.inst(&life.boardMesh, mTrans(s.boardP) * mQuat(s.boardQ));
  life.draw(b, s, v);
  police.draw(b, s, v);
  zombies.draw(b, s, v);
  shots.draw(b, s, v);
  wreckage.draw(b, s, v);
  atmosphere.draw(b, s, v);
  stands.draw(s, v);
  errands.draw(b, s, v);
  drawRiders(b, s, v);
  cars.draw(s, v);
  traffic.drawSignals(b, v.eye);
  harbor.draw(b, v);
  missions.draw(b, s, v);
  R.dyn.upload(m, true);
  fx.emitQuads(v);
  R.render(v, s.pos + vec3{0, .8f, 0}, fb, pw, ph);
  front.paint(mode == PLAY, mode == REPLAY, s, v, dt, fb, pw, ph);
}
