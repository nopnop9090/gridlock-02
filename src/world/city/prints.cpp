// GRIDLOCK '02 - shop fascias, marquees, street names, road markings

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "platform/paint.h"
#include "core/math.h"
#include "core/random.h"
#include "render/paint.h"
#include "map/layout.h"
#include "world/kit.h"
#include "world/street/prop_meshes.h"

// ---- printed matter for the wider city: shop fascias, marquees, street names, road markings ----
const std::vector<Kit::Fascia> &Kit::fascias() {
  static const std::vector<Fascia> f = {{'d', "MIKE & TONY'S DELI", "HEROS * SALADS * COLD BEER", 0x0d5c36, 0xffffff, 0xf5c518, 0, 0},
                                        {'d', "44 GOURMET", "HOT BUFFET  SALAD BAR  24 HRS", 0x7a1420, 0xf7e27a, 0xf7e27a, 1, 5},
                                        {'d', "CURTAIN CALL DELI", "PASTRAMI * MATZO BALL SOUP", 0x1f3f9a, 0xffffff, 0xd8301f, 2, 3},
                                        {'d', "CORNER SMILES", "COFFEE  LOTTO  CIGARS  ICE", 0xf5c518, 0xb3141b, 0x0d5c36, 0, 0},
                                        {'d', "KIM'S FARM", "FRUIT * FLOWERS * JUICE BAR", 0x2a8a3c, 0xfff6e0, 0xf28a30, 3, 5},
                                        {'d', "EMPIRE GRILL & DELI", "BREAKFAST ALL DAY", 0xc21d1d, 0xffffff, 0xffffff, 0, 2},
                                        {'d', "NEW APPLE MARKET", "BEER * SODA * PHONE CARDS", 0xe8481f, 0xffe04a, 0x0d5c36, 0, 0},
                                        {'p', "RIZZO'S ORIGINAL", "PIZZA & PASTA SINCE 1959", 0x1a7a3c, 0xffffff, 0xc21d1d, 4, 3},
                                        {'p', "TWO GLOVES PIZZA", "SLICES  GARLIC KNOTS  CALZONE", 0xc21d1d, 0xffe04a, 0xffffff, 0, 0},
                                        {'p', "FAMOUS CARLO'S", "THE REAL FAMOUS ONE", 0xf4f0e4, 0xc21d1d, 0x1a7a3c, 4, 0},
                                        {'p', "HELL'S KITCHEN PIE CO", "COAL OVEN * WHOLE PIES", 0x1c1c20, 0xf28a30, 0xc21d1d, 1, 1},
                                        {'r', "SZECHUAN PALACE", "LUNCH SPECIAL $5.95", 0xb3141b, 0xf5c518, 0xf5c518, 5, 0},
                                        {'r', "EL COYOTE AZUL", "MEXICAN KITCHEN * MARGARITAS", 0x1f7ac0, 0xfff6e0, 0xf28a30, 4, 3},
                                        {'r', "BOMBAY GARDEN", "INDIAN BUFFET  TANDOORI", 0x7a2a4a, 0xf5c518, 0xf28a30, 5, 5},
                                        {'r', "SUSHI TORA", "SUSHI * NOODLES * SAKE", 0x18181c, 0xf4f0e4, 0xd8301f, 2, 4},
                                        {'r', "ATHENA DINER", "OPEN 24 HOURS * COCKTAILS", 0x1f5fae, 0xffffff, 0xc8ccd0, 3, 3},
                                        {'r', "CAFE DES ARTS", "BISTRO FRANCAIS", 0x5a1420, 0xf0e2c0, 0xc8a050, 5, 5},
                                        {'r', "THAI ORCHID 9", "PAD THAI * CURRY * DELIVERY", 0x4a2a7a, 0xffe9a8, 0x7ab040, 1, 5},
                                        {'r', "BIG SAL'S BBQ", "RIBS * CHICKEN * GREENS", 0x3a1c10, 0xf5a21c, 0xd8301f, 0, 1},
                                        {'r', "TAJ CURRY & KEBAB", "HALAL * TAXI DRIVERS WELCOME", 0x0d5c36, 0xf7e27a, 0xf7e27a, 0, 2},
                                        {'r', "LA HABANA", "COMIDAS CRIOLLAS  CAFE", 0xf2c21a, 0x8a1a1a, 0x1f5fae, 5, 0},
                                        {'r', "SEOUL HOUSE", "BARBECUE * KARAOKE UPSTAIRS", 0x20242c, 0xff8a5a, 0x3a7ac0, 1, 1},
                                        {'r', "O'MALLEY'S CHOP HOUSE", "STEAKS * OYSTERS * PINTS", 0x14301f, 0xe8d8a0, 0xc8a050, 5, 5},
                                        {'b', "THE RUSTY ANCHOR", "BAR * JUKEBOX * HAPPY HOUR 4-7", 0x16223a, 0xe8d8a0, 0xa8481f, 5, 1},
                                        {'b', "MCGINTY'S PUB", "KITCHEN OPEN LATE", 0x0f3a22, 0xf5c518, 0xf5c518, 5, 0},
                                        {'b', "RED ROOM", "COCKTAILS", 0x1a0c10, 0xff4a4a, 0xff4a4a, 1, 1},
                                        {'b', "FLANAGAN & DAUGHTER", "ALES * WHISKEY * DARTS", 0x2a1810, 0xe8c070, 0xc8a050, 5, 5},
                                        {'b', "SHOWBOAT SPORTS BAR", "20 SCREENS * WINGS 25c MONDAY", 0x1c1c22, 0xffe04a, 0xd8301f, 0, 2},
                                        {'b', "THE UNDERSTUDY", "PIANO BAR", 0x2a1440, 0xf0d8ff, 0xe5186f, 4, 1},
                                        {'y', "BLACK CAT COFFEE", "ESPRESSO * BAGELS * WRAPS", 0x141414, 0xf4ead0, 0xf28a30, 2, 4},
                                        {'y', "MIDTOWN BEAN CO.", "FRESH ROASTED DAILY", 0x3a2418, 0xf0dcb0, 0x7ab040, 3, 4},
                                        {'y', "H & J BAGELS", "HAND ROLLED * HOT ALL NIGHT", 0xf4f0e4, 0x1f3f9a, 0xd8301f, 0, 0},
                                        {'y', "MANGO MIKE'S", "FRANKS & TROPICAL DRINKS", 0xf28a30, 0xffffff, 0x1a7a3c, 0, 3},
                                        {'y', "SOUP OF THE DAY", "12 SOUPS * SALADS * BREAD", 0x7ab040, 0xffffff, 0x3a2418, 1, 5},
                                        {'y', "CORNER BAKE SHOP", "COOKIES * CAKES * CAPPUCCINO", 0xf7b8d0, 0x6a2a3a, 0xffffff, 4, 0},
                                        {'g', "9TH AVENUE FISH", "LIVE LOBSTER * WE STEAM", 0x1f7ac0, 0xffffff, 0xffffff, 0, 3},
                                        {'g', "BENEDETTO SAUSAGE", "PORK STORE  EST. 1932", 0xf4f0e4, 0xb3141b, 0x1a7a3c, 5, 0},
                                        {'g', "AEGEAN SPICE", "OLIVES * NUTS * COFFEE * FETA", 0x7a3a14, 0xf5c518, 0x1a7a3c, 3, 0},
                                        {'g', "GREEN VALLEY FOODS", "SUPERMARKET * OPEN 24 HOURS", 0x1a7a3c, 0xffffff, 0xf5c518, 0, 2},
                                        {'s', "I LOVE GIFTS NYC", "T-SHIRTS 5 FOR $10 * LUGGAGE", 0xffffff, 0xd8301f, 0x111111, 0, 0},
                                        {'s', "BIG CITY SOUVENIRS", "POSTCARDS * CAPS * STATUES", 0xe5186f, 0xffffff, 0xffe04a, 0, 3},
                                        {'s', "BROADWAY BAZAAR", "GIFTS  WATCHES  SUNGLASSES", 0x101a3a, 0xffe04a, 0xd8301f, 2, 1},
                                        {'s', "CROSSROADS GIFTS", "FILM * BATTERIES * UMBRELLAS", 0xf5c518, 0x111111, 0xd8301f, 0, 2},
                                        {'s', "GRAND SLAM CAPS", "JERSEYS * HATS * MEMORABILIA", 0x14284a, 0xffffff, 0xd8301f, 0, 3},
                                        {'v', "VIDEO VILLAGE", "DVD SALE $9.99 * VHS $2", 0x3a1a6a, 0xff70d0, 0x58f0d0, 0, 1},
                                        {'v', "8TH AVE VIDEO & GIFT", "MOVIES * TOYS * POSTERS", 0x1c1c22, 0xffe04a, 0xe5186f, 0, 1},
                                        {'v', "FUNLAND ARCADE", "GAMES * PINBALL * PHOTO BOOTH", 0x2a1a5a, 0x60ff90, 0xffe04a, 2, 1},
                                        {'e', "CITY CAMERA", "DIGITAL * LENSES * TAX FREE", 0xd8301f, 0xffffff, 0xf5c518, 0, 2},
                                        {'e', "UNCLE DAVE'S HI-FI", "STEREO * TV * DVD * CAR AUDIO", 0xffe04a, 0x1f3f9a, 0xd8301f, 0, 0},
                                        {'e', "WORLD OF PHONES", "UNLOCKED CELLS * REPAIR", 0x1f5fae, 0xffe04a, 0xffffff, 2, 5},
                                        {'e', "PC DOCTOR", "UPGRADES * CD BURNING * FAX", 0x58b0d0, 0x101a3a, 0xffffff, 0, 5},
                                        {'f', "STEIN & SONS FABRICS", "WHOLESALE * SILK * WOOL * LACE", 0xf0e6cc, 0x2c241c, 0xa8402c, 3, 0},
                                        {'f', "K & L BUTTON CO", "TRIMMINGS * ZIPPERS * BEADS", 0x2a4a7a, 0xffffff, 0xf5c518, 3, 0},
                                        {'f', "ROYAL TEXTILE CORP", "TO THE TRADE ONLY", 0x5a2a1a, 0xf4ead0, 0xc8a050, 5, 5},
                                        {'f', "7TH AVE LEATHER", "SKINS * HIDES * BY THE FOOT", 0x3a2412, 0xf0c050, 0xf0c050, 3, 1},
                                        {'f', "PARIS SEQUIN HOUSE", "IMPORTERS  BRIDAL  DANCE", 0x9a2a6a, 0xffffff, 0xf7b8d0, 4, 0},
                                        {'f', "ACE RIBBON & THREAD", "JOBBERS * CLOSEOUTS", 0xf5a21c, 0x1c1c22, 0x1c1c22, 0, 2},
                                        {'f', "MANNEQUIN WORLD", "DISPLAY * RACKS * HANGERS", 0x1c1c22, 0xf4f0e4, 0xe5186f, 2, 1},
                                        {'f', "GLOBAL FASHION INC", "LADIES DRESSES  WHOLESALE ONLY", 0xffffff, 0x9a2a6a, 0x9a2a6a, 0, 0},
                                        {'c', "STRUT", "MEN * WOMEN * DENIM", 0x0c0c10, 0xffffff, 0xffffff, 2, 1},
                                        {'c', "LUCILLE'S HATS", "FELT * STRAW * VELVET", 0xd8a8c0, 0x3a1a2a, 0xffffff, 4, 5},
                                        {'c', "HARRY'S SUIT CITY", "2 SUITS $199 * FREE ALTERATIONS", 0x14284a, 0xf5c518, 0xf5c518, 0, 2},
                                        {'c', "UPTOWN BRIDAL", "GOWNS * TUXEDO RENTAL", 0xf4f0ec, 0x8a7a9a, 0xc8a050, 4, 5},
                                        {'h', "SOLE BROTHERS", "SHOE REPAIR * SHINE * KEYS", 0x5a3418, 0xf0dcb0, 0xc8a050, 3, 0},
                                        {'h', "STEP LIVELY SHOES", "FAMOUS MAKERS 40% OFF", 0xd8301f, 0xffffff, 0xffffff, 1, 3},
                                        {'x', "HARBOR DRUGS", "PHARMACY * PHOTO * COSMETICS", 0x1f3f9a, 0xffffff, 0xd8301f, 1, 2},
                                        {'x', "BEEKMAN APOTHECARY", "PRESCRIPTIONS  SURGICAL SUPPLY", 0x1a5a4a, 0xf4ead0, 0xc8a050, 5, 5},
                                        {'x', "VALUE WAY PHARMACY", "VITAMINS * CARDS * SNACKS", 0xd8301f, 0xffffff, 0x1f3f9a, 0, 2},
                                        {'o', "QUICK BROWN FOX COPIES", "PRINTING * RESUMES * BINDING", 0xf28a30, 0x1c1c22, 0xffffff, 1, 5},
                                        {'o', "ATLANTIC TRAVEL", "CARIBBEAN $299  LONDON $349", 0x58b0d0, 0xffffff, 0xf5c518, 1, 3},
                                        {'o', "MANHATTAN MAIL & BOX", "SHIPPING * NOTARY * MAILBOXES", 0x2a4a7a, 0xf5c518, 0xf5c518, 0, 5},
                                        {'o', "STANDARD STATIONERS", "PENS * TONER * CALENDARS", 0x3a5a3a, 0xf4ead0, 0xf4ead0, 3, 0},
                                        {'j', "DIAMOND ROW EXCHANGE", "WE BUY GOLD * 60 DEALERS", 0x101014, 0xf0d070, 0xf0d070, 5, 1},
                                        {'j', "WEISS WATCH REPAIR", "BATTERIES * BANDS * CRYSTALS", 0x4a1020, 0xf0dcb0, 0xc8a050, 3, 5},
                                        {'l', "SWAN CLEANERS", "SAME DAY * TAILOR ON PREMISES", 0x2f8fd0, 0xffffff, 0xffffff, 4, 4},
                                        {'l', "PRINCE ST LAUNDRY", "SHIRTS 99c * WASH & FOLD", 0xf4f0e4, 0x2f8fd0, 0xe5186f, 0, 3},
                                        {'n', "SALON MIRAGE", "CUT * COLOR * BLOWOUT", 0x26262c, 0xe8c8d8, 0xd8a8c0, 2, 1},
                                        {'n', "JENNY NAIL SPA", "MANICURE $8 * WALK IN", 0xe07ad0, 0xffffff, 0xffffff, 4, 5},
                                        {'n', "COLUMBUS CUTS", "BARBERS * NO WAITING", 0xd8301f, 0xffffff, 0x1f3f9a, 0, 3},
                                        {'t', "HALF PRICE TICKETS", "SHOWS * TOURS * CONCERTS", 0xd8301f, 0xffffff, 0xffe04a, 0, 2},
                                        {'t', "SHEET MUSIC CITY", "PIANOS * SCORES * LESSONS", 0x1c1c22, 0xf4f0e4, 0xc8a050, 3, 5},
                                        {'q', "HALLORAN & REED", "CLOTHIERS SINCE 1888", 0x1a2a22, 0xe8d8a0, 0xc8a050, 5, 5},
                                        {'q', "MAISON VERNET", "PARIS  NEW YORK  TOKYO", 0xece4d4, 0x2a2420, 0xc8a050, 5, 5},
                                        {'q', "ORSINO", "MILANO", 0x101012, 0xf4f0ec, 0x3a3a40, 5, 1},
                                        {'q', "KESTREL BOOKS", "NEW * RARE * CAFE UPSTAIRS", 0x1a3a4a, 0xf4ead0, 0xf28a30, 3, 5},
                                        {'q', "THE TOY COMPANY", "THREE FLOORS OF FUN", 0xd8301f, 0xffe04a, 0x1f5fae, 1, 3},
                                        {'m', "9TH AVE LOCKSMITH", "24 HR EMERGENCY  KEYS MADE", 0xf5c518, 0xb3141b, 0x111111, 0, 0},
                                        {'m', "PSYCHIC ADVISOR", "PALM * TAROT * $5 SPECIAL", 0x3a1a6a, 0xffd0ff, 0x58f0d0, 4, 1},
                                        {'m', "PETS OF MIDTOWN", "FISH * BIRDS * GROOMING", 0x1a7a6a, 0xffffff, 0xf5c518, 1, 4}};
  return f;
}

