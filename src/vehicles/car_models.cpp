// GRIDLOCK '02 - the models: sedans, sports cars, SUV

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <vector>

#include "core/math.h"
#include "render/mesh.h"
#include "vehicles/car_signs.h"
#include "vehicles/specs.h"
#include "vehicles/vehicle.h"
#include "vehicles/car_skin.h"
#include "vehicles/car_build.h"

// ---- the models -------------------------------------------------------------
CarDef CarBuild::defOf(int k) {
  CarDef d;
  const VehSpec &s = VEH[k];
  d.axF = s.axF;
  d.axR = s.axR;
  d.wy = s.wheelR;
  d.overF = .012f;
  d.overR = .03f;
  d.rs = .045f;
  d.flare = .012f;
  d.ra = s.wheelR + .055f;
  d.bowT = .06f;
  d.edge = .05f;
  d.bulge = .012f;
  auto shift = [](Tab &t, float mid_, float f, float r) {
    for (auto &p : t) p.x += p.x > mid_ ? f : r;
  };
  switch (k) {
    case VK_SEDAN:  // mid-nineties family four-door: soft corners, low nose, arched roof
      d.plan = {{2.64f, 0},    {2.62f, .28f},  {2.545f, .56f}, {2.39f, .76f},  {2.10f, .885f},  {1.56f, .94f},   {.6f, .965f},
                {-.5f, .967f}, {-1.42f, .95f}, {-2.1f, .905f}, {-2.43f, .80f}, {-2.575f, .58f}, {-2.625f, .28f}, {-2.64f, 0}};
      d.sh = {{-2.64f, .925f}, {-2.45f, .965f}, {-1.7f, .975f}, {0, .945f}, {1.0f, .91f}, {1.7f, .835f}, {2.1f, .760f}, {2.35f, .728f}, {2.64f, .715f}};
      d.ctr = {{-2.64f, .94f}, {-2.5f, 1.0f}, {-1.8f, 1.045f}, {1.0f, .985f}, {1.6f, .935f}, {2.2f, .825f}, {2.5f, .745f}, {2.64f, .715f}};
      d.side = {{.16f, .12f}, {.22f, .075f}, {.30f, .032f}, {.42f, .006f}, {.55f, 0}, {.68f, .006f}, {.80f, .022f}, {.92f, .046f}, {1.0f, .06f}};
      d.nose = {{.16f, .15f}, {.24f, .045f}, {.32f, .006f}, {.42f, 0}, {.52f, .018f}, {.56f, .045f}, {.60f, .06f}, {.68f, .095f}, {.75f, .13f}};
      d.tail = {{.18f, .13f}, {.28f, .035f}, {.40f, 0}, {.54f, .012f}, {.60f, .045f}, {.65f, .055f}, {.78f, .07f}, {.93f, .11f}};
      d.over = {{-2.05f, .085f}, {-1.80f, .014f}, {1.08f, .014f}, {1.22f, .070f}};
      d.y0 = .19f;
      d.yb = .275f;
      d.yF = .545f;
      d.yR = .585f;
      d.rs = .055f;
      d.A[0] = {1.08f, .91f};
      d.A[1] = {.60f, 1.245f};
      d.A[2] = {.13f, 1.355f};
      d.C[0] = {-1.86f, .975f};
      d.C[1] = {-1.34f, 1.30f};
      d.C[2] = {-.82f, 1.372f};
      d.roofUp = .040f;
      d.crown = .055f;
      d.roofW = .600f;
      d.bulge = .018f;
      d.bowF = .18f;
      d.bowR = .13f;
      d.edge = .06f;
      break;
    case VK_COMPACT:  // three-door hatchback
      d.plan = {{1.95f, 0},   {1.935f, .25f},  {1.87f, .50f},   {1.73f, .675f}, {1.48f, .775f},  {1.1f, .818f}, {.3f, .838f},
                {-.7f, .84f}, {-1.25f, .828f}, {-1.62f, .775f}, {-1.83f, .66f}, {-1.925f, .42f}, {-1.95f, 0}};
      d.sh = {{-1.95f, .935f}, {-1.6f, .955f}, {0, .93f}, {.85f, .90f}, {1.3f, .825f}, {1.55f, .772f}, {1.75f, .748f}, {1.95f, .740f}};
      d.ctr = {{-1.95f, .945f}, {-1.6f, .97f}, {.85f, .975f}, {1.3f, .905f}, {1.7f, .795f}, {1.95f, .740f}};
      d.side = {{.14f, .10f}, {.20f, .06f}, {.30f, .022f}, {.45f, .003f}, {.56f, 0}, {.70f, .008f}, {.82f, .022f}, {.95f, .045f}};
      d.nose = {{.14f, .13f}, {.22f, .035f}, {.32f, 0}, {.44f, .004f}, {.52f, .03f}, {.56f, .05f}, {.62f, .065f}, {.72f, .10f}};
      d.tail = {{.16f, .11f}, {.26f, .025f}, {.38f, 0}, {.52f, .008f}, {.57f, .04f}, {.7f, .048f}, {.93f, .075f}};
      d.over = {{-2, .016f}, {.90f, .014f}, {1.04f, .060f}};
      d.overR = .016f;
      d.y0 = .17f;
      d.yb = .25f;
      d.yF = .52f;
      d.yR = .555f;
      d.A[0] = {.90f, .90f};
      d.A[1] = {.47f, 1.24f};
      d.A[2] = {.06f, 1.375f};
      d.C[0] = {-1.82f, .945f};
      d.C[1] = {-1.68f, 1.25f};
      d.C[2] = {-1.42f, 1.385f};
      d.roofUp = .022f;
      d.crown = .05f;
      d.roofW = .555f;
      d.bowF = .15f;
      d.bowR = .075f;
      d.bowT = .045f;
      break;
    case VK_SPORT:  // mid-engined wedge
      d.plan = {{2.22f, 0},    {2.195f, .32f}, {2.10f, .59f},  {1.91f, .785f},  {1.66f, .890f}, {1.36f, .938f}, {.6f, .925f},
                {-.2f, .928f}, {-1.0f, .950f}, {-1.5f, .950f}, {-1.92f, .905f}, {-2.12f, .80f}, {-2.19f, .52f}, {-2.21f, 0}};
      d.sh = {{-2.22f, .80f}, {-1.9f, .835f}, {-1.24f, .845f}, {-.4f, .775f},  {.4f, .735f},
              {1.0f, .738f},  {1.38f, .752f}, {1.72f, .672f},  {2.05f, .535f}, {2.22f, .475f}};
      d.ctr = {{-2.22f, .82f}, {-2.0f, .855f}, {-1.4f, .905f}, {1.1f, .745f}, {1.5f, .668f}, {1.9f, .565f}, {2.12f, .505f}, {2.22f, .475f}};
      d.side = {{.10f, .12f}, {.16f, .07f}, {.24f, .02f}, {.34f, .002f}, {.42f, 0}, {.55f, .012f}, {.68f, .040f}, {.82f, .075f}};
      d.nose = {{.10f, .15f}, {.16f, .04f}, {.22f, 0}, {.32f, .006f}, {.40f, .040f}, {.46f, .085f}};
      d.tail = {{.18f, .14f}, {.28f, .03f}, {.40f, 0}, {.52f, .02f}, {.58f, .04f}, {.80f, .07f}};
      d.over = {{-1.52f, .085f}, {-1.32f, .014f}, {1.06f, .014f}, {1.16f, .125f}, {1.6f, .15f}};
      d.overF = .010f;
      d.y0 = .13f;
      d.yb = .225f;
      d.yF = .355f;
      d.yR = .515f;
      d.rs = .05f;
      d.flare = .014f;
      d.A[0] = {1.06f, .738f};
      d.A[1] = {.44f, .985f};
      d.A[2] = {-.04f, 1.052f};
      d.C[0] = {-1.42f, .85f};
      d.C[1] = {-.86f, 1.03f};
      d.C[2] = {-.46f, 1.062f};
      d.roofUp = .012f;
      d.crown = .045f;
      d.roofW = .50f;
      d.bulge = .010f;
      d.bowF = .20f;
      d.bowR = .06f;
      d.bowT = .06f;
      d.edge = .045f;
      break;
    case VK_MUSCLE:  // long hood, hips, fastback
      d.plan = {{2.46f, 0},    {2.455f, .40f}, {2.43f, .70f},   {2.36f, .85f},   {2.15f, .925f}, {1.5f, .95f},   {.7f, .935f},
                {-.2f, .940f}, {-1.2f, .970f}, {-1.85f, .950f}, {-2.25f, .895f}, {-2.40f, .78f}, {-2.445f, .5f}, {-2.455f, 0}};
      d.sh = {{-2.46f, .865f}, {-2.2f, .900f}, {-1.35f, .915f}, {-.55f, .872f}, {.3f, .855f}, {1.0f, .855f}, {1.8f, .828f}, {2.3f, .790f}, {2.46f, .765f}};
      d.ctr = {{-2.46f, .875f}, {-2.25f, .93f}, {-1.9f, .945f}, {.5f, .945f}, {1.2f, .920f}, {1.9f, .878f}, {2.35f, .812f}, {2.46f, .765f}};
      d.side = {{.16f, .14f}, {.24f, .08f}, {.34f, .035f}, {.48f, .008f}, {.60f, 0}, {.67f, .001f}, {.72f, .010f}, {.80f, .020f}, {.92f, .038f}};
      d.nose = {{.16f, .20f}, {.26f, .10f}, {.36f, .035f}, {.40f, .01f}, {.52f, .01f}, {.555f, .045f}, {.62f, .050f}, {.74f, .025f}, {.80f, .02f}};
      d.tail = {{.18f, .16f}, {.28f, .06f}, {.38f, .02f}, {.52f, .015f}, {.56f, .05f}, {.70f, .055f}, {.86f, .03f}};
      d.over = {{-2.22f, .11f}, {-2.02f, .014f}, {.60f, .014f}, {.74f, .10f}};
      d.y0 = .19f;
      d.yb = .28f;
      d.yF = .545f;
      d.yR = .555f;
      d.rs = .035f;
      d.flare = .010f;
      d.ra = .40f;
      d.A[0] = {.58f, .857f};
      d.A[1] = {.22f, 1.120f};
      d.A[2] = {-.08f, 1.205f};
      d.C[0] = {-2.06f, .905f};
      d.C[1] = {-1.22f, 1.200f};
      d.C[2] = {-.76f, 1.225f};
      d.roofUp = .012f;
      d.crown = .055f;
      d.roofW = .575f;
      d.bulge = .012f;
      d.bowF = .17f;
      d.bowR = .07f;
      break;
    case VK_SUV:  // truck-based wagon
      d.plan = {{2.52f, 0},     {2.51f, .38f}, {2.47f, .70f},   {2.36f, .875f}, {2.12f, .955f}, {1.5f, .995f},  {.5f, 1.01f},
                {-1.0f, 1.01f}, {-1.8f, 1.0f}, {-2.22f, .965f}, {-2.43f, .87f}, {-2.50f, .68f}, {-2.52f, .35f}, {-2.52f, 0}};
      d.sh = {{-2.52f, 1.13f}, {-1.5f, 1.145f}, {0, 1.135f}, {.9f, 1.12f}, {1.6f, 1.075f}, {2.2f, 1.02f}, {2.52f, .995f}};
      d.ctr = {{-2.52f, 1.14f}, {.9f, 1.205f}, {1.6f, 1.160f}, {2.2f, 1.085f}, {2.42f, 1.03f}, {2.52f, .995f}};
      d.side = {{.28f, .12f}, {.36f, .06f}, {.46f, .018f}, {.60f, 0}, {.85f, 0}, {.98f, .010f}, {1.12f, .035f}};
      d.nose = {{.30f, .12f}, {.40f, .03f}, {.47f, 0}, {.62f, 0}, {.68f, .02f}, {.72f, .06f}, {.85f, .075f}, {.98f, .10f}};
      d.tail = {{.32f, .12f}, {.42f, .03f}, {.50f, 0}, {.64f, 0}, {.69f, .02f}, {.73f, .06f}, {.9f, .065f}, {1.13f, .085f}};
      d.over = {{-3, .016f}, {1.02f, .014f}, {1.18f, .080f}};
      d.overR = .016f;
      d.y0 = .36f;
      d.yb = .46f;
      d.yF = .705f;
      d.yR = .705f;
      d.ra = .475f;
      d.flare = .022f;
      d.A[0] = {1.02f, 1.117f};
      d.A[1] = {.68f, 1.52f};
      d.A[2] = {.36f, 1.745f};
      d.C[0] = {-2.38f, 1.132f};
      d.C[1] = {-2.31f, 1.55f};
      d.C[2] = {-2.17f, 1.765f};
      d.roofUp = .015f;
      d.crown = .065f;
      d.roofW = .72f;
      d.bulge = .015f;
      d.bowF = .17f;
      d.bowR = .07f;
      d.bowT = .05f;
      d.edge = .06f;
      break;
    case VK_VAN:  // full-size panel van
      d.plan = {{2.72f, 0},     {2.70f, .36f},  {2.63f, .66f},  {2.47f, .84f},  {2.18f, .93f},  {1.74f, .965f}, {.8f, .985f},
                {-1.5f, .985f}, {-2.3f, .980f}, {-2.6f, .955f}, {-2.69f, .87f}, {-2.715f, .5f}, {-2.72f, 0}};
      d.sh = {{-2.72f, 1.18f}, {1.5f, 1.18f}, {1.95f, 1.145f}, {2.2f, 1.045f}, {2.42f, .965f}, {2.72f, .935f}};
      d.ctr = {{-2.72f, 1.18f}, {1.8f, 1.245f}, {2.2f, 1.140f}, {2.52f, 1.005f}, {2.72f, .935f}};
      d.side = {{.24f, .10f}, {.32f, .045f}, {.44f, .010f}, {.60f, 0}, {.9f, 0}, {1.05f, .008f}, {1.18f, .022f}};
      d.nose = {{.24f, .12f}, {.34f, .02f}, {.42f, 0}, {.56f, 0}, {.61f, .02f}, {.65f, .06f}, {.80f, .08f}, {.92f, .12f}};
      d.tail = {{.28f, .10f}, {.36f, .01f}, {.42f, 0}, {.54f, 0}, {.58f, .02f}, {.62f, .04f}, {1.18f, .045f}};
      d.over = {{-3, .010f}, {1.98f, .014f}, {2.12f, .070f}};
      d.overR = .010f;
      d.y0 = .30f;
      d.yb = .40f;
      d.yF = .625f;
      d.yR = .60f;
      d.ra = .43f;
      d.A[0] = {1.98f, 1.140f};
      d.A[1] = {1.66f, 1.62f};
      d.A[2] = {1.34f, 1.955f};
      d.C[0] = {-2.64f, 1.18f};
      d.C[1] = {-2.62f, 1.6f};
      d.C[2] = {-2.54f, 1.985f};
      d.roofUp = .012f;
      d.crown = .085f;
      d.roofW = .845f;
      d.bulge = .020f;
      d.bowF = .19f;
      d.bowR = .02f;
      d.bowT = .07f;
      d.edge = .09f;
      break;
    case VK_TRUCK:  // the cab only; the box is a separate thing
      d.plan = {{3.72f, 0},    {3.70f, .5f},   {3.62f, .84f}, {3.42f, 1.0f}, {3.0f, 1.045f}, {2.3f, 1.06f},
                {1.6f, 1.06f}, {1.40f, 1.02f}, {1.33f, .85f}, {1.31f, .5f},  {1.31f, 0}};
      d.sh = {{1.31f, 1.50f}, {3.0f, 1.49f}, {3.45f, 1.44f}, {3.72f, 1.37f}};
      d.ctr = {{1.31f, 1.50f}, {3.0f, 1.56f}, {3.45f, 1.505f}, {3.72f, 1.37f}};
      d.side = {{.5f, .09f}, {.62f, .04f}, {.75f, .008f}, {.95f, 0}, {1.25f, 0}, {1.5f, .02f}};
      d.nose = {{.46f, .10f}, {.52f, .02f}, {.56f, 0}, {.74f, 0}, {.79f, .02f}, {.83f, .05f}, {1.1f, .065f}, {1.4f, .11f}};
      d.tail = {{.5f, .02f}, {1.5f, .02f}};
      d.over = {{0, .012f}, {3.36f, .014f}, {3.5f, .04f}};
      d.y0 = .62f;
      d.yb = .80f;
      d.yF = .80f;
      d.yR = .80f;
      d.ra = .53f;
      d.flare = .014f;
      d.axR = -9;
      d.A[0] = {3.40f, 1.446f};
      d.A[1] = {3.26f, 1.98f};
      d.A[2] = {3.02f, 2.36f};
      d.C[0] = {1.40f, 1.50f};
      d.C[1] = {1.40f, 2.0f};
      d.C[2] = {1.42f, 2.38f};
      d.roofUp = .015f;
      d.crown = .075f;
      d.roofW = .90f;
      d.bulge = .015f;
      d.bowF = .20f;
      d.bowR = .02f;
      d.bowT = .07f;
      d.edge = .08f;
      break;
    case VK_BUS:
      d.plan = {{5.65f, 0},     {5.64f, .6f},    {5.58f, .98f},   {5.42f, 1.17f}, {5.15f, 1.25f}, {4.15f, 1.268f}, {0, 1.27f},
                {-4.6f, 1.27f}, {-5.35f, 1.25f}, {-5.55f, 1.16f}, {-5.63f, .95f}, {-5.65f, .6f},  {-5.65f, 0}};
      d.sh = {{-5.65f, 1.30f}, {5.0f, 1.30f}, {5.4f, 1.22f}, {5.65f, 1.14f}};
      d.ctr = {{-5.65f, 1.30f}, {5.0f, 1.30f}, {5.4f, 1.22f}, {5.65f, 1.14f}};
      d.side = {{.28f, .05f}, {.36f, .012f}, {.5f, 0}, {1.0f, 0}, {1.3f, .004f}};
      d.nose = {{.30f, .06f}, {.40f, .01f}, {.46f, 0}, {.72f, 0}, {.77f, .02f}, {1.14f, .035f}};
      d.tail = {{.30f, .04f}, {.42f, 0}, {.70f, 0}, {.74f, .02f}, {1.3f, .02f}};
      d.over = {{-6, .006f}, {6, .006f}};
      d.overF = .006f;
      d.overR = .006f;
      d.rs = .02f;
      d.y0 = .30f;
      d.yb = .40f;
      d.yF = .76f;
      d.yR = .76f;
      d.ra = .60f;
      d.flare = .006f;
      d.A[0] = {5.50f, 1.19f};
      d.A[1] = {5.46f, 2.1f};
      d.A[2] = {5.26f, 2.90f};
      d.C[0] = {-5.56f, 1.30f};
      d.C[1] = {-5.56f, 2.1f};
      d.C[2] = {-5.50f, 2.92f};
      d.roofUp = .005f;
      d.crown = .13f;
      d.roofW = 1.06f;
      d.bulge = .055f;
      d.bowF = .10f;
      d.bowR = .04f;
      d.bowT = .10f;
      d.edge = .22f;
      break;
    default:  // body-on-frame four-door, long, wide and upright: taxi, police car and, stretched, the limousine
      d.plan = {{2.64f, 0},    {2.63f, .30f},  {2.585f, .60f},  {2.47f, .79f},  {2.22f, .895f},  {1.56f, .945f}, {.6f, .965f},
                {-.5f, .967f}, {-1.42f, .95f}, {-2.10f, .915f}, {-2.45f, .82f}, {-2.585f, .62f}, {-2.63f, .30f}, {-2.64f, 0}};
      d.sh = {{-2.64f, .90f}, {-2.45f, .935f}, {-1.7f, .955f}, {-.3f, .947f}, {1.0f, .925f}, {1.7f, .872f}, {2.15f, .800f}, {2.4f, .772f}, {2.64f, .762f}};
      d.ctr = {{-2.64f, .915f}, {-2.5f, .97f}, {-1.75f, 1.02f}, {1.0f, 1.0f}, {1.6f, .960f}, {2.2f, .870f}, {2.5f, .795f}, {2.64f, .762f}};
      d.side = {{.16f, .115f}, {.22f, .075f}, {.30f, .035f}, {.45f, .010f}, {.60f, 0}, {.70f, .002f}, {.80f, .012f}, {.92f, .036f}, {1.0f, .05f}};
      d.nose = {{.18f, .13f},   {.25f, .05f},  {.31f, .018f}, {.36f, .004f}, {.50f, 0},
                {.535f, .010f}, {.56f, .040f}, {.60f, .055f}, {.70f, .078f}, {.78f, .110f}};
      d.tail = {{.20f, .14f},   {.27f, .055f},  {.33f, .018f}, {.38f, .004f}, {.51f, 0},
                {.545f, .010f}, {.572f, .040f}, {.62f, .052f}, {.75f, .068f}, {.90f, .10f}};
      d.over = {{-1.95f, .085f}, {-1.70f, .014f}, {.98f, .014f}, {1.12f, .075f}};
      d.y0 = .19f;
      d.yb = .275f;
      d.yF = .555f;
      d.yR = .565f;
      d.A[0] = {.98f, .925f};
      d.A[1] = {.56f, 1.235f};
      d.A[2] = {.20f, 1.355f};
      d.C[0] = {-1.76f, .955f};
      d.C[1] = {-1.34f, 1.25f};
      d.C[2] = {-1.00f, 1.365f};
      d.roofUp = .030f;
      d.crown = .055f;
      d.roofW = .615f;
      d.bowF = .16f;
      d.bowR = .10f;
      if (k == VK_LIMO) {
        shift(d.plan, 0, 1.41f, -1.41f);
        shift(d.sh, 0, 1.41f, -1.41f);
        shift(d.ctr, 0, 1.41f, -1.41f);
        shift(d.over, 0, 1.52f, -1.36f);
        for (auto &a : d.A) a.x += 1.52f;
        for (auto &a : d.C) a.x -= 1.36f;
        d.roofUp = .012f;
      }
      break;
  }
  return d;
}

