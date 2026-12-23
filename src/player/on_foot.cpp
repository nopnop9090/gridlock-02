// GRIDLOCK '02 - the player on foot and in the water

#include <algorithm>
#include <cmath>

#include "core/math.h"
#include "core/random.h"
#include "core/keys.h"
#include "render/view.h"
#include "map/layout.h"
#include "map/jersey.h"
#include "world/solids.h"
#include "world/world.h"
#include "world/events.h"
#include "people/gait.h"
#include "people/poses.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/garage.h"
#include "game/snapshot.h"
#include "render/fx.h"
#include "vehicles/car_solid.h"
#include "audio/synth.h"
#include "audio/audio.h"
#include "physics/impulses.h"
#include "people/life.h"
#include "people/life_crowd.h"
#include "skate/skater.h"
#include "player/player.h"

// ---- the world around a standing man ----------------------------------------
// Room for a man here? Checks walls, vehicles and that the floor is where we think it is.
bool Player::roomAt(vec3 p, int skip) {
  vec3 q = p, n;
  if (W.collide(q, .27f, .42f, 1.6f, n) && len(q - p) > .04f) return false;
  for (auto &c : cars.v)
    if (c.id != skip && carNear(c, p, .5f))
      for (float h : {.55f, 1.1f})
        if (carBall(c, p + vec3{0, h, 0}, .24f, n) > 0) return false;
  return waterY(p.x, p.z) < p.y + .3f && terrainY(p.x, p.z) < p.y + .6f;
}

// Somewhere to stand near p, trying wider and wider rings.
vec3 Player::freeNear(vec3 p, float yMax) {
  for (float R = 0; R < 9; R += .7f)
    for (int k = 0; k < (R > 0 ? 12 : 1); k++) {
      float a = TAU * k / 12;
      vec3 q = p + vec3{cosf(a) * R, 0, sinf(a) * R};
      q.y = floorAt(q, yMax);
      if (roomAt(q) && q.y > p.y - 2.5f) return q;
    }
  p.y = floorAt(p, yMax);
  return p;
}

float Player::cast(vec3 o, vec3 d, float best, int *sol, int *car) const {
  *sol = *car = -1;
  best = W.ray(o, d, best, true, sol);
  int c = -1;
  float t = carsRay(o, d, best, &c);
  if (c >= 0) {
    *car = c;
    *sol = -1;
  }
  return t;
}

bool Player::findLedge(vec3 d, float reach, float hi, Ledge &o) const {
  float t = 1e9f, top = -1e9f;
  int sol = -1, car = -1;
  const float hf = std::max(hi, 3.9f);
  for (float h = .30f; h <= hf + .15f; h += .15f) {
    int s, c;
    float q = cast(hero.p + vec3{0, h, 0}, d, reach, &s, &c);
    if (s < 0 && c < 0) {
      if (t < 1e8f) break;
      continue;
    }
    if (t < 1e8f && q > t + .42f) break;
    if (h > (fence(s) ? hf : hi) + .001f) return false;
    t = q;
    sol = s;
    car = c;
  }
  if (t > 1e8f) return false;
  vec3 e = hero.p + d * (t + .03f);
  if (car >= 0)
    top = carsGround(e, hero.p.y + hi + .05f, nullptr);
  else {
    const Solid &s = W.sol[sol];
    float u, v;
    s.local(e.x, e.z, u, v, .1f);
    top = s.top(clampf(u, -s.hx, s.hx));
  }
  o.h = top - hero.p.y;
  if (o.h < .42f || o.h > (fence(sol) ? hf : hi) + .05f) return false;
  o.car = car;
  o.edge = {e.x, top, e.z};
  o.n = -d;
  vec3 rt{-d.z, 0, d.x};
  float y = std::min(o.h - .06f, 1.f);
  int s0, c0;
  float a = cast(hero.p + vec3{0, y, 0} + rt * .12f, d, reach + .6f, &s0, &c0), b = cast(hero.p + vec3{0, y, 0} - rt * .12f, d, reach + .6f, &s0, &c0);
  if (fabsf(a - b) < .24f) o.n = norm(-d * 1.f - rt * ((a - b) / .24f) * -1.f);  // square on to the wall
  vec3 q = o.edge - o.n * .18f, z;
  q.y = top;
  vec3 q0 = q;
  if (W.collide(q, .2f, .12f, .9f, z) && len(q - q0) > .03f) return false;
  float thick = 1.6f, gy = top;
  for (float s = .08f; s < 1.6f; s += .08f) {
    vec3 p = o.edge - o.n * s;
    float g = floorAt(p, top + .15f);
    if (g < top - .35f) {
      thick = s;
      gy = g;
      break;
    }
  }
  o.over = thick < 1.1f && (thick < .55f || o.h < 1.35f);
  if (o.over) {
    o.land = o.edge - o.n * (thick + .40f);
    gy = floorAt(o.land, top + .1f);
    if (gy < hero.p.y - 5 && waterY(o.land.x, o.land.z) < gy) return false;
    o.land.y = gy;
    if (!roomAt({o.land.x, std::max(gy, top - .9f), o.land.z}) || (car >= 0 && !roomAt(o.land))) {
      if (thick < .5f) return false;
      o.over = false;
    }
  }
  if (!o.over) {
    o.land = o.edge - o.n * .42f;
    o.land.y = floorAt(o.land, top + .15f);
    if (!roomAt(o.land, car) || o.land.y < top - .3f) return false;
  }
  return true;
}

