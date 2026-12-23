// GRIDLOCK '02 - the renderer: drawing geometry, shadows, passes, profiling
#include "render/renderer_frame.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

#include "platform/gl.h"
#include "core/math.h"
#include "core/keys.h"
#include "render/mesh.h"
#include "render/program.h"
#include "render/culling.h"
#include "render/cook.h"
#include "render/gpu_mesh.h"
#include "render/view.h"
#include "render/sky.h"
#include "render/renderer.h"

// ---- geometry ---------------------------------------------------------------
// Collects the index ranges of whatever a view can see, one list per family, neighbours joined. Detail finer than fine metres, or than small times its
// distance from eye, is left out.
void Renderer::see(const Cull &cu, const std::vector<const GpuMesh *> &src, vec3 eye, float small, float fine, float maxD, const Veil *veil) {
  for (auto &r : runs) r.clear();
  auto gap = [&](vec3 c, vec3 h) {
    vec3 d{std::max(0.f, fabsf(c.x - eye.x) - h.x), std::max(0.f, fabsf(c.y - eye.y) - h.y), std::max(0.f, fabsf(c.z - eye.z) - h.z)};
    return len(d);
  };
  for (const GpuMesh *m : src) {
    if (!m->n || cu.out(m->c, m->h) || (maxD < 1e8f && gap(m->c, m->h) > maxD) || (veil && veil->hides(m->c, m->h))) continue;
    for (auto &q : m->ch) {
      if (m->ch.size() > 1 && (cu.out(q.c, q.h) || (veil && veil->hides(q.c, q.h)))) continue;
      int l = level(std::max(fine, small * gap(q.c, q.h)));
      uint32_t n = q.n[l], at = q.first[l];
      if (!n) continue;
      auto &r = runs[q.fam];
      if (!r.empty() && r.back().vao == m->vao && r.back().first + r.back().n == at)
        r.back().n += n;
      else
        r.push_back({m->vao, at, n});
    }
  }
}

int Renderer::level(float size) {
  int l = 0;
  while (l + 1 < LODS && LOD_SIZE[l + 1] <= size) l++;
  return l;
}  // the coarsest level whose losses stay below this size

void Renderer::solidSides(int f, bool mirrored) {
  if (f == FM_WALL || f == FM_GROUND) {
    glEnable(GL_CULL_FACE);
    glFrontFace(mirrored ? GL_CW : GL_CCW);
  } else
    glDisable(GL_CULL_FACE);
}  // walls and roads are closed bodies: their far sides need no drawing

void Renderer::still() {
  glVertexAttrib4f(5, 1, 0, 0, 0);
  glVertexAttrib4f(6, 0, 1, 0, 0);
  glVertexAttrib4f(7, 0, 0, 1, 0);
  glVertexAttrib4f(8, 1, 1, 1, 0);
  glVertexAttrib1f(9, 0);
}  // identity placement for meshes that are not instances

void Renderer::play(int f) const {
  GLuint v = 0;
  still();
  for (auto &r : runs[f]) {
    if (r.vao != v) glBindVertexArray(v = r.vao);
    glDrawElements(GL_TRIANGLES, (GLsizei)r.n, GL_UNSIGNED_INT, (void *)(size_t)(r.first * 4));
  }
}

// Sorts the queue by mesh so that every pass can draw each mesh once.
void Renderer::sortInsts() {
  std::stable_sort(insts.begin(), insts.end(), [](const Inst &a, const Inst &b) { return a.m < b.m; });
  iv.clear();
  sph.clear();
  for (auto &i : insts) {
    vec3 c = xform(i.x, i.m->c);
    float s = len(vec3{i.x.m[0], i.x.m[1], i.x.m[2]});
    sph.push_back({c.x, c.y, c.z, (len(i.m->h) + (i.def >= 0 ? .4f : 0)) * std::max(s, .01f)});
  }
}

