// GRIDLOCK '02 - facades, shops and the tenements of the old block

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

#include "platform/paint.h"
#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "render/paint.h"
#include "map/layout.h"
#include "world/solids.h"
#include "world/kit.h"
#include "world/street/prop_meshes.h"

// ---- buildings --------------------------------------------------------------
const std::vector<Shop> &Kit::shops() {
  static const std::vector<Shop> s = {{"LUCKY 7 DELI", "BEER * COLD CUTS * LOTTO * ATM", 0xf2c21a, 0xb3141b, 0x0d5c36, F_COND, 1, "OPEN 24 HRS", 0xff4a4a},
                                      {"NEEDLE DROP RECORDS", "VINYL  CD  TAPES  MIXES", 0x1c1c22, 0xf5a21c, 0xd8301f, F_FUTURA, 0, "VINYL", 0x40e0ff},
                                      {"GOLDEN STAR PIZZA", "SLICES * CALZONES * HOT HEROS", 0xc21d1d, 0xffffff, 0x1a7a3c, F_BRUSH, 2, "PIZZA", 0xff5030},
                                      {"CYBER LOUNGE", "INTERNET CAFE  $2/HR  FAX", 0x101a3a, 0x58f0d0, 0x7a50e0, F_FUTURA, 0, "INTERNET", 0x60ff90},
                                      {"REWIND VIDEO", "DVD & VHS RENTALS", 0x2a2a86, 0xffe04a, 0xe22a4a, F_IMPACT, 0, "VIDEO", 0xff50c0},
                                      {"DOWNTOWN BOARDS", "SKATE SHOP * DECKS * KICKS", 0x141414, 0xf2f2ee, 0xe8481f, F_IMPACT, 0, "SKATE", 0xffd040},
                                      {"BEEPER KING", "PAGERS * CELL * PHONE CARDS", 0xe8481f, 0xffffff, 0x1f3f9a, F_COND, 0, "CELL", 0x50b0ff},
                                      {"SUNSHINE LAUNDROMAT", "WASH & FOLD * DROP OFF", 0x2f8fd0, 0xffffff, 0xf7e27a, F_ROCK, 1, "WASH", 0x80e0ff},
                                      {"JADE GARDEN", "CHINESE TAKE OUT  WE DELIVER", 0x0d6b3a, 0xffe04a, 0xb3141b, F_COPPER, 2, "OPEN", 0xff3030},
                                      {"1 HOUR PHOTO", "FILM * PASSPORT * CAMERAS", 0xf5d020, 0x1a1a1a, 0xd8301f, F_HELV, 0, "PHOTO", 0xffffff},
                                      {"FULTON HARDWARE", "KEYS * PAINT * PLUMBING", 0x8c2a1c, 0xf4ead0, 0x2a2a2a, F_ROCK, 1, "KEYS", 0xffb030},
                                      {"99c DREAMS", "TOYS * PARTY * HOUSEWARES", 0xe5186f, 0xffffff, 0xffe04a, F_FUTURA, 1, "SALE", 0xff60a0},
                                      {"FADE KINGS", "BARBER SHOP", 0xf4f0e4, 0x1c2c6a, 0xc21d1d, F_COPPER, 0, "CUTS", 0x60a0ff},
                                      {"CHECKS CASHED", "MONEY ORDERS * BILLS PAID", 0x1a7a3c, 0xffffff, 0xf5c518, F_COND, 0, "$ $ $", 0x60ff70},
                                      {"ORCHARD LIQUORS", "WINE * SPIRITS * COLD BEER", 0x4a1020, 0xf7e27a, 0x1c1c1c, F_COPPER, 0, "LIQUOR", 0xff4060},
                                      {"TWIN DONUT", "COFFEE * DONUTS * EGG ON A ROLL", 0xf4f0e4, 0xd8306a, 0xf28a30, F_ROCK, 1, "DONUTS", 0xff80c0},
                                      {"KICKS & CAPS", "SNEAKERS * FITTEDS * JERSEYS", 0x101014, 0x40d8f0, 0xd8301f, F_IMPACT, 0, "KICKS", 0x60f0ff},
                                      {"ELDRIDGE PAWN", "GOLD * GUITARS * WE BUY", 0xf5c518, 0x111111, 0x8a1a1a, F_COND, 0, "GOLD", 0xffd040},
                                      {"LUCKY NAILS", "MANICURE * PEDICURE * WAXING", 0xf7b8d0, 0x8a1a5a, 0xb0407a, F_BRUSH, 1, "NAILS", 0xff70d0},
                                      {"BOROUGH COMICS", "BACK ISSUES * CARDS * GAMES", 0x1f3f9a, 0xffe04a, 0xd8301f, F_IMPACT, 0, "COMICS", 0x60c0ff},
                                      {"INK & STEEL", "TATTOO * PIERCING * WALK-INS", 0x141414, 0xd8301f, 0x6a6a6a, F_COPPER, 0, "TATTOO", 0xff3030},
                                      {"LA FLOR BAKERY", "PAN DULCE * CAKES * CAFE", 0xe8862a, 0xfff6e0, 0x7a2a1a, F_BRUSH, 2, "PAN", 0xffb040},
                                      {"DELANCEY FABRICS", "SILK * TRIM * BY THE YARD", 0x2a4a3a, 0xf4ead0, 0xb8862a, F_ROCK, 1, "FABRIC", 0x80ffb0}};
  return s;
}

void Kit::shops_(Sheet &A) {
  tShop.clear();
  tNeon.clear();
  for (auto &s : shops())
    tShop.push_back(A.add(672, 87, [&](Paint &p) {
      CGContextScaleCTM(p.g, .84f, .84f);
      p.w = 800;
      p.h = 104;
      p.all(s.bg);
      p.fill(s.trim, 0, 0, 800, 7);
      p.fill(s.trim, 0, 97, 800, 7);
      p.text(s.name, s.font, 83, 400, 61, s.fg, 752, 0, s.trim, 4);
      p.text(s.sub, F_HELV, 22, 400, 20, s.fg, 720);
    }));
  for (auto &s : shops())
    tNeon.push_back(A.add(260, 100, [&](Paint &p) {
      p.text(s.neon, F_MARK, 74, 130, 50, s.neonCol, 236, 0, 0x141414, 14);
      p.text(s.neon, F_MARK, 74, 130, 50, s.neonCol, 236);
    }));
}

