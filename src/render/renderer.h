// GRIDLOCK '02 - the renderer: textures, targets, set-up
#pragma once
#include <cstdint>
#include <functional>
#include <vector>

#include "platform/gl.h"
#include "core/math.h"
#include "render/program.h"
#include "render/culling.h"
#include "render/cook.h"
#include "render/gpu_mesh.h"
#include "render/view.h"
#include "render/sky.h"

struct Renderer {
  inline static const int SM = 2048, CASC = 4, GRID = 96, LMAX = 480, DMAX = 80;
  static constexpr float CELL = 7;  // shadow map size and cascades, light grid cells and their size in metres, lights and bent vehicles per frame
  Prog scene[FM_N], low[FM_N], depth, depthCut, sky, part, rainP, linz, ssr, ssrMix, air, copy, meter, ao, blur, down, up, post, ui;
  GpuMesh dyn;
  std::vector<const GpuMesh *> statics, glassy;
  struct Fade {
    const GpuMesh *m;
    float k;
    bool rest;
  };
  std::vector<Fade> fades;  // fades: pairs of meshes changing places in the main view. The first covers k of each pixel's samples, the other the rest
  std::vector<Light> lights;
  int statVer = 0;
  GLuint noise = 0, wear = 0, wave = 0, atlas = 0, font = 0, words = 0, emptyVao = 0, ubo = 0, ivb = 0, defTex = 0, leaf = 0, lDat = 0, lIdx = 0, smTex = 0,
         smFb[CASC] = {}, keepTex = 0, keepFb[2] = {}, roofTex = 0, roofFb = 0;
  int W = 0, H = 0;
  GLuint msFb = 0, msCol = 0, msDep = 0;
  inline static const int BL = 5;
  Target hdr, refl, zT, ssrT, aoT, aoB, airT, eyeT, bloom[BL];
  vec3 lastEye{1e9f, 0, 0};
  float lastHour = -9, lastT = 0;
  GLuint partVao = 0, partVb = 0, uiVao = 0, uiVb = 0;
  vec3 sun{0, 1, 0}, sunCol, shSun{0, 0, 0};
  float exposure = .94f, scale = 1;
  std::vector<Puddle> pud;
  vec4 rip[8];
  const float nearZ = .16f, farZ = 6000;
  FrameU fr;
  std::vector<PartV> parts;
  struct Inst {
    const GpuMesh *m;
    mat4 x;
    vec4 tint;
    int def, thin;
  };
  std::vector<Inst> insts;
  int thin = 0;  // thin: how many of a pixel's four samples to leave out, for things that stand in the way of the camera
  // Queue a mesh for this frame. tint.rgb multiplies car paint (tint.w > 0 turns it on); def is a row of the deformation texture, or -1.
  void inst(const GpuMesh *m, const mat4 &x, vec4 tint = {1, 1, 1, 0}, int def = -1) { insts.push_back({m, x, tint, def, thin}); }
  // Uploads one vehicle's lattice for this frame (displacement of each node in the body frame, metres; node (i, j, k) is at index (i * LY + j) * LZ + k) and
  // returns the row to pass to inst(), or -1 when the frame is full.
  std::vector<vec4> defs;
  int defN = 0;
  int defRow(vec3 half, float cy, const vec3 *d);
  // The same texture holds bones for crowds: BMAX more rows, each with 27 matrices of three texels (rows of a 3 x 4 matrix) and four texels of looks (see
  // zombies/body.h). boneRow() hands out a row to fill, or null when the frame is full; pass SKINNED + row as def. The instance matrix then only moves and
  // scales the whole. Vertices name their bone in the fourth byte of the colour and lean towards its parent by their material parameter.
  inline static const int BMAX = 260, SKINNED = 1000;
  int boneN = 0;
  vec4 *boneRow(int &row) {
    if (boneN >= BMAX) return nullptr;
    row = boneN++;
    return &defs[(DMAX + row) * (LN + 1)];
  }
  // Queue a light for this frame. col: linear light on a surface close to it (1 is a pool under a street lamp, daylight is about 3; it falls to a third a
  // quarter of the way out). r: reach in metres. d, cone: spot direction and cosine of its half angle; leave out for a point light.
  void light(vec3 p, vec3 col, float r, vec3 d = {0, 0, 0}, float cone = 0) { lights.push_back({p, col, r, d, cone}); }

