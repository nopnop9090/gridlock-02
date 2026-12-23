// GRIDLOCK '02 - between the running game and the file

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>

#include "core/math.h"
#include "render/view.h"
#include "weapons/projectiles.h"
#include "world/world.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "ui/dash.h"
#include "audio/mixer.h"
#include "audio/audio.h"
#include "audio/ears.h"
#include "police/police.h"
#include "skate/skater.h"
#include "skate/skater_step.h"
#include "player/player.h"
#include "player/player_step.h"
#include "replay/replay.h"
#include "replay/replay_edit.h"
#include "player/chase_cam.h"
#include "player/mode_cam.h"
#include "places/beacons.h"
#include "places/where.h"
#include "places/places.h"
#include "missions/cast.h"
#include "missions/missions.h"
#include "missions/side_jobs.h"
#include "ui/hud.h"
#include "ui/hud_tricks.h"
#include "save/save_data.h"
#include "save/saves.h"
#include "ui/tally.h"
#include "ui/front.h"
#include "night/night.h"
#include "night/progress.h"

// ---- between the running game and the file ----------------------------------
// take() reads everything SaveData knows out of the modules, apply() puts it back: he stands outside home, healthy and unknown to the police, and the phone is
// about to ring. What a job was in the middle of is not kept.
void Saves::keep(SaveData &d) const {
  d.music = snd.music;
  d.shake = front.shake;
  d.invert = front.invert;
  d.gain = front.gain;
  d.sky = front.sky;
  d.mute = ears.mute;
  d.view[0] = cam.mode;
  d.view[1] = mcam.mode;
  d.every = night.every;
  d.length = night.length;
  d.gore = night.gore;
}

void Saves::options() const {
  const SaveData &d = held;
  snd.music = d.music;
  front.shake = d.shake;
  front.invert = d.invert;
  front.gain = d.gain;
  front.sky = d.sky;
  ears.mute = d.mute;
  cam.mode = d.view[0];
  mcam.mode = d.view[1];
  night.every = d.every;
  night.length = d.length;
  night.gore = d.gore;
  front.startHour = d.hour;
  hud.seeded = false;
}

void Saves::anew() {
  if (front.startHour == held.hour) front.startHour = SaveData().hour;
  start(false);
}

std::array<long, 12> Saves::marks() const {
  long w = 0;
  for (int k : missions.wanted) w |= 1L << k;
  return {(long)missions.done,
          missions.bought,
          (long)missions.owns.size(),
          (long)missions.beaten,
          (long)missions.raced,
          (long)(missions.best * 100),
          w,
          places.tapes,
          places.jumps,
          places.spent,
          night.nights + progress.lost * 1000L,
          progress.jobs + progress.rank * 1000L};
}

SaveData Saves::take() const {
  SaveData d;
  keep(d);
  const Missions &M = missions;
  const Tally &q = front.tally;
  d.jobs = M.done;
  d.cash = hero.cash;
  d.weapon = hero.weapon;
  d.armor = hero.armor;
  d.guns = 0;
  d.kept = hero.kept;
  for (int i = 0; i < WP_N; i++) {
    d.guns |= (uint64_t)hero.has[i] << i;
    d.ammo[i] = hero.ammo[i];
    d.mag[i] = hero.mag[i];
    d.up[i] = hero.up[i].pack();
  }
  d.rides = M.owns;
  d.pick = (int)M.pick;
  d.bought = M.bought;
  d.gone = M.giftGone;
  d.asked = M.pitched;
  for (int k : M.wanted) d.list |= 1ull << k;
  d.races = M.raced;
  d.spots = M.beaten;
  d.lap = M.best;
  for (int i = 0; i < TAPE_N; i++) d.tapes |= (uint64_t)places.tape[i] << i;
  for (int i = 0; i < JUMP_N; i++) d.jumps |= (uint64_t)places.jump[i] << i;
  d.score = sk8.score;
  d.combo = sk8.best;
  d.skated = sk8.spots;
  d.hour = replay.on && hour >= 0 ? hour : gEnv.hour;
  d.secs = q.secs;
  std::copy(q.way, q.way + 4, d.way);
  d.earned = q.earned;
  d.stolen = q.stolen;
  d.crashes = q.crashes;
  d.wrecks = q.wrecks;
  d.busts = q.busts;
  d.wipes = q.wipes;
  d.air = q.air;
  d.top = q.top;
  for (int i = 0; i < Hud::L_N; i++) {
    d.known |= (uint64_t)hud.book[i].done << i;
    d.told[i] = hud.book[i].told;
  }
  d.coach[0] = hud.hint;
  d.coach[1] = (int)hud.did;
  d.coach[2] = (int)std::min(99.f, hud.prompts);
  d.xp = progress.xp;
  d.ill = progress.infection;
  d.kits = progress.medkits;
  d.nights = night.nights;
  d.lived = night.lived;
  d.worn = night.worn;
  d.next = night.on() ? -1 : night.next;
  const int books[6] = {progress.dead, progress.heads, progress.bestStreak, progress.bestNight, progress.lost, progress.jobs};
  std::copy(books, books + 6, d.books);
  if (night.on() || night.phase == NP_DAWN) d.hour = 7;  // he wakes up in the morning, and the city is whole
  d.pinned = gDash.pinOn;
  d.pin[0] = gDash.pin.x;
  d.pin[1] = gDash.pin.z;
  d.mend();
  return d;
}