void Renderer::hang(const Cull &cu, const mat4 &vp, vec3 eye) {  // draws the veil from the walls that fill most of the view
  struct Q {
    float k;
    const vec3 *p;
  };
  static std::vector<Q> w;
  w.clear();
  veil.begin(vp);
  for (const GpuMesh *m : statics) {
    if (m->wall.empty() || cu.out(m->c, m->h)) continue;
    for (size_t i = 0; i < m->wall.size(); i += 3) {
      const vec3 *p = &m->wall[i];
      vec3 n = cross(p[1] - p[0], p[2] - p[0]), e = eye - p[0];
      float f = dot(n, e);
      if (f <= 0) continue;
      vec3 c = (p[0] + p[1] + p[2]) / 3;
      float d = std::max(4.f, len(c - eye) - .5f * sqrtf(len(n))), k = len(n) / (d * d);
      if (k > .003f) w.push_back({k, p});
    }
  }
  if (w.size() > 400) {
    std::nth_element(w.begin(), w.begin() + 400, w.end(), [](const Q &a, const Q &b) { return a.k > b.k; });
    w.resize(400);
  }
  for (auto &q : w) veil.wall(q.p);
  veil.finish();
}

// Instances inside a view, grouped by mesh and detail. small and fine as in see(); whole things below these sizes go as well.
std::vector<Renderer::Batch> Renderer::pick(const Cull &cu, vec3 eye, float small, float fine, float maxD, const Veil *veil, int only) {
  std::vector<Batch> o;
  static std::vector<InstV> by[LODS];
  for (size_t i = 0; i < insts.size();) {
    const GpuMesh *m = insts[i].m;
    for (; i < insts.size() && insts[i].m == m; i++) {
      if (only >= 0 && insts[i].thin != only) continue;
      const vec4 &s = sph[i];
      vec3 c{s.x, s.y, s.z};
      float d = std::max(0.f, len(c - eye) - s.w), sz = std::max(fine, small * d);
      if (s.w * 2 < sz || d > maxD || cu.out(c, s.w) || (veil && veil->hides(c, {s.w, s.w, s.w}))) continue;
      const Inst &q = insts[i];
      InstV v{};
      for (int r = 0; r < 3; r++)
        for (int k = 0; k < 4; k++) v.m[r * 4 + k] = q.x.m[k * 4 + r];
      v.tint[0] = q.tint.x;
      v.tint[1] = q.tint.y;
      v.tint[2] = q.tint.z;
      v.tint[3] = q.tint.w;
      v.def = (float)(q.def + 1);
      by[level(sz)].push_back(v);
    }
    for (int l = 0; l < LODS; l++)
      if (!by[l].empty()) {
        if (m->n) o.push_back({m, (int)iv.size(), (int)by[l].size(), l});
        iv.insert(iv.end(), by[l].begin(), by[l].end());
        by[l].clear();
      }
  }
  return o;
}

// ---- shadows ----------------------------------------------------------------
mat4 Renderer::sunView(vec3 ctr, vec3 sn, float r) {  // orthographic, snapped to whole texels so that edges hold still while the camera moves
  const float D = r > 300 ? 2200.f : 420.f;
  mat4 L = mLook(ctr + sn * D, ctr, {0, 1, 0});
  float tx = 2 * r / SM;
  vec3 o = xform(L, {0, 0, 0});
  L.m[12] -= fmodf(o.x, tx);
  L.m[13] -= fmodf(o.y, tx);
  return mOrtho(-r, r, -r, r, 1, D * 2 + 60) * L;
}

void Renderer::cast(const mat4 &vp, bool still_, const std::vector<Batch> *moving, float fine) {
  Cull cu(vp, false);
  static std::vector<const GpuMesh *> dy;
  dy = {&dyn};
  for (int k = 0; k < 2; k++) {
    if (k ? !moving : !still_) continue;
    see(cu, k ? dy : statics, {0, 0, 0}, 0, k ? 0 : fine);
    for (int cut = 0; cut < 2; cut++) {
      Prog &p = cut ? depthCut : depth;
      p.use();
      p.m("uVP", vp);
      p.f("uGust", gTime);
      for (int f : {(int)FM_BASE, (int)FM_WALL, (int)FM_RICH, (int)FM_CUT})
        if ((f == FM_CUT) == (cut == 1)) {
          solidSides(f, false);
          play(f);
          if (k) play(*moving, f);
        }
    }
  }
  glDisable(GL_CULL_FACE);
}