float Player::climbT(float &k) const {
  float u = std::min(1.f, actT / actD);
  k = 1;
  if (lg.h <= TALL || act == A_VAULT) return u;
  k = std::min(1.f, u / SCR);
  return k < 1 ? 0 : lerp(act == A_CLIMB ? .22f : .18f, 1.f, (u - SCR) / (1 - SCR));
}

void Player::startClimb(const Ledge &l) {
  lg = l;
  climb0 = hero.p;
  hero.yaw = atan2f(-l.n.z, -l.n.x);
  if (l.car >= 0) {
    const Vehicle &c = cars.v[l.car];
    lg.edge = c.local(l.edge);
    lg.land = c.local(l.land);
    climb0 = c.local(climb0);
  }
  float v = len(flat(hero.v));
  vy = 0;
  ground = false;
  plat = -1;
  if (l.over && l.h < 1.35f)
    go(A_VAULT, .46f + .10f * l.h - .02f * std::min(v, 4.f), .10f);
  else if (l.over)
    go(A_FENCE, .75f + .28f * l.h + (l.h > TALL ? .35f : 0), .12f);
  else
    go(A_CLIMB, .46f + .29f * l.h + (l.h > TALL ? .3f : 0), .12f);
  hv = yawDir(hero.yaw) * std::max(2.2f, std::min(v, 5.f));
  snd.play(SX_CURB, .3f);
}

