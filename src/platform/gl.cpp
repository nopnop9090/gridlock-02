#include "platform/gl.h"

namespace gl {
#define X(R, N, A) R(GL_CALL *N) A = nullptr;
GL_FUNCTIONS(X)
#undef X

const char *load(void *(*get)(const char *)) {
  const char *lost = nullptr;
#define X(R, N, A) \
  if (N = reinterpret_cast<R(GL_CALL *) A>(get(#N)); !N && !lost) lost = #N;
  GL_FUNCTIONS(X)
#undef X
  return lost;
}
}  // namespace gl
