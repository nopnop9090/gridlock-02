// Plays the game from a list of commands instead of a keyboard, for tests that repeat exactly:
//   gridlock --script file.txt [--out dir] [--size 640x360] [--mute]      gridlock --bench [--size 1280x720]
//   play                    leaves the title              wait n / run n     n sixtieths of a second without / with pictures being drawn
//   key W down|up|tap       also SPACE SHIFT CTRL TAB ESC RETURN UP DOWN LEFT RIGHT LMB RMB          mouse dx dy        points
//   hour h   rain 0..1      warp x z [degrees]            car cab            a new one, by number or part of its name, with him at the wheel
//   tripod x y z ax ay az   a camera that stands and looks at ax ay az; tripod alone takes it away.   eye ...: one that goes with the player, eye off
//   time n [label]          what n steps cost without and with pictures
//   camera x y z x y z [fov] | off   looks from the first point at the second, whatever the player does
//   place x y z             exactly there, for roofs      spikes n         the longest of n steps
//   bot survive n [fight|still|club|run], bot career nights, bot still n, bot map      somebody plays zombie time by himself, see src/tools/bot.h
//   shot name               name.png in --out             state              one line of JSON on standard output
//   set name number         cash health armor heat rate fog weapon, and what modules add               quit
// Without --mute the sound of it all goes into sound.wav. The game keeps its saves in --out/save, which starts empty.
// One command a line, # starts a remark. This file knows the lines and the pictures; what the commands do to the game is told to it by whoever knows the
// game: Bench in the game itself, and any other module, which may add its own at any time before the script runs (tools::command, variable, report).
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace tools {
struct Options {
  std::string script, out = ".";
  int w = 640, h = 360;
  bool mute = false, bench = false;  // mute: the sound is not even computed
};
// True when the command line asks for a test run. Ends the program when it cannot be understood.
bool parse(int argc, char **argv, Options &o);

struct Args {
  std::vector<std::string> v;  // the words after the command
  mutable bool bad = false;    // set when one that was asked for is missing or no number
  size_t size() const { return v.size(); }
  std::string str(size_t i, const char *otherwise = nullptr) const;
  double num(size_t i) const;
  double num(size_t i, double otherwise) const;
};
// A command returns "" or what went wrong, which ends the run with exit code 1.
void command(const std::string &name, std::function<std::string(const Args &)> fn);
void variable(const std::string &name, std::function<void(double)> put);         // set <name> <number>
void report(const std::string &name, std::function<std::string()> json);         // one more field of the line that state prints; json: the value as JSON
std::string state();
std::string quote(const std::string &s);  // as JSON
bool perform(const std::string &file);    // runs the lines; false when one failed

bool png(const std::string &file, int w, int h, const uint8_t *rgba, bool upsideDown, bool alpha = false);
bool wav(const std::string &file, int rate, const std::vector<float> &stereo);
}  // namespace tools