void Player::climbing(float dt) {
  float sc;
  const float u = climbT(sc);
  vec3 e = lg.edge, l = lg.land, o = climb0;
  if (lg.car >= 0) {
    const Vehicle &c = cars.v[lg.car];
    if (!c.on || c.up().y < .6f) {
      fall();
      return;
    }
    e = c.at(e);
    l = c.at(l);
    o = c.at(o);
  }
  const float top = e.y;
  vec3 h = e + lg.n * .31f, p;
  h.y = std::max(o.y, top - 1.98f);
  if (sc < 1) {
    p = lerp(o, h, smooth(0, .3f, sc));
    p.y = lerp(o.y, h.y, sc);
  } else if (act == A_VAULT) {
    p = lerp(o, l, u);
    float peak = top - .42f, end = std::max(l.y, top - .95f);
    p.y = u < .5f ? lerp(o.y, peak, smooth(0, .5f, u)) : lerp(peak, end, smooth(.5f, 1, u));
  } else if (act == A_CLIMB) {
    p = u < .22f ? lerp(o, h, smooth(0, .22f, u)) : h;
    if (u > .22f) {
      float a = smooth(.22f, .70f, u), b = smooth(.66f, 1, u);
      p.y = lerp(h.y, top - .80f, a);
      p = lerp(p, l, b);
      p.y = lerp(lerp(h.y, top - .80f, a), l.y, smooth(.66f, .92f, u));
    }
  } else {
    p = u < .18f ? lerp(o, h, smooth(0, .18f, u)) : h;
    if (u > .18f) {
      float b = smooth(.55f, .92f, u);
      p = lerp(h, l, b);
      p.y = lerp(lerp(h.y, top - .72f, smooth(.18f, .56f, u)), std::max(l.y, top - 1.05f), smooth(.72f, 1, u));
    }
  }
  hero.v = (p - hero.p) / dt;
  hero.p = p;
  actT += dt;
  if (u >= 1) {
    Act was = act;
    ground = false;
    vy = 0;
    airTop = hero.p.y;
    float g = floorAt(hero.p, hero.p.y + .3f);
    if (g > hero.p.y - .12f) {
      hero.p.y = g;
      ground = true;
      go(A_MOVE, 0, .14f);
      if (was != A_VAULT) hv *= .3f;
    } else {
      go(A_AIR, 0, .16f);
      airT = 0;
      if (was == A_FENCE) hv *= .5f;
    }
  }
}

// ---- moving about on foot ---------------------------------------------------
void Player::fall() {
  ground = false;
  airT = 0;
  airTop = hero.p.y;
  plat = -1;
  go(A_AIR, 0, .18f);
}

void Player::landed(float imp) {
  ground = true;
  vy = 0;
  shake = std::max(shake, sat((imp - 5) / 10) * .4f);
  float sp = len(hv);
  if (imp > 3) snd.play(SX_LAND, .25f + .05f * imp, 0, .8f);
  if (imp > 10.2f) {
    hero.hurt((imp - 9.2f) * .085f);
    snd.play(SX_BAIL, .8f);
    thrown(hv * .6f + vec3{0, -1.5f, 0});
    return;
  }
  if (imp > 6.4f && sp > 2.2f) {
    go(A_ROLL, CL_ROLL.len(), .10f);
    return;
  }
  if (imp > 7.6f) hero.hurt(.04f);
  if (imp > 6) {
    go(A_LAND, CL_LAND.len() + .1f, .06f);
    return;
  }
  dip = std::max(dip, sat((imp - 1.5f) / 5));
  go(A_MOVE, 0, .09f);  // dip: his knees give after a small hop, and he keeps his speed
}

// Vehicles push him about, and knock him down when they come fast enough. Returns true when he went flying.
bool Player::meetCars() {
  for (auto &c : cars.v) {
    if (!carNear(c, hero.p, .6f) || (c.id == ignoreCar && ignoreT > 0) || c.id == plat || c.id == target) continue;
    for (float h : {.32f, .85f, 1.4f}) {
      vec3 at = hero.p + vec3{0, h, 0}, n;
      float d = carBall(c, at, .28f, n);
      if (d <= 0) continue;
      vec3 l = c.local(at);
      if (c.up().y > .8f && c.at({l.x, bodyTop(c.kind, clampf(l.x, -c.s().half.x, c.s().half.x)), l.z}).y < hero.p.y + .42f) continue;
      vec3 f = flat(n);
      if (len(f) < .2f) f = flat(hero.p - c.p);
      f = norm(f);
      vec3 cv = carVel(c, at);
      float close = dot(cv - hero.v, f), own = dot(cv, f);
      if (close > 3.4f && own > 2.4f) {
        bool two = c.s().cls != VC_CAR;
        hero.hurt(std::max(0.f, close - 4) * (two ? .018f : .030f));
        gEvents.push(EV_PED_HIT, at, close, -2, c.driver);
        shake = std::max(shake, sat(close / 12));
        vec3 v = f * (own * 1.05f) + flat(cv) * .25f + vec3{0, 1.2f + own * .16f, 0};
        vec3 sp = cross(f, vec3{0, 1, 0}) * -(.8f + own * .22f);
        thrown(v, sp);
        snd.play(SX_CRASH, .4f, 0, 1.2f);
        return true;
      }
      {
        vec3 q = hero.p + f * std::min(d, .07f), z;
        W.collide(q, .29f, .43f, 1.62f, z);
        hero.p = q;
      }
      float in = dot(hv, f);
      if (in < 0) hv -= f * in;
    }
  }
  return false;
}

