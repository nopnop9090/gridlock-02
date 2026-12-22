// GRIDLOCK '02 - skating: scoring, bails
#include "skate/skater.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "core/math.h"
#include "core/random.h"
#include "map/jersey.h"
#include "map/roads.h"
#include "world/solids.h"
#include "world/world.h"
#include "people/skeleton.h"
#include "people/skater_pose.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "vehicles/car_solid.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "people/life.h"
#include "people/life_crowd.h"

const Gap GAPS[] = {{"Seven-Stair Gap", {-41, 1, 30.4f}, {-31, 3, 36}, {-41, 0, 18}, {-31, .4f, 28.7f}, 500},
                    {"Kicker Gap", {-10.2f, .06f, -1}, {-7, 2, 1.7f}, {-3.6f, -.1f, -1.2f}, {4, 1, 1.9f}, 400},
                    {"Kicker Gap", {-3.5f, .06f, -1}, {-.3f, 2, 1.7f}, {-15, -.1f, -1.2f}, {-6.9f, 1, 1.9f}, 400},
                    {"Bank Drop", {-28, 1, 30.4f}, {-9, 3, 36}, {-28, 0, 16}, {-9, .4f, 27.5f}, 350},
                    {"Terrace to Park", {-9, 1, 31}, {-5.5f, 3, 38.5f}, {-5.9f, 0, 29}, {4, .4f, 39}, 300},
                    {"Funbox Transfer", {15.3f, .3f, 22}, {19, 2.5f, 28}, {24.7f, 0, 22}, {34, 1.2f, 28}, 350},
                    {"Funbox Transfer", {24.6f, .3f, 22}, {28.5f, 2.5f, 28}, {9, 0, 22}, {18.9f, 1.2f, 28}, 350},
                    {"Loading Dock Drop", {39.5f, .9f, -11.5f}, {54, 2.5f, -9.4f}, {38, -.1f, -9.7f}, {56, .3f, 5}, 200},
                    {"Library Steps Gap", {773.5f, 1.2f, 438}, {777, 3.4f, 477}, {778.7f, -.1f, 434}, {796, .5f, 481}, 600},
                    {"Library Double Set", {755, 2.4f, 438}, {771.8f, 5, 477}, {778.7f, -.1f, 434}, {796, .5f, 481}, 1500},
                    {"Post Office Gap", {242, 1.6f, 1002}, {246, 3.2f, 1053}, {248.6f, -.1f, 998}, {268, .5f, 1057}, 700},
                    {"Post Office Double Set", {220, 3.3f, 1002}, {240.6f, 6, 1053}, {248.6f, -.1f, 998}, {268, .5f, 1057}, 2000},
                    {"Twelve Stair Gap", {718, 2, -174}, {752, 4.5f, -166.6f}, {715, -.1f, -163.7f}, {755, .5f, -146}, 900},
                    {"Twelve Stair Gap", {718, 2, -214}, {752, 4.5f, -206}, {715, -.1f, -234}, {755, .5f, -216.3f}, 900},
                    {"Rink Side Gap", {745.2f, 2, -187}, {756, 4.5f, -175}, {726, -.1f, -190}, {742.6f, .5f, -172}, 900},
                    {"Church Steps Gap", {807.6f, 1.3f, -288}, {818, 3.5f, -244}, {788, -.1f, -292}, {805.2f, .5f, -240}, 600},
                    {"Zoo Gate Gap", {768, 1.3f, -1120}, {777.8f, 3.5f, -1110}, {780.2f, -.1f, -1124}, {796, .5f, -1106}, 600},
                    {"Marble Steps Gap", {1341, 1, -500}, {1351, 3, -489}, {1338, -.1f, -487.5f}, {1354, .5f, -472}, 500},
                    {"Marble Steps Gap", {1356.9f, 1, -486}, {1368, 3, -474}, {1338, -.1f, -489}, {1355.4f, .5f, -471}, 500},
                    {"Arena Steps Gap", {379, 1, 1015.6f}, {391, 3, 1026}, {376, -.1f, 1000}, {394, .5f, 1014.1f}, 500},
                    {"Arena Steps Gap", {379, 1, 1029}, {391, 3, 1039.4f}, {376, -.1f, 1040.9f}, {394, .5f, 1055}, 500},
                    {"Angel Steps Gap", {529, 4.5f, -1172.6f}, {559, 7, -1160}, {526, 2.3f, -1191}, {562, 2.8f, -1176.6f}, 1000},
                    {"Angel Steps Gap", {531, 2.3f, -1192.6f}, {557, 4.5f, -1180}, {526, 1.2f, -1212}, {562, 1.8f, -1194.3f}, 500}};

