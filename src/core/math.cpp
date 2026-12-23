// GRIDLOCK '02 - numbers, vectors, quaternions, matrices, noise
#include "core/math.h"

#include <cmath>
#include <cstring>

// Rotation whose local +x is f, +y is close to u.
quat qbasis(vec3 f, vec3 u) {
  f = norm(f);
  vec3 r = norm(cross(f, u));
  u = cross(r, f);
  float m00 = f.x, m10 = f.y, m20 = f.z, m01 = u.x, m11 = u.y, m21 = u.z, m02 = r.x, m12 = r.y, m22 = r.z;
  float tr = m00 + m11 + m22;
  quat q;
  if (tr > 0) {
    float s = sqrtf(tr + 1) * 2;
    q = {(m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, .25f * s};
  } else if (m00 > m11 && m00 > m22) {
    float s = sqrtf(1 + m00 - m11 - m22) * 2;
    q = {.25f * s, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s};
  } else if (m11 > m22) {
    float s = sqrtf(1 + m11 - m00 - m22) * 2;
    q = {(m01 + m10) / s, .25f * s, (m12 + m21) / s, (m02 - m20) / s};
  } else {
    float s = sqrtf(1 + m22 - m00 - m11) * 2;
    q = {(m02 + m20) / s, (m12 + m21) / s, .25f * s, (m10 - m01) / s};
  }
  return qnorm(q);
}

mat4 operator*(const mat4 &a, const mat4 &b) {
  mat4 r;
  for (int c = 0; c < 4; c++)
    for (int i = 0; i < 4; i++) {
      float s = 0;
      for (int k = 0; k < 4; k++) s += a.m[k * 4 + i] * b.m[c * 4 + k];
      r.m[c * 4 + i] = s;
    }
  return r;
}

mat4 mTrans(vec3 t) {
  mat4 r;
  r.m[12] = t.x;
  r.m[13] = t.y;
  r.m[14] = t.z;
  return r;
}

mat4 mQuat(quat q) {
  vec3 a = qrot(q, {1, 0, 0}), b = qrot(q, {0, 1, 0}), c = qrot(q, {0, 0, 1});
  mat4 r;
  r.m[0] = a.x;
  r.m[1] = a.y;
  r.m[2] = a.z;
  r.m[4] = b.x;
  r.m[5] = b.y;
  r.m[6] = b.z;
  r.m[8] = c.x;
  r.m[9] = c.y;
  r.m[10] = c.z;
  return r;
}

mat4 mPersp(float fovy, float asp, float n, float f) {
  mat4 r;
  memset(r.m, 0, sizeof r.m);
  float t = 1 / tanf(fovy * .5f);
  r.m[0] = t / asp;
  r.m[5] = t;
  r.m[10] = (f + n) / (n - f);
  r.m[11] = -1;
  r.m[14] = 2 * f * n / (n - f);
  return r;
}

mat4 mOrtho(float l, float r_, float b, float t, float n, float f) {
  mat4 r;
  r.m[0] = 2 / (r_ - l);
  r.m[5] = 2 / (t - b);
  r.m[10] = -2 / (f - n);
  r.m[12] = -(r_ + l) / (r_ - l);
  r.m[13] = -(t + b) / (t - b);
  r.m[14] = -(f + n) / (f - n);
  return r;
}

mat4 mLook(vec3 e, vec3 c, vec3 up) {
  vec3 f = norm(c - e), s = norm(cross(f, up)), u = cross(s, f);
  mat4 r;
  r.m[0] = s.x;
  r.m[4] = s.y;
  r.m[8] = s.z;
  r.m[1] = u.x;
  r.m[5] = u.y;
  r.m[9] = u.z;
  r.m[2] = -f.x;
  r.m[6] = -f.y;
  r.m[10] = -f.z;
  r.m[12] = -dot(s, e);
  r.m[13] = -dot(u, e);
  r.m[14] = dot(f, e);
  return r;
}

mat4 mInv(const mat4 &a) {
  const float *m = a.m;
  mat4 o;
  float *v = o.m;
  float s0 = m[0] * m[5] - m[4] * m[1], s1 = m[0] * m[6] - m[4] * m[2], s2 = m[0] * m[7] - m[4] * m[3], s3 = m[1] * m[6] - m[5] * m[2],
        s4 = m[1] * m[7] - m[5] * m[3], s5 = m[2] * m[7] - m[6] * m[3];
  float c5 = m[10] * m[15] - m[14] * m[11], c4 = m[9] * m[15] - m[13] * m[11], c3 = m[9] * m[14] - m[13] * m[10], c2 = m[8] * m[15] - m[12] * m[11],
        c1 = m[8] * m[14] - m[12] * m[10], c0 = m[8] * m[13] - m[12] * m[9];
  float id = 1 / (s0 * c5 - s1 * c4 + s2 * c3 + s3 * c2 - s4 * c1 + s5 * c0);
  v[0] = (m[5] * c5 - m[6] * c4 + m[7] * c3) * id;
  v[1] = (-m[1] * c5 + m[2] * c4 - m[3] * c3) * id;
  v[2] = (m[13] * s5 - m[14] * s4 + m[15] * s3) * id;
  v[3] = (-m[9] * s5 + m[10] * s4 - m[11] * s3) * id;
  v[4] = (-m[4] * c5 + m[6] * c2 - m[7] * c1) * id;
  v[5] = (m[0] * c5 - m[2] * c2 + m[3] * c1) * id;
  v[6] = (-m[12] * s5 + m[14] * s2 - m[15] * s1) * id;
  v[7] = (m[8] * s5 - m[10] * s2 + m[11] * s1) * id;
  v[8] = (m[4] * c4 - m[5] * c2 + m[7] * c0) * id;
  v[9] = (-m[0] * c4 + m[1] * c2 - m[3] * c0) * id;
  v[10] = (m[12] * s4 - m[13] * s2 + m[15] * s0) * id;
  v[11] = (-m[8] * s4 + m[9] * s2 - m[11] * s0) * id;
  v[12] = (-m[4] * c3 + m[5] * c1 - m[6] * c0) * id;
  v[13] = (m[0] * c3 - m[1] * c1 + m[2] * c0) * id;
  v[14] = (-m[12] * s3 + m[13] * s1 - m[14] * s0) * id;
  v[15] = (m[8] * s3 - m[9] * s1 + m[10] * s0) * id;
  return o;
}