  std::vector<vec3> bulbs;
  vec4 nameInAtlas;           // where the sign atlas holds the name that the video boards show in zombie time
  float ill = 0, beat = 0;    // the player is infected, badly hurt: colours at the edge of the picture. Set every picture, 0 in replays
  void lamp(vec3 p) { bulbs.push_back(p); }  // the standard sodium street lamp; p: its bulb
  void lampLights(vec3 eye);
  static float failing(vec3 p);

  void init(const std::function<void(float)> &show);
  void makeNoise();
  void makeWear();
  void makeWaves();
  void makeLeaves();
  float mirrorPlane(vec3 eye, vec3 fwd) const;
  bool mirrorRect(const mat4 &VP, vec3 eye, int *rc) const;
  static Target makeTarget(int w, int h, GLenum fmt, bool dep);
  static void freeTarget(Target &t);
  void resize(int w, int h);
  static void tex(int u, GLenum t, GLuint id) {
    glActiveTexture(GL_TEXTURE0 + u);
    glBindTexture(t, id);
  }
  static void common(Prog &p, vec3 cam, float w, float h);
  void full(Target &t);

  // ---- light and weather of this moment -----------------------------------
  static float byHour(const float (*k)[2], int n, float h);
  void environment();
  void gridLights(vec3 eye);

  void airLights(vec3 eye, vec3 fwd);

  // ---- geometry -------------------------------------------------------------
  struct Run {
    GLuint vao;
    uint32_t first, n;
  };
  std::vector<Run> runs[FM_N];
  void see(const Cull &cu, const std::vector<const GpuMesh *> &src, vec3 eye, float small, float fine = 0, float maxD = 1e9f, const Veil *veil = nullptr);
  static int level(float size);
  static void solidSides(int f, bool mirrored);
  static void still();
  void play(int f) const;
  struct Batch {
    const GpuMesh *m;
    int at, n, lod;
  };
  std::vector<InstV> iv;
  std::vector<vec4> sph;
  void sortInsts();
  Veil veil;
  std::vector<vec4> air_;                                // what FS_AIR needs: the lights in view that show in the air
  void hang(const Cull &cu, const mat4 &vp, vec3 eye);
  std::vector<Batch> pick(const Cull &cu, vec3 eye, float small, float fine = 0, float maxD = 1e9f, const Veil *veil = nullptr, int only = -1);
  void play(const std::vector<Batch> &b, int f) const {
    for (auto &q : b) q.m->instances(ivb, (size_t)q.at * sizeof(InstV), q.n, f, q.lod);
  }

  // ---- shadows ---------------------------------------------------------------
  // Cascade 0 hugs the player and is drawn afresh. The still parts of 1 and 2 are kept and only the moving things added; 3 covers the skyline and holds nothing
  // that moves.
  bool farTurn = false;
  struct Casc {
    mat4 M;
    vec3 at{1e9f, 0, 0}, sun;
    int ver = -1, age = 0;
  };
  Casc cs[CASC];
  static mat4 sunView(vec3 ctr, vec3 sn, float r);
  void cast(const mat4 &vp, bool still_, const std::vector<Batch> *moving, float fine);

  // ---- profiling, and the resolution the main loop should use ----------------
  // scale follows the GPU's own time: down in steps when a frame needs more than the budget, back up when there is plenty to spare.
  GLuint tq[4] = {};
  int tqAt = 0;
  bool tqOn[4] = {};
  float gpuMs = 0;
  int calm = 0;
  float budget = 13.5f;
  bool dozing = false;  // dozing: only a few pictures a second are made and the chip runs at its slowest, which says nothing about what it can do
  int tqTurn = 0;       // only one picture in four is timed: asking costs a break in the GPU's work
  void clockStart();
  void clockStop();
  bool lite =
      false;  // the last resort for slow graphics: coarser meshes sooner, no mirrored scene, no beams of light, no reflections of the screen on dry ground
  void pace();

  void render(const View &v, vec3 focus, GLuint outFb, int outW, int outH);
  vec3 roofAt{1e9f, 0, 0};
  int roofVer = -1;
};