// ---- profiling, and the resolution the main loop should use -----------------
void Renderer::clockStart() {
  if (tqTurn = (tqTurn + 1) & 3; tqTurn) return;
  if (!tq[0]) glGenQueries(4, tq);
  if (tqOn[tqAt]) {
    GLint ok = 0;
    glGetQueryObjectiv(tq[tqAt], GL_QUERY_RESULT_AVAILABLE, &ok);
    if (ok) {
      GLuint64 ns = 0;
      glGetQueryObjectui64v(tq[tqAt], GL_QUERY_RESULT, &ns);
      float ms = ns * 1e-6f;
      if (ms > .05f && ms < 400) {
        gpuMs = gpuMs == 0 ? ms : lerp(gpuMs, ms, .2f);
        pace();
      }
    }
  }
  glBeginQuery(GL_TIME_ELAPSED, tq[tqAt]);
}

void Renderer::clockStop() {
  if (tqTurn) return;
  glEndQuery(GL_TIME_ELAPSED);
  tqOn[tqAt] = true;
  tqAt = (tqAt + 1) & 3;
}

void Renderer::pace() {
  if (dozing) calm = 0;
  if (++calm < 12) return;
  float s = scale;
  if (gpuMs > budget) {
    if (scale > .55f)
      s = std::max(.55f, scale * .88f);
    else if (!lite && gpuMs > budget * 1.1f) {
      lite = true;
      calm = 0;
    }
  } else if (gpuMs < budget * .62f && calm > 60) {
    if (scale < 1)
      s = std::min(1.f, scale / .88f);
    else if (lite && gpuMs < budget * .3f) {
      lite = false;
      calm = 0;
    }
  }
  if (s != scale) {
    gpuMs *= s * s / (scale * scale);
    scale = s;
    calm = 0;
  }
}