void Player::walkOn(float dt) {  // one step of the body through the world: walls, floors, kerbs, drops
  kickCones(hero.p, hv, DR_PLAYER);
  vec3 p0 = hero.p, p = p0 + hv * dt, n;
  if (plat >= 0) {
    Vehicle &c = cars.v[plat];
    if (!c.on || c.gen != platGen || c.up().y < .75f)
      plat = -1;
    else {
      vec3 q = c.at(platP), d = q - hero.p;
      p += flat(d);
      p0.y = hero.p.y = q.y;
    }
  }
  const float step = ground ? .43f : .22f;
  const vec3 want = hv;
  for (int i = 0; i < 2; i++)
    if (W.collide(p, .29f, step, 1.62f, n)) {
      float vn = dot(hv, n);
      if (vn < 0) hv -= n * vn;
    }
  if (!ground || len(want) < .4f || len(flat(p0 - heldP)) > .06f) {
    heldP = p0;
    heldT = 0;
  } else
    heldT += dt;
  if ((poleT -= dt) <= 0) {
    poleS = 0;
    if (heldT > .2f) poleT = .9f;
  }  // a parked car may push him back against the pole: then he keeps to the side he picked
  if (ground && len(want) > .08f && (poleT > 0 || len(flat(p - p0)) < .3f * len(want) * dt))
    for (int i : W.list(p, .6f)) {  // held up by a pole: round it on the side with room
      const Solid &o = W.sol[i];
      if (std::max(o.hx, o.hz) > .3f || o.top(0) < p.y + step) continue;
      vec3 c{o.cx, p.y, o.cz}, w = norm(want), t{-w.z, 0, w.x}, z;
      if (poleT > 0 && dot(c - p, w) < 0) continue;
      if (poleS)
        t = t * poleS;
      else {
        if (dot(p - c, t) < 0) t = -t;
        if (!roomAt(c + t * (.34f + std::max(o.hx, o.hz)))) t = -t;
        if (poleT > 0) poleS = t.x * -w.z + t.z * w.x;
      }
      vec3 a = norm(p - c), b{-a.z, 0, a.x};
      if (dot(b, t) < 0) b = -b;
      p = p0 + b * (1.9f * dt);
      W.collide(p, .29f, step, 1.62f, z);
      hv = want;
      break;
    }
  if (!ground) {
    vec3 q = p, z;
    if (W.collide(q, .2f, step, 1.62f, z) && len(q - p) > .06f)
      for (int k = 0; k < 9; k++) {  // squeezed between a ledge and a wall on the way down: onto the ledge
        q = k < 8 ? hero.p + vec3{cosf(k * PI / 4), 0, sinf(k * PI / 4)} * .34f : hero.p;
        q.y = floorAt(q, hero.p.y + .45f);
        if (k < 8 && (q.y < hero.p.y - .05f || !roomAt(q))) continue;
        p.x = q.x;
        p.z = q.z;
        hv = {0, 0, 0};
        if (k < 8) {
          hero.p.y = q.y;
          vy = 0;
        }
        break;
      }
  }
  if (terrainY(p.x, p.z) > hero.p.y + .7f && terrainFlat(p.x, p.z)) {
    p.x = p0.x;
    p.z = p0.z;
    hv = {0, 0, 0};
  }
  p.x = clampf(p.x, MAP_X0 - 5.4f, MAP_X1 - 3);
  p.z = clampf(p.z, MAP_Z0 - 3.4f, MAP_Z1 + 3.4f);
  for (auto &q : life.npc)
    if (q.on) {
      vec3 d = flat(p - q.p);
      float l = len(d);
      if (l < .46f && l > .01f && fabsf(p.y - q.p.y) < 1.2f) p += d * ((.46f - l) * .5f / l);
    }
  int who = -1;
  float cg = carsGround(p, hero.p.y + step + .02f, &who);
  Ground g = W.ground(p.x, p.z, hero.p.y + step + .02f);
  slope = g.n;
  bool onCar = cg > g.y;
  float gy = onCar ? cg : g.y;
  if (onCar) slope = {0, 1, 0};
  if (!onCar) who = -1;
  if (ground) {
    if (gy < hero.p.y - (slope.y < .95f ? .5f : .30f)) {
      p.y = hero.p.y;
      hero.v = (p - p0) / dt;
      hero.p = p;
      vy = 0;
      fall();
      return;
    }
    visY = clampf(visY + hero.p.y - gy, -.5f, .5f);
    p.y = gy;
    if (slope.y < .72f) {
      vec3 dn = norm(flat(slope));
      hv += dn * (11 * (1 - slope.y) * 2.2f * dt);
    }
  } else {
    if (vy > 0 && W.ray(hero.p + vec3{0, 1.4f, 0}, {0, 1, 0}, .25f) < .25f) vy = 0;
    vy -= 11.6f * dt;
    p.y = hero.p.y + vy * dt;
    airTop = std::max(airTop, p.y);
    if (p.y <= gy) {
      p.y = gy;
      float imp = -vy;
      hero.v = (p - p0) / dt;
      hero.p = p;
      if (who >= 0) {
        platP = cars.v[who].local(p);
        plat = who;
        platGen = cars.v[who].gen;
        hv -= flat(cars.v[who].v);
        imp = std::max(0.f, imp + cars.v[who].v.y);
      }
      landed(imp);
      return;
    }
  }
  hero.v = (p - p0) / dt;
  hero.p = p;
  if (who >= 0) {
    platP = cars.v[who].local(p);
    if (plat != who) {
      plat = who;
      platGen = cars.v[who].gen;
      hv -= flat(cars.v[who].v);
    }
  } else {
    if (plat >= 0) hv += flat(cars.v[plat].v);
    plat = -1;
  }
}