// What each shop puts in its window: goods on a shelf, painted once and hung just inside the glass.
void Kit::paintWindows(Sheet &A) {
  for (int k = 0; k < WIN_N; k++)
    tWin[k] = A.add(400, 166, [&](Paint &p) {  // drawn on a 480 x 200 canvas
      CGContextScaleCTM(p.g, 400 / 480.f, .83f);
      p.w = 480;
      p.h = 200;
      Rng r(k * 13 + 3);
      unsigned hot[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0x1a7a3c, 0xe5186f, 0xf28a30, 0x7a50e0, 0xf4f0e4};
      auto H = [&] { return hot[r.i(8)]; };
      const unsigned K = 0x17151a;
      auto shelf = [&](unsigned c, float y = 0) {
        p.fill(c, 0, y, 480, 12);
        p.fill(0x00, 0, y, 480, 3, .4f);
      };
      auto crate = [&](float x, float y, float w, float h, unsigned c) {
        p.fill(c, x, y, w, h);
        p.fill(0x0, x, y, w, 4, .35f);
        p.fill(0xffffff, x, y + h - 3, w, 3, .3f);
      };
      auto word = [&](const char *t, const char *f, float s, float x, float y, unsigned c, float mw) { p.text(t, f, s, x, y, c, mw, 0, K, 7); };
      switch (k) {
        case 0:
          shelf(0x6a4a2c);
          for (int i = 0; i < 12; i++)
            for (int j = 0; j < 3 - i % 3; j++) {
              crate(8 + i * 26.f, 12 + j * 34.f, 22, 32, H());
              p.fill(0xf4f0e4, 8 + i * 26.f, 22 + j * 34.f, 22, 9);
            }
          p.disc(0xd8a860, 400, 46, 64, 26);
          p.fill(0x7ab040, 340, 44, 120, 9);
          p.fill(0xd84a3a, 344, 36, 112, 9);
          p.disc(0xc89850, 400, 28, 62, 14);
          word("HEROS $4.50", F_MARK, 40, 380, 112, 0xf7e04a, 180);
          break;
        case 1:
          shelf(0x2a2a30);
          for (int i = 0; i < 6; i++) {
            float x = 12 + i * 78.f;
            unsigned c = H();
            p.disc(K, x + 48, 58, 34);
            p.disc(H(), x + 48, 58, 11);
            crate(x, 12, 62, 74, c);
            p.disc(0xf4f0e4, x + 31, 52, 19);
            p.fill(K, x + 8, 18, 46, 7);
          }
          for (int i = 0; i < 5; i++) {
            p.disc(K, 60 + i * 90.f, 146, 36);
            p.ring(0x4a4a52, 60 + i * 90.f, 146, 26, 2);
            p.disc(H(), 60 + i * 90.f, 146, 12);
          }
          break;
        case 2:
          shelf(0xd8d8d8);
          for (int i = 0; i < 4; i++) {
            float x = 62 + i * 118.f, y = 34 + (i % 2) * 48;
            p.fill(0xb8bcc0, x - 6, 12, 12, y - 20);
            p.disc(0xb0803c, x, y, 54, 15);
            p.disc(0xf0c050, x, y + 3, 47, 11);
            for (int j = 0; j < 7; j++) p.disc(0xb83020, x + r.r(-36, 36), y + 3 + r.r(-6, 6), 6, 3);
          }
          word("$1.50 A SLICE", F_IMPACT, 50, 240, 158, 0xffe04a, 420);
          break;
        case 3:
          shelf(0x3a3a44);
          for (int i = 0; i < 5; i++) {
            float x = 10 + i * 94.f;
            crate(x, 30, 78, 66, 0xd8d0b8);
            p.fill(0x143a6a, x + 8, 42, 62, 46);
            p.fill(0x7ad0f0, x + 12, 70, 40, 5);
            p.fill(0x7ad0f0, x + 12, 58, 52, 4);
            p.fill(0xc8c0a8, x + 14, 12, 50, 18);
          }
          word("56K = OLD NEWS   DSL HERE", F_COND, 40, 240, 148, 0x60ff90, 450);
          break;
        case 4:
          shelf(0x26264a);
          for (int i = 0; i < 15; i++) {
            crate(8 + i * 31.f, 12, 27, 48, H());
            p.fill(0xf4f0e4, 12 + i * 31.f, 22, 19, 9);
          }
          for (int i = 0; i < 6; i++) {
            unsigned c = H();
            crate(14 + i * 78.f, 72, 60, 88, c);
            star(p, 0xffe9a8, 44 + i * 78.f, 124, 20, 5 + i % 3);
            p.fill(K, 20 + i * 78.f, 82, 48, 12);
          }
          word("NEW RELEASES", F_IMPACT, 34, 240, 180, 0xffe04a, 440);
          break;
        case 5:
          shelf(0x4a3a2c);
          for (int i = 0; i < 11; i++) {
            float x = 26 + i * 28.f;
            unsigned c = H();
            p.disc(c, x, 176, 11);
            p.disc(c, x, 84, 11);
            p.fill(c, x - 11, 84, 22, 92);
            p.fill(H(), x - 11, 114, 22, 26);
            star(p, K, x, 152, 7);
            for (float y : {96.f, 164.f}) p.disc(0xe8e4dc, x, y, 2);
          }
          for (int i = 0; i < 4; i++) {
            float x = 340 + (i % 2) * 70.f, y = 12 + (i / 2) * 56.f;
            unsigned c = H();
            p.poly(c, {{x, y}, {x + 58, y}, {x + 56, y + 14}, {x + 30, y + 20}, {x + 18, y + 34}, {x, y + 32}});
            p.fill(0xf4f0e4, x, y, 58, 6);
          }
          for (int i = 0; i < 9; i++) p.disc(i & 1 ? 0xf4f0e4 : 0xf5c518, 24 + i * 32.f, 40, 12);
          for (int i = 0; i < 9; i++) p.disc(K, 24 + i * 32.f, 40, 4);
          word("DECKS $45", F_MARK, 38, 408, 152, 0xffd040, 134);
          break;
        case 6:
          shelf(0x1f3f9a);
          for (int i = 0; i < 11; i++) {
            float x = 12 + i * 42.f;
            crate(x, 14, 24, 56, i & 1 ? 0x2a2c34 : 0xa8b0b8);
            p.fill(0x9ad0a0, x + 4, 44, 16, 18);
            for (int j = 0; j < 9; j++) p.fill(0xf4f0e4, x + 4 + (j % 3) * 6, 20 + (j / 3) * 7.f, 4, 4);
            p.line(K, x + 20, 70, x + 20, 84, 4);
          }
          for (int i = 0; i < 7; i++) {
            crate(16 + i * 66.f, 100, 46, 28, 0x24262c);
            p.fill(0xa8c890, 22 + i * 66.f, 112, 26, 11);
          }
          word("FREE BEEPER W/ PLAN", F_IMPACT, 42, 240, 164, 0xffffff, 440);
          break;
        case 7:
          for (int i = 0; i < 6; i++) {
            float x = 4 + i * 79.f;
            crate(x, 0, 74, 104, 0xe8ecee);
            p.disc(0x9aa4aa, x + 37, 46, 30);
            p.disc(0x3a5a70, x + 37, 46, 23);
            p.disc(H(), x + 31, 38, 12, 8);
            p.disc(H(), x + 44, 42, 9, 7);
            p.fill(0x6a747a, x + 8, 88, 58, 9);
          }
          word("WASH $1.25   DRY 25c", F_ROCK, 38, 240, 150, 0xffffff, 440);
          break;
        case 8:
          p.fill(0x9aa0a4, 0, 184, 480, 6);
          for (int i = 0; i < 7; i++) {
            float x = 32 + i * 40.f;
            p.line(0x9aa0a4, x, 186, x, 160, 3);
            p.disc(0x9a4a1c, x, 124, 15, 34);
            p.disc(0xb8602a, x - 4, 130, 7, 24);
            p.line(0x8a3e18, x, 160, x + 3, 148, 7);
          }
          shelf(0xb3141b);
          for (int i = 0; i < 6; i++) {
            float x = 12 + i * 48.f;
            p.poly(0xf4f0e4, {{x + 5, 12}, {x + 35, 12}, {x + 40, 48}, {x, 48}});
            p.fill(0xb3141b, x + 12, 22, 16, 14);
          }
          p.disc(0xf4f0e4, 400, 52, 34, 40);
          p.disc(0xf4f0e4, 400, 104, 32, 27);
          p.poly(0xf4f0e4, {{372, 112}, {374, 142}, {394, 126}});
          p.poly(0xf4f0e4, {{428, 112}, {426, 142}, {406, 126}});
          p.disc(K, 389, 106, 4);
          p.disc(K, 411, 106, 4);
          p.fill(0xb3141b, 372, 78, 56, 7);
          p.disc(0xf5c518, 400, 72, 9);
          p.disc(0xf4f0e4, 438, 122, 11, 24);
          break;
        case 9:
          shelf(0x2a2a2a);
          for (int i = 0; i < 9; i++) {
            crate(10 + i * 34.f, 12, 28, 34, i & 1 ? 0xf5c518 : 0x1a7a3c);
            p.fill(0xd8301f, 10 + i * 34.f, 24, 28, 9);
          }
          for (int i = 0; i < 5; i++) {
            crate(12 + i * 62.f, 60, 52, 66, 0x5a3a22);
            p.fill(0x9ac8e0, 18 + i * 62.f, 66, 40, 54);
            p.disc(0xe0b088, 38 + i * 62.f, 98, 11);
            p.fill(H(), 26 + i * 62.f, 66, 24, 20);
          }
          crate(340, 20, 124, 76, 0x24262a);
          p.disc(0x8a9096, 402, 56, 32);
          p.disc(0x18283a, 402, 56, 23);
          p.disc(0x6a90b0, 394, 64, 7);
          p.fill(0x24262a, 372, 96, 50, 16);
          word("2 FOR 1 PRINTS", F_HELV, 38, 240, 160, 0xffffff, 440);
          break;
        case 10:
          shelf(0x5a3a24);
          for (int i = 0; i < 7; i++) {
            float x = 10 + i * 40.f;
            crate(x, 12, 34, 38, 0xc8ccd0);
            p.fill(H(), x, 20, 34, 20);
          }
          for (int i = 0; i < 6; i++) {
            float x = 16 + i * 40.f;
            crate(x, 52, 34, 34, 0xc8ccd0);
            p.fill(H(), x, 58, 34, 18);
          }
          p.line(0xb07838, 330, 20, 330, 130, 9);
          p.fill(0x6a7076, 306, 126, 50, 18);
          p.poly(0xb8bcc0, {{370, 24}, {470, 60}, {470, 78}, {370, 78}});
          p.fill(0x8a5a2a, 440, 78, 34, 40);
          p.line(0xd8301f, 390, 110, 420, 176, 9);
          p.disc(0x8a9096, 424, 182, 13);
          word("KEYS MADE", F_ROCK, 40, 150, 142, 0xffb030, 270);
          break;
        case 11:
          shelf(0xffe04a);
          for (int i = 0; i < 9; i++) {
            unsigned c = H();
            if (i % 3 == 0) {
              p.disc(c, 30 + i * 52.f, 40, 28);
              p.fill(0xffffff, 4 + i * 52.f, 36, 52, 8);
            } else if (i % 3 == 1) {
              crate(6 + i * 52.f, 12, 44, 58, c);
              star(p, 0xffffff, 28 + i * 52.f, 42, 17);
            } else {
              p.disc(c, 28 + i * 52.f, 32, 19, 21);
              p.disc(c, 28 + i * 52.f, 66, 15);
              p.disc(c, 16 + i * 52.f, 79, 6);
              p.disc(c, 40 + i * 52.f, 79, 6);
            }
          }
          for (int i = 0; i < 10; i++) {
            float x = 26 + i * 47.f, y = 142 + 20 * sinf(i * 2.1f);
            p.line(0xf4f0e4, x, y - 20, x + 3, y - 52, 1.5f);
            p.disc(H(), x, y, 17, 21);
          }
          break;
        case 12:
          for (float x : {24.f, 456.f}) {
            p.fill(0xf4f0e4, x - 14, 10, 28, 150);
            CGContextSaveGState(p.g);
            CGContextClipToRect(p.g, CGRectMake(x - 14, 10, 28, 150));
            for (int i = -2; i < 9; i++) {
              p.line(i & 1 ? 0xc21d1d : 0x1f3f9a, x - 20, i * 22.f, x + 20, i * 22.f + 28, 8);
            }
            CGContextRestoreGState(p.g);
            p.disc(0xc8ccd0, x, 164, 17, 11);
            p.disc(0xc8ccd0, x, 8, 17, 8);
          }
          for (int i = 0; i < 5; i++) {
            float x = 90 + i * 74.f;
            crate(x - 28, 76, 56, 72, 0xe8d8b8);
            p.disc(0x8a5a3a, x, 104, 15, 20);
            p.disc(K, x, 122, 17, 11);
            if (i & 1) p.fill(K, x - 17, 112, 34, 8);
          }
          word("FADES $8   SHAPE UP $5", F_COND, 42, 240, 38, 0xffffff, 370);
          break;
        case 13:
          p.fill(0x1a7a3c, 0, 0, 480, 200);
          p.frame(0xf5c518, 8, 6);
          p.text("CHECKS CASHED", F_IMPACT, 60, 240, 150, 0xffffff, 430);
          p.text("1.4%  OPEN LATE", F_IMPACT, 48, 240, 94, 0xf5c518, 430);
          p.text("LOTTO * BUS PASS * PHONE CARDS", F_COND, 30, 240, 40, 0xffffff, 430);
          break;
        case 14:
          shelf(0x3a2418);
          shelf(0x3a2418, 100);
          for (int j = 0; j < 2; j++)
            for (int i = 0; i < 17; i++) {
              float x = 14 + i * 28.f, y = 12 + j * 100.f, h = r.r(38, 52);
              unsigned c[] = {0x2a5a2c, 0x7a3a14, 0xb8c8c0, 0x4a1018, 0xc88a2a};
              unsigned q = c[r.i(5)];
              p.fill(q, x - 9, y, 18, h);
              p.poly(q, {{x - 9, y + h}, {x + 9, y + h}, {x + 4, y + h + 11}, {x - 4, y + h + 11}});
              p.fill(q, x - 4, y + h + 9, 8, 18);
              p.fill(H(), x - 4, y + h + 24, 8, 6);
              p.fill(0xf0e6cc, x - 9, y + 12, 18, 16);
            }
          break;
        case 15:
          for (int j = 0; j < 2; j++) {
            shelf(0xc8ccd0, j * 84.f);
            for (int i = 0; i < 8; i++) {
              float x = 34 + i * 59.f, y = 30 + j * 84.f;
              unsigned c[] = {0xf28ab0, 0x6a3a1c, 0xf4e8c8, 0xe0a050};
              p.disc(0xf4f0e4, x, y - 14, 28, 6);
              if ((i + j) % 4 == 3) {
                p.disc(0xf4e8d8, x, y + 4, 25, 20);
                p.disc(0xd8306a, x, y + 26, 6);
              } else {
                p.disc(0xc88a44, x, y, 24, 17);
                p.disc(c[(i + j) % 4], x, y + 3, 23, 14);
                p.disc(0x5a3a20, x, y + 3, 7, 4);
                for (int q = 0; q < 6; q++) p.fill(H(), x + r.r(-18, 16), y + 3 + r.r(-8, 9), 4, 2);
              }
            }
          }
          word("HOT COFFEE 60c", F_ROCK, 38, 240, 180, 0xffffff, 420);
          break;
        case 16:
          for (int j = 0; j < 3; j++) {
            shelf(0x2a2a34, j * 62.f);
            for (int i = 0; i < 7; i++) {
              float x = 8 + i * 68.f, y = 12 + j * 62.f;
              unsigned c = H();
              if (j == 2) {
                p.disc(c, x + 26, y + 14, 23, 20);
                p.fill(c, x + 28, y + 6, 32, 6);
                p.fill(0xffffff, x + 20, y + 14, 12, 9);
              } else {
                p.poly(c, {{x, y}, {x + 58, y}, {x + 56, y + 14}, {x + 32, y + 20}, {x + 18, y + 34}, {x, y + 32}});
                p.fill(0xf4f0e4, x, y, 58, 7);
                p.line(0xffffff, x + 14, y + 12, x + 40, y + 16, 4);
              }
            }
          }
          break;
        case 17:
          shelf(0x7a1a1a);
          for (int i = 0; i < 4; i++) {
            float x = 50 + i * 66.f;
            unsigned c = H();
            p.disc(c, x, 48, 27, 23);
            p.disc(c, x, 84, 20, 18);
            p.disc(K, x, 62, 8);
            p.fill(0x7a4a24, x - 4, 84, 8, 80);
            p.fill(0x3a2412, x - 8, 160, 16, 24);
          }
          for (int i = 0; i < 9; i++) {
            p.ring(0xf5c518, 332 + (i % 3) * 52.f, 34 + (i / 3) * 36.f, 11, 5);
          }
          word("WE BUY GOLD", F_IMPACT, 40, 392, 166, 0xf5c518, 160);
          break;
        case 18:
          shelf(0xf7b8d0);
          for (int i = 0; i < 15; i++) {
            float x = 18 + i * 32.f;
            unsigned c = i % 3 == 0 ? 0xd8306a : i % 3 == 1 ? 0xb3141b : 0xe07ad0;
            p.fill(c, x - 9, 12, 18, 24);
            p.fill(K, x - 5, 36, 10, 26);
          }
          p.disc(0xe8b890, 240, 96, 60, 24);
          for (int i = 0; i < 4; i++) {
            p.line(0xe8b890, 280, 88 + i * 11.f, 366, 84 + i * 17.f, 13);
            p.disc(0xd8306a, 370, 84 + i * 17.f, 12, 6);
          }
          p.fill(0xe8b890, 60, 82, 140, 30);
          word("MANI PEDI $17", F_BRUSH, 52, 170, 164, 0xffffff, 300);
          break;
        case 19:
          for (int j = 0; j < 2; j++) {
            shelf(0x26264a, j * 98.f);
            for (int i = 0; i < 8; i++) {
              float x = 8 + i * 59.f, y = 12 + j * 98.f;
              crate(x, y, 50, 74, H());
              star(p, 0xffe04a, x + 25, y + 32, 22, 8, .6f);
              p.fill(0xf4f0e4, x + 3, y + 58, 44, 12);
              p.fill(0xd8301f, x + 7, y + 61, 36, 6);
              p.disc(K, x + 25, y + 32, 9, 12);
            }
          }
          break;
        case 20:
          for (int i = 0; i < 6; i++) {
            float x = 8 + i * 79.f;
            crate(x, 24 + (i & 1) * 14.f, 70, 140, 0xf4ead0);
            float cx = x + 35, cy = 124 + (i & 1) * 14.f;
            unsigned red = 0xc21d1d, ink = 0x1f3a5a;
            if (i % 3 == 0) {
              p.disc(red, cx - 11, cy, 14);
              p.disc(red, cx + 11, cy, 14);
              p.poly(red, {{cx - 24, cy - 4}, {cx + 24, cy - 4}, {cx, cy - 34}});
              p.fill(0xf5c518, cx - 30, cy - 16, 60, 11);
              p.text("MOM", F_ROCK, 11, cx, cy - 10, K, 50);
            } else if (i % 3 == 1) {
              p.disc(0xf4f0e4, cx, cy - 6, 25, 24);
              p.ring(K, cx, cy - 6, 25, 3);
              p.disc(K, cx - 9, cy - 4, 7);
              p.disc(K, cx + 9, cy - 4, 7);
              p.fill(K, cx - 14, cy - 30, 28, 5);
              p.fill(0xf4f0e4, cx - 13, cy - 36, 26, 10);
            } else {
              p.poly(ink, {{cx - 6, cy + 24}, {cx + 6, cy + 24}, {cx, cy - 40}});
              p.fill(0xf5c518, cx - 18, cy + 18, 36, 7);
              p.fill(red, cx - 5, cy + 24, 10, 16);
            }
            star(p, ink, cx - 16, cy - 64, 11);
            star(p, red, cx + 16, cy - 64, 11, 4, .3f);
          }
          word("WALK-INS WELCOME", F_COPPER, 24, 240, 186, 0xff3030, 440);
          break;
        default:
          shelf(0x6a4a2c);
          for (int i = 0; i < 12; i++) {
            float x = 10 + i * 39.f, h = r.r(110, 170);
            unsigned c = H();
            p.fill(c, x, 12, 32, h);
            p.disc(c, x + 16, 12 + h, 16, 7);
            p.disc(0xe8d8b8, x + 16, 12 + h, 6, 3);
            for (int q = 0; q < 5; q++)
              if (i % 3 == 0)
                p.fill(0xffffff, x, 24 + q * 22.f, 32, 5, .5f);
              else if (i % 3 == 1)
                p.disc(0xffffff, x + 16, 28 + q * 22.f, 5, 5, .6f);
          }
          break;
      }
    });
}

