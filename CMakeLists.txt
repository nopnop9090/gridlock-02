cmake_minimum_required(VERSION 3.21)
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Release, RelWithDebInfo or Debug" FORCE)
endif()
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "oldest macOS it runs on")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")  # /MT: nothing to install beside the game
project(gridlock LANGUAGES C CXX)
if(WIN32)
  enable_language(RC)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---- SDL: window, keys, mouse, sound ----
option(GRIDLOCK_SYSTEM_SDL "use the SDL3 that is installed instead of building it in" OFF)
if(GRIDLOCK_SYSTEM_SDL)
  find_package(SDL3 3.2 REQUIRED CONFIG)
  set(GRIDLOCK_SDL SDL3::SDL3)
else()
  include(FetchContent)
  set(SDL_SHARED OFF CACHE BOOL "" FORCE)
  set(SDL_STATIC ON CACHE BOOL "" FORCE)
  set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
  set(SDL_TESTS OFF CACHE BOOL "" FORCE)
  set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
  foreach(part GPU RENDER CAMERA HAPTIC JOYSTICK HIDAPI SENSOR)  # not used
    set(SDL_${part} OFF CACHE BOOL "" FORCE)
  endforeach()
  FetchContent_Declare(SDL3
    URL https://github.com/libsdl-org/SDL/releases/download/release-3.2.24/SDL3-3.2.24.tar.gz
    URL_HASH SHA256=81cc0fc17e5bf2c1754eeca9af9c47a76789ac5efdd165b3b91cbbe4b90bfb76)
  FetchContent_MakeAvailable(SDL3)
  set(GRIDLOCK_SDL SDL3::SDL3-static)
endif()

# ---- typefaces, built in ----
file(GLOB GRIDLOCK_FONTS CONFIGURE_DEPENDS assets/fonts/*.ttf)
set(FONTS_CPP ${CMAKE_CURRENT_BINARY_DIR}/fonts_data.cpp)
add_custom_command(OUTPUT ${FONTS_CPP}
  COMMAND ${CMAKE_COMMAND} -DOUT=${FONTS_CPP} -DDIR=${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_fonts.cmake
  DEPENDS ${GRIDLOCK_FONTS} cmake/embed_fonts.cmake
  COMMENT "Building the typefaces in" VERBATIM)

# ---- shaders, built in ----
include(cmake/shaders.cmake)
set(SHADERS_CPP ${CMAKE_CURRENT_BINARY_DIR}/shaders_data.cpp)
file(GLOB GRIDLOCK_SHADER_FILES CONFIGURE_DEPENDS assets/shaders/*.glsl)
add_custom_command(OUTPUT ${SHADERS_CPP}
  COMMAND ${CMAKE_COMMAND} -DOUT=${SHADERS_CPP} -DDIR=${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders -DLIST=${CMAKE_CURRENT_SOURCE_DIR}/cmake/shaders.cmake
          -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed_shaders.cmake
  DEPENDS ${GRIDLOCK_SHADER_FILES} cmake/shaders.cmake cmake/embed_shaders.cmake
  COMMENT "Building the shaders in" VERBATIM)

# ---- the game ----
file(GLOB_RECURSE GRIDLOCK_SOURCES CONFIGURE_DEPENDS src/*.cpp)  # a new file is found by itself
add_executable(gridlock WIN32 ${GRIDLOCK_SOURCES} ${FONTS_CPP} ${SHADERS_CPP})
target_include_directories(gridlock PRIVATE src)
option(GRIDLOCK_PCH "compile the standard headers once for all files" ON)
if(GRIDLOCK_PCH)
  target_precompile_headers(gridlock PRIVATE $<$<COMPILE_LANGUAGE:CXX>:${CMAKE_CURRENT_SOURCE_DIR}/cmake/pch.h>)
endif()
option(GRIDLOCK_LTO "optimise across files: a slower build of a slightly faster game" OFF)
if(GRIDLOCK_LTO)
  include(CheckIPOSupported)
  check_ipo_supported()
  set_property(TARGET gridlock PROPERTY INTERPROCEDURAL_OPTIMIZATION ON)
endif()
target_link_libraries(gridlock PRIVATE ${GRIDLOCK_SDL})
find_package(Threads REQUIRED)
target_link_libraries(gridlock PRIVATE Threads::Threads)
if(WIN32)
  target_sources(gridlock PRIVATE cmake/gridlock.rc)
endif()
if(MSVC)
  target_compile_options(gridlock PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/utf-8 /permissive- /Zc:__cplusplus /bigobj /MP /wd4244 /wd4305 /wd4267>)
  target_link_options(gridlock PRIVATE /STACK:8388608)  # as much as the other systems give; one megabyte is little for all that lies on it
  target_compile_definitions(gridlock PRIVATE _CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES)
elseif(MINGW)
  target_link_options(gridlock PRIVATE -static -Wl,--stack,8388608)  # stack: see above
  target_compile_options(gridlock PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-Wa,-mbig-obj>)
endif()