void Saves::apply(const SaveData &d) {
  Missions &M = missions;
  if (hero.mode == PM_ENTER) player.stopEnter();
  if (hero.veh >= 0) {
    cars.v[hero.veh].driver = DR_NONE;
    cars.v[hero.veh].in = VehCtl();
  }
  M.clean();
  M.cur = -1;
  M.story = M.rerun = M.face = M.fresh = M.enter = false;
  M.after = nullptr;
  M.failed = M.save.m = -1;
  M.failT = M.restT = 0;
  M.call.clear();
  M.callT = 2.5f;
  M.awake = 0;
  M.roll = -1;
  M.dawn = 24;
  for (auto &a : M.act) a.on = false;
  for (auto &a : M.host) a.on = false;
  M.race = Race();
  M.done = M.told = (uint32_t)d.jobs;
  M.bought = d.bought;
  M.pitched = d.asked;
  M.raced = (uint32_t)d.races;
  M.beaten = (uint32_t)d.spots;
  M.best = d.lap;
  M.wanted.clear();
  for (auto &q : LIST)
    if (d.list >> q.kind & 1) M.wanted.push_back(q.kind);
  if (M.gift.i >= 0 && cars.v[M.gift.i].on && cars.v[M.gift.i].gen == M.gift.gen) cars.remove(M.gift.i);
  M.gift = Missions::Slot();
  M.owns = d.rides;
  M.pick = d.rides.empty() ? 0 : (size_t)d.pick;
  M.garage = d.rides.empty() ? (int)VK_SPORT : d.rides[M.pick].first;
  M.garageCol = d.rides.empty() ? 0xd8201a : d.rides[M.pick].second;
  M.giftGone = d.gone && d.rides.empty();
  places.tapes = places.jumps = places.rage = 0;
  for (int i = 0; i < TAPE_N; i++) places.tapes += places.tape[i] = d.tapes >> i & 1;
  for (int i = 0; i < JUMP_N; i++) places.jumps += places.jump[i] = d.jumps >> i & 1;
  for (float &b : places.back) b = 0;
  places.coins.clear();
  places.spray = places.fly = -1;
  places.dipT = places.landT = -1;
  places.dipDo = nullptr;
  places.freebie = places.camOn = places.wasUp = false;
  places.rageT = 0;
  places.rageSum = 0;
  night.clear();
  progress = Progress();
  progress.xp = d.xp;
  while (progress.rank < Progress::RANK_MAX && d.xp >= Progress::need(progress.rank + 1)) progress.rank++;
  progress.infection = d.ill;
  progress.medkits = d.kits;
  progress.dead = d.books[0], progress.heads = d.books[1], progress.bestStreak = d.books[2];
  progress.bestNight = d.books[3], progress.lost = d.books[4], progress.jobs = d.books[5];
  night.nights = d.nights;
  night.lived = d.lived;
  night.worn = d.worn;
  night.rearm();
  if (d.next >= 0 && Night::EVERY[night.every]) night.next = std::max(90.f, d.next);  // never straight away
  police.clear();
  shots.clear();
  player.disarm();
  hero.dead = hero.busted = false;
  hero.deadT = hero.heat = hero.aim = 0;
  hero.hp = progress.cap();
  hero.stamina = 1;
  hero.cash = d.cash;
  hero.armor = d.armor;
  hero.weapon = d.weapon;
  hero.kept = (uint32_t)d.kept;
  for (int i = 0; i < WP_N; i++) {
    hero.has[i] = d.guns >> i & 1;
    hero.ammo[i] = d.ammo[i];
    hero.up[i].unpack(d.up[i]);
    hero.mag[i] = std::min(d.mag[i], arsenal.magSize(i));
    if (!hero.mag[i]) hero.mag[i] = std::min(hero.ammo[i], arsenal.magSize(i)), hero.ammo[i] -= hero.mag[i];  // older games knew no magazines
  }
  sk8.cb = Combo();
  sk8.score = d.score;
  sk8.best = d.combo;
  sk8.spots = d.skated;
  sk8.recent.clear();
  gEnv.hour = d.hour;
  Tally &q = front.tally;
  q = Tally();
  q.secs = d.secs;
  std::copy(d.way, d.way + 4, q.way);
  q.earned = d.earned;
  q.cashWas = d.cash;
  q.stolen = d.stolen;
  q.crashes = d.crashes;
  q.wrecks = d.wrecks;
  q.busts = d.busts;
  q.wipes = d.wipes;
  q.air = d.air;
  q.top = d.top;
  gDash.big.clear();
  gDash.line.clear();
  gDash.bigT = gDash.lineT = gDash.tipT = 0;
  gDash.pinOn = d.pinned;
  gDash.pin = {d.pin[0], 0, d.pin[1]};
  for (int i = 0; i < Hud::L_N; i++) {
    hud.book[i].done = d.known >> i & 1;
    hud.book[i].told = d.told[i];
    hud.book[i].at = -999;
  }
  hud.lesson = -1;
  hud.hint = d.coach[0];
  hud.did = (unsigned)d.coach[1];
  hud.prompts = d.coach[2];
  hud.hintT = hud.hintDone = 0;
  hud.cash = hud.cashFrom = (double)d.cash;
  hud.gain = 0;
  hud.shown = (double)d.score;
  hud.weapWas = d.weapon;
  hud.starsWas = 0;
  hud.seeded = false;
  const vec3 p = SAFE.p + yawDir(SAFE.yaw) * 2.6f;
  W.stream(p, {0, 0, 0}, true);
  player.fadeT = 0;
  player.toFoot(Player::freeNear(onLand(p), p.y + .5f), 0);
  player.board = true;
  mcam.yaw = cam.yaw = hero.yaw;
}
