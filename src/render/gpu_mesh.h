// GRIDLOCK '02 - meshes and textures on the GPU
#pragma once
#include <cstdlib>
#include <vector>

#include "platform/gl.h"
#include "core/math.h"
#include "render/mesh.h"
#include "render/culling.h"
#include "render/cook.h"

struct GpuMesh {
  GLuint vao = 0, vb = 0, ib = 0;
  mutable GLuint vaoI = 0;
  GLsizei n = 0;
  std::vector<Chunk> ch;
  std::vector<vec3> wall;
  vec3 c, h;  // vaoI: the same buffers with per-instance attributes; wall: big walls, three corners each; c, h: bounds
  void layout(GLuint &a) const;
  void commit(const Cooked &m, bool dyn = false);
  void upload(const Mesh &m, bool dyn = false);
  void free();
  void instances(GLuint ivb, size_t at, int k, int fam, int lod) const;
};

struct Target {
  GLuint fb = 0, tex = 0, depth = 0;
  int w = 0, h = 0;
};

GLuint makeTex(int w, int h, GLenum ifmt, GLenum fmt, GLenum type, const void *px, bool lin = true, GLenum wrap = GL_CLAMP_TO_EDGE);

inline void mips() {
  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 8);
}
