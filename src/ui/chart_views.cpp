// GRIDLOCK '02 - the city plan: radar, routes, the big map
#include "ui/chart_views.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <future>
#include <string>
#include <utility>
#include <vector>

#include "platform/gl.h"
#include "core/math.h"
#include "core/random.h"
#include "render/program.h"
#include "render/view.h"
#include "map/layout.h"
#include "map/blocks.h"
#include "map/roads.h"
#include "world/solids.h"
#include "world/world.h"
#include "game/snapshot.h"
#include "ui/dash.h"
#include "ui/ink.h"
#include "ui/ink_draw.h"
#include "ui/chart.h"

vec2 Chart::Eye::to(vec2 w) const {
  vec2 d = (w - at) * k;
  float c = cosf(a), s = sinf(a);
  return {mid.x + d.x * c - d.y * s, mid.y + d.x * s + d.y * c};
}

vec2 Chart::Eye::back(vec2 q) const {
  vec2 d = (q - mid) * (1 / k);
  float c = cosf(a), s = sinf(a);
  return {at.x + d.x * c + d.y * s, at.y - d.x * s + d.y * c};
}

// ---- views ------------------------------------------------------------------
void Chart::render(const Eye &e, float round) {  // round > 0 cuts a circle of that radius out of it
  ink.flush();
  glBindFramebuffer(GL_FRAMEBUFFER, ink.fb);
  glViewport(0, 0, ink.pw, ink.ph);
  glDisable(GL_DEPTH_TEST);
  glEnable(GL_BLEND);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  float c = cosf(e.a) * e.k, s = sinf(e.a) * e.k, u = 1 / ink.px;
  prog.use();
  prog.v2("uX", c, -s);
  prog.v2("uY", s, c);
  prog.v2("uO", e.mid.x - c * e.at.x + s * e.at.y, e.mid.y - s * e.at.x - c * e.at.y);
  prog.v2("uScr", ink.W, ink.H);
  prog.f("uPpm", e.k * u);
  prog.v3("uRound", {e.mid.x * u, ink.ph - e.mid.y * u, round * u});
  if (round > 0) {
    glEnable(GL_SCISSOR_TEST);
    glScissor((int)((e.mid.x - round) * u) - 1, (int)(ink.ph - (e.mid.y + round) * u) - 1, (int)(2 * round * u) + 3, (int)(2 * round * u) + 3);
  }
  from.clear();
  many.clear();
  const float R_ = (round > 0 ? round : len(vec2{ink.W, ink.H}) * .5f) / e.k;
  const vec2 mid = e.back(round > 0 ? e.mid : vec2{ink.W * .5f, ink.H * .5f});
  for (auto &q : part)
    if (len(q.c - mid) < R_ + q.r) {
      if (!from.empty() && from.back() + many.back() == q.first)
        many.back() += q.n;
      else {
        from.push_back(q.first);
        many.push_back(q.n);
      }
    }
  glBindVertexArray(vao);
  glMultiDrawArrays(GL_TRIANGLES, from.data(), many.data(), (GLsizei)from.size());
  if (rn) {
    glBindVertexArray(rao);
    glDrawArrays(GL_TRIANGLES, 0, rn);
  }
  if (round > 0) glDisable(GL_SCISSOR_TEST);
  glDisable(GL_BLEND);
}

