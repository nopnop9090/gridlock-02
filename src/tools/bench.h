// GRIDLOCK '02 - the game played from a script, for tests
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "platform/gl.h"
#include "tools/script.h"
#include "render/view.h"
#include "game/window.h"

// ---- the game without a player: what the commands of a script do (src/tools/script.h) ----
// Time goes in even steps, the city is always complete around the player, and nothing asks for the real time, so the same script gives the same pictures.
struct Bench {
  tools::Options opt;
  GLuint fbo = 0, col = 0;
  View view;
  Held held;
  vec3 closeEye, closeAt;
  float closeFov = 0;  // the command eye
  struct {
    bool on = false;
    vec3 eye, at;
    float fov = .9f;
  } fixed;             // a camera that stands still, instead of the game's own
  float pace = 1;
  int warm = 0;        // pictures in a row up to now; brightness needs some to settle
  std::vector<float> tape;
  bool tripod = false;  // the camera stands where the script put it
  vec3 tripodEye, tripodAt;
  static constexpr float STEP = 1 / 60.f;
  static constexpr int SETTLE = 4;  // the far shadows take turns

  void step(bool draw);
  std::string steps(double n, bool draw);
  std::vector<uint8_t> look();
  static int source(const std::string &s);
  static void warp(float x, float z, float yaw);
  void learn();
  void bench();
  static int run(const tools::Options &o);
};