const std::vector<Kit::Show> &Kit::shows() {
  static const std::vector<Show> s = {{"THE ALDRICH", "TAXI DANCER", "THE NEW MUSICAL * 11 GREAT NEW SONGS", 0xf5c518, 0x141414, 0xd8301f, 0},
                                      {"MERCER THEATRE", "GASLIGHT ALLEY", "A THRILLER IN TWO ACTS", 0x14182a, 0xf0dca0, 0xd8301f, 5},
                                      {"THE LYDIA", "OH, MR. BRIDGES!", "SEATS NOW THRU SPRING", 0xf4f0e4, 0xc21d1d, 0x1f3f9a, 3},
                                      {"BELLWETHER", "THE LAST LIGHTHOUSE", "\"I WEPT. TWICE.\"", 0x123a5a, 0xffffff, 0xffe04a, 1},
                                      {"THE CORMORANT", "KINGS OF CANARSIE", "A MUSICAL WITH ATTITUDE", 0xd8301f, 0xffffff, 0xffe04a, 0},
                                      {"THE PALISADE", "SWEET MARGUERITE", "THE CLASSIC RETURNS", 0xe5186f, 0xfff0f8, 0xffe04a, 4},
                                      {"HOLLIS THEATRE", "TWELVE ANGRY CATS", "THE FUR FLIES AGAIN", 0x101010, 0x60ff90, 0xffe04a, 2},
                                      {"THE VANTAGE", "DESERT RADIO", "LIMITED ENGAGEMENT", 0xf28a30, 0x2a1408, 0xffffff, 1}};
  return s;
}