// ---- scoring ----------------------------------------------------------------
void Skater::beginRec() {
  if (!cb.on && !(rec.valid && st == SK_AIR)) {
    rec = TrickRec();
    rec.valid = true;
    rec.t0 = tick;
  }
}

std::string Skater::comboTitle() const {
  std::string t;
  for (size_t i = 0; i < cb.names.size() && i < 6; i++) t += (i ? " + " : "") + cb.names[i];
  if (cb.names.size() > 6) t += " ...";
  return t;
}

// The same trick again within the last few is worth less each time, and its third showing in a combo adds no multiplier.
void Skater::trick(const std::string &name, float pts, bool fresh) {
  if (!cb.on) {
    cb = Combo();
    cb.on = true;
    tired = 0;
    bare = 0;
  }
  float k = std::max(.4f, powf(.82f, (float)std::count(recent.begin(), recent.end(), name)));
  recent.push_back(name);
  if (recent.size() > 14) recent.erase(recent.begin());
  int p = std::max(5, (int)lroundf(pts * k / 5) * 5);
  cb.base += p;
  if (fresh && std::count(cb.names.begin(), cb.names.end(), name) < 2) cb.mult++;
  cb.names.push_back(name);
  cb.timer = COMBO_T;
  popup(name + "  +" + std::to_string(p), {1, .95f, .82f, 1}, 26);
}

void Skater::bank() {
  if (!cb.on) return;
  long v = (long)cb.base * std::max(1, cb.mult);
  score += v;
  best = std::max(best, v);
  int m = cb.mult;
  lastBankT = 0;
  last.title = rec.title = comboTitle();
  last.pts = rec.pts = v;
  if (v >= 100) {
    const char *w = v >= 20000 ? "LEGENDARY!  " : v >= 8000 ? "UNREAL!  " : v >= 2500 ? "SICK!  " : v >= 900 ? "SOLID!  " : v >= 300 ? "NICE!  " : "";
    banner = m > 1 ? fmt("%s%s x %d = %s", w, commas((long)cb.base).c_str(), m, commas(v).c_str()) : fmt("%s+%s", w, commas(v).c_str());
    bannerT = 0;
    bannerKind = v >= 2500 ? 2 : 1;
  }
  if (v >= 300) snd.play(SX_BANK, .5f, 0, v >= 2500 ? 1.19f : 1);
  if (v >= 1500)
    life.cheer(pos, sat(v / 6000.f + .3f));
  else if (v >= 100)
    life.admire(pos);
  cb = Combo();
  manNew = true;
}

void Skater::saveRec(bool bail, const char *why) {
  if (!rec.valid) return;
  rec.t1 = tick;
  rec.bail = bail;
  rec.title = comboTitle();
  if (rec.title.empty()) rec.title = why;
  rec.pts = (long)cb.base * std::max(1, cb.mult);
  last = rec;
}

// ---- helpers ----------------------------------------------------------------
int Skater::quarterAt(vec3 p) {
  int r = -1;
  W.near(p.x, p.z, .1f, [&](int i, const Solid &o) {
    float u, v;
    if (o.t == SOL_QUARTER && o.local(p.x, p.z, u, v)) {
      r = i;
      return true;
    }
    return false;
  });
  return r;
}

// Push p out of walls. Overlap that this tick's motion did not cause (a riser just dropped off) eases out instead of jumping.
bool Skater::walls(vec3 &p, float rad, float step, float h, vec3 &wn, int ignore) const {
  vec3 q = p;
  if (!W.collide(q, rad, step, h, wn, ignore)) return false;
  vec3 d = q - p;
  float l = len(d), mx = .015f + 1.2f * DT * std::max(0.f, -dot(vel, wn));
  if (l > mx) d *= mx / l;
  p += d;
  return true;
}