MB Kit::facade(vec3 o, vec3 r, vec3 n) {
  MB m = mb();
  m.X.m[0] = r.x;
  m.X.m[1] = r.y;
  m.X.m[2] = r.z;
  m.X.m[4] = 0;
  m.X.m[5] = 1;
  m.X.m[6] = 0;
  m.X.m[8] = n.x;
  m.X.m[9] = n.y;
  m.X.m[10] = n.z;
  m.X.m[12] = o.x;
  m.X.m[13] = o.y;
  m.X.m[14] = o.z;
  return m;
}

void Kit::windowAt(MB &m, float x, float y, float w, float h, int kind, unsigned trim, int bay, float floorY, Rng &r,
                   int hash) {  // recess, sash, sill, lintel, glass
  const float dp = .2f;
  float x1 = x + w, y1 = y + h;
  Finish wall = m.st;
  m.quad({x, y, 0}, {x, y, -dp}, {x, y1, -dp}, {x, y1, 0});
  m.quad({x1, y, -dp}, {x1, y, 0}, {x1, y1, 0}, {x1, y1, -dp});
  m.quad({x, y1, -dp}, {x1, y1, -dp}, {x1, y1, 0}, {x, y1, 0});
  m.st = S(trim, M_STONE, .8f, 0, 1);
  m.bbox({x - .08f, y - .1f, -dp}, {x1 + .08f, y, .09f}, 16);
  if (kind == 0) {
    m.bbox({x - .12f, y1, -.02f}, {x1 + .12f, y1 + .22f, .05f}, 16);
    if (hash & 1) m.bbox({x + w * .5f - .1f, y1 - .02f, 0}, {x + w * .5f + .1f, y1 + .28f, .09f}, 16);
  } else if (kind == 2) {
    m.bbox({x - .12f, y1, -.02f}, {x1 + .12f, y1 + .14f, .10f}, 16);
    for (float s : {x - .12f, x1}) m.bbox({s, y, -.02f}, {s + .12f, y1, .05f}, 16);
  }
  Finish fr = S(kind == 3 ? 0x2c3230 : kind == 1 ? 0x3a4440 : 0xd8d2c4, M_PLAIN, .5f);
  m.st = fr;
  float t = .045f, z = -dp + .05f;
  m.bbox({x, y, -dp}, {x + t, y1, z}, 29);
  m.bbox({x1 - t, y, -dp}, {x1, y1, z}, 30);
  m.bbox({x, y1 - t, -dp}, {x1, y1, z}, 27);
  m.bbox({x, y, -dp}, {x1, y + t, z}, 23);
  if (kind == 3) {
    for (int i = 1; i < 4; i++) m.bbox({x + w * i / 4 - .015f, y, -dp}, {x + w * i / 4 + .015f, y1, z - .01f}, 28);
    for (int i = 1; i < 4; i++) m.bbox({x, y + h * i / 4 - .015f, -dp}, {x1, y + h * i / 4 + .015f, z - .01f}, 19);
  } else
    m.bbox({x, y + h * .5f - .025f, -dp}, {x1, y + h * .5f + .025f, z + .015f}, 19);
  m.st = S(0xffffff, M_WINDOW, .1f);
  float u0 = bay * 3.1f + (3.1f - w) * .5f + hash * 31.f;
  m.quadUV({x, y, -dp + .02f}, {x1, y, -dp + .02f}, {x1, y1, -dp + .02f}, {x, y1, -dp + .02f}, {u0, y - floorY, u0 + w, y1 - floorY});
  float q = r.f(), cx = x + w * .5f;
  if (kind != 1 && q < .17f)
    acUnit(m, cx, y, -dp);
  else if (kind == 0 && q < .24f) {
    m.st = S(0x7a4a2c, M_WOOD, .8f);
    m.bbox({x - .02f, y, .02f}, {x1 + .02f, y + .2f, .24f}, 16);
    foliage(m, {cx, y + .3f, .14f}, {w * .5f, .14f, .1f}, 26, r, .11f, .35f);
  }
  m.st = wall;
}

void Kit::acUnit(MB &m, float cx, float y, float zb) {
  m.st = S(0xb8b4a4, M_PLAIN, .6f);
  m.bbox({cx - .32f, y, zb}, {cx + .32f, y + .42f, .30f}, 16);
  m.st = S(0x6a6a62, M_CORRUGATE, .7f);
  m.bbox({cx - .28f, y + .05f, .30f}, {cx + .28f, y + .37f, .305f}, 31);
  m.st = S(0x2a2c2c, M_METAL, .6f);
  m.bbox({cx - .3f, y - .03f, 0}, {cx + .3f, y, .28f}, 16);
}

// Leaf cards scattered in an ellipsoid; flower = share of coloured ones.
void Kit::foliage(MB &m, vec3 c, vec3 h, int n, Rng &r, float size, float flower) {
  for (int i = 0; i < n; i++) {
    vec3 p = c + r.dir() * h * r.r(.3f, 1), nn = norm(r.dir() + vec3{0, .8f, 0}), u = norm(cross(nn, r.dir())), w = cross(nn, u);
    float s = r.r(.6f, 1.1f) * size;
    static const unsigned fc[] = {0xd8566a, 0xf0a030, 0xe8e0d0};
    m.st = S(r.chance(flower) ? rgb(fc[r.i(3)]) : rgb(0x4c6e2c) * r.r(.7f, 1.3f), M_LEAF);
    m.quadUV(p - u * s - w * s, p + u * s - w * s, p + u * s + w * s, p - u * s + w * s, {0, 0, 1, 1});
  }
}

// Climbing vine on a wall: thins out toward the top and sides.
void Kit::vine(MB &m, float x, float y, float w, float h, int n, int seed) {
  Rng r(seed);
  m.st = S(0x4a3a2a, M_WOOD, .9f);
  for (int k = 0; k < 4; k++) {
    vec3 a{x + w * (.3f + .13f * k), y, .02f};
    for (int i = 0; i < 6; i++) {
      vec3 b = a + vec3{r.r(-.10f, .10f) * w, h * r.r(.09f, .16f), 0};
      m.cyl(a, b, .022f - i * .003f, .019f - i * .003f, 4, false);
      a = b;
    }
  }
  for (int i = 0; i < n; i++) {
    float v = r.f() * r.f() * 1.2f, sp = (1 - v * .55f) * .5f;
    vec3 p{x + w * (.5f + r.r(-sp, sp) + .12f * sinf(v * 9)), y + h * std::min(v, 1.f), r.r(.02f, .16f)}, nn = norm(vec3{r.r(-.6f, .6f), r.r(-.1f, .7f), 1}),
                                                                                                          u = norm(cross(nn, r.dir())), q = cross(nn, u);
    float s = r.r(.12f, .24f);
    float k = r.r(.65f, 1.25f);
    m.st = S(r.chance(.2f) ? rgb(0xa8481f) * k : rgb(0x55722e) * k, M_LEAF);
    m.quadUV(p - u * s - q * s, p + u * s - q * s, p + u * s + q * s, p - u * s + q * s, {(float)r.i(9), (float)r.i(9), 0, 0});
    auto &V = m.out->v;
    size_t e = V.size();
    V[e - 3].uv = {V[e - 4].uv.x + 1, V[e - 4].uv.y};
    V[e - 2].uv = {V[e - 4].uv.x + 1, V[e - 4].uv.y + 1};
    V[e - 1].uv = {V[e - 4].uv.x, V[e - 4].uv.y + 1};
  }
}