// Speed and heading from what is asked for. want: direction on the ground, length 0..1; top: speed to reach.
void Player::steerBody(vec3 want, float top, float dt, bool strafe) {
  float w = len(want), y0 = hero.yaw, s0 = len(hv);
  vec3 to;
  if (strafe) {
    to = want * top;
    float ay = atan2f(aimDir.z, aimDir.x);
    hero.yaw = lerpAng(hero.yaw, ay, 1 - expf(-14 * dt));
  } else if (w > .1f) {
    float d = wrapPi(atan2f(want.z, want.x) - hero.yaw), rate = lerp(13.f, 8.f, sat(s0 / 7));
    hero.yaw += clampf(d * (1 - expf(-rate * dt)), -11 * dt, 11 * dt);
    to = yawDir(hero.yaw) * (top * lerp(.25f, 1, smooth(-.3f, .6f, cosf(d))));
  }
  float k = !ground ? 3.5f : w > .1f ? 22 : 17;
  if (slope.y < .72f) k = 5;
  vec3 dv = to - hv;
  float l = len(dv);
  hv += l > k * dt ? dv * (k * dt / l) : dv;
  hero.yaw = wrapPi(hero.yaw);
  float s1 = len(hv);
  lean = damp(lean, strafe ? 0 : clampf(wrapPi(hero.yaw - y0) / dt * s1 * .018f, -.28f, .28f), 9, dt);
  acc = damp(acc, clampf((s1 - s0) / dt / 22, -1, 1) * (strafe ? 0 : 1), 9, dt);
}