void Skater::toAir(bool pop) {
  st = SK_AIR;
  tow = over = -1;
  hops = 0;
  airT = 0;
  spin = 0;
  spinV = 0;
  popped = pop;
  airTricks = 0;
  grabT = 0;
  grab = 0;
  grabScored = false;
  takeoff = pos;
  airTop = pos.y;
  vert = false;
  align = false;
  manual = false;
  manNew = true;
  pushT = -1;
  catchT = 9;
  flipBuf = nullptr;
  popBufT = 0;
  charging = false;
  crouch = 0;
  tl = 1;
}

void Skater::pop(float c) {
  beginRec();
  bool slope = n.y > .75f;
  float vy = lerp(3.55f, 5.35f, sat(c));
  vec3 nn = n;
  int si = W.ground(pos.x, pos.z, pos.y + .1f).id;
  if (si >= 0 && W.sol[si].t == SOL_QUARTER &&
      dot(vel, vec3{W.sol[si].cs, 0, W.sol[si].sn}) >
          .8f) {  // popping anywhere on the way up a transition keeps its speed, turned upwards, and adds height at the lip
    const Solid &q = W.sol[si];
    vec3 o{q.cs, 0, q.sn};
    float k = dot(vel, o), rise = 2 * GRAV * std::max(0.f, q.yb - pos.y), e = k * k + vel.y * vel.y - rise, b = vy * .45f;
    vel -= o * k;
    vel.y = e > 0 ? sqrtf((sqrtf(e) + b) * (sqrtf(e) + b) + rise) : sqrtf(std::max(0.f, e + rise)) + b * .5f;
  } else {
    vel += slope ? norm(n * .35f + vec3{0, .65f, 0}) * vy : vec3{0, vy * .5f, 0};
    if (slope) vel.y = std::max(vel.y, 1.5f);
  }
  toAir(true);
  launchVert(nn, si);
  event(0);
  pitchV = 1;
  snd.play(SX_POP, .55f + .35f * c, 0, r.r(.94f, 1.06f));
}

// Leaving a quarter pipe upwards: stay over the transition and come back down on it.
bool Skater::launchVert(vec3 nn, int si) {
  if (si < 0 || W.sol[si].t != SOL_QUARTER) return false;
  const Solid &q = W.sol[si];
  float u, v;
  q.local(pos.x, pos.z, u, v, .3f);
  vec3 o{q.cs, 0, q.sn};
  if (vel.y < .8f || dot(vel, o) < -1.5f) return false;
  vec3 al = projPlane(vel, o);
  float ap = pos.y + vel.y * vel.y / (2 * GRAV);
  if (popped && len(flat(al)) > 3.2f && ap > q.yb - .45f && ap < q.yb + .15f)
    vel.y = sqrtf(2 * GRAV * std::max(.05f, q.yb + .16f - pos.y));  // a carve that nearly makes the coping gets there
  vert = true;
  vertQ = si;
  up = nn;
  vertU = pos.y + vel.y * vel.y / (2 * GRAV) > q.yb + .12f ? q.hx - .34f : std::max(-q.hx, u - .25f);
  return true;
}

void Skater::vertPath(bool toDeck) {  // steer the drift so the way down meets the ramp just under the lip (or the deck, holding S)
  const Solid &q = W.sol[vertQ];
  float u, v;
  q.local(pos.x, pos.z, u, v);
  if (fabsf(v) > q.hz) {
    vert = false;
    return;
  }
  float t1 = vertU;
  if (toDeck && vertU > 0 && airTop > q.yb + .1f) t1 = q.hx + .5f;
  vec3 o{q.cs, 0, q.sn};
  float dy = pos.y - q.top(t1), k = vel.y * vel.y + 2 * GRAV * dy, t = k > 0 ? (vel.y + sqrtf(k)) / GRAV : 0, now = dot(vel, o);
  vel += o * (damp(now, clampf((t1 - u) / std::max(t, .10f), -2.2f, 2.2f), 14, DT) - now);
}

void Skater::startFlip(const FlipDef &f) {
  flip = &f;
  flipT = 0;
  flipDur = f.dur;
  flipN = 1;
  event(1);
  snd.play(SX_WHOOSH, .5f);
}