// One storey of wall with openings cut into it, left to right.
void Kit::band(MB &m, float xa, float xb, float y, float F, float sill, float wh, const std::vector<Op> &ops, unsigned trim, int kind, Rng &r, int hash) {
  Finish wall = m.st;
  m.quad({xa, y, 0}, {xb, y, 0}, {xb, y + sill, 0}, {xa, y + sill, 0});
  m.quad({xa, y + sill + wh, 0}, {xb, y + sill + wh, 0}, {xb, y + F, 0}, {xa, y + F, 0});
  float x = xa, y0 = y + sill, y1 = y0 + wh;
  int bay = 0;
  for (auto &o : ops) {
    m.st = wall;
    m.quad({x, y0, 0}, {o.x, y0, 0}, {o.x, y1, 0}, {x, y1, 0});
    x = o.x + o.w;
    if (o.t == 0) {
      windowAt(m, o.x, y0, o.w, wh, kind, trim, bay++, y, r, hash);
      continue;
    }
    const float dp = .07f;
    m.quad({o.x, y0, 0}, {o.x, y0, -dp}, {o.x, y1, -dp}, {o.x, y1, 0});
    m.quad({x, y0, -dp}, {x, y0, 0}, {x, y1, 0}, {x, y1, -dp});
    m.quad({o.x, y1, -dp}, {x, y1, -dp}, {x, y1, 0}, {o.x, y1, 0});
    m.st = o.t == 1 ? S(rgb(r.chance(.5f) ? 0x9a8678 : 0x7c5a48), M_BRICK, .9f) : o.t == 2 ? S(0x9a7a50, M_PLY, .8f) : S(0x8fb0a8, M_PANE, .3f);
    if (o.t == 3) m.st = S(0x9cb8b0, M_STONE, .25f, 0, 0);
    m.quad({o.x, y0, -dp}, {x, y0, -dp}, {x, y1, -dp}, {o.x, y1, -dp});
    m.st = S(trim, M_STONE, .8f, 0, 1);
    m.bbox({o.x - .08f, y0 - .1f, -dp}, {x + .08f, y0, .08f}, 16);
    m.bbox({o.x - .12f, y1, -.02f}, {x + .12f, y1 + .2f, .05f}, 16);
  }
  m.st = wall;
  m.quad({x, y0, 0}, {xb, y0, 0}, {xb, y1, 0}, {x, y1, 0});
}

void Kit::gateTags(MB &m, float x, float y, float w, float h, float z, int k) {
  float s = std::min(w * .72f, h * 1.55f);
  decal(m, {x + (w - s) * .35f, y + h * .40f, z}, {s, 0, 0}, {0, s * .417f, 0}, tTags[k & 7]);
  decal(m, {x + w - s * .62f, y + h * .10f, z}, {s * .55f, 0, 0}, {0, s * .23f, 0}, tTags[(k + 3) & 7]);
}

void Kit::downpipe(MB &m, float x, float y0, float y1) {
  m.st = S(0x5a4a40, M_METAL, .6f);
  m.cyl({x, y0, .1f}, {x, y1, .1f}, .055f, .055f, 8, false);
  for (float y = y0 + .8f; y < y1; y += 2.6f) m.box({x, y, .06f}, {.085f, .03f, .06f}, 16);
  m.bbox({x - .13f, y1 - .1f, 0}, {x + .13f, y1 + .22f, .24f}, 16);
}

void Kit::fireEscape(MB &m, float x, float w, float base, int floors, float fh, int seed) {
  Rng r(seed);
  Finish ir = S(0x1d2322, M_METAL, .6f, 0, .15f);
  m.st = ir;
  const float D = 1.05f;
  const int side = 12;  // side: bars skip their hidden end caps
  for (int f = 0; f < floors; f++) {
    float y = base + f * fh + .55f;
    for (int i = 0; i < 8; i++) m.bbox({x, y - .02f, .05f + D * i / 8}, {x + w, y + .01f, .05f + D * i / 8 + .06f}, 3);
    m.bbox({x, y - .09f, D}, {x + w, y - .02f, D + .05f});
    for (float s : {x, x + w - .05f}) {
      m.bbox({s, y - .09f, 0}, {s + .05f, y - .02f, D});
      m.cyl({s + .025f, y - .05f, D}, {s + .025f, y - .8f, .02f}, .018f, .018f, 5, false);
    }
    for (float h : {.45f, .9f}) {
      m.bbox({x, y + h, D}, {x + w, y + h + .03f, D + .03f}, 3);
      for (float s : {x, x + w - .03f}) m.bbox({s, y + h, 0}, {s + .03f, y + h + .03f, D}, 48);
    }
    int n = (int)(w / .19f);
    for (int i = 0; i <= n; i++) m.bbox({x + w * i / n - .009f, y, D + .005f}, {x + w * i / n + .009f, y + .9f, D + .023f}, side);
    for (int i = 1; i < 6; i++)
      for (float s : {x, x + w - .02f}) m.bbox({s, y, D * i / 6}, {s + .016f, y + .9f, D * i / 6 + .016f}, side);
    if (f + 1 < floors) {
      bool fl = f & 1;
      vec3 a{fl ? x + w - .35f : x + .35f, y, .72f}, b{fl ? x + .8f : x + w - .8f, y + fh, .72f};
      for (float s : {-.22f, .22f}) {
        m.cyl(a + vec3{0, 0, s}, b + vec3{0, 0, s}, .025f, .025f, 5, false);
        m.cyl(a + vec3{0, .8f, s}, b + vec3{0, .8f, s}, .014f, .014f, 5, false);
      }
      for (int i = 1; i < 12; i++) {
        vec3 q = lerp(a, b, i / 12.f);
        m.box(q, {.07f, .012f, .22f});
      }
    } else {
      for (float s : {.3f, .6f}) m.cyl({x + w * .5f + s, y, .1f}, {x + w * .5f + s, y + fh + .6f, .1f}, .018f, .018f, 5, false);
      for (int i = 0; i < 12; i++) m.cyl({x + w * .5f + .3f, y + i * .33f, .1f}, {x + w * .5f + .6f, y + i * .33f, .1f}, .012f, .012f, 4, false);
    }
    // what people keep out there: plants, laundry on the rail, a dish, a chair
    int k = r.i(6);
    if (k == 0)
      for (int i = 0; i < 3; i++) {
        float px = x + .5f + i * .42f;
        m.st = S(0xa8583a, M_PLAIN, .8f);
        m.cyl({px, y, .85f}, {px, y + .2f, .85f}, .08f, .11f, 8);
        foliage(m, {px, y + .36f, .85f}, {.15f, .18f, .13f}, 14, r, .10f, .2f);
        m.st = ir;
      }
    else if (k == 1) {
      static const unsigned cl[] = {0xe8e2d2, 0x3a5a9a, 0xb83a3a, 0xe0b84a, 0x5a8a6a};
      for (int i = 0; i < 4; i++) {
        float px = x + .4f + i * std::min(.7f, (w - .8f) / 4);
        m.st = S(cl[r.i(5)], M_CLOTH, .9f);
        float h = r.r(.45f, .75f);
        patch(m, 3, 2, [&](float u, float v) { return vec3{px + u * .5f, y + .94f - v * h, D + .045f + .02f * sinf(u * 9 + i) * v}; });
      }
      m.st = ir;
    } else if (k == 2)
      dish(m, {x + w - .4f, y + .9f, D}, .32f, r.r(-.4f, .4f));
    m.st = ir;
  }
  float y = base + .55f;
  for (float s : {.3f, .7f}) m.cyl({x + s, y - 1.7f, D - .1f}, {x + s, y + .9f, D - .1f}, .02f, .02f, 5, false);
  for (int i = 0; i < 8; i++) m.cyl({x + .3f, y - 1.6f + i * .33f, D - .1f}, {x + .7f, y - 1.6f + i * .33f, D - .1f}, .013f, .013f, 4, false);
}

void Kit::dish(MB &m, vec3 p, float r, float a) {
  m.st = S(0x8c9296, M_METAL, .5f);
  m.cyl(p, p + vec3{0, .28f, 0}, .018f, .018f, 5, false);
  vec3 d = norm(vec3{sinf(a), .55f, cosf(a)}), c = p + vec3{0, .36f, 0} + d * .06f;
  m.st = S(0xd4d6d4, M_PLAIN, .5f);
  lathe(m, c, d, {{0, 0}, {r * .55f, .03f}, {r, .10f}}, 14);
  m.st = S(0x55595c, M_METAL, .5f);
  m.cyl(c - vec3{0, r * .9f, 0} + d * .06f, c + d * .34f, .009f, .009f, 4, false);
  m.box(c + d * .34f, {.03f, .03f, .035f});
}

void Kit::waterTower(vec3 p, float s) {
  MB m = mb();
  m.X = mAt(p);
  m.st = S(0x23282a, M_METAL, .7f);
  for (int i = 0; i < 4; i++) {
    float a = PI / 4 + i * PI / 2;
    m.cyl({cosf(a) * 1.5f * s, 0, sinf(a) * 1.5f * s}, {cosf(a) * 1.3f * s, 3.4f * s, sinf(a) * 1.3f * s}, .09f, .09f, 6, false);
    float b = a + PI / 2;
    m.cyl({cosf(a) * 1.45f * s, .6f * s, sinf(a) * 1.45f * s}, {cosf(b) * 1.33f * s, 3.f * s, sinf(b) * 1.33f * s}, .04f, .04f, 5, false);
    m.cyl({cosf(b) * 1.45f * s, .6f * s, sinf(b) * 1.45f * s}, {cosf(a) * 1.33f * s, 3.f * s, sinf(a) * 1.33f * s}, .04f, .04f, 5, false);
  }
  m.box({0, 3.45f * s, 0}, {1.6f * s, .08f, 1.6f * s});
  m.st = S(0x6a4a34, M_WOOD, .9f);
  m.cyl({0, 3.5f * s, 0}, {0, 6.6f * s, 0}, 1.65f * s, 1.55f * s, 22);
  m.st = S(0x2a2624, M_METAL, .8f);
  for (int i = 0; i < 6; i++) {
    float y = (3.8f + i * .5f) * s;
    m.cyl({0, y, 0}, {0, y + .05f, 0}, 1.67f * s, 1.67f * s, 22, false);
  }
  m.st = S(0x3c3834, M_ROOF);
  m.cyl({0, 6.6f * s, 0}, {0, 7.9f * s, 0}, 1.75f * s, .05f, 22);
  m.st = S(0x23282a, M_METAL, .7f);
  for (float q : {-.18f, .18f}) m.cyl({q, 0, 1.72f * s}, {q, 6.7f * s, 1.72f * s}, .02f, .02f, 4, false);
  for (int i = 0; i < 16; i++) m.cyl({-.18f, i * .42f * s, 1.72f * s}, {.18f, i * .42f * s, 1.72f * s}, .014f, .014f, 4, false);
}

// Sign on a bracket at right angles to the wall, readable from both directions.
void Kit::bladeSign(MB &m, float x, float y, float w, float h, vec4 uv, unsigned edge) {
  m.st = S(edge, M_METAL, .5f);
  m.bbox({x - .07f, y, .22f}, {x + .07f, y + h, .22f + w});
  m.st = S(0x24282a, M_METAL, .5f);
  for (float q : {y + .25f, y + h - .25f}) m.cyl({x, q, 0}, {x, q, .24f}, .025f, .025f, 6, false);
  m.cyl({x, y + h + .7f, .02f}, {x, y + h, .1f + w}, .01f, .01f, 4, false);
  decal(m, {x - .074f, y + .05f, .27f}, {0, 0, w - .1f}, {0, h - .1f, 0}, uv, .10f);
  decal(m, {x + .074f, y + .05f, .17f + w}, {0, 0, .1f - w}, {0, h - .1f, 0}, uv, .10f);
  m.st = S(edge, M_GLOW, .4f, .06f);
  for (float s : {-.085f, .085f})
    for (float q : {.25f, .19f + w}) m.cyl({x + s, y + .04f, q}, {x + s, y + h - .04f, q}, .012f, .012f, 5, false);
}

