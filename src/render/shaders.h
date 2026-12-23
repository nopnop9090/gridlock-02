// GRIDLOCK '02 - the shader sources, embedded from assets/shaders
#pragma once
#include <string>

// ---- scene shaders: sky, haze, reflections, lamps and every procedural material ----
// Shared by every stage that needs light, sky or weather. The Frame block is filled once per frame by Renderer::environment().
extern const char GLSL_COMMON[];  // assets/shaders/common.glsl

// Attributes 5..9 place an instance: rows of its matrix, paint colour (w: 1 on car paint, 2 on everything) and 1 + its row in the deformation texture. Static tiles leave them at their
// constant defaults.
extern const char VS_SCENE[];  // assets/shaders/scene.vert.glsl

// Foliage picture (Renderer::makeLeaves), shared by the scene and the shadow maps. Layers: 0 a branch of small leaves, 1 a twig of big ones, 2 a closed hedge
// that tiles, 3 the crown of a whole tree, 4 leaves lying about. The parameter of M_LEAF picks one: 0 a card (one picture per unit of uv, turned over by its
// whole part; small cards get big leaves), .25 litter, .5 crown, 1 hedge.
extern const char LEAF_GLSL[];  // assets/shaders/leaf.glsl

// The scene shader is compiled once per family of materials (P_BASE, P_GROUND, P_WALL, P_RICH, P_CUT, P_PANE): small programs keep far more pixels in flight on
// the GPU than one that knows everything. LOW: the mirror image in puddles.
// In pieces, because Microsoft's compiler takes only 16 KB in one literal and 64 KB in a row.
extern const char FS_SCENE_1[];  // assets/shaders/scene_1.frag.glsl

extern const char FS_SCENE_2[];  // assets/shaders/scene_2.frag.glsl
extern const char FS_DAMAGE[];   // assets/shaders/damage.glsl, goes in front of main(): holes, craters and broken glass
inline const std::string FS_SCENE = [] {
  const std::string a = FS_SCENE_1;
  const size_t at = a.find("\nvoid main(){") + 1;
  return a.substr(0, at) + FS_DAMAGE + a.substr(at) + FS_SCENE_2;
}();

// ---- helper, particle and post shaders --------------------------------------
extern const char FS_DEPTH[];  // assets/shaders/depth.frag.glsl
extern const char VS_FULL[];  // assets/shaders/full.vert.glsl

extern const char FS_SKY[];  // assets/shaders/sky.frag.glsl
extern const char VS_PART[];  // assets/shaders/part.vert.glsl

// kinds: 0 water drop, 1 vapour or dust, 2 spark, 3 leaf, 4 water jet (q.y = seconds in flight), 5 falling water sheet, 6 flame, 7 mark on the ground, 8
// contact shadow, 9 crumbs of glass and trim
extern const char FS_PART[];  // assets/shaders/part.frag.glsl

// Falling rain: streaks in a box that travels with the camera, placed from their number alone. They catch the light of lamps they fall past.
extern const char VS_RAIN[];  // assets/shaders/rain.vert.glsl

extern const char FS_RAIN[];  // assets/shaders/rain.frag.glsl

extern const char FS_LINZ[];  // assets/shaders/linz.frag.glsl

// Reflections on wet streets and water: follows the mirrored ray through the picture itself, half size. What it cannot find there comes from the sky and the
// stand-in canyon.
extern const char FS_SSR[];  // assets/shaders/ssr.frag.glsl

extern const char FS_SSRMIX[];  // assets/shaders/ssrmix.frag.glsl

// Light scattered by the air between the eye and what it sees, half size: halos around lamps and the beams of headlights. uL: place and beam (cosine of its
// half angle, 0 all round), colour, direction of each of the strongest lights in view.
extern const char FS_AIR[];  // assets/shaders/air.frag.glsl

extern const char FS_COPY[];  // assets/shaders/copy.frag.glsl

// The eye's own exposure: brightness of the picture, weighted to its middle and the ground, smoothed over time in a single pixel. uRate 1 takes the new value
// at once.
extern const char FS_METER[];  // assets/shaders/meter.frag.glsl

extern const char FS_AO[];  // assets/shaders/ao.frag.glsl
extern const char FS_BLUR[];  // assets/shaders/blur.frag.glsl
extern const char FS_DOWN[];  // assets/shaders/down.frag.glsl
extern const char FS_UP[];  // assets/shaders/up.frag.glsl
extern const char FS_POST[];  // assets/shaders/post.frag.glsl
extern const char VS_UI[];  // assets/shaders/ui.vert.glsl
extern const char FS_UI[];  // assets/shaders/ui.frag.glsl
