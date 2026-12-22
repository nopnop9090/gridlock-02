// GRIDLOCK '02 - billboards, theatre boards, names in stone and neon

#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>

#include "core/math.h"
#include "core/random.h"
#include "render/mesh.h"
#include "render/gpu_mesh.h"
#include "render/paint.h"
#include "world/kit.h"

// ---- printed art of the west side: billboards, theatre boards, names in stone and neon. Every brand and show is made up ----
void Kit::wCity(Paint &p, unsigned c, unsigned lit, float y, float h, int seed) {
  Rng r(seed);
  for (float x = 0; x < p.w;) {
    float w = r.r(12, 34), q = h * r.r(.35f, 1);
    p.fill(c, x, y, w - 1, q);
    if (r.chance(.3f)) p.fill(c, x + w * .45f, y + q, 2, h * .18f);
    for (float a = x + 3; a < x + w - 4; a += 5)
      for (float b = y + 4; b < y + q - 5; b += 7)
        if (r.chance(.35f)) p.fill(lit, a, b, 2.4f, 3.6f);
    x += w;
  }
}

void Kit::wBottle(Paint &p, float x, float y, float s, unsigned c, unsigned lab) {
  p.poly(c, {{x - 20 * s, y},
             {x + 20 * s, y},
             {x + 21 * s, y + 60 * s},
             {x + 17 * s, y + 74 * s},
             {x + 21 * s, y + 92 * s},
             {x + 9 * s, y + 122 * s},
             {x + 8 * s, y + 150 * s},
             {x - 8 * s, y + 150 * s},
             {x - 9 * s, y + 122 * s},
             {x - 21 * s, y + 92 * s},
             {x - 17 * s, y + 74 * s},
             {x - 21 * s, y + 60 * s}});
  p.fill(lab, x - 20.5f * s, y + 24 * s, 41 * s, 32 * s);
  p.fill(0xe8e0d0, x - 9 * s, y + 150 * s, 18 * s, 9 * s);
  p.fill(0xffffff, x - 14 * s, y + 6 * s, 4 * s, 84 * s, .35f);
}

void Kit::wShoe(Paint &p, float x, float y, float s, unsigned a, unsigned b) {
  p.poly(b, {{x - 100 * s, y}, {x + 96 * s, y}, {x + 108 * s, y + 14 * s}, {x + 100 * s, y + 24 * s}, {x - 102 * s, y + 24 * s}});
  p.poly(a, {{x - 100 * s, y + 24 * s},
             {x + 102 * s, y + 24 * s},
             {x + 94 * s, y + 44 * s},
             {x + 50 * s, y + 56 * s},
             {x + 2 * s, y + 92 * s},
             {x - 14 * s, y + 118 * s},
             {x - 66 * s, y + 112 * s},
             {x - 84 * s, y + 104 * s},
             {x - 98 * s, y + 64 * s}});
  p.poly(b, {{x - 90 * s, y + 40 * s}, {x - 20 * s, y + 34 * s}, {x + 40 * s, y + 60 * s}, {x - 22 * s, y + 48 * s}, {x - 88 * s, y + 58 * s}});
  for (int i = 0; i < 5; i++) p.line(0xffffff, x - (18 - i * 14) * s, y + (92 - i * 9) * s, x + (6 + i * 14) * s, y + (100 - i * 10) * s, 4 * s);
}

void Kit::wFace(Paint &p, float x, float y, float s, unsigned skin, unsigned hair, unsigned lip) {
  p.disc(hair, x, y + 14 * s, 66 * s, 78 * s);
  p.disc(skin, x, y, 50 * s, 64 * s);
  p.poly(hair, {{x - 54 * s, y + 20 * s}, {x - 10 * s, y + 66 * s}, {x + 54 * s, y + 24 * s}, {x + 50 * s, y + 76 * s}, {x - 50 * s, y + 78 * s}});
  for (float q : {-20.f, 20.f}) {
    p.disc(0xffffff, x + q * s, y + 8 * s, 11 * s, 6 * s);
    p.disc(0x2a3a4a, x + q * s, y + 8 * s, 5 * s);
    p.line(hair, x + (q - 13) * s, y + 20 * s, x + (q + 13) * s, y + 23 * s, 4 * s);
  }
  p.line(hex(rgb(skin) * .8f), x, y, x + 5 * s, y - 14 * s, 3 * s);
  p.disc(lip, x, y - 29 * s, 21 * s, 12 * s);
  p.disc(0xfffaf0, x, y - 27 * s, 16 * s, 6.5f * s);
  p.fill(skin, x - 22 * s, y - 24 * s, 44 * s, 9 * s);
  p.line(lip, x - 20 * s, y - 24 * s, x + 20 * s, y - 24 * s, 3 * s);
  for (float q : {-32.f, 32.f}) p.disc(lip, x + q * s, y - 14 * s, 9 * s, 7 * s, .22f);
}