// Racks of goods: boards and front faces only. o = lower left as seen by a customer, u along the wall, n toward the customer.
void Kit::racks(MB &m, vec3 o, vec3 u, vec3 n, float L, float H, float iw, float step, const unsigned *pal, int np, Rng &r) {
  for (float y = 0; y + step < H + .02f; y += step) {
    m.st = S(0x7a5c40, M_PLAIN, .7f, .08f);
    vec3 a = o + vec3{0, y, 0};
    m.quad(a, a + u * L, a + u * L + n * .3f, a + n * .3f);
    m.quad(a + n * .3f - vec3{0, .03f, 0}, a + u * L + n * .3f - vec3{0, .03f, 0}, a + u * L + n * .3f, a + n * .3f);
    float x = .03f;
    while (x + iw < L) {
      float w = iw * r.r(.62f, .94f), h = step * r.r(.55f, .86f);
      if (r.chance(.93f)) {
        m.st = S(rgb(pal[r.i(np)]) * r.r(.7f, 1.05f), M_PLAIN, .5f, .12f);
        vec3 q = a + u * x + n * r.r(.18f, .28f);
        m.quad(q, q + u * w, q + u * w + vec3{0, h, 0}, q + vec3{0, h, 0});
      }
      x += iw;
    }
  }
}

// A shallow furnished shop behind the glass, between inner walls a and b.
void Kit::shopRoom(MB &m, float a, float b, int si, Rng &r, int open) {
  const char kind = "sscnsscwcsssbcscssbsbcs"[si];
  const Shop &s = shops()[si];
  const float z0 = -.35f, z1 = -3.5f, H = 2.95f, w = b - a, y = .035f;
  const vec3 X{1, 0, 0}, Z{0, 0, 1};
  vec3 wall = lerp(rgb(s.bg), rgb(0xe8dcc4), .72f);
  static const unsigned hot[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0x1a7a3c, 0xe5186f, 0xf28a30, 0xf4f0e4, 0x2a2a34},
                        wine[] = {0x2a4a2a, 0x5a2a14, 0x9ab0a4, 0x4a1018, 0xb8802a}, tool[] = {0x8a8e92, 0xb8842c, 0xa83020, 0x5a4a3c, 0xd8d4c8, 0x2a4a7a};
  m.st = S(wall, M_PLAIN, .8f, .10f);
  m.quad({a, y, z1}, {b, y, z1}, {b, H, z1}, {a, H, z1});
  if (!(open & 1)) m.quad({a, y, z1}, {a, y, z0}, {a, H, z0}, {a, H, z1});
  if (!(open & 2)) m.quad({b, y, z0}, {b, y, z1}, {b, H, z1}, {b, H, z0});
  m.st = S(0xd8d4c8, M_PLAIN, .8f, .10f);
  m.quad({a, H, z0}, {b, H, z0}, {b, H, z1}, {a, H, z1});
  int nx = std::max(2, (int)(w / .62f));
  for (int i = 0; i < nx; i++)
    for (int j = 0; j < 6; j++) {
      m.st = S((i + j) & 1 ? 0xb8b0a0 : 0x5a4c44, M_PLAIN, .35f, .06f);
      float p = lerp(a, b, (float)i / nx), q = lerp(a, b, (i + 1.f) / nx), c = lerp(-.1f, z1, j / 6.f), d = lerp(-.1f, z1, (j + 1) / 6.f);
      m.quad({p, y, c}, {q, y, c}, {q, y, d}, {p, y, d});
    }
  int nl = std::max(1, (int)(w / 3));
  m.st = S(0xf4f8ff, M_GLOW, .5f, .30f);
  for (int i = 0; i < nl; i++) m.box({lerp(a, b, (i + .5f) / nl), H - .05f, -1.9f}, {.62f, .03f, .09f});
  Finish dark = S(0x1c1c20, M_PLAIN, .5f, .02f), trim = S(rgb(s.trim) * .85f, M_PLAIN, .45f, .10f);
  if (kind == 's') {
    const unsigned *p = si == 14 ? wine : si == 10 ? tool : hot;
    int np = si == 14 ? 5 : si == 10 ? 6 : 8;
    float iw = si == 14   ? .12f
               : si == 1  ? .34f
               : si == 16 ? .36f
               : si == 22 ? .30f
               : si == 19 ? .22f
                          : .19f,
          st = si == 1    ? .42f
               : si == 16 ? .26f
               : si == 22 ? .95f
               : si == 14 ? .44f
                          : .37f;
    racks(m, {a + .1f, .3f, z1 + .02f}, X, Z, w - .2f, 2.1f, iw, st, p, np, r);
    if (!(open & 1)) racks(m, {a + .02f, .3f, z0 - .1f}, -Z, X, 2.7f, 2.1f, iw, st, p, np, r);
    if (!(open & 2)) racks(m, {b - .02f, .3f, z1 + .35f}, Z, -X, 2.7f, 2.1f, iw, st, p, np, r);
    if (w > 5) {
      float g0 = a + w * .28f, gw = w * .44f;
      m.st = trim;
      m.bbox({g0, y, -1.96f}, {g0 + gw, 1.25f, -1.86f});
      racks(m, {g0, .15f, -1.86f}, X, Z, gw, 1.1f, iw, std::min(st, .5f), p, np, r);
    }
  }
  if (kind == 'c') {
    float c1 = b - .9f;
    m.st = trim;
    m.bbox({a, y, -2.45f}, {c1, 1.02f, -1.85f});
    m.st = S(0xd8d4c8, M_PLAIN, .3f, .10f);
    m.bbox({a, 1.02f, -2.5f}, {c1 + .04f, 1.07f, -1.8f});
    m.st = dark;
    m.box({a + w * .55f, 1.2f, -2.1f}, {.2f, .13f, .18f});
    int np = std::max(2, (int)(w / 1.25f));
    for (int i = 0; i < np; i++) {
      float c = lerp(a, b, (i + .5f) / np), hw = w / np * .44f;
      m.st = S(i & 1 ? 0x1a1a1e : s.trim, M_PLAIN, .5f, .05f);
      m.box({c, 2.25f, z1 + .04f}, {hw, .42f, .03f});
      for (int k = 0; k < 6; k++) {
        float yy = 2.55f - k * .115f, lw = hw * r.r(.8f, 1.25f);
        m.st = S(k ? 0xf4ecd8 : 0xf5c518, M_PLAIN, .5f, .25f);
        m.quad({c - hw * .85f, yy, z1 + .075f}, {c - hw * .85f + lw, yy, z1 + .075f}, {c - hw * .85f + lw, yy + (k ? .045f : .08f), z1 + .075f},
               {c - hw * .85f, yy + (k ? .045f : .08f), z1 + .075f});
      }
    }
    racks(m, {a + .2f, .85f, z1 + .02f}, X, Z, w - .4f, .8f, .24f, .38f, hot, 8, r);
  }
  if (kind == 'b') {
    int n = std::max(2, (int)(w / 1.9f));
    for (int i = 0; i < n; i++) {
      float c = lerp(a, b, (i + .5f) / n);
      m.st = trim;
      m.box({c, 1.62f, z1 + .03f}, {.56f, .68f, .03f});
      m.st = S(0xd8e4ea, M_METAL, .06f, .05f, 1);
      m.box({c, 1.62f, z1 + .065f}, {.50f, .62f, .006f});
      m.st = trim;
      m.box({c, .86f, z1 + .2f}, {.6f, .03f, .2f});
      for (int k = 0; k < 5; k++) {
        m.st = S(hot[r.i(8)], M_PLAIN, .4f, .1f);
        m.cyl({c - .4f + k * .19f, .89f, z1 + .18f}, {c - .4f + k * .19f, 1.05f + .05f * (k & 1), z1 + .18f}, .03f, .025f, 7);
      }
      vec3 q{c, 0, -2.3f};
      m.st = S(0xb8bcc0, M_METAL, .25f, .04f, .9f);
      m.cyl(q + vec3{0, y, 0}, q + vec3{0, .06f, 0}, .28f, .26f, 14);
      m.cyl(q + vec3{0, .05f, 0}, q + vec3{0, .45f, 0}, .05f, .05f, 8);
      m.st = S(rgb(si == 12 ? 0x8a1a1a : si == 18 ? 0xd890b0 : 0x26262a), M_PLAIN, .35f, .10f);
      m.roundBox(q + vec3{0, .52f, 0}, {.28f, .07f, .27f}, .04f);
      m.roundBox(q + vec3{0, .90f, -.27f}, {.26f, .34f, .06f}, .05f);
      for (float e : {-.31f, .31f}) m.roundBox(q + vec3{e, .72f, .0f}, {.04f, .03f, .24f}, .02f);
    }
  }
  if (kind == 'w') {
    int n = (int)(w / .74f);
    float d = w / n;
    for (int i = 0; i < n; i++)
      for (int j = 0; j < 2; j++) {
        vec3 c{a + (i + .5f) * d, y + .52f + j * 1.05f, z1 + .36f};
        m.st = S(j ? 0xe4e6e2 : 0xd0d8dc, M_PLAIN, .3f, .13f);
        m.box(c, {d * .48f, .51f, .34f});
        m.st = S(0xb8bcc0, M_METAL, .25f, .05f, .9f);
        m.cyl(c + vec3{0, -.04f, .34f}, c + vec3{0, -.04f, .37f}, .24f, .22f, 16);
        m.st = dark;
        m.cyl(c + vec3{0, -.04f, .37f}, c + vec3{0, -.04f, .376f}, .17f, .17f, 16);
        if (r.chance(.5f)) {
          m.st = S(hot[r.i(8)], M_CLOTH, .9f, .08f);
          m.cyl(c + vec3{0, -.10f, .376f}, c + vec3{0, -.10f, .38f}, .10f, .10f, 9);
        }
        m.st = trim;
        m.box(c + vec3{0, .40f, .345f}, {d * .42f, .05f, .006f});
      }
    m.st = S(0xe8e2d2, M_PLAIN, .4f, .12f);
    m.box({(a + b) * .5f, .86f, -1.7f}, {w * .26f, .03f, .4f});
    m.st = dark;
    for (float e : {-.24f, .24f}) m.box({(a + b) * .5f + w * e, .43f, -1.7f}, {.03f, .41f, .3f});
    for (int i = 0; i < 4; i++) {
      m.st = S(hot[r.i(8)], M_CLOTH, .9f, .1f);
      m.roundBox({(a + b) * .5f + w * (-.18f + .12f * i), .95f, -1.7f}, {.17f, .06f, .14f}, .03f);
    }
  }
  if (kind == 'n')
    for (int j = 0; j < 2; j++) {
      float z = -1.6f - j * 1.3f;
      int n = (int)(w / 1.05f);
      m.st = trim;
      m.bbox({a + .2f, .72f, z - .35f}, {b - .2f, .76f, z + .35f});
      m.st = dark;
      m.bbox({a + .2f, y, z - .34f}, {b - .2f, .72f, z - .30f});
      for (int i = 0; i < n; i++) {
        vec3 c{lerp(a + .2f, b - .2f, (i + .5f) / n), 1.0f, z};
        m.st = S(0xc8c0a8, M_PLAIN, .5f, .10f);
        m.roundBox(c, {.22f, .20f, .20f}, .03f);
        m.box(c - vec3{0, .21f, 0}, {.12f, .03f, .12f});
        static const unsigned sc[] = {0x2a6af0, 0x40c0a0, 0x7040d0, 0xe0e8f0};
        m.st = S(sc[r.i(4)], M_GLOW, .3f, .10f);
        m.box(c + vec3{0, .01f, .20f}, {.17f, .14f, .006f});
      }
    }
}