void Skater::flipKey(const FlipDef &f) {  // airborne key press: start, extend to a double or triple, or keep it for the next pop
  if (!flip) {
    if (tl < f.dur * .40f) {
      flipBuf = &f;
      flipBufT = .3f;
    } else
      startFlip(f);
    return;
  }
  float ext = f.dur * .62f;
  if (flip == &f && flipN < 3 && flipT < flipDur * .75f && flipDur + ext - flipT < tl * 1.3f) {
    flipN++;
    flipDur += ext;
    event(1);
    snd.play(SX_WHOOSH, .5f, 0, 1.15f);
  }
}

void Skater::endFlip() {
  if (!flip) return;
  if (fmodf(fabsf(flip->shove) * flipN * 2, 2) > .5f) boardRev = !boardRev;
  const char *mul[] = {"", "", "Double ", "Triple "};
  trick(std::string(mul[flipN]) + flip->name, flip->pts * (flipN == 1 ? 1.f : flipN == 2 ? 2.4f : 4.2f));
  airTricks++;
  flip = nullptr;
  catchT = 0;
  snd.play(SX_CATCH, .5f);
}

// ---- bail -------------------------------------------------------------------
void Skater::bail(const char *why) {
  if (st == SK_BAIL) return;
  bool fresh = !cb.on && st != SK_AIR;
  beginRec();
  if (fresh) rec.t0 = std::max(0L, tick - 50);
  event(4);
  saveRec(true, why);
  st = SK_BAIL;
  tow = -1;
  bailT = 0;
  vec3 v = vel;
  if (len(v) > 10) v = norm(v) * 10;
  vec3 h = flat(v) + yawDir(yaw) * .01f, ax = norm(cross(vec3{0, 1, 0}, h));
  float tum = 1.0f + .32f * std::min(len(h), 7.f);
  for (int i = 0; i < J_N; i++) {
    rp[i] = sk.j[i];
    vec3 rel = sk.j[i] - sk.j[J_PELVIS], q = v * .85f + cross(ax, rel) * tum + vec3{0, .7f, 0} + r.dir() * .3f;
    rq[i] = rp[i] - q * DT;
  }
  loose.p = bpos;
  loose.q = bq;
  loose.v = v * .7f + vec3{r.r(-1.2f, 1.2f), 1.8f, r.r(-1.2f, 1.2f)};
  loose.w = r.dir() * 7;
  if (cb.on && cb.base >= 50) popup("COMBO LOST", {1, .35f, .25f, 1}, 24);
  cb = Combo();
  banner = why;
  bannerT = 0;
  bannerKind = 3;
  flip = nullptr;
  grab = 0;
  manual = false;
  charging = false;
  rail = -1;
  snd.play(SX_BAIL, .9f);
  shake = .5f;
  vel = {0, 0, 0};
}

// Somebody in the way, `to` from here: a shoulder at an angle costs speed, only a head-on hit at speed puts him on the ground.
void Skater::bump(vec3 to) {
  const float v = len(vel);
  const vec3 f = norm(flat(vel) + yawDir(yaw) * .01f), rt{-f.z, 0, f.x};
  const float side = dot(norm(to + f * .001f), rt), ah = dot(norm(to + f * .001f), f);
  if (st != SK_AIR && (fabsf(side) > .45f || v < 4.2f || ah < .3f)) {
    if (st == SK_GRIND) {
      gv *= .8f;
      bal += .25f * sgn(side);
      return;
    }
    vel *= .72f;
    yaw -= sgn(side) * .22f;
    if (tow < 0) vel = fwd() * len(vel);
    if (v > 2) popup("Excuse me!", {1, .9f, .6f, 1}, 20, 1);
    snd.play(SX_CURB, .4f, 0, .7f);
    shake = std::max(shake, .1f);
    return;
  }
  if (v > 3.2f)
    bail("Watch the people!");
  else
    vel *= .4f;
}