// ---- shared assemblies ------------------------------------------------------
void CarBuild::side4(const Edge &a, const Edge &b, const Edge &c, const Edge &d_, float xNose, float xTail, Finish rockerF) {  // wings, four doors, arches and sills
  wing(o.body, a(.9f), xNose, a, false);
  wing(o.body, xTail, d_(.9f), d_, true);
  arches(rockerF);
  door(0, b, a, inner, b(.8f) + .16f, sh.sh(sh.uOf(b(.8f))) - .155f);
  if (d_ != nullptr && c != nullptr) door(1, d_, c, inner, d_(.8f) + .15f, sh.sh(sh.uOf(d_(.8f))) - .150f);
  o.pivot[VP_DOOR_FL] = {a(.6f), .6f, -sh.side(a(.6f), .6f).z + .03f};
  o.pivot[VP_DOOR_FR] = o.pivot[VP_DOOR_FL] * vec3{1, 1, -1};
  o.pivot[VP_DOOR_RL] = {c ? c(.6f) : 0, .6f, -sh.side(c ? c(.6f) : 0, .6f).z + .03f};
  o.pivot[VP_DOOR_RR] = o.pivot[VP_DOOR_RL] * vec3{1, 1, -1};
}

void CarBuild::arches(Finish rockerF) {
  lipAndWell(o.body, false);
  if (sh.d.axR > -8) lipAndWell(o.body, true);
  rocker(o.body, rockerF);
}