vec3 Player::wish(const Input &in) const {
  vec3 c = norm(flat(hero.look)), w = c * axis(in, K_UP, K_DOWN) + vec3{-c.z, 0, c.x} * axis(in, K_RIGHT, K_LEFT);
  float l = len(w);
  return l > 1 ? w / l : w;
}

void Player::onFoot(const Input &in, float dt) {
  if (in.hit[K_RESET] && !WEAPON[hero.weapon].mag && ground && act == A_MOVE && len(hv) < .6f && sinceMode > 1) {
    vec3 p = hero.p;
    float y = hero.yaw;
    if (Skater::sidewalk(p, y)) {
      toFoot(p, y);
      return;
    }
  }  // R: out of a corner he cannot climb out of
  nearVeh = canEnter();
  if (in.hit[K_ENTER] && sinceMode > .2f && act != A_CLIMB && act != A_FENCE && nearVeh >= 0) {
    beginEnter(nearVeh);
    return;
  }
  deckBuf = in.hit[K_BOARD] && sinceMode > .05f ? .9f : deckBuf - dt;
  if (deckBuf > 0 && sinceMode > .2f && ground && act == A_MOVE && plat < 0) {
    toBoard();
    return;
  }  // asked for in the air: under his feet when he comes down
  if (act == A_CLIMB || act == A_VAULT || act == A_FENCE) {
    climbing(dt);
    return;
  }
  vec3 w = wish(in);
  arms(in, dt);
  if (hero.mode != PM_FOOT) return;
  mouseT = in.mx != 0 || in.my != 0 ? 3 : mouseT - dt;
  turn = aiming && in.down[K_Q] && lockNpc < 0 && lockCar < 0 && lockZom < 0 && mouseT < 0 ? axis(in, K_RIGHT, K_LEFT) : 0;
  if (turn != 0) {
    vec3 c = norm(flat(hero.look));
    w = c * dot(w, c);
  }
  float wl = len(w);
  sneaking = in.down[K_X] && ground;
  bool sprint = in.down[K_MANUAL] && wl > .1f && !aiming && windedT <= 0;
  if (sprint) {
    hero.stamina -= dt / 14;
    if (hero.stamina <= 0) {
      hero.stamina = 0;
      windedT = 2.5f;
    }
  } else
    hero.stamina = std::min(1.f, hero.stamina + dt / 9);
  windedT -= dt;
  float top = (sneaking ? 1.6f : aiming ? 2.3f : sprint ? 7.1f : 4.0f) * slow();
  if (slope.y < .9f) top *= lerp(.55f, 1.f, sat((slope.y - .6f) / .3f));
  actT += dt;
  if (act == A_ROLL) {
    hv = yawDir(hero.yaw) * lerp(4.6f, 3.4f, sat(actT / actD));
    if (actT > actD) go(A_MOVE, 0, .15f);
  } else if (act == A_LAND) {
    steerBody(w, top * lerp(.25f, .9f, sat(actT / actD)), dt, false);
    if (actT > actD || (wl > .1f && actT > actD * .45f)) go(A_MOVE, 0, .16f);
  } else if (act == A_HIT) {
    hv = damp(hv, yawDir(hero.yaw) * (actT < actD * .45f ? lungeV : 0), 12, dt);
  } else
    steerBody(w, top, dt, aiming);
  if (in.hit[K_OLLIE] && ground && act != A_ROLL && act != A_HIT) {
    Ledge l;
    vec3 d = wl > .1f ? norm(w) : yawDir(hero.yaw);
    float sp = len(hv);
    if (findLedge(d, .75f + sp * .16f, 2.35f, l)) {
      startClimb(l);
      return;
    }
    vy = sprint ? 4.9f : 4.55f;
    ground = false;
    airT = 0;
    airTop = hero.p.y;
    if (plat >= 0) hv += flat(cars.v[plat].v);
    plat = -1;
    go(A_AIR, 0, .10f);
    snd.play(SX_PUSH, .3f, 0, 1.3f);
  }
  if (act == A_AIR) {
    airT += dt;
    if (!in.down[K_OLLIE] && vy > 2.4f) vy = damp(vy, 2.4f, 10, dt);
    if (airT > .14f && vy < 3 && (in.down[K_OLLIE] || wl > .1f)) {
      Ledge l;
      vec3 d = wl > .1f ? norm(w) : yawDir(hero.yaw);
      if (dot(d, yawDir(hero.yaw)) > .5f && findLedge(d, .62f, 1.95f, l) && l.h > .55f) {
        startClimb(l);
        return;
      }
    }
  }
  float gait = len(hv);
  walkOn(dt);
  if (hero.mode != PM_FOOT || meetCars()) return;
  phase += gait * dt * TAU / strideOf(gait);
  step_(gait);
  float wy = waterY(hero.p.x, hero.p.z);
  if (wy > hero.p.y + 1.15f) {
    swim0();
    return;
  }
  idleT = gait > .1f || aiming || act != A_MOVE || holdT > 0 || sneaking ? 0 : idleT + dt;
  if (idleT > 9 && idleClip < 0) {
    idleClip = r.i(3);
    actT = 0;
    blend(.25f);
  }
  if (idleClip >= 0 && (idleT == 0 || actT > idler().len())) {
    idleClip = -1;
    idleT = 0;
    blend(.25f);
  }
}

