#define X3_ICON_BITS
#include "gfx.h"
#include "gen/fonts.inc"

int W = PW, H = PH, KEYS = BAR;
namespace gfx {
bool lay;
alignas(4) u8 fb[PBYTES]; bool dark; int turn, CW = PW, CH = PH, STRIDE = PSTRIDE, ox; // the page counts from its own left side; ox is added at the very bottom
static int cx0 = 0, cy0 = 0, cx1 = PW, cy1 = PH;
void stand(int t, bool rail) { turn = t; CW = t ? PH : PW; CH = H = t ? PW : PH; STRIDE = CW / 8; W = t && rail ? CW - RAIL : CW; KEYS = t ? CH : BAR; ox = t == 3 && rail ? RAIL : 0; noClip(); }
const u8* glassRow(int y) {
  if (!turn) return fb + y * PSTRIDE; static u8 out[PSTRIDE]; // a row of the glass is a column of the picture: 1, from the bottom up; 3, from the top down
  int x = turn == 1 ? y : PH - 1 - y, sh = 7 - (x & 7); const u8* p = fb + (x >> 3) + (turn == 1 ? (PW - 1) * STRIDE : 0); int d = turn == 1 ? -STRIDE : STRIDE;
  for (int i = 0; i < PSTRIDE; i++) { u32 v = 0; for (int k = 0; k < 8; k++, p += d) v = v << 1 | (*p >> sh & 1); out[i] = (u8)v; } return out;
}
static u64 across(u64 v) { u64 t = (v ^ v >> 7) & 0x00aa00aa00aa00aaull; v ^= t ^ t << 7; t = (v ^ v >> 14) & 0x0000cccc0000ccccull; v ^= t ^ t << 14; t = (v ^ v >> 28) & 0x00000000f0f0f0f0ull; return v ^ t ^ t << 28; } // 8 x 8 dots, rows for columns
void glassCols(int x, u8* o) { // eight columns of it from x, each from the top down: when the picture lies on its side, those are rows of its own
  if (turn == 1) { for (int k = 0; k < 8; k++) memcpy(o + k * (PH / 8), fb + (PW - 1 - x - k) * STRIDE, PH / 8); return; }
  if (turn) { for (int k = 0; k < 8; k++) { const u8* p = fb + (x + k) * STRIDE + STRIDE; for (int i = 0; i < PH / 8; i++) { u32 v = *--p; v = v >> 4 | v << 4; v = (v >> 2 & 0x33) | (v & 0x33) << 2; *o++ = (u8)((v >> 1 & 0x55) | (v & 0x55) << 1); } } return; }
  const u8* p = fb + (x >> 3); for (int i = 0; i < PH / 8; i++, o++) { u64 v = 0; for (int k = 0; k < 8; k++, p += PSTRIDE) v = v << 8 | *p; v = across(v); for (int k = 0; k < 8; k++) o[k * (PH / 8)] = (u8)(v >> (56 - 8 * k)); }
}
void clear() { memset(fb, dark ? 0xff : 0, sizeof fb); noClip(); probeClear(); }
void flood(int c) { memset(fb, (c != 0) != dark ? 0xff : 0, sizeof fb); }
void clip(int x, int y, int w, int h) { x += ox; cx0 = hi(0, x); cy0 = hi(0, y); cx1 = lo(CW, x + w); cy1 = lo(CH, y + h); }
void noClip() { cx0 = cy0 = 0; cx1 = CW; cy1 = CH; }
Point glassAt(int x, int y) { return !turn ? Point{x, y} : turn == 1 ? Point{y - 2 * ox, 2 * PW - x} : Point{2 * PH - y - 2 * ox, x}; }
void px(int x, int y, int c) { if (lay && turn) { int a = x; x = turn == 1 ? y : PH - 1 - y; y = turn == 1 ? PW - 1 - a : a; } else x += ox; if (x < cx0 || y < cy0 || x >= cx1 || y >= cy1) return; u8 m = 0x80 >> (x & 7); u8& b = fb[y * STRIDE + (x >> 3)]; if ((c != 0) != dark) b |= m; else b &= ~m; }
int at(int x, int y) { x += ox; return x < 0 || y < 0 || x >= CW || y >= CH ? 0 : (((fb[y * STRIDE + (x >> 3)] >> (7 - (x & 7))) & 1) != 0) != dark; }
static void span(int x0, int x1, int y, int c) {
  if (lay && turn) { for (; x0 < x1; x0++) px(x0, y, c); return; }
  if (y < cy0 || y >= cy1) return; x0 = hi(x0 + ox, cx0); x1 = lo(x1 + ox, cx1); if (x0 >= x1) return;
  bool on = (c != 0) != dark; u8* p = fb + y * STRIDE; int a = x0 >> 3, b = (x1 - 1) >> 3; u8 ma = 0xff >> (x0 & 7), mb = (u8)(0xff << (7 - ((x1 - 1) & 7)));
  if (a == b) ma &= mb; if (on) p[a] |= ma; else p[a] &= ~ma; if (a == b) return;
  for (int i = a + 1; i < b; i++) p[i] = on ? 0xff : 0; if (on) p[b] |= mb; else p[b] &= ~mb;
}
bool over; Card cards[40]; int cardN;
static void rowSpan(int x, int y, int w, int h, int r, int cs, int j, int& a, int& b);
static bool within(const Card& c, int x, int y) { if (y < c.y || y >= c.y + c.h) return false; int a, b; rowSpan(c.x, c.y, c.w, c.h, c.r, c.corners, y, a, b); return x >= a && x < b; }
static void opaque(int x, int y, int w, int h, int r, int cs) {
  if (w < 24 || h < 24) return; Card c = {(i16)x, (i16)y, (i16)w, (i16)h, (u8)(cs ? r : 0), (u8)cs}; if (!lay) { x += ox; if (turn == 1) c = {(i16)(PW - y - h), (i16)x, (i16)h, (i16)w, c.r, (u8)((cs << 1 | cs >> 3) & 15)}; else if (turn == 3) c = {(i16)y, (i16)(PH - x - w), (i16)h, (i16)w, c.r, (u8)((cs >> 1 | cs << 3) & 15)}; else c.x = (i16)x; }
  const int x0 = hi(0, (int)c.x), y0 = hi(0, (int)c.y), x1 = lo(PW, c.x + c.w), y1 = lo(PH, c.y + c.h); if (x0 >= x1 || y0 >= y1) return; for (int i = 0; i < cardN; i++) { const Card& o = cards[i]; if (!memcmp(&o, &c, sizeof c) || (within(o, x0, y0) && within(o, x1 - 1, y0) && within(o, x0, y1 - 1) && within(o, x1 - 1, y1 - 1))) return; } if (cardN < COUNT(cards)) cards[cardN++] = c;
}
void coverRow(const Card* c, int n, int y, u8* m) { memset(m, 0, PSTRIDE); for (; n--; c++) { if (y < c->y || y >= c->y + c->h) continue; int a, b; rowSpan(c->x, c->y, c->w, c->h, c->r, c->corners, y, a, b); a = hi(a, 0); b = lo(b, PW); if (a >= b) continue; const int i = a >> 3, j = (b - 1) >> 3; const u8 f = (u8)(0xff >> (a & 7)), g = (u8)(0xff << (7 - ((b - 1) & 7))); if (i == j) m[i] |= f & g; else { m[i] |= f; for (int k = i + 1; k < j; k++) m[k] = 0xff; m[j] |= g; } } }
static void shape(int k, int x, int y, int w, int h, int c) { Rect r = {(i16)x, (i16)y, (i16)w, (i16)h}; if (c && k == PR_SHAPE && w <= 3 && h >= 60) k = PR_UP; /* a line that stands */ if (c && !(lay && turn) && (k == PR_UP ? true : k == PR_RULE ? w >= 60 && h <= 3 : w >= 20 && h >= 10)) probeAdd(k, 0, r, 0, 0, r); }
void fill(int x, int y, int w, int h, int c) { if (over) opaque(x, y, w, h, 0, 0); shape(h <= 3 ? PR_RULE : PR_SHAPE, x, y, w, h, c); for (int j = y; j < y + h; j++) span(x, x + w, j, c); }
// how far row i of a rounded corner stands in
static int inset(int r, int i) { if (i >= r) return 0; int dy = 2 * (r - i) - 1, k = 0; while (k < r) { int dx = 2 * (r - k) - 1; if (dx * dx + dy * dy <= 4 * r * r) break; k++; } return k; }
static void rowSpan(int x, int y, int w, int h, int r, int cs, int j, int& a, int& b) {
  int i = j - y, k = y + h - 1 - j; a = x; b = x + w;
  if (i < r) { int s = inset(r, i); if (cs & C_TL) a += s; if (cs & C_TR) b -= s; } if (k < r) { int s = inset(r, k); if (cs & C_BL) a = hi(a, x + s); if (cs & C_BR) b = lo(b, x + w - s); }
}
void rfill(int x, int y, int w, int h, int r, int c, int cs) { shape(PR_SHAPE, x, y, w, h, c); r = lo(r, lo(w, h) / 2); if (over) opaque(x, y, w, h, r, cs); for (int j = y; j < y + h; j++) { int a, b; rowSpan(x, y, w, h, r, cs, j, a, b); span(a, b, j, c); } }
void rframe(int x, int y, int w, int h, int r, int t, int c, int cs) {
  shape(PR_SHAPE, x, y, w, h, c);   r = lo(r, lo(w, h) / 2);
  for (int j = y; j < y + h; j++) { int a, b, p, q; rowSpan(x, y, w, h, r, cs, j, a, b); if (j < y + t || j >= y + h - t) { span(a, b, j, c); continue; } rowSpan(x + t, y + t, w - 2 * t, h - 2 * t, hi(0, r - t), cs, j, p, q); span(a, p, j, c); span(q, b, j, c); }
}
void dots(int x, int y, int w, int c) { shape(PR_RULE, x, y, w, 1, c); for (int i = x + (w - 1) % 4 / 2; i < x + w; i += 4) px(i, y, c); }
void vdots(int x, int y, int h, int c) { for (int i = y + (h - 1) % 4 / 2; i < y + h; i += 4) px(x, i, c); }
void fade(int x, int y, int w, int h) { if (over) return; for (int j = y; j < y + h; j++) for (int i = x + ((x + j) & 1); i < x + w; i += 2) px(i, j, 0); }
void tint(int x, int y, int w, int h, int step, int c) { for (int j = y; j < y + h; j++) if (j % step == 0) for (int i = x; i < x + w; i++) if ((i + (j / step & 1) * (step / 2)) % step == 0) px(i, j, c); }
void line(int x0, int y0, int x1, int y1, int t, int c) { // distance of each pixel's middle from the line, in half pixels
  int dx = x1 - x0, dy = y1 - y0; i64 L = (i64)dx * dx + (i64)dy * dy, r2 = (i64)t * t; // t half pixels on each side = width t
  for (int y = (lo(y0, y1) - t) / 2 - 1; y <= (hi(y0, y1) + t) / 2 + 1; y++) for (int x = (lo(x0, x1) - t) / 2 - 1; x <= (hi(x0, x1) + t) / 2 + 1; x++) {
    int ax = 2 * x + 1 - x0, ay = 2 * y + 1 - y0; i64 d = (i64)ax * dx + (i64)ay * dy, q;
    if (d <= 0) q = (i64)ax * ax + (i64)ay * ay; else if (d >= L) { int bx = 2 * x + 1 - x1, by = 2 * y + 1 - y1; q = (i64)bx * bx + (i64)by * by; } else { i64 z = (i64)ax * dy - (i64)ay * dx; if (z * z <= r2 * L) px(x, y, c); continue; }
    if (q <= r2) px(x, y, c);
  }
}
void disc(int cx, int cy, int d, int c) { for (int y = (cy - d) / 2 - 1; y <= (cy + d) / 2 + 1; y++) for (int x = (cx - d) / 2 - 1; x <= (cx + d) / 2 + 1; x++) { int a = 2 * x + 1 - cx, b = 2 * y + 1 - cy; if (a * a + b * b <= d * d) px(x, y, c); } }
void ring(int cx, int cy, int d, int t, int c) { int e = d - 2 * t; for (int y = (cy - d) / 2 - 1; y <= (cy + d) / 2 + 1; y++) for (int x = (cx - d) / 2 - 1; x <= (cx + d) / 2 + 1; x++) { int a = 2 * x + 1 - cx, b = 2 * y + 1 - cy, q = a * a + b * b; if (q <= d * d && q > e * e) px(x, y, c); } }
int sine(int a) { a %= 360; if (a < 0) a += 360; int s = 1; if (a >= 180) a -= 180, s = -1; int p = a * (180 - a); return s * 4 * p * 1000 / (40500 - p); } // Bhaskara: within two thousandths
void arc(int cx, int cy, int d, int t, int from, int to, int c) { // clockwise from the top, in degrees, with round ends
  if (to <= from) return; if (to - from >= 360) { ring(cx, cy, d, t, c); return; } int e = d - 2 * t, x0 = sine(from), y0 = -sine(from + 90), x1 = sine(to), y1 = -sine(to + 90); bool wide = to - from > 180;
  for (int y = (cy - d) / 2 - 1; y <= (cy + d) / 2 + 1; y++) for (int x = (cx - d) / 2 - 1; x <= (cx + d) / 2 + 1; x++) { int a = 2 * x + 1 - cx, b = 2 * y + 1 - cy, q = a * a + b * b; if (q > d * d || q <= e * e) continue; bool p = x0 * b - y0 * a >= 0, z = a * y1 - b * x1 >= 0; if (wide ? p || z : p && z) px(x, y, c); }
  int m = d - t; disc(cx + (m * x0 + (x0 < 0 ? -500 : 500)) / 1000, cy + (m * y0 + (y0 < 0 ? -500 : 500)) / 1000, t, c); disc(cx + (m * x1 + (x1 < 0 ? -500 : 500)) / 1000, cy + (m * y1 + (y1 < 0 ? -500 : 500)) / 1000, t, c);
}
static void blit(const u8* b, int w, int h, int x, int y, int c) {
  int sb = (w + 7) >> 3; if (lay && turn) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if (b[j * sb + (i >> 3)] >> (7 - (i & 7)) & 1) px(x + i, y + j, c); return; }
  x += ox; if (x >= cx1 || y >= cy1 || x + w <= cx0 || y + h <= cy0) return;
  if (x >= cx0 && x + w <= cx1) { // whole bytes at a time
    bool on = (c != 0) != dark; int sh = x & 7, bx = x >> 3;
    for (int j = 0; j < h; j++) { int yy = y + j; if (yy < cy0 || yy >= cy1) continue; const u8* s = b + j * sb; u8* d = fb + yy * STRIDE + bx; for (int i = 0; i < sb; i++) { u8 v = s[i]; if (!v) continue; u8 p = v >> sh, q = (u8)(v << (8 - sh)); if (on) { d[i] |= p; if (sh && q) d[i + 1] |= q; } else { d[i] &= ~p; if (sh && q) d[i + 1] &= ~q; } } }
  } else for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if (b[j * sb + (i >> 3)] >> (7 - (i & 7)) & 1) px(x + i - ox, y + j, c);
}
static const IconPic& pic(int ic, int size) { return size >= 96 ? ICON_96[ic] : size >= 72 ? ICON_72[ic] : size >= 48 ? ICON_48[ic] : size >= 36 ? ICON_36[ic] : ICON_24[ic]; }
Rect iconInk(int ic, int size, int cx, int cy) { const IconPic& p = pic(ic, size); return {(i16)((cx - p.w) >> 1), (i16)((cy - p.h) >> 1), p.w, p.h}; }
#ifdef X3_PROBE
static char saidText[16000]; static int saidN; static void said(const char* s, int n) { for (int i = 0; i < n && s[i] && saidN + 3 < (int)sizeof saidText; i++) saidText[saidN++] = s[i]; saidText[saidN++] = '\n'; saidText[saidN] = 0; } extern "C" __attribute__((export_name("t_said"))) const char* t_said() { return saidText; } // every word on the page
static u8 drawnAt[256]; extern "C" __attribute__((export_name("t_icons"))) const u8* t_icons() { return drawnAt; } // which icon was drawn at which size
#endif
void icon(int ic, int size, int cx, int cy, int c) {
#ifdef X3_PROBE
  drawnAt[ic & 255] |= size == 24 ? 1 : size == 28 ? 2 : size == 36 ? 4 : size == 48 ? 8 : size == 72 ? 32 : 16;
#endif
  const IconPic& p = pic(ic, size); if (!p.w) { if (ic) probeAdd(PR_MISSING, 0, {(i16)(cx / 2), (i16)(cy / 2), 0, 0}, ic, size, {}); return; } Rect r = iconInk(ic, size, cx, cy); blit(ICON_BITS + p.off, p.w, p.h, r.x, r.y, c); }