void Renderer::render(const View &v, vec3 focus, GLuint outFb, int outW, int outH) {
  clockStart();
  mat4 P = mPersp(v.fov, (float)W / H, nearZ, farZ);
  vec3 fwd = norm(v.at - v.eye), upv = v.up;
  if (v.roll != 0) upv = qrot(qaxis(fwd, v.roll), upv);
  mat4 Vm = mLook(v.eye, v.at, upv), VP = P * Vm;
  environment();
  {
    const vec3 d = gEnv.it - v.eye;
    const float L = len(d);
    fr.it = gEnv.wide > 0 && L > 1 ? vec4{d.x / L, d.y / L, d.z / L, gEnv.wide / L} : vec4{0, 1, 0, 0};
  }
  lampLights(v.eye);
  airLights(v.eye, fwd);
  gridLights(v.eye);
  lights.clear();
  sortInsts();
  // which shadow maps need work: the sun moves in steps of a thirtieth of a degree, the big maps take turns
  static const float R[CASC] = {12, 48, 175, 760}, SNAP[CASC] = {0, 8, 24, 110};
  static const int WAIT[CASC] = {0, 0, 14, 45};
  vec3 ls = norm(vec3{sun.x, std::max(sun.y, .055f), sun.z});
  if (len(ls - shSun) > .0005f) shSun = ls;
  const bool lit = sunCol.y > .002f;
  bool redo[CASC] = {true, false, false, false};
  int budget = 1;
  for (int c = 0; c < CASC; c++) {
    Casc &k = cs[c];
    float g = SNAP[c];
    vec3 a = c == 0 ? focus : v.eye + flat(fwd) * (c == 1 ? 16.f : c == 2 ? 40.f : 0.f);
    if (c) a = {floorf(a.x / g + .5f) * g, c == 1 ? floorf(a.y / 6) * 6 : 0.f, floorf(a.z / g + .5f) * g};
    k.age++;
    bool moved = len(a - k.at) > .01f, far = len(a - k.at) > R[c] * .4f;
    if (c) {
      redo[c] = lit && (far || ((moved || k.ver != statVer || len(k.sun - shSun) > 1e-6f) && k.age > WAIT[c]));
      if (c >= 2 && redo[c] && !far && budget-- <= 0) redo[c] = false;
    }
    if (redo[c]) {
      k.at = a;
      k.sun = shSun;
      k.ver = statVer;
      k.age = 0;
      k.M = sunView(a, shSun, R[c]);
    }
    fr.sh[c] = k.M;
  }
  const bool raining = gEnv.rain > .02f || gEnv.wet > .02f;
  vec3 ra{floorf(v.eye.x / 10) * 10, 0, floorf(v.eye.z / 10) * 10};
  fr.rainM = mOrtho(-45, 45, -45, 45, 1, 460) * mLook(ra + vec3{0, 420, 0}, ra, {0, 0, -1});
  fr.rainP = {fr.envA.x * smooth(.2f, .45f, v.vhs) * .9f, 0, 0, 0};
  const float plane = mirrorPlane(v.eye, fwd);
  int rc[4];
  const bool mirror = mirrorRect(VP, v.eye, rc) && !lite;
  mat4 M;
  M.m[5] = -1;
  M.m[13] = 2 * plane;
  mat4 RVP = P * Vm * M;
  vec3 rcam{v.eye.x, 2 * plane - v.eye.y, v.eye.z};
  const float px = 2 * tanf(v.fov * .5f) / H * (lite ? 2.8f : 1.6f), crude = lite ? 6.f : 3.f;
  auto TX = [crude](int c) { return R[c] / SM * crude; };
  const Cull view(VP, true);
  hang(view, VP, v.eye);
  std::vector<Batch> inMain = pick(view, v.eye, px, 0, 1e9f, &veil, 0), inMirror, inSh[3], inThin[3];
  bool any = false;
  for (auto &q : insts) any |= q.thin > 0;
  if (any)
    for (int k = 0; k < 3; k++) inThin[k] = pick(view, v.eye, px, 0, 1e9f, nullptr, k + 1);
  if (mirror) inMirror = pick(Cull(RVP, true), rcam, px * 3, 0, 130);
  if (lit)
    for (int c = 0; c < 3; c++) inSh[c] = pick(Cull(fr.sh[c], false), v.eye, c ? .004f : 0.f, TX(c));
  glBindBuffer(GL_ARRAY_BUFFER, ivb);
  if (!iv.empty()) glBufferData(GL_ARRAY_BUFFER, iv.size() * sizeof(InstV), iv.data(), GL_STREAM_DRAW);
  tex(TU_DEF, GL_TEXTURE_2D, defTex);
  if (defN) glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, LN + 1, defN, GL_RGBA, GL_FLOAT, defs.data());
  if (boneN) glTexSubImage2D(GL_TEXTURE_2D, 0, 0, DMAX, LN + 1, boneN, GL_RGBA, GL_FLOAT, &defs[(size_t)DMAX * (LN + 1)]);
  defN = boneN = 0;
  glBindBuffer(GL_UNIFORM_BUFFER, ubo);
  glBufferData(GL_UNIFORM_BUFFER, sizeof fr, &fr, GL_STREAM_DRAW);
  glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);
  tex(TU_NOISE, GL_TEXTURE_2D, noise);
  tex(TU_ATLAS, GL_TEXTURE_2D_ARRAY, atlas);
  tex(TU_WEAR, GL_TEXTURE_2D, wear);
  tex(TU_WAVE, GL_TEXTURE_2D, wave);
  tex(TU_LEAF, GL_TEXTURE_2D_ARRAY, leaf);
  tex(TU_WORDS, GL_TEXTURE_2D, words);
  tex(TU_LDAT, GL_TEXTURE_2D, lDat);
  tex(TU_LIDX, GL_TEXTURE_2D, lIdx);
  tex(TU_REFL, GL_TEXTURE_2D, noise);

  glEnable(GL_DEPTH_TEST);
  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);
  glDisable(GL_CULL_FACE);
  glDepthFunc(GL_LEQUAL);
  glEnable(GL_POLYGON_OFFSET_FILL);
  glPolygonOffset(1.6f, 2.f);
  glEnable(GL_DEPTH_CLAMP);
  glViewport(0, 0, SM, SM);
  tex(TU_SHADOW, GL_TEXTURE_2D_ARRAY, 0);
  if (lit)
    for (int c = 0; c < CASC; c++) {
      const mat4 &M_ = fr.sh[c];
      if (c == 0 || c == 3) {
        if (!redo[c]) continue;
        glBindFramebuffer(GL_FRAMEBUFFER, smFb[c]);
        glClear(GL_DEPTH_BUFFER_BIT);
        cast(M_, true, c ? nullptr : &inSh[0], TX(c));
        continue;
      }
      if (redo[c]) {
        glBindFramebuffer(GL_FRAMEBUFFER, keepFb[c - 1]);
        glClear(GL_DEPTH_BUFFER_BIT);
        cast(M_, true, nullptr, TX(c));
      }
      if (c == 2 && !redo[2] && (farTurn = !farTurn)) continue;  // what moves more than fifty metres away may do so every other picture
      glBindFramebuffer(GL_READ_FRAMEBUFFER, keepFb[c - 1]);
      glBindFramebuffer(GL_DRAW_FRAMEBUFFER, smFb[c]);
      glBlitFramebuffer(0, 0, SM, SM, 0, 0, SM, SM, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
      glBindFramebuffer(GL_FRAMEBUFFER, smFb[c]);
      cast(M_, false, &inSh[c], 0);
    }
  if (raining && (len(ra - roofAt) > .1f || roofVer != statVer)) {
    roofAt = ra;
    roofVer = statVer;
    glBindFramebuffer(GL_FRAMEBUFFER, roofFb);
    glViewport(0, 0, 512, 512);
    glClear(GL_DEPTH_BUFFER_BIT);
    cast(fr.rainM, true, nullptr, .6f);
  }  // what shelters the ground from the rain
  glDisable(GL_POLYGON_OFFSET_FILL);
  glDisable(GL_DEPTH_CLAMP);
  tex(TU_SHADOW, GL_TEXTURE_2D_ARRAY, smTex);
  tex(TU_E, GL_TEXTURE_2D, roofTex);

  if (!parts.empty()) {
    glBindBuffer(GL_ARRAY_BUFFER, partVb);
    glBufferData(GL_ARRAY_BUFFER, parts.size() * sizeof(PartV), parts.data(), GL_STREAM_DRAW);
  }
  auto drawParts = [&](const mat4 &vp, vec3 cam, float w, float h) {
    if (parts.empty()) return;
    common(part, cam, w, h);
    part.m("uVP", vp);
    glBindVertexArray(partVao);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)parts.size());
  };
  auto drawSky = [&](const mat4 &vp, vec3 cam, float w, float h) {
    common(sky, cam, w, h);
    sky.m("uIVP", mInv(vp));
    glBindVertexArray(emptyVao);
    glDepthMask(GL_FALSE);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glDepthMask(GL_TRUE);
  };
  auto opaque = [&](Prog *pr, const mat4 &vp, vec3 cam, float w, float h, const std::vector<Batch> &b) {
    for (int f : {(int)FM_BASE, (int)FM_WALL, (int)FM_RICH, (int)FM_GROUND, (int)FM_CUT}) {
      if (f == FM_CUT) {
        glEnable(GL_BLEND);
        glBlendFuncSeparate(GL_ONE, GL_ZERO, GL_ZERO, GL_ZERO);
        if (pr == scene) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
      }
      Prog &p = pr[f];
      common(p, cam, w, h);
      p.m("uVP", vp);
      p.f("uPlane", plane);
      p.f("uGust", gTime);
      solidSides(f, pr == low);
      play(f);
      play(b, f);
    }
    glDisable(GL_CULL_FACE);
    glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    glDisable(GL_BLEND);
  };
  static std::vector<const GpuMesh *> all;
  all = statics;
  all.push_back(&dyn);
  for (auto &q : fades)
    if (!q.rest) all.erase(std::find(all.begin(), all.end(), q.m));
  if (mirror) {  // mirrored scene for the puddles; only the part of the screen that shows them is worth drawing
    full(refl);
    glEnable(GL_SCISSOR_TEST);
    glScissor(rc[0], rc[1], rc[2], rc[3]);
    glClearColor(0, 0, 0, 0);
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    glEnable(GL_CLIP_DISTANCE0);
    see(Cull(RVP, true), all, rcam, px * 3, 0, 260);
    float w = (float)refl.w, h = (float)refl.h;
    opaque(low, RVP, rcam, w, h, inMirror);
    glDisable(GL_CLIP_DISTANCE0);
    drawSky(RVP, rcam, w, h);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    drawParts(RVP, rcam, w, h);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_SCISSOR_TEST);
    tex(TU_REFL, GL_TEXTURE_2D, refl.tex);
  }
  // main view
  const float fw = (float)W, fh = (float)H;
  glBindFramebuffer(GL_FRAMEBUFFER, msFb);
  glViewport(0, 0, W, H);
  glClearColor(0, 0, 0, 0);
  glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
  glEnable(GL_MULTISAMPLE);
  see(view, all, v.eye, px, 0, 1e9f, &veil);
  opaque(scene, VP, v.eye, fw, fh, inMain);
  if (!fades.empty()) {
    static const GLbitfield some[] = {0, 1, 9, 11, 15};
    glEnable(GL_SAMPLE_MASK);
    for (auto &q : fades) {
      const GLbitfield b = some[(int)(q.k * 4 + .5f)];
      glSampleMaski(0, q.rest ? 15 & ~b : b);
      see(view, {q.m}, v.eye, px, 0, 1e9f, &veil);
      opaque(scene, VP, v.eye, fw, fh, {});
    }
    glDisable(GL_SAMPLE_MASK);
  }
  auto thinly = [&](const std::function<void(const std::vector<Batch> &)> &draw) {
    static const GLbitfield some[] = {11, 9, 1};
    if (!any) return;
    glEnable(GL_SAMPLE_MASK);
    for (int k = 0; k < 3; k++)
      if (!inThin[k].empty()) {
        glSampleMaski(0, some[k]);
        draw(inThin[k]);
      }
    glDisable(GL_SAMPLE_MASK);
  };
  thinly([&](const std::vector<Batch> &b) {
    see(view, {}, v.eye, px);
    opaque(scene, VP, v.eye, fw, fh, b);
  });
  drawSky(VP, v.eye, fw, fh);
  glEnable(GL_BLEND);
  glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
  glDepthMask(GL_FALSE);
  see(view, glassy, v.eye, px, 0, 1e9f, &veil);
  common(scene[FM_PANE], v.eye, fw, fh);
  scene[FM_PANE].m("uVP", VP);
  play(FM_PANE);
  play(inMain, FM_PANE);
  thinly([&](const std::vector<Batch> &b) { play(b, FM_PANE); });
  glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
  drawParts(VP, v.eye, fw, fh);
  if (gEnv.rain > .02f) {
    common(rainP, v.eye, fw, fh);
    rainP.m("uVP", VP);
    glBindVertexArray(emptyVao);
    glDrawArrays(GL_TRIANGLES, 0, 6 * 14000);
  }
  glDisable(GL_BLEND);
  glDepthMask(GL_TRUE);
  glBindFramebuffer(GL_READ_FRAMEBUFFER, msFb);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER, hdr.fb);
  glBlitFramebuffer(0, 0, W, H, 0, 0, W, H, GL_COLOR_BUFFER_BIT, GL_NEAREST);
  // post
  vec3 sp = v.eye + sun * 100.f;
  const float *m = VP.m;
  float cw = m[3] * sp.x + m[7] * sp.y + m[11] * sp.z + m[15];
  vec3 c = xform(VP, sp);
  vec3 ss{0, 0, 0};
  if (cw > 0 && sunCol.x > .3f) ss = {c.x / cw * .5f + .5f, c.y / cw * .5f + .5f, sat(dot(fwd, sun) * 2.f - .4f) * sat(sunCol.x)};
  glDisable(GL_DEPTH_TEST);
  auto tri = [] { glDrawArrays(GL_TRIANGLES, 0, 3); };
  full(zT);
  linz.use();
  tex(TU_C, GL_TEXTURE_2D_MULTISAMPLE, msDep);
  linz.m("uP", P);
  tri();
  tex(TU_B, GL_TEXTURE_2D, zT.tex);
  tex(TU_A, GL_TEXTURE_2D, hdr.tex);
  const bool river = v.eye.x < -150 || v.eye.x > 1500 || v.eye.y > 25;
  const float th = tanf(v.fov * .5f);
  const vec3 rt = norm(cross(fwd, upv)), rgt = rt * (th * W / H), top = cross(rt, fwd) * th;
  auto rays = [&](Prog &p) {
    p.v3("uFwd", fwd);
    p.v3("uRight", rgt);
    p.v3("uUp", top);
  };
  if (raining || ((river || fr.envA.x > .05f) && !lite)) {  // wet streets, open water and, after dark, polished asphalt mirror what is on the screen
    tex(TU_A, GL_TEXTURE_2D, hdr.tex);
    glGenerateMipmap(GL_TEXTURE_2D);
    full(ssrT);
    common(ssr, v.eye, (float)ssrT.w, (float)ssrT.h);
    ssr.m("uVP", VP);
    rays(ssr);
    tri();
    glBindFramebuffer(GL_FRAMEBUFFER, hdr.fb);
    glViewport(0, 0, W, H);
    tex(TU_D, GL_TEXTURE_2D, ssrT.tex);
    ssrMix.use();
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_DST_ALPHA, GL_ONE, GL_ZERO, GL_ONE);
    tri();
    glDisable(GL_BLEND);
  }
  if (!air_.empty() && !lite) {
    full(airT);
    common(air, v.eye, (float)airT.w, (float)airT.h);
    rays(air);
    glUniform4fv(air.u("uL"), (GLsizei)air_.size(), &air_[0].x);
    air.i("uN", (int)air_.size() / 3);
    air.f("uDens", .010f + .018f * fr.envA.z + .10f * sat(gEnv.fog));
    tri();
    glBindFramebuffer(GL_FRAMEBUFFER, hdr.fb);
    glViewport(0, 0, W, H);
    tex(TU_A, GL_TEXTURE_2D, airT.tex);
    copy.use();
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
    tri();
    glDisable(GL_BLEND);
    tex(TU_A, GL_TEXTURE_2D, hdr.tex);
  }
  {
    const bool cut = len(v.eye - lastEye) > 12 || fabsf(gEnv.hour - lastHour) > .2f;
    const float dt = clampf(gTime - lastT, 0, .1f);
    lastEye = v.eye;
    lastHour = gEnv.hour;
    lastT = gTime;
    full(eyeT);
    common(meter, v.eye, 1, 1);
    meter.f("uRate", cut ? 1.f : 1 - expf(-1.4f * dt));
    if (cut)
      glDisable(GL_BLEND);
    else
      glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    tri();
    glDisable(GL_BLEND);
    tex(TU_METER, GL_TEXTURE_2D, eyeT.tex);
  }
  full(aoT);
  common(ao, v.eye, (float)aoT.w, (float)aoT.h);
  ao.m("uP", P);
  tri();
  full(aoB);
  common(blur, v.eye, (float)aoT.w, (float)aoT.h);
  tex(TU_A, GL_TEXTURE_2D, aoT.tex);
  blur.v3("uSunS", ss);
  tri();
  down.use();
  for (int i = 0; i < BL; i++) {
    full(bloom[i]);
    tex(TU_A, GL_TEXTURE_2D, i ? bloom[i - 1].tex : hdr.tex);
    down.f("uFirst", i ? 0 : 1);
    tri();
  }
  up.use();
  glEnable(GL_BLEND);
  glBlendFunc(GL_ONE, GL_ONE);
  for (int i = BL - 1; i > 0; i--) {
    full(bloom[i - 1]);
    tex(TU_A, GL_TEXTURE_2D, bloom[i].tex);
    tri();
  }
  glDisable(GL_BLEND);
  glBindFramebuffer(GL_FRAMEBUFFER, outFb);
  glViewport(0, 0, outW, outH);
  glBindVertexArray(emptyVao);
  common(post, v.eye, (float)outW, (float)outH);
  tex(TU_A, GL_TEXTURE_2D, hdr.tex);
  tex(TU_D, GL_TEXTURE_2D, bloom[0].tex);
  tex(TU_E, GL_TEXTURE_2D, aoB.tex);
  post.v3("uSunS", ss);
  post.f("uVhs", v.vhs);
  post.f("uDof", v.dof);
  post.f("uFocus", v.focus);
  post.f("uFade", v.fade);
  post.f("uSat", v.sat);
  post.f("uIll", ill);
  post.f("uBeat", beat);
  post.f("uNear", nearZ);
  post.f("uFar", farZ);
  tri();
  clockStop();
}