const Clip &Player::idler() const {
  static const Clip *c[] = {&CL_STRETCH, &CL_WATCH, &CL_SHAKE};
  return *c[idleClip];
}

void Player::step_(float v) {
  float a = phase / PI;
  if (act == A_MOVE && v > .8f && floorf(a) != floorf(a - v * DT * 2 / strideOf(v))) {
    Ground g = W.ground(hero.p.x, hero.p.z, hero.p.y + .1f);
    float wet = waterY(hero.p.x, hero.p.z) > hero.p.y ? 1.f : 0;
    snd.step(g.surf, wet > 0 || gEnv.wet > .6f, v);
    if (wet > 0) fx.splash({hero.p.x, waterY(hero.p.x, hero.p.z), hero.p.z}, .4f);
  }
}  // a footfall every half cycle

// ---- in the water -----------------------------------------------------------
void Player::swim0() {
  float v = -vy;
  mode(PM_SWIM);
  act = A_MOVE;
  actT = 0;
  float wy = waterY(hero.p.x, hero.p.z);
  if (v > 3) {
    fx.splash({hero.p.x, wy, hero.p.z}, std::min(3.5f, 1 + v * .12f));
    snd.play(SX_SPLASH, std::min(1.f, .3f + v * .05f));
    gEvents.push(EV_SPLASH, hero.p, v, -1, 0);
  }
  vy = -std::min(v, 9.f) * .5f;
  ground = false;
  plat = -1;
  aiming = false;
  aimW = 0;
  blend(.3f);
}