void Skater::ragdoll() {
  static const int C[][2] = {{0, 1},   {1, 2},   {2, 3},   {3, 4},  {2, 4},  {1, 5},   {1, 8},   {2, 5},   {2, 8},   {5, 8},   {5, 6},
                             {6, 7},   {8, 9},   {9, 10},  {0, 11}, {0, 14}, {11, 14}, {11, 12}, {12, 13}, {14, 15}, {15, 16}, {13, 17},
                             {16, 18}, {12, 17}, {15, 18}, {5, 11}, {8, 14}, {5, 14},  {8, 11},  {1, 11},  {1, 14},  {1, 3},   {0, 2}};
  static const float RAD[J_N] = {.13f, .14f, .07f, .11f, .06f, .07f, .05f, .04f, .07f, .05f, .04f, .10f, .07f, .06f, .10f, .07f, .06f, .035f, .035f};
  static float L[33];
  if (bailT < DT * 1.5f)
    for (int i = 0; i < 33; i++) L[i] = len(sk.j[C[i][0]] - sk.j[C[i][1]]);
  float g2 = GRAV * DT * DT, keep = bailT > 1.0f ? .982f : .9990f, vmax = 12 * DT;
  for (int i = 0; i < J_N; i++) {
    vec3 v = (rp[i] - rq[i]) * keep;
    float l = len(v);
    if (l > vmax) v *= vmax / l;
    bool wtr = inWater(rp[i]);
    if (wtr) v *= .95f;
    rq[i] = rp[i];
    rp[i] += v + vec3{0, wtr ? g2 * .5f : -g2, 0};
  }
  auto minD = [&](int a, int b, float m) {
    vec3 d = rp[b] - rp[a];
    float l = len(d);
    if (l < m && l > 1e-5f) {
      d *= .5f * (l - m) / l;
      rp[a] += d;
      rp[b] -= d;
    }
  };
  auto hinge = [&](int a, int k, int c, vec3 f, float lim) {
    float e = lim - dot(rp[k] - (rp[a] + rp[c]) * .5f, f);
    if (e > 0) {
      rp[k] += f * (e * .4f);
      rp[a] -= f * (e * .2f);
      rp[c] -= f * (e * .2f);
    }
  };  // knees bend forward, elbows back
  for (int it = 0; it < 10; it++) {
    for (int i = 0; i < 33; i++) {
      vec3 &a = rp[C[i][0]], &b = rp[C[i][1]];
      vec3 d = b - a;
      float l = len(d);
      if (l < 1e-5f) continue;
      d *= .5f * (l - L[i]) / l;
      a += d;
      b -= d;
    }
    vec3 f = norm(cross(rp[J_CHEST] - rp[J_PELVIS], rp[J_HIPR] - rp[J_HIPL]));
    hinge(J_HIPL, J_KNL, J_ANL, f, .01f);
    hinge(J_HIPR, J_KNR, J_ANR, f, .01f);
    vec3 fc = norm(cross(rp[J_NECK] - rp[J_CHEST], rp[J_SHR] - rp[J_SHL]));
    hinge(J_SHL, J_ELL, J_HAL, -fc, -.04f);
    hinge(J_SHR, J_ELR, J_HAR, -fc, -.04f);
    minD(J_HIPL, J_ANL, .36f);
    minD(J_HIPR, J_ANR, .36f);
    minD(J_CHEST, J_KNL, .32f);
    minD(J_CHEST, J_KNR, .32f);
    minD(J_CHEST, J_ANL, .50f);
    minD(J_CHEST, J_ANR, .50f);
    minD(J_ANL, J_ANR, .16f);
    minD(J_KNL, J_KNR, .16f);
    minD(J_SHL, J_HAL, .22f);
    minD(J_SHR, J_HAR, .22f);
    minD(J_HEAD, J_HAL, .17f);
    minD(J_HEAD, J_HAR, .17f);
    minD(J_CHEST, J_HAL, .19f);
    minD(J_CHEST, J_HAR, .19f);
    minD(J_PELVIS, J_HAL, .2f);
    minD(J_PELVIS, J_HAR, .2f);
    minD(J_HEAD, J_KNL, .24f);
    minD(J_HEAD, J_KNR, .24f);
  }
  const Vehicle *body_[4];
  int nb = 0;
  for (auto &c : cars.v)
    if (nb < 4 && carNear(c, pos, 1.4f)) body_[nb++] = &c;
  for (int i = 0; i < J_N; i++) {  // contacts change the velocity only by the impact, never by the push out
    vec3 &p = rp[i], v = p - rq[i], pn;
    float rd = RAD[i];
    Ground g = W.ground(p.x, p.z, p.y + .35f);
    int ramp = g.n.y < .999f ? g.id : -1;
    if (ramp < 0 && g.y > p.y - rd + .13f) g = W.ground(p.x, p.z, p.y - rd + .13f);
    auto touch = [&](vec3 nn, float mu) {
      float vn = dot(v, nn);
      if (vn >= 0) return;
      vec3 vt = v - nn * vn;
      float l = len(vt), cut = mu * (g2 - vn);
      v = vt * (l > cut ? 1 - cut / l : 0) - nn * (vn * .18f);
    };
    if (g.y + rd > p.y) {
      p.y = g.y + rd;
      touch(g.n, .62f);
    }
    vec3 b = p;
    b.y -= rd;
    if (W.collide(b, rd, .12f, rd * 2, pn, ramp)) {
      p.x = b.x;
      p.z = b.z;
      touch(pn, .3f);
    }
    for (int k = 0; k < nb; k++)
      if (float dp = carBall(*body_[k], p, rd, pn); dp > 0) {
        vec3 cv = carVel(*body_[k], p) * DT;
        p += pn * std::min(dp, .06f);
        v -= cv;
        touch(pn, .35f);
        v += cv;
      }
    rq[i] = p - v;
    sk.j[i] = p;
  }
  pos = rp[J_PELVIS];
  tumbleBoard();
}

