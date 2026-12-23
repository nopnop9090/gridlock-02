// GRIDLOCK '02 - compiling and linking shader programs
#include "render/program.h"

#include <string>
#include <utility>

#include "platform/gl.h"
#include "platform/system.h"
#include "render/shaders.h"

GLint Prog::u(const char *n) {
  for (auto &l : loc)
    if (l.first == n) return l.second;
  GLint g = glGetUniformLocation(id, n);
  loc.push_back({n, g});
  return g;
}

static GLuint compileStage(GLenum t, const char *name, const char *src, bool common, const std::string &defs) {
  GLuint s = glCreateShader(t);
  const char *p[4] = {"#version 410 core\n", defs.c_str(), common ? GLSL_COMMON : "", src};
  glShaderSource(s, 4, p, nullptr);
  glCompileShader(s);
  GLint ok;
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[4096];
    glGetShaderInfoLog(s, sizeof log, nullptr, log);
    sys::fatal(std::string("The graphics driver does not accept the shader \"") + name + "\":\n" + log);
  }
  return s;
}

Prog makeProg(const char *name, const char *vs, const char *fs, const std::string &defs, bool vsCommon, bool fsCommon) {
  Prog p;
  p.id = glCreateProgram();
  GLuint a = compileStage(GL_VERTEX_SHADER, name, vs, vsCommon, defs), b = compileStage(GL_FRAGMENT_SHADER, name, fs, fsCommon, defs);
  glAttachShader(p.id, a);
  glAttachShader(p.id, b);
  glLinkProgram(p.id);
  GLint ok;
  glGetProgramiv(p.id, GL_LINK_STATUS, &ok);
  if (!ok) {
    char log[4096];
    glGetProgramInfoLog(p.id, sizeof log, nullptr, log);
    sys::fatal(std::string("The graphics driver does not accept the program \"") + name + "\":\n" + log);
  }
  glDeleteShader(a);
  glDeleteShader(b);
  GLuint k = glGetUniformBlockIndex(p.id, "Frame");
  if (k != GL_INVALID_INDEX) glUniformBlockBinding(p.id, k, 0);
  p.use();
  static const std::pair<const char *, int> un[] = {{"uNoise", TU_NOISE}, {"uAtlas", TU_ATLAS}, {"uRefl", TU_REFL}, {"uShadow", TU_SHADOW}, {"uWear", TU_WEAR},
                                                    {"uLDat", TU_LDAT},   {"uLIdx", TU_LIDX},   {"uWave", TU_WAVE}, {"uWords", TU_WORDS},   {"uDef", TU_DEF},
                                                    {"uLeaf", TU_LEAF},   {"uMeter", TU_METER}, {"uTex", TU_A},     {"uZ", TU_B},           {"uDepth", TU_C},
                                                    {"uBloom", TU_D},     {"uSsr", TU_D},       {"uAO", TU_E},      {"uRoof", TU_E},        {"uFont", TU_A},
                                                    {"uDDat", TU_DDAT},   {"uDIdx", TU_DIDX}};
  for (auto &q : un) {
    GLint l = glGetUniformLocation(p.id, q.first);
    if (l >= 0) glUniform1i(l, q.second);
  }
  return p;
}
