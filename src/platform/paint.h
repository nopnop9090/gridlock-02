// A small painter in software: antialiased shapes and lettering into a picture in memory, the same on every system. Names and behaviour follow the part of
// Core Graphics that the game was written against, so its signs read as before; nothing of Apple's is behind them. y points up, and the first row in memory is
// the top one. One context belongs to one thread at a time; different threads may paint into different contexts, also with the same font.
#pragma once
#include <cstddef>
#include <cstdint>

typedef double CGFloat;
struct CGPoint {
  CGFloat x, y;
};
struct CGSize {
  CGFloat width, height;
};
struct CGRect {
  CGPoint origin;
  CGSize size;
};
inline CGPoint CGPointMake(CGFloat x, CGFloat y) { return {x, y}; }
inline CGSize CGSizeMake(CGFloat w, CGFloat h) { return {w, h}; }
inline CGRect CGRectMake(CGFloat x, CGFloat y, CGFloat w, CGFloat h) { return {{x, y}, {w, h}}; }

struct CGContext;
typedef CGContext *CGContextRef;

enum CGLineCap { kCGLineCapButt, kCGLineCapRound, kCGLineCapSquare };
enum CGLineJoin { kCGLineJoinMiter, kCGLineJoinRound, kCGLineJoinBevel };
enum CGBlendMode { kCGBlendModeNormal, kCGBlendModeClear };
enum CGTextDrawingMode { kCGTextFill, kCGTextStroke, kCGTextFillStroke };

// Pictures: four bytes a pixel, red green blue alpha with the colours already multiplied by alpha, or one byte of grey. data is the caller's, with h rows of
// w pixels and no gaps, and is painted on as it is; without data the context keeps its own, empty at first.
CGContextRef CGBitmapContextCreateRGBA(void *data, int w, int h);
CGContextRef CGBitmapContextCreateGray(void *data, int w, int h);
uint8_t *CGBitmapContextGetData(CGContextRef g);
void CGContextRelease(CGContextRef g);

void CGContextSaveGState(CGContextRef g);
void CGContextRestoreGState(CGContextRef g);
void CGContextTranslateCTM(CGContextRef g, CGFloat x, CGFloat y);
void CGContextScaleCTM(CGContextRef g, CGFloat x, CGFloat y);
void CGContextRotateCTM(CGContextRef g, CGFloat a);

void CGContextSetRGBFillColor(CGContextRef g, CGFloat r, CGFloat gr, CGFloat b, CGFloat a);
void CGContextSetRGBStrokeColor(CGContextRef g, CGFloat r, CGFloat gr, CGFloat b, CGFloat a);
void CGContextSetGrayFillColor(CGContextRef g, CGFloat v, CGFloat a);
void CGContextSetGrayStrokeColor(CGContextRef g, CGFloat v, CGFloat a);
void CGContextSetLineWidth(CGContextRef g, CGFloat w);
void CGContextSetLineCap(CGContextRef g, CGLineCap c);
void CGContextSetLineJoin(CGContextRef g, CGLineJoin j);
void CGContextSetMiterLimit(CGContextRef g, CGFloat m);
void CGContextSetBlendMode(CGContextRef g, CGBlendMode m);
void CGContextSetShadow(CGContextRef g, CGSize off, CGFloat blur);  // black, a third; falls behind filled paths

void CGContextMoveToPoint(CGContextRef g, CGFloat x, CGFloat y);
void CGContextAddLineToPoint(CGContextRef g, CGFloat x, CGFloat y);
void CGContextAddQuadCurveToPoint(CGContextRef g, CGFloat cx, CGFloat cy, CGFloat x, CGFloat y);
void CGContextAddCurveToPoint(CGContextRef g, CGFloat ax, CGFloat ay, CGFloat bx, CGFloat by, CGFloat x, CGFloat y);
void CGContextAddRect(CGContextRef g, CGRect r);
void CGContextAddEllipseInRect(CGContextRef g, CGRect r);
void CGContextAddRoundedRect(CGContextRef g, CGRect r, CGFloat rx, CGFloat ry);
void CGContextClosePath(CGContextRef g);
void CGContextFillPath(CGContextRef g);  // nonzero winding; this and the next two use the path up
void CGContextStrokePath(CGContextRef g);
void CGContextClip(CGContextRef g);
void CGContextClipToRect(CGContextRef g, CGRect r);

void CGContextFillRect(CGContextRef g, CGRect r);
void CGContextClearRect(CGContextRef g, CGRect r);
void CGContextStrokeRect(CGContextRef g, CGRect r);
void CGContextFillEllipseInRect(CGContextRef g, CGRect r);
void CGContextStrokeEllipseInRect(CGContextRef g, CGRect r);

// ---- lettering ----
// Asked for by the names macOS has for them; a free typeface of the same character comes out, set so that its capitals are as tall as those of the original.
struct CTFont;
typedef const CTFont *CTFontRef;
typedef uint16_t CGGlyph;

CTFontRef CTFontCreateWithName(const char *name, CGFloat size);
void CTFontRelease(CTFontRef f);
CGFloat CTFontGetCapHeight(CTFontRef f);
CGGlyph CTFontGetGlyph(CTFontRef f, uint32_t code);
CGRect CTFontGetGlyphBounds(CTFontRef f, CGGlyph q);
CGFloat CTFontGetGlyphAdvance(CTFontRef f, CGGlyph q);
void CTFontDrawGlyph(CTFontRef f, CGGlyph q, CGPoint at, CGContextRef g);
CGFloat CTTextWidth(CTFontRef f, const char *utf8);                                                    // kerned
void CTTextDraw(CTFontRef f, const char *utf8, CGFloat x, CGFloat y, CGTextDrawingMode m, CGContextRef g);  // from the start of the base line
