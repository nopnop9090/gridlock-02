// GRIDLOCK '02 - see commands.h
#include "night/commands.h"

#include <algorithm>

#include "game/snapshot.h"
#include "night/atmosphere.h"
#include "night/errands.h"
#include "night/night.h"
#include "night/progress.h"
#include "night/stands.h"
#include "tools/script.h"
#include "ui/front.h"
#include "world/world.h"
#include "zombies/zombies.h"

void nightCommands() {
  using tools::Args;
  typedef std::string Str;
  tools::command("night", [](const Args &a) -> Str {
    const Str w = a.str(0);
    if (w == "begin") return night.begin(NW_SCRIPT), "";
    if (w == "end") return night.end(NW_SCRIPT), "";
    if (w == "phase") return night.jump((int)a.num(1)), "";
    if (w == "left") return night.left = (float)a.num(1), "";
    if (w == "next") return night.next = (float)a.num(1), "";
    if (w == "nights") return night.nights = (int)a.num(1), night.lived = night.nights > 0, "";
    if (w == "heat") return night.fixHeat = (float)a.num(1), "";  // below 0: as it comes
    if (w == "dread") return night.fix = (float)a.num(1), "";
    if (w == "at") return atmosphere.pinned = (float)a.num(1), "";
    if (w == "kill") {  // as if n had fallen in front of him
      for (int i = 0; i < (int)a.num(1, 1); i++) night.killed(i % 7 ? ZK_SHAMBLER : ZK_RUNNER, hero.p + yawDir(hero.yaw + i * .3f) * (4.f + i % 5) + vec3{0, 1, 0}, hero.weapon, i % 3 == 0);
      return "";
    }
    return "night: begin, end, phase n, left s, next s, nights n, heat h, dread d, at degrees, kill n";
  });
  tools::command("rank", [](const Args &a) -> Str {
    const int n = std::max(0, std::min(+Progress::RANK_MAX, (int)a.num(0)));
    progress.xp = Progress::need(n);
    progress.rank = n;
    return "";
  });
  tools::command("xp", [](const Args &a) -> Str { return progress.earn((int)a.num(0)), ""; });
  tools::command("infect", [](const Args &a) -> Str {
    progress.infection = sat((float)a.num(0));
    return "";
  });
  tools::command("hurt", [](const Args &a) -> Str { return hero.hurt((float)a.num(0, 1)), ""; });
  tools::command("medkits", [](const Args &a) -> Str {
    progress.medkits = std::max(0, std::min(+Progress::MEDKITS, (int)a.num(0)));
    return "";
  });
  tools::command("shop", [](const Args &) -> Str { return front.enter(Front::DEPOT_), ""; });
  tools::command("clinic", [](const Args &) -> Str { return front.enter(Front::CLINIC_), ""; });
  tools::command("errand", [](const Args &a) -> Str { return errands.begin((int)a.num(0)) ? "" : "no place for it here"; });
  tools::command("stand", [](const Args &a) -> Str {  // the nearest free place for a booth
    vec3 p;
    float yaw;
    if (!Stands::find({(float)a.num(0), 0, (float)a.num(1)}, p, yaw)) return printf("stand none\n"), "";
    printf("stand {%.2ff, %.2ff, %.2ff}, %.4ff\n", p.x, p.y, p.z, yaw);
    return "";
  });
  // one by one for the command expect, and together
  tools::report("phase", [] {
    static const char *N[] = {"day", "dusk", "hunt", "frenzy", "dawn"};
    return fmt("\"%s\"", N[night.phase]);
  });
  tools::report("rank", [] { return fmt("%d", progress.rank); });
  tools::report("infection", [] { return fmt("%.2f", progress.infection); });
  tools::report("medkits", [] { return fmt("%d", progress.medkits); });
  tools::report("nights", [] { return fmt("%d", night.nights); });
  tools::report("kills", [] { return fmt("%d", night.kills); });
  tools::report("night", [] {
    static const char *N[] = {"day", "dusk", "hunt", "frenzy", "dawn"};
    return fmt("{\"phase\": \"%s\", \"left\": %.1f, \"next\": %.1f, \"dread\": %.2f, \"heat\": %.2f, \"kills\": %d, \"streak\": %d, \"nights\": %d, \"errand\": %d, "
               "\"cash\": %ld}",
               N[night.phase], night.left, night.untilNext(), night.dread, night.heat, night.kills, night.streak, night.nights, errands.cur, night.cash);
  });
  tools::report("progress", [] {
    return fmt("{\"xp\": %d, \"rank\": %d, \"infection\": %.3f, \"medkits\": %d, \"hp\": %.2f}", progress.xp, progress.rank, progress.infection, progress.medkits, hero.hp);
  });
}