// The dropped board is a small rigid body: wheels, nose, tail and deck corners are its contact points.
void Skater::tumbleBoard() {
  static const vec3 K[] = {{.215f, 0, .09f},  {.215f, 0, -.09f},   {-.215f, 0, .09f},    {-.215f, 0, -.09f},   {.40f, .135f, 0},
                           {-.40f, .135f, 0}, {.24f, .115f, .10f}, {.24f, .115f, -.10f}, {-.24f, .115f, .10f}, {-.24f, .115f, -.10f}};
  const vec3 com{0, .085f, 0};
  vec3 &p = loose.p, &v = loose.v, &w = loose.w;
  quat &q = loose.q;
  v.y -= GRAV * DT;
  p += v * DT;
  float wl = len(w);
  if (wl > 14) {
    w *= 14 / wl;
    wl = 14;
  }
  if (wl > 1e-3f) {
    vec3 c = p + qrot(q, com);
    q = qnorm(qmul(qaxis(w / wl, wl * DT), q));
    p = c - qrot(q, com);
  }
  v *= .9993f;
  w *= .997f;
  int hits = 0;
  float lift = 0;
  auto invI = [&](vec3 t) {
    vec3 l = qrot(qconj(q), t);
    return qrot(q, l * vec3{70, 15, 16});
  };
  for (int i = 0; i < 10; i++) {
    vec3 a = qrot(q, K[i] - com), x = p + qrot(q, K[i]);
    Ground g = W.ground(x.x, x.z, x.y + .15f);
    float pen = g.y - x.y;
    if (pen <= 0) continue;
    hits++;
    lift = std::max(lift, pen);
    vec3 rel = v + cross(w, a);
    float vn = dot(rel, g.n);
    if (vn >= 0) continue;
    float j = -vn * (vn < -.8f ? 1.32f : 1) / (1 + dot(cross(invI(cross(a, g.n)), a), g.n));
    if (vn < -1.6f) snd.play(SX_CURB, .3f, 0, r.r(1.2f, 1.6f));
    v += g.n * j;
    w += invI(cross(a, g.n * j));
    rel = v + cross(w, a);
    vec3 vt = projPlane(rel, g.n), roll = qrot(q, {1, 0, 0});
    if (i < 4 && qrot(q, {0, 1, 0}).y > .7f) vt = vt - roll * (dot(vt, roll) * .985f);
    float l = len(vt);
    if (l < 1e-4f) continue;
    vec3 t = vt / l;
    float jt = std::min(.55f * j, l / (1 + dot(cross(invI(cross(a, t)), a), t)));
    v -= t * jt;
    w -= invI(cross(a, t * jt));
  }
  p.y += lift * .6f;
  vec3 bu = qrot(q, {0, 1, 0}), bx = qrot(q, {1, 0, 0});
  if (hits && fabsf(bu.y) < .6f && fabsf(bx.y) < .5f)
    w += bx * (dot(cross(bu, vec3{0, bu.y > .15f ? 1.f : -1.f, 0}), bx) * 48 * DT);  // balanced on its edge it topples
  if (bailT > .2f)
    for (int j : {J_PELVIS, J_CHEST, J_HEAD, J_KNL, J_KNR, J_ANL, J_ANR}) {
      vec3 c = p + bx * clampf(dot(rp[j] - p, bx), -.35f, .35f), d = flat(c - rp[j]);
      float l = len(d);
      if (l < .19f && l > 1e-3f && fabsf(c.y - rp[j].y) < .25f) {
        p += d * (std::min(.19f - l, .012f) / l);
        v += d * (4 * DT / l);
      }
    }  // and it slides out from under him
  if (hits && bu.y < -.5f) {
    v *= .965f;
    w *= .965f;
  }  // grip tape drags
  if (hits >= 2 && len(v) < .5f && len(w) < 1.6f) {
    v *= .93f;
    w *= .90f;
  }
  vec3 b = p, pn;
  if (inWater(p)) {
    v *= .96f;
    w *= .95f;
    v.y += GRAV * DT * 1.25f;
  }
  if (W.collide(b, .16f, .12f, .2f, pn)) {
    p.x = b.x;
    p.z = b.z;
    float vn = dot(v, pn);
    if (vn < 0) v -= pn * (vn * 1.35f);
  }
  bpos = p;
  bq = q;
}