void CarBuild::hood(float xCorner, float xBase, float bow) {  // front lid and the cowl behind it
  Pen k(&o.part[VP_HOOD]);
  k.m.st = paint;
  k.hy = 0;
  auto f = lid(false, xCorner, xBase, bow, .004f);
  k.grid(lin(0, 1, std::max(n(8), (int)((xCorner - xBase) / step))), lin(-1, 1, n(14)), f, hi ? 15 : 0);
  if (hi) {
    k.in = true;
    k.m.st = S(paint.col * .3f, M_PLAIN, .8f);
    k.grid(lin(.05f, .95f, 8), lin(-.80f, .80f, 12), [&](float a, float b) {
      vec3 p = f(a, b);
      p.y -= .034f;
      return p;
    });
  }
  o.pivot[VP_HOOD] = {xBase, sh.topY(xBase, 0) - .02f, 0};
  Pen c(&o.body);
  c.hy = 0;
  c.m.st = S(0x101112, M_PLAIN, .8f);
  float zc = lidZ(xBase);
  c.grid({0, .5f, 1}, lin(-1, 1, n(10)), [&](float a, float b) {
    float q_ = 1 - powf(fabsf(b), 2.4f), x0 = xBase + bow * q_, x1 = sh.screen(false, b, 0).x + .012f;
    vec3 p = sh.top(lerp(x0, x1, a), b * zc);
    p.y -= .012f * sinf(a * PI);
    return p;
  });
  wipers(sh.d.A[0].x + sh.d.bowF, .52f, sh.topY(xBase - .03f, 0) + .012f);
}

void CarBuild::trunk(float xCorner, float xBase, float bow, float faceT, float faceY) {  // boot lid with its rear face
  const CarDef &c = sh.d;
  Pen k(&o.part[VP_TRUNK]);
  k.m.st = paint;
  k.hy = 0;
  auto f = lid(true, xCorner, xBase, -bow, .004f);
  k.grid(lin(0, 1, n(8)), lin(-1, 1, n(12)), f, hi ? 14 : 0);
  if (hi) {
    k.in = true;
    k.m.st = S(paint.col * .3f, M_PLAIN, .8f);
    k.grid(lin(.05f, .97f, 6), lin(-.92f, .92f, 10), [&](float a, float b) {
      vec3 p = f(a, b);
      p.y -= .024f;
      return p;
    });
  }
  o.pivot[VP_TRUNK] = {xBase, sh.topY(xBase, 0) - .02f, 0};
  if (faceT > 0)
    both(o.part[VP_TRUNK], [&](Pen &h) {
      h.m.st = paint;
      h.grid(
          cuts(0, faceT, step), hi ? Cuts{0, .3f, .6f, .85f, .95f, 1.1f} : Cuts{0, .9f, 1.1f},
          [&](float t, float v) {
            float u = sh.L - t, y1 = sh.sh(u) - c.rs, a = PI / 2 * c.rs;
            float w = v < .85f ? lerp(faceY, y1, v / .85f) : y1 + (v - .85f) / .25f * (a + sh.over(u) - .002f);
            return sh.tub(u, w);
          },
          2 | 4);
    });
  Pen b(&o.body);
  b.hy = 0;
  b.m.st = paint;
  float zd = lidZ(xBase);
  b.grid({0, 1}, lin(-1, 1, n(10)), [&](float a, float t) {
    float q_ = 1 - powf(fabsf(t), 2.4f), x0 = xBase - bow * q_, x1 = sh.screen(true, t, 0).x;
    return sh.top(lerp(x0, x1, a), t * lerp(zd, sh.G(1, 0).z, a));
  });
}

// Tailgate: the rear screen with its frame, the panel under it, hinged at the roof.
void CarBuild::tailgate(float faceT, float faceY, float my0) {
  const CarDef &c = sh.d;
  screen(true, o.part[VP_TRUNK], o.pane[VP_GLASS_R], 0, .05f, my0, .06f);
  both(o.part[VP_TRUNK], [&](Pen &h) {
    h.m.st = paint;
    h.grid(
        cuts(0, faceT, step), hi ? Cuts{0, .2f, .4f, .6f, .85f, .95f, 1.1f, 1.25f} : Cuts{0, .9f, 1.1f, 1.25f},
        [&](float t, float v) {
          float u = sh.L - t, y1 = sh.sh(u) - c.rs, a = PI / 2 * c.rs;
          if (v <= 1.1f) return sh.tub(u, v < .85f ? lerp(faceY, y1, v / .85f) : y1 + (v - .85f) / .25f * (a + sh.over(u) - .002f));
          vec3 p = sh.tub(u, y1 + a + sh.over(u) - .002f), q_ = sh.screen(true, clampf(p.z / sh.G(1, 0).z, -1, 1), 0);
          return lerp(p, q_, (v - 1.1f) / .15f);
        },
        2 | 4);
  });
  if (hi) {
    Pen k(&o.part[VP_TRUNK]);
    k.in = true;
    k.m.st = S(0x3a3a3c, M_PLAIN, .9f);
    k.grid(lin(-faceT * .95f, faceT * .95f, 5), {0, 1},
           [&](float t, float v) { return sh.skin(sh.L - t, lerp(faceY + .02f, sh.sh(sh.L) - .06f, v), -.05f); });
  }
  vec3 r = sh.roof(1, 0);
  o.pivot[VP_TRUNK] = {r.x, r.y - .02f, 0};
}

