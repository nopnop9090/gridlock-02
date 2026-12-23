// GRIDLOCK '02 - reading and writing the file
#pragma once
#include <array>
#include <atomic>
#include <string>
#include <thread>

#include "save/save_data.h"

struct Saves {
  inline static const int VERSION = 1;
  bool off = true, on = false, ours = false, lost = false, told = false, loud = false;
  std::string dir, last, lastIdle;
  SaveData held;
  float hour = -1, t = 0, due = -1, markT = 9;
  std::array<long, 12> seen{};  // off: nothing is read or written, as in every test that does not ask for it. on: a game is running. held: the last game that
                                // is safe. ours: that is this one, or there was none. lost: the last try to write has failed
  std::thread pen;
  std::atomic<bool> busy{false};
  std::atomic<int> result{0};
  int writes = 0;
  ~Saves() {
    if (pen.joinable()) pen.join();
  }  // result: 1 written, 2 not

  static std::string text(SaveData d);
  static bool parse(const std::string &s, SaveData &d);
  void open(const std::string &d);
  SaveData take() const;
  void keep(SaveData &d) const;
  void options() const;
  void apply(const SaveData &d);
  std::array<long, 12> marks() const;  // save/bridge.cpp, once the menus are known
  void resume();
  void anew();
  void start(bool o);

  bool put(bool loud_);
  void step(float dt);
  void quit();

  // ---- what the player sees of it ----
  static std::string line(const SaveData &d);
  void mark() const;
};

inline Saves saves;