const Glyph* glyph(const Font& f, u32 cp) {
  int a = 0, b = f.n - 1; while (a <= b) { int m = (a + b) >> 1; if (f.g[m].cp == cp) return f.g + m; if (f.g[m].cp < cp) a = m + 1; else b = m - 1; } return nullptr;
}
// letters the typeface lacks: a near one, or an empty box, never nothing
static u32 near(u32 c) {
  static const u16 OLD[32] = {0x20ac, 0, 0x201a, 0x192, 0x201e, 0x2026, 0x2020, 0x2021, 0x2c6, 0x2030, 0x160, 0x2039, 0x152, 0, 0x17d, 0, 0, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0x2dc, 0x2122, 0x161, 0x203a, 0x153, 0, 0x17e, 0x178}; // an older Windows wrote its quotes and dashes there
  if (c >= 0x80 && c < 0xa0) return OLD[c - 0x80] == 0x192 ? 'f' : OLD[c - 0x80] == 0x2021 ? 0x2020 : OLD[c - 0x80] == 0x2c6 ? '^' : OLD[c - 0x80] == 0x2dc ? '~' : OLD[c - 0x80]; if (c == 0x2010 || c == 0x2011) return '-'; if (c == 0x2012 || c == 0x2015) return 0x2013; if (c == 0x2032 || c == 0x2bc || c == 0x2b9) return 0x2019; if (c == 0x2033) return 0x201d;
  if (c >= 0x2000 && c <= 0x200a) return ' '; if (c == 0x202f || c == 0x205f || c == 0x3000) return ' '; if (c == 0x2219 || c == 0x22c5) return 0xb7; if (c == 0x25cf || c == 0x25aa || c == 0x25e6) return 0x2022; return 0;
}
static bool silent(u32 c) { return c < 32 || (c >= 0x7f && c < 0xa0 && !near(c)) || c == 0xad || (c >= 0x200b && c <= 0x200f) || c == 0xfeff || c == 0x2060 || (c >= 0xfe00 && c <= 0xfe0f) || (c >= 0x300 && c <= 0x36f); }
static int kern(const Font& f, u32 a, u32 b) {
  int l = 0, r = f.kerns - 1; u32 k = a << 16 | b; while (l <= r) { int m = (l + r) >> 1; u32 q = (u32)f.kern[m].a << 16 | f.kern[m].b; if (q == k) return f.kern[m].v * f.size * 16 / 1000; if (q < k) l = m + 1; else r = m - 1; } return 0;
}
template <class Fn> static int walk(const char* s, const Font& f, int bytes, int track, Fn fn) { // the pen in sixteenths
  int pen = 0; u32 last = 0; const char* e = s + bytes; if (bytes >= 1 << 29) e = nullptr;
  while (*s && (!e || s < e)) {
    const char* from = s; u32 c = utf8(s); if (silent(c)) continue; const Glyph* g = glyph(f, c); if (!g && near(c)) g = glyph(f, c = near(c));
    if (last) pen += kern(f, last, c) + track * 16;
    if (!fn(g, (pen + 8) >> 4, from)) return pen;
    pen += g ? g->adv : f.size * 10; last = c;
  }
  return pen;
}
static bool digit(char c) { return c >= '0' && c <= '9'; }
int text(const char* s, int x, int base, const Font& f, int c, int bytes, int track) {
#ifdef X3_PROBE
  said(s, bytes);
#endif
  int end = walk(s, f, bytes, track, [&](const Glyph* g, int at, const char* p) { if (g) { const int up = g->cp == ':' && p > s && digit(p[-1]) && digit(p[1]) ? (f.cap + g->h) / 2 - g->y : 0; /* a time: the colon stands in the middle of the digits */ if (g->w) blit(f.bits + g->off, g->w, g->h, x + at + g->x, base - g->y - up, c); } else { probeAdd(PR_MISSING, 1, {(i16)(x + at), (i16)base, 0, 0}, 0, f.size, {}); rframe(x + at + 2, base - f.cap, f.size * 10 / 16 - 4, f.cap, 2, 2, c); } return true; });
  return x + ((end + 8) >> 4);
}
int width(const char* s, const Font& f, int bytes, int track) { return (walk(s, f, bytes, track, [](const Glyph*, int, const char*) { return true; }) + 8) >> 4; }
Ink ink(const char* s, const Font& f, int bytes, int track) {
  Ink k = {1 << 20, 0}; walk(s, f, bytes, track, [&](const Glyph* g, int at, const char*) { int l = g ? at + g->x : at + 2, r = g ? l + g->w : l + f.size * 10 / 16 - 4; if (!g || g->w) { k.l = lo(k.l, l); k.r = hi(k.r, r); } return true; }); if (k.l > k.r) k.l = k.r = 0; return k;
}
int fit(const char* s, const Font& f, int max) {
  const char* stop = nullptr; walk(s, f, 1 << 30, 0, [&](const Glyph* g, int at, const char* from) { int r = g ? at + g->x + g->w : at + f.size * 10 / 16; if (r > max) { stop = from; return false; } return true; }); return stop ? (int)(stop - s) : len(s);
}
}  // namespace gfx
#ifdef X3_PROBE
Probe probes[1000]; int probeN; static u32 inkOf[1000]; // what a text looked like when it was written: nothing may be drawn over it afterwards
static u32 inkIn(const Probe& p) { u32 h = 2166136261u; for (int y = hi(0, (int)p.it); y < lo(gfx::CH, (int)p.ib); y++) for (int x = hi(0, (int)p.il); x < lo(gfx::CW, (int)p.ir); x++) h = (h ^ (gfx::fb[y * gfx::STRIDE + (x >> 3)] >> (7 - (x & 7)) & 1)) * 16777619u; return h; }
void probeAgain() { for (int i = probeN - 1; i >= 0; i--) if (probes[i].kind == PR_TEXT) { inkOf[i] = inkIn(probes[i]); return; } } // drawn over on purpose: a line through what is done
extern "C" __attribute__((export_name("t_spoiled"))) int t_spoiled() { for (int i = 0; i < probeN; i++) if (probes[i].kind == PR_TEXT && inkOf[i] != inkIn(probes[i])) return i; return -1; }
static char cutText[6000]; static int cutN;
static int twice; extern "C" __attribute__((export_name("t_twice"))) int t_twice() { return twice; } // texts on one another in the page behind a sheet
static Str<200> small_; void probeSmall(const char* s) { if (!small_.n) small_.set(s); } extern "C" __attribute__((export_name("t_small"))) int t_small(int i) { return i <= small_.n ? (u8)small_.s[i] : 0; } // regular words that only fitted in the smallest letters, which are bold
void probeClear() { probeN = 0; twice = 0; small_.clear(); gfx::saidN = 0; gfx::saidText[0] = 0; cutN = 0; cutText[0] = 0; }
void probeCut(const char* s) { int n = len(s); if (cutN + n + 2 < (int)sizeof cutText) { memcpy(cutText + cutN, s, n); cutN += n; cutText[cutN++] = 1; cutText[cutN] = 0; } }
extern "C" __attribute__((export_name("t_cut"))) const char* t_cut() { return cutText; }
static Rect asSeen(Rect r) { return gfx::turn == 1 ? Rect(r.y, PW - r.r(), r.h, r.w) : Rect(PH - r.b(), r.x, r.h, r.w); }
void probeAdd(int kind, int flags, Rect b, int base, int cap, Rect k) { if (gfx::lay && gfx::turn) { if (kind == PR_TEXT) kind = PR_BOX, flags = (flags & (PF_MIDX | PF_MIDY)) ? PF_ICON | PF_MIDX | PF_MIDY : PF_ICON; b = asSeen(b); k = asSeen(k); b.x = (i16)(b.x - gfx::ox); k.x = (i16)(k.x - gfx::ox); }
  if (probeN < COUNT(probes)) probes[probeN++] = {(u8)kind, (u8)flags, (i16)(b.x + gfx::ox), b.y, b.w, b.h, (i16)base, (i16)cap, (i16)(k.x + gfx::ox), k.y, (i16)(k.r() + gfx::ox), (i16)k.b()}, probeN <= COUNT(probes) ? (void)(inkOf[probeN - 1] = kind == PR_TEXT ? inkIn(probes[probeN - 1]) : 0) : (void)0; }
