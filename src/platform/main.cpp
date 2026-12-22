// The way in: main() where there is one, WinMain on Windows (SDL brings it).
#include <SDL3/SDL_main.h>

#include "platform/app.h"

int main(int argc, char *argv[]) { return gridlock(argc, argv); }
