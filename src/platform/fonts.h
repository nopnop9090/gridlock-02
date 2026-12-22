// The typefaces inside the program: the build turns assets/fonts/*.ttf into one source file (cmake/embed_fonts.cmake).
#pragma once
#include <cstddef>

struct FontFile {
  const char *name;  // file name without .ttf
  const unsigned char *data;
  size_t size;
};
extern const FontFile FONT_FILE[];
extern const int FONT_FILES;
