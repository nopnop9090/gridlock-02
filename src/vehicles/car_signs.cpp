// GRIDLOCK '02 - lettering for vehicles
#include "vehicles/car_signs.h"

#include <cmath>
#include <string>

#include "platform/paint.h"
#include "core/math.h"
#include "core/random.h"
#include "render/paint.h"

std::string CarSigns::serial(Rng &r, const char *f) {
  std::string s;
  for (; *f; f++) s += *f == 'A' ? (char)"ABCDEFGHJKLMNPRSTUVWXYZ"[r.i(23)] : *f == '0' ? (char)('0' + r.i(10)) : *f;
  return s;
}

void CarSigns::paint() {
  Rng r(2002);
  auto &A = gAtlas;
  for (int i = 0; i < 4; i++)
    truck[i] = A.add(800, 360, [&](Paint &p) {  // box truck sides
      if (i == 0) {
        p.all(0xf4f2ea);
        p.poly(0x2f6a34, {{0, 0}, {800, 0}, {800, 70}, {420, 130}, {0, 84}});
        p.poly(0xe8b820, {{0, 84}, {420, 130}, {800, 70}, {800, 90}, {420, 156}, {0, 106}});
        p.text("CARUSO & SONS", F_ROCK, 92, 400, 262, 0xa81e1e, 740);
        p.text("FANCY PRODUCE  -  HUNTS POINT, BRONX  -  SINCE 1931", F_HELV, 26, 400, 190, 0x2a2a28, 740);
        for (int k = 0; k < 9; k++) {
          p.disc(k % 3 == 0 ? 0xd2341e : k % 3 == 1 ? 0xe58a1a : 0x9ab82a, 90 + k * 40, 62 + (k % 2) * 16, 24);
          p.disc(0xffffff, 82 + k * 40, 72 + (k % 2) * 16, 6, 5, .5f);
        }
        p.text("TEL 718-555-0144", F_COND, 40, 640, 44, 0xffffff, 280);
      } else if (i == 1) {
        p.all(0x14305c);
        p.poly(0xd8242a, {{0, 0}, {800, 0}, {800, 116}, {0, 72}});
        p.poly(0xffffff, {{0, 72}, {800, 116}, {800, 130}, {0, 86}});
        p.text("EMPIRE STATE", F_IMPACT, 118, 400, 268, 0xffffff, 740);
        p.text("MOVING & STORAGE", F_IMPACT, 62, 400, 178, 0xf2c21c, 700);
        p.text("5 BOROUGHS - 1 LOW RATE", F_COND, 40, 250, 34, 0xffffff, 400);
        p.text("212-555-0170", F_COND, 62, 630, 52, 0xffffff, 300);
      } else if (i == 2) {
        p.all(0xf2f4f6);
        for (int k = 0; k < 26; k++) p.disc(0x9ad0ea, 30 + r.f() * 740, 20 + r.f() * 120, 8 + r.f() * 22, -1, .5f);
        p.text("POLAR BRAND", F_FUTURA, 104, 400, 262, 0x1a5aa8, 740, 0, 0xffffff, 6);
        p.text("ICE CUBES  -  BLOCK ICE  -  DRY ICE", F_HELV, 36, 400, 180, 0x1a5aa8, 700);
        p.poly(0x2a7ac0, {{0, 0}, {800, 0}, {800, 40}, {560, 88}, {260, 60}, {0, 96}});
        p.text("KEEPING NEW YORK COOL", F_COND, 40, 400, 28, 0xffffff, 700);
      } else {
        p.all(0xe9e6dc);
        p.fill(0x5a2a16, 0, 0, 800, 104);
        p.fill(0xd89a30, 0, 104, 800, 12);
        p.text("Nonna Rosa's", F_BRUSH, 150, 400, 256, 0x7a1f16, 720);
        p.text("BREAD & ROLLS BAKED EVERY NIGHT", F_COPPER, 40, 400, 160, 0x3a2416, 720);
        p.text("ARTHUR AVENUE", F_COPPER, 52, 400, 52, 0xf2e2b8, 700);
      }
      if (i != 1) {
        unsigned tc[] = {0x18181a, 0x2a58c0, 0xb02a86, 0x1f8a4a};
        for (int k = 0; k < 2; k++)
          if (r.chance(.75f))
            p.text(r.chance(.5f)   ? "KROM"
                   : r.chance(.5f) ? "DUSK 5"
                                   : "ZEN2",
                   F_MARK, r.r(34, 64), r.r(110, 690), r.r(26, 60), tc[r.i(4)], 200, 0, 0, 0, r.r(-.15f, .15f));
      }
    });  // no box truck in this city stays clean for long
  for (int i = 0; i < 4; i++)
    busAd[i] = A.add(900, 190, [&](Paint &p) {
      if (i == 0) {
        p.all(0x101014);
        p.poly(0xd41e2c, {{520, 0}, {900, 0}, {900, 190}, {620, 190}});
        p.text("MIDNIGHT FARE", F_IMPACT, 104, 270, 112, 0xffffff, 480);
        p.text("IN THEATERS OCTOBER 18", F_COND, 34, 270, 38, 0xf2c21c, 460);
        p.text("HE KEPT THE METER RUNNING", F_COND, 40, 745, 96, 0xffffff, 250);
      } else if (i == 1) {
        p.all(0xf2b81c);
        p.text("ZIP COLA", F_FUTURA, 128, 250, 98, 0xb0141c, 460, 0, 0xffffff, 10);
        p.text("wake up, New York.", F_MARK, 64, 680, 98, 0x1a1a1a, 380);
      } else if (i == 2) {
        p.all(0x1c6ab8);
        p.text("BUZZLINE", F_HELV, 88, 240, 114, 0xffffff, 420);
        p.text("PAY AS YOU GO WIRELESS", F_COND, 34, 240, 44, 0xcfe8ff, 420);
        p.text("1000 NIGHT MINUTES. FREE.", F_COND, 58, 670, 96, 0xf2f050, 400);
      } else {
        p.all(0xf4f0e6);
        p.fill(0x7a1a4a, 0, 0, 20, 190);
        p.fill(0x7a1a4a, 880, 0, 20, 190);
        p.text("THE UNDERSTUDY", F_COPPER, 86, 450, 118, 0x7a1a4a, 800);
        p.text("A NEW MUSICAL  -  NOW IN PREVIEWS  -  W 45 ST", F_HELV, 30, 450, 44, 0x2a2a2a, 800);
      }
    });
  for (int i = 0; i < 4; i++)
    van[i] = A.add(500, 196, [&](Paint &p) {  // lettering only: the paint shows through
      if (i == 0) {
        p.text("BIG APPLE", F_IMPACT, 62, 250, 150, 0xc02018, 470, 0, 0xffffff, 5);
        p.text("LOCK & KEY - 24 HOURS", F_HELV, 34, 250, 92, 0x18181a, 470);
        p.text("212-555-0119", F_COND, 58, 250, 38, 0x18181a, 470);
      } else if (i == 1) {
        p.text("Hester St. Flowers", F_BRUSH, 78, 250, 138, 0x2a6a3a, 480);
        p.disc(0xd84a6a, 70, 50, 24);
        p.disc(0xf2c21c, 70, 50, 9);
        p.disc(0xe07a2a, 430, 50, 24);
        p.disc(0xf6e6a0, 430, 50, 9);
        p.text("WEDDINGS - EVENTS", F_HELV, 26, 250, 52, 0x22402a, 300);
      } else if (i == 2) {
        p.fill(0x1c5aa0, 0, 118, 500, 58);
        p.text("KOWALSKI PLUMBING", F_COND, 52, 250, 147, 0xffffff, 470);
        p.text("SEWER - DRAIN - BOILER", F_HELV, 32, 250, 84, 0x1c3a5a, 470);
        p.text("NYC LIC. 0772", F_HELV, 22, 250, 38, 0x1c3a5a, 470);
      } else {
        p.text("Metro Dispatch", F_FUTURA, 62, 250, 134, 0x18181a, 480);
        p.poly(0xe05a1a, {{20, 74}, {480, 74}, {466, 92}, {6, 92}});
        p.text("SAME DAY COURIER", F_HELV, 36, 250, 42, 0x18181a, 470);
      }
    });
  for (int i = 0; i < PLATES; i++)
    plate[i] = A.add(192, 96, [&](Paint &p) {  // New York 1986 white and 2001 blue bands, New Jersey fade, taxi and commercial
      bool nj = i == 5 || i == 10 || i == 13, taxi = i >= 14, old = i % 3 == 0;
      if (nj) {
        for (int k = 0; k < 96; k++) {
          vec3 c = lerp(rgb(0xf2d868), rgb(0xf6f2dc), k / 95.f);
          p.col(c);
          CGContextFillRect(p.g, CGRectMake(0, k, 192, 1));
        }
        p.text("NEW JERSEY", F_HELV, 17, 96, 84, 0x18181a, 150);
        p.text("Garden State", F_HELV, 13, 96, 10, 0x18181a, 150);
        p.text(serial(r, "AAA00A").c_str(), F_COND, 54, 96, 47, 0x18181a, 170);
      } else if (taxi) {
        p.all(0xf2b41c);
        p.text("NEW YORK", F_HELV, 17, 96, 84, 0x18181a, 150);
        p.text("T & L C", F_HELV, 13, 96, 10, 0x18181a, 150);
        p.text(serial(r, "0A00A").c_str(), F_COND, 54, 96, 47, 0x18181a, 170);
      } else if (old) {
        p.all(0xf4f2ec);
        p.text("NEW YORK", F_HELV, 18, 96, 84, 0xb01c24, 160);
        p.text(serial(r, "A0A 000").c_str(), F_COND, 52, 96, 40, 0x14285a, 172);
        p.poly(0xb01c24, {{92, 54}, {100, 54}, {96, 66}});
      } else {
        p.all(0xf2f2ee);
        p.fill(0x1c3a7a, 0, 72, 192, 24);
        p.fill(0x1c3a7a, 0, 0, 192, 18);
        p.fill(0xe0a828, 0, 69, 192, 3);
        p.text("NEW YORK", F_HELV, 18, 96, 84, 0xffffff, 160);
        p.text("THE EMPIRE STATE", F_HELV, 11, 96, 9, 0xffffff, 170);
        p.text(serial(r, "AAA 0000").c_str(), F_COND, 48, 96, 44, 0x14285a, 176);
      }
      p.frame(nj ? 0x6a6040 : 0x8a8a88, 1, 2);
      for (float x : {26.f, 166.f}) p.disc(0x3a3a3a, x, 86, 4);
    });
  crack = A.add(400, 256, [&](Paint &p) {
    CGContextClearRect(p.g, CGRectMake(0, 0, p.w, p.h));
    for (int c = 0; c < 2; c++) {
      vec2 o = c ? vec2{270, 150} : vec2{130, 110};
      for (int k = 0; k < 22; k++) {
        float a = TAU * k / 22 + r.r(-.1f, .1f), x = o.x, y = o.y, w = 2.6f;
        for (int s = 0; s < 9; s++) {
          float L = r.r(12, 30), nx = x + cosf(a) * L, ny = y + sinf(a) * L;
          p.line(0xe4ecec, x, y, nx, ny, w);
          x = nx;
          y = ny;
          a += r.r(-.25f, .25f);
          w *= .84f;
        }
      }
      for (int q = 1; q < 6; q++)
        for (int k = 0; k < 22; k++) {
          float a = TAU * k / 22, b = TAU * (k + 1) / 22, R = q * q * 4.2f + 8 + r.r(-3, 3);
          if (r.chance(.85f)) p.line(0xd4dede, o.x + cosf(a) * R, o.y + sinf(a) * R, o.x + cosf(b) * R, o.y + sinf(b) * R, 1.6f);
        }
      p.disc(0xf2f6f6, o.x, o.y, 11, 9, .9f);
    }
  });
  shard = A.add(400, 256, [&](Paint &p) {  // what stays in the frame when a window is gone
    CGContextClearRect(p.g, CGRectMake(0, 0, p.w, p.h));
    for (int e = 0; e < 4; e++) {
      bool h = e < 2;
      float L = h ? 400.f : 256.f;
      for (float a = 0; a < L;) {
        float w = r.r(12, 46), d = r.chance(.35f) ? r.r(3, 8) : r.r(10, 42);
        auto P = [&](float t, float q) { return h ? vec2{t, e ? 256 - q : q} : vec2{e == 3 ? 400 - q : q, t}; };
        vec2 x = P(a, 0), y = P(a + w, 0), z = P(a + w * r.r(.2f, .8f), d);
        p.poly(r.chance(.5f) ? 0x5f7a72 : 0x8aa49c, {{x.x, x.y}, {y.x, y.y}, {z.x, z.y}});
        a += w * r.r(.6f, 1.f);
      }
    }
  });
  dials = A.add(320, 110, [&](Paint &p) {
    p.all(0x0c0d0e);
    auto dial = [&](float x, float y, float R, int n, float a0, const char *u) {
      p.disc(0x151719, x, y, R);
      for (int i = 0; i <= n; i++) {
        float a = lerp(3.9f, -.76f, (float)i / n);
        p.line(i % 2 ? 0x8a9298 : 0xe8ecec, x + cosf(a) * R * .80f, y + sinf(a) * R * .80f, x + cosf(a) * R * .94f, y + sinf(a) * R * .94f,
               i % 2 ? 1.f : 2.2f);
      }
      p.line(0xe8501c, x, y, x + cosf(a0) * R * .78f, y + sinf(a0) * R * .78f, 2.6f);
      p.disc(0x2a2c2e, x, y, R * .14f);
      p.text(u, F_HELV, R * .22f, x, y - R * .45f, 0xb8c0c4);
    };
    dial(98, 54, 48, 14, 3.9f, "MPH");
    dial(214, 54, 48, 8, 3.7f, "RPM");
    dial(292, 80, 24, 4, 1.6f, "F");
    dial(292, 28, 24, 4, 2.2f, "C");
    dial(24, 28, 22, 4, 2.0f, "V");
    dial(24, 80, 22, 4, 1.2f, "OIL");
  });
  radio = A.add(160, 110, [&](Paint &p) {
    p.all(0x151618);
    p.fill(0x0a0b0c, 8, 62, 144, 40);
    p.fill(0x123a30, 40, 72, 80, 22);
    p.text("97.1", F_VCR, 18, 80, 83, 0x46f0b0);
    p.disc(0x2c2e30, 22, 82, 11);
    p.disc(0x2c2e30, 138, 82, 11);
    for (int i = 0; i < 6; i++) p.fill(0x34373a, 12 + i * 23.5f, 42, 19, 11);
    p.fill(0x0a0b0c, 8, 6, 144, 28);
    for (int i = 0; i < 3; i++) {
      p.disc(0x34373a, 34 + i * 46, 20, 11);
      p.line(0xd0d4d8, 34 + i * 46, 20, 34 + i * 46 + (i - 1) * 6, 29, 2);
    }
  });
  cabDoor = A.add(420, 200, [&](Paint &p) {
    p.text("NYC TAXI", F_COND, 74, 210, 158, 0x141414, 400);
    p.fill(0x141414, 30, 118, 360, 4);
    p.text("$2.00 INITIAL CHARGE", F_HELV, 25, 210, 98, 0x141414, 380);
    p.text("30c PER 1/5 MILE", F_HELV, 25, 210, 68, 0x141414, 380);
    p.text("20c PER 90 SEC STOPPED", F_HELV, 25, 210, 38, 0x141414, 380);
  });
  cabMedal = A.add(150, 70, [&](Paint &p) { p.text("7V36", F_COND, 66, 75, 35, 0x141414, 144); });
  for (int i = 0; i < 2; i++)
    cabRoof[i] = A.add(270, 80, [&](Paint &p) {
      p.all(0xf6f2e2);
      const char *no[] = {"7V36", "2K81"};
      p.text(no[i], F_COND, 74, 135, 40, 0x141414, 150);
      p.text("OFF", F_HELV, 21, 32, 52, 0xb03a1c, 56);
      p.text("DUTY", F_HELV, 21, 32, 28, 0xb03a1c, 56);
      p.text("OFF", F_HELV, 21, 238, 52, 0xb03a1c, 56);
      p.text("DUTY", F_HELV, 21, 238, 28, 0xb03a1c, 56);
    });
  for (int i = 0; i < 3; i++)
    cabAd[i] = A.add(330, 100, [&](Paint &p) {
      if (i == 0) {
        p.all(0x8a1424);
        p.text("CLUB VELOUR", F_FUTURA, 50, 165, 62, 0xf6d88a, 310);
        p.text("27TH & 11TH - LADIES FREE", F_COND, 26, 165, 22, 0xffffff, 310);
      } else if (i == 1) {
        p.all(0x18181c);
        p.text("THE UNDERSTUDY", F_COPPER, 40, 165, 62, 0xf2c21c, 310);
        p.text("NOW IN PREVIEWS", F_COND, 28, 165, 24, 0xffffff, 310);
      } else {
        p.all(0xf2f2ee);
        p.text("zip cola", F_FUTURA, 72, 165, 52, 0xb0141c, 310);
      }
    });
  copDoor = A.add(560, 200, [&](Paint &p) {
    p.text("POLICE", F_FUTURA, 96, 330, 140, 0x12306e, 440);
    p.text("CITY OF NEW YORK", F_HELV, 30, 330, 80, 0x12306e, 420);
    p.text("MIDTOWN WEST  -  CALL 911", F_HELV, 22, 330, 42, 0x12306e, 420);
    p.poly(0x12306e, {{18, 160}, {58, 178}, {98, 160}, {94, 84}, {58, 36}, {22, 84}});
    p.poly(0xe0b440, {{27, 153}, {58, 167}, {89, 153}, {86, 88}, {58, 48}, {30, 88}});
    p.disc(0x12306e, 58, 112, 23);
    p.text("NY", F_COPPER, 25, 58, 112, 0xf2e2a8);
  });
  copRear = A.add(400, 72, [&](Paint &p) { p.text("POLICE   0418", F_COND, 58, 200, 36, 0x12306e, 390); });
  copRoof = A.add(260, 110, [&](Paint &p) { p.text("0418", F_COND, 104, 130, 55, 0x18181a, 250); });
  busDest[0] = A.add(520, 74, [&](Paint &p) {
    p.all(0x080808);
    p.text("M42  CROSSTOWN - PIERS", F_VCR, 34, 260, 37, 0xffa81c, 500);
  });
  busDest[1] = A.add(520, 74, [&](Paint &p) {
    p.all(0x080808);
    p.text("M11  9 AV - ABINGDON SQ", F_VCR, 34, 260, 37, 0xffa81c, 500);
  });
  busDest[2] = A.add(520, 74, [&](Paint &p) {
    p.all(0x080808);
    p.text("M104  BROADWAY - 41 ST", F_VCR, 34, 260, 37, 0xffa81c, 500);
  });
  busNum = A.add(330, 74, [&](Paint &p) {
    p.text("METRO TRANSIT", F_HELV, 36, 165, 50, 0x14357a, 320);
    p.text("5127", F_COND, 28, 165, 16, 0x14357a, 100);
  });
  truckRear = A.add(300, 100, [&](Paint &p) {
    p.text("HOW'S MY DRIVING?", F_COND, 36, 150, 74, 0x18181a, 290);
    p.text("555-0100  UNIT 27", F_HELV, 24, 150, 32, 0x18181a, 290);
  });
  static const char *bn[] = {"REGAL", "Senator", "pico 1.6", "VESPER", "BANDIT", "TAMARACK", "Regent", "WORKHORSE"};
  static const char *bf[] = {F_COPPER, F_BRUSH, F_HELV, F_FUTURA, F_IMPACT, F_FUTURA, F_BRUSH, F_IMPACT};
  for (int i = 0; i < 8; i++) badge[i] = A.add(190, 40, [&](Paint &p) { p.text(bn[i], bf[i], i == 1 || i == 6 ? 40 : 30, 95, 20, 0xdfe3e6, 182); });
}