const std::vector<Kit::Inn> &Kit::inns() {
  static const std::vector<Inn> s = {{"HOTEL WINTHROP", 0x14301f, 0xe8d8a0, 5},   {"THE BELCOURT", 0x4a1020, 0xf0dcb0, 5},
                                     {"HOTEL EDGEMONT", 0x101a3a, 0xff6a5a, 2},   {"MIDTOWN PLAZA INN", 0x1f5fae, 0xffffff, 1},
                                     {"THE COLLINS ARMS", 0x26262c, 0xf0d070, 5}, {"HOTEL ST. CLAIR", 0x8a1a1a, 0xffffff, 3}};
  return s;
}

void Kit::city_(Sheet &A) {
  for (auto *v : {&tFascia, &tShow, &tHouse, &tInn, &tInnUp, &tAvName}) v->clear();
  for (auto &s : fascias())
    tFascia.push_back(A.add(504, 63, [&](Paint &p) {
      CGContextScaleCTM(p.g, 504 / 640.f, 504 / 640.f);
      p.w = 640;
      p.h = 80;
      const char *f = face(s.font);
      float tx = 320, mw = 600;
      p.all(s.bg);
      if (s.look == 0) p.frame(s.trim, 4, 5);
      if (s.look == 1) {
        p.fill(s.trim, 0, 0, 640, 3);
        p.fill(s.trim, 0, 77, 640, 3);
      }
      if (s.look == 2) {
        p.fill(s.trim, 0, 0, 640, 25);
      }
      if (s.look == 3)
        for (int i = 0; i < 3; i++) p.fill(s.trim, 0, i * 7.f, 640, 3.5f);
      if (s.look == 4) {
        p.disc(s.trim, 46, 40, 32);
        star(p, s.bg, 46, 40, 24, 6, .5f);
        tx = 360;
        mw = 520;
      }
      if (s.look == 5) p.fill(s.trim, 60, 24, 520, 2);
      if (s.look == 1) p.text(s.name, f, 60, tx + 2, 45, 0x000000, mw);
      p.text(s.name, f, 60, tx, 50, s.fg, mw, 0, s.trim, s.look == 0 && s.font < 3 ? 2.f : 0.f);
      p.text(s.sub, F_HELV, 17, tx, 13, s.look == 2 ? s.bg : s.fg, mw);
    }));
  const char *av[AV_N] = {"12 AV", "11 AV", "10 AV", "9 AV", "8 AV", "7 AV", "6 AV", "5 AV", "MADISON AV", "PARK AV", "LEXINGTON AV", "3 AV", "2 AV", "1 AV"};
  auto blade = [&](const char *t) {
    return A.add(244, 50, [&](Paint &p) {
      p.all(0x0d5c36);
      p.frame(0xffffff, 3, 2.5f);
      p.text(t, F_HELV, 34, 122, 25, 0xffffff, 226);
    });
  };
  for (auto a : av) tAvName.push_back(blade(a));
  tBwayName = blade("BROADWAY");
  for (int n = ST_LO; n <= ST_HI; n++) {
    char t[16];
    snprintf(t, 16, "%d ST", n);
    tStName[n] = blade(t);
  }
  for (int k = 0; k < 6; k++)
    tNumber[k] = A.add(244, 50, [&](Paint &p) {
      const char *t[] = {"1185", "340 WEST", "555", "ONE EAST", "228", "777 THIRD"};
      p.text(t[k], F_COPPER, 48, 122, 25, 0xd8b060, 236);
    });
  tRail = A.add(256, 100, [](Paint &p) {
    for (int i = 0; i <= 12; i++) p.fill(0x1d2322, i * 20.7f, 0, 7, 100);
    p.fill(0x1d2322, 0, 88, 256, 12);
    p.fill(0x1d2322, 0, 44, 256, 7);
    p.fill(0x1d2322, 0, 0, 256, 9);
  });
  tGrate = A.add(256, 100, [](Paint &p) {
    for (int i = 0; i < 8; i++) p.fill(0x23292a, 0, i * 13.f, 256, 7);
    for (int i = 0; i < 5; i++) p.fill(0x23292a, i * 61.f, 0, 10, 100);
  });
  tNoPark = A.add(70, 100, [](Paint &p) {
    p.all(0xf4f0e4);
    p.frame(0xc21d1d, 3, 4);
    p.text("NO", F_HELV, 24, 35, 78, 0xc21d1d, 54);
    p.text("PARKING", F_HELV, 14, 35, 56, 0xc21d1d, 58);
    p.text("8AM-6PM", F_HELV, 12, 35, 40, 0xc21d1d, 58);
    p.text("MON THRU FRI", F_HELV, 9, 35, 27, 0xc21d1d, 58);
    p.line(0xc21d1d, 14, 14, 56, 14, 3);
  });
  tOneWayL = A.add(330, 100, [](Paint &p) {
    p.all(0x101010);
    p.poly(0xffffff, {{318, 36}, {82, 36}, {82, 10}, {10, 50}, {82, 90}, {82, 64}, {318, 64}});
    p.text("ONE WAY", F_HELV, 24, 202, 50, 0x101010, 210);
  });
  tNewsTop = A.add(420, 40, [](Paint &p) {
    p.all(0x1c342c);
    p.text("NEWS * CANDY * LOTTO * COLD SODA", F_COND, 28, 210, 20, 0xf5c518, 400);
  });
  tCoffee = A.add(420, 100, [](Paint &p) {
    p.all(0xb3141b);
    p.fill(0xf5c518, 0, 0, 420, 8);
    p.text("COFFEE & DONUTS", F_ROCK, 46, 210, 64, 0xffffff, 396);
    p.text("BAGELS 75c   EGG ON A ROLL $1.50", F_HELV, 18, 210, 24, 0xf5e0a0, 396);
  });
  tMags = A.add(620, 300, [](Paint &p) {
    p.all(0x1c1612);
    static const unsigned bg[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0xf4f0e4, 0xe5186f, 0x1a7a3c, 0x222230, 0xf28a30, 0x9ad0e8, 0x6a2a7a};
    static const char *nm[] = {"TEMPO", "RIDE", "HOME", "VIBES", "CHEF", "DRIFT", "SOLO", "GLOSS", "PIXEL", "KNIT", "METRO", "BASS", "STARS"};
    Rng q(3);
    for (int j = 0; j < 5; j++)
      for (int i = 0; i < 13; i++) {
        float x = 3 + i * 47.5f, y = 3 + j * 60;
        unsigned c = bg[(i * 7 + j * 3) % 10];
        p.fill(c, x, y, 42, 55);
        if (q.chance(.6f)) {
          static const unsigned sk[] = {0xe8b890, 0x9a6040, 0x6a4028, 0xf0c8a8};
          p.fill(bg[(i + j * 5 + 4) % 10], x + 8, y, 26, 18);
          p.disc(sk[q.i(4)], x + 21, y + 26, 10);
          p.fill(0x2a1a14, x + 12, y + 32, 18, 6);
        } else {
          p.disc(bg[(i * 3 + j + 5) % 10], x + 21, y + 22, 14);
          p.fill(bg[(i + j) % 10], x + 6, y + 6, 30, 7);
        }
        p.text(nm[(i * 5 + j * 4) % 13], F_IMPACT, 13, x + 21, y + 47, c == 0xf4f0e4 || c == 0xf5c518 ? 0xb01020 : 0xffffff, 38);
      }
  });
  for (int n : {33, 34, 42, 47, 50, 51, 53, 57, 59})
    tStation[n - ST_LO] = A.add(500, 96, [&](Paint &p) {
      p.all(0x141414);
      p.fill(0xffffff, 0, 84, 500, 4);
      char t[24];
      snprintf(t, sizeof t, "%d Street", n);
      p.text(t, F_HELV, 52, 18, 44, 0xffffff, 290, -1);
      static const unsigned c[] = {0x1f5fae, 0x3a8a3c, 0xd8301f, 0xf28a30, 0x7a3a9a};
      for (int i = 0; i < 3; i++) {
        p.disc(c[(n + i) % 5], 340 + i * 56.f, 44, 24);
        char d[2] = {(char)('1' + (n * 3 + i * 2) % 9), 0};
        p.text(d, F_HELV, 36, 340 + i * 56.f, 44, 0xffffff);
      }
    });
  tShed = A.add(420, 100, [](Paint &p) {
    p.all(0x2f5a8a);
    p.text("POST NO BILLS", F_COND, 44, 130, 50, 0xffffff, 230);
    p.fill(0xf28a30, 262, 0, 158, 100);
    p.text("KELLER", F_IMPACT, 34, 341, 66, 0x141414, 140);
    p.text("SCAFFOLD & HOIST", F_HELV, 14, 341, 34, 0x141414, 144);
  });
  tHoist = A.add(420, 100, [](Paint &p) {
    p.all(0x3f6a4a);
    p.fill(0xffffff, 12, 12, 220, 76);
    p.text("DANGER", F_IMPACT, 40, 122, 62, 0xc21d1d, 200);
    p.text("HARD HAT AREA", F_HELV, 20, 122, 28, 0x141414, 200);
    p.fill(0xf5c518, 250, 12, 158, 76);
    p.text("SIDEWALK CLOSED", F_COND, 22, 329, 60, 0x141414, 150);
    p.text("USE OTHER SIDE", F_COND, 22, 329, 32, 0x141414, 150);
  });
  tMenuBoard = A.add(120, 100, [](Paint &p) {
    p.all(0x1c2a22);
    p.frame(0x7a5a34, 3, 6);
    p.text("TODAY", F_CHALK, 20, 60, 82, 0xf4f0e4, 90);
    for (int i = 0; i < 5; i++) p.fill(0xd8d0c0, 18, 64 - i * 11.f, 50 + (i * 17 % 34), 3);
    p.text("$9.95", F_CHALK, 18, 84, 14, 0xffe04a, 60);
  });
  tFreight = A.add(420, 72, [](Paint &p) {
    p.all(0xd8c8a4);
    p.frame(0x2c241c, 4, 4);
    p.text("FREIGHT ENTRANCE", F_ROCK, 38, 210, 44, 0x2c241c, 380);
    p.text("DELIVERIES 8 - 4   NO STANDING", F_HELV, 14, 210, 14, 0x2c241c, 380);
  });
  tFireHouse = A.add(420, 72, [](Paint &p) {
    p.all(0xb3141b);
    p.fill(0xf5c518, 0, 0, 420, 5);
    p.fill(0xf5c518, 0, 67, 420, 5);
    p.text("ENGINE 47   LADDER 20", F_ROCK, 38, 210, 36, 0xf5c518, 390);
  });
  tAutoBody = A.add(640, 72, [](Paint &p) {
    p.all(0xf5c518);
    p.fill(0x111111, 0, 0, 640, 8);
    p.text("WESTSIDE AUTO BODY & GLASS", F_COND, 46, 320, 42, 0x111111, 600);
  });
  tBank = A.add(480, 72, [](Paint &p) {
    p.all(0x14284a);
    star(p, 0xf0d070, 40, 36, 24, 8, .5f);
    p.text("HUDSON & EAST BANK", F_COPPER, 42, 270, 38, 0xf0dcb0, 390);
  });
  // the big page: marquees, hotels, hoardings, paint on the road
  for (auto &s : shows())
    tShow.push_back(A.add(500, 150, [&](Paint &p) {
      p.all(s.bg);
      p.fill(s.hot, 0, 0, 500, 30);
      p.text(s.title, face(s.font), 74, 250, 90, s.fg, 470, 0, s.hot, s.bg == 0x101010 ? 0.f : 2.f);
      p.text(s.line, F_HELV, 19, 250, 15, s.hot == 0xffe04a || s.hot == 0xffffff ? 0x141414 : 0xffffff, 470);
      for (int i = 0; i < 25; i++) {
        p.disc(0xfff0b0, 10 + i * 20.f, 144, 4);
        p.disc(0xfff0b0, 10 + i * 20.f, 35, 4);
      }
    }));
  auto upright = [&](const char *t, unsigned bg, unsigned fg, int font, int w, int h) {
    return A.add(w, h, [&](Paint &p) {
      p.all(bg);
      p.frame(fg, 5, 3);
      std::string s;
      for (const char *c = t; *c; c++)
        if (*c != '.') s += *c;
      float st = (h - 30.f) / s.size();
      for (size_t i = 0; i < s.size(); i++) {
        char c[2] = {s[i], 0};
        p.text(c, face(font), std::min(st * 1.12f, w * .80f), w * .5f, h - 15 - (i + .5f) * st, fg, w * .74f);
      }
    });
  };
  for (auto &s : shows()) {
    const char *n = !strncmp(s.house, "THE ", 4) ? s.house + 4 : s.house;
    std::string t(n);
    size_t q = t.find(" THEATRE");
    if (q != std::string::npos) t = t.substr(0, q);
    tHouse.push_back(upright(t.c_str(), s.hot == 0xffe04a ? 0x8a1420 : 0x141c3a, 0xffe9a8, 2, 76, 400));
  }
  for (auto &s : inns())
    tInnUp.push_back(
        upright(strstr(s.name, "HOTEL") || strstr(s.name, "INN") ? "HOTEL" : strrchr(s.name, ' ') + 1, s.bg, s.fg, s.font == 5 ? 2 : s.font, 76, 400));
  tPark = upright("PARK", 0xf5c518, 0x141414, 0, 100, 400);
  tGarage = upright("GARAGE", 0xd8301f, 0xffffff, 0, 76, 400);
  tArrow[0] = A.add(90, 400, [](Paint &p) {
    p.poly(0xe8e6de, {{45, 390}, {82, 270}, {8, 270}});
    p.fill(0xe8e6de, 33, 14, 24, 260);
  });
  for (int k = 0; k < 2; k++)
    tArrow[k + 1] = A.add(150, 400, [&](Paint &p) {
      if (k) {
        CGContextTranslateCTM(p.g, 150, 0);
        CGContextScaleCTM(p.g, -1, 1);
      }
      p.fill(0xe8e6de, 100, 14, 24, 210);
      p.poly(0xe8e6de, {{100, 224}, {124, 224}, {74, 316}, {58, 290}});
      p.poly(0xe8e6de, {{12, 300}, {74, 250}, {88, 366}});
    });
  for (auto &s : inns())
    tInn.push_back(A.add(500, 64, [&](Paint &p) {
      p.all(s.bg);
      p.frame(s.fg, 4, 2.5f);
      p.text(s.name, face(s.font), 44, 250, 33, s.fg, 460);
    }));
  tRates = A.add(250, 128, [](Paint &p) {
    p.all(0xf5c518);
    p.frame(0x141414, 4, 5);
    p.text("PARK", F_IMPACT, 40, 66, 92, 0x141414, 100);
    p.text("1/2 HR  $8.45", F_HELV, 19, 182, 104, 0x141414, 118);
    p.text("1 HR  $15.20", F_HELV, 19, 182, 80, 0x141414, 118);
    p.text("24 HR  $28.73", F_HELV, 19, 182, 56, 0x141414, 118);
    p.text("18.25% PARKING TAX NOT INCLUDED", F_HELV, 12, 125, 22, 0xb3141b, 230);
  });
  tBusLane = A.add(250, 128, [](Paint &p) {
    p.text("LANE", F_HELV, 62, 125, 98, 0xe8e6de, 236);
    p.text("BUS", F_HELV, 62, 125, 32, 0xe8e6de, 236);
  });
  const char *big[6][3] = {{"VOLT COLA", "WAKE UP, NEW YORK", ""},
                           {"AIR MERIDIAN", "LONDON $299", "every way."},
                           {"NIGHTHAWK", "THE NEW 2003 COUPE", "0-60 before the light changes"},
                           {"CHANNEL 6", "GOOD EVENING, GOTHAM", "weeknights at 11"},
                           {"FIZZ!", "LEMON SODA", "now with more lemon"},
                           {"KAGE", "KNOCKOFFS WON'T LAST", "watches"}};
  const unsigned bc[6][3] = {{0xc21d1d, 0xffffff, 0xffe04a}, {0x2f8fd0, 0xffffff, 0x14284a}, {0x14141a, 0xd8dce4, 0xf28a30},
                             {0x101a4a, 0xffe04a, 0xffffff}, {0xf5e04a, 0x1a7a3c, 0xffffff}, {0xe8e4dc, 0x141414, 0xc21d1d}};
  for (int k = 0; k < 6; k++)
    tBoards[k] = A.add(503, 229, [&](Paint &p) {
      CGContextScaleCTM(p.g, 503 / 660.f, 503 / 660.f);
      p.w = 660;
      p.h = 300;
      p.all(bc[k][0]);
      Rng r(k + 90);
      const unsigned a = bc[k][1], b = bc[k][2];
      if (k == 0) {
        for (int i = 0; i < 9; i++) p.disc(0xe85a4a, 440 + r.r(-160, 200), r.r(0, 300), r.r(10, 60), -1, .5f);
        p.fill(0x7a1010, 520, 30, 84, 220);
        p.disc(0x7a1010, 562, 250, 42, 14);
        p.fill(0xf4f0e4, 520, 100, 84, 70);
        p.text("VOLT", F_IMPACT, 34, 562, 134, 0xc21d1d, 78);
      }
      if (k == 1) {
        for (int i = 0; i < 14; i++) p.disc(0xffffff, r.r(0, 660), r.r(0, 90), r.r(30, 80), 24, .55f);
        p.poly(0xf4f8fc, {{330, 150}, {620, 196}, {648, 214}, {600, 220}, {330, 176}});
        p.poly(b, {{590, 214}, {640, 268}, {650, 266}, {632, 210}});
        p.poly(0xd8e0ea, {{440, 172}, {520, 100}, {546, 100}, {512, 184}});
      }
      if (k == 2) {
        p.fill(0x2a2a34, 0, 0, 660, 80);
        p.poly(0xb83020, {{250, 70}, {270, 112}, {360, 126}, {420, 168}, {530, 168}, {590, 122}, {636, 108}, {640, 70}});
        p.poly(0x1a2a3a, {{376, 126}, {428, 160}, {520, 160}, {566, 124}});
        for (float x : {340.f, 566.f}) {
          p.disc(0x0a0a0c, x, 70, 32);
          p.disc(0x9aa0a8, x, 70, 19);
        }
        p.fill(0xffe9a8, 630, 92, 14, 10);
      }
      if (k == 3) {
        for (int i = 0; i < 26; i++) {
          float x = i * 26.f, h = r.r(40, 150);
          p.fill(0x24327a, x, 0, 24, h);
          for (int j = 0; j < 8; j++) p.fill(0xffe9a8, x + 4 + (j % 2) * 9, 8 + (j / 2) * h * .22f, 5, 6, .7f);
        }
        p.disc(0xd8a888, 540, 150, 40, 52);
        p.fill(0x1c1c22, 478, 0, 124, 96);
        p.poly(0xf4f0e4, {{520, 96}, {560, 96}, {540, 40}});
        p.disc(0x3a2a1a, 540, 188, 42, 24);
      }
      if (k == 4) {
        p.disc(0xf0c010, 520, 140, 120);
        p.disc(0xfff6a0, 520, 140, 104);
        for (int i = 0; i < 9; i++) {
          float q = i * TAU / 9;
          p.line(0xf5e04a, 520, 140, 520 + cosf(q) * 100, 140 + sinf(q) * 100, 7);
        }
        for (int i = 0; i < 20; i++) p.ring(0xffffff, r.r(20, 640), r.r(10, 290), r.r(5, 14), 3);
      }
      if (k == 5) {
        p.disc(0x24262c, 520, 150, 112);
        p.disc(0xf4f0ea, 520, 150, 94);
        for (int i = 0; i < 12; i++) {
          float q = i * TAU / 12;
          p.line(0x24262c, 520 + cosf(q) * 78, 150 + sinf(q) * 78, 520 + cosf(q) * 88, 150 + sinf(q) * 88, i % 3 ? 3.f : 7.f);
        }
        p.line(0x24262c, 520, 150, 470, 190, 7);
        p.line(0x24262c, 520, 150, 570, 206, 5);
        p.line(0xc21d1d, 520, 150, 526, 80, 2.5f);
      }
      float tx = k == 2 ? 330 : 210;
      p.text(big[k][0], k == 5 ? F_COPPER : k == 4 ? F_BRUSH : F_IMPACT, k == 4 ? 150 : 96, tx, k == 2 ? 236 : 200, a, k == 2 ? 600 : 380);
      p.text(big[k][1], F_COND, 34, k == 2 ? 130 : 210, k == 2 ? 178 : 116, k == 4 ? a : b, k == 2 ? 230 : 380);
      p.text(big[k][2], F_MARK, 26, k == 2 ? 160 : 210, k == 2 ? 28 : 74, a, 360);
    });
}

// Shops that suit a trade list, dealt without repeats: the same order for a block every time, different next door.
int Kit::dealShop(const char *trades, int &hand, int salt) {
  const auto &f = fascias();
  int n = (int)f.size();
  for (int k = 0; k < n * 2; k++) {
    int i = (hand + salt * 29) % n;
    hand += 37;
    if (strchr(trades, f[i].trade)) return i;
  }
  return 0;  // 37 shares no factor with the list length
}
