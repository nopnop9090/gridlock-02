// GRIDLOCK '02 - the twelve jobs, stage by stage

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "map/layout.h"
#include "world/world.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "ui/dash.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "traffic/traffic.h"
#include "police/police.h"
#include "skate/skater.h"
#include "skate/skater_step.h"
#include "player/player.h"
#include "player/player_step.h"
#include "replay/recorder.h"
#include "replay/replay.h"
#include "replay/replay_edit.h"
#include "player/chase_cam.h"
#include "player/mode_cam.h"
#include "places/beacons.h"
#include "places/where.h"
#include "places/places.h"
#include "missions/cast.h"
#include "missions/missions.h"

// ---- the twelve jobs, stage by stage ----------------------------------------
// Each case runs every tick while its stage lasts; `fresh` is true on the first one.
void Missions::script(float dt) {
  // How many stars a job may cost, how firmly they hold on to him, and how much of the traffic stays: races, films and errands are left alone, and a chase
  // needs some road.
  static const float CAP[DEF_N] = {0, 1, 1, 0, 0, 0, 1, 2, 2, 0, 0, 4}, GRIP[DEF_N] = {1, 6, 5, 1, 1, 1, 3, 6, 6, 1, 1, 5},
                     EASE[DEF_N] = {1, .45f, .5f, .45f, .4f, 1, 1, .45f, .4f, .35f, 1, .45f};
  police.cap = (cur == 1 && st != 2) || (cur == 2 && (st < 2 || (st == 2 && t < 15))) || (cur == 7 && (st < 5 || num[2] > 0)) ||
                       (cur == 8 && (st < 3 || num[4] > 1)) || (cur == 11 && (st < 2 || (st == 2 && num[5] == 0) || (st == 4 && num[2] > 0)))
                   ? 0.f
                   : CAP[cur];
  police.grip = GRIP[cur];
  traffic.ease = (cur == 4 && hero.p.x < -300) || (cur == 9 && hero.p.x < -60) ? .1f : EASE[cur];
  const vec3 yellow = rgb(0xf5c518), boot = rgb(0xe0b010);
  nurse(cur == 11 ? .18f : cur == 4 || cur == 9 ? .3f : .45f);
  switch (cur) {
    case 0:  // skate the block: a flip, the rail, a combo
      if (len(flat(hero.p)) > 170) {
        say(C_MINA, "Dex? DEX? He just rolled off. We'll be here!");
        clean();
        cur = -1;
        story = false;
        restT = 20;
        return;
      }
      if (st == 0) {
        if (fresh) {
          phone(C_MINA, "Dex! Behind you! No, phone. The man from Permits is here with a clipboard.");
          phone(C_MINA, "He says a block party needs a 'cultural component'. You are the cultural component.", 5);
          cnt = (int)sk8.recent.size();
          num[0] = (float)sk8.score;
        }
        task("Show Mina a kickflip: SPACE to jump, then J");
        if (hero.mode != PM_BOARD) task("Press G to get on the board");
        static const char *flips[] = {"flip", "Flip", "hove", "mpossible"};
        bool f = false;
        for (auto &n : sk8.cb.names)
          for (auto *w : flips) f |= n.find(w) != std::string::npos;
        if (f) next();
      } else if (st == 1) {
        if (fresh) {
          phone(C_MINA, "He wrote something down! Now something with metal. The blue rail, right in front of you.");
          snd.play(SX_CHEER, .4f);
        }
        goal({-23.5f, 1, 1.2f}, "Grind the blue rail: roll alongside, hold and release SPACE", 1.2f);
        if (sk8.st == SK_GRIND || (hero.mode == PM_BIKE && sk8.st == SK_GRIND)) next();
      } else {
        if (fresh) {
          phone(C_MINA, "He's tapping his foot, Dex. String a few together. Big finish!");
          num[0] = (float)sk8.score;
        }
        noGoal("Bank 800 points of tricks. Chain them for a multiplier");
        gDash.countName = "POINTS";
        gDash.count = (int)(sk8.score - (long)num[0]);
        gDash.countMax = 800;
        if (gDash.count >= 800) {
          phone(C_MINA, "He stamped it! He stamped my HAND, but it counts!", 1);
          if (!giftGone) phone(C_MINA, "Oh, and somebody left a red Vesper at the barricade. Keys in it. I'm not SAYING anything.", 4.5f);
          pass();
        }
      }
      break;

    case 1:  // steal back a towed cab, lose the police in the spray shop
      if (st == 0) {
        if (fresh)
          talk(0,
               {{C_MURRAY, "They towed my cab. Thirty-one years, 412 tickets, and I paid almost six of them."},
                {C_DEX, "Where is it?"},
                {C_MURRAY, "Lott Parking, 45th Street. Forty dollars an hour, and the hour is forty minutes."},
                {C_MURRAY, "Her name is Doris. She pulls left. So do I."}},
               [this] { next(); });
        need(0, VK_CAB, AT_POUND, 0, rgb(0xf2b21a));
      } else if (st == 1) {
        need(0, VK_CAB, AT_POUND, 0, rgb(0xf2b21a));
        goal(AT_POUND, "Get Murray's cab out of the Lott lot on 45th St", 2);
        const vec3 guard = AT_POUND + vec3{3.4f, 0, 5.5f};
        if (goons.empty() && near2(guard, hero.p, 90, 20) && Driver::loaded(guard)) goon(guard, PI / 2);
        if (!goons.empty() && near2(guard, hero.p, 9, 3) && num[6] == 0) {
          num[6] = 1;
          police.rouse(goons[0], "Hey! No ticket, no taxi!");
          hint_("[J] punch, or hold [SHIFT] and run for the cab", 6);
        }
        if (Vehicle *c = veh(0)) {
          gDash.goal = c->p;
          if (near2(c->p, hero.p, 7)) gDash.hint("F: get in", .2f);
        }
        if (aboard(0)) next();
      } else if (st == 2) {
        if (fresh) {
          keep();
          hero.heat = std::max(hero.heat, 1.f);
          snd.play(SX_BELL, 1, 0, .7f);
          places.freebie = true;
          say(C_LOTT, "Attention. A customer is leaving WITHOUT VALIDATING. Security!");
          phone(C_MURRAY, "Cops? For a parking lot? OK. My cousin sprays cars on Eleventh Avenue. 'No Questions'. Drive in, it's on me.", 4);
        }
        if (!atWheel(0, "Get back in Doris")) break;
        goal(SPRAY[0].p, "Lose the police: drive into the spray shop on 11th Av", 2.4f);
        if (len(veh(0)->col - rgb(0xf2b21a)) > .1f)
          next();
        else if (hero.heat <= 0 && t > 5)
          next();
      } else if (st == 3) {
        if (fresh) {
          places.freebie = false;
          phone(C_MURRAY, "Now bring her home, kid. Tenth and 47th. I'll be the one weeping.");
        }
        if (!atWheel(0, "Get back in Doris")) break;
        goal(AT_MURRAY, "Bring the cab to Murray on 10th Av", 3);
        if (at(AT_MURRAY, 4.5f) && len(hero.v) < 2) {
          bool pink = len(veh(0)->col - rgb(0xf2b21a)) > .1f;
          talk(0,
               pink ? std::vector<Beat>{{C_MURRAY, "Doris! Baby! You're..."},
                                        {C_MURRAY, "...is she pink?"},
                                        {C_DEX, "It's salmon."},
                                        {C_MURRAY, "Thirty-one years I drive a yellow cab. You know what? I look good next to salmon."}}
                    : std::vector<Beat>{{C_MURRAY, "Doris! Not a scratch! Well, not a NEW scratch."},
                                        {C_DEX, "Watch where you park."},
                                        {C_MURRAY, "I was AT A RED LIGHT."}},
               [this] {
                 phone(C_MURRAY, "Kid, I know a lady in Jersey who pays for driving like that. She'll call.", 3);
                 pass();
               });
          st = 4;
        }
      }
      if (dead(0)) fail("Doris is gone. Murray needs a minute.");
      break;

    case 2:  // a sports car over the bridge without a scratch
      if (st == 0) {
        if (rerun) {
          next();
          break;
        }
        if (fresh) {
          snd.play(SX_BELL, 1);
          own = true;
          for (auto &b : {Beat{C_LORRAINE, "You're the kid who got Murray's cab back. I run an adoption agency. For automobiles."},
                          Beat{C_LORRAINE, "There's a Vesper GT on 51st off Eighth. Its owner talks on the phone at green lights. It deserves better."},
                          Beat{C_LORRAINE, "Over the bridge, down the cliff, export yard. And hon? I check for scratches with a FLASHLIGHT."}})
            say(b.who, b.text);
        }
        need(0, VK_SPORT, AT_GT, 0, rgb(0xd8201a));
        if (gKeys.ok && t > .4f) {
          gDash.line.pop_front();
          gDash.lineT = 0;
          gKeys.ok = false;
        }
        if (gDash.line.empty()) {
          own = false;
          next();
        }
      } else if (st == 1) {
        if (fresh) hint_("Any Vesper GT will do. There may be one closer than you think.", 7);
        need(0, VK_SPORT, AT_GT, 0, rgb(0xd8201a));
        goal(AT_GT, "Find a Vesper GT: one is parked on 51st St, near 8th Av", 2);
        if (Vehicle *c = veh(0)) gDash.goal = c->p;
        if (driving(VK_SPORT)) {
          car[1] = {hero.veh, cars.v[hero.veh].gen};
          cars.v[hero.veh].mission = true;
          num[0] = cars.v[hero.veh].health;
          next();
        }
      } else if (st == 2) {
        if (fresh) {
          keep(1);
          phone(C_LORRAINE, "Is that the engine? Oh, it's PURRING. 57th Street, straight up, over the river. Gently.");
        }
        if (dead(1)) {
          fail("That is not a car any more. That is a sculpture.");
          return;
        }
        if (!atWheel(1, "Get back in the Vesper")) break;
        Vehicle &c = *veh(1);
        num[0] = std::min(num[0], c.health);
        float shine = sat((c.health - .35f) / .65f);
        gDash.meter = shine;
        gDash.meterName = "SHINE";
        if (c.health > num[0] + .3f && !cnt) {
          cnt = 1;
          phone(C_LORRAINE, "A fresh coat of paint? You think of everything. What color? No. Surprise me.");
        }
        if (shine <= 0) {
          fail("\"I asked for a car, hon. You brought me an accordion.\"");
          return;
        }
        if (hero.p.x < -900 && num[1] == 0) {
          num[1] = 1;
          keep(1);
          phone(C_LORRAINE, "You're in Jersey! Boulevard East, then down the cliff road. The hairpins bite.");
        }
        goal(NJ_YARD, "Deliver the Vesper GT to the export yard in New Jersey, undamaged", 3.4f);
        if (at(NJ_YARD, 5) && len(hero.v) < 2 && hero.heat <= 0) {
          act[0].put(C_LORRAINE, NJ_YARD + vec3{4.6f, 1, 3.4f}, PI);
          num[2] = shine;
          talk(0,
               shine > .93f ? std::vector<Beat>{{C_LORRAINE, "Come to mama. Look at you. LOOK at you."},
                                                {C_LORRAINE, "Not a mark! Hon, I have nephews who can't bring me a SANDWICH in one piece."},
                                                {C_DEX, "So who gets it?"},
                                                {C_LORRAINE, "A dentist in Rotterdam. Every car on my board is wanted by somebody nice. Bring them any time."}}
                            : std::vector<Beat>{{C_LORRAINE, "Come to mama. What is THIS? And THIS?"},
                                                {C_DEX, "Potholes."},
                                                {C_LORRAINE, "This pothole left a license plate number, hon. It comes out of the cut."},
                                                {C_LORRAINE, "My board by the crane says what else needs a home. Any time."}},
               [this] {
                 long cut = (long)((1 - num[2]) * 1500);
                 if (cut > 40) {
                   hero.cash -= std::min(hero.cash, cut);
                 }
                 if (Vehicle *c = veh(1)) {
                   if (hero.veh == c->id) player.exit();
                 }
                 pass();
               });
          next();
        } else if (at(NJ_YARD, 5) && hero.heat > 0)
          gDash.hint("\"Not with THEM behind you!\" Lose the police first", .3f);
      }
      break;

    case 3: {  // envelopes across Midtown by BMX
      const int N = 5;
      if (st == 0) {
        if (fresh)
          talk(0,
               {{C_MO, "Five envelopes, five offices, and a clock. Lawyers, Dex. They smell late."},
                {C_MO, "Take the BMX. It has no gears, no lights, and technically no owner."},
                {C_DEX, "What's in the envelopes?"},
                {C_MO, "Bigger envelopes. GO!"}},
               [this] { next(); });
        need(0, VK_BMX, DEF[3].at + vec3{2.2f, 0, -2.4f}, PI / 2, rgb(0x1a9a4a));
      } else if (st == 1) {
        need(0, VK_BMX, DEF[3].at + vec3{2.2f, 0, -2.4f}, PI / 2, rgb(0x1a9a4a));
        if (atWheel(0, "Get on the BMX: press F") || (hero.mode == PM_BIKE && driving(VK_BMX))) {
          num[0] = DROP_T[0];
          next();
        }
      } else if (st == 2) {
        num[0] -= dt;
        gDash.timer = std::max(0.f, num[0]);
        gDash.countName = "ENVELOPES";
        gDash.count = cnt;
        gDash.countMax = N;
        static const char *who[] = {"To Sixth Avenue: a man who sues pigeons", "To Fifth Avenue: a firm of eleven brothers",
                                    "To Madison Avenue: people who sell weather", "To Park Avenue: somebody's fourth divorce",
                                    "To 57th Street: this envelope is ticking. It is a watch. Probably"};
        goal(DROPS[cnt], who[cnt], 3);
        if (num[0] <= 0) {
          fail("Late. The lawyers are billing you for the wait.");
          return;
        }
        if (num[0] < 10 && num[0] + dt >= 10) say(C_MO, "Ten seconds! Pedal like it's downhill!");
        if (at(DROPS[cnt], 4.2f)) {
          cnt++;
          snd.play(SX_TAPE, .8f, 0, 1.5f);
          if (cnt < N) {
            num[0] = std::min(num[0], 40.f) + DROP_T[cnt];
            keep();
          }
          if (cnt == N) {
            long tip = (long)num[0] * 10;
            hero.cash += tip;
            phone(C_MO, "All five! With time left! I'm putting your picture on the wall. Do you have a picture?", 1.5f);
            pass();
          } else
            gDash.say(fmt("%d TO GO", N - cnt), "", 0x7af08a, 1.4f);
        }
      }
      break;
    }

    case 4: {  // motorcycles from Times Square to the lookout
      const vec3 &g = RUN_BIKES[0];
      auto grid = [&] {
        static const vec3 c[] = {rgb(0x1a4fd8), rgb(0xf5c518), rgb(0xf5c518), rgb(0xf5c518)};
        for (int i = 0; i < 4; i++) need(i, VK_SPORTBIKE, g + vec3{4.6f - i * 3.f, 0, 0}, PI / 2, c[i]);
      };
      if (st == 0) {
        if (fresh) {
          act[1].put(C_CHIP, DEF[4].at + vec3{1.2f, 0, -1.7f}, PI / 2);
          talk(0,
               {{C_MO, "That's them. The Boot Boys. They'd clamp a baby carriage."},
                {C_CHIP, "We did. It was in a bus stop. Chip. Pleased to boot you."},
                {C_CHIP, "Times Square to the Jersey lookout. You win, the bikes go free. You lose, we clamp your SHOES."},
                {C_DEX, "They're skate shoes. They don't stop anyway."}},
               [this] { next(); });
        }
        grid();
      } else if (st == 1) {
        grid();
        if (atWheel(0, "Get on the blue motorcycle")) {
          raceStart(RUN_BIKES, 1, 12);
          for (int i = 1; i < 4; i++) raceFoe(i, 23.f + i);
          act[1].on = false;
          next();
        }
      } else if (st == 2) {
        if (dead(0)) {
          fail("Your bike is in more places than you are.");
          return;
        }
        if (hero.veh < 0 && race.count <= 0) {
          if ((num[1] += dt) > 14) regate();
          atWheel(0, "Back on the bike!");
          if (hero.mode != PM_RAGDOLL) gDash.hint("F: pick the bike up", .2f);
        } else
          num[1] = 0;
        bool on = hero.veh >= 0;
        int e = raceStep(dt, "Race to the lookout in New Jersey");
        if (!on) atWheel(0, "Back on the bike!");
        if (hero.p.x < -440 && num[2] == 0) {
          num[2] = 1;
          say(C_CHIP, "I had the bridge closed for repairs. I own a vest and nine cones. NOBODY asks questions.");
        }
        if (e == 1) {
          if (race.place == 1) {
            phone(C_CHIP, "That was a warm-up. My visor was foggy. My FEELINGS were foggy.", 1.5f);
            phone(C_MO, "The bikes are free! Keep the motorcycle, I don't want to know whose it is.", 6);
            pass();
          } else
            fail(fmt("You came in number %d. Chip is doing a dance.", race.place));
        }
      }
      break;
    }

    case 5:  // one take, one jump, and the tape as the punchline
      if (st == 0) {
        if (fresh)
          talk(0,
               {{C_VIC, "The picture: 'Thunder Avenue 3'. The hero is chased by the MORTGAGE CRISIS. He has one way out."},
                {C_VIC, "Up those boards, over the lot, through the sunset. I have one camera, one ramp and one take."},
                {C_DEX, "What if I miss?"},
                {C_VIC, "Then it's a comedy. ACTION!"}},
               [this] { next(); });
        need(0, VK_SPORTBIKE, {-279, 1, 961}, PI, rgb(0xd8201a));
      } else if (st == 1) {
        if (dead(0)) {
          car[0] = Slot();
        }
        if (!veh(0)) need(0, VK_SPORTBIKE, {-279, 1, 961}, PI, rgb(0xd8201a));
        if (fresh) cnt++;
        gDash.countName = "TAKE";
        gDash.count = cnt;
        gDash.countMax = 5;
        if (atWheel(0, "Get on the red motorcycle")) {
          goal({-300, 2, 961}, "Full throttle up the ramp and over the gap. Do not steer", 2);
          if (hero.p.x < -300 && hero.p.y > 1.6f) next();
          if (t > 9 && t < 9.02f) hint_("Line up with the boards and hold W all the way to the top");
        }
      } else if (st == 2) {
        if (fresh) {
          say(C_VIC, "Rolling! ROLLING! Look scared! Good!");
          num[0] = num[1] = 0;
          num[2] = (float)recd.count;
        }
        bool air = Places::airborne();
        if (air) num[0] += dt;
        noGoal("Fly!");
        bool down = !hero.riding() || (veh(0) && veh(0)->wrecked), good = hero.riding() && num[0] > 1 && !air && hero.p.x < -383 && hero.p.y < 6;
        num[1] = good ? num[1] + dt : 0;
        if (num[1] > .45f) {
          next();
          return;
        }
        if (down || t > 9 || (!air && t > 2.5f && num[0] < .8f)) {
          if (cnt >= 5) {
            fail("Five takes. Vic is out of film, and patience was never in the budget.");
            return;
          }
          static const char *w[] = {"CUT! Beautiful fall. Wrong movie. Again!", "CUT! The sky was in focus and you were not in it!",
                                    "CUT! My mother jumps further, and she's in Boca!", "CUT! Last reel, Dex. LAST reel!"};
          say(C_VIC, w[(cnt - 1) & 3]);
          num[3] = 1;
          next(4);
        }
      } else if (st == 3) {
        if (fresh) {
          sk8.last = TrickRec();
          sk8.last.valid = true;
          sk8.last.t0 = std::max(recd.oldest(), (long)num[2]);
          sk8.last.t1 = recd.count - 30;
          sk8.last.title = "Thunder Avenue 3, take " + std::to_string(cnt);
          sk8.last.pts = 3000;
          long a = sk8.last.t1 - (long)((num[0] + .4f) * 120);
          sk8.last.ev = {{std::max(sk8.last.t0 + 4, a), 0}, {sk8.last.t1 - 20, 3}};
          say(C_VIC, "CUT! PRINT IT! Did we get it? DID WE GET IT? Dex, roll the tape!");
          num[4] = (float)(replay.started);
        }
        noGoal("Press Z: watch the dailies");
        gDash.hint("Z: play back the stunt", .2f);
        if ((float)replay.started != num[4] && !replay.on)
          next(5);
        else if (t > 25)
          next(5);
      } else if (st == 4) {
        noGoal("Back to one");
        if (t > 2.2f && !hero.dead) {
          places.dip([this] {
            if (cur != 5) return;
            if (hero.veh >= 0) cars.v[hero.veh].driver = DR_NONE;
            cars.remove(car[0].i);
            car[0] = Slot();
            vec3 p = onLand({-277, 1, 963});
            W.stream(p, {0, 0, 0}, true);
            player.toFoot(p, PI);
            mcam.yaw = PI;
            hero.hp = std::max(hero.hp, .7f);
            next(1);
          });
          st = 6;
        }
      } else if (st == 5) {
        if (fresh) {
          say(C_VIC, "There! On the tape! You can see my THUMB in the corner of the shot.");
          say(C_DEX, "So we do it again?");
          say(C_VIC, "No, no. The thumb is the most honest performance in the picture. We ship it.");
        }
        noGoal("The dailies are in");
        if (gDash.line.empty() || t > 14) {
          pass();
        }
      }
      break;

    case 6: {  // a bus, and six parking vehicles that had it coming
      const int N = 6;
      if (st == 0) {
        if (fresh)
          talk(0,
               {{C_LORRAINE, "Preston Lott's private fleet, hon. Tow trucks, booters. They towed my mother's WALKER."},
                {C_LORRAINE, "I borrowed you a city bus. Twelve and a half tons. The brakes are more of an opinion."},
                {C_DEX, "And what do I do with it?"},
                {C_LORRAINE, "Parallel park, hon. Sixty miles an hour. Hit them on the SIDE, they fold like laundry."}},
               [this] { next(); });
        need(6, VK_BUS, AT_BUS, PI, rgb(0xeef0f2));
      }
      static const int kind[] = {VK_VAN, VK_TRUCK, VK_VAN, VK_SEDAN, VK_VAN, VK_SEDAN};
      for (int i = 0; i < N; i++) need(i, kind[i], FLEET[i], i < 3 ? PI / 2 : i < 5 ? -PI / 2 : PI, i & 1 ? boot : yellow);
      need(6, VK_BUS, AT_BUS, PI, rgb(0xeef0f2));
      if (st == 1) {
        if (atWheel(6, "Get in the bus (door on the right)") || t > 60) {
          num[0] = 150;
          next();
        }
      } else if (st == 2) {
        if (fresh) say(C_LORRAINE, "Go on! Show them what public transport can do!");
        num[0] -= dt;
        gDash.timer = std::max(0.f, num[0]);
        int n = 0, near_ = -1;
        float nd = 1e9f;
        for (int i = 0; i < N; i++) {
          Vehicle *c = veh(i);
          bool dead = car[i].i >= 0 && (!c || c->wrecked);
          if (c && !dead) c->health = std::max(.05f, c->health - rammed(i) * .06f);
          if (c && !dead && c->health < .5f && c->hitT > .3f) {
            cars.explode(c->id, DR_PLAYER);
            dead = true;
          }
          if (dead) {
            n++;
            continue;
          }
          if (!c) continue;
          gDash.blip(c->p, 0xff5a4a, BI_ENEMY, true);
          beacons.add(c->p, 1.2f, 0xff5a4a);
          float d = len(c->p - hero.p);
          if (d < nd) {
            nd = d;
            near_ = i;
          }
          if (cnt >= 1 && i >= 3 && !(n >= 5 && i == 5)) {
            c->driver = DR_GANG;
            if (c->mode == VM_PARKED && !drv[i].ghost) c->mode = VM_SIM;
            vec3 away{-1692 + 34 * cosf(t * .2f + i * 2.f), NJ_Y, 145 + 24 * sinf(t * .2f + i * 2.f)};
            drv[i].drive(*c, away, {0, 0, 0}, 8.5f, true, dt);
          }
        }
        if (n > cnt) {
          static const char *w[] = {"\"MY VAN!\" You heard that? That was a man who never paid a meter.", "That's two! Oh, I wish I had popcorn.",
                                    "Three! They're moving! Don't let them get to a parking space!",
                                    "Four! My mother is waving from the window. Wave back, hon.", "One left. Make it count. Make it ACCORDION."};
          if (n <= 5) say(C_LORRAINE, w[n - 1]);
          snd.play(SX_CHEER, .5f);
          if (cnt == 0) hero.heat = std::max(hero.heat, 1.f);
          num[0] += 10;
        }
        cnt = n;
        gDash.countName = "FLATTENED";
        gDash.count = n;
        gDash.countMax = N;
        noGoal("Wreck Lott's fleet: ram the yellow vehicles");
        if (near_ >= 0) {
          gDash.goalOn = true;
          gDash.goal = veh(near_)->p;
        }
        if (Vehicle *b = veh(6)) {
          tough(veh(6), .3f, num[5]);
          if (aboard(6) && b->contact[2] && b->contact[3] && fabsf(b->speed()) < 17) b->v += b->fwd() * (b->in.thr * 3.2f * dt);
          if (!aboard(6)) gDash.blip(b->p, 0x4aa8ff, BI_CAR, true);
        }
        if (n == N) {
          phone(C_LORRAINE, "Six for six! Mother says thank you. She also says you drive like your grandfather, and she means it romantically.", 1.5f);
          phone(C_LOTT, "This is PRESTON LOTT. I put the LOT in LOTT. You have made a very powerful enemy with very many cones.", 8);
          pass();
        } else if (num[0] <= 0)
          fail("The rest got away. They are double-parked in Connecticut by now.");
      }
      break;
    }

    case 7: {  // three ladies, one cash box, two stars
      const vec3 door = AT_OFFICE + vec3{4.4f, .2f, 0};
      auto seats = [this] {
        Vehicle *c = mine();
        return c && c->s().seats >= 4 && c->kind != VK_BUS;
      };
      if (st == 0) {
        if (fresh) {
          act[1].put(C_DOT, DEF[7].at + vec3{0, 0, 1.3f}, PI);
          act[2].put(C_FAY, DEF[7].at + vec3{0, 0, -1.3f}, PI);
          talk(0,
               {{C_BEA, "We put a deposit on a card room, dear. Mr. Lott kept it. All eleven years of it."},
                {C_DOT, "So we're making a withdrawal."},
                {C_FAY, "I brought a thermos!"},
                {C_BEA, "Lott's head office, Park Avenue and 48th. Four seats, please. Fay gets the window."}},
               [this] { next(); });
        }
        need(0, VK_SEDAN, {87, 1, -548}, PI / 2, rgb(0xc8b89a));
      } else if (st == 1) {
        need(0, VK_SEDAN, {87, 1, -548}, PI / 2, rgb(0xc8b89a));
        if (!seats()) {
          atWheel(0, "Get a car with four seats. Fay's is right there");
          break;
        }
        goal(DEF[7].at + vec3{-11, 0, 0}, "Pull up next to the ladies", 2.4f);
        if (near2(DEF[7].at, hero.p, 14) && len(hero.v) < 1.5f) {
          for (int i = 0; i < 3; i++) act[i].walk(hero.p + mine()->right() * 1.6f, 1.5f, true);
          next();
        }
      } else if (st == 2) {
        noGoal("Hold still while they get in");
        bool in = true;
        for (int i = 0; i < 3; i++) {
          if (act[i].on && near2(act[i].p, hero.p, 2.6f)) act[i].on = false;
          in &= !act[i].on;
        }
        if (in || t > 9) {
          for (int i = 0; i < 3; i++) act[i].on = false;
          snd.play(SX_DOOR);
          say(C_FAY, "Oh, it smells new! Bea, it smells NEW.");
          say(C_BEA, "Drive normally, dear. Like someone with nothing in particular in mind.");
          next();
        }
      } else if (st == 3) {
        if (fresh) keep();
        if (!seats()) {
          noGoal("Get back in a car with four seats");
          atWheel(0, "Get back to the ladies");
          break;
        }
        goal(AT_OFFICE, "Drive the ladies to Lott's office: Park Av and 48th St", 3);
        if (at(AT_OFFICE, 5) && len(hero.v) < 1.5f) next();
      } else if (st == 4) {
        if (fresh) {
          for (int i = 0; i < 3; i++) {
            act[i].put(C_BEA + i, hero.p + mine_right() * (1.7f + .1f * i) + vec3{0, .5f, (i - 1) * 1.1f}, 0);
            act[i].walk(door + vec3{0, 0, (i - 1) * .9f}, 1.6f, true);
          }
          say(C_BEA, "Two minutes, dear. Keep it running.");
          say(C_DOT, "Fay, leave the thermos.");
          say(C_FAY, "No.");
        }
        noGoal("Wait for the ladies, engine running");
        if (t > 13) {
          snd.play(SX_BELL, 1, 0, .7f);
          snd.play(SX_BELL, 1, 0, .75f);
          for (int i = 0; i < 3; i++) {
            act[i].put(C_BEA + i, door + vec3{0, .3f, (i - 1) * .9f}, PI);
            act[i].walk(hero.p + vec3{0, 0, (i - 1) * .5f}, 3.2f, true);
          }
          say(C_FAY, "GO GO GO! I've always wanted to say that!");
          next();
        }
      } else if (st == 5) {
        noGoal("They're coming out!");
        bool in = true;
        for (int i = 0; i < 3; i++) {
          if (act[i].on && near2(act[i].p, hero.p, 2.8f)) {
            act[i].on = false;
            snd.play(SX_DOOR);
          }
          in &= !act[i].on;
        }
        if (in || t > 9) {
          for (int i = 0; i < 3; i++) act[i].on = false;
          next();
        }
      } else if (st == 6) {
        if (fresh) {
          keep();
          hero.heat = std::max(hero.heat, 2.f);
          say(C_DOT, "Forty-one thousand. And he had MINTS, Bea. The good ones.");
          say(C_BEA, "Lose the policemen, dear. We tee off at bingo at four.");
          num[0] = 0;
        }
        if (!seats()) {
          noGoal("Get the ladies back in a car with four seats");
          if ((num[0] += dt) > 60) fail("The ladies took a cab. The cab driver retired on the tip.");
          break;
        }
        num[0] = 0;
        if (Vehicle *c = mine())
          if (c->wrecked || c->health < .1f) {
            fail("Bea says it was a lovely drive, dear, but cars go on wheels.");
            return;
          }
        if (num[2] == 0) {
          if (hero.heat > 0) {
            if (t > 14 && t - dt <= 14) say(C_FAY, "Is that a siren, or is it my ear?");
            if (t > 30 && t - dt <= 30) say(C_DOT, "Left! LEFT! ...Your other left, dear.");
            noGoal("Lose the police: hide, or use a spray shop");
            gDash.goalOn = true;
            gDash.goal = nearSpray();
            break;
          }
          num[2] = 1;
          say(C_BEA, "There. They always lose interest around tea time, dear.");
        }
        goal(AT_BINGO, "Bring the ladies to bingo on 10th Av and 51st St", 3);
        if (at(AT_BINGO, 5.5f) && len(hero.v) < 1.5f) {
          for (int i = 0; i < 3; i++) act[i].put(C_BEA + i, hero.p + mine_right() * (2.1f + .5f * (i & 1)) + vec3{0, .5f, (i - 1) * 1.3f}, PI);
          talk(0,
               {{C_BEA, "Eleven minutes early. You're a very gentle getaway, dear."},
                {C_DOT, "I only prayed twice."},
                {C_FAY, "Same time next Wednesday?"},
                {C_BEA, "There was a paper in the box. Lott has bought a block on 47th Street. Isn't that yours?"}},
               [this] { pass(); });
          st = 7;
        }
      }
      break;
    }

    case 8: {  // the coin van and its escort
      static const std::vector<vec3> loop = {{264, 1, 380}, {264, 1, 0}, {264, 1, -380}, {440, 1, -456}, {440, 1, 0}, {440, 1, 456}, {264, 1, 456}};
      if (st == 0) {
        if (fresh)
          talk(0,
               {{C_MURRAY, "One van. Every quarter in the borough. It weighs nine tons and it drives like my brother-in-law."},
                {C_MURRAY, "It goes up Eighth and down Seventh, all day, with two Boot Boys in front and behind."},
                {C_DEX, "And we're going to stop it how?"},
                {C_MURRAY, "Rudely."}},
               [this] { next(); });
      } else if (st == 1) {
        vec3 p0{268, CURB, 330};
        if (!veh(0)) {
          goal(p0, "Find the coin van: 8th Av, near 42nd St", 6, false);
          if (len2(flat(p0 - hero.p)) < 125 * 125) {
            keep(5);
            need(0, VK_VAN, p0, -PI / 2, rgb(0x8a9298));
            need(1, VK_SEDAN, p0 + vec3{0, 0, -11}, -PI / 2, yellow);
            need(2, VK_SEDAN, p0 + vec3{0, 0, 11}, -PI / 2, yellow);
          }
        }
        if (veh(0)) {
          for (int i = 0; i < 3; i++)
            if (Vehicle *c = veh(i)) c->driver = DR_GANG;
          cnt = 1;
          num[1] = 1;
          next();
        }
      } else if (st == 2) {
        if (fresh) say(C_CHIP, "Coin One to base. Nine tons of laundry money, rolling. Nobody EVER robs a coin van. Over.");
        Vehicle *c = veh(0);
        if (!c || c->wrecked) {
          fail("Nine tons of quarters, all over the avenue. Every kid in Midtown says thank you.");
          return;
        }
        vec3 g = loop[cnt % loop.size()];
        if (near2(c->p, g, 16, 9)) cnt++;
        float d = len(c->p - hero.p);
        tough(veh(0), .35f, num[5]);
        if (float m = rammed(0)) {
          c->health = num[5] = std::max(.5f, c->health - std::min(.14f, m * .012f));
          snd.play(SX_CASH, .5f, 0, 1.6f);
        }
        num[1] = std::min(num[1], c->health);
        bool hot = num[1] < .97f;
        if (hot && num[2] == 0) {
          num[2] = 1;
          for (int i = 1; i < 3; i++)
            if (veh(i) && !veh(i)->wrecked) police.enlist(car[i].i, 2);
          say(C_CHIP, "Base! We're being ROBBED! ...No, I don't want to hold!");
        }
        drv[0].drive(*c, g, {0, 0, 0}, (hot ? 12.f : 9.f) * (d > 150 ? .6f : 1.f), hot, dt);
        for (int i = 1; i < 3; i++)
          if (Vehicle *e = veh(i)) {
            gDash.blip(e->p, 0xff6a3a, BI_ENEMY, true);
            if (!e->wrecked && !hot) drv[i].drive(*e, c->p + c->fwd() * (i == 1 ? 13.f : -13.f), {0, 0, 0}, 15, false, dt);
          }
        gDash.meter = sat((c->health - .55f) / .45f);
        gDash.meterName = "THE VAN";
        noGoal(hot ? "Keep ramming the coin van until the driver gives up" : "Ram the coin van off the road");
        gDash.goalOn = true;
        gDash.goal = c->p;
        gDash.blip(c->p, 0xffd040, BI_GOAL, true);
        beacons.add(c->p, 1.8f, 0xffc030);
        if (d > 420)
          num[3] += dt;
        else
          num[3] = 0;
        if (num[3] > 40) {
          fail("The van went home. It has a home. It has a HAMMOCK.");
          return;
        }
        if (c->health < .56f) {
          c->health = num[5] = .75f;
          for (float &q : c->toe) q *= .3f;
          c->in = VehCtl();
          c->in.brk = 1;
          c->driver = DR_NONE;
          c->mode = VM_SIM;
          act[1].put(C_CHIP, c->at({c->s().door.x, .4f, c->s().door.z - .8f}), c->yaw());
          act[1].walk(c->p + c->right() * -30.f + vec3{0, .5f, 0}, 4.4f, true);
          say(C_CHIP, "TAKE it! They pay me seven-fifty an hour! TAKE IT!");
          next();
        }
      } else if (st == 3) {
        Vehicle *c = veh(0);
        if (!c || c->wrecked) {
          fail("Nine tons of quarters, all over the avenue. Every kid in Midtown says thank you.");
          return;
        }
        if (c->driver < 0 && !aboard(0) && len(c->v) > .3f) {
          c->in = VehCtl();
          c->in.brk = 1;
          c->in.hand = true;
        }
        for (int i = 1; i < 3; i++)
          if (Vehicle *e = veh(i)) {
            if (!e->wrecked && e->driver == DR_GANG) gDash.blip(e->p, 0xff6a3a, BI_ENEMY, true);
          }
        if (t > 60 && t - dt <= 60) police.callOff();
        if (!atWheel(0, "Get in the coin van")) break;
        if (num[4] == 0) {
          keep();
          num[4] = 1;
          hero.heat = std::max(hero.heat, 1.f);
          say(C_MURRAY, "It JINGLES! I can hear it from here! My lot, 45th Street. Turn SLOWLY, it's nine tons!");
        }
        gDash.meter = sat(c->health / .75f);
        gDash.meterName = "THE VAN";
        if (num[4] == 1) {
          if (hero.heat > 0) {
            noGoal("Lose the police: hide, or use a spray shop");
            gDash.goalOn = true;
            gDash.goal = nearSpray();
            break;
          }
          num[4] = 2;
          say(C_MURRAY, "You lost them? In THAT? I'm telling my brother-in-law.");
        }
        goal(AT_COINS, "Drive the van to Murray's lot on 45th St", 3);
        if (at(AT_COINS, 5.5f) && len(hero.v) < 2) {
          act[0].put(C_MURRAY, AT_COINS + vec3{3.4f, .4f, 3}, PI);
          talk(0,
               {{C_MURRAY, "Three hundred thousand quarters. You know what this is, kid?"},
                {C_DEX, "Seventy-five grand?"},
                {C_MURRAY, "It's a back injury. Here's your share. In bills. I'm not an animal."}},
               [this] { pass(); });
          st = 4;
        }
      }
      break;
    }

    case 9: {  // the crosstown race
      const vec3 &g = RUN_CARS[0];
      auto grid = [&] {
        static const int kd[] = {VK_SPORT, VK_MUSCLE, VK_SPORT, VK_MUSCLE};
        static const unsigned c[] = {0x1a4fd8, 0xf5c518, 0xe8b81a, 0xf5a818};
        for (int i = 0; i < 4; i++) need(i, kd[i], g + vec3{(i / 2) * 7.f, 0, i & 1 ? -3.f : 1.2f}, PI, rgb(c[i]));
      };
      if (st == 0) {
        if (fresh)
          talk(0,
               {{C_CHIP, "First Avenue to the Hudson. No boots, no booting, no crying."},
                {C_DEX, "Who cried?"},
                {C_CHIP, "It was RAINING. It was raining in my HELMET. Just get in the car."}},
               [this] { next(); });
        grid();
      } else if (st == 1) {
        grid();
        if (atWheel(0, "Get in the blue Vesper GT")) {
          raceStart(RUN_CARS, 1, 12);
          for (int i = 1; i < 4; i++) raceFoe(i, 21.f + i);
          act[0].on = false;
          next();
        }
      } else if (st == 2) {
        if (dead(0)) {
          fail("Your car finished the race early. By itself. In pieces.");
          return;
        }
        if (hero.veh < 0 && race.count <= 0) {
          if ((num[1] += dt) > 14) regate();
        } else
          num[1] = 0;
        bool on = hero.veh >= 0;
        int e = raceStep(dt, "Race across town to the river");
        if (!on) atWheel(0, "Back in the car!");
        if (e == 1) {
          if (race.place == 1) {
            phone(C_CHIP, "OK. OK! You're faster. You want to know something? I hate parking. I wanted to be a FLORIST.", 1.5f);
            phone(C_CHIP, "Lott's moving the deed to your block in his own limousine. You didn't hear it from a florist.", 7.5f);
            pass();
          } else
            fail(fmt("Number %d. Chip has started a victory newsletter.", race.place));
        }
      }
      break;
    }

    case 10:  // off the flight deck
      if (st == 0) {
        if (fresh)
          talk(0,
               {{C_VIC, "Act three! The hero has lost everything. He looks at the river. The river looks back."},
                {C_VIC, "Up the ramp, down the flight deck, off the end, splash. Swim to the ladder. Emotion!"},
                {C_DEX, "Is the car waterproof?"},
                {C_VIC, "Is a TEAR waterproof? ACTION!"}},
               [this] { next(); });
        need(0, VK_SPORT, {-484, 1, 17}, PI, rgb(0xf0641a));
      } else if (st == 1) {
        need(0, VK_SPORT, {-484, 1, 17}, PI, rgb(0xf0641a));
        if (dead(0)) {
          fail("The car died in rehearsal. Vic has dedicated the film to it.");
          return;
        }
        if (atWheel(0, "Get in the orange Vesper GT")) {
          goal({-606, 14, 17}, "Up the ramp to the flight deck. Slowly: it turns left at the top", 2.4f);
          if (hero.p.y > 9 && hero.p.x < -600) next();
        }
      } else if (st == 2) {
        if (fresh) say(C_VIC, "Beautiful! Now WEST! Off the end! Think of your mother!");
        if (dead(0)) {
          fail("The car died in rehearsal. Vic has dedicated the film to it.");
          return;
        }
        if (hero.p.z > 38) num[1] = 1;
        const Vehicle *g = need(0, VK_SPORT, {-625, 15.3f, 44}, PI, rgb(0xf0641a));
        num[2] = !g || !aboard(0) || hero.p.y < 7 || len(g->v) > 1.5f ? 0.f : num[2] + (fabsf(g->in.thr) > .3f ? dt : 0.f);
        if (num[2] > 3.5f && !places.busy()) {
          num[2] = 0;
          places.dip([this] {
            if (cur != 10 || !aboard(0)) return;
            const vec3 p{-625, 15.3f, 44};
            player.toFoot(p, PI);
            cars.remove(car[0].i);
            car[0] = Slot();
            if (Vehicle *c = need(0, VK_SPORT, p, PI, rgb(0xf0641a))) player.enter(c->id);
            mcam.yaw = cam.yaw = PI;
            say(C_VIC, "CUT! Back to one! I have a second car. It is my cousin's. Do not tell him.");
          });
        }  // clipped the ramp and wedged in the deck
        if (aboard(0) && hero.p.y > 7) {
          if (num[1] == 0)
            goal({-604, 16, 34}, "Left, between the parked jets", 2.4f);
          else
            goal(DECK_END, "Full speed off the end of the flight deck", 4);
        }
        bool wet = hero.mode == PM_SWIM || (hero.veh >= 0 && hero.p.y < 3), off = hero.p.x < DECK_END.x - 6 || hero.p.y < 5;
        if (aboard(0) && hero.p.y > 7) num[0] = std::max(num[0], len(hero.v));
        if (off && !wet && !aboard(0) && hero.p.y > 7) atWheel(0, "Get back in. He's still filming");
        if (wet) {
          if (hero.p.x < DECK_END.x + 45)
            next();
          else {
            fail("Wrong end. That was the parking side of the river.");
            return;
          }
        }
        if (!aboard(0) && hero.mode == PM_FOOT) atWheel(0, "Get back in the car");
      } else if (st == 3) {
        if (fresh) {
          snd.play(SX_CHEER, .8f);
          gDash.say("CUT!", fmt("%.0f mph into the Hudson", num[0] * 2.237f), 0xffc020, 4);
          say(C_VIC, "I'm crying! The whole crew is crying! It's me and a cousin, but STILL!");
          say(C_VIC, "One question. You did take the camera out of the trunk?");
          say(C_DEX, "...What camera?");
        }
        noGoal("The scene is in the can. The can is in the river");
        if (gDash.line.empty() || t > 16) {
          phone(C_VIC, "The fish are professionals. We'll use the fish footage.", 1);
          pass();
        }
      }
      break;

    case 11: {  // everything at once
      if (st == 0) {
        if (fresh) {
          act[1].put(C_MURRAY, DEF[11].at + vec3{1.4f, 0, .5f}, -PI / 2);
          act[2].put(C_MO, DEF[11].at + vec3{-1.4f, 0, .4f}, -PI / 2);
          act[3].put(C_BEA, DEF[11].at + vec3{2.7f, 0, 1}, -PI / 2);
          talk(0,
               {{C_MINA, "Monday, Dex. Bulldozers. Nine floors of parking where the half pipe is."},
                {C_BEA, "He carries the deed with him, dear. In the limousine. Next to the mints."},
                {C_MURRAY, "The limo's in his private lot on 45th, off Eighth. Every cop in town eats free at his meters."},
                {C_MO, "Lorraine says: get it to her yard, and there's a ramp. Don't ask what's after the ramp."},
                {C_DEX, "What's after the ramp?"},
                {C_MINA, "New Jersey, mostly. GO!"}},
               [this] { next(); });
        }
      } else if (st == 1) {
        need(0, VK_LIMO, AT_LIMO, PI / 2, rgb(0x0c0d10));
        goal(AT_LIMO, "Steal Lott's limousine from the lot on 45th St", 2.4f);
        if (Vehicle *c = veh(0)) gDash.goal = c->p;
        if (goons.empty() && near2(AT_LIMO, hero.p, 90, 20) && Driver::loaded(AT_LIMO)) {
          goon(AT_LIMO + vec3{-3, 0, 4.6f}, PI / 2);
          goon(AT_LIMO + vec3{4, 0, 10}, PI / 2);
        }
        if (!goons.empty() && near2(AT_LIMO, hero.p, 13, 3) && num[6] == 0) {
          num[6] = 1;
          police.rouse(goons[0], "It's the skateboard guy! GET him!");
          police.rouse(goons[1], "Mr. Lott! He's touching the MINTS!");
        }
        if (aboard(0)) next();
      } else if (st >= 2 && st <= 4) {
        Vehicle *c = veh(0);
        if (!c || c->wrecked) {
          fail("The deed is ash. So is the limousine. So are the mints.");
          return;
        }
        tough(c, .5f, num[4]);
        if (hero.heat < police.cap) hero.heat = std::min(police.cap, hero.heat + dt * (st == 2 ? .05f : .5f));
        for (int i = 1; i < 4; i++)
          if (Vehicle *e = veh(i))
            if (!e->wrecked)
              if (e->driver == DR_GANG) gDash.blip(e->p, 0xff6a3a, BI_ENEMY, true);
        if (st == 2) {
          if (fresh) {
            keep();
            say(C_LOTT, "MY LIMOUSINE! MY DEED! MY MINTS! Boots! Cops! CONES! EVERYBODY!");
            phone(C_MINA, "Up Tenth, left on 57th, over the bridge. We're all listening on Murray's radio. No pressure.", 5);
            num[0] = 0;
          }
          need(1, VK_MUSCLE, {88, 1, 60}, -PI / 2, yellow);
          need(2, VK_VAN, {80, 1, 74}, -PI / 2, yellow);
          if (num[5] == 0 && (!near2(AT_LIMO, hero.p, 38, 9) || t > 30)) {
            num[5] = 1;
            police.cap = CAP[cur];
            hero.heat = std::max(hero.heat, 2.f);
          }  // the hunt is on once he is out of the lot, whose only gate they would block
          for (int i = 1; i < 3; i++)
            if (num[5] > 0 && veh(i) && !(cnt >> i & 1)) {
              cnt |= 1 << i;
              police.enlist(car[i].i, 2);
            }
          if (!atWheel(0, "Get back in the limousine")) break;
          goal({-150, 6, -757}, "Get the limousine to the bridge: 57th St and 10th Av", 6);
          if (hero.p.x < -120 && fabsf(hero.p.z - BR_Z) < 14) next();
        } else if (st == 3) {
          static const vec3 tank{-900, 46, -764}, wall[] = {{-640, 46, -769}, {-643, 46, -763}, {-1180, 46, -769}, {-1184, 46, -758}};
          if (fresh) {
            keep();
            say(C_LOTT, "He's on the BRIDGE! Close the bridge! What do you mean, we don't OWN the bridge? BUY the bridge!");
          }
          for (int i = 0; i < 4; i++)
            if (Vehicle *w = need(4 + i, VK_POLICE, wall[i], i & 1 ? 1.9f : 1.2f)) {
              w->siren = true;
              w->lights |= VL_SIREN;
            }
          if (Vehicle *k = need(8, VK_TRUCK, tank, PI - .5f, rgb(0xd8d2c0))) {
            if (len(k->p - hero.p) < 70 && !k->wrecked && num[1] == 0) {
              num[1] = 1;
              phone(C_MURRAY, "Kid, there's a truck on the bridge and it's SMOKING. Is it supposed to be SMOKING?");
            }
            if (num[1] == 1 && hero.p.x < k->p.x + 34 && !k->wrecked) {
              num[1] = 2;
              cars.explode(k->id);
            }
          }
          if (!atWheel(0, "Get back in the limousine")) break;
          goal({-1400, 42, -757}, "Across the bridge to New Jersey. Nothing stops for red", 6, false);
          if (hero.p.x < NJ_TOP - 6) next();
        } else {  // a dead end with a plywood ramp, a cliff, a road at its foot and then the river
          if (fresh) {
            keep();
            say(C_LORRAINE, "I see you, hon! Left on Palisade Avenue, left on Duer Place. It's a dead end.");
            say(C_DEX, "And THEN what?");
            say(C_LORRAINE, "Then it's a dead end with a RAMP. I built it for a dentist. Do not brake.");
            num[2] = 0;
          }
          bool river = hero.p.x > NJ_SHORE && hero.p.x < SHORE_W && (hero.mode == PM_SWIM || hero.p.y < 0);
          if (river) {
            next(5);
            return;
          }
          if (num[2] == 2)
            hero.hp = std::max(hero.hp, .3f);
          else if (!atWheel(0, "Get back in the limousine"))
            break;
          if (num[2] == 0 && near2(AT_TURN, hero.p, 34, 8)) {
            num[2] = 1;
            c->health = std::max(c->health, .4f);
            keep();
            say(C_LOTT, "It's a DEAD END! Everybody wait at the corner! He HAS to come back out!");
          }
          if (hero.p.y < 25 && fabsf(hero.p.x - NJ_SHORE) < 130) num[2] = 2;
          if (num[2] == 0)
            goal(AT_TURN, "To Duer Place: go left on Palisade Av", 6);
          else if (num[2] == 1)
            goal(AT_CLIFF, "Floor it! Off the end of Duer Place, into the Hudson", 5);
          else {
            if (num[3] == 0) {
              num[3] = 1;
              say(C_LORRAINE, "Still rolling? Good. The river is the wet thing straight ahead.");
            }
            goal(AT_RIVER, "Across River Road and into the Hudson!", 5);
          }
        }
        if (t > 20 && t - dt <= 20 && st == 2) say(C_LOTT, "One hundred dollars to whoever boots that car! ...FIVE hundred! ...In VOUCHERS!");
      } else if (st == 5) {
        if (fresh) {
          own = false;
          hero.heat = 0;
          snd.play(SX_CHEER, 1);
          gDash.say("SPLASH", "Officially, he drowned. Officially, so did the limousine.", 0xffc020, 4);
          say(C_LOTT, "He's gone. The deed is gone. It's all at the bottom of the... what do you mean, a FREEZER BAG?");
        }
        hero.hp = std::max(hero.hp, .4f);
        hero.heat = 0;
        noGoal("Hold your breath");
        if (t > 7) {
          places.dip([this] {
            if (cur != 11) return;
            vec3 p = onLand(DEF[11].at + vec3{0, .5f, -2.2f});
            W.stream(p, {0, 0, 0}, true);
            player.toFoot(p, PI / 2);
            mcam.yaw = PI / 2;
            hero.hp = 1;
            act[0].put(C_MINA, DEF[11].at, -PI / 2);
            act[1].put(C_MURRAY, DEF[11].at + vec3{1.4f, 0, .5f}, -PI / 2);
            act[2].put(C_MO, DEF[11].at + vec3{-1.4f, 0, .4f}, -PI / 2);
            act[3].put(C_BEA, DEF[11].at + vec3{2.7f, 0, 1}, -PI / 2);
            act[4].put(C_LORRAINE, DEF[11].at + vec3{-2.8f, 0, 1}, -PI / 2);
            act[5].put(C_VIC, DEF[11].at + vec3{4, 0, .6f}, -PI / 2);
            act[6].put(C_CHIP, DEF[11].at + vec3{-4.1f, 0, .8f}, -PI / 2);
            talk(0,
                 {{C_MINA, "You're soaked. You smell like the Hudson. Is that..."},
                  {C_DEX, "The deed. In a freezer bag. Lorraine thinks of everything."},
                  {C_LORRAINE, "I ship cars in water, hon."},
                  {C_VIC, "We filmed the whole thing! It has a beginning! I've NEVER had a beginning!"},
                  {C_CHIP, "I brought flowers. It's a new thing I'm trying."},
                  {C_MURRAY, "So who owns the block?"},
                  {C_MINA, "It says here: 'the bearer'. Dex, hold this. Now... who wants to skate?"}},
                 [this] { pass(); });
          });
          st = 6;
        }
      }
      break;
    }
    default:
      break;
  }
}
