# Turns the shader files into C++ strings, so that the program needs nothing beside itself.
#   cmake -DOUT=shaders_data.cpp -DDIR=assets/shaders -DLIST=cmake/shaders.cmake -P embed_shaders.cmake
# Bytes instead of string literals: a compiler may refuse a literal of the size of the scene shader (MSVC stops at 16 KB).
include("${LIST}")
set(text "// made by cmake/embed_shaders.cmake, not to be edited\n")
foreach(pair IN LISTS GRIDLOCK_SHADERS)
  string(REPLACE ":" ";" pair "${pair}")
  list(GET pair 0 name)
  list(GET pair 1 file)
  file(READ "${DIR}/${file}" hex HEX)
  string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${hex}")
  string(REGEX REPLACE "(................................................................................)" "\\1\n" bytes "${bytes}")
  string(APPEND text "extern const char ${name}[];\nconst char ${name}[] = {\n${bytes}0};\n")
endforeach()
file(WRITE "${OUT}.tmp" "${text}")
file(RENAME "${OUT}.tmp" "${OUT}")