void probeCover(Rect r) { if (r.w >= W && r.h >= H) for (int i = 0; i < probeN; i++) for (int j = i + 1; j < probeN; j++) { const Probe &a = probes[i], &b = probes[j]; if (a.kind == PR_TEXT && b.kind == PR_TEXT && a.il < b.ir - 2 && b.il < a.ir - 2 && a.it < b.ib - 2 && b.it < a.ib - 2 && a.ir > a.il && b.ir > b.il) twice++; } r.x = (i16)(r.x + gfx::ox); int n = 0; for (int i = 0; i < probeN; i++) { Probe& p = probes[i]; bool under = p.il < r.r() && p.ir > r.x && p.it < r.b() && p.ib > r.y; if (under && p.kind == PR_UP) { const int a = r.y - p.y, b = p.y + p.h - r.b(); if (hi(a, b) >= 60) { if (b > a) p.y = r.b(); p.h = (i16)hi(a, b); p.it = p.y; p.ib = (i16)(p.y + p.h); under = false; } } /* a line that stands goes on beside what covers a piece of it */ if (!under) inkOf[n] = inkOf[i], probes[n++] = p; } probeN = n; }
extern "C" { __attribute__((export_name("t_probes"))) Probe* t_probes() { return probes; } __attribute__((export_name("t_probe_count"))) int t_probe_count() { return probeN; } }
#endif