void CarBuild::seats(std::initializer_list<vec3> rows, float w) {
  if (hi)
    for (auto &r : rows) {
      if (r.x == s.seat.x)
        for (float z : {s.seat.z, -s.seat.z}) seat(o.body, {r.x, r.y, z}, .235f, seatF);
      else
        bench(o.body, {r.x, r.y, 0}, w, seatF);
    }
}

void CarBuild::shelf(float x0, float y, float w) {
  if (!hi) return;
  Pen k(&o.body);
  k.m.st = S(seatF.col * .6f, M_CLOTH, .95f);
  k.grid({0, 1}, lin(-1, 1, 4), [&](float a, float b) {
    vec3 r = sh.screen(true, b * .95f, .02f);
    return vec3{lerp(x0, r.x + .02f, a), y, b * w};
  });
  k.m.bbox({x0 - .04f, .27f, -w}, {x0, y, w});
}

void CarBuild::plates(float yF, float yR, int partR, float offF, float offR) {
  o.plate[0] = on(0, yF, offF);
  o.plate[1] = on(sh.L, yR, offR);
  o.plateOn[1] = partR;
}

void CarBuild::badge(Mesh &d, float u, float w, float W, int i) {
  if (hi) {
    decal(d, u, w, W, W * .21f, CarSigns::badge[i]);
  }
}

// ---- one after the other ----------------------------------------------------
void CarBuild::bigSedan(Finish bump, Finish frame, bool cage) {
  const CarDef &c = sh.d;
  bool lm = kind == VK_LIMO;
  float f = lm ? 1.41f : 0, r = lm ? -1.41f : 0;
  setHelm();
  hood(2.44f + f, 1.13f + (lm ? 1.50f : 0), c.bowF * .8f);
  trunk(-2.42f + r, -1.90f + (lm ? -1.37f : 0), c.bowR * .9f, .44f, c.yR + .012f);
  float yt = c.sh.back().y - .035f, w0 = .585f, w1 = yt, g1 = .40f, l0 = .425f, l1 = sh.uOf(2.30f + f), tE = sh.uOf(2.24f + f);
  fascia(o.body, false, 0, tE, c.yF + .006f, {{0, g1, w0, w1}, {l0, l1, w0, w1}}, paint);
  grille(0, g1, w0, w1, lm ? 0 : 2, lm ? 7 : 11, chrome);
  surround(o.body, false, 0, g1, w0, w1, lm ? .022f : .014f, chrome, lm ? .012f : .006f);
  headlamp(l0, l1, w0, w1, .085f, {{.50f, .655f, .060f}, {.64f, .655f, .060f}}, sh.uOf(2.47f + f), l1);
  float r0 = .46f, r1 = sh.L - sh.uOf(-2.40f + r), v0 = .62f, v1 = sh.sh(sh.L) - .065f, a = lerp(r0, r1, .34f), b = lerp(r0, r1, .62f);
  fascia(o.body, true, .445f, sh.L - sh.uOf(-2.30f + r), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
  taillamp(r0, a, v0, v1, 2, 50);
  float va = lerp(v0, v1, .30f);
  taillamp(a, r1, va, v1, 0, 60);
  taillamp(a, b, v0, va, 0, 60);
  taillamp(b, r1, v0, va, 1, 60);
  bumper(false, .262f, c.yF, .40f, .285f, .355f, bump);
  bumper(true, .275f, c.yR, 0, 0, 0, bump);
  chin(false, .19f, .266f, trim);
  chin(true, .21f, .279f, trim);
  bumperStrip(false, .468f, lm ? .030f : .045f, .010f, lm ? chrome : trim);
  bumperStrip(true, .478f, lm ? .030f : .045f, .010f, lm ? chrome : trim);
  if (lm) return;
  side4(line(.955f, .965f), line(-.17f, -.19f), line(-.18f, -.20f), line(-.985f, -1.17f, .3f, .95f, .02f), 2.24f, -2.30f, paint);
  glasshouse({{{0, .055f, 0}, {2, -.145f, -.215f}, 0}, {{2, -.235f, -.285f}, {1, .30f, 0}, 1}}, .865f, .925f, frame, trim);
  seats({s.seat, {-.82f, .60f, 0}}, .62f);
  shelf(-1.12f, .925f, .80f);
  cockpit(1.02f, -1.14f, .985f, .84f, inner);
  underside(.20f, 2.4f, -2.45f, .80f);
  exhaust(-2.60f, .23f, .42f, .032f);
  engineBay(1.05f, 2.36f, .72f, .34f, .86f, 8, 0x1c4a86);
  boot(-2.40f, -1.70f, .70f, .42f, .93f);
  plates(.425f, .735f, VP_TRUNK, .026f);
  if (cage && hi) {
    MB m(&o.body);
    m.st = S(0x3a3c3e, M_METAL, .5f, 0, .4f);
    for (float z : {-.66f, 0.f, .66f}) m.cyl({-.36f, .5f, z}, {-.38f, 1.34f, z * .9f}, .012f, .012f, 6);
    m.cyl({-.36f, .96f, -.72f}, {-.36f, .96f, .72f}, .012f, .012f, 6);
    MB g(&o.pane[VP_GLASS_L]);
    g.st = pane;
    g.quad({-.37f, .98f, -.68f}, {-.37f, .98f, .68f}, {-.385f, 1.34f, .58f}, {-.385f, 1.34f, -.58f});
  }
}

void CarBuild::doorStrips(float y, float h, float x0, float x1, float x2, float x3, Finish f) {
  pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) { strip(k, x1 + .03f, x0 - .03f, y, h, .014f, f); });
  pair(o.part[VP_DOOR_RL], o.part[VP_DOOR_RR], [&](Pen &k) {
    if (x3 < x2) strip(k, x3 + .03f, x2 - .03f, y, h, .014f, f);
  });
}

void CarBuild::cab() {
  seatF = S(0x1e2226, M_PLAIN, .45f);
  bigSedan(paint, trim, true);
  moulding(o.body, .99f, 1.15f, .50f, .045f, .014f, trim);
  doorStrips(.50f, .045f, .955f, -.17f, -.18f, -.985f, trim);
  mirrors(.80f, 1.02f, trim);
  antenna({1.35f, .945f, .78f}, .75f, {-.25f, 1, .05f});
  for (int q_ : {1, -1}) {
    decal(o.part[q_ > 0 ? VP_DOOR_FR : VP_DOOR_FL], sh.uOf(.42f), .665f, .56f, .235f, CarSigns::cabDoor, q_);
    if (hi) decal(o.part[q_ > 0 ? VP_DOOR_RR : VP_DOOR_RL], sh.uOf(-.55f), .69f, .26f, .12f, CarSigns::cabMedal, q_);
  }
  if (hi) {
    MB g(&o.part[VP_TRUNK]);
    flag(g, on(sh.L, .845f, .004f), .20f, .042f, CarSigns::badge[0]);
  }
  roofLamp(sh.roof(.16f, 0));
}

void CarBuild::roofLamp(vec3 p) {
  MB m(&o.body);
  m.st = trim;
  m.box(p + vec3{0, .008f, 0}, {.07f, .016f, .22f});
  m.st = S(0xf4f0e0, M_PLAIN, .4f);
  m.roundBox(p + vec3{0, .085f, 0}, {.055f, .068f, .19f}, .02f);
  for (int q_ : {1, -1})
    for (int e = 0; e < 2; e++) {
      mat4 X = mTrans(p + vec3{q_ * (e ? .0585f : .0565f), .085f, 0}) * mQuat(qbasis({0, 0, (float)-q_}, {0, 1, 0}));
      if (e) {
        MB l(&o.lit[LT_ROOF]);
        flag(l, X, .36f, .115f, CarSigns::cabRoof[0], .32f);
      } else
        flag(m, X, .36f, .115f, CarSigns::cabRoof[0], .02f);
    }
}

