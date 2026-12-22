// GRIDLOCK '02 - meshes and textures on the GPU
#include "render/gpu_mesh.h"

#include <cstddef>
#include <cstdlib>

#include "platform/gl.h"
#include "core/math.h"
#include "render/mesh.h"
#include "render/culling.h"
#include "render/cook.h"

void GpuMesh::layout(GLuint &a) const {
  glGenVertexArrays(1, &a);
  glBindVertexArray(a);
  glBindBuffer(GL_ARRAY_BUFFER, vb);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ib);
  for (int k = 0; k < 5; k++) glEnableVertexAttribArray(k);
  glVertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(GVtx), (void *)offsetof(GVtx, p));
  glVertexAttribPointer(1, 4, GL_INT_2_10_10_10_REV, 1, sizeof(GVtx), (void *)offsetof(GVtx, n));
  glVertexAttribPointer(2, 2, GL_FLOAT, 0, sizeof(GVtx), (void *)offsetof(GVtx, uv));
  glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, 1, sizeof(GVtx), (void *)offsetof(GVtx, c));
  glVertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, 1, sizeof(GVtx), (void *)offsetof(GVtx, m));
}

void GpuMesh::commit(const Cooked &m, bool dyn) {  // GL thread only
  if (!vb) {
    glGenBuffers(1, &vb);
    glGenBuffers(1, &ib);
    layout(vao);
  }
  glBindVertexArray(vao);
  glBindBuffer(GL_ARRAY_BUFFER, vb);
  GLenum use = dyn ? GL_STREAM_DRAW : GL_STATIC_DRAW;
  ch = m.ch;
  wall = m.wall;
  c = (m.lo + m.hi) * .5f;
  h = (m.hi - m.lo) * .5f;
  glBufferData(GL_ARRAY_BUFFER, m.v.size() * sizeof(GVtx), m.v.data(), use);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, m.i.size() * 4, m.i.data(), use);
  n = 0;
  for (auto &q : ch) n += (GLsizei)q.n[0];
}

void GpuMesh::upload(const Mesh &m, bool dyn) {
  if (!dyn) return commit(cook(m, 0));
  static Cooked o;
  brew(m, o);
  commit(o, true);
}  // small things that move or repeat; tiles are cooked with a grain

void GpuMesh::free() {
  if (vb) {
    glDeleteVertexArrays(1, &vao);
    if (vaoI) glDeleteVertexArrays(1, &vaoI);
    glDeleteBuffers(1, &vb);
    glDeleteBuffers(1, &ib);
  }
  vao = vaoI = vb = ib = 0;
  n = 0;
  ch.clear();
  wall.clear();
}

// Draws k instances of one family, whose data starts at byte `at` of the instance buffer.
void GpuMesh::instances(GLuint ivb, size_t at, int k, int fam, int lod) const {
  for (auto &q : ch)
    if (q.fam == fam && q.n[lod]) {
      if (!vaoI) {
        layout(vaoI);
        for (int a = 5; a < 10; a++) {
          glEnableVertexAttribArray(a);
          glVertexAttribDivisor(a, 1);
        }
      }
      glBindVertexArray(vaoI);
      glBindBuffer(GL_ARRAY_BUFFER, ivb);
      for (int a = 0; a < 4; a++) glVertexAttribPointer(5 + a, 4, GL_FLOAT, 0, sizeof(InstV), (void *)(at + a * 16));
      glVertexAttribPointer(9, 1, GL_FLOAT, 0, sizeof(InstV), (void *)(at + offsetof(InstV, def)));
      glDrawElementsInstanced(GL_TRIANGLES, (GLsizei)q.n[lod], GL_UNSIGNED_INT, (void *)(size_t)(q.first[lod] * 4), k);
    }
}

GLuint makeTex(int w, int h, GLenum ifmt, GLenum fmt, GLenum type, const void *px, bool lin, GLenum wrap) {
  GLuint t;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glTexImage2D(GL_TEXTURE_2D, 0, ifmt, w, h, 0, fmt, type, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, lin ? GL_LINEAR : GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, lin ? GL_LINEAR : GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
  return t;
}
