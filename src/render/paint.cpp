// GRIDLOCK '02 - painting signs and labels into texture atlases
#include "render/paint.h"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <vector>

#include "platform/gl.h"
#include "platform/paint.h"
#include "platform/system.h"
#include "core/math.h"
#include "render/renderer.h"
#include "render/renderer_frame.h"

void Paint::frame(unsigned c, float inset, float lw) {
  col(rgb(c));
  CGContextSetLineWidth(g, lw);
  CGContextStrokeRect(g, CGRectMake(inset, inset, w - 2 * inset, h - 2 * inset));
}

void Paint::disc(unsigned c, float x, float y, float rx, float ry, float a) {
  if (ry < 0) ry = rx;
  col(rgb(c), a);
  CGContextFillEllipseInRect(g, CGRectMake(x - rx, y - ry, 2 * rx, 2 * ry));
}

void Paint::ring(unsigned c, float x, float y, float r, float lw) {
  col(rgb(c));
  CGContextSetLineWidth(g, lw);
  CGContextStrokeEllipseInRect(g, CGRectMake(x - r, y - r, 2 * r, 2 * r));
}

void Paint::line(unsigned c, float x0, float y0, float x1, float y1, float lw) {
  col(rgb(c));
  CGContextSetLineWidth(g, lw);
  CGContextSetLineCap(g, kCGLineCapRound);
  CGContextMoveToPoint(g, x0, y0);
  CGContextAddLineToPoint(g, x1, y1);
  CGContextStrokePath(g);
}

void Paint::poly(unsigned c, std::vector<vec2> p, float a) {
  col(rgb(c), a);
  CGContextMoveToPoint(g, p[0].x, p[0].y);
  for (size_t i = 1; i < p.size(); i++) CGContextAddLineToPoint(g, p[i].x, p[i].y);
  CGContextClosePath(g);
  CGContextFillPath(g);
}

// Centred text, shrunk to fit maxW. align: -1 left, 0 centre, 1 right. outline > 0 draws a stroke behind the fill.
void Paint::text(const char *s, const char *font, float size, float x, float y, unsigned c, float maxW, int align, unsigned oc, float outline,
                 float rot) {
  for (int pass = 0; pass < 2; pass++) {
    CTFontRef f = CTFontCreateWithName(font, size);
    float W = (float)CTTextWidth(f, s), cap = (float)CTFontGetCapHeight(f);
    if (pass == 0 && W > maxW)
      size *= maxW / W;
    else {
      CGContextSaveGState(g);
      CGContextTranslateCTM(g, x, y);
      CGContextRotateCTM(g, rot);
      float ox = align < 0 ? 0 : align > 0 ? -W : -W * .5f;
      if (outline > 0) {
        col(rgb(oc));
        CGContextSetLineWidth(g, outline);
        CGContextSetLineJoin(g, kCGLineJoinRound);
        CTTextDraw(f, s, ox, -cap * .5f, kCGTextFillStroke, g);
      }
      col(rgb(c));
      CTTextDraw(f, s, ox, -cap * .5f, kCGTextFill, g);
      CGContextRestoreGState(g);
      pass = 2;
    }
    CTFontRelease(f);
  }
}

void Atlas::turn() {
  page.push_back((uint8_t *)sys::pages(BYTES));
  ctx.push_back(CGBitmapContextCreateRGBA(page.back(), N, N));
  cx = cy = 4;
  rowH = 0;
}

// Paints a w x h pixel picture (at most 2040 each way) and returns its UVs as (left, bottom, right, top). Similar heights in a row pack best.
vec4 Atlas::add(int w, int h, const std::function<void(Paint &)> &fn) {
  if (cx + w + 4 > N) {
    cx = 4;
    cy += rowH + 8;
    rowH = 0;
  }
  if (cy + h + 4 > N) turn();
  CGContextRef g = ctx.back();
  float pg = (float)page.size() - 1;
  CGContextSaveGState(g);
  CGContextTranslateCTM(g, cx, cy);
  CGContextClipToRect(g, CGRectMake(0, 0, w, h));
  Paint p{g, (float)w, (float)h};
  fn(p);
  CGContextRestoreGState(g);
  float o = .5f;
  vec4 r{pg + (cx + o) / N, (N - cy - o) / N, pg + (cx + w - o) / N, (N - cy - h + o) / N};
  cx += w + 8;
  rowH = std::max(rowH, h);
  return r;
}

void Atlas::finish() {
  glGenTextures(1, &R.atlas);
  glBindTexture(GL_TEXTURE_2D_ARRAY, R.atlas);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 5);
  for (int l = 0; l < 6; l++)
    glTexImage3D(GL_TEXTURE_2D_ARRAY, l, GL_SRGB8_ALPHA8, N >> l, N >> l, (GLsizei)page.size(), 0, GL_RGBA, GL_UNSIGNED_BYTE,
                 nullptr);  // all sizes at once, and every page waited for: else the driver keeps two more copies of the lot, 400 MB
  for (size_t k = 0; k < page.size(); k++) {
    uint8_t *px = page[k];
    for (size_t i = 0; i < BYTES; i += 4) {
      int a = px[i + 3];
      if (a && a < 255)
        for (int c = 0; c < 3; c++) px[i + c] = (uint8_t)std::min(255, px[i + c] * 255 / a);
    }
    glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, (GLint)k, N, N, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    glFinish();
    CGContextRelease(ctx[k]);
    sys::unpage(px, BYTES);
  }  // from the system and back to it: freed the usual way these pages would stay with the program
  glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, 16);
  page.clear();
  ctx.clear();
  page.shrink_to_fit();
}