void CarBuild::police() {
  seatF = S(0x22262e, M_CLOTH, .7f);
  bigSedan(paint, trim, true);
  mirrors(.80f, 1.02f, trim);
  antenna({-1.98f, 1.01f, .30f}, .55f, {-.1f, 1, 0});
  antenna({-1.98f, 1.01f, -.35f}, .30f, {0, 1, 0});
  Finish blue = S(0x173a8a, M_METAL, .28f, 0, .0f);
  const float y = .535f;
  auto band = [&](Pen &k, float a, float b, float yy, float h) {
    k.m.st = blue;
    k.grid(cuts(a, b, .2f), {yy - h, yy + h}, [&](float x, float w) { return sh.side(x, w, .003f); });
  };
  for (float e : {0.f, 1.f}) {
    float yy = y - .055f * e, h = e > 0 ? .012f : .032f;
    pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) { band(k, -.16f, .945f, yy, h); });
    pair(o.part[VP_DOOR_RL], o.part[VP_DOOR_RR], [&](Pen &k) { band(k, -1.0f, -.185f, yy, h); });
  }
  for (int q_ : {1, -1}) {
    decal(o.part[q_ > 0 ? VP_DOOR_FR : VP_DOOR_FL], sh.uOf(.40f), .725f, .84f, .30f, CarSigns::copDoor, q_);
    if (hi) decal(o.body, sh.L - (sh.L - sh.uOf(-1.95f)), .74f, .30f, .055f, CarSigns::copRear, q_);
  }
  {
    MB m(&o.part[VP_TRUNK]);
    flag(m, on(sh.L, .855f, .005f), .42f, .075f, CarSigns::copRear);
    MB h(&o.body);
    vec3 p = sh.roof(.82f, 0);
    if (hi) {
      mat4 X = mTrans(p + vec3{0, .005f, 0}) * mQuat(qmul(qbasis({0, 0, 1}, {1, .02f, 0}), qaxis({1, 0, 0}, 0)));
      flag(h, X, .52f, .22f, CarSigns::copRoof);
    }
  }
  {
    MB m(&o.body);
    vec3 p = sh.roof(.34f, 0) + vec3{0, .055f, 0};
    m.st = trim;
    for (float z : {-.42f, .42f}) m.box(p + vec3{0, -.045f, z}, {.05f, .035f, .03f});
    m.st = S(0x1c1e22, M_PLAIN, .4f);
    m.roundBox(p + vec3{0, .0f, 0}, {.115f, .022f, .56f}, .015f);
    for (float q_ : {-1.f, 1.f}) {
      m.st = S(q_ < 0 ? 0xb0141c : 0x1838b0, M_PLAIN, .08f);
      m.roundBox(p + vec3{0, .062f, q_ * .335f}, {.105f, .045f, .225f}, .02f);
      MB l(&o.lit[q_ < 0 ? LT_RED : LT_BLUE]);
      l.st = S(q_ < 0 ? 0xff1c14 : 0x2850ff, M_GLOW, .4f, .55f);
      l.roundBox(p + vec3{0, .062f, q_ * .335f}, {.108f, .048f, .228f}, .02f);
    }
    m.st = S(0xd8dce0, M_PLAIN, .1f);
    m.roundBox(p + vec3{0, .058f, 0}, {.10f, .038f, .10f}, .015f);
  }
  if (!hi) {
    MB m(&o.part[VP_BUMP_F]);
    m.st = S(0x101113, M_PLAIN, .5f);
    for (float z : {-.30f, .30f}) m.box({2.70f, .50f, z}, {.022f, .24f, .035f});
  }
  if (hi) {
    Pen k(&o.part[VP_BUMP_F]);
    k.m.st = S(0x101113, M_PLAIN, .5f);
    for (float z : {-.30f, .30f}) {
      k.m.roundBox({2.70f, .50f, z}, {.022f, .24f, .035f}, .012f);
      k.m.st = rubber;
      k.m.roundBox({2.724f, .52f, z}, {.012f, .19f, .025f}, .008f);
      k.m.st = S(0x101113, M_PLAIN, .5f);
    }
    k.m.tube({{2.70f, .66f, -.30f}, {2.70f, .66f, .30f}}, .022f, 8);
    k.m.tube({{2.70f, .40f, -.30f}, {2.70f, .40f, .30f}}, .022f, 8);
    Pen d(&o.body);
    d.m.st = chrome;
    vec3 p = sh.G(.035f, .30f) * vec3{1, 1, -1} + vec3{.03f, .02f, -.03f};
    d.m.cyl(p, p + vec3{0, .03f, -.09f}, .012f, .012f, 8);
    d.turn(p + vec3{-.03f, .06f, -.12f}, {1, 0, 0}, {{.02f, 0}, {.05f, .03f}, {.062f, .075f}, {.066f, .08f}, {.055f, .082f}, {.001f, .06f}}, 16);
  }
}

void CarBuild::limo() {
  seatF = S(0x4a4038, M_PLAIN, .5f);
  inner = S(0x5a4c40, M_CLOTH, .85f);
  bigSedan(paint, trim, false);
  const Edge a = line(2.475f, 2.485f), b = line(1.30f, 1.28f), c = line(-1.46f, -1.48f), d = line(-2.315f, -2.52f, .3f, .95f, .02f);
  side4(a, b, c, d, 3.65f, -3.71f, paint);
  both(o.body, [&](Pen &k) {
    k.m.st = paint;
    k.grid(
        cuts(-1.455f, 1.285f, step), rows(),
        [&](float x, float v) {
          float u = sh.uOf(x);
          return sh.tub(u, row(u, sh.d.yb, v));
        },
        3 | 8);
  });
  Finish keep = pane;
  if (hi) pane = S(0x141618, M_PANE, .06f, 0, .62f);
  glasshouse({{{0, .055f, 0}, {2, 1.325f, 1.225f}, 0},
              {{2, 1.20f, 1.13f}, {2, .02f, .01f}, -1},
              {{2, -.05f, -.06f}, {2, -1.42f, -1.40f}, -1},
              {{2, -1.52f, -1.50f}, {1, .30f, 0}, 1}},
             .865f, .925f, chrome, trim);
  pane = keep;
  seats({s.seat, {-2.16f, .60f, 0}}, .62f);
  shelf(-2.46f, .925f, .80f);
  cockpit(2.54f, -2.48f, .985f, .84f, inner);
  underside(.20f, 3.8f, -3.85f, .80f);
  exhaust(-4.01f, .23f, .42f, .032f, .22f, true);
  engineBay(2.60f, 3.76f, .72f, .34f, .86f, 8, 0x8a8c90);
  boot(-3.80f, -3.10f, .70f, .42f, .93f);
  plates(.425f, .735f, VP_TRUNK, .026f);
  mirrors(2.32f, 1.02f, paint);
  moulding(o.body, -1.44f, 1.27f, .47f, .03f, .012f, chrome);
  doorStrips(.47f, .03f, 2.475f, 1.30f, -1.46f, -2.31f, chrome);
  if (!hi) return;
  for (float x : {-.4f, .3f}) bench(o.body, {x, .56f, x < 0 ? .52f : -.52f}, .24f, seatF);
  MB m(&o.body);
  m.st = S(0x3a2416, M_WOOD, .4f);
  m.roundBox({.10f, .52f, .62f}, {.62f, .20f, .13f}, .03f);
  m.st = S(0x9ac0ff, M_GLOW, .4f, .02f);
  m.box({.10f, .735f, .55f}, {.60f, .006f, .006f});
  m.st = trim;
  m.bbox({1.05f, .27f, -.80f}, {1.10f, 1.02f, .80f});
  m.st = S(0x23262c, M_METAL, .1f, 0, .6f);
  for (float z = -.42f; z < .5f; z += .28f) m.cyl({-4.07f, .30f, z}, {-4.06f, .30f, z}, .001f, .001f, 3);
  {
    mat4 X = mTrans({-3.40f, 1.075f, 0});
    m.X = X;
    m.st = rubber;
    m.tube({{.14f, 0, 0}, {-.02f, .13f, 0}, {-.12f, .15f, 0}, {-.10f, .02f, 0}}, .006f, 6);
    m.X = mat4();
  }
}

