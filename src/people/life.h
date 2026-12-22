// GRIDLOCK '02 - street life: who is about and where they go
#pragma once
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "render/gpu_mesh.h"
#include "render/view.h"
#include "world/solids.h"
#include "world/world.h"
#include "world/events.h"
#include "people/skeleton.h"
#include "people/gait.h"
#include "game/snapshot.h"
#include "people/ragdoll.h"
#include "audio/synth.h"
#include "physics/debris.h"
#include "people/lines.h"
#include "people/walk_net.h"
#include "people/carry.h"

struct Life {
  enum Mode {
    M_WALK,
    M_GO,
    M_ACT,
    M_SIT,
    M_STAND,
    M_FLEE,
    M_COWER,
    M_GAWK,
    M_FIGHT,
    M_DIVE,
    M_DOWN,
    M_CHASE,
    M_HANDS,
    M_PUPPET
  };  // GO: heading for a spot to do something; ACT: doing it. STAND: has a place of his own. CHASE: after the car that was taken from him. PUPPET: another
      // module moves this one
  enum Act {
    AC_NONE,
    AC_SHOP,
    AC_TEXT,
    AC_CALL,
    AC_BOOTH,
    AC_SMOKE,
    AC_PAPER,
    AC_PHOTO,
    AC_CHAT,
    AC_HAIL,
    AC_BUY,
    AC_VEND,
    AC_BUS,
    AC_NOD,
    AC_DANCE,
    AC_WATCH,
    AC_COPS,
    AC_MAP,
    AC_REST
  };
  struct Npc {
    bool on = false;
    int id = 0;
    vec3 p, v;
    float yaw = 0, want = 1.3f, sp = 0, phase = 0, react = 0, sayT = 0;
    const char *say = nullptr;
    Look look;
    int rag = -1;
    int pal = -1, mode = M_WALK, act = AC_NONE, lk = -1, link = -1, next = -1, mate = -1, site = -1, post = -1, car = -1, hold = HD_NONE, kit = 0, by = 0,
        pose = PK_NONE;
    bool lead = true, jog = false, fan = false, tourist = false, vendor = false, jay = false, puppet = false, mood = false;
    const Lines *lines = nullptr;  // lk: his clothes in gWardrobe. lead: of a pair, the one who picks the way. pal: who sits next to him. by: who floored him.
                                   // mood: gets up angry. lines: what he will say when it sinks in. pose: for a puppet
    float lat = 0, t = 0, think = 0, stopT = 20, stun = 0, cool = 0, hp = 1, cheer = 0, clap = 0, phone = 0, talk = 0, gaze = 0, hype = 0, hypeT = 0,
          guts = .5f, stuck = 0, limp = 0, a = 0, b = 0, face = 0, bite = 0, eyeT = 0, dread = 0, downT = 0, fuss = 0, slow = 1, petYaw = 0, petPh = 0,
          petV = 0, gy = 0;
    vec3 dir{1, 0, 0}, goal, home, slide, from, eye, pet,
        was;  // t: seconds left, or since it began. dread: until fear takes over, fuss: how long it then lasts, from: of what. eye: what he looks at for eyeT
              // seconds. guts: 0 timid .. 1 brave. was: where he stood when last checked for progress. gy: the floor under him
  };
  struct Site {
    int kind;
    vec3 p;
    float yaw;
    int who = -1;
    float cool = 0;
  };  // a place to do something: see survey()
  enum SiteKind {
    ST_SEAT,
    ST_PICNIC,
    ST_BOOTH,
    ST_VEND,
    ST_COUNTER,
    ST_NEWS,
    ST_BUS,
    ST_BUSSEAT,
    ST_LEDGE
  };  // LEDGE: a wall or a rim that skaters use as well
  struct Bird {
    vec3 p, v, home, tgt;
    float yaw = 0, flap = 0, t = 0, fly = 0, peck = 0, pt = 0, scare = -1, top = 0, low = 0;
    int st = 0;
  };  // st: -1 none, 0 on the ground, 1 in the air
  Ragdoll rag[RAG_N];
  int ragOf[RAG_N];
  Npc npc[NPC_ALL];
  Bird bird[BIRD_N];
  Rng r{4242};
  GpuMesh boardMesh;
  WalkNet net;
  std::vector<Site> sites;
  std::vector<std::pair<float, int>> pool;
  int ids = 0;
  long tick = 0;  // pool: running length of the walks near the player
  vec3 me{1e6f, 0, 1e6f}, mv, seenAt{1e6f, 0, 1e6f}, poolAt{1e6f, 0, 1e6f}, nestAt{1e6f, 0, 1e6f};
  float spd = 0, hitT[NPC_N] = {}, hushT = 0, fightT = 0, gawkT = 0, calling = 0, wingT = -9;
  int seenVer = -1, count = 0;
  bool wasBailed = false;
  const char *heard[32] = {};
  int heardAt = 0;
  struct Call {
    vec3 p;
    float t;
  };
  std::vector<Call> calls;  // people who got through to the police: where the trouble was, and when (gTime). The police module empties it