void Kit::storefront(MB &m, float x0, float w, int k, float h, unsigned trim, Rng &r, bool gated,
                     int open) {  // open: 1 no wall to the left of the room, 2 none to its right, where another front turns the corner
  const Shop &s = shops()[k % shops().size()];
  int si = k % (int)shops().size();
  const float bh = .55f, gt = 2.75f, sg = 3.05f, st = 3.95f;
  float dw = 1.15f;
  bool left = r.chance(.5f);
  if (si == 12) left = false;
  float dx = left ? x0 + .35f : x0 + w - .35f - dw;
  Finish pil = S(trim, M_STONE, .8f, 0, .5f), kick = S(rgb(s.trim) * .9f, M_PLAIN, .5f);
  m.st = pil;
  m.bbox({x0, 0, -.35f}, {x0 + .3f, h, .10f}, 16);
  m.bbox({x0 + w - .3f, 0, -.35f}, {x0 + w, h, .10f}, 16);
  m.bbox({x0, st, -.35f}, {x0 + w, h, .12f}, 16);
  m.st = S(0x1c1f20, M_PLAIN, .5f);
  m.bbox({x0 + .3f, gt, -.3f}, {x0 + w - .3f, sg, .02f}, 16);
  float a = x0 + .3f, b = x0 + w - .3f;
  MB pane(&glass);
  pane.X = m.X;
  pane.st = S(0x6a7c78, M_PANE, .08f);
  m.st = kick;
  m.bbox({a, 0, -.25f}, {dx, bh, 0}, 16);
  m.bbox({dx + dw, 0, -.25f}, {b, bh, 0}, 16);
  m.st = S(0x101214, M_PLAIN);
  m.bbox({dx, 0, -1.1f}, {dx + dw, .03f, 0});
  auto glassSeg = [&](float p, float q) {
    if (q - p < .3f) return;
    pane.quad({p, bh, -.05f}, {q, bh, -.05f}, {q, gt, -.05f}, {p, gt, -.05f});
    int na = std::max(1, (int)((q - p) / 2.9f));
    if (q - p > 1.6f)
      for (int i = 0; i < na; i++) {
        float c0 = lerp(p, q, (float)i / na) + .06f, c1 = lerp(p, q, (i + 1.f) / na) - .06f, aw = std::min(c1 - c0, 3.1f), ah = std::min(1.42f, aw * .46f),
              c = (c0 + c1 - aw) * .5f;
        decal(m, {c, bh + .05f, -.12f}, {aw, 0, 0}, {0, ah, 0}, tWin[shopArt(si)], .05f);
      }
    m.st = S(0xb0b4b6, M_METAL, .35f, 0, .85f);
    int n = std::max(1, (int)((q - p) / 1.8f));
    for (int i = 0; i <= n; i++) {
      float c = lerp(p, q, (float)i / n);
      m.bbox({c - .03f, bh, -.1f}, {c + .03f, gt, -.02f}, 28);
    }
    m.bbox({p, bh - .02f, -.1f}, {q, bh + .05f, 0}, 20);
  };
  if (gated) {
    decal(m, {a, 0, .02f}, {b - a, 0, 0}, {0, gt, 0}, tGate);
    gateTags(m, a, 0, b - a, gt, .03f, si);
    m.st.param = 1;
    m.st = S(0x6a6e70, M_METAL, .5f, 0, .5f);
    for (float q : {a, b - .08f}) m.bbox({q, 0, 0}, {q + .08f, gt, .06f}, 16);
    m.bbox({a, gt - .06f, 0}, {b, gt + .24f, .22f}, 16);
  } else {
    glassSeg(a, dx);
    glassSeg(dx + dw, b);
    pane.quad({dx + .1f, .12f, -.68f}, {dx + dw - .1f, .12f, -.68f}, {dx + dw - .1f, gt, -.68f}, {dx + .1f, gt, -.68f});
    shopRoom(m, a, b, si, r, open);
    m.st = S(s.trim, M_METAL, .5f, 0, .1f);
    m.bbox({dx, 0, -.75f}, {dx + .1f, gt, -.65f});
    m.bbox({dx + dw - .1f, 0, -.75f}, {dx + dw, gt, -.65f});
    m.bbox({dx, .0f, -.75f}, {dx + dw, .12f, -.65f});
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
    m.bbox({dx + dw - .22f, .9f, -.63f}, {dx + dw - .18f, 1.4f, -.58f});
    m.st = pil;
    m.quad({dx, 0, 0}, {dx, 0, -.7f}, {dx, gt, -.7f}, {dx, gt, 0});
    m.quad({dx + dw, 0, -.7f}, {dx + dw, 0, 0}, {dx + dw, gt, 0}, {dx + dw, gt, -.7f});
    m.quad({dx, gt, -.75f}, {dx + dw, gt, -.75f}, {dx + dw, gt, 0}, {dx, gt, 0});
    for (int i = 0; i < 2; i++) decal(m, {dx + .18f + i * .30f, 1.55f - i * .12f, -.69f}, {.24f, 0, 0}, {0, .33f, 0}, tPosters[r.i(12)]);
    float nx = dx > x0 + w * .5f ? a + .35f : dx + dw + .35f;
    decal(m, {nx, 2.12f, -.075f}, {1.35f, 0, 0}, {0, .52f, 0}, tNeon[si], .30f);
    if (r.chance(.8f)) decal(m, {dx > x0 + w * .5f ? dx - .62f : b - .62f, 1.95f, -.07f}, {.5f, 0, 0}, {0, .70f, 0}, tPosters[r.i(12)]);
  }
  m.st = S(s.trim, M_METAL, .5f, 0, .1f);
  m.bbox({x0 + .15f, sg, -.1f}, {x0 + w - .15f, st, .16f}, 16);
  m.st = S({.80f, .80f, .80f}, M_SIGN, .5f, .05f, 1);
  m.quadUV({x0 + .2f, sg + .04f, .165f}, {x0 + w - .2f, sg + .04f, .165f}, {x0 + w - .2f, st - .04f, .165f}, {x0 + .2f, st - .04f, .165f}, tShop[si]);
  m.st = S(0x24282a, M_METAL, .5f);
  for (float q : {.25f, .5f, .75f}) {
    float c = x0 + w * q;
    m.cyl({c, st + .15f, .1f}, {c, st + .22f, .55f}, .015f, .015f, 5, false);
    m.st = S(0xffd9a0, M_GLOW, .5f, .16f);
    m.box({c, st + .17f, .56f}, {.07f, .02f, .07f});
    m.st = S(0x24282a, M_METAL, .5f);
    m.cyl({c, st + .19f, .56f}, {c, st + .3f, .52f}, .12f, .04f, 10);
  }
  if (s.awning) {
    int n = std::max(6, (int)(w / .4f));
    auto col = [&](int i) { return S(s.awning == 1 ? (i & 1 ? s.bg : 0xd2ccbc) : s.trim, M_CLOTH, .9f); };
    for (int i = 0; i < n; i++) {
      float p = lerp(a, b, (float)i / n), q = lerp(a, b, (float)(i + 1) / n);
      m.st = col(i);
      m.quad({p, 2.55f, 1.25f}, {q, 2.55f, 1.25f}, {q, 3.02f, .12f}, {p, 3.02f, .12f});
      float c = (p + q) * .5f;
      m.quad({p, 2.38f, 1.255f}, {q, 2.38f, 1.255f}, {q, 2.55f, 1.25f}, {p, 2.55f, 1.25f});
      uint32_t t = m.vert({p, 2.38f, 1.255f}, {0, 0, 1}, {0, 0});
      m.vert({c, 2.30f, 1.257f}, {0, 0, 1}, {0, 0});
      m.vert({q, 2.38f, 1.255f}, {0, 0, 1}, {0, 0});
      m.tri(t, t + 1, t + 2);
    }
    for (float c : {a, b}) {
      m.st = col(c == a ? 0 : n - 1);
      uint32_t t = m.vert({c, 2.40f, 1.25f}, {c == a ? -1.f : 1.f, 0, 0}, {0, 0});
      m.vert({c, 2.55f, 1.25f}, {c == a ? -1.f : 1.f, 0, 0}, {0, 0});
      m.vert({c, 3.02f, .12f}, {c == a ? -1.f : 1.f, 0, 0}, {0, 0});
      m.tri(t, t + 1, t + 2);
    }
    m.st = S(0x55595c, M_METAL, .4f, 0, .7f);
    for (float c : {a + .1f, b - .1f}) m.cyl({c, 2.54f, 1.24f}, {c, 2.9f, .05f}, .015f, .015f, 5, false);
  }
  if (si == 12)
    for (float c : {x0 + .15f}) {
      m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
      m.cyl({c, 1.55f, .24f}, {c, 1.62f, .24f}, .11f, .11f, 14);
      m.cyl({c, 2.42f, .24f}, {c, 2.52f, .24f}, .11f, .06f, 14);
      m.bbox({c - .03f, 1.6f, .08f}, {c + .03f, 2.45f, .16f});
      for (int i = 0; i < 36; i++)
        for (int j = 0; j < 3; j++) {
          static const unsigned bc[] = {0xf4f0e4, 0xc21d1d, 0x1f3f9a};
          m.st = S(bc[j], M_CARPAINT, .3f);
          float y0 = 1.62f + i * .0222f, t0 = i * .35f + j * TAU / 3, dt = TAU / 9;
          for (int q = 0; q < 3; q++) {
            float A = t0 + q * dt, B = A + dt;
            m.quad({c + sinf(A) * .085f, y0, .24f + cosf(A) * .085f}, {c + sinf(B) * .085f, y0, .24f + cosf(B) * .085f},
                   {c + sinf(B) * .085f, y0 + .0222f, .24f + cosf(B) * .085f}, {c + sinf(A) * .085f, y0 + .0222f, .24f + cosf(A) * .085f});
          }
        }
    }
}