void CarBuild::sedan() {
  const CarDef &c = sh.d;
  seatF = S(0x7a7062, M_CLOTH, .85f);
  inner = S(0x8a8070, M_CLOTH, .9f);
  handleF = S(0xffffff, M_CARPAINT, .32f);
  setHelm();
  hood(2.40f, 1.24f, c.bowF * .8f);
  trunk(-2.40f, -2.02f, c.bowR * .9f, .46f, c.yR + .012f);
  float w0 = .578f, w1 = .652f, l0 = .36f, l1 = sh.uOf(2.30f);
  fascia(o.body, false, 0, sh.uOf(2.22f), c.yF + .006f, {{0, .25f, w0 + .004f, w1 - .004f}, {l0, l1, w0, w1}}, paint);
  grille(0, .25f, w0 + .004f, w1 - .004f, 0, 3, S(0x4a4d50, M_PLAIN, .4f));
  surround(o.body, false, 0, .25f, w0 + .004f, w1 - .004f, .010f, chrome);
  headlamp(l0, l1, w0, w1, .085f, {{.45f, .615f, .040f}, {.57f, .615f, .040f}}, sh.uOf(2.44f), l1);
  float r0 = .42f, r1 = sh.L - sh.uOf(-2.34f), v0 = .655f, v1 = sh.sh(sh.L) - .075f, a = lerp(r0, r1, .42f);
  fascia(o.body, true, .40f, sh.L - sh.uOf(-2.26f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
  taillamp(r0, a, v0, lerp(v0, v1, .42f), 2, 0);
  taillamp(r0, a, lerp(v0, v1, .44f), v1, 0, 40);
  taillamp(a + .004f, r1, v0, v1, 0, 40);
  taillamp(a + .014f, r1 - .012f, v0 + .008f, lerp(v0, v1, .30f), 1, 0);
  bumper(false, .255f, c.yF, .56f, .275f, .36f, paint);
  bumper(true, .27f, c.yR, 0, 0, 0, paint);
  chin(false, .185f, .259f, trim);
  chin(true, .205f, .274f, trim);
  bumperStrip(false, .462f, .034f, .008f, paint);
  bumperStrip(true, .478f, .034f, .008f, paint);
  side4(line(1.03f, 1.045f), line(-.12f, -.15f), line(-.13f, -.16f), line(-.985f, -1.19f, .3f, .95f, .03f), 2.22f, -2.26f, paint);
  glasshouse({{{0, .055f, 0}, {2, -.105f, -.175f}, 0}, {{2, -.195f, -.245f}, {1, .34f, 0}, 1}}, .865f, .925f, trim, trim);
  seats({s.seat, {-.82f, .60f, 0}}, .62f);
  shelf(-1.14f, .955f, .80f);
  cockpit(1.12f, -1.16f, .965f, .84f, inner);
  underside(.20f, 2.4f, -2.45f, .80f);
  exhaust(-2.60f, .23f, .42f, .030f);
  engineBay(1.16f, 2.32f, .72f, .34f, .82f, 6, 0x8a8c90);
  boot(-2.40f, -1.80f, .70f, .42f, .95f);
  plates(.44f, .765f, VP_TRUNK);
  mirrors(.90f, 1.005f, paint);
  doorStrips(.49f, .05f, 1.03f, -.12f, -.13f, -.985f, paint);
  moulding(o.body, 1.06f, 1.15f, .49f, .05f, .014f, paint);
  antenna({-2.0f, 1.02f, .62f}, .6f, {-.3f, 1, 0});
  if (hi) {
    MB g(&o.part[VP_TRUNK]);
    flag(g, on(sh.L - .30f, .87f, .006f), .24f, .050f, CarSigns::badge[1]);
  }
}

void CarBuild::compact() {
  const CarDef &c = sh.d;
  hasLid[1] = false;
  seatF = S(0x3a4450, M_CLOTH, .85f);
  inner = S(0x5a5f66, M_CLOTH, .9f);
  setHelm(.44f, .30f);
  hood(1.74f, 1.03f, c.bowF * .8f);
  float w0 = .548f, w1 = .655f, l0 = .33f, l1 = sh.uOf(1.64f);
  fascia(o.body, false, 0, sh.uOf(1.57f), c.yF + .006f, {{0, .24f, w0 + .035f, w1 - .02f}, {l0, l1, w0, w1}}, paint);
  grille(0, .24f, w0 + .035f, w1 - .02f, 0, 2, trim);
  headlamp(l0, l1, w0, w1, .08f, {{.44f, .60f, .050f}}, sh.uOf(1.765f), l1);
  float r1 = sh.L - sh.uOf(-1.66f), r0 = .50f, v0 = .60f, v1 = sh.sh(sh.L) - .05f;
  fascia(o.body, true, .485f, sh.L - sh.uOf(-1.58f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
  taillamp(r0, r1, lerp(v0, v1, .60f), v1, 0, 40);
  taillamp(r0, r1, lerp(v0, v1, .34f), lerp(v0, v1, .58f), 1, 40);
  taillamp(r0, lerp(r0, r1, .5f), v0, lerp(v0, v1, .32f), 2, 0);
  taillamp(lerp(r0, r1, .5f), r1, v0, lerp(v0, v1, .32f), 0, 0);
  Finish b = S(0x2a2c2f, M_PLAIN, .7f);
  bumper(false, .225f, c.yF, .50f, .25f, .33f, b);
  bumper(true, .235f, c.yR, 0, 0, 0, b);
  chin(false, .165f, .229f, trim);
  chin(true, .18f, .239f, trim);
  bumperStrip(false, .445f, .030f, .008f, b);
  bumperStrip(true, .465f, .030f, .008f, b);
  const Edge a = line(.865f, .875f), d = line(-.40f, -.42f);
  wing(o.body, .87f, 1.57f, a, false);
  wing(o.body, -1.58f, -.415f, d, true);
  arches(paint);
  door(0, d, a, inner, -.24f, .775f);
  o.pivot[VP_DOOR_FL] = {.87f, .6f, -.80f};
  o.pivot[VP_DOOR_FR] = {.87f, .6f, .80f};
  glasshouse({{{0, .05f, 0}, {2, -.38f, -.43f}, 0}, {{2, -.455f, -.49f}, {1, .17f, 0}, -1}}, .865f, .925f, trim, trim, false);
  tailgate(.485f, c.yR + .012f);
  seats({s.seat, {-.78f, .58f, 0}}, .54f);
  if (hi) {
    MB m(&o.body);
    m.st = S(0x26282c, M_CLOTH, .95f);
    m.bbox({-1.70f, .82f, -.68f}, {-1.08f, .835f, .68f});
    m.bbox({-1.12f, .25f, -.68f}, {-1.08f, .82f, .68f});
  }
  cockpit(.96f, -1.12f, .955f, .73f, inner, .24f);
  underside(.18f, 1.75f, -1.75f, .68f);
  exhaust(-1.92f, .21f, .40f, .024f);
  engineBay(.98f, 1.66f, .60f, .32f, .80f, 4, 0x2a2c2e);
  plates(.425f, .70f, VP_TRUNK);
  mirrors(.74f, .985f, trim, {.05f, .055f, .085f});
  doorStrips(.47f, .04f, .865f, -.40f, 0, 0, trim);
  moulding(o.body, -.84f, -.43f, .47f, .04f, .014f, trim);
  antenna(sh.roof(.10f, 0), .45f, {-1.2f, 1, 0});
  if (hi) {
    MB g(&o.part[VP_TRUNK]);
    flag(g, on(sh.L - .30f, .86f, .006f), .20f, .042f, CarSigns::badge[2]);
    Pen k(&o.part[VP_TRUNK]);
    vec3 p = sh.screen(true, .05f, .02f), q_ = sh.screen(true, .55f, .14f);
    k.m.st = rubber;
    k.bar(p + vec3{-.02f, .01f, 0}, q_ + vec3{-.018f, .01f, 0}, .005f, .006f);
  }
}

void CarBuild::sport() {
  const CarDef &c = sh.d;
  seatF = S(0xa8875c, M_PLAIN, .5f);
  inner = S(0x3a3430, M_PLAIN, .6f);
  handleF = S(0x101113, M_PLAIN, .4f);
  setHelm(.50f, .27f);
  o.helmTilt = .36f;
  o.helmR = .172f;
  hood(1.86f, 1.165f, c.bowF * .9f);
  float w0 = .372f, w1 = .432f, l0 = .50f, l1 = sh.uOf(1.72f);
  fascia(o.body, false, 0, sh.uOf(1.60f), c.yF + .005f, {{l0, l1, w0, w1}}, paint);
  headlamp(l0, l1, w0, w1, .07f, {{.58f, .402f, .026f}, {.67f, .404f, .026f}, {.76f, .406f, .024f}}, sh.uOf(1.80f), l1, S(0x1a1c1f, M_PLAIN, .3f));
  bumper(false, .125f, c.yF, .62f, .165f, .285f, paint, .008f);
  if (hi)
    both(o.part[VP_BUMP_F], [&](Pen &k) {
      k.m.st = S(0x101113, M_PLAIN, .45f);
      k.grid(cuts(0, sh.uOf(1.80f), step), {0, 1, 2}, [&](float t, float v) {
        vec3 p = F(t, .13f, -.012f), n_ = F(t, .13f, -.05f) - p;
        return v < 1 ? p + n_ * v + vec3{0, -.012f, 0} : p + n_ * (2 - v) + vec3{0, -.022f, 0};
      });
    });
  const Edge a = line(.90f, .985f), d = line(-.52f, -.50f);
  wing(o.body, .96f, 1.60f, a, false);
  wing(o.body, -1.75f, -.505f, d, true);
  arches(S(0x141517, M_PLAIN, .5f));
  door(0, d, a, inner, -.36f, .625f);
  o.pivot[VP_DOOR_FL] = {.95f, .5f, -.87f};
  o.pivot[VP_DOOR_FR] = {.95f, .5f, .87f};
  glasshouse({{{0, .05f, 0}, {2, -.44f, -.40f}, 0}}, .84f, .90f, trim, trim);
  trunk(-1.92f, -1.62f, c.bowR * .9f, 0, 0);
  // black tail panel with round lamps, spoiler on posts, diffuser and four pipes
  fascia(o.body, true, 0, sh.L - sh.uOf(-1.75f), c.yR + .005f, {}, paint);
  both(o.body, [&](Pen &k) {
    k.m.st = S(0x0c0d0f, M_PLAIN, .3f);
    k.grid(cuts(0, .80f, step), {.575f, .735f}, [&](float t, float w) { return B(t, w, -.003f); });
  });
  for (float t : {.46f, .66f}) roundTail(t, .655f, .066f, t < .5f);
  o.tail = B(.6f, .655f);
  bumper(true, .19f, c.yR, .56f, .22f, .36f, paint, .008f);
  if (hi)
    both(o.part[VP_BUMP_R], [&](Pen &k) {
      k.m.st = trim;
      for (float t : {.12f, .30f, .48f}) k.m.bbox({-2.20f, .20f, t - .004f}, {-2.02f, .37f, t + .004f});
    });
  if (hi)
    for (float z : {-.13f, -.045f, .045f, .13f}) exhaust(-2.225f, .30f, z, .036f, .16f);
  {
    Pen k(&o.part[VP_TRUNK]);
    k.m.st = paint;
    k.hy = .9f;
    float x = -1.98f, y = 1.045f;
    k.grid(lin(-.86f, .86f, n(12)), {0, 1, 2, 3, 4, 5, 6}, [&](float z, float v) {
      static const vec2 pr[] = {{.17f, -.004f}, {.14f, .022f}, {0, .040f}, {-.17f, .058f}, {-.175f, .040f}, {0, .002f}, {.17f, -.004f}};
      float a_ = clampf(v, 0, 6);
      int i = std::min(5, (int)a_);
      vec2 p = pr[i] + (pr[i + 1] - pr[i]) * (a_ - i);
      return vec3{x + p.x - .06f * (z * z), y + p.y - .02f * z * z, z};
    });
    for (float q_ : {-1.f, 1.f}) {
      k.m.st = paint;
      Ring r[] = {{{x + .05f, y - .20f, q_ * .60f}, {.15f, 0, 0}, {0, 0, .022f}, k.m.st.col, k.m.st.mat, k.m.st.rough},
                  {{x + .02f, y - .08f, q_ * .585f}, {.10f, 0, 0}, {0, 0, .015f}, k.m.st.col, k.m.st.mat, k.m.st.rough},
                  {{x - .01f, y + .025f, q_ * .575f}, {.10f, 0, 0}, {0, 0, .015f}, k.m.st.col, k.m.st.mat, k.m.st.rough}};
      k.m.loft(r, 3, 12, true, .8f);
      k.m.roundBox({x - .055f, y + .008f, q_ * .865f}, {.175f, .048f, .010f}, .008f);
    }
  }
  // louvres over the engine and the big side intakes
  {
    Pen k(&o.body);
    k.m.st = S(0x0d0e10, M_PLAIN, .4f);
    if (hi)
      for (int i = 0; i < 7; i++) {
        float h = .12f + i * .115f;
        k.grid(lin(-.86f, .86f, 6), {0, 1}, [&](float b, float v) {
          vec3 p = sh.screen(true, b, h + v * .085f), q_ = sh.screen(true, b, h + .1f);
          vec3 up = norm(vec3{-(q_.y - p.y), 0, 0} + vec3{0, .9f, 0});
          return p + up * (.012f + (1 - v) * .035f);
        });
      }
  }
  both(o.body, [&](Pen &k) {
    auto P = [&](float x, float w, float dp) {
      vec3 p = sh.side(x, w);
      p.z -= dp;
      return p;
    };
    k.m.st = S(0x0a0b0c, M_PLAIN, .7f);
    k.grid(lin(-.80f, -.555f, 3), lin(0, 1, 3), [&](float x, float v) {
      float t = (x + .80f) / .245f;
      return P(x, lerp(.36f + .06f * (1 - t), .60f - .03f * (1 - t), v), -.004f);
    });
    if (!hi) return;
    k.m.st = paint;
    for (float w : {.42f, .48f, .54f})
      k.grid(lin(-.80f, -.555f, 3), {0, 1}, [&](float x, float v) {
        vec3 p = P(x, w + .012f * v, 0);
        p.z += v > .5f ? .016f : .004f;
        return p;
      });
    k.m.st = trim;
    k.grid(cuts(-1.1f, .86f, .25f), {0, 1, 2}, [&](float x, float v) { return P(x, .285f + .014f * v, v == 1 ? -.009f : -.001f); });
  });
  if (hi)
    for (float z : {s.seat.z, -s.seat.z}) seat(o.body, {s.seat.x, s.seat.y - .10f, z}, .235f, seatF, .42f, .29f);
  if (hi) {
    MB m(&o.body);
    m.st = S(0x1a1a1c, M_CLOTH, .9f);
    m.bbox({-.58f, .2f, -.74f}, {-.53f, .76f, .74f});
    m.bbox({-.60f, .76f, -.50f}, {-.55f, .96f, .50f});
    m.st = S(0x3a3c3e, M_METAL, .4f, 0, .5f);
    m.roundBox({-1.05f, .62f, 0}, {.36f, .16f, .30f}, .04f);
    m.st = S(0xb8201c, M_PLAIN, .35f);
    for (float z : {-.2f, .2f}) m.roundBox({-1.05f, .79f, z}, {.32f, .035f, .07f}, .02f);
  }
  cockpit(1.12f, -.55f, .735f, .74f, inner, .20f);
  underside(.135f, 1.95f, -1.95f, .74f);
  engineBay(1.05f, 1.80f, .52f, .22f, .52f, 0, 0x2a2c2e);
  plates(.31f, .45f, VP_BUMP_R, .016f, .016f);
  mirrors(.74f, .835f, paint, {.055f, .05f, .10f});
  if (hi) {
    MB g(&o.body);
    flag(g, on(sh.L, .765f, .006f), .26f, .055f, CarSigns::badge[3]);
  }
}

void CarBuild::roundTail(float t, float w, float r, bool rev) {  // round lamp in a dark ring
  both(o.body, [&](Pen &k) {
    vec3 p = B(t, w, -.004f);
    if (!hi) {
      k.m.st = S(0x9a1016, M_PLAIN, .12f);
      k.turn(p, {-1, 0, 0}, {{r, 0}, {.001f, .012f}}, 8);
      return;
    }
    k.m.st = S(0x2a2c30, M_METAL, .3f, 0, .7f);
    k.turn(p, {-1, 0, 0}, {{r * 1.14f, -.004f}, {r * 1.12f, .010f}, {r, .010f}, {r, 0}}, 20);
    k.m.st = S(0x9a1016, M_PLAIN, .10f);
    k.turn(p, {-1, 0, 0}, {{r, .003f}, {r * .7f, .014f}, {r * .42f, .018f}}, 20);
    k.m.st = rev ? S(0xc9ced0, M_PLAIN, .10f) : S(0xc46a12, M_PLAIN, .10f);
    k.turn(p, {-1, 0, 0}, {{r * .42f, .018f}, {.001f, .022f}}, 14);
  });
  auto lit = [&](Mesh &a, Mesh &b, unsigned c, float e, float r0, float r1) {
    pair(a, b, [&](Pen &k) {
      k.m.st = S(c, M_GLOW, .5f, e);
      k.turn(B(t, w, -.024f), {-1, 0, 0}, {{r0, 0}, {r1, .004f}}, 16);
    });
  };
  lit(o.lit[LT_TAIL], o.lit[LT_TAIL], 0xa80f12, 0, r * .95f, r * .44f);
  lit(o.lit[LT_BRAKE], o.lit[LT_BRAKE], 0xff2214, .28f, r * .95f, r * .44f);
  if (rev)
    lit(o.lit[LT_REV], o.lit[LT_REV], 0xf4f8ff, .25f, r * .42f, .001f);
  else
    lit(o.lit[LT_IND_L], o.lit[LT_IND_R], 0xff9a1e, .3f, r * .42f, .001f);
}

void CarBuild::muscle() {
  const CarDef &c = sh.d;
  seatF = S(0x17181a, M_PLAIN, .5f);
  inner = S(0x1c1d20, M_PLAIN, .6f);
  handleF = chrome;
  setHelm(.50f, .28f);
  hood(2.36f, .74f, c.bowF * .8f);
  trunk(-2.36f, -2.12f, c.bowR * .5f, .0f, 0);
  float w0 = .575f, w1 = .725f;
  fascia(o.body, false, 0, sh.uOf(2.20f), c.yF + .004f, {{0, .80f, w0, w1}}, paint);
  grille(0, .80f, w0, w1, 0, 9, S(0x2c2e31, M_METAL, .4f, 0, .4f), .07f);
  surround(o.body, false, 0, .80f, w0, w1, .012f, chrome);
  pair(o.part[VP_LAMP_L], o.part[VP_LAMP_R], [&](Pen &k) {
    for (float t : {.52f, .69f}) {
      vec3 p = F(t, .65f, .012f);
      k.m.st = chrome;
      k.turn(p, {1, 0, 0}, {{.078f, -.05f}, {.080f, .012f}, {.070f, .014f}, {.066f, .0f}}, 20);
      k.m.st = S(0xf2f4f6, M_METAL, .14f, 0, .55f);
      if (hi) {
        k.turn(p, {1, 0, 0}, {{.012f, -.06f}, {.045f, -.045f}, {.066f, .0f}}, 16);
        k.m.st = S(0xffffff, M_PLAIN, .1f);
        k.m.ball(p - vec3{.04f, 0, 0}, {.014f, .012f, .012f}, 8, 5);
      } else
        k.turn(p, {1, 0, 0}, {{.066f, 0}, {.001f, .004f}}, 10);
    }
  });
  if (hi)
    pair(o.pane[VP_LAMP_L], o.pane[VP_LAMP_R], [&](Pen &k) {
      k.m.st = S(0xc8d2d6, M_PANE, .05f, 0, .02f);
      for (float t : {.52f, .69f}) k.turn(F(t, .65f, .012f), {1, 0, 0}, {{.066f, .004f}, {.045f, .013f}, {.001f, .018f}}, 16);
    });
  pair(o.lit[LT_HEAD_L], o.lit[LT_HEAD_R], [&](Pen &k) {
    k.m.st = S(0xfff0d0, M_GLOW, .5f, .5f);
    for (float t : {.52f, .69f}) k.turn(F(t, .65f, .0f), {1, 0, 0}, {{.062f, .010f}, {.001f, .012f}}, 14);
  });
  o.head = F(.60f, .65f);
  pair(o.lit[LT_IND_L], o.lit[LT_IND_R], [&](Pen &k) {
    k.m.st = S(0xff9a1e, M_GLOW, .5f, .3f);
    k.grid({.50f, .66f}, {.315f, .355f}, [&](float t, float w) { return F(t, w, -.014f); });
  });
  if (hi)
    both(o.body, [&](Pen &k) {
      k.m.st = S(0xb86a18, M_PLAIN, .15f);
      k.grid({.50f, .58f, .66f}, {.315f, .355f}, [&](float t, float w) { return F(t, w, -.008f); });
      k.m.st = S(0xa02a1c, M_PLAIN, .15f);
      k.grid({-2.18f, -2.10f}, {.60f, .635f}, [&](float x, float w) { return sh.side(x, w, .006f); });
    });
  both(o.body, [&](Pen &k) {
    float te = sh.uOf(c.axF + c.ra);
    k.m.st = paint;
    k.grid(cuts(0, te, step), {.20f, .29f, .375f}, [&](float t, float w) { return F(t, w); });
    float tr = sh.L - sh.uOf(c.axR - c.ra);
    k.grid(cuts(0, tr, step), {.22f, .30f, .385f}, [&](float t, float w) { return B(t, w); });
  });
  bumper(false, .37f, c.yF, 0, 0, 0, chrome, .030f);
  bumper(true, .38f, c.yR, 0, 0, 0, chrome, .030f);
  fascia(o.body, true, 0, sh.L - sh.uOf(-2.20f), c.yR + .004f, {{0, .84f, .59f, .77f}}, paint);
  both(o.body, [&](Pen &k) {
    k.m.st = S(0x111214, M_PLAIN, .4f);
    k.grid(cuts(0, .84f, step), {.59f, .77f}, [&](float t, float w) { return B(t, w, .012f); });
  });
  for (int i = 0; i < 3; i++) taillamp(.30f + i * .17f, .455f + i * .17f, .62f, .745f, i == 0 ? 0 : i == 1 ? 0 : 0, 50);
  taillamp(.655f, .78f, .625f, .650f, 1, 0);
  taillamp(.21f, .275f, .64f, .72f, 2, 0);
  surround(o.body, true, 0, .84f, .59f, .77f, .010f, chrome);
  const Edge a = line(.60f, .605f), d = line(-.70f, -.74f);
  wing(o.body, .60f, 2.20f, a, false);
  wing(o.body, -2.20f, -.735f, d, true);
  arches(paint);
  door(0, d, a, inner, -.55f, .735f);
  o.pivot[VP_DOOR_FL] = {.60f, .55f, -.90f};
  o.pivot[VP_DOOR_FR] = {.60f, .55f, .90f};
  glasshouse({{{0, .045f, 0}, {2, -.71f, -.68f}, 0}, {{2, -.75f, -.71f}, {2, -1.40f, -.90f}, -1}}, .87f, .92f, chrome, trim);
  {
    Pen k(&o.part[VP_HOOD]);
    k.m.st = paint;
    k.hy = .8f;
    k.grid(lin(1.05f, 1.72f, n(7)), lin(-1, 1, n(12)), [&](float x, float b) {
      vec3 p = sh.top(x, b * .24f);
      p.y += scoopY(x, p.z) + .001f;
      return p;
    });
    k.m.st = dark;
    k.grid(lin(-1, 1, n(8)), {0, 1}, [&](float b, float v) {
      float z = b * .24f;
      vec3 p = sh.top(1.715f, z);
      p.y += v * .072f * powf(std::max(0.f, 1 - powf(fabsf(b), 4)), .5f);
      return p;
    });
  }
  {
    Pen k(&o.part[VP_TRUNK]);
    k.m.st = paint;
    k.hy = .85f;
    k.grid(lin(-.86f, .86f, n(12)), {0, 1, 2, 3}, [&](float z, float v) {
      static const vec2 pr[] = {{.12f, .001f}, {.02f, .035f}, {-.05f, .060f}, {-.055f, .0f}};
      int i = std::min(2, (int)v);
      vec2 p = pr[i] + (pr[i + 1] - pr[i]) * (v - i);
      vec3 q_ = sh.top(-2.33f + .02f * z * z + std::max(-.02f, p.x), z);
      return vec3{-2.33f + p.x + .10f * powf(fabsf(z), 3), q_.y + p.y, z};
    });
  }
  seats({s.seat, {-.95f, .54f, 0}}, .56f);
  shelf(-1.22f, .86f, .74f);
  cockpit(.66f, -1.24f, .895f, .80f, inner, .25f);
  underside(.195f, 2.2f, -2.25f, .78f);
  exhaust(-2.45f, .245f, .46f, .034f, .3f, true);
  engineBay(.72f, 2.22f, .70f, .32f, .80f, 8, 0xe06a1a);
  boot(-2.30f, -2.05f, .68f, .40f, .86f);
  plates(.455f, .465f, VP_BUMP_R, .036f, .036f);
  mirrors(.42f, .945f, chrome, {.045f, .045f, .07f});
  if (hi) {
    MB g(&o.body);
    flag(g, on(sh.L, .815f, .006f), .24f, .05f, CarSigns::badge[4]);
  }
}

void CarBuild::suv() {
  const CarDef &c = sh.d;
  hasLid[1] = false;
  seatF = S(0x8a7a62, M_PLAIN, .55f);
  inner = S(0x7a6e5e, M_PLAIN, .7f);
  setHelm(.46f, .32f);
  hood(2.36f, 1.17f, c.bowF * .8f);
  Finish clad = S(0x4a4d50, M_PLAIN, .6f);
  float w0 = .735f, w1 = .915f, l0 = .54f, l1 = sh.uOf(2.24f);
  fascia(o.body, false, 0, sh.uOf(2.16f), c.yF + .006f, {{0, .50f, w0, w1 + .01f}, {l0, l1, w0 + .02f, w1}}, paint);
  grille(0, .50f, w0, w1 + .01f, 0, 4, chrome, .07f);
  surround(o.body, false, 0, .50f, w0, w1 + .01f, .022f, chrome, .012f);
  headlamp(l0, l1, w0 + .02f, w1, .09f, {{.65f, .835f, .066f}}, sh.uOf(2.40f), l1);
  float r0 = .80f, r1 = sh.L - sh.uOf(-2.27f), v0 = .74f, v1 = 1.07f;
  fascia(o.body, true, .785f, sh.L - sh.uOf(-2.18f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
  taillamp(r0, r1, .86f, v1, 0, 40);
  taillamp(r0, r1, .80f, .855f, 1, 0);
  taillamp(r0, r1, v0, .795f, 2, 0);
  bumper(false, .38f, c.yF, .55f, .45f, .55f, clad, .014f);
  bumper(true, .40f, c.yR, 0, 0, 0, clad, .014f);
  side4(line(.985f, .995f), line(-.07f, -.08f), line(-.08f, -.09f), line(-.985f, -1.10f, .5f, 1.1f, .01f), 2.16f, -2.18f, clad);
  glasshouse({{{0, .06f, 0}, {2, -.035f, -.095f}, 0}, {{2, -.125f, -.165f}, {2, -1.06f, -1.02f}, 1}, {{2, -1.16f, -1.12f}, {1, .13f, 0}, -1}}, .86f, .92f,
             trim, trim, false);
  tailgate(.785f, c.yR + .012f, .08f);
  seats({s.seat, {-.72f, .90f, 0}, {-1.62f, .92f, 0}}, .64f);
  cockpit(1.08f, -2.30f, 1.17f, .88f, inner, .48f);
  underside(.36f, 2.25f, -2.3f, .84f);
  exhaust(-2.40f, .40f, .55f, .034f);
  engineBay(1.12f, 2.28f, .74f, .48f, 1.08f, 8, 0x3a3c40);
  plates(.585f, .585f, VP_BUMP_R, .022f, .022f);
  mirrors(.80f, 1.24f, trim, {.06f, .085f, .11f});
  doorStrips(.62f, .10f, .985f, -.07f, -.08f, -.985f, clad);
  moulding(o.body, -2.17f, -1.98f, .62f, .10f, .014f, clad);
  antenna({1.30f, 1.13f, .86f}, .70f, {-.3f, 1, 0});
  if (!hi) {
    MB m(&o.body);
    m.st = trim;
    for (float q_ : {-1.f, 1.f}) {
      vec3 a = sh.roof(.12f, q_ * .86f), b = sh.roof(.9f, q_ * .86f);
      m.box((a + b) * .5f + vec3{0, .05f, 0}, {(a.x - b.x) * .5f, .015f, .015f});
    }
    return;
  }
  Pen k(&o.body);
  k.m.st = trim;
  for (float q_ : {-1.f, 1.f}) {
    std::vector<vec3> r;
    for (int i = 0; i <= 6; i++) {
      vec3 p = sh.roof(.10f + i * .135f, q_ * .86f);
      p.y += i == 0 || i == 6 ? .0f : .055f;
      r.push_back(p);
    }
    k.m.tube(r, .014f, 6);
  }
  for (float a : {.35f, .68f}) {
    vec3 p = sh.roof(a, .86f), m_ = sh.roof(a, 0);
    k.bar({p.x, m_.y + .035f, -p.z}, {p.x, m_.y + .035f, p.z}, .025f, .010f, {0, 1, 0});
  }
  MB g(&o.part[VP_TRUNK]);
  flag(g, on(sh.L - .45f, .94f, .006f), .36f, .075f, CarSigns::badge[5]);
  MB st(&o.body);
  st.st = S(0x1a1c1e, M_PLAIN, .7f);
  for (float q_ : {-1.f, 1.f}) st.roundBox({.0f, .38f, q_ * 1.0f}, {.92f, .018f, .06f}, .012f);
}
