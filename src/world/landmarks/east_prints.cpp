// GRIDLOCK '02 - the East Side: printed art and plaza furniture

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "platform/paint.h"
#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "render/paint.h"
#include "world/solids.h"
#include "world/kit.h"
#include "world/landmarks/east_parts.h"

// ---- printed art: signs, reliefs, clocks, stained glass, flags. Two atlas pages ----
void Kit::East::paint() {
  auto disc = [](Paint &p, unsigned c, float x, float y, float r, float rx = 1) { p.disc(c, x, y, r * rx, r); };
  auto letters = [](Paint &p, const char *s, const char *f, float size, unsigned c, unsigned shade) {
    p.text(s, f, size, p.w * .5f + size * .035f, p.h * .5f - size * .035f, shade, p.w * .96f);
    p.text(s, f, size, p.w * .5f, p.h * .5f, c, p.w * .96f);
  };
  tHall = gAtlas.add(200, 980, [](Paint &p) {
    p.all(0x16161c);
    p.fill(0x7a1420, 8, 8, p.w - 16, p.h - 16);
    p.frame(0xf0b040, 12, 5);
    const char *s = "MUSIC HALL";
    for (int i = 0; i < 10; i++) {
      char c[2] = {s[i], 0};
      if (s[i] != ' ') {
        p.text(c, F_FUTURA, 116, 100, p.h - 64 - i * 95.f, 0xff5a3a, 150);
        p.text(c, F_FUTURA, 104, 100, p.h - 64 - i * 95.f, 0xfff0d8, 140);
      }
    }
  });
  for (int i = 0; i < 3; i++)
    tBan[i] = gAtlas.add(250, 780, [i](Paint &p) {
      static const unsigned bg[] = {0xd8301f, 0xf2c21a, 0x17181c};
      p.all(bg[i]);
      Rng r(31 + i);
      if (i == 0) {
        for (int j = 0; j < 9; j++) p.disc(j & 1 ? 0xffffff : 0x17181c, 125 + r.r(-50, 50), 500 + r.r(-150, 170), r.r(18, 60));
      }
      if (i == 1)
        for (int j = 0; j < 14; j++) p.fill(j % 3 ? 0x17181c : 0xd8301f, r.r(20, 180), 330 + j * 27.f, r.r(20, 60), 20);
      if (i == 2) {
        for (int j = 0; j < 7; j++) p.ring(j & 1 ? 0xf2c21a : 0x2f8fd0, 125, 540, 100 - j * 14.f, 8);
      }
      unsigned fg = i == 2 ? 0xffffff : i == 1 ? 0x17181c : 0xffffff;
      const char *a[] = {"DOTS", "STACKS", "ORBITS"}, *b[] = {"IVO LANG", "R. OKAFOR", "MIRA SOL"};
      p.text(a[i], F_FUTURA, 76, 125, 230, fg, 220);
      p.text(b[i], F_HELV, 34, 125, 165, fg, 220);
      p.text("THRU JAN 2003", F_HELV, 20, 125, 120, fg, 220);
      p.text("MUSEUM OF NEW ART", F_HELV, 19, 125, 46, fg, 220);
    });
  tDeco = gAtlas.add(470, 760, [](Paint &p) {  // black glass and nickel zigzag over the tower's doors
    p.all(0x101216);
    for (int j = 0; j < 9; j++)
      for (int i = 0; i < 6; i++) {
        float w = p.w / 6, x = i * w, y = j * p.h / 9, h = p.h / 9;
        p.poly((i + j) & 1 ? 0x2c3034 : 0x3a4046, {{x, y}, {x + w * .5f, y + h}, {x + w, y}});
      }
    for (int j = 0; j < 9; j++) {
      std::vector<vec2> z;
      for (int i = 0; i <= 12; i++) z.push_back({p.w * i / 12.f, j * p.h / 9 + (i & 1 ? p.h / 9 : 0)});
      for (int i = 0; i < 12; i++) p.line(0xc8ccd0, z[i].x, z[i].y, z[i + 1].x, z[i + 1].y, 5);
    }
    for (float x : {.33f, .67f}) p.fill(0xb8bcc2, p.w * x - 4, 0, 8, p.h);
    p.frame(0xd8dce0, 6, 12);
  });
  tDoor = gAtlas.add(330, 760, [](Paint &p) {  // bronze church doors, panels of little figures under pointed arches
    p.all(0x3a2c1c);
    for (int s = 0; s < 2; s++)
      for (int j = 0; j < 5; j++) {
        float x = 14 + s * 156.f, y = 20 + j * 146.f;
        p.fill(0x57432a, x, y, 146, 134);
        p.fill(0x2c2014, x + 10, y + 10, 126, 114);
        p.disc(0x7a6038, x + 73, y + 82, 15, 18);
        p.poly(0x7a6038, {{x + 44, y + 14}, {x + 102, y + 14}, {x + 88, y + 70}, {x + 58, y + 70}});
        p.line(0x9a7c48, x + 40, y + 58, x + 106, y + 58, 6);
        p.ring(0x9a7c48, x + 73, y + 84, 28, 3);
      }
    p.fill(0x14100a, 162, 0, 6, p.h);
    for (float x : {146.f, 184.f}) p.disc(0xc8a050, x, 330, 7);
  });
  tRelief = gAtlas.add(500, 500, [disc](Paint &p) {  // gilded relief: a bearded mason with compasses in a sunburst
    p.all(0xb8a888);
    for (int i = 0; i < 24; i++) {
      float a = PI * i / 24, b = PI * (i + .5f) / 24;
      p.poly(0xd8b45a, {{250, 60}, {250 + cosf(a) * 600, 60 + sinf(a) * 600}, {250 + cosf(b) * 600, 60 + sinf(b) * 600}}, .8f);
    }
    for (int i = 0; i < 9; i++) disc(p, i & 1 ? 0xf0e6d0 : 0x9ab0b4, 60 + i * 47.f, 70 + 12 * (i % 3), 44);
    disc(p, 0xc89a40, 250, 330, 62, .8f);
    p.poly(0xe8dcc0, {{205, 318}, {295, 318}, {276, 210}, {250, 180}, {224, 210}});
    p.poly(0xb8462a, {{160, 250}, {340, 250}, {300, 110}, {200, 110}});
    disc(p, 0xe0b890, 250, 335, 40, .8f);
    p.line(0xe0b890, 180, 250, 120, 150, 26);
    p.line(0xe0b890, 320, 250, 372, 150, 26);
    p.line(0xf0d070, 250, 190, 150, 70, 8);
    p.line(0xf0d070, 250, 190, 350, 70, 8);
    p.text("WISDOM AND KNOWLEDGE", F_COPPER, 22, 250, 24, 0x5a4a2a, 460);
  });
  tClock = gAtlas.add(500, 500, [disc](Paint &p) {
    disc(p, 0xc8a050, 250, 250, 248);
    disc(p, 0x3a5a78, 250, 250, 226);
    disc(p, 0xf4ecd4, 250, 250, 176);
    static const char *rn[] = {"XII", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI"};
    for (int i = 0; i < 12; i++) {
      float a = PI / 2 - TAU * i / 12;
      p.text(rn[i], F_ROCK, 38, 250 + cosf(a) * 200, 250 + sinf(a) * 200, 0xf4ecd4, 60, 0, 0, 0, a - PI / 2);
    }
    for (int i = 0; i < 60; i++) {
      float a = TAU * i / 60;
      p.line(0x5a4a2a, 250 + cosf(a) * 164, 250 + sinf(a) * 164, 250 + cosf(a) * 172, 250 + sinf(a) * 172, i % 5 ? 2.f : 5.f);
    }
    for (int i = 0; i < 12; i++) {
      float a = TAU * i / 12;
      p.poly(i & 1 ? 0xe8a03a : 0xd8602a, {{250, 250},
                                           {250 + cosf(a - .13f) * 70, 250 + sinf(a - .13f) * 70},
                                           {250 + cosf(a) * 118, 250 + sinf(a) * 118},
                                           {250 + cosf(a + .13f) * 70, 250 + sinf(a + .13f) * 70}});
    }
    p.line(0x1a1a1e, 250, 250, 170, 296, 13);
    p.line(0x1a1a1e, 250, 250, 262, 398, 9);
    disc(p, 0x1a1a1e, 250, 250, 14);
  });
  tRose = gAtlas.add(500, 500, [disc](Paint &p) {
    static const unsigned g[] = {0x2a4aa8, 0x8a1f34, 0x2f6a4a, 0xc8902a, 0x4a2a7a};
    disc(p, 0x4a4742, 250, 250, 249);
    for (int i = 0; i < 24; i++) {
      float a = TAU * i / 24;
      disc(p, g[i % 5], 250 + cosf(a) * 212, 250 + sinf(a) * 212, 24);
    }
    for (int i = 0; i < 12; i++) {
      float a = TAU * i / 12 + .13f;
      vec2 c{250 + cosf(a) * 130, 250 + sinf(a) * 130}, d{cosf(a), sinf(a)}, n{-d.y, d.x};
      p.poly(g[(i * 2) % 5], {c - d * 74, c + n * 25, c + d * 52, c - n * 25});
      disc(p, g[(i + 1) % 5], c.x + d.x * 40, c.y + d.y * 40, 20);
    }
    disc(p, 0xc8902a, 250, 250, 44);
    disc(p, 0x2a4aa8, 250, 250, 32);
    star(p, 0xf0d070, 250, 250, 28, 6);
  });
  tLancet = gAtlas.add(130, 500, [disc](Paint &p) {
    p.all(0x3c3a36);
    static const unsigned g[] = {0x2a4aa8, 0x8a1f34, 0x2f6a4a, 0xc8902a, 0x4a2a7a, 0x2a7a9a};
    Rng r(9);
    for (int j = 0; j < 16; j++)
      for (int i = 0; i < 4; i++) {
        p.fill(g[r.i(6)], 9 + i * 29.f, 8 + j * 30.6f, 25, 26, r.r(.65f, 1));
      }
    p.fill(0x3c3a36, 62, 0, 6, 500);
    for (float y : {120.f, 250.f, 380.f}) disc(p, 0xe0b850, 65, y, 22);
  });
  tMosaic = gAtlas.add(330, 330, [disc](Paint &p) {
    disc(p, 0xd8d4c8, 165, 165, 164);
    for (int k = 0; k < 7; k++)
      for (int i = 0; i < 40; i++) {
        float a = TAU * (i + .5f * (k & 1)) / 40, r = 150 - k * 13.f;
        disc(p, (i + k) % 3 ? 0x5a6468 : 0x2a2e32, 165 + cosf(a) * r, 165 + sinf(a) * r, 5);
      }
    for (int i = 0; i < 16; i++) {
      float a = TAU * i / 16;
      p.line(0x2a2e32, 165 + cosf(a) * 62, 165 + sinf(a) * 62, 165 + cosf(a) * 80, 165 + sinf(a) * 80, 5);
    }
    disc(p, 0xeae6da, 165, 165, 58);
    p.text("DREAM", F_COPPER, 34, 165, 165, 0x2a2e32, 108);
  });
  tRink = gAtlas.add(1010, 470, [](Paint &p) {
    p.all(0xdce8ee);
    Rng r(5);
    for (int i = 0; i < 900; i++) {
      float x = r.r(0, p.w), y = r.r(0, p.h), a = r.r(0, 6.3f), l = r.r(8, 50);
      p.col(rgb(r.chance(.5f) ? 0xffffff : 0xb8ccd8), .5f);
      CGContextSetLineWidth(p.g, 1.4f);
      CGContextMoveToPoint(p.g, x, y);
      CGContextAddQuadCurveToPoint(p.g, x + cosf(a) * l, y + sinf(a) * l, x + cosf(a + .7f) * l * 1.6f, y + sinf(a + .7f) * l * 1.6f);
      CGContextStrokePath(p.g);
    }
    p.ring(0xc03a3a, p.w * .5f, p.h * .5f, 84, 7);
    p.disc(0x2a4a8a, p.w * .5f, p.h * .5f, 70);
    star(p, 0xf4f8fa, p.w * .5f, p.h * .5f, 60, 6, .38f);
    p.frame(0x5a88b0, 12, 6);
  });
  tEntry = gAtlas.add(330, 470, [](Paint &p) {
    p.all(0x4a3a24);
    p.fill(0x8a7040, 10, 10, 310, 450);
    for (int s = 0; s < 2; s++) {
      float x = 22 + s * 146.f;
      p.fill(0x1a1c1e, x, 24, 140, 330);
      p.fill(0x3a4a4c, x + 10, 90, 120, 254);
      p.fill(0x8a7040, x, 74, 140, 12);
      p.fill(0xe0c070, x + (s ? 14 : 112), 150, 12, 120);
      p.line(0x7a9096, x + 30, 120, x + 100, 320, 3);
    }
    for (int i = 0; i < 5; i++) p.ring(0xe0c070, 40 + i * 62.f, 408, 25, 5);
    p.frame(0xc8a050, 5, 8);
  });

  tMarq = gAtlas.add(1300, 140, [](Paint &p) {
    p.all(0x14141a);
    p.frame(0xf0b040, 6, 5);
    banded(p, "MERIDIAN MUSIC HALL", F_FUTURA, 104, 650, 70, 0xff8a3a, 0xffe8b0, 1240, 0);
  });
  tPlaque = gAtlas.add(640, 140, [letters](Paint &p) {
    p.all(0x20211f);
    p.frame(0xb89850, 8, 4);
    letters(p, "MERIDIAN CENTER", F_COPPER, 62, 0xe0c070, 0x0a0a0a);
  });
  tTerm = gAtlas.add(1300, 110, [letters](Paint &p) {
    p.all(0xb8ae98);
    letters(p, "GRAND  TERMINAL", F_COPPER, 100, 0x4a4438, 0xd8d0bc);
  });
  tLyra = gAtlas.add(640, 110, [letters](Paint &p) {
    p.all(0x1a3a34);
    letters(p, "LYRA HOUSE", F_FUTURA, 78, 0xd8e8e0, 0x0a1a18);
  });
  tTrans = gAtlas.add(1300, 170, [](Paint &p) {
    p.text("TRANSGLOBE", F_FUTURA, 168, 720, 85, 0xf4f6f8, 1130);
    p.disc(0x2a6ac8, 82, 85, 78);
    for (int i = -1; i < 2; i++) p.line(0xf4f6f8, 12, 85 + i * 42.f, 152, 85 + i * 42.f, 5);
    for (float r : {30.f, 76.f}) {
      p.col(rgb(0xf4f6f8));
      CGContextSetLineWidth(p.g, 5);
      CGContextStrokeEllipseInRect(p.g, CGRectMake(82 - r, 7, r * 2, 156));
    }
  });
  tMerid = gAtlas.add(640, 170, [](Paint &p) { p.text("MERIDIAN", F_FUTURA, 150, 320, 85, 0xff4a3a, 630); });
  tHotel = gAtlas.add(860, 120, [letters](Paint &p) {
    p.all(0xd8cfba);
    letters(p, "HOTEL  CHATEAU", F_COPPER, 92, 0xa8843a, 0x5a4a2a);
  });
  tConcert = gAtlas.add(860, 120, [letters](Paint &p) {
    p.all(0x9a5c3a);
    letters(p, "THE CONCERT HALL", F_COPPER, 84, 0xf0dcb0, 0x4a2414);
  });
  tLow = gAtlas.add(270, 120, [](Paint &p) {
    p.all(0xf2c21a);
    p.frame(0x17181c, 6, 6);
    p.text("CLEARANCE", F_COND, 34, 135, 88, 0x17181c, 240);
    p.text("16'-6\"", F_COND, 60, 135, 40, 0x17181c, 240);
  });
  tMuseum = gAtlas.add(860, 100, [](Paint &p) {
    p.all(0x17181c);
    p.text("MUSEUM OF NEW ART", F_HELV, 74, 430, 50, 0xf4f4f0, 820);
  });
  tFrieze = gAtlas.add(1100, 100, [](Paint &p) {
    p.all(0xb8b6b0);
    for (int i = 0; i < 11; i++) {
      float x = 50 + i * 100.f;
      p.disc(0x4a4c50, x, 50, 42);
      p.disc(0xb8b6b0, x, 50, 30);
      p.disc(0x4a4c50, x, 50, 24);
      p.disc(0xe8e8ea, x, 50, 12);
      p.fill(0x4a4c50, x + 44, 10, 12, 80);
    }
    p.fill(0x4a4c50, 0, 0, 1100, 7);
    p.fill(0x4a4c50, 0, 93, 1100, 7);
  });
  tCiti = gAtlas.add(700, 110, [letters](Paint &p) {
    p.all(0x2a3034);
    letters(p, "MERCANTILE CENTER", F_HELV, 62, 0xe8ecf0, 0x0a0c0e);
  });
  tMarket = gAtlas.add(620, 110, [](Paint &p) {
    p.all(0x7a1420);
    p.text("THE MARKET", F_ROCK, 70, 310, 55, 0xf4ead0, 590);
  });
  tAwn = gAtlas.add(620, 110, [](Paint &p) {
    p.all(0x7a1a22);
    p.frame(0xe0c070, 6, 4);
    p.text("THE CHATEAU", F_COPPER, 66, 310, 55, 0xf0dca0, 580);
  });
  tZoo = gAtlas.add(620, 130, [](Paint &p) {
    p.all(0x24382c);
    p.frame(0xc8a050, 7, 5);
    p.text("PARK ZOO", F_COPPER, 84, 310, 65, 0xf0dca0, 580);
  });
  tBoat = gAtlas.add(620, 130, [](Paint &p) {
    p.all(0x24382c);
    p.frame(0xf0e8d0, 7, 4);
    p.text("ROW BOATS  $10 / HR", F_ROCK, 56, 310, 65, 0xf0e8d0, 580);
  });
  tSussex = gAtlas.add(760, 130, [](Paint &p) { p.text("SUSSEX HOUSE", F_COND, 128, 380, 65, 0xff3a2a, 750); });
  tStudio = gAtlas.add(620, 100, [](Paint &p) {
    p.all(0x1a2a5a);
    p.text("DAYBREAK", F_FUTURA, 72, 250, 50, 0xffd040, 420);
    p.fill(0xd8301f, 490, 22, 116, 56);
    p.text("LIVE", F_HELV, 40, 548, 50, 0xffffff, 100);
  });
  tVaria = gAtlas.add(620, 100, [](Paint &p) {
    p.all(0x8a1a1a);
    p.frame(0xf0c040, 6, 4);
    p.text("THE SAMOVAR ROOM", F_COPPER, 52, 310, 50, 0xf8e0a0, 580);
  });
  tClosed = gAtlas.add(330, 100, [](Paint &p) {
    p.all(0xf0f0ec);
    p.frame(0x17181c, 5, 4);
    p.text("ROAD CLOSED", F_COND, 58, 165, 50, 0x17181c, 300);
  });
  tTile = gAtlas.add(330, 100, [](Paint &p) {
    p.all(0x2a5a6a);
    for (int i = 0; i < 11; i++)
      for (int j = 0; j < 3; j++) p.disc((i + j) & 1 ? 0xd8a03a : 0xd8d0b8, 15 + i * 30.f, 18 + j * 32.f, 11);
  });
  tBill = gAtlas.add(880, 240, [](Paint &p) {
    p.all(0xf8f2e0);
    p.fill(0xd8301f, 0, 236, 880, 4);
    p.text("THE WINTER SPECTACULAR", F_COND, 84, 440, 178, 0x17181c, 860);
    p.text("60 DANCERS * 1 TRICK SLED * NIGHTLY 8PM", F_COND, 52, 440, 104, 0xb3141b, 860);
    p.text("ADULT 32.50  CHILD 16  STANDING ROOM 9", F_COND, 44, 440, 44, 0x17181c, 860);
  });
  tLobby = gAtlas.add(420, 240, [](Paint &p) {
    p.all(0x24382c);
    p.fill(0xe8e0c8, 14, 14, 392, 212);
    p.poly(0x8aa860, {{30, 30}, {390, 30}, {390, 210}, {30, 210}});
    p.disc(0x6a9ab8, 300, 80, 46, 34);
    for (int i = 0; i < 6; i++) p.line(0xe8dcb0, 40 + i * 60.f, 40, 80 + i * 52.f, 200, 5);
    p.ring(0x5a5a58, 200, 120, 84, 6);
    p.disc(0xd8301f, 120, 60, 8);
    p.text("YOU ARE HERE", F_HELV, 17, 120, 40, 0x17181c);
    p.text("THE PARK", F_COPPER, 34, 210, 208, 0x24382c, 200);
  });
  for (int i = 0; i < 3; i++)
    tPost[i] = gAtlas.add(230, 240, [i, disc](Paint &p) {
      static const unsigned bg[] = {0x1a2a4a, 0x7a1420, 0xe8dcc0};
      p.all(bg[i]);
      unsigned fg = i == 2 ? 0x24201c : 0xf4ead0;
      const char *a[] = {"PIANO", "THE CITY", "CELLO"}, *b[] = {"A. VOSS", "PHILHARMONIA", "SUITES 1-6"};
      if (i != 1)
        for (int j = 0; j < 9; j++) p.fill(j % 2 ? fg : 0xc8a050, 25 + j * 20.f, 120, 17, 40 + 25 * sinf(j * 1.3f));
      else
        for (int j = 0; j < 4; j++) disc(p, 0xe0b850, 40 + j * 50.f, 140, 20 + j * 4);
      p.text(a[i], F_COPPER, 40, 115, 78, fg, 200);
      p.text(b[i], F_HELV, 22, 115, 40, fg, 200);
    });
  for (int i = 0; i < 12; i++)
    tFlags[i] = gAtlas.add(156, 96, [i, disc](Paint &p) {
      static const unsigned c[12][3] = {{0x2a4aa8, 0xf4f4f0, 0xd8301f}, {0x1a7a3c, 0xf4f4f0, 0xf08a2a}, {0x17181c, 0xd8301f, 0xf2c21a},
                                        {0xf2c21a, 0x2a6ac8, 0xd8301f}, {0xd8301f, 0xf4f4f0, 0xd8301f}, {0x2a8ac8, 0xf4f4f0, 0x2a8ac8},
                                        {0x1a7a3c, 0xf2c21a, 0xd8301f}, {0xf4f4f0, 0x2a4aa8, 0xf4f4f0}, {0xd8301f, 0xf2c21a, 0xd8301f},
                                        {0x1a3a7a, 0xf2c21a, 0x1a3a7a}, {0x2a9a8a, 0xf4f4f0, 0xb3141b}, {0x6a1a3a, 0xf4f4f0, 0x6a1a3a}};
      for (int j = 0; j < 3; j++) {
        if (i % 3 == 0)
          p.fill(c[i][j], j * 52.f, 0, 52, 96);
        else
          p.fill(c[i][2 - j], 0, j * 32.f, 156, 32);
      }
      if (i % 4 == 1) disc(p, c[i][0], 78, 48, 20);
      if (i % 4 == 3) star(p, c[i][1] == 0xf4f4f0 ? 0xd8301f : 0xf4f4f0, 78, 48, 22);
    });
}

// ---- shared bits of plaza furniture -----------------------------------------
void Kit::East::hoop(vec3 c, vec3 u, vec3 v, float R, float r, int seg) {
  vec3 w = norm(cross(u, v));
  patch(m, nr ? seg : seg / 3, nr ? 6 : 3, [&](float a, float b) {
    float t = TAU * a, s = TAU * b;
    vec3 d = u * cosf(t) + v * sinf(t);
    return c + d * (R + r * cosf(s)) + w * (r * sinf(s));
  });
}

void Kit::East::umbrella(vec3 p, unsigned c, float r) {
  if (!nr) return;
  m.st = S(0xd8d4c8, M_METAL, .4f, 0, .5f);
  m.cyl(p, p + vec3{0, 2.5f, 0}, .03f, .03f, 6, false);
  for (int i = 0; i < 8; i++) {
    float a = TAU * i / 8, b = TAU * (i + 1) / 8;
    vec3 A = p + vec3{cosf(a) * r, 2.05f, sinf(a) * r}, B = p + vec3{cosf(b) * r, 2.05f, sinf(b) * r}, t = p + vec3{0, 2.55f, 0};
    m.st = S(i & 1 ? 0xeee8d8 : c, M_CLOTH, .9f);
    vec3 n = norm(cross(B - A, t - A));
    uint32_t k0 = m.vert(A, n, {0, 0});
    m.vert(B, n, {1, 0});
    m.vert(t, n, {.5f, 1});
    m.tri(k0, k0 + 1, k0 + 2);
    m.quad(A - vec3{0, .18f, 0}, B - vec3{0, .18f, 0}, B, A);
  }
  m.st = S(0xe8e4d8, M_PLAIN, .4f);
  m.cyl(p + vec3{0, .72f, 0}, p + vec3{0, .76f, 0}, .5f, .5f, 14);
  k.solid(SOL_CYL, p, {.45f, 0, .45f}, 0, p.y, p.y + .76f, p.y + .76f, SF_METAL, true);
  for (int i = 0; i < 3; i++) {
    float a = i * 2.1f + p.x;
    vec3 q = p + vec3{cosf(a) * .85f, 0, sinf(a) * .85f};
    m.st = iron();
    m.box(q + vec3{0, .45f, 0}, {.2f, .02f, .2f});
    m.box(q + vec3{cosf(a) * .19f, .68f, sinf(a) * .19f}, {.03f, .22f, .16f});
    for (float e : {-.17f, .17f})
      for (float g : {-.17f, .17f}) m.box(q + vec3{e, .22f, g}, {.012f, .22f, .012f}, 12);
  }
}

void Kit::East::railings(vec3 a, vec3 b, float h, Finish f, bool solid) {  // iron fence of spear-headed bars
  vec3 d = b - a;
  float L = len(d);
  d = d / L;
  vec3 s{-d.z, 0, d.x};
  m.st = f;
  vec3 u{0, 1, 0};
  for (float y : {.12f, h - .18f}) {
    vec3 p = a + u * y, q = b + u * y;
    m.quad(p, q, q + u * .05f, p + u * .05f);
  }
  if (!nr) {
    m.st = S(f.col, M_FENCE);
    m.quadUV(a, b, b + u * h, a + u * h, {0, 0, L, h});
    return;
  }
  int n = (int)(L / .17f);
  for (int i = 0; i <= n; i++) {
    vec3 p = a + d * (L * i / n), e = d * .011f, g = s * .011f;
    m.quad(p - e, p + e, p + e + u * h, p - e + u * h);
    m.quad(p - g, p + g, p + g + u * h, p - g + u * h);
  }
  for (int i = 0; i <= (int)(L / 3); i++) {
    vec3 p = a + d * std::min(L, i * 3.f);
    m.box(p + u * (h * .53f), {.035f, h * .53f, .035f}, 4);
    m.ball(p + u * (h * 1.08f), {.06f, .07f, .06f}, 6, 4);
  }
  if (solid) k.solid(SOL_BOX, (a + b) * .5f, {L * .5f, 0, .06f}, atan2f(d.z, d.x), a.y - .1f, a.y + h, a.y + h, SF_METAL, true);
}
