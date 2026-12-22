// GRIDLOCK '02 - compiling and linking shader programs
#pragma once
#include <string>
#include <utility>
#include <vector>

#include "platform/gl.h"
#include "core/math.h"

struct Prog {
  GLuint id = 0;
  std::vector<std::pair<std::string, GLint>> loc;
  GLint u(const char *n);
  void use() { glUseProgram(id); }
  void f(const char *n, float a) { glUniform1f(u(n), a); }
  void i(const char *n, int a) { glUniform1i(u(n), a); }
  void v2(const char *n, float a, float b) { glUniform2f(u(n), a, b); }
  void v3(const char *n, vec3 a) { glUniform3f(u(n), a.x, a.y, a.z); }
  void m(const char *n, const mat4 &a) { glUniformMatrix4fv(u(n), 1, GL_FALSE, a.m); }
};

// Every sampler keeps one texture unit for good, so a pass only binds what changes.
enum Unit { TU_NOISE, TU_ATLAS, TU_REFL, TU_SHADOW, TU_WEAR, TU_LDAT, TU_LIDX, TU_WAVE, TU_WORDS, TU_DEF, TU_A, TU_B, TU_C, TU_D, TU_E, TU_LEAF, TU_METER, TU_DDAT, TU_DIDX };

Prog makeProg(const char *name, const char *vs, const char *fs, const std::string &defs = "", bool vsCommon = false, bool fsCommon = true);