// ---- the way to go: worked out beside the frame, since it can take milliseconds ----
void Chart::routing(float dt, vec3 from, vec3 head) {
  bool on = gDash.goalOn || gDash.pinOn;
  vec3 to = gDash.goalOn ? gDash.goal : gDash.pin;
  wayT += dt;
  if (job.valid() && job.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
    way = job.get();
    wayTo = wayAsk;
    wayAt = 0;
  }
  if (!on) {
    way.clear();
    rn = 0;
    wayTo.x = 1e9f;
    wayT = 9;
    return;
  }
  float off = 0;
  if (way.size() > 1) {
    float best = 1e18f;
    size_t at = wayAt;
    for (size_t i = wayAt; i + 1 < way.size() && i < wayAt + 24; i++) {
      vec3 e = flat(way[i + 1] - way[i]), d = flat(from - way[i]);
      float t = sat(dot(d, e) / std::max(1e-3f, dot(e, e))), q = len(d - e * t);
      if (q < best) {
        best = q;
        at = i;
      }
    }
    wayAt = at;
    off = best;
  }
  if (!job.valid() && (len(to - wayTo) > 4 || wayT > 1.6f || (off > 30 && wayT > .5f))) {
    wayT = 0;
    wayAsk = to;
    job = std::async(std::launch::async, [from, to, head] {
      auto w = gMap.route(from, to, head);
      if (!w.empty()) return w;
      vec3 q = to;
      float d = 1e9f;
      for (auto &n : gMap.node)
        if (len(flat(n.p - to)) < d) {
          d = len(flat(n.p - to));
          q = n.p;
        }
      return gMap.route(from, q, head);
    });
  }
  std::vector<vec2> p;
  if (len(flat(to - from)) > 14 && way.size() > 1) {
    for (size_t i = wayAt + 1; i < way.size(); i++) p.push_back({way[i].x, way[i].z});
    vec2 me{from.x, from.z};
    if (!p.empty() && len(p[0] - me) > 1) p.insert(p.begin(), me);
    std::vector<vec2> q;
    for (vec2 v : p)
      if (q.empty() || len(v - q.back()) > 2.5f) q.push_back(v);
    p.swap(q);
    float L = 0, straight = len(flat(to - from));
    for (size_t i = 0; i + 1 < p.size(); i++) L += len(p[i + 1] - p[i]);
    if (!hero.riding() && straight < 130 && L > 2 * straight) p = {me, {to.x, to.z}};
  }  // on foot nobody walks round the block for the traffic's sake
  vb.clear();
  if (p.size() > 1) {
    band(p, 3.4f, 3.1f, Ink::C(0x1b1403));
    band(p, 2.2f, 1.9f, Ink::C(gDash.goalOn ? WAY : 0xff5fa8));
  }
  rn = (GLsizei)vb.size();
  if (rn) {
    glBindBuffer(GL_ARRAY_BUFFER, rbo);
    glBufferData(GL_ARRAY_BUFFER, vb.size() * sizeof(V), vb.data(), GL_STREAM_DRAW);
  }
}

// ---- blips ------------------------------------------------------------------
int Chart::iconOf(int b) {
  static const int k[] = {IC_DOT,    IC_FLAG, IC_PHONE, IC_COP,  IC_CAR,   IC_SPRAY, IC_PISTOL, IC_CROSS,
                          IC_SHIELD, IC_JOB,  IC_RAMP,  IC_CASH, IC_SKULL, IC_SMILE, IC_BOARD, IC_CROSS};
  return b >= 0 && b < 16 ? k[b] : (int)IC_DOT;
}

