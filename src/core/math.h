// GRIDLOCK '02 - numbers, vectors, quaternions, matrices, noise
#pragma once
#include <bitset>
#include <cstdint>
#include <cmath>
#include <initializer_list>

inline const float PI = 3.14159265358979f, TAU = 6.28318530717959f;

struct vec2 {
  float x = 0, y = 0;
};

struct vec3 {
  float x = 0, y = 0, z = 0;
};

struct vec4 {
  float x = 0, y = 0, z = 0, w = 0;
};

struct quat {
  float x = 0, y = 0, z = 0, w = 1;
};

inline vec2 operator+(vec2 a, vec2 b) { return {a.x + b.x, a.y + b.y}; }
inline vec2 operator-(vec2 a, vec2 b) { return {a.x - b.x, a.y - b.y}; }
inline vec2 operator*(vec2 a, float s) { return {a.x * s, a.y * s}; }
inline vec3 operator+(vec3 a, vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline vec3 operator-(vec3 a, vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline vec3 operator-(vec3 a) { return {-a.x, -a.y, -a.z}; }
inline vec3 operator*(vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline vec3 operator*(vec3 a, vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline vec3 operator/(vec3 a, float s) { return a * (1.0f / s); }

inline vec3 &operator+=(vec3 &a, vec3 b) {
  a = a + b;
  return a;
}

inline vec3 &operator-=(vec3 &a, vec3 b) {
  a = a - b;
  return a;
}

inline vec3 &operator*=(vec3 &a, float s) {
  a = a * s;
  return a;
}

inline float dot(vec2 a, vec2 b) { return a.x * b.x + a.y * b.y; }
inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline vec3 cross(vec3 a, vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(vec2 a) { return sqrtf(dot(a, a)); }
inline float len(vec3 a) { return sqrtf(dot(a, a)); }

inline vec3 norm(vec3 a) {
  float l = len(a);
  return l > 1e-8f ? a / l : vec3{0, 1, 0};
}

inline vec2 norm(vec2 a) {
  float l = len(a);
  return l > 1e-8f ? a * (1 / l) : vec2{1, 0};
}

template <class T>
inline T oneOf(std::initializer_list<T> l, int i) { return l.begin()[i]; }

inline float clampf(float v, float a, float b) { return !(v >= a) ? a : v > b ? b : v; }  // what is no number becomes a: it may be used as an index
inline float sat(float v) { return clampf(v, 0, 1); }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline vec3 lerp(vec3 a, vec3 b, float t) { return a + (b - a) * t; }

inline float smooth(float a, float b, float x) {
  float t = sat((x - a) / (b - a));
  return t * t * (3 - 2 * t);
}

inline float damp(float a, float b, float k, float dt) { return lerp(b, a, expf(-k * dt)); }
inline vec3 damp(vec3 a, vec3 b, float k, float dt) { return lerp(b, a, expf(-k * dt)); }

inline float wrapPi(float a) {
  a = fmodf(a + PI, TAU);
  if (a < 0) a += TAU;
  return a - PI;
}

inline float sgn(float v) { return v < 0 ? -1.f : 1.f; }
inline vec3 yawDir(float y) { return {cosf(y), 0, sinf(y)}; }  // heading on the ground plane
inline vec3 flat(vec3 a) { return {a.x, 0, a.z}; }
inline vec3 projPlane(vec3 v, vec3 n) { return v - n * dot(v, n); }
inline vec3 rgb(unsigned h) { return {((h >> 16) & 255) / 255.f, ((h >> 8) & 255) / 255.f, (h & 255) / 255.f}; }

inline quat qmul(quat a, quat b) {
  return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
          a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}

inline quat qaxis(vec3 ax, float a) {
  float s = sinf(a * .5f);
  return {ax.x * s, ax.y * s, ax.z * s, cosf(a * .5f)};
}

inline quat qnorm(quat q) {
  float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  return {q.x / l, q.y / l, q.z / l, q.w / l};
}

inline vec3 qrot(quat q, vec3 v) {
  vec3 u{q.x, q.y, q.z};
  vec3 t = cross(u, v) * 2.f;
  return v + t * q.w + cross(u, t);
}

inline quat qconj(quat q) { return {-q.x, -q.y, -q.z, q.w}; }

inline quat qlerp(quat a, quat b, float t) {
  float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w, s = d < 0 ? -1.f : 1.f;
  return qnorm({lerp(a.x, b.x * s, t), lerp(a.y, b.y * s, t), lerp(a.z, b.z * s, t), lerp(a.w, b.w * s, t)});
}

quat qbasis(vec3 f, vec3 u);

struct mat4 {
  float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};  // column major
};

mat4 operator*(const mat4 &a, const mat4 &b);

inline vec3 xform(const mat4 &m, vec3 p) {
  return {m.m[0] * p.x + m.m[4] * p.y + m.m[8] * p.z + m.m[12], m.m[1] * p.x + m.m[5] * p.y + m.m[9] * p.z + m.m[13],
          m.m[2] * p.x + m.m[6] * p.y + m.m[10] * p.z + m.m[14]};
}

inline vec3 xdir(const mat4 &m, vec3 p) {
  return {m.m[0] * p.x + m.m[4] * p.y + m.m[8] * p.z, m.m[1] * p.x + m.m[5] * p.y + m.m[9] * p.z, m.m[2] * p.x + m.m[6] * p.y + m.m[10] * p.z};
}

mat4 mTrans(vec3 t);
mat4 mQuat(quat q);
inline mat4 mYaw(float a) { return mQuat(qaxis({0, 1, 0}, -a)); }  // local +x points along yawDir(a)
inline mat4 mAt(vec3 p, float yaw = 0) { return mTrans(p) * mYaw(yaw); }
mat4 mPersp(float fovy, float asp, float n, float f);
mat4 mOrtho(float l, float r_, float b, float t, float n, float f);
mat4 mLook(vec3 e, vec3 c, vec3 up);
mat4 mInv(const mat4 &a);

inline int bitCount(uint64_t x) { return (int)std::bitset<64>(x).count(); }
