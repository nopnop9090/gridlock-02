// GRIDLOCK '02 - the loose things of the street
#include "world/street/prop_meshes.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <vector>

#include "platform/paint.h"
#include "core/math.h"
#include "core/random.h"
#include "render/paint.h"
#include "world/kit.h"

vec4 Kit::Sheet::add(int w, int h, const std::function<void(Paint &)> &fn) {
  if (pass < 0) {
    it.push_back({w, h, 0, 0, 0});
    return {};
  }
  const Item &i = it[k++];
  const float n = 1.f / Atlas::N;
  if (pass == (int)high.size()) {
    vec4 u = uv[i.page];
    return {u.x + i.x * n, u.y - i.y * n, u.x + (i.x + w - 1) * n, u.y - (i.y + h - 1) * n};
  }
  if (i.page == pass) {
    CGContextSaveGState(to->g);
    CGContextTranslateCTM(to->g, i.x, i.y);
    CGContextClipToRect(to->g, CGRectMake(0, 0, w, h));
    Paint p{to->g, (float)w, (float)h};
    fn(p);
    CGContextRestoreGState(to->g);
  }
  return {};
}

void Kit::Sheet::layout(int first) {  // first: rows left on the atlas page in use
  std::vector<int> o(it.size());
  for (size_t i = 0; i < o.size(); i++) o[i] = (int)i;
  std::stable_sort(o.begin(), o.end(), [&](int a, int b) { return it[a].h > it[b].h; });
  std::vector<Item> shelf;
  high = {0};
  for (int i : o) {
    Item &q = it[i];
    Item *f = nullptr;
    for (auto &s : shelf)
      if (s.x + q.w <= W) {
        f = &s;
        break;
      }
    if (!f) {
      size_t p = 0;
      while (p < high.size() && high[p] + q.h > (p ? W : first)) p++;
      if (p == high.size()) high.push_back(0);
      shelf.push_back({0, q.h, (int)p, 0, high[p]});
      high[p] += q.h + 8;
      f = &shelf.back();
    }
    q.page = f->page;
    q.x = f->x;
    q.y = f->y;
    f->x += q.w + 8;
  }
}

void Kit::pack(void (Kit::*paint)(Sheet &)) {
  Sheet s;
  (this->*paint)(s);
  s.layout(Atlas::N - 4 - gAtlas.cy - (gAtlas.cx > 4 ? gAtlas.rowH + 8 : 0));
  s.uv.resize(s.high.size());
  for (size_t i = 0; i <= s.high.size(); i++) {
    s.pass = (int)i;
    s.k = 0;
    if (i == s.high.size())
      (this->*paint)(s);
    else if (s.high[i])
      s.uv[i] = gAtlas.add(Sheet::W, s.high[i] - 8, [&](Paint &p) {
        s.to = &p;
        (this->*paint)(s);
      });
  }
}