  template <class T>
  struct Span {
    T *b, *e;
    T *begin() const { return b; }
    T *end() const { return e; }
  };
  Span<Npc> folk() { return {npc, npc + NPC_N}; }
  Span<const Npc> folk() const { return {npc, npc + NPC_N}; }  // passers-by only: the slots behind them mirror the police module's people
  void init();

  // ---- who is about, and how they get around ----
  static vec3 side(vec3 d) { return {-d.z, 0, d.x}; }
  template <class F>
  static bool solidNear(vec3 p, float r, F &&fn) {
    bool o = false;
    W.near(p.x, p.z, r, [&](int, const Solid &s) { return o = fn(s); });
    return o;
  }
  static float toYaw(vec3 d) { return atan2f(d.z, d.x); }
  const WalkNet::Link &at(int i) const { return net.link[i]; }
  static float hourly(float h, float day, float eve, float dead);
  static float bustle(vec3 p);

  void leave(Npc &n);
  void part(int i);
  void drop(int i);
  void reset();
  bool seen(vec3 p) const;
  bool crowded(vec3 p, float rad, int skip = -1) const;
  int slot() const;

  void poll();
  int somewhere(float r0, float r1, float &s, float &lat, vec3 &p);
  int arrive(bool now);
  void pair(int i, int m, float lat);
  static bool stand(vec3 &p);
  void shelter(Npc &n);
  void cast(Npc &n);

  // ---- places to do something: benches, telephones, food carts, bus stops ----
  void perches(const Rail &q, const Rail *twin);
  void survey();
  // The regulars of the skate block, who are always there.
  struct Post {
    vec3 p;
    float yaw;
    int act, mode;
    bool fan;
  };
  static const std::vector<Post> &posts();
  int settle(vec3 p, float yaw, int mode, int act);
  void staff(bool now);

  // ---- walking ----
  int carAt(vec3 p, float pad) const;
  bool roadClear(const WalkNet::Link &l, float need) const;
  bool mayCross(const Npc &n, const WalkNet::Link &l) const;
  int choose(bool jog, int from, const vec3 *away = nullptr);
  bool follow(Npc &n, float ahead, bool panic);
  void steer(Npc &n, int i, float speed, bool keep);
  void apart(float dt);
  // ---- voices ----
  static bool up(const Npc &n) { return n.on && n.rag < 0 && n.mode != M_DOWN && n.mode != M_DIVE; }  // on his feet and able to react
  static bool upset(const Npc &n) {
    return n.mode == M_FLEE || n.mode == M_COWER || n.mode == M_FIGHT || n.mode == M_CHASE || n.mode == M_HANDS || n.mode == M_DIVE;
  }
  void speak(Npc &n, const Lines &l, bool loud = false);
  void shout(const Npc &n, float vol) { noiseAt(SX_SHOUT, n.p, vol, n.look.fem ? r.r(1.45f, 1.7f) : r.r(.85f, 1.05f)); }
  void look(Npc &n, vec3 at, float t) {
    n.eye = at;
    n.eyeT = std::max(n.eyeT, t);
  }
  void cheer(vec3 at, float amt);
  void admire(vec3 at);
  void applaud(vec3 at, float amt, float R, const Lines &l);
  void gasp(vec3 at, const Lines &l);

