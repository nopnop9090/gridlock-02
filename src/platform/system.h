// What the game needs from the operating system besides a window: the clock, large pieces of memory, and a folder for its saves.
#pragma once
#include <cstddef>
#include <string>

#if defined(__APPLE__)
#define KEY_FULL_SCREEN "CMD F"
#else
#define KEY_FULL_SCREEN "F11"
#endif

namespace sys {
double now();              // seconds, from any start, never backwards
void nap(double seconds);  // as exactly as the system allows

// Memory straight from the system, zeroed, and straight back to it: freed the usual way large blocks may stay with the program.
void *pages(size_t bytes);
void unpage(void *p, size_t bytes);

// Paths are UTF-8 with forward slashes.
std::string saveFolder();  // "" when the system names none; it need not exist yet
enum Look { NOTHING, READ, UNREADABLE };
Look read(const std::string &file, std::string &out, size_t limit);                       // UNREADABLE: something is there, but no file or a larger one than limit
bool write(const std::string &dir, const std::string &name, const std::string &content);  // makes the folder; the old file stays whole until the new one is
bool move(const std::string &from, const std::string &to);                                // over what is there
bool remove(const std::string &file);
bool folder(const std::string &dir);                                                      // makes it, with all above it

void console();                        // Windows: words written by a program with a window go to the console it was started from
[[noreturn]] void fatal(const std::string &what);  // tells the player in a box, or only the console when quiet, and ends the program
extern bool quiet;
}  // namespace sys