void Chart::blip(float x, float y, const Blip &b, float t, float sz, float dy, float a) {
  if (b.icon == BI_COP) {
    bool r = fmodf(t, .5f) < .25f;
    ink.disc(x, y, sz * .42f, Ink::C(r ? 0xff3b2a : 0x3d7bff, a), sz * .12f, Ink::C(Ink::NIGHT));
    ink.disc(x, y, sz * .8f, Ink::C(r ? 0xff3b2a : 0x3d7bff, .18f * a));
    return;
  }
  if (b.icon == BI_DOT) {
    ink.disc(x, y, sz * .40f, Ink::C(b.col, a), sz * .12f, Ink::C(Ink::NIGHT));
    return;
  }
  if (b.icon == BI_GOAL) {
    float q = fmodf(t, 1.1f) / 1.1f;
    ink.ring(x, y, sz * (.5f + .8f * q), 1.8f, Ink::C(b.col, (1 - q) * a));
  }
  vec4 dark = Ink::C(Ink::NIGHT, a), c = Ink::C(b.col, a);
  ink.box(x - sz * .56f, y - sz * .56f, sz * 1.12f, sz * 1.12f, sz * .30f, c, {0, 0, 0, -1}, sz * .09f, dark);
  ink.icon(iconOf(b.icon), x, y, sz * .74f, pale(b.col) ? dark : Ink::C(Ink::PAPER, a));
  if (fabsf(dy) > 5.5f) {
    Ink::Fx f;
    f.ol = 1.2f;
    ink.icon(IC_CHEV, x + sz * .82f, y + (dy > 0 ? -1.f : 1.f) * sz * .14f, sz * .52f, Ink::C(Ink::PAPER, a), f, dy > 0 ? 0 : PI);
  }
}

// The round window at the lower left: up is where the camera looks.
void Chart::radar(const Snap &s, const View &v, float dt, float cx, float cy, float r, float a) {
  clock += dt;
  const float t = (float)clock;
  float sp = len(flat(s.vel));
  bool ride = s.mode == PM_CAR || s.mode == PM_BIKE;
  zoom = damp(zoom, ride ? 135 + 4.2f * sp : s.mode == PM_BOARD ? 105 + 3 * sp : 90 + 3 * sp, 1.6f, dt);
  lead = damp(lead, ride ? .34f : .12f, 2, dt);
  vec3 f = v.at - v.eye;
  float yaw = atan2f(f.z, f.x);
  vec3 to = flat(f);
  routing(dt, s.pos, sp > 3 ? norm(flat(s.vel)) : norm(to));
  Eye e;
  e.k = r / zoom;
  e.a = -PI / 2 - yaw;
  e.mid = {cx, cy};
  vec2 fw{cosf(yaw), sinf(yaw)};
  e.at = vec2{s.pos.x, s.pos.z} + fw * (lead * zoom);
  if (a < .02f) return;
  ink.shade(cx - r - 5, cy - r - 2, 2 * r + 10, 2 * r + 12, r + 6, 9, Ink::C(0, .45f));
  ink.disc(cx, cy, r + 5, Ink::C(Ink::NIGHT));
  ink.disc(cx, cy, r, Ink::C(WATER));
  render(e, r - .5f);
  if (gDash.search) {
    vec2 q = e.to({gDash.searchAt.x, gDash.searchAt.z});
    float R_ = gDash.searchR * e.k, d = len(q - e.mid);
    if (d < R_ + r) {
      int m = 40;
      for (int i = 0; i < m; i++) {
        float u = TAU * i / m, w = TAU * (i + .55f) / m;
        vec2 A{q.x + cosf(u) * R_, q.y + sinf(u) * R_}, B{q.x + cosf(w) * R_, q.y + sinf(w) * R_};
        if (len(A - e.mid) < r - 2 && len(B - e.mid) < r - 2) ink.line(A, B, 2, Ink::C(fmodf(t, 1) < .5f ? 0xff4b3a : 0x4b86ff, .9f));
      }
    }
  }
  ink.ring(cx, cy, r - 1, 5, Ink::C(0, .20f));
  ink.ring(cx, cy, r + 2.2f, 4.6f, Ink::C(Ink::NIGHT));
  ink.ring(cx, cy, r + 3.4f, 1.3f, Ink::C(Ink::CAB, .95f));
  auto show = [&](const Blip &b, bool rim, float sz) {
    vec2 q = e.to({b.p.x, b.p.z}), d = q - e.mid;
    float L = len(d), R_ = r - sz * .34f;
    if (L > R_) {
      if (!rim) return;
      q = e.mid + d * (R_ / L);
    }
    blip(q.x, q.y, b, t, sz * (L > R_ ? .88f : 1), L > R_ ? 0 : b.p.y - s.pos.y);
  };
  for (auto &b : fixed)
    if (len(flat(b.p - s.pos)) < zoom * 1.5f) show(b, b.edge, 15);
  for (auto &b : gDash.blips)
    if (b.icon != BI_COP) show(b, b.edge, b.icon == BI_DOT ? 13 : 16);
  for (auto &b : gDash.blips)
    if (b.icon == BI_COP) show(b, b.edge, 14);
  if (gDash.pinOn) {
    vec2 q = e.to({gDash.pin.x, gDash.pin.z}), d = q - e.mid;
    if (len(d) > r - 5) q = e.mid + d * ((r - 5) / len(d));
    Ink::Fx k;
    k.ol = 1.8f;
    ink.icon(IC_PIN, q.x, q.y - 7, 20, Ink::C(0xff5fa8), k);
  }
  if (gDash.goalOn) show({gDash.goal, 0xffc531, BI_GOAL, true, nullptr}, true, 18);
  vec2 n_ = norm(vec2{-cosf(-PI / 2 - e.a), sinf(-PI / 2 - e.a)});
  float na = -PI / 2 + e.a;
  n_ = {cosf(na), sinf(na)};
  ink.disc(cx + n_.x * (r + 2), cy + n_.y * (r + 2), 8.5f, Ink::C(Ink::CAB), 1.4f, Ink::C(Ink::NIGHT));
  ink.text(FN_CAPS, 11.5f, cx + n_.x * (r + 2), cy + n_.y * (r + 2), Ink::C(Ink::NIGHT), "N", 0);
  vec2 me = e.to({s.pos.x, s.pos.z});
  Ink::Fx fx;
  fx.ol = 1.8f;
  fx.drop = 1.2f;
  ink.icon(IC_ARROW, me.x, me.y, 17, Ink::C(0xffffff), fx, s.heading + e.a + PI / 2);
}

