// Drawing in one bit; a set bit is ink. The glass is 528 x 792. Turned, the picture is drawn as it is looked at, 792 x 528, and turned back on its way out.
#pragma once
#include "base.h"
struct IconPic { u8 w, h; u32 off; };
#include "gen/icons.inc"
constexpr int PW = 528, PH = 792, PSTRIDE = PW / 8, PBYTES = PSTRIDE * PH; // the glass
constexpr int BAR = 734, RAIL = PH - BAR;                  // the bar of the front keys: always the same strip of the glass, 58 thick; upright it lies under the page, turned it stands beside it
extern int W, H, KEYS;                                     // the page as it stands: how wide, how high, and where its body ends
struct Glyph { u16 cp, adv; i16 x, y; u8 w, h; u32 off; };  // adv in sixteenths of a pixel; y: top edge above the baseline
struct Kern { u16 a, b; i16 v; };                           // in thousandths of the size
struct Font { i16 size, cap, xh, asc, desc, n; const Glyph* g; const u8* bits; const Kern* kern; i32 kerns; };
struct Rect { i16 x, y, w, h; Rect() = default; constexpr Rect(int X, int Y, int W_, int H_) : x((i16)X), y((i16)Y), w((i16)W_), h((i16)H_) {} constexpr int r() const { return x + w; } constexpr int b() const { return y + h; } };
extern const Font F_b18, F_r20, F_r22, F_b22, F_r26, F_b26, F_r30, F_b30, F_r34, F_b34, F_b40, F_l40, F_b56, F_l56, F_l72, F_b96, F_l176, F_b176, F_b300, F_b340;
struct Point { int x, y; };
enum Corner { C_TL = 1, C_TR = 2, C_BR = 4, C_BL = 8, C_ALL = 15 };
struct Ink { int l, r; };                                   // the drawn part of a line, from its pen's start; r is past the end

namespace gfx {
extern u8 fb[PBYTES]; extern bool dark;                     // dark: Ink, the theme with white on black
extern int turn, CW, CH, STRIDE, ox;                        // 0 upright; 1 its top to the left, the keys on the right; 3 its top to the right. The whole picture, and where the page begins in it
extern bool lay;                                            // while set, everything is drawn as the glass stands upright, however the page is turned: the bar's words stay where they are when it turns
Point glassAt(int x, int y);                                // in half pixels: a place of the upright glass, as a place of the page
void stand(int turn, bool rail);                            // rail: the page leaves room for the keys
// Over a picture in grays the page is only what stands on it: every area that is filled is remembered as a card, and between the cards the picture shows
struct Card { i16 x, y, w, h; u8 r, corners; };             // on the glass, however the page stands
extern bool over; extern Card cards[40]; extern int cardN; void coverRow(const Card* c, int n, int y, u8* bits); // which dots of a row belong to these cards
const u8* glassRow(int y);                                     // one row of the glass, turned if it must be
void glassCols(int x, u8* out);                               // eight columns of it, 99 bytes each from the top down: what the X3's panel is fed with
void clear(); void flood(int c);                            // the whole picture, the rail too
void clip(int x, int y, int w, int h); void noClip();
void px(int x, int y, int c); int at(int x, int y);
void fill(int x, int y, int w, int h, int c = 1);
void rfill(int x, int y, int w, int h, int r, int c = 1, int corners = C_ALL);
void rframe(int x, int y, int w, int h, int r, int t = 2, int c = 1, int corners = C_ALL);
void dots(int x, int y, int w, int c = 1);                  // the dotted line between rows
void vdots(int x, int y, int h, int c = 1);
void fade(int x, int y, int w, int h);                      // every other pixel goes: what lies behind a sheet
void tint(int x, int y, int w, int h, int step, int c = 1); // light dots: an area, not a word
void line(int x0, int y0, int x1, int y1, int t, int c = 1); // in half pixels, round ends
void disc(int cx, int cy, int d, int c = 1); void ring(int cx, int cy, int d, int t, int c = 1); // centre in half pixels
int sine(int degrees);                                      // in thousandths
void arc(int cx, int cy, int d, int t, int from, int to, int c = 1); // a part of a ring: degrees, clockwise from the top
void icon(int ic, int size, int cx, int cy, int c = 1);     // the middle of its ink on cx, cy (half pixels)
Rect iconInk(int ic, int size, int cx, int cy);
const Glyph* glyph(const Font& f, u32 cp);
int text(const char* s, int x, int base, const Font& f, int c = 1, int bytes = 1 << 30, int track = 0); // where the pen ends
int width(const char* s, const Font& f, int bytes = 1 << 30, int track = 0);
Ink ink(const char* s, const Font& f, int bytes = 1 << 30, int track = 0);
int fit(const char* s, const Font& f, int max);             // how many bytes fit in max pixels
}
struct Col { int x_, w_; Col(int x, int w) : x_(gfx::ox), w_(W) { gfx::ox += x; W = w; } ~Col() { gfx::ox = x_; W = w_; } }; // a page within the page, with sides of its own: what is drawn for a page stands in a column
enum { PR_TEXT, PR_BOX, PR_ICON, PR_MISSING, PR_SHAPE, PR_RULE, PR_UP }; enum { PF_CUT = 1, PF_MIDX = 2, PF_MIDY = 4, PF_ICON = 8, PF_RUN = 16 }; // PF_RUN: one word of running text, its neighbour is a word space away
#ifdef X3_PROBE  // what the tests measure: every box with something that must stand in its middle, every word
struct Probe { u8 kind, flags; i16 x, y, w, h, base, cap; i16 il, it, ir, ib; };
void probeAdd(int kind, int flags, Rect box, int base, int cap, Rect ink); void probeClear(); void probeCover(Rect r); void probeCut(const char* whole); void probeAgain(); void probeSmall(const char* s); // the whole of a text that had to be shortened
#else
inline void probeAdd(int, int, Rect, int, int, Rect) {} inline void probeClear() {} inline void probeCover(Rect) {} inline void probeCut(const char*) {} inline void probeAgain() {} inline void probeSmall(const char*) {}
#endif