void Player::swimming(const Input &in, float dt) {
  if (act == A_CLIMB || act == A_FENCE) {
    climbing(dt);
    if (act != A_CLIMB && act != A_FENCE) mode(PM_FOOT);
    return;
  }
  vec3 w = wish(in);
  float wl = len(w);
  bool fast = in.down[K_MANUAL] && windedT <= 0 && wl > .1f;
  if (fast) {
    hero.stamina -= dt / 10;
    if (hero.stamina <= 0) windedT = 3;
  } else
    hero.stamina = std::min(1.f, hero.stamina + dt / 14);
  windedT -= dt;
  const float top = fast ? 3.3f : 2.1f;
  if (wl > .1f) hero.yaw = lerpAng(hero.yaw, atan2f(w.z, w.x), 1 - expf(-4 * dt));
  vec3 to = yawDir(hero.yaw) * (wl > .1f ? top : 0);
  hv = damp(hv, to, 2.4f, dt);
  float wy = waterY(hero.p.x, hero.p.z), rest = wy - (wl > .1f ? 1.27f : 1.36f) + .03f * sinf(clock * 1.7f);
  vec3 p = hero.p + hv * dt, n;
  W.collide(p, .30f, .35f, 1.5f, n);
  if (dot(hv, n) < 0) hv -= n * dot(hv, n);
  float ny = waterY(p.x, p.z);
  if (ny < -100 || terrainY(p.x, p.z) > wy + .1f) {
    p = hero.p;
    hv *= .5f;
  }
  vy = damp(vy + clampf(rest - hero.p.y, -1, .8f) * 14 * dt, 0, 2.6f, dt);
  p.y = std::max(hero.p.y + vy * dt, W.ground(p.x, p.z, hero.p.y + .4f).y);
  hero.v = (p - hero.p) / dt;
  hero.p = p;
  phase += dt * (wl > .1f ? (fast ? 7.2f : 5.0f) : 3);
  actT += dt;
  if (meetCars()) return;
  float g = W.ground(p.x, p.z, p.y + .5f).y;
  if (g > wy - 1.05f && p.y < g + .1f) {
    mode(PM_FOOT);
    act = A_MOVE;
    ground = true;
    vy = 0;
    hero.p.y = g;
    blend(.35f);
    return;
  }
  if (fmodf(clock, .5f) < dt && wl > .1f)
    fx.burst({p.x + cosf(hero.yaw) * .6f, wy, p.z + sinf(hero.yaw) * .6f}, hv * .4f + vec3{0, .8f, 0}, 7, .9f, {.86f, .93f, 1}, .5f, .02f, Fx::DROP, 9.8f,
             .5f);
  if ((in.hit[K_OLLIE] || (wl > .1f && fmodf(clock, .2f) < dt)) && climbOut(wl > .1f ? norm(w) : yawDir(hero.yaw))) return;
  if (in.hit[K_ENTER]) {
    nearVeh = canEnter();
  }
}

// Up a bank, a pier or the river wall. The land's own edge has no solid, so it is found by its height.
bool Player::climbOut(vec3 d) {
  Ledge l;
  if (findLedge(d, .8f, 2.7f, l) && !l.over) {
    startClimb(l);
    hero.mode = PM_SWIM;
    return true;
  }
  for (float a : {0.f, .6f, -.6f, 1.2f, -1.2f}) {
    vec3 e{d.x * cosf(a) - d.z * sinf(a), 0, d.x * sinf(a) + d.z * cosf(a)};
    for (float s = .2f; s < .95f; s += .15f) {
      vec3 q = hero.p + e * s;
      float y = W.ground(q.x, q.z, hero.p.y + 6.6f).y;
      if (y < hero.p.y + 1.3f) continue;
      vec3 z = q + e * .45f;
      z.y = floorAt(z, y + .3f);
      l = Ledge();
      l.edge = {q.x, y, q.z};
      if (fabsf(z.y - y) > .4f || !roomAt(z)) {  // a railing on top of the wall: over that as well
        int s1, c1;
        const vec3 f = q - e * .2f;
        float t = cast({f.x, y + .5f, f.z}, e, 1.5f, &s1, &c1);
        if (s1 < 0) break;
        const Solid &g = W.sol[s1];
        float u, v;
        vec3 h = f + e * (t + .03f);
        g.local(h.x, h.z, u, v, .1f);
        float top = g.top(clampf(u, -g.hx, g.hx));
        if (top > y + 1.4f) break;
        for (float b = .45f; b < 1.3f && !l.over; b += .2f) {
          z = f + e * (t + b);
          z.y = floorAt(z, y + .3f);
          l.over = fabsf(z.y - y) < .4f && roomAt(z);
        }
        if (!l.over) break;
        l.edge = {h.x, top, h.z};
      }
      l.n = -e;
      l.land = z;
      l.h = l.edge.y - hero.p.y;
      startClimb(l);
      hero.mode = PM_SWIM;
      return true;
    }
  }
  return false;
}