// ---- the big map ------------------------------------------------------------
bool Chart::room(float x, float y, float w, float h, bool keep) {
  for (auto &b : used)
    if (x < b.x + b.w && b.x < x + w && y < b.y + b.h && b.y < y + h) return false;
  if (keep) used.push_back({x, y, w, h});
  return true;
}

void Chart::open(vec3 p) {
  openT = 0;
  look = {p.x, p.z};
  magTo = .62f;
  mag = .9f;
  drag = false;
  cur = {ink.W * .5f, ink.H * .5f};
}

// One frame of handling it. mv: held direction keys; zm: +1 in, -1 out; mouse in canvas units; press is held, click a finished press that did not drag.
// Returns true when a sound should tick.
int Chart::steer(float dt, vec2 mv, float zm, float wheel, vec2 mouse, bool mouseMoved, bool press, bool click, bool ok) {
  openT += dt;
  flashT += dt;
  int snd_ = 0;
  magTo = clampf(magTo * expf(zm * 1.7f * dt + wheel * .12f), least(), 2.4f);
  if (mouseMoved) cur = mouse;
  vec2 before = view().back(cur);
  mag = damp(mag, magTo, 12, dt);
  vec2 after = view().back(cur);
  if (openT > .4f) look = look + (before - after);  // zooms about the cursor
  if (len(mv) > 0) {
    look = look + mv * (dt * 620 / mag);
  }
  if (press && !drag) {
    drag = true;
    moved = false;
    grabAt = cur;
    grabLook = look;
  }
  if (!press) drag = false;
  if (drag) {
    if (len(cur - grabAt) > 5) moved = true;
    if (moved) look = grabLook - (cur - grabAt) * (1 / mag);
  }
  float hx = ink.W * .5f / mag, hz = ink.H * .5f / mag, x0 = MAP_X0 - 130, x1 = MAP_X1 + 130, z0 = MAP_Z0 - 30, z1 = MAP_Z1 + 30;
  look.x = x1 - x0 < 2 * hx ? (x0 + x1) * .5f : clampf(look.x, x0 + hx, x1 - hx);
  look.y = z1 - z0 < 2 * hz ? (z0 + z1) * .5f : clampf(look.y, z0 + hz, z1 - hz);
  if ((click && !moved) || ok) {
    vec2 w = view().back(cur);
    if (gDash.pinOn && len(view().to({gDash.pin.x, gDash.pin.z}) - cur) < 16) {
      gDash.pinOn = false;
      flash = "PIN REMOVED";
      snd_ = 2;
    } else {
      vec3 p{w.x, 0, w.y};
      float bd = 15;
      auto near = [&](const Blip &b) {
        float d = len(view().to({b.p.x, b.p.z}) - cur);
        if (d < bd) {
          bd = d;
          p = b.p;
        }
      };
      for (auto &b : fixed) near(b);
      for (auto &b : gDash.blips)
        if (b.icon != BI_COP) near(b);
      p.y = std::max(0.f, W.ground(p.x, p.z, 200).y);
      gDash.pin = p;
      gDash.pinOn = true;
      flash = "PIN SET";
      snd_ = 1;
    }
    flashT = 0;
    wayT = 9;
  }
  return snd_;
}