// Residential ground floor: a door up five stone steps between cheek walls that work as hubbas.
void Kit::stoop(MB &m, vec3 o, float x0, float w, float h, const BStyle &b, Rng &r) {
  const float cx = x0 + w * .42f, rise = .18f, tread = .28f, dw = .6f, top = 5 * rise;
  m.st = S(b.wall, b.mat, .9f, 0, .5f);
  m.quad({x0, 0, 0}, {cx - dw, 0, 0}, {cx - dw, h, 0}, {x0, h, 0});
  m.quad({cx - dw, top + 2.45f, 0}, {cx + dw, top + 2.45f, 0}, {cx + dw, h, 0}, {cx - dw, h, 0});
  float wx = cx + dw, we = x0 + w;
  m.quad({wx, 0, 0}, {we, 0, 0}, {we, 1.5f, 0}, {wx, 1.5f, 0});
  m.quad({wx, 3.45f, 0}, {we, 3.45f, 0}, {we, h, 0}, {wx, h, 0});
  m.quad({wx, 1.5f, 0}, {wx + .8f, 1.5f, 0}, {wx + .8f, 3.45f, 0}, {wx, 3.45f, 0});
  m.quad({wx + 1.95f, 1.5f, 0}, {we, 1.5f, 0}, {we, 3.45f, 0}, {wx + 1.95f, 3.45f, 0});
  windowAt(m, wx + .8f, 1.5f, 1.15f, 1.95f, 0, b.trim, 2, 0, r, 5);
  m.st = S(0x1d2322, M_METAL, .6f);
  for (int i = 0; i < 7; i++) m.cyl({wx + .85f + i * .175f, 1.5f, .03f}, {wx + .85f + i * .175f, 3.3f, .03f}, .011f, .011f, 5, false);
  for (float y : {1.8f, 2.4f, 3.0f}) m.bbox({wx + .78f, y, .02f}, {wx + 1.97f, y + .02f, .04f});
  Finish st = S(0x78594c, M_STONE, .8f, 0, 1), cap = S(0x8a6a5c, M_STONE, .6f, 0, 1);
  m.st = S(b.trim, M_STONE, .8f, 0, 1);
  for (float q : {cx - dw - .24f, cx + dw}) m.bbox({q, top, 0}, {q + .24f, top + 2.5f, .14f}, 16);
  m.bbox({cx - dw - .34f, top + 2.5f, 0}, {cx + dw + .34f, top + 2.85f, .30f}, 16);
  m.quad({cx - dw, top, 0}, {cx - dw, top, -.35f}, {cx - dw, top + 2.45f, -.35f}, {cx - dw, top + 2.45f, 0});
  m.quad({cx + dw, top, -.35f}, {cx + dw, top, 0}, {cx + dw, top + 2.45f, 0}, {cx + dw, top + 2.45f, -.35f});
  m.st = S(0x3a2016, M_CARPAINT, .35f);
  m.bbox({cx - dw, top, -.40f}, {cx + dw, top + 2.05f, -.34f});
  m.st = S(0x2c1810, M_CARPAINT, .35f);
  for (float q : {-.30f, .30f})
    for (float y : {.25f, 1.1f}) m.bbox({cx + q - .19f, top + y, -.34f}, {cx + q + .19f, top + y + (y > 1 ? .8f : .65f), -.325f});
  m.st = S(0xffd9a0, M_GLOW, .5f, .10f);
  m.bbox({cx - dw, top + 2.12f, -.38f}, {cx + dw, top + 2.42f, -.36f});
  m.ball({cx - dw - .12f, top + 2.05f, .24f}, {.08f, .11f, .08f}, 10, 6);
  m.st = S(0xc8a040, M_METAL, .3f, 0, .9f);
  m.ball({cx + .47f, top + 1.0f, -.30f}, {.035f, .035f, .035f}, 8, 5);
  m.bbox({cx - .12f, top + 1.0f, -.34f}, {cx + .12f, top + 1.06f, -.325f});
  float land = .34f;
  vec3 R_{m.X.m[0], 0, m.X.m[2]}, N_{m.X.m[8], 0, m.X.m[10]};
  float yaw = atan2f(-N_.z, -N_.x);
  auto wp = [&](float x, float z) { return vec3{o.x, 0, o.z} + R_ * x + N_ * z; };
  for (int i = 0; i < 5; i++) {
    float z1 = land + (4 - i) * tread, y1 = (i + 1) * rise;
    m.st = st;
    m.bbox({cx - dw - .12f, 0, 0}, {cx + dw + .12f, y1, z1}, 16 | 3 | 4);
    m.st = cap;
    m.bbox({cx - dw - .12f, y1 - .035f, z1 - .3f}, {cx + dw + .12f, y1 + .002f, z1 + .02f}, 16);
    vec3 c = wp(cx, z1 * .5f);
    solid(SOL_BOX, c, {z1 * .5f, 0, dw + .12f}, yaw, 0, o.y + y1, o.y + y1, SF_CONCRETE, true);
  }
  float zf = land + 4 * tread + .10f, L = zf * .5f;
  for (float q : {-1.f, 1.f}) {
    float x = cx + q * (dw + .26f), ya = .40f, yb = top + .42f, hw = .14f;
    m.st = st;
    for (float s : {-1.f, 1.f}) m.quad({x + s * hw, 0, 0}, {x + s * hw, 0, zf}, {x + s * hw, ya, zf}, {x + s * hw, yb, 0});
    m.quad({x - hw, 0, zf}, {x + hw, 0, zf}, {x + hw, ya, zf}, {x - hw, ya, zf});
    m.st = cap;
    m.quad({x - hw - .03f, ya + .01f, zf + .02f}, {x + hw + .03f, ya + .01f, zf + .02f}, {x + hw + .03f, yb + .01f, 0}, {x - hw - .03f, yb + .01f, 0});
    solid(SOL_WEDGE, wp(x, L), {L, 0, hw}, yaw, 0, o.y + ya, o.y + yb, SF_CONCRETE, true);
    for (float s : {-1.f, 1.f}) {
      vec3 a = wp(x + s * hw, 0), b2 = wp(x + s * hw, zf);
      rail({{a.x, o.y + yb + .01f, a.z}, {b2.x, o.y + ya + .01f, b2.z}}, SF_CONCRETE, "Stoop Ledge");
    }
  }
  // cellar rail and house number
  m.st = S(0x1d2322, M_METAL, .6f);
  for (int i = 0; i < 12; i++) m.cyl({wx + .5f + i * .22f, 0, .9f}, {wx + .5f + i * .22f, .95f, .9f}, .012f, .012f, 5, false);
  for (float y : {.12f, .9f}) m.bbox({wx + .45f, y, .885f}, {wx + 3.0f, y + .03f, .915f});
  for (float q : {wx + .45f, wx + 3.0f}) {
    m.bbox({q - .02f, 0, .88f}, {q + .02f, 1.0f, .92f});
    for (float y : {.12f, .9f}) m.bbox({q - .015f, y, 0}, {q + .015f, y + .03f, .9f});
    for (int i = 1; i < 5; i++) m.cyl({q, 0, i * .18f}, {q, .95f, i * .18f}, .012f, .012f, 5, false);
  }
  solid(SOL_BOX, wp(wx + 1.72f, .45f), {1.29f, 0, .46f}, atan2f(R_.z, R_.x), 0, o.y + .95f, o.y + .95f, SF_METAL, true);
  m.st = S(0x6a6a62, M_PLAIN, .8f);
  for (int i = 0; i < 3; i++) {
    m.cyl({wx + .85f + i * .62f, 0, .45f}, {wx + .85f + i * .62f, .66f, .45f}, .21f, .24f, 14);
    m.cyl({wx + .85f + i * .62f, .66f, .45f}, {wx + .85f + i * .62f, .72f, .45f}, .26f, .20f, 14);
  }
}

// One mid-block building. o = bottom-left corner of the facade as seen from the street. A shop index of -1 is a stoop.
// skip: side walls left open for a detailed party wall, 1 = local x 0, 2 = local x w.
void Kit::building(vec3 o, vec3 r, vec3 n, float w, BStyle b, std::vector<int> shopIdx, int seed, float depth, int skip) {
  Rng rg(seed);
  MB m = facade(o, r, n);
  const float G = 4.3f, F = 3.3f;
  float H = G + b.floors * F;
  Finish wall = S(b.wall, b.mat, .9f, 0, .5f);
  int nb = std::max(2, (int)roundf(w / b.bay));
  float bw = w / nb;
  float sx = 0;
  for (size_t i = 0; i < shopIdx.size(); i++) {
    float sw = w / shopIdx.size();
    if (shopIdx[i] < 0)
      stoop(m, o, sx, sw, G, b, rg);
    else
      storefront(m, sx, sw, shopIdx[i], G, b.trim, rg, shopIdx[i] == 16 || shopIdx[i] == 17);
    sx += sw;
  }
  if (shopIdx.empty()) {
    m.st = wall;
    m.quad({0, 0, 0}, {w, 0, 0}, {w, G, 0}, {0, G, 0});
  }
  float ww = b.kind == 3   ? bw * .74f
             : b.kind == 1 ? bw * .72f
                           : std::min(1.25f, bw * .5f),
        wh = b.kind == 3   ? 2.3f
             : b.kind == 1 ? 2.4f
                           : 1.85f,
        sill = b.kind == 3   ? .6f
               : b.kind == 1 ? .5f
                             : .8f;
  for (int f = 0; f < b.floors; f++) {
    float y = G + f * F;
    m.st = wall;
    std::vector<Op> ops;
    for (int i = 0; i < nb; i++) ops.push_back({i * bw + (bw - ww) * .5f, ww, 0});
    band(m, 0, w, y, F, sill, wh, ops, b.trim, b.kind, rg, seed + f * 13);
    if (b.kind == 1) {
      m.st = S(b.trim, M_PLAIN, .6f);
      for (int i = 0; i <= nb; i++) {
        float x = clampf(i * bw, .16f, w - .16f);
        m.cyl({x, y + .35f, .05f}, {x, y + F - .5f, .05f}, .13f, .11f, 12, false);
        m.bbox({x - .18f, y + .2f, 0}, {x + .18f, y + .38f, .24f}, 16);
        m.bbox({x - .18f, y + F - .5f, 0}, {x + .18f, y + F - .32f, .24f}, 16);
      }
      m.bbox({0, y - .1f, 0}, {w, y + .16f, .30f}, 16);
    }
    if (b.kind == 2 && f % 2 == 0) {
      m.st = S(b.trim, M_STONE, .8f, 0, 1);
      m.bbox({0, y - .06f, 0}, {w, y + .12f, .12f}, 16);
    }
  }
  // cornice, parapet, sides, roof
  m.st = S(b.kind == 3 ? b.wall : b.trim, b.kind == 3 ? b.mat : M_PLAIN, .7f);
  if (b.kind != 3) {
    m.bbox({-.05f, H - .15f, 0}, {w + .05f, H + .15f, .25f});
    m.bbox({-.1f, H + .15f, -.1f}, {w + .1f, H + .42f, .55f});
    m.bbox({-.12f, H + .42f, -.1f}, {w + .12f, H + .52f, .68f});
    int nd = (int)(w / .55f);
    for (int i = 0; i <= nd; i++) {
      float x = lerp(.1f, w - .1f, (float)i / nd);
      m.bbox({x - .07f, H - .12f, 0}, {x + .07f, H + .16f, .46f}, 24);
    }
  }
  m.st = wall;
  m.quad({0, H, 0}, {w, H, 0}, {w, H + .9f, 0}, {0, H + .9f, 0});
  m.quad({w, H, -.3f}, {0, H, -.3f}, {0, H + .9f, -.3f}, {w, H + .9f, -.3f});
  m.st = S(b.trim, M_STONE, .8f, 0, 1);
  m.bbox({0, H + .9f, -.34f}, {w, H + 1.0f, .04f});
  m.st = S(rgb(b.wall) * .86f, M_BRICK, .9f);
  if (!(skip & 2)) m.quad({w, 0, 0}, {w, 0, -depth}, {w, H + .6f, -depth}, {w, H + .6f, 0});
  if (!(skip & 1)) m.quad({0, 0, -depth}, {0, 0, 0}, {0, H + .6f, 0}, {0, H + .6f, -depth});
  m.quad({w, 0, -depth}, {0, 0, -depth}, {0, H, -depth}, {w, H, -depth});
  m.st = S(0x3c3a38, M_ROOF);
  m.quad({0, H, 0}, {w, H, 0}, {w, H, -depth}, {0, H, -depth});
  for (int i = 0; i < 3; i++) {
    m.st = S(0x8c8f90, M_METAL, .6f, 0, .3f);
    float x = rg.r(1, w - 1), z = -rg.r(2, depth - 2), q = rg.r(.4f, .9f);
    m.bbox({x - q, H, z - q}, {x + q, H + rg.r(.7f, 1.5f), z + q});
  }
  m.st = S(0x5a2c22, M_BRICK, .9f);
  float cx = rg.r(1.5f, w - 1.5f);
  m.bbox({cx - .4f, H, -depth * .6f}, {cx + .4f, H + 2.2f, -depth * .6f + .8f});
  m.st = S(0x44484a, M_METAL);
  float ax = rg.r(1, w - 1);
  m.cyl({ax, H, -2}, {ax, H + 3.2f, -2}, .02f, .015f, 5, false);
  for (int i = 0; i < 4; i++) m.cyl({ax - .5f + i * .05f, H + 3.1f - i * .25f, -2}, {ax + .5f - i * .05f, H + 3.1f - i * .25f, -2}, .01f, .01f, 4, false);
  if (rg.chance(.7f)) dish(m, {rg.r(1, w - 1), H + 1.0f, -.15f}, .42f, rg.r(-.5f, .5f));
  if (b.escape) {
    float ew = std::min(w * .5f, bw * 2.f - .3f);
    fireEscape(m, bw * (nb / 2) - ew * .5f, ew, G, b.floors, F, seed);
  }
  if (b.tower) waterTower(o + r * (w * .5f) - n * (depth * .5f) + vec3{0, H, 0}, 1.f);
  vec3 c = o + r * (w * .5f) - n * (depth * .5f);
  solid(SOL_BOX, c, fabsf(r.x) > .5f ? vec3{w * .5f, 0, depth * .5f} : vec3{depth * .5f, 0, w * .5f}, 0, 0, H + 1, H + 1, SF_BRICK);
}