  // ---- changes of heart ----
  void resume(Npc &n);
  void startle(Npc &n, vec3 at, float k) {
    n.react = std::max(n.react, k);
    look(n, at, 1.8f);
  }
  void flee(int i, vec3 from, float t);
  void alarm(vec3 at, float R, const Lines &l, float t);
  void gather(vec3 at_, float R, float share, const Lines &l);
  int witness(vec3 p, float r_) const;
  void report(vec3 at, float R, float share);

  // ---- what just happened ----
  void hear(float dt, bool bailed);
  void brawl(vec3 at, int victim);
  void struck(const Event &e);

  // ---- being hit ----
  int limp(int i);
  void hit(int i, vec3 at_, vec3 dv, float dmg);
  void provoke(int i, vec3 from);
  static const Lines &robbed(int car);
  int eject(vec3 p, float yaw, const Look &k, const Skel *from = nullptr, vec3 v = {0, 0, 0}, int car = -1);
  int stepOut(vec3 p, float yaw, const Look &k, int mood);
  int hire(const Look &k, vec3 p, float yaw);
  void release(int i);
  // ---- one person, one tick ----
  static float kerbSide(const WalkNet::Link &l) { return l.hi > -l.lo ? -1.f : 1.f; }  // which hand the road is on: 1 right, -1 left
  void unseat(Npc &n);
  void sit(Npc &n, const Site &s);
  bool aimedAt(const Npc &n) const;

  void threats(float dt);
  void chatter();
  void pause(int i);
  static bool blocked(vec3 p, float rad);

  void ragged(Npc &n, int i, float dt);
  static void stride(Npc &n, float dt);
  void heel(Npc &n, float dt);

  bool person(int i, float dt, bool bailed);
  void unstick(Npc &n, int i);
  // ---- pigeons ----
  static bool openGround(vec3 p);
  vec3 roost(vec3 c);
  void nest();
  void flock(float dt);
  // ---- the crowd beyond ----
  // Past a few dozen metres people are only figures: they follow the pavement and the lights and nothing else. One who comes close becomes somebody, and
  // somebody who wanders off becomes a figure again.
  enum FarBits { FG_JOG = 16, FG_STILL = 32, FG_TOUR = 64, FG_RUN = 128 };
  struct Fig {
    int link = -1, next = -1, look = 0, id = 0, kit = 0, mate = -1;
    float s = 0, lat = 0, want = 1.3f, v = 0, wait = 0, to = 0;
  };  // mate: the figure he walks behind. to: where he would rather walk, to pass a lamp post
  Fig fig[FAR_N];
  int figs = 0;
  float hush = 0;  // 0 as usual .. 1 nobody dares to be out: set every tick by zombie time
  float rIn = 60, rOut = 130, wantIn = 30, wantFar = 100;  // rIn: people live within, rOut: figures within
  vec3 spot(const WalkNet::Link &l, float s, float lat) const { return l.p + l.d * s + side(l.d) * lat; }
  static float figPhase(int kit, float s, float scale) { return kit & (FG_JOG | FG_RUN) ? s * TAU / strideOf(kit & FG_RUN ? 4.5f : 3.1f) : s * 4.75f / scale; }
  int blank() const;
  void lose(int i);

  void newcomer(bool now);
  bool promote(int i);
  bool demote(int i);
  void figures(float dt);
  bool makeRoom();
  int tally();
  void fill();
  void populate(float dt);

  int step(float dt, vec3 sp, vec3 sv, bool bailed);
  void write(Snap &s) const;
  void draw(MB &b, const Snap &s, const View &v);
};