void Skater::respawn(vec3 p, float y) {
  pos = p;
  pos.y = W.ground(p.x, p.z, p.y + .5f).y;
  vel = {0, 0, 0};
  yaw = y;
  st = SK_GROUND;
  up = n = body = {0, 1, 0};
  stance = 1;
  flip = flipBuf = nullptr;
  popBufT = 0;
  crouch = 0;
  charging = false;
  steer = 0;
  vert = false;
  manual = manDead = false;
  manNew = true;
  rail = lastRail = -1;
  pose = restPose();
  boardRev = false;
  visY = 0;
  landT = 9;
  pushT = -1;
  qv = qbasis(yawDir(boardYaw()), up);
  fade = 0;
  cb = Combo();
  rec = TrickRec();
  airT = 0;
  spin = spinV = 0;
  grab = 0;
  grabW = 0;
  look = yawDir(yaw);
  trail.assign(1, {pos, yaw});
  safeT = 0;
  tow = towCan = -1;
  towA = 0;
  animate();
}

// The sidewalk nearest to p: where R puts someone who is stuck. False if there is no street within 90 m.
bool Skater::sidewalk(vec3 &p, float &y) {
  float s0;
  int l = gMap.nearest(p, &s0, {0, 0, 0}, false, 90);
  if (l < 0) return false;
  for (float ds : {0.f, 6.f, -6.f, 14.f, -14.f, 26.f, -26.f}) {
    vec3 d, c = gMap.at(l, s0 + ds, &d), r{-d.z, 0, d.x};
    for (float side : {1.f, -1.f})
      for (float o = 2; o < 22; o += .5f) {
        vec3 q = c + r * (side * o), a, n;
        q.y = W.ground(q.x, q.z, c.y + 1.2f).y;
        float up = q.y - c.y;
        if (up > .5f || up < -.5f) break;
        if (up < .08f) continue;
        q += r * (side * 1.6f);
        q.y = W.ground(q.x, q.z, c.y + .8f).y;
        a = q;
        if (q.y - c.y < .08f || W.collide(a, .35f, .1f, 1.7f, n)) break;
        p = q;
        y = atan2f(d.z, d.x);
        return true;
      }
  }
  return false;
}

void Skater::respawnNear() {  // go back about a second along the way here, facing open ground
  Safe s{pos, yaw};
  for (int i = (int)trail.size() - 1; i >= 0; i--) {
    s = trail[i];
    if ((int)trail.size() - i >= 4 && len(flat(s.p - pos)) > 2.6f) break;
  }
  if (waterY(s.p.x, s.p.z) > s.p.y) sidewalk(s.p, s.yaw);
  float bd = -1, by = s.yaw;
  for (float a : {0.f, .5f, -.5f, 1.f, -1.f, 1.6f, -1.6f, 2.4f, -2.4f, PI}) {
    float d = W.ray(s.p + vec3{0, .3f, 0}, yawDir(s.yaw + a), 9, true);
    if (d > bd + 1) {
      bd = d;
      by = s.yaw + a;
    }
    if (d > 7) break;
  }
  respawn(s.p, wrapPi(by));
}