void Kit::paintWest() {
  const char *F = F_FUTURA;
  int k = 0;
  auto T = [&](const std::function<void(Paint &)> &f) { twTall[k++] = gAtlas.add(246, 500, f); };
  T([&](Paint &p) {
    wGrad(p, 0x2a3f6a, 0xc8d6e4, 0, 0, 246, 500);
    p.poly(0x1c2f58, {{60, 0}, {112, 0}, {124, 230}, {140, 0}, {196, 0}, {178, 330}, {74, 330}});
    p.fill(0x6a3a1c, 72, 316, 108, 18);
    p.fill(0xe0b050, 116, 314, 20, 22);
    p.poly(0xe8b890, {{76, 334}, {176, 334}, {188, 420}, {64, 420}});
    p.poly(0xf4f0e8, {{60, 400}, {192, 400}, {200, 500}, {52, 500}});
    p.text("PIER 9", F_IMPACT, 84, 123, 130, 0xffffff, 226, 0, 0x0c1a34, 10);
    p.text("DENIM", F_IMPACT, 60, 123, 66, 0xf5c518, 200, 0, 0x0c1a34, 8);
  });
  T([&](Paint &p) {
    wGrad(p, 0x2a0a14, 0x8a5a1c, 0, 0, 246, 500);
    for (int i = 0; i < 30; i++) p.disc(0xffe8a0, 20 + (i * 61) % 210, 60 + (i * 97) % 420, 1.5f + i % 4, -1, .5f);
    p.poly(0xd8a040, {{58, 90}, {188, 90}, {200, 270}, {150, 300}, {96, 300}, {46, 270}});
    p.poly(0xf4d890, {{74, 104}, {100, 104}, {98, 286}, {62, 262}}, .7f);
    p.fill(0x2a1a10, 98, 300, 50, 58);
    p.disc(0xf0c860, 123, 376, 28);
    p.text("ECLAT", F_COPPER, 54, 123, 190, 0x3a1408, 120);
    p.text("DARE TO", F_COPPER, 26, 123, 456, 0xf7e2b0, 200);
    p.text("SPARKLE", F_COPPER, 34, 123, 426, 0xf7e2b0, 210);
    p.text("eau de parfum", F_BRUSH, 30, 123, 46, 0xf7e2b0, 200);
  });
  T([&](Paint &p) {
    p.all(0xf0641a);
    star(p, 0xf58a3a, 123, 280, 260, 16, .55f);
    wShoe(p, 118, 210, 1.02f, 0xf4f4f0, 0x101418);
    p.text("HANGTIME", F_IMPACT, 64, 123, 432, 0xffffff, 226, 0, 0x101418, 9);
    p.text("COURT SHOES", F_COND, 32, 123, 380, 0x101418, 210);
    p.text("HANG AROUND", F_COND, 40, 123, 120, 0xffffff, 220);
    p.text("UP THERE.", F_COND, 40, 123, 76, 0xffffff, 220);
  });
  T([&](Paint &p) {
    p.all(0xd8143a);
    wFace(p, 123, 340, 1.45f, 0xf0c8a8, 0x241010, 0xb00820);
    p.poly(0x1a1014, {{90, 40}, {156, 40}, {156, 120}, {90, 120}});
    p.poly(0xd8a840, {{96, 120}, {150, 120}, {150, 156}, {96, 156}});
    p.poly(0xe01830, {{102, 156}, {144, 156}, {144, 190}, {102, 214}});
    p.text("VAMP", F_IMPACT, 66, 52, 110, 0xffffff, 200, 0, 0, 0, PI / 2);
    p.text("RED No. 9", F_IMPACT, 40, 200, 120, 0xffffff, 200, 0, 0, 0, PI / 2);
  });
  T([&](Paint &p) {
    wGrad(p, 0x3a1008, 0xe8641a, 0, 0, 246, 500);
    for (int i = 0; i < 4; i++) {
      float x = 30 + i * 62;
      p.poly(0x1a0c08, {{x - 20, 150}, {x + 22, 150}, {x + 16, 250}, {x + 30, 330}, {x + 10, 300}, {x - 8, 310}, {x - 26, 350}, {x - 14, 250}});
      p.disc(0x1a0c08, x, 326, 15);
      p.line(0xc8c8c0, x + 28, 330, x + 6, 392, 7);
      p.fill(0xc8c8c0, x - 8, 388, 26, 13);
    }
    p.fill(0x3a4048, 0, 126, 246, 24);
    for (int i = 0; i < 12; i++) p.disc(0xb8bcc0, 12 + i * 21, 138, 6);
    p.text("RIVETS!", F, 78, 123, 440, 0xffe04a, 230, 0, 0x1a0c08, 10);
    p.text("THE HIGH STEEL MUSICAL", F_COND, 24, 123, 88, 0xffffff, 226);
    p.text("NOW IN ITS 6TH YEAR", F_COND, 24, 123, 54, 0xffe04a, 226);
  });
  T([&](Paint &p) {
    wGrad(p, 0x14143a, 0x3a2a7a, 0, 0, 246, 500);
    p.disc(0xf4ecc8, 168, 350, 52);
    p.disc(0x352674, 148, 362, 46);
    wCity(p, 0x08081c, 0xf5c518, 60, 190, 4);
    p.poly(0x08081c, {{88, 60}, {118, 60}, {116, 190}, {124, 210}, {80, 210}, {88, 190}});
    p.disc(0x08081c, 102, 226, 13);
    p.fill(0x08081c, 84, 234, 36, 5);
    p.fill(0x08081c, 90, 236, 24, 16);
    p.text("MIDNIGHT", F_COPPER, 48, 123, 452, 0xffffff, 226);
    p.text("ON MERCER", F_COPPER, 34, 123, 412, 0xf0d890, 210);
    p.text("a jazz love story", F_BRUSH, 32, 123, 28, 0xffffff, 220);
  });
  T([&](Paint &p) {
    p.all(0xf2ead6);
    wFace(p, 123, 290, 1.2f, 0xfaf4e6, 0x8a1a2a, 0xd0204a);
    for (int i = 0; i < 14; i++) {
      float a = TAU * i / 14;
      p.poly(i & 1 ? 0xffffff : 0xd8d0b8,
             {{123 + cosf(a) * 92, 290 + sinf(a) * 108},
              {123 + cosf(a + .3f) * 128, 290 + sinf(a + .3f) * 140},
              {123 + cosf(a + .5f) * 90, 290 + sinf(a + .5f) * 106}},
             .9f);
    }
    p.fill(0x8a1a2a, 0, 0, 246, 132);
    p.text("THE PAPER", F_ROCK, 40, 123, 98, 0xf2ead6, 226);
    p.text("HEIRESS", F_ROCK, 50, 123, 48, 0xf2ead6, 226);
    p.text("\"FOLDS YOU UP!\"", F_COND, 28, 123, 470, 0x8a1a2a, 220);
  });
  T([&](Paint &p) {
    p.all(0x0c0e14);
    p.poly(0xf5e018, {{150, 470}, {70, 260}, {120, 268}, {92, 90}, {196, 316}, {140, 306}, {190, 470}});
    p.text("VOLTAGE", F_IMPACT, 66, 123, 250, 0xffffff, 230, 0, 0x0c0e14, 12);
    p.text("TWICE THE CAFFEINE", F_COND, 24, 123, 60, 0xf5e018, 226);
    p.text("HALF THE SENSE", F_COND, 24, 123, 32, 0xffffff, 226);
  });
  T([&](Paint &p) {
    wGrad(p, 0xf7a8c8, 0x9adcf0, 0, 0, 246, 500);
    p.poly(0xd89a50, {{70, 230}, {176, 230}, {123, 40}});
    for (int i = 0; i < 6; i++) p.line(0xa86a28, 84 + i * 16, 226, 118 + i * 3, 70, 2.5f);
    p.disc(0xf4e6c8, 90, 268, 50);
    p.disc(0x6a3a20, 158, 272, 50);
    p.disc(0xf28aa8, 123, 336, 52);
    p.disc(0xd01830, 130, 396, 15);
    p.line(0x2a6a2a, 130, 408, 146, 434, 4);
    p.text("DOUBLE DIP", F, 52, 123, 466, 0xd01860, 230, 0, 0xffffff, 8);
  });
  T([&](Paint &p) {
    wGrad(p, 0x2a7a8a, 0xf5d890, 0, 0, 246, 500);
    p.disc(0xf5f0d0, 180, 380, 34);
    wCity(p, 0x3a5a5a, 0xf5e8b0, 170, 90, 9);
    p.fill(0x1a5a6a, 0, 0, 246, 172);
    p.poly(0xf4f0e4, {{30, 120}, {216, 120}, {196, 88}, {50, 88}});
    p.fill(0xf4f0e4, 70, 120, 100, 26);
    p.fill(0xd8301f, 106, 146, 22, 34);
    p.text("SEE", F_ROCK, 50, 123, 452, 0x8a1a1a, 200);
    p.text("HOBOKEN", F_ROCK, 56, 123, 398, 0x8a1a1a, 226);
    p.text("FIRST", F_ROCK, 50, 123, 344, 0x8a1a1a, 200);
    p.text("12 MINUTES BY FERRY", F_COND, 24, 123, 40, 0xffffff, 226);
  });
  T([&](Paint &p) {
    p.all(0x101014);
    wGrad(p, 0x5a0808, 0x101014, 0, 120, 246, 200);
    for (float s : {-1.f, 1.f}) {
      p.disc(0xc8102a, 123 + s * 62, 250, 52, 46);
      p.disc(0xc8102a, 123 + s * 22, 236, 24, 20);
      p.fill(0xf4f0e4, 123 + s * 96 - 20, 226, 40, 46);
    }
    star(p, 0xffe04a, 123, 250, 46, 8, .5f);
    p.text("SLUGFEST", F_IMPACT, 60, 123, 440, 0xffe04a, 230);
    p.text("III", F_IMPACT, 60, 123, 378, 0xffffff, 200);
    p.text("KID COBALT vs THE BAKER", F_COND, 24, 123, 150, 0xffffff, 230);
    p.text("THE GARDEN * NOV 23", F_COND, 28, 123, 70, 0xffe04a, 230);
  });
  T([&](Paint &p) {
    wGrad(p, 0x1a3a7a, 0xb8e0f4, 0, 0, 246, 500);
    for (int i = 0; i < 26; i++) star(p, 0xffffff, 10 + (i * 53) % 230, 40 + (i * 89) % 440, 4 + i % 5, 6, .35f);
    p.poly(0xf4a8c0, {{70, 210}, {176, 210}, {144, 268}, {102, 268}});
    p.poly(0xf4d0b0, {{112, 268}, {134, 268}, {132, 330}, {114, 330}});
    p.disc(0xf4d0b0, 123, 346, 17);
    p.disc(0x4a2a1a, 123, 358, 18, 12);
    p.line(0xf4d0b0, 120, 316, 76, 384, 8);
    p.line(0xf4d0b0, 126, 316, 172, 384, 8);
    p.line(0xf4d0b0, 118, 212, 116, 104, 9);
    p.line(0xf4d0b0, 130, 212, 178, 160, 9);
    p.text("NUTCRACKER", F_COPPER, 40, 123, 460, 0xffffff, 230);
    p.text("ON WHEELS", F_COPPER, 34, 123, 422, 0xffffff, 200);
    p.text("HOLIDAY SEASON 2002", F_COND, 24, 123, 40, 0xffffff, 226);
  });
  static const char *BL[8] = {"ORPHEON", "BELVOIR", "MAJESTA", "HALCYON", "HOTEL", "PARKING", "VANDERLYN", "STEAKS"};
  static const unsigned BC[8][2] = {{0x8a1a1a, 0xffe8a0}, {0x14305a, 0xffffff}, {0x2a0a3a, 0xf5c8f0}, {0x0c3a2a, 0xffe04a},
                                    {0x101014, 0xff5040}, {0x1f4fae, 0xffffff}, {0x3a2408, 0xf5c050}, {0x7a1008, 0xfff0d0}};
  for (int i = 0; i < 8; i++)
    twBlade[i] = gAtlas.add(118, 500, [&](Paint &p) {
      p.all(BC[i][0]);
      p.frame(BC[i][1], 6, 4);
      int n = (int)strlen(BL[i]);
      for (int c = 0; c < n; c++) {
        char s[2] = {BL[i][c], 0};
        p.text(s, i == 4 ? F_IMPACT : F_ROCK, std::min(66.f, 440.f / n), 59, 500 - 34 - (c + .5f) * 432 / n, BC[i][1], 92);
      }
    });
  k = 0;
  auto Wd = [&](const std::function<void(Paint &)> &f) { twWide[k++] = gAtlas.add(500, 250, f); };
  Wd([&](Paint &p) {
    p.all(0xc8101c);
    p.poly(0xffffff, {{0, 40}, {500, 96}, {500, 74}, {0, 12}});
    wBottle(p, 62, 22, 1.3f, 0x3a1008, 0xffffff);
    p.text("Fizzwell", F_BRUSH, 128, 300, 156, 0xffffff, 360);
    p.text("COLA   *   SINCE 1911", F_COND, 28, 300, 66, 0x3a0408, 330);
  });
  Wd([&](Paint &p) {
    wGrad(p, 0xe8d8b0, 0x2a7ac8, 0, 0, 500, 250);
    p.poly(0xffffff, {{70, 118}, {330, 134}, {366, 126}, {330, 112}, {70, 102}});
    p.poly(0xd8dce0, {{190, 122}, {130, 40}, {158, 40}, {246, 120}});
    p.poly(0xffffff, {{90, 116}, {50, 176}, {76, 176}, {126, 118}});
    p.disc(0x8a9298, 186, 92, 18, 8);
    for (int i = 0; i < 16; i++) p.disc(0x2a4a6a, 120 + i * 13, 122 + i * .5f, 2.6f);
    p.text("ZEPHYR AIR", F_HELV, 52, 480, 212, 0xffffff, 330, 1);
    p.text("LISBON $299", F_IMPACT, 56, 484, 62, 0xd8301f, 300, 1);
  });
  Wd([&](Paint &p) {
    p.all(0xf5c21a);
    p.fill(0xd8201a, 0, 0, 500, 58);
    p.poly(0xffffff, {{60, 30}, {170, 30}, {188, 176}, {42, 176}});
    p.poly(0xd8201a, {{52, 90}, {178, 90}, {183, 134}, {47, 134}});
    p.text("NOODLES", F_IMPACT, 30, 115, 112, 0xffffff, 116);
    p.disc(0xf4e0a0, 115, 178, 74, 15);
    for (int i = 0; i < 7; i++) p.line(0xd8a850, 60 + i * 18, 178, 70 + i * 16, 184, 4);
    for (int i = 0; i < 3; i++) p.line(0xffffff, 80 + i * 34, 198, 90 + i * 34, 236, 7);
    p.text("STEAMY'S", F_IMPACT, 84, 340, 178, 0xd8201a, 290);
    p.text("3 MINUTES TO HAPPY", F_COND, 30, 340, 104, 0x3a1408, 290);
    p.text("JUST ADD WATER", F_COND, 36, 340, 30, 0xffffff, 280);
  });
  Wd([&](Paint &p) {
    p.all(0x1a7a3c);
    p.disc(0xe0a050, 126, 150, 96, 60);
    p.fill(0x1a7a3c, 20, 60, 220, 84);
    p.fill(0x4a8a2a, 28, 128, 196, 18);
    p.fill(0xf5c518, 36, 116, 180, 14);
    p.fill(0x5a2a14, 30, 88, 192, 30);
    p.fill(0xd8301f, 34, 76, 184, 13);
    p.poly(0xe0a050, {{30, 76}, {222, 76}, {206, 42}, {46, 42}});
    for (int i = 0; i < 16; i++) p.disc(0xf4e6c0, 60 + (i * 37) % 132, 168 + (i * 13) % 34, 3.4f, 2);
    p.text("BIG STACK", F, 72, 366, 172, 0xffffff, 250, 0, 0x0a3a1a, 8);
    p.text("BURGERS", F, 48, 366, 112, 0xf5c518, 240);
    p.text("OPEN ALL NIGHT", F_COND, 32, 366, 56, 0xffffff, 230);
  });
  Wd([&](Paint &p) {
    static const unsigned c[] = {0xd8201a, 0xf0641a, 0xf5c518, 0x1a9a4a, 0x1f5fd8, 0x6a2a9a};
    p.all(0x101014);
    for (int i = 0; i < 6; i++) p.poly(c[i], {{(float)i * 26, 0}, {(float)i * 26 + 26, 0}, {(float)i * 26 + 146, 250}, {(float)i * 26 + 120, 250}});
    p.text("LUMO", F_IMPACT, 118, 372, 160, 0xffffff, 230);
    p.text("FILM * 400", F_COND, 40, 372, 78, 0xf5c518, 220);
    p.text("COLOR YOU CAN HEAR", F_COND, 26, 372, 36, 0xffffff, 220);
  });
  Wd([&](Paint &p) {
    wGrad(p, 0x0a1a2a, 0x2a6a8a, 0, 0, 500, 250);
    wCity(p, 0x060c14, 0x9ae0f0, 40, 150, 21);
    p.fill(0x060c14, 0, 0, 500, 42);
    for (float x : {118.f, 176.f}) p.ring(0xffffff, x, 42, 22, 4);
    p.line(0xffffff, 118, 42, 140, 74, 4);
    p.line(0xffffff, 140, 74, 176, 42, 4);
    p.line(0xffffff, 140, 74, 164, 78, 4);
    p.line(0xf5c518, 140, 82, 158, 112, 13);
    p.line(0xf5c518, 156, 110, 172, 84, 7);
    p.disc(0xf4d0b0, 164, 126, 10);
    p.text("NIGHT COURIER", F_IMPACT, 66, 340, 176, 0xffffff, 300, 0, 0x060c14, 8);
    p.text("HE NEVER BRAKES.", F_COND, 32, 340, 122, 0xf5c518, 290);
    p.text("IN THEATERS NOVEMBER 15", F_COND, 26, 340, 24, 0xffffff, 300);
  });
  Wd([&](Paint &p) {
    p.all(0x1f4fd8);
    p.disc(0x3a6af0, 410, 125, 170);
    p.disc(0x5a8aff, 410, 125, 110);
    p.fill(0x20242a, 374, 36, 74, 160);
    p.fill(0x20242a, 432, 196, 12, 40);
    p.fill(0xb8e0a0, 384, 124, 54, 56);
    for (int i = 0; i < 12; i++) p.fill(0xc8ccd0, 384 + (i % 3) * 19, 48 + (i / 3) * 17, 15, 11);
    p.text("TELESTAR", F_HELV, 60, 176, 168, 0xffffff, 320);
    p.text("CAN EVERYBODY HEAR ME?", F_COND, 30, 176, 108, 0xf5e018, 320);
    p.text("200 MINUTES * $29.99", F_COND, 28, 176, 58, 0xffffff, 310);
  });
  Wd([&](Paint &p) {
    p.all(0xf0186a);
    for (int i = 0; i < 9; i++) p.ring(0xffffff, 400, 125, 14 + i * 16, i & 1 ? 2 : 6);
    p.text("THE BEAT", F_IMPACT, 96, 186, 162, 0xffffff, 330, 0, 0x101014, 10);
    p.text("88.3", F_IMPACT, 90, 186, 66, 0x101014, 300);
  });
  Wd([&](Paint &p) {
    p.all(0x0a1a18);
    p.disc(0xc8a050, 120, 125, 104);
    p.disc(0xf4f0e4, 120, 125, 88);
    for (int i = 0; i < 12; i++) {
      float a = TAU * i / 12;
      p.line(0x101014, 120 + cosf(a) * 70, 125 + sinf(a) * 70, 120 + cosf(a) * 82, 125 + sinf(a) * 82, i % 3 ? 3 : 7);
    }
    p.line(0x101014, 120, 125, 160, 160, 7);
    p.line(0x101014, 120, 125, 90, 178, 5);
    p.line(0xc8102a, 120, 125, 120, 52, 2);
    p.text("MERIDIAN", F_COPPER, 56, 360, 158, 0xe8c878, 250);
    p.text("GENEVE * PARIS * PARAMUS", F_COPPER, 20, 360, 108, 0xe8c878, 250);
  });
  Wd([&](Paint &p) {
    p.all(0x0c6a9a);
    star(p, 0x38b8e8, 390, 130, 190, 14, .6f);
    wBottle(p, 390, 20, 1.35f, 0x40e0a0, 0xffffff);
    p.text("SLAPSHOT", F_IMPACT, 84, 176, 166, 0xffffff, 320, 0, 0x06304a, 9);
    p.text("THE THIRST-AID DRINK", F_COND, 32, 176, 96, 0xf5e018, 310);
  });
  Wd([&](Paint &p) {
    p.all(0x3a1a5a);
    wGrad(p, 0x7a2a6a, 0x2a1040, 0, 0, 500, 250);
    wFace(p, 398, 118, 1.15f, 0xe8b890, 0x5a4a3a, 0xa04040);
    p.poly(0x14141c, {{320, 0}, {476, 0}, {448, 52}, {348, 52}});
    p.text("UP TOO LATE", F, 62, 166, 184, 0xffe04a, 300);
    p.text("TALK * MUSIC * MONKEYS", F_COND, 26, 166, 128, 0xffffff, 300);
    p.text("WITH BUDDY MALONE", F_COND, 30, 166, 76, 0xffe04a, 300);
    p.text("WEEKNIGHTS 1:35", F_COND, 28, 166, 38, 0xffffff, 290);
  });
  Wd([&](Paint &p) {
    p.all(0x103a2a);
    p.frame(0xd8b050, 10, 5);
    p.poly(0xd8b050, {{40, 70}, {180, 70}, {180, 84}, {40, 84}});
    for (int i = 0; i < 5; i++) p.fill(0xd8b050, 50 + i * 27.f, 84, 13, 74);
    p.poly(0xd8b050, {{34, 160}, {186, 160}, {110, 204}});
    p.text("KNICKERBOCKER", F_COPPER, 40, 336, 156, 0xf0e0b0, 270);
    p.text("TRUST", F_COPPER, 52, 336, 104, 0xf0e0b0, 250);
    p.text("YOUR MONEY. OUR VAULT.", F_HELV, 18, 336, 60, 0xf0e0b0, 260);
  });
  static const char *SH[16][2] = {{"RIVETS!", "THE HIGH STEEL MUSICAL * 6TH YEAR"},    {"MIDNIGHT ON MERCER", "\"SMOKY AND SPLENDID\""},
                                  {"THE PAPER HEIRESS", "WINNER * 4 GOLDEN CURTAINS"}, {"HELLO, HOBOKEN!", "A NEW OLD-FASHIONED MUSICAL"},
                                  {"COPPER & LACE", "A DRAMA IN THREE ACTS"},          {"LAST CALL AT LUIGI'S", "THE LONG-RUNNING COMEDY"},
                                  {"SIDEWALK SERENADE", "MATINEES WED SAT SUN"},       {"THE GREAT GASKET", "OPENS NOVEMBER 14"},
                                  {"TWO-DOLLAR TANGO", "STANDING ROOM ONLY"},          {"HOUSE OF CARDIGANS", "FINAL WEEKS"},
                                  {"NIGHT COURIER", "NOW SHOWING ON 8 SCREENS"},       {"THE UNDERSTUDY", "TONIGHT AT 8"},
                                  {"WAX HALL OF FAME", "OVER 200 LIFELIKE LEGENDS"},   {"THE GARDEN", "TONIGHT 7:30 * CITY FIVE vs JERSEY"},
                                  {"GRAND ARCADE", "GAMES * PRIZES * OPEN LATE"},      {"JAZZ CELLAR", "SETS AT 9 AND 11"}};
  for (int i = 0; i < 16; i++)
    twShow[i] = gAtlas.add(500, 110, [&](Paint &p) {
      static const unsigned bg[] = {0xfaf4e0, 0x14142a, 0xfaf4e0, 0xc81a24}, fg[] = {0xc01420, 0xffe04a, 0x14142a, 0xffffff};
      int c = i == 13 ? 1 : i % 4;
      p.all(bg[c]);
      p.text(SH[i][0], i % 3 == 0 ? F_IMPACT : i % 3 == 1 ? F : F_ROCK, 62, 250, 68, fg[c], 470);
      p.text(SH[i][1], F_COND, 24, 250, 20, c == 1 || c == 3 ? 0xffffff : 0x202024, 460);
    });
  twTick[0] = gAtlas.add(2040, 44, [&](Paint &p) {
    p.all(0x080604);
    p.text("* SKATER GRINDS NINE-STAIR ON 47TH STREET, CROWD GOES WILD * HUDSON BRIDGE: HEAVY WESTBOUND, 25 MINUTES * PIGEONS DECLINE TO COMMENT *", F_COND,
           38, 1020, 22, 0xffa820, 2020);
  });
  twTick[1] = gAtlas.add(2040, 44, [&](Paint &p) {
    p.all(0x080604);
    p.text("* CABS SCARCE IN RAIN, SAYS EVERYONE * FIZZWELL UP 1 1/4 * TELESTAR DOWN 3/8 * CITY FIVE 98, JERSEY 97 IN OVERTIME * TOMORROW: SUNNY, HIGH 58 *",
           F_COND, 38, 1020, 22, 0xffa820, 2020);
  });
  auto carve = [&](const char *s, unsigned bg, unsigned hi) {
    return gAtlas.add(2040, 60, [&](Paint &p) {
      p.all(bg);
      p.text(s, F_COPPER, 44, 1021, 28, hi, 1980);
      p.text(s, F_COPPER, 44, 1020, 30, 0x3a342a, 1980);
    });
  };
  twCarve[0] =
      carve("NEITHER SNOW NOR RAIN NOR HEAT NOR GLOOM OF NIGHT STAYS THESE COURIERS FROM THE SWIFT COMPLETION OF THEIR APPOINTED ROUNDS", 0xc4b9a2, 0xe0d6c0);
  twCarve[1] = carve("THE CITY LIBRARY * MDCCCCXI * FOR ALL WHO WISH TO READ * FREE TO THE PEOPLE", 0xd2ccbe, 0xeae4d6);
  twCarve[2] = carve("HALLORAN & CO. * DRY GOODS * SINCE 1902 * EVERYTHING FOR EVERYBODY * HALLORAN & CO.", 0xa89878, 0xc8b898);
  auto name = [&](int i, const char *s, const char *f, unsigned bg, unsigned fg, bool clear) {
    twName[i] = gAtlas.add(1016, 130, [&](Paint &p) {
      if (!clear) {
        p.all(bg);
        p.frame(fg, 7, 4);
      }
      p.text(s, f, 104, 508, 65, fg, 960, 0, bg, clear ? 10 : 0);
    });
  };
  name(0, "HALLORAN'S", F_ROCK, 0x5a1418, 0xf5d890, false);
  name(1, "THE GARDEN", F_IMPACT, 0x14203a, 0xffffff, false);
  name(2, "BUS TERMINAL", F_HELV, 0x14305a, 0xffffff, false);
  name(3, "UNITED STATES POST OFFICE", F_COPPER, 0x3a3020, 0xc8a050, true);
  name(4, "CONVENTION CENTER", F_HELV, 0x101418, 0xe8f0f4, true);
  name(5, "THE BIGGEST STORE ON EARTH", F, 0x8a1a20, 0xfff0d0, false);
  name(6, "TICKETS", F_IMPACT, 0xd8101c, 0xffffff, false);
  name(7, "EMPIRE", F_COPPER, 0x2a2620, 0xe8d8a8, true);
  name(8, "MEGASTORE", F_IMPACT, 0xd8101c, 0xffffff, false);
  name(9, "MAIL TRUCKS ONLY", F_COND, 0xf5c518, 0x141414, false);
  for (int i = 0; i < 4; i++)
    twWin[i] = gAtlas.add(500, 250, [&](Paint &p) {
      static const unsigned a[] = {0x6a1a2a, 0x1a3a5a, 0x3a5a2a, 0x5a3a6a}, b[] = {0xf5d0a0, 0xe0f0ff, 0xf5e8a0, 0xffd8e8};
      wGrad(p, a[i], b[i], 0, 0, 500, 250);
      p.fill(0x3a2a1c, 0, 0, 500, 22);
      for (int m = 0; m < 4; m++) {
        float x = 70 + m * 118;
        unsigned c = hex(rgb(a[(i + m) & 3]) * (m & 1 ? 1.6f : 1.1f));
        p.fill(0xe8d8c0, x - 5, 22, 10, 60);
        p.poly(c, {{x - 34, 40}, {x + 34, 40}, {x + 18, 126}, {x + 26, 176}, {x - 26, 176}, {x - 18, 126}});
        p.line(c, x - 24, 168, x - 38, 118, 11);
        p.line(c, x + 24, 168, x + 42, 130, 11);
        p.disc(0xf0dcc0, x, 200, 13, 17);
        p.fill(0xf0dcc0, x - 5, 172, 10, 16);
      }
      p.text(i == 0 ? "FALL 2002" : i == 1 ? "COATS" : i == 2 ? "SALE 30% OFF" : "EVENING", F_COPPER, 24, 250, 234, 0xffffff, 300);
      for (int s = 0; s < 6; s++) p.disc(0xffffff, 40 + s * 84, 246, 26, 10, .5f);
    });
  for (int i = 0; i < 2; i++)
    twDoor[i] = gAtlas.add(500, 250, [&](Paint &p) {
      wGrad(p, i ? 0x7a4a1a : 0x8a3a1a, 0xffe0a0, 0, 0, 500, 250);
      for (int q = 0; q < 5; q++) {
        p.disc(0xfff4d0, 50 + q * 100, 214, 16);
        p.fill(0x5a1a14, q * 100.f, 0, 100, 44);
      }
      for (int d = 0; d < 6; d++) {
        float x = d * 83.3f;
        p.fill(0xb8862a, x, 0, 9, 250);
        p.fill(0xb8862a, x + 74, 0, 9, 250);
        p.fill(0xb8862a, x, 0, 83, 20);
        p.fill(0xb8862a, x, 192, 83, 10);
        p.fill(0xb8862a, x, 240, 83, 10);
        p.fill(0xf5d890, x + (d & 1 ? 14 : 62), 78, 7, 66);
      }
    });
  twWork[0] = gAtlas.add(246, 120, [&](Paint &p) {
    p.all(0xf0641a);
    p.frame(0x141414, 6, 4);
    p.text("RAMP CLOSED", F_COND, 42, 123, 78, 0x141414, 220);
    p.text("NO STUNTS", F_COND, 36, 123, 36, 0x141414, 210);
  });
  twWork[1] = gAtlas.add(246, 120, [&](Paint &p) {
    for (int i = -2; i < 9; i++) p.poly(i & 1 ? 0xf5c518 : 0x141414, {{i * 40.f, 0}, {i * 40.f + 40, 0}, {i * 40.f + 100, 120}, {i * 40.f + 60, 120}});
  });
  twWork[2] = gAtlas.add(246, 120, [&](Paint &p) {
    p.all(0xf5c518);
    p.frame(0x141414, 6, 4);
    p.text("CLEARANCE", F_COND, 40, 123, 82, 0x141414, 220);
    p.text("14 FT 0 IN", F_COND, 44, 123, 38, 0x141414, 220);
  });
  twWork[3] = gAtlas.add(246, 120, [&](Paint &p) {
    p.all(0x146a3a);
    p.text("ROOF PARKING", F_HELV, 30, 123, 84, 0xffffff, 226);
    p.poly(0xffffff, {{60, 30}, {150, 30}, {150, 16}, {190, 40}, {150, 64}, {150, 50}, {60, 50}});
  });
  twBus[0] = gAtlas.add(246, 120, [&](Paint &p) {
    p.all(0x14305a);
    p.text("GATES 1-34", F_HELV, 38, 123, 80, 0xffffff, 220);
    p.text("SUBURBS & POINTS WEST", F_HELV, 17, 123, 36, 0xf5c518, 226);
  });
  twBus[1] = gAtlas.add(246, 120, [&](Paint &p) {
    p.all(0x14305a);
    p.text("GATES 200-425", F_HELV, 32, 123, 80, 0xffffff, 226);
    p.text("NEW JERSEY VIA BRIDGE", F_HELV, 17, 123, 36, 0xf5c518, 226);
  });
  twBus[2] = gAtlas.add(246, 120, [&](Paint &p) {
    p.all(0x1a1a1e);
    for (int i = 0; i < 5; i++) {
      static const char *t[] = {"PARAMUS     5:15", "HACKENSACK  5:20", "WEEHAWKEN   5:25", "PASSAIC     5:40", "TEANECK     5:45"};
      p.text(t[i], F_VCR, 17, 10, 102 - i * 21, 0xffa820, 226, -1);
    }
  });
  twYear = gAtlas.add(500, 200, [&](Paint &p) { p.text("2003", F_IMPACT, 210, 250, 100, 0xffe8b0, 480, 0, 0x5a3a10, 22); });
  twClock = gAtlas.add(246, 246, [&](Paint &p) {
    p.disc(0x3a3020, 123, 123, 122);
    p.disc(0xf6f0dc, 123, 123, 110);
    static const char *n[] = {"XII", "I", "II", "III", "IIII", "V", "VI", "VII", "VIII", "IX", "X", "XI"};
    for (int i = 0; i < 12; i++) {
      float a = PI / 2 - TAU * i / 12;
      p.text(n[i], F_COPPER, 26, 123 + cosf(a) * 88, 123 + sinf(a) * 88, 0x1a1410, 60, 0, 0, 0, a - PI / 2);
    }
    p.line(0x1a1410, 123, 123, 123 + 46, 123 - 18, 9);
    p.line(0x1a1410, 123, 123, 123 + 66, 123 + 38, 6);
    p.disc(0x1a1410, 123, 123, 9);
  });
  twGate = gAtlas.add(246, 246, [&](Paint &p) {
    for (int i = 0; i < 16; i++) {
      p.fill(i & 1 ? 0x7a7e80 : 0x8e9294, 0, i * 15.4f, 246, 15.4f);
      p.fill(0x5a5e60, 0, i * 15.4f, 246, 2.5f);
    }
    p.text("NO PARKING", F_COND, 34, 123, 170, 0xc21d1d, 210);
    p.text("ACTIVE DRIVEWAY 24 HRS", F_COND, 20, 123, 136, 0xc21d1d, 220);
    for (int i = -1; i < 9; i++) p.poly(i & 1 ? 0xf5c518 : 0x1a1a1a, {{i * 34.f, 0}, {i * 34.f + 34, 0}, {i * 34.f + 54, 20}, {i * 34.f + 20, 20}});
  });
  twBag = gAtlas.add(500, 610, [&](Paint &p) {
    p.all(0x8a1a20);
    wGrad(p, 0x6a1016, 0xb0242c, 0, 0, 500, 610);
    p.ring(0xe8d8a8, 250, 560, 90, 12);
    p.fill(0xa01c24, 60, 0, 380, 540);
    p.poly(0x7a1218, {{440, 0}, {500, 30}, {500, 560}, {440, 540}});
    p.text("Halloran's", F_BRUSH, 110, 250, 330, 0xf5d890, 360);
    p.line(0xf5d890, 90, 262, 410, 262, 4);
    p.text("34TH STREET", F_COPPER, 38, 250, 220, 0xf5d890, 340);
    p.text("SHOP TILL 9", F_COPPER, 30, 250, 90, 0xf5d890, 320);
  });
  twFlag = gAtlas.add(120, 470, [&](Paint &p) {
    p.all(0x8a1a20);
    p.frame(0xe8d8a8, 5, 5);
    p.text("Halloran's", F_BRUSH, 76, 60, 235, 0xf5d890, 400, 0, 0, 0, PI / 2);
  });
  k = 12;
  Wd([&](Paint &p) {
    p.all(0xb8e02a);
    for (int i = 0; i < 40; i++) p.disc(0xa4cc1c, (i * 137) % 500, (i * 71) % 250, 16);
    p.text("GIZMO-BARN.COM", F, 62, 250, 176, 0x14142a, 470, 0, 0xffffff, 8);
    p.fill(0x14142a, 60, 56, 380, 62);
    p.text("STILL IN BUSINESS!", F_IMPACT, 46, 250, 86, 0xb8e02a, 350);
    p.text("SOMEHOW", F_COND, 24, 250, 30, 0x14142a, 300);
  });
  Wd([&](Paint &p) {
    wGrad(p, 0x0a1a4a, 0x2a5ac8, 0, 0, 500, 250);
    wCity(p, 0x081236, 0x9ab8ff, 0, 120, 33);
    wFace(p, 76, 120, .84f, 0xf0c8a8, 0xd8b060, 0xc02030);
    wFace(p, 424, 120, .84f, 0xa87048, 0x1a1210, 0x8a3030);
    p.poly(0xc02030, {{30, 0}, {124, 0}, {106, 56}, {46, 56}});
    p.poly(0x3a3f4a, {{376, 0}, {472, 0}, {452, 56}, {396, 56}});
    p.text("NEWS", F_HELV, 62, 250, 206, 0xffffff, 230);
    p.ring(0xffffff, 250, 126, 40, 7);
    p.text("9", F_IMPACT, 66, 250, 126, 0xffe04a, 60);
    p.text("FIRST. MOSTLY.", F_COND, 28, 250, 50, 0xffffff, 200);
  });
  Wd([&](Paint &p) {
    p.all(0xf58a1a);
    p.fill(0xffd84a, 0, 0, 500, 74);
    for (int i = 0; i < 2; i++) {
      float x = 96, y = 96 + i * 74;
      p.disc(0xe0a050, x, y, 84, 25);
      p.disc(0xb8381c, x, y + 11, 92, 15);
      for (int q = 0; q < 8; q++) p.line(0xf5e018, x - 72 + q * 19, y + 8, x - 62 + q * 19, y + 19, 5);
    }
    p.poly(0xf4f0e8, {{206, 40}, {250, 40}, {260, 150}, {196, 150}});
    p.poly(0xff9a50, {{204, 60}, {252, 60}, {258, 136}, {198, 136}});
    p.line(0xd8201a, 232, 140, 252, 206, 7);
    p.text("PAPAYA", F_ROCK, 60, 380, 186, 0x1a5a2a, 220);
    p.text("PALACE", F_ROCK, 60, 380, 126, 0x1a5a2a, 220);
    p.text("2 FRANKS + DRINK $1.95", F_COND, 32, 380, 38, 0x8a1a10, 230);
  });
  Wd([&](Paint &p) {
    wGrad(p, 0x20242a, 0x5a626c, 0, 0, 500, 250);
    p.fill(0xc0c4c8, 34, 66, 210, 46);
    p.fill(0x14181c, 60, 84, 100, 10);
    p.fill(0x30e060, 186, 82, 44, 14);
    p.disc(0xe8ecf0, 140, 172, 60);
    p.disc(0x9ab0d8, 140, 172, 46, -1, .7f);
    p.disc(0x5a626c, 140, 172, 11);
    p.text("GOLDFINCH", F_HELV, 44, 370, 196, 0xf5c518, 240);
    p.text("DVD $179", F_IMPACT, 74, 370, 120, 0xffffff, 240);
    p.text("THROW OUT YOUR TAPES", F_COND, 26, 370, 50, 0xf5c518, 236);
  });
  twPort = gAtlas.add(500, 250, [&](Paint &p) {
    p.all(0xe8ecee);
    for (int i = 0; i < 5; i++) p.fill(0x2a5a8a, 0, 26 + i * 7.f, 500, 3);
    p.text("SKATE EXPO '02", F_IMPACT, 74, 250, 176, 0x14305a, 470);
    p.text("BOARDS * BIKES * BOOTHS 1-900", F_COND, 32, 250, 110, 0xd8301f, 470);
    p.text("OCT 18 - 27  HALLS A B C", F_COND, 28, 250, 76, 0x14305a, 470);
  });
  twCup = gAtlas.add(500, 250, [&](Paint &p) {
    p.all(0xfaf6ea);
    p.fill(0xd8201a, 0, 0, 500, 40);
    p.fill(0xd8201a, 0, 214, 500, 36);
    for (int i = 0; i < 2; i++) {
      p.text("STEAMY'S", F_IMPACT, 62, 125 + i * 250, 146, 0xd8201a, 230);
      p.text("NOODLES", F_IMPACT, 40, 125 + i * 250, 82, 0x2a1408, 220);
    }
  });
  static const char *PO[8] = {"KNICKERBOCKER TRUST",  "ZEPHYR AIR LINES", "MERIDIAN JEWELERS", "THE COFFEE EXCHANGE",
                              "HALSTED & SONS SHOES", "CORTLAND CAMERA",  "BARTLEBY BOOKS",    "PENNINGTON'S OYSTER BAR"};
  for (int i = 0; i < 8; i++)
    twPosh[i] = gAtlas.add(500, 57, [&](Paint &p) { p.text(PO[i], i & 1 ? F_HELV : F_COPPER, 40, 250, 28, i % 3 ? 0xf0dca0 : 0xf4f0e8, 486); });
  Mesh g;
  MB m(&g);
  wCrown(m, true);
  wGlowMesh.upload(g);
}