// The long flank of a corner building: lot-line windows, some bricked up or boarded, pipes, parapet. rows[f] holds one letter per bay:
// w window, b bricked, p plywood, g glass block, space = plain wall.
void Kit::partyWall(MB &m, float w, unsigned col, const std::vector<const char *> &rows, int seed) {
  const float G = 4.3f, F = 3.3f, H = G + rows.size() * F;
  Rng r(seed);
  Finish wall = S(col, M_BRICK, .9f, 0, .5f);
  m.st = wall;
  m.quad({0, 0, 0}, {w, 0, 0}, {w, G, 0}, {0, G, 0});
  for (size_t f = 0; f < rows.size(); f++) {
    std::vector<Op> ops;
    int n = (int)strlen(rows[f]);
    float bw = w / n;
    for (int i = 0; i < n; i++)
      if (rows[f][i] != ' ') {
        char c = rows[f][i];
        ops.push_back({i * bw + bw * .5f - .52f, 1.04f, c == 'w' ? 0 : c == 'b' ? 1 : c == 'p' ? 2 : 3});
      }
    m.st = wall;
    band(m, 0, w, G + f * F, F, .85f, 1.7f, ops, 0xa89c88, 0, r, seed + (int)f * 7);
  }
  m.st = wall;
  m.quad({0, H, 0}, {w, H, 0}, {w, H + .9f, 0}, {0, H + .9f, 0});
  m.quad({w, H, -.3f}, {0, H, -.3f}, {0, H + .9f, -.3f}, {w, H + .9f, -.3f});
  m.st = S(0xa89c88, M_STONE, .8f, 0, 1);
  m.bbox({0, H + .9f, -.34f}, {w, H + 1.0f, .05f});
  m.st = S(0x2a2c2c, M_METAL, .7f);
  for (float x = 2.5f; x < w; x += 6.2f) {
    m.cyl({x, G - .1f, .0f}, {x, G - .1f, .04f}, .16f, .16f, 8);
    m.cyl({x, G + F - .15f, .0f}, {x, G + F - .15f, .04f}, .16f, .16f, 8);
  }
}

// Back-of-house fittings for a blank ground floor. y0 = floor level in the facade frame.
void Kit::steelDoor(MB &m, float x, float y0) {
  m.st = S(0x2c3236, M_METAL, .5f);
  m.bbox({x - .08f, y0, 0}, {x + 1.08f, y0 + 2.2f, .07f}, 16);
  decal(m, {x, y0 + .02f, .075f}, {1.0f, 0, 0}, {0, 2.1f, 0}, tSteel);
  m.st = S(0x2c3236, M_METAL, .5f);
  m.cyl({x + .5f, y0 + 2.55f, 0}, {x + .5f, y0 + 2.6f, .22f}, .02f, .02f, 5, false);
  m.cyl({x + .5f, y0 + 2.56f, .22f}, {x + .5f, y0 + 2.68f, .20f}, .14f, .05f, 10);
  m.st = S(0xffcf8a, M_GLOW, .5f, .4f);
  m.ball({x + .5f, y0 + 2.55f, .22f}, {.06f, .05f, .06f}, 8, 5);
}

void Kit::rollGate(MB &m, float x, float y0, float w, float h, vec4 uv, int tag) {
  decal(m, {x, y0, .05f}, {w, 0, 0}, {0, h, 0}, uv);
  if (tag >= 0) gateTags(m, x, y0, w, h, .06f, tag);
  m.st = S(0x565b5e, M_METAL, .5f, 0, .3f);
  for (float q : {x - .09f, x + w}) m.bbox({q, y0, 0}, {q + .09f, y0 + h, .10f}, 16);
  m.bbox({x - .09f, y0 + h, 0}, {x + w + .09f, y0 + h + .36f, .34f}, 16);
}

void Kit::barWindow(MB &m, float x, float y, float w, float h, int k) {
  m.st = S(0xa89c88, M_STONE, .8f, 0, 1);
  m.bbox({x - .1f, y - .1f, 0}, {x + w + .1f, y, .09f}, 16);
  m.bbox({x - .1f, y + h, 0}, {x + w + .1f, y + h + .16f, .06f}, 16);
  m.st = S(0xffffff, M_WINDOW, .1f);
  float u = k * 3.1f + 1;
  m.quadUV({x, y, .012f}, {x + w, y, .012f}, {x + w, y + h, .012f}, {x, y + h, .012f}, {u, .8f, u + w, .8f + h});
  m.st = S(0x1d2322, M_METAL, .6f);
  int n = (int)(w / .14f);
  for (int i = 0; i <= n; i++) m.bbox({x + w * i / n - .008f, y, .05f}, {x + w * i / n + .008f, y + h, .066f}, 28);
  for (float q : {.2f, .8f}) m.bbox({x - .04f, y + h * q, .045f}, {x + w + .04f, y + h * q + .025f, .07f}, 16);
}

void Kit::meters(MB &m, float x, float y) {
  for (int i = 0; i < 4; i++) {
    m.st = S(0x9a9fa2, M_METAL, .5f, 0, .5f);
    m.bbox({x + i * .34f, y, 0}, {x + i * .34f + .26f, y + .42f, .12f}, 16);
    m.st = S(0xb8c4c4, M_METAL, .2f, 0, .7f);
    m.cyl({x + i * .34f + .13f, y + .24f, .12f}, {x + i * .34f + .13f, y + .24f, .18f}, .085f, .08f, 12);
    m.st = S(0x6a6e70, M_METAL, .5f, 0, .4f);
    m.cyl({x + i * .34f + .13f, y + .42f, .06f}, {x + i * .34f + .13f, y + 1.2f, .06f}, .02f, .02f, 5, false);
  }
  m.bbox({x - .05f, y + 1.18f, 0}, {x + 1.35f, y + 1.32f, .12f}, 16);
  m.cyl({x + 1.1f, y + 1.3f, .06f}, {x + 1.1f, y + 5.2f, .06f}, .03f, .03f, 6, false);
}

void Kit::billboard(vec3 c, float w, float h, float yaw, int ad, float leg) {  // rooftop billboard facing local +z; c is on the roof
  MB m = mb();
  m.X = mAt(c, yaw);
  m.st = S(0x2b3032, M_METAL, .6f);
  for (int i = 0; i < 4; i++) {
    float x = lerp(-w * .45f, w * .45f, i / 3.f);
    m.cyl({x, 0, -.2f}, {x, leg + .2f + h, -.2f}, .08f, .08f, 6, false);
    m.cyl({x, 0, -2.4f}, {x, leg + h * .7f, -.2f}, .05f, .05f, 5, false);
    if (i < 3) {
      float x2 = lerp(-w * .45f, w * .45f, (i + 1) / 3.f);
      m.cyl({x, .2f, -.2f}, {x2, leg, -.2f}, .04f, .04f, 5, false);
      m.cyl({x2, .2f, -.2f}, {x, leg, -.2f}, .04f, .04f, 5, false);
    }
  }
  m.box({0, leg + h * .5f, -.08f}, {w * .5f + .12f, h * .5f + .12f, .07f});
  m.box({0, leg - .15f, .4f}, {w * .5f, .03f, .35f});
  float lt = fabsf(yaw) < 1 ? .72f : 1;
  sign(xform(m.X, {-w * .5f, leg, 0}), xdir(m.X, {w, 0, 0}), {0, h, 0}, tAds[ad & 7], .06f, {lt, lt, lt});
  for (int i = 0; i < 4; i++) {
    float x = lerp(-w * .4f, w * .4f, i / 3.f);
    m.st = S(0x2b3032, M_METAL);
    m.cyl({x, leg - .15f, .1f}, {x, leg - .3f, 1.0f}, .02f, .02f, 5, false);
    m.st = S(0xffe2b0, M_GLOW, .5f, .2f);
    m.box({x, leg - .25f, 1.05f}, {.16f, .04f, .06f});
  }
}

void Kit::scaffold(float x0, float x1, float z0, float z1) {  // sidewalk shed
  MB m = mb();
  m.st = S(0x9aa0a0, M_METAL, .5f, 0, .7f);
  float y = CURB;
  int n = (int)((x1 - x0) / 2.8f);
  for (int i = 0; i <= n; i++)
    for (float z : {z0, z1}) {
      float x = lerp(x0, x1, (float)i / n);
      m.cyl({x, y, z}, {x, 3.4f, z}, .045f, .045f, 8, false);
      m.bbox({x - .12f, y, z - .12f}, {x + .12f, y + .05f, z + .12f});
      solid(SOL_CYL, {x, 0, z}, {.07f, 0, .07f}, 0, 0, 3.4f, 3.4f, SF_METAL, true);
    }
  for (float z : {z0, z1})
    for (int i = 0; i < n; i++) {
      float a = lerp(x0, x1, (float)i / n), b = lerp(x0, x1, (float)(i + 1) / n);
      m.cyl({a, 2.2f, z}, {b, 3.3f, z}, .022f, .022f, 5, false);
      m.cyl({b, 2.2f, z}, {a, 3.3f, z}, .022f, .022f, 5, false);
    }
  m.st = S(0x6a4c2e, M_WOOD, .9f);
  m.bbox({x0 - .2f, 3.4f, z0 - .2f}, {x1 + .2f, 3.55f, z1 + .2f});
  solidBox({x0 - .2f, 3.4f, z0 - .2f}, {x1 + .2f, 3.55f, z1 + .2f}, SF_WOOD);
  m.st = S(0x2f6a4a, M_PLY, .8f);
  m.bbox({x0 - .2f, 3.55f, z1 + .14f}, {x1 + .2f, 4.6f, z1 + .2f});
  for (float x : {x0 - .2f, x1 + .14f}) m.bbox({x, 3.55f, z0}, {x + .06f, 4.6f, z1 + .2f});
  for (int i = 0; i < 6; i++) {
    float x = x0 + .4f + i * (x1 - x0 - 2) / 5.f;
    sign({x, 3.68f, z1 + .21f}, {i % 2 ? .62f : 1.6f, 0, 0}, {0, .8f, 0}, i % 2 ? tPosters[i + 3] : tTags[i]);
    if (i % 2)
      for (int k = 1; k < 3; k++) sign({x + .66f * k, 3.68f, z1 + .21f}, {.62f, 0, 0}, {0, .8f, 0}, tPosters[i + 3]);
  }
  m.st = S(0xffe2b0, M_GLOW, .5f, .4f);
  for (int i = 0; i < n; i++) m.box({lerp(x0, x1, (i + .5f) / n), 3.34f, (z0 + z1) * .5f}, {.3f, .03f, .05f});
  m.st = S(0x24282a, M_METAL, .6f);
  std::vector<vec3> w;
  for (int i = 0; i <= 10; i++) w.push_back({lerp(x0, x1, i / 10.f), 3.30f - (i & 1) * .06f, (z0 + z1) * .5f + .1f});
  for (int i = 0; i < 10; i++) m.cyl(w[i], w[i + 1], .008f, .008f, 4, false);
}