void Kit::props_(Sheet &A) {
  tGhost[0] = A.add(1340, 560, [](Paint &p) {
    p.all(0xd9c79a);
    p.fill(0x1f3c4c, 0, 400, 1340, 160);
    p.fill(0xa8402c, 0, 388, 1340, 14);
    p.fill(0x1f3c4c, 0, 0, 1340, 84);
    p.text("HOROWITZ BROS.", F_ROCK, 130, 670, 480, 0xeedfb4, 1240);
    p.text("PICKLES", F_ROCK, 290, 800, 244, 0xa8402c, 980, 0, 0x4a1c14, 14);
    p.text("SOUR * HALF SOUR * KRAUT * SINCE 1911", F_COND, 50, 670, 42, 0xeedfb4, 1260);
    p.fill(0x7a5a30, 90, 120, 170, 230);
    for (int i = 0; i < 5; i++) p.fill(0x5a4020, 90 + i * 40.f, 120, 5, 230);
    p.fill(0x2a2a28, 84, 160, 182, 12);
    p.fill(0x2a2a28, 84, 300, 182, 12);
    for (int i = 0; i < 4; i++) p.disc(0x4c7a34, 115 + i * 40.f, 356, 17, 40);
    weather(p, 79, 94, 5, .30f);
  });
  tGhost[1] = A.add(1340, 560, [](Paint &p) {
    p.all(0x2f5a46);
    p.frame(0xe4d6a4, 22, 9);
    p.text("Knicker Seltzer", F_BRUSH, 210, 560, 400, 0xefe2b4, 960, 0, 0x12281e, 12);
    p.text("THE PEOPLE'S FIZZ", F_COPPER, 92, 550, 240, 0xe0a83c, 920);
    p.text("5c", F_ROCK, 160, 300, 112, 0xefe2b4, 300);
    p.text("AT ALL FOUNTAINS", F_COND, 58, 660, 112, 0xefe2b4, 480);
    p.fill(0x9cc4b8, 1120, 80, 120, 250);
    p.disc(0x9cc4b8, 1180, 330, 60, 50);
    p.fill(0xb8bcb8, 1160, 370, 40, 100);
    p.fill(0xb8bcb8, 1100, 440, 84, 22);
    p.fill(0xe0a83c, 1120, 140, 120, 96);
    p.text("KNICKER", F_COND, 32, 1180, 188, 0x12281e, 108);
    weather(p, 79, 94, 11, .34f);
  });
  tGhost[2] = A.add(1340, 560, [](Paint &p) {
    p.all(0xcfc2a2);
    p.fill(0x7a2a22, 0, 330, 1340, 230);
    p.text("J. KESSLER & SONS", F_COPPER, 150, 670, 446, 0xf0e2bc, 1240);
    p.text("TRUNKS", F_ROCK, 170, 370, 210, 0x26364a, 600);
    p.text("VALISES", F_ROCK, 170, 970, 210, 0x26364a, 600);
    p.text("REPAIRS WHILE YOU WAIT   *   TAKE ELEVATOR", F_COND, 58, 670, 66, 0x7a2a22, 1200);
    weather(p, 79, 94, 17, .30f);
  });
  tMural = A.add(1800, 520, [](Paint &p) {  // Block Party '02: skyline, sun and an elevated train
    for (int i = 0; i < 26; i++) {
      vec3 c = i < 13 ? mix3(0xf08a3c, 0xd8486a, i / 12.f) : mix3(0xd8486a, 0x2c2a6e, (i - 13) / 12.f);
      p.col(c);
      CGContextFillRect(p.g, CGRectMake(0, i * 20.f, 1800, 21));
    }
    for (int i = 0; i < 24; i++) {
      float a = PI * i / 24;
      p.poly(0xffc85a, {{900, 70}, {900 + cosf(a) * 1400, 70 + sinf(a) * 1400}, {900 + cosf(a + .065f) * 1400, 70 + sinf(a + .065f) * 1400}}, .22f);
    }
    p.disc(0xffd46a, 900, 130, 210);
    p.disc(0xffe9a8, 900, 130, 180);
    Rng r(9);
    for (int L = 0; L < 2; L++)
      for (int i = 0; i < 40; i++) {
        float x = i * 46.f - 20, h = L ? r.r(70, 190) : r.r(140, 270);
        p.fill(L ? 0x17122e : 0x46336e, x, 0, 47, h);
        if (i % 7 == 3) {
          p.fill(L ? 0x17122e : 0x46336e, x + 14, h, 18, 14);
          p.poly(L ? 0x17122e : 0x46336e, {{x + 10, h + 14}, {x + 36, h + 14}, {x + 23, h + 30}});
        }
        for (int k = 0; k < 15; k++)
          if (r.chance(L ? .5f : .25f)) p.fill(L ? 0xffd270 : 0xe89a7a, x + 7 + (k % 3) * 13, 78 + (k / 3) * 22.f, 6, 9);
      }
    p.fill(0x0e0b1c, 0, 46, 1800, 14);
    for (int i = 0; i < 26; i++) {
      p.fill(0x0e0b1c, i * 72.f, 0, 10, 50);
      p.line(0x0e0b1c, i * 72.f, 46, i * 72.f + 36, 14, 5);
      p.line(0x0e0b1c, i * 72.f + 72, 46, i * 72.f + 36, 14, 5);
    }
    for (int i = 0; i < 6; i++) {
      float x = 120 + i * 262.f;
      p.fill(0xb9bfc4, x, 60, 254, 62);
      p.fill(0x8a9096, x, 60, 254, 10);
      for (int k = 0; k < 7; k++) p.fill(k % 3 == 1 ? 0x5a6068 : 0xffe6a0, x + 12 + k * 34.f, 80, 24, 28);
      unsigned tc[] = {0x3ad0e8, 0xf23c78, 0x7ee04a, 0xf7d02c, 0xb070ff, 0xff7a2a};
      const char *tn[] = {"KROM", "ZEPH", "DUSK", "TRE", "RAD", "SK8"};
      p.text(tn[i], F_MARK, 62, x + 126, 88, tc[i], 150, 0, 0x14101e, 9, .04f);
    }
    p.text("BLOCK PARTY '02", F_FUTURA, 250, 912, 322, 0x120a26, 1660, 0, 0x120a26, 54, .02f);
    p.text("BLOCK PARTY '02", F_FUTURA, 250, 900, 336, 0xe5186f, 1660, 0, 0xe5186f, 34, .02f);
    banded(p, "BLOCK PARTY '02", F_FUTURA, 250, 900, 336, 0xffc030, 0xfffbe8, 1660, .02f);
    for (int i = 0; i < 9; i++) star(p, 0xfff3c8, 110 + i * 200.f, i & 1 ? 486.f : 462.f, 13, 4, .22f);
    weather(p, 81, 34, 3, .05f);
  });
  tGraf = A.add(1700, 520, [](Paint &p) {  // the park wall: a crew piece, a rat on a board and a boombox
    for (int i = 0; i < 26; i++) {
      p.col(mix3(0x183a5c, 0x2fa0a8, i / 25.f));
      CGContextFillRect(p.g, CGRectMake(0, i * 20.f, 1700, 21));
    }
    Rng r(23);
    for (int i = 0; i < 40; i++) {
      float x = r.r(0, 1700), y = r.r(330, 520);
      p.disc(0x7ad8d0, x, y, r.r(20, 70), -1, .35f);
    }
    for (int i = 0; i < 30; i++) p.disc(0xf6f1dc, i * 58.f + r.r(-14, 14), r.r(12, 46), r.r(34, 62));
    for (int i = 0; i < 60; i++) p.disc(i & 1 ? 0xf7d02c : 0xf23c78, r.r(0, 1700), r.r(60, 520), r.r(3, 8));
    for (int i = 0; i < 7; i++) star(p, 0xfff6d0, r.r(60, 1640), r.r(420, 500), r.r(12, 24), 4, .25f);
    const char *L[] = {"O", "R", "C", "H", "A", "R", "D"};
    float lx = 460;
    float rot[] = {.10f, -.06f, .07f, -.05f, .04f, -.08f, .09f};
    for (int pass = 0; pass < 4; pass++)
      for (int i = 0; i < 7; i++) {
        float x = lx + i * 142.f, y = 292 + (i & 1 ? 20.f : -10.f);
        if (pass == 0) {
          for (int k = 10; k >= 0; k--) p.text(L[i], F_FUTURA, 330, x + 5 * k, y - 5 * k, 0x14102c, 230, 0, 0x14102c, 46, rot[i]);
        }
        if (pass == 1) p.text(L[i], F_FUTURA, 330, x, y, 0xfff6e0, 230, 0, 0xfff6e0, 40, rot[i]);
        if (pass == 2) p.text(L[i], F_FUTURA, 330, x, y, 0x5a1470, 230, 0, 0x5a1470, 26, rot[i]);
        if (pass == 3) {
          banded(p, L[i], F_FUTURA, 330, x, y, 0xf2288a, 0xffd63a, 230, rot[i], 12);
          p.disc(0xfffbe8, x - 38, y + 84, 16, 9, .9f);
        }
      }
    // boombox, right
    float bx = 1470, by = 60;
    p.fill(0x14102c, bx - 12, by - 12, 224, 194);
    p.fill(0xd8dde2, bx, by, 200, 150);
    p.fill(0x8f979e, bx, by + 108, 200, 42);
    for (float q : {48.f, 152.f}) {
      p.disc(0x14102c, bx + q, by + 54, 42);
      p.disc(0xf23c78, bx + q, by + 54, 32);
      p.disc(0x14102c, bx + q, by + 54, 17);
      p.disc(0xf7d02c, bx + q, by + 54, 7);
    }
    p.fill(0x14102c, bx + 76, by + 112, 48, 32);
    p.fill(0x7ee04a, bx + 82, by + 118, 36, 20);
    p.line(0x14102c, bx + 20, by + 164, bx + 20, by + 206, 14);
    p.line(0x14102c, bx + 180, by + 164, bx + 180, by + 206, 14);
    p.line(0x14102c, bx + 20, by + 206, bx + 180, by + 206, 14);
    for (int i = 0; i < 3; i++) p.ring(0xfff6e0, bx - 40 - i * 4.f, by + 60, 20 + i * 18.f, 5);
    // rat pushing a skateboard, left
    p.line(0x14102c, 60, 86, 330, 86, 20);
    p.line(0xf7d02c, 62, 88, 328, 88, 10);
    for (float q : {105.f, 285.f}) {
      p.disc(0x14102c, q, 66, 20);
      p.disc(0xff7a2a, q, 66, 12);
    }
    for (float w : {1.f, 0.f}) {
      unsigned c = w > 0 ? 0x14102c : 0x9a8f98;
      float e = w * 9;
      p.line(w > 0 ? 0x14102c : 0xe89ab0, 110, 150, 30, 210, 10 + e);
      p.line(w > 0 ? 0x14102c : 0xe89ab0, 30, 210, 46, 270, 9 + e);
      p.disc(c, 180, 170, 74 + e, 62 + e);
      p.disc(c, 258, 250, 52 + e, 44 + e);
      p.poly(c, {{250, 210 - e}, {346 + e * 1.6f, 236}, {262, 290 + e}});
      p.disc(c, 222, 306, 28 + e);
      p.disc(c, 286, 306, 22 + e);
      p.line(c, 150, 120, 140, 96, 22 + e);
      p.line(c, 216, 122, 226, 96, 22 + e);
      p.line(c, 226, 190, 300, 170, 16 + e);
    }
    p.disc(0xe89ab0, 222, 306, 16);
    p.disc(0xffffff, 278, 262, 13);
    p.disc(0x14102c, 283, 262, 7);
    p.disc(0xf23c78, 346, 238, 9);
    p.poly(0xd8301f, {{206, 284}, {300, 292}, {292, 330}, {226, 326}});
    p.poly(0xd8301f, {{290, 292}, {346, 288}, {344, 300}, {292, 304}});
    p.text("NYC", F_IMPACT, 26, 252, 309, 0xffffff, 60, 0, 0, 0, .05f);
    weather(p, 79, 34, 8, .04f);
  });
  tGate = A.add(256, 256, [](Paint &p) {
    CGContextScaleCTM(p.g, .5f, .5f);
    p.w = p.h = 512;
    p.all(0x8a8f92);
    for (int i = 0; i < 32; i++) {
      p.fill(0x5d6265, 0, i * 16.f, 512, 4);
      p.fill(0xa8adb0, 0, i * 16.f + 10, 512, 3);
    }
    p.text("zeph was here", F_CHALK, 56, 250, 70, 0x2a4a9a, 300, 0, 0, 0, -.04f);
  });
  tBus = A.add(300, 460, [](Paint &p) {
    p.all(0x12121c);
    p.fill(0xe8481f, 0, 0, 300, 460);
    p.disc(0xffc93a, 150, 270, 118);
    p.fill(0x22222c, 104, 190, 92, 168);
    p.fill(0x8fd0c8, 114, 278, 72, 66);
    for (int r = 0; r < 4; r++)
      for (int c = 0; c < 3; c++) p.fill(0xdadada, 116 + c * 25.f, 252 - r * 16.f, 19, 10);
    p.text("FLIP IT.", F_FUTURA, 72, 150, 420, 0xffffff, 270);
    p.text("NOW WITH 32 RINGTONES", F_HELV, 24, 150, 60, 0xffffff, 270);
    p.text("borough wireless", F_HELV, 24, 150, 26, 0x22222c, 270);
  });
  struct Bl {
    const char *s;
    unsigned bg, fg, ed;
    const char *f;
  } bl[] = {{"RECORDS", 0x16161c, 0xf5a21c, 0xd8301f, F_FUTURA}, {"PIZZA", 0xc21d1d, 0xffffff, 0x1a7a3c, F_IMPACT},
            {"LIQUORS", 0x40101c, 0xffe27a, 0xff4060, F_ROCK},   {"HOTEL", 0x14305c, 0xffffff, 0x60c0ff, F_COPPER},
            {"TATTOO", 0x101010, 0xff3a30, 0xd8d8d8, F_COPPER},  {"DONUTS", 0xf4f0e4, 0xd8306a, 0xf28a30, F_ROCK},
            {"PARKING", 0x1a7a3c, 0xffffff, 0xf5c518, F_COND},   {"COMICS", 0x1f3f9a, 0xffe04a, 0xd8301f, F_IMPACT}};
  for (int i = 0; i < 8; i++)
    tBlade[i] = A.add(130, 460, [&](Paint &p) {
      p.all(bl[i].bg);
      p.frame(bl[i].ed, 9, 7);
      int n = (int)strlen(bl[i].s);
      float st = 410.f / n;
      for (int k = 0; k < n; k++) {
        char b[2] = {bl[i].s[k], 0};
        p.text(b, bl[i].f, std::min(st * 1.12f, 84.f), 65, 435 - st * (k + .5f), bl[i].fg, 92);
      }
    });
  for (int i = 0; i < 2; i++)
    tPole[i] = A.add(170, 460, [&](Paint &p) {
      p.all(i ? 0x2b1d4a : 0xe5186f);
      p.disc(i ? 0xf26430 : 0xffc93a, 85, 250, 74);
      star(p, 0xfff6e0, 85, 250, 54);
      p.text("BLOCK", F_FUTURA, 60, 85, 408, 0xffffff, 146);
      p.text("PARTY", F_FUTURA, 60, 85, 356, 0xffffff, 146);
      p.text("OCT 12", F_IMPACT, 50, 85, 120, 0xffe04a, 140);
      p.text("W 47TH ST.", F_COND, 30, 85, 66, 0xffffff, 146);
      p.fill(0xffffff, 12, 24, 146, 5);
    });
  tDock = A.add(512, 460, [](Paint &p) {
    p.all(0x3a5a4c);
    for (int i = 0; i < 24; i++) {
      p.fill(0x243a30, 0, i * 19.2f, 512, 4);
      p.fill(0x557a68, 0, i * 19.2f + 12, 512, 3);
    }
    p.text("NO PARKING", F_COND, 80, 256, 380, 0xf4efe0, 440);
    p.text("LOADING ZONE", F_COND, 52, 256, 318, 0xf4efe0, 440);
    p.text("DUSK", F_IMPACT, 190, 250, 160, 0xb070ff, 420, 0, 0x180830, 24, -.06f);
  });
  tSteel = A.add(200, 460, [](Paint &p) {
    p.all(0x4a5f6a);
    p.frame(0x33444e, 6, 8);
    p.fill(0x3b4e58, 26, 250, 148, 170);
    p.fill(0x3b4e58, 26, 40, 148, 180);
    p.disc(0xc9ccd0, 172, 226, 9);
    p.fill(0xd8d4c8, 60, 330, 78, 54);
    p.text("NO", F_COND, 24, 99, 370, 0xb3141b, 70);
    p.text("MENUS", F_COND, 22, 99, 345, 0xb3141b, 70);
    p.text("ZEPH", F_CHALK, 58, 96, 140, 0xf0f0f0, 150, 0, 0, 0, .1f);
  });
  struct Ad {
    const char *a, *b, *c;
    unsigned bg, f1, f2;
    const char *fn;
  } ads[] = {{"1000 HOURS FREE", "GET ONLINE!", "blazing 56K dial-up", 0x1846a0, 0xffe04a, 0xffffff, F_FUTURA},
             {"MP3 PLAYER", "64 MEGABYTES", "holds almost 20 songs", 0xf2f2ee, 0xd8301f, 0x222222, F_HELV},
             {"BLOCK PARTY", "SAT OCT 12 2002", "DJs - skate jam - open hydrant", 0xe85d22, 0xfff3d0, 0x181818, F_IMPACT},
             {"FRESH KICKS", "NINTH AVE.", "fat laces included", 0x1b1b1b, 0xf5c518, 0xffffff, F_IMPACT},
             {"DVD IS HERE", "BE KIND, REWIND", "(still renting VHS)", 0x6a1b7a, 0x7df0d0, 0xffffff, F_ROCK},
             {"MANGO SODA", "ICE COLD", "50c", 0xf4a51c, 0xb3141b, 0xffffff, F_BRUSH},
             {"DOG DAYS", "SUMMER MIXTAPE", "vol. 6 out now", 0xb3141b, 0xffffff, 0xf5c518, F_FUTURA},
             {"LUCKY LOTTO", "$14 MILLION", "hey, you never know", 0x0d6b3a, 0xffe04a, 0xffffff, F_COPPER}};
  for (int i = 0; i < 8; i++)
    tAds[i] = A.add(500, 242, [&](Paint &p) {
      Ad &q = ads[i];
      CGContextScaleCTM(p.g, 500 / 620.f, 242 / 300.f);
      p.w = 620;
      p.h = 300;
      p.all(q.bg);
      if (i % 3 == 0) p.disc(q.f1, 520, 210, 120, 120, .18f);
      if (i % 3 == 1)
        for (int k = -4; k < 12; k++) p.line(q.f1, k * 70.f, 0, k * 70.f + 160, 300, 3);
      if (i % 3 == 2)
        for (int k = 0; k < 18; k++) {
          float a = TAU * k / 18;
          p.poly(q.f1, {{310, 150}, {310 + cosf(a) * 500, 150 + sinf(a) * 500}, {310 + cosf(a + .14f) * 500, 150 + sinf(a + .14f) * 500}}, .16f);
        }
      p.text(q.a, q.fn, 110, 310, 196, q.f1, 570, 0, 0x101010, 8);
      p.text(q.b, F_COND, 58, 310, 104, q.f2, 540);
      p.text(q.c, F_HELV, 30, 310, 42, q.f2, 540);
    });
  const char *po[][3] = {{"LOST CAT", "answers to 'Switch'", "555-0142"},
                         {"DRUM & BASS", "FRIDAYS @ THE LOFT", "$5 b4 11"},
                         {"GUITAR", "LESSONS", "555-0117"},
                         {"MOVING?", "MAN w/ VAN", "555-0199"},
                         {"OPEN MIC", "TUES 9PM", "BASEMENT"},
                         {"SKATE JAM", "SAT NOON", "THE BLOCK"},
                         {"ROOM 4 RENT", "NO PETS NO DRUMS", "555-0171"},
                         {"PUNK MATINEE", "4 BANDS  ALL AGES", "SUN 3PM $6"},
                         {"DJ KROM", "ALL VINYL SET", "BLOCK PARTY '02"},
                         {"BREAK BATTLE", "2 V 2  CASH PRIZE", "ST. ANN'S GYM"},
                         {"MIXTAPE 6", "DOG DAYS", "OUT NOW"},
                         {"PSYCHIC", "$5 SPECIAL", "WALK IN"}};
  unsigned pc[] = {0xf4f0e2, 0x20d08a, 0xf0e060, 0xf08a5a, 0x9ac0f0, 0xf05a78, 0xe8e0d0, 0xf0f0f0, 0xf7b32b, 0x7ee0d0, 0xd8301f, 0xc8a0f0};
  for (int i = 0; i < 12; i++)
    tPosters[i] = A.add(180, 250, [&](Paint &p) {
      p.all(pc[i]);
      p.text(po[i][0], F_IMPACT, 60, 90, 215, 0x141414, 164);
      p.fill(0x141414, 14, 84, 152, 100);
      unsigned c = pc[i];
      if (i == 0) {
        p.disc(c, 90, 126, 32, 26);
        p.poly(c, {{60, 140}, {64, 172}, {82, 148}});
        p.poly(c, {{120, 140}, {116, 172}, {98, 148}});
        p.disc(0x141414, 78, 130, 5);
        p.disc(0x141414, 102, 130, 5);
      } else if (i % 4 == 1) {
        for (int k = 0; k < 9; k++) p.fill(c, 24 + k * 15.f, 94, 10, 18 + 60 * fabsf(sinf(k * 1.7f + i)));
      } else if (i % 4 == 2) {
        p.disc(c, 90, 134, 42);
        p.disc(0x141414, 90, 134, 15);
        p.disc(c, 90, 134, 4);
        for (int k = 0; k < 3; k++) p.ring(0x141414, 90, 134, 21 + k * 6.f, 1.5f);
      } else if (i % 4 == 3)
        star(p, c, 90, 132, 46, 7, .5f);
      else if (i == 5 || i == 9) {
        p.line(c, 40, 120, 140, 120, 9);
        p.disc(c, 58, 106, 9);
        p.disc(c, 122, 106, 9);
        star(p, c, 90, 152, 18);
      } else {
        p.fill(c, 40, 98, 100, 56);
        p.poly(c, {{30, 152}, {150, 152}, {90, 180}});
        p.fill(0x141414, 78, 98, 24, 36);
      }
      p.text(po[i][1], F_COND, 30, 90, 62, 0x141414, 160);
      p.text(po[i][2], F_COND, 34, 90, 28, 0x141414, 160);
    });
  tFlag = A.add(400, 210, [](Paint &p) {
    for (int i = 0; i < 13; i++) p.fill(i & 1 ? 0xf2efe6 : 0xa82432, 0, i * 210.f / 13, 400, 210.f / 13 + .5f);
    p.fill(0x26305c, 0, 6 * 210.f / 13, 160, 210);
    for (int j = 0; j < 9; j++)
      for (int i = 0; i < (j & 1 ? 5 : 6); i++) star(p, 0xf2efe6, 13 + i * 26.6f + (j & 1 ? 13.3f : 0), 6 * 210.f / 13 + 11 + j * 11.4f, 5);
  });
  for (int i = 0; i < 2; i++)
    tChalk[i] = A.add(520, 250, [&](Paint &p) {
      if (i == 0) {
        const char *n[] = {"1", "2", "3", "4", "5", "6", "7", "8"};
        vec2 q[] = {{0, 0}, {1, 0}, {2, .5f}, {2, -.5f}, {3, 0}, {4, .5f}, {4, -.5f}, {5, 0}};
        for (int k = 0; k < 8; k++) {
          float x = 14 + q[k].x * 78, y = 86 + q[k].y * 78;
          unsigned c = k % 3 == 0 ? 0xf7a8c0 : k % 3 == 1 ? 0xf4f0e0 : 0x9ad8f0;
          p.col(rgb(c));
          CGContextSetLineWidth(p.g, 7);
          CGContextStrokeRect(p.g, CGRectMake(x, y, 76, 76));
          p.text(n[k], F_CHALK, 48, x + 38, y + 38, c, 60);
        }
      } else {
        p.text("SK8 OR DIE", F_CHALK, 96, 260, 176, 0xf7d060, 500, 0, 0, 0, .05f);
        p.text("i <3 orchard st", F_CHALK, 50, 240, 84, 0x9ad8f0, 420, 0, 0, 0, -.04f);
        star(p, 0xf7a8c0, 470, 80, 40);
        p.ring(0xf4f0e0, 54, 60, 34, 7);
      }
    });
  struct Tag {
    const char *s;
    unsigned c, o;
    const char *f;
    float r;
  } tg[] = {{"KROM", 0x3ad0e8, 0x10103a, F_MARK, .08f},       {"ZEPH 1", 0xf23c78, 0x2a0a20, F_CHALK, -.05f}, {"SK8 NYC", 0xf7d02c, 0x1a1a1a, F_MARK, .03f},
            {"OLLIE", 0x7ee04a, 0x103010, F_FUTURA, -.06f},   {"DUSK", 0xb070ff, 0x180830, F_IMPACT, .1f},    {"TRE 02", 0xff7a2a, 0x2a1000, F_MARK, -.1f},
            {"no comply", 0xf0f0f0, 0x202020, F_BRUSH, .05f}, {"RAD!", 0xe23030, 0xffffff, F_FUTURA, .12f}};
  for (int i = 0; i < 8; i++)
    tTags[i] = A.add(480, 200, [&](Paint &p) {
      p.text(tg[i].s, tg[i].f, 150, 244, 94, 0x000000, 400, 0, 0x000000, 26, tg[i].r);
      p.text(tg[i].s, tg[i].f, 150, 240, 100, tg[i].c, 400, 0, tg[i].o, 20, tg[i].r);
      banded(p, tg[i].s, tg[i].f, 150, 240, 100, tg[i].c, hex(mix3(tg[i].c, 0xffffff, .55f)), 400, tg[i].r, 8);
    });
  paintWindows(A);
  tBoard = A.add(800, 210, [](Paint &p) {
    p.all(0xf5b81c);
    for (int i = 0; i < 16; i++) p.fill(i % 2 ? 0x111114 : 0xf5b81c, i * 50.f, 0, 50, 26);
    for (int i = 0; i < 16; i++) p.fill(i % 2 ? 0xf5b81c : 0x111114, i * 50.f, 184, 50, 26);
    p.text("NYC", F_IMPACT, 190, 400, 105, 0xd8301f, 420, 0, 0xfff4e0, 18);
    p.disc(0x111114, 110, 105, 50);
    p.disc(0xfff4e0, 110, 105, 34);
    p.disc(0x111114, 690, 105, 50);
    p.disc(0xfff4e0, 690, 105, 34);
  });
  const char *nn[] = {"THE DAILY BLOCK", "NIGHT OWL", "BOROUGH NEWS", "FREE WEEKLY"};
  unsigned nc[] = {0xb92020, 0x1f5fae, 0xd8a01c, 0x2c7a3c};
  for (int i = 0; i < 4; i++)
    tNews[i] = A.add(200, 200, [&](Paint &p) {
      p.all(nc[i]);
      p.text(nn[i], F_COND, 40, 100, 165, 0xffffff, 184);
      p.fill(0xe8e4d8, 20, 14, 160, 116);
      p.text(i == 3 ? "SKATE ISSUE" : i == 1 ? "RAT RACE" : "HEAT WAVE!", F_IMPACT, 44, 100, 100, 0x111111, 148);
      p.fill(0x6a6a66, 28, 24, 66, 52);
      for (int k = 0; k < 5; k++) p.fill(0x888880, 102, 26 + k * 10.f, 70, 4);
    });
  tMenu = A.add(200, 200, [](Paint &p) {
    p.all(0xffffff);
    p.text("HOT DOG  1.00", F_HELV, 26, 100, 165, 0x111111, 184);
    p.text("PRETZEL  1.00", F_HELV, 26, 100, 125, 0x111111, 184);
    p.text("KNISH  1.50", F_HELV, 26, 100, 85, 0x111111, 184);
    p.text("SODA  .75", F_HELV, 26, 100, 45, 0xc21d1d, 184);
  });
  tWork = A.add(200, 200, [](Paint &p) {
    p.poly(0x111111, {{100, 0}, {200, 100}, {100, 200}, {0, 100}});
    p.poly(0xf07818, {{100, 8}, {192, 100}, {100, 192}, {8, 100}});
    p.text("ROAD", F_COND, 42, 100, 128, 0x111111, 120);
    p.text("WORK", F_COND, 42, 100, 88, 0x111111, 130);
  });
  tShuttle = A.add(300, 200, [](Paint &p) {
    p.all(0xf6f3ea);
    p.fill(0x141414, 0, 150, 300, 50);
    p.text("SERVICE CHANGE", F_HELV, 30, 150, 175, 0xffffff, 270);
    p.text("NO TRAINS", F_COND, 58, 150, 112, 0xb3141b, 270);
    p.text("THIS WEEKEND. TAKE SHUTTLE", F_HELV, 20, 150, 66, 0x141414, 270);
    p.text("...OR JUST SKATE", F_MARK, 32, 150, 28, 0x1f5fae, 260);
  });
  tCD = A.add(300, 200, [](Paint &p) {
    p.all(0xf7e04a);
    p.text("CDs $5", F_MARK, 92, 150, 136, 0xd8301f, 270);
    p.text("3 FOR $12  * DVD $10", F_MARK, 36, 150, 50, 0x141414, 276);
  });
  tDJ = A.add(620, 200, [](Paint &p) {
    p.all(0x14141c);
    for (int i = 0; i < 31; i++) {
      float h = 14 + 120 * fabsf(sinf(i * .73f) * cosf(i * .31f));
      p.fill(i % 3 ? 0x7a50e0 : 0x40e0ff, i * 20.f + 3, 0, 14, h, .55f);
    }
    p.text("DJ KROM", F_FUTURA, 130, 310, 112, 0xffffff, 560, 0, 0xe5186f, 14);
    p.text("ALL VINYL  *  NO REQUESTS", F_COND, 30, 310, 26, 0xffe04a, 520);
  });
  tHydro = A.add(220, 200, [](Paint &p) {
    p.all(0xf4f0e2);
    p.text("FREE", F_IMPACT, 96, 110, 134, 0xd8301f, 200);
    p.text("works great!", F_MARK, 34, 110, 54, 0x141414, 200);
  });
  tVan = A.add(880, 190, [](Paint &p) {
    p.text("KIM'S SEAFOOD", F_COPPER, 98, 560, 122, 0xf4f0e0, 620);
    p.text("FRESH DAILY  *  WHOLESALE  *  555-0163", F_HELV, 30, 560, 44, 0xf4f0e0, 620);
    p.disc(0xf2a03c, 120, 100, 76, 44);
    p.poly(0xf2a03c, {{180, 100}, {236, 148}, {226, 100}, {236, 52}});
    p.disc(0x101820, 78, 112, 8);
    p.line(0x35567c, 104, 76, 104, 124, 5);
    for (int i = 0; i < 3; i++) p.line(0x35567c, 124 + i * 18.f, 84, 134 + i * 18.f, 116, 4);
  });
  tTruck = A.add(620, 190, [](Paint &p) {
    p.all(0xe6e3da);
    p.poly(0x1a7a3c, {{0, 0}, {620, 0}, {620, 60}, {0, 26}});
    p.poly(0xf2a01c, {{0, 26}, {620, 60}, {620, 76}, {0, 38}});
    p.text("DELUCA & SONS", F_ROCK, 82, 310, 138, 0xb3141b, 560);
    p.text("PRODUCE  *  BROOKLYN NY", F_COND, 34, 310, 82, 0x1a4a2c, 440);
  });
  tBanner = A.add(1240, 180, [](Paint &p) {
    p.all(0xf7f1de);
    p.fill(0xe5186f, 0, 0, 1240, 18);
    p.fill(0xe5186f, 0, 162, 1240, 18);
    p.text("BLOCK PARTY '02", F_FUTURA, 130, 620, 100, 0xe5186f, 900, 0, 0x2b1d4a, 10);
    p.text("DJs * SKATE JAM * FOOD * OCT 12 * WEST 47TH ST.", F_COND, 32, 620, 34, 0x2b1d4a, 900);
    for (float x : {100.f, 1140.f}) {
      star(p, 0xf7b32b, x, 92, 58);
      star(p, 0xe5186f, x, 92, 30);
    }
  });
  tBanner2 = A.add(1000, 180, [](Paint &p) {
    p.all(0x1f5fae);
    p.frame(0xffe04a, 8, 8);
    p.text("STREET CLOSED", F_IMPACT, 110, 500, 116, 0xffffff, 900);
    p.text("SAT 10AM - 10PM   *   SKATERS WELCOME, SLOW DOWN FOR GRANDMA", F_COND, 34, 500, 42, 0xffe04a, 920);
  });
  tMail = A.add(256, 160, [](Paint &p) {
    p.all(0x1e3f7d);
    p.text("U.S. MAIL", F_HELV, 44, 128, 100, 0xffffff, 230);
    p.fill(0xc23030, 0, 34, 256, 12);
    p.fill(0xffffff, 0, 48, 256, 6);
  });
  tMetro = A.add(640, 130, [](Paint &p) {
    p.all(0x141414);
    p.fill(0xffffff, 0, 112, 640, 5);
    p.text("47 Street", F_HELV, 58, 24, 62, 0xffffff, 410, -1);
    unsigned c[] = {0x1f5fae, 0x1f5fae, 0x3a8a3c};
    const char *l[] = {"2", "5", "9"};
    for (int i = 0; i < 3; i++) {
      p.disc(c[i], 474 + i * 62.f, 56, 27);
      p.text(l[i], F_HELV, 40, 474 + i * 62.f, 56, 0xffffff);
    }
  });
  tHot = A.add(420, 130, [](Paint &p) {
    p.all(0xf5c518);
    p.fill(0xc21d1d, 0, 0, 420, 24);
    p.fill(0xc21d1d, 0, 106, 420, 24);
    p.text("HOT DOGS  PRETZELS", F_COND, 58, 210, 66, 0xc21d1d, 396);
  });
  tCabDoor = A.add(420, 130, [](Paint &p) {
    p.text("NYC TAXI", F_HELV, 62, 24, 90, 0x111111, 300, -1);
    p.text("$2.00 Initial  30c per 1/5 mile", F_HELV, 22, 24, 34, 0x111111, 372, -1);
    p.disc(0x111111, 366, 90, 34);
    p.text("4G21", F_HELV, 26, 366, 90, 0xf0b010, 56);
  });
  tFresh = A.add(420, 130, [](Paint &p) {
    p.all(0xf4f0e2);
    p.frame(0x1a7a3c, 6, 6);
    p.text("FRESH  4 / $1.00", F_MARK, 64, 210, 66, 0xb3141b, 380);
  });
  tCrown = A.add(420, 130, [](Paint &p) {
    p.all(0x5a4a3a);
    p.fill(0x2c241c, 0, 0, 420, 8);
    p.fill(0x2c241c, 0, 122, 420, 8);
    p.text("SHIPPING & RECEIVING", F_COPPER, 60, 210, 66, 0xf0e6cc, 390);
  });
  tOneWay = A.add(360, 110, [](Paint &p) {
    p.all(0x101010);
    p.poly(0xffffff, {{12, 40}, {270, 40}, {270, 12}, {348, 55}, {270, 98}, {270, 70}, {12, 70}});
    p.text("ONE WAY", F_HELV, 26, 140, 55, 0x101010, 230);
  });
  tPoliceDoor = A.add(640, 100, [](Paint &p) {
    p.fill(0x1c4494, 0, 68, 640, 16);
    p.text("POLICE", F_HELV, 58, 210, 32, 0x1c4494, 330);
    p.text("DIAL 911", F_HELV, 26, 520, 32, 0x1c4494, 200);
  });
  tPay = A.add(256, 96, [](Paint &p) {
    p.all(0x1d3e8c);
    p.text("PHONE", F_HELV, 60, 128, 48, 0xffffff, 230);
  });
  tPolice = A.add(640, 80, [](Paint &p) {
    p.all(0x2456a8);
    p.text("POLICE LINE   DO NOT CROSS", F_HELV, 52, 320, 40, 0xffffff, 600);
  });
  tTaxi = A.add(256, 80, [](Paint &p) {
    p.all(0xf7e27a);
    p.text("4G21", F_HELV, 60, 128, 40, 0x111111, 150);
    p.text("OFF", F_HELV, 20, 34, 40, 0x6a5a20, 50);
    p.text("DUTY", F_HELV, 20, 222, 40, 0x6a5a20, 50);
  });
  tPlate = A.add(200, 100, [](Paint &p) {
    p.all(0xe9891c);
    p.text("BLK PRTY", F_HELV, 44, 100, 46, 0x1c2c5a, 180);
    p.text("NEW YORK", F_HELV, 18, 100, 84, 0x1c2c5a, 180);
  });
  tMeter = A.add(100, 100, [](Paint &p) {
    p.all(0xd8dcdc);
    p.fill(0xb3141b, 8, 60, 84, 32);
    p.text("EXPIRED", F_HELV, 18, 50, 76, 0xffffff, 78);
    p.text("25c 15MIN", F_HELV, 16, 50, 36, 0x111111, 84);
  });
}