Chart::Eye Chart::view() const {
  Eye e;
  e.at = look;
  e.k = mag;
  e.a = 0;
  e.mid = {ink.W * .5f, ink.H * .5f};
  return e;
}

void Chart::name(Face f, float sz, vec2 at, vec4 c, const std::string &s, float rot, float track, float pad, bool must, float ol) {
  vec2 q = eye.to(at);
  float w = ink.width(f, sz, s, track) + pad * 2, h = sz * .9f + pad * 2;
  if (rot != 0) std::swap(w, h);
  if (q.x + w < 0 || q.y + h < 0 || q.x - w > ink.W || q.y - h > ink.H) return;
  if (!room(q.x - w * .5f, q.y - h * .5f, w, h) && !must) return;
  Ink::Fx fx;
  fx.ol = ol;
  fx.oc = Ink::C(0x17161c, .85f);
  fx.track = track;
  Ink::Turn t(ink, q.x, q.y, rot);
  ink.text(f, sz, q.x, q.y, c, s, 0, fx);
}

void Chart::big(const Snap &s, float dt) {
  clock += dt;
  const float t = (float)clock, W_ = ink.W, H = ink.H, a = smooth(0, .22f, openT);
  eye = view();
  routing(dt, s.pos, {0, 0, 0});
  ink.box(0, 0, W_, H, 0, Ink::C(WATER));
  render(eye, 0);
  used.clear();
  const float k = mag;
  // panels first, so that names keep clear of them
  const float lw = 196, lx = W_ - lw - 24;
  std::vector<std::pair<int, std::string>> leg;
  std::vector<unsigned> lc;
  static const char *what[] = {"",         "Destination", "Phone job", "Police", "Vehicle", "Spray shop", "Weapons", "Hospital", "Police station",
                               "Side job", "Stunt",       "Money",     "Enemy",  "Friend",  "Skate spot"};
  auto note = [&](const Blip &b) {
    if (b.icon <= 0 || b.icon >= 15) return;
    for (auto &q : leg)
      if (q.first == b.icon) return;
    leg.push_back({b.icon, what[b.icon]});
    lc.push_back(b.col);
  };
  if (gDash.goalOn) note({gDash.goal, 0xffc531, BI_GOAL, true, nullptr});
  for (auto &b : gDash.blips) note(b);
  for (auto &b : fixed) note(b);
  const float lh = 62 + (leg.size() + 1) * 23.f, ly = 24;
  used.push_back({lx - 4, ly - 4, lw + 8, lh + 8});
  used.push_back({0, 0, 330, 104});
  used.push_back({0, H - 62, W_, 62});
  for (auto &b : fixed) {
    vec2 q = eye.to({b.p.x, b.p.z});
    used.push_back({q.x - 11, q.y - 11, 22, 22});
  }
  for (auto &b : gDash.blips) {
    vec2 q = eye.to({b.p.x, b.p.z});
    used.push_back({q.x - 11, q.y - 11, 22, 22});
  }
  // names: places, then districts, then streets where there is room
  for (int tier = 0; tier < (k > .7f ? 2 : 1); tier++)
    for (auto &m : marks)
      if (m.tier == tier) name(FN_CAPS, tier ? 11.5f : 13, m.p, Ink::C(tier ? 0xf0dcb4 : 0xffe2a0), m.name, 0, .02f, 4);
  struct D {
    const char *n;
    vec2 p;
  };
  static const D ds[] = {
      {"HELL'S KITCHEN", {-60, -330}}, {"THEATER DISTRICT", {440, -228}}, {"GARMENT DISTRICT", {330, 720}},    {"MIDTOWN", {790, 114}},
      {"MIDTOWN EAST", {1300, -420}},  {"TURTLE BAY", {1580, 114}},       {"PALISADE HEIGHTS", {-1600, -520}}, {"HUDSON PIERS", {-420, 560}},
      {"MURRAY HILL", {1320, 800}}};
  for (auto &d : ds) name(FN_MARK, clampf(24 * sqrtf(k / .5f), 17, 38), d.p, Ink::C(0xffffff, .80f), d.n, 0, .06f, 5);
  for (float z : {k < .55f ? 40.f : -330.f, 560.f})
    if (k >= .55f || z < 100) name(FN_DIN, 27, {-900, z}, Ink::C(0x7fb4c9, .9f), "HUDSON RIVER", -PI / 2, .30f, 4);
  name(FN_DIN, 24, {1960, 40}, Ink::C(0x7fb4c9, .9f), "EAST RIVER", -PI / 2, .30f, 2);
  const float fs = clampf(10.5f * sqrtf(k / .45f), 9.6f, 15);
  auto road = [&](vec2 at, const std::string &s_, float hw, float rot, float tr) {
    bool in = 2 * hw * k > fs * .72f;
    name(FN_DIN, fs, at, in ? Ink::C(0x1d1a20) : Ink::C(Ink::PAPER, .86f), s_, rot, tr, 1.5f, false, in ? 0 : 2);
  };  // on the road itself where it is wide enough, outlined where it is not
  int step = k > 1.1f ? 3 : k > .55f ? 6 : 9;
  for (int i = 0; i < AV_N; i++)
    for (int n_ = 59 - (i * 2) % step; n_ > ST_LO; n_ -= step)
      if (!(i > A8 && i < A5 && n_ > 58)) road({avX(i), stZ(n_) + ST_P * .5f}, AV_NAME[i], avHW(i), -PI / 2, .04f);
  for (int n_ = 56; n_ > 35; n_ -= step) {
    vec2 at{bwayX(stZ(n_) + 38), stZ(n_) + 38}, q = eye.to(at);
    if (room(q.x - 12, q.y - 34, 24, 68, false)) road(at, "BROADWAY", BWAY_HW, atan2f(BWAY_D.y, BWAY_D.x), .05f);
  }
  int each = k > .8f ? 2 : k > .42f ? 4 : 6;
  bool all = k > .30f;
  for (int n_ = ST_HI - 1; n_ > ST_LO; n_--) {
    bool wide = stHW(n_) > 7;
    if (!all && !wide && n_ % 5) continue;
    for (int i = n_ % 2; i < AV_N - 1; i += each)
      if (!(n_ >= 59 && i >= A8 && i < A5) && !(n_ == 47 && i == A10))
        road({avX(i) + AV_P * .5f, stZ(n_)}, fmt(k > .5f ? "%s %d ST" : "%s%d", i < A5 ? "W" : "E", n_), stHW(n_), 0, .02f);
  }
  for (int i = 0; i < 3; i++)
    for (float z : {-1010.f, -350.f, 300.f}) road({NJ_AV[i], z}, NJ_AV_NAME[i], NJ_HW, -PI / 2, .04f);
  for (auto &r : gMap.road)
    if (r.kind == RK_JERSEY && k > .55f && fabsf(r.p[0].z - r.p.back().z) < 1) road({(r.p[0].x + r.p.back().x) * .5f, r.p[0].z}, r.name, NJ_HW, 0, .02f);
  for (float z : {-600.f, 430.f}) road({RIVER_RD, z}, "RIVER RD", NJ_HW, -PI / 2, .04f);
  for (float z : {-300.f, 600.f}) road({EDR_X, z}, "EAST RIVER DR", EDR_HW, -PI / 2, .04f);
  // what is where
  if (gDash.search) {
    vec2 q = eye.to({gDash.searchAt.x, gDash.searchAt.z});
    ink.disc(q.x, q.y, gDash.searchR * k, Ink::C(0xff4b3a, .13f));
    ink.ring(q.x, q.y, gDash.searchR * k, 2, Ink::C(fmodf(t, 1) < .5f ? 0xff4b3a : 0x4b86ff, .9f));
  }
  const Blip *hover = nullptr;
  float hd = 13;
  auto show = [&](const Blip &b, float z) {
    vec2 q = eye.to({b.p.x, b.p.z});
    if (q.x < -20 || q.y < -20 || q.x > W_ + 20 || q.y > H + 20) return;
    blip(q.x, q.y, b, t, z);
    float d = len(q - cur);
    if (b.name && d < hd) {
      hd = d;
      hover = &b;
    }
  };
  for (auto &b : fixed) show(b, 18);
  for (auto &b : gDash.blips) show(b, 18);
  if (gDash.goalOn) show({gDash.goal, 0xffc531, BI_GOAL, true, nullptr}, 21);
  if (gDash.pinOn) {
    vec2 q = eye.to({gDash.pin.x, gDash.pin.z});
    Ink::Fx f;
    f.ol = 2;
    f.drop = 2;
    ink.icon(IC_PIN, q.x, q.y - 13, 30, Ink::C(0xff5fa8), f);
  }
  {
    vec2 q = eye.to({s.pos.x, s.pos.z});
    float u = fmodf(t, 1.4f) / 1.4f;
    ink.ring(q.x, q.y, 8 + 22 * u, 2, Ink::C(0xffffff, 1 - u));
    Ink::Fx f;
    f.ol = 2.4f;
    f.drop = 2;
    ink.icon(IC_ARROW, q.x, q.y, 24, Ink::C(Ink::CAB), f, s.heading + PI / 2);
  }
  // cursor, and what lies under it
  vec2 w = eye.back(cur);
  vec3 w3{w.x, w.x < NJ_SHORE ? NJ_Y : 0, w.y};
  for (int i = 0; i < 4; i++) {
    vec2 d{i == 0 ? 1.f : i == 1 ? -1.f : 0.f, i == 2 ? 1.f : i == 3 ? -1.f : 0.f};
    ink.line(cur + d * 7.f, cur + d * 20.f, 4.4f, Ink::C(Ink::NIGHT, .9f));
    ink.line(cur + d * 8.f, cur + d * 19.f, 2, Ink::C(0xffffff));
  }
  if (hover) {
    float hw = ink.width(FN_CAPS, 14, hover->name) + 22, hx = clampf(cur.x + 18, 8, W_ - hw - 8);
    ink.box(hx, cur.y - 38, hw, 25, 5, Ink::C(Ink::CAB));
    ink.text(FN_CAPS, 14, hx + 11, cur.y - 25.5f, Ink::C(Ink::NIGHT), hover->name);
  }
  ink.side(0, 0, 210, H, Ink::C(Ink::NIGHT, .42f), Ink::C(Ink::NIGHT, 0));
  ink.side(W_ - 210, 0, 210, H, Ink::C(Ink::NIGHT, 0), Ink::C(Ink::NIGHT, .42f));
  ink.grad(0, 0, W_, 120, Ink::C(Ink::NIGHT, .75f), Ink::C(Ink::NIGHT, 0));
  ink.grad(0, H - 110, W_, 110, Ink::C(Ink::NIGHT, 0), Ink::C(Ink::NIGHT, .85f));
  {
    Ink::Turn tr(ink, 40, 50, -.03f);
    ink.brush(-60, 16, 312, 64, Ink::C(Ink::CAB), .37f, .98f);
    ink.text(FN_STEN, 46, 36, 48, Ink::C(Ink::NIGHT), "THE MAP", -1);
  }
  const char *st = gMap.nameAt(w3);
  std::string here = DS_NAME[districtAt(w3)];
  if (*st) here += std::string("   ") + st;
  Ink::Fx sh;
  sh.ol = 1.6f;
  ink.text(FN_BODY, 17, 36, 92, Ink::C(Ink::PAPER), here, -1, sh);
  ink.plate(lx, ly, lw, lh, .84f);
  ink.text(FN_STEN, 19, lx + 16, ly + 22, Ink::C(Ink::CAB), "LEGEND", -1);
  ink.checkRow(lx + 16, ly + 37, lw - 32, 3.4f, .8f);
  float yy = ly + 62;
  ink.icon(IC_ARROW, lx + 27, yy, 18, Ink::C(Ink::CAB));
  ink.text(FN_BODY, 15.5f, lx + 48, yy, Ink::C(Ink::PAPER), "You");
  for (size_t i = 0; i < leg.size(); i++) {
    yy += 23;
    blip(lx + 27, yy, {{0, 0, 0}, lc[i], leg[i].first, false, nullptr}, t, 15);
    ink.text(FN_BODY, 15.5f, lx + 48, yy, Ink::C(Ink::PAPER), leg[i].second);
  }
  float x = 28, y = H - 27;
  struct K {
    const char *k, *d;
  };
  for (auto &e :
       {K{"W A S D", "Move"}, K{"Q E", "Zoom"}, K{"ENTER", gDash.pinOn && len(eye.to({gDash.pin.x, gDash.pin.z}) - cur) < 16 ? "Remove pin" : "Set a pin"},
        K{"R", "Find me"}, K{"M", "Back"}}) {
    x += ink.keys(x, y, e.k, 13) + 8;
    ink.text(FN_BODY, 16, x, y, Ink::C(Ink::PAPER), e.d);
    x += ink.width(FN_BODY, 16, e.d) + 24;
  }
  {
    float m = 200 * k > 170 ? 91.44f : 182.88f, L = m * k;
    x = W_ - 30 - L;
    ink.line({x, y + 5}, {x + L, y + 5}, 2.2f, Ink::C(Ink::PAPER));
    for (float q : {x, x + L}) ink.line({q, y}, {q, y + 6}, 2.2f, Ink::C(Ink::PAPER));
    ink.text(FN_DIN, 15, x + L * .5f, y - 6, Ink::C(Ink::PAPER), fmt("%.0f FT", m / .3048f), 0);
  }
  if (flashT < 1.5f) {
    float q = sat(flashT * 9) * sat((1.5f - flashT) * 4);
    ink.text(FN_STEN, 30, W_ * .5f, H - 92, Ink::C(flash == "PIN SET" ? 0xff8cc2 : Ink::PAPER, q), flash, 0, [] {
      Ink::Fx f;
      f.ol = 2.5f;
      f.drop = 2;
      return f;
    }());
  }
  if (a < 1) ink.box(0, 0, W_, H, 0, Ink::C(Ink::NIGHT, 1 - a));
}
