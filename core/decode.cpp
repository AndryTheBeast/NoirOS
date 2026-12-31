#include "decode.h"
#include "gfx.h"
#include "hal.h"
namespace img {
int less, fromX, toX, fromY, toY; static Row row_; static Info it; static u32 body; static bool bad;
static const char* const TEMP = "/x3os/rows.tmp";
// ---- the file, a byte at a time
static struct { int h; u32 pos; int i, n; bool end; u8 b[2048]; } in; // pos: in the file, behind what is in b
static int fill_() { const int want = (int)sizeof in.b - (int)(in.pos & 511); in.n = hal_read(in.h, in.b, want); in.i = 0; if (in.n <= 0) { in.n = 0; in.end = true; return -1; } in.pos += (u32)in.n; return in.b[in.i++]; }
static inline int get() { return in.i < in.n ? in.b[in.i++] : fill_(); }
static u32 where() { return in.pos - (u32)in.n + (u32)in.i; }
static void go(u32 at) { const u32 a = in.pos - (u32)in.n; in.end = false; if (at >= a && at <= in.pos) in.i = (int)(at - a); else { hal_seek(in.h, at); in.pos = at; in.i = in.n = 0; } }
static u32 big(int n) { u32 v = 0; while (n--) v = v << 8 | (u32)(get() & 255); return v; }
static u32 small(int n) { u32 v = 0; for (int i = 0; i < n; i++) v |= (u32)(get() & 255) << 8 * i; return v; }
// ---- the workshop
static int used; static void* take(int n) { n = (n + 3) & ~3; if (n < 0 || used + n > PBYTES) return nullptr; void* p = gfx::fb + used; used += n; return p; }
template <class T> static T* room(int n) { return (T*)take(n * (int)sizeof(T)); }
static inline int luma(int r, int g, int b) { return (r * 77 + g * 150 + b * 29 + 128) >> 8; }
static void give(int y, int x, const u8* p, int n, bool end) { // of a row that comes whole, the part that is wanted
  if (y < fromY || y >= toY) return; const int a = hi(x, fromX), b = lo(x + n, toX); if (a < b || end) row_(y, a, p + (a - x), hi(0, b - a), end);
}
// Pictures that come in several passes, each finer: the rows wait on the card in the order they came
static int out_ = -1; static bool keepRow(const u8* p, int n) { return hal_write(out_, p, n) == n; }

// ---------------------------------------------------------------- BMP
static struct { int bpp, stride; bool up; u32 mask[3]; u8 pal[256]; } bm;
static Why bmpHead() {
  go(10); body = small(4); const u32 head = small(4); it.w = (int)small(4); it.h = (int)small(4); small(2); bm.bpp = (int)small(2); const u32 how = small(4); small(4); small(4); small(4); int c = (int)small(4); small(4); bm.up = it.h > 0; if (!bm.up) it.h = (int)(0u - (u32)it.h); if (in.end) return BROKEN;
  if (head < 40 || (how != 0 && how != 3 && how != 6) || (bm.bpp != 1 && bm.bpp != 4 && bm.bpp != 8 && bm.bpp != 16 && bm.bpp != 24 && bm.bpp != 32)) return STRANGE;
  if (bm.bpp == 16) bm.mask[0] = 0x7c00, bm.mask[1] = 0x3e0, bm.mask[2] = 0x1f; else bm.mask[0] = 0xff0000, bm.mask[1] = 0xff00, bm.mask[2] = 0xff; if (how) for (u32& m : bm.mask) m = small(4);
  if (bm.bpp <= 8) { if (c <= 0 || c > 1 << bm.bpp) c = 1 << bm.bpp; memset(bm.pal, 0, sizeof bm.pal); go(14 + head); for (int i = 0; i < c; i++) { const int b = get(), g = get(), r = get(); get(); bm.pal[i] = (u8)luma(r & 255, g & 255, b & 255); } }
  bm.stride = (int)(((i64)it.w * bm.bpp + 31) / 32 * 4); return FINE;
}
static int part(u32 v, u32 m) { if (!m) return 0; int s = 0; while (!(m >> s & 1)) s++; const u32 top = m >> s; return (int)(((v & m) >> s) * 255 / hi(1u, top)); }
static Why bmpRead() {
  if (hal_size(in.h) < body + (u32)bm.stride * (u32)it.h) return BROKEN; u8 o[128];
  for (int y = fromY; y < toY; y++) {
    go(body + (u32)(bm.up ? it.h - 1 - y : y) * (u32)bm.stride + (u32)((i64)fromX * bm.bpp / 8)); int n = 0, bit = (int)((i64)fromX * bm.bpp & 7), c = 0; if (bit) c = get();
    for (int x = fromX; x < toX; x++) { int v; if (bm.bpp >= 24 && bm.mask[0] == 0xff0000) { const int b = get(), g = get(), r = get(); if (bm.bpp == 32) get(); v = luma(r, g, b); } else if (bm.bpp >= 16) { const u32 q = small(bm.bpp / 8); v = luma(part(q, bm.mask[0]), part(q, bm.mask[1]), part(q, bm.mask[2])); } else { if (!bit) c = get(); v = bm.pal[c >> (8 - bm.bpp - bit) & ((1 << bm.bpp) - 1)]; bit = (bit + bm.bpp) & 7; }
      o[n++] = (u8)v; if (n == (int)sizeof o) row_(y, x + 1 - n, o, n, false), n = 0; }
    if (in.end) return CARD; row_(y, toX - n, o, n, true);
  }
  return FINE;
}

// ---------------------------------------------------------------- PNG
static struct { int depth, color, bpp, rb; bool laced, key; u16 k[3]; u8 pal[256]; u32 left; } pn; // left: of the piece of data that is being read
static constexpr int PX[7] = {0, 4, 0, 2, 0, 1, 0}, PY[7] = {0, 0, 4, 0, 2, 0, 1}, PDX[7] = {8, 8, 4, 4, 2, 2, 1}, PDY[7] = {8, 8, 8, 4, 4, 2, 2};
static int over(int v, int a) { return (v * a + 255 * (255 - a) + 127) / 255; } // what lets light through lies on white paper
static Why pngHead() {
  go(8); if (big(4) != 13 || big(4) != 0x49484452) return BROKEN; it.w = (int)big(4); it.h = (int)big(4); pn.depth = get(); pn.color = get(); const int how = get(), filter = get(), lace = get(); big(4); pn.laced = lace == 1; pn.key = false; for (int i = 0; i < 256; i++) pn.pal[i] = 0;
  if (how || filter || lace > 1 || in.end) return in.end ? BROKEN : STRANGE; const int d = pn.depth, ch = pn.color == 0 || pn.color == 3 ? 1 : pn.color == 2 ? 3 : pn.color == 4 ? 2 : pn.color == 6 ? 4 : 0; if (!ch || !(d == 8 || (d == 16 && pn.color != 3) || (d < 8 && (d == 1 || d == 2 || d == 4) && ch == 1))) return BROKEN; pn.bpp = hi(1, ch * d / 8);
  for (;;) { const u32 n = big(4), t = big(4), at = where(); if (in.end || n >> 31) return BROKEN; /* longer than a piece may be: added to where it stands, it would point back, and this would go round for ever */ if (t == 0x49444154) { body = at - 8; return FINE; }
    if (t == 0x504c5445) for (u32 i = 0; i < lo(n / 3, 256u); i++) { const int r = get(), g = get(), b = get(); pn.pal[i] = (u8)luma(r & 255, g & 255, b & 255); }
    if (t == 0x74524e53) { if (pn.color == 3) for (u32 i = 0; i < lo(n, 256u); i++) pn.pal[i] = (u8)over(pn.pal[i], get() & 255); else if (n >= 2) { pn.key = true; pn.k[0] = (u16)big(2); if (n >= 6) pn.k[1] = (u16)big(2), pn.k[2] = (u16)big(2); } }
    go(at + n + 4); }
}
static int idat() { while (!pn.left) { big(4); const u32 n = big(4), t = big(4); if (in.end || t != 0x49444154) { in.end = true; return 0; } pn.left = n; } pn.left--; const int c = get(); return c < 0 ? 0 : c; }
struct Code { u16 fast[512], count[16], sym[288]; }; // fast: the first nine bits say it at once
static u32 zb; static int zn;
static inline void need(int n) { while (zn < n) zb |= (u32)idat() << zn, zn += 8; }
static inline int bits(int n) { need(n); const int v = (int)(zb & ((1u << n) - 1)); zb >>= n; zn -= n; return v; }
static bool codeSet(Code& c, const u8* l, int n) {
  memset(&c, 0, sizeof c); for (int i = 0; i < n; i++) c.count[l[i]]++; c.count[0] = 0; int left = 1; u16 at[16]; at[1] = 0; for (int i = 1; i < 16; i++) { left = left * 2 - c.count[i]; if (left < 0) return false; if (i < 15) at[i + 1] = (u16)(at[i] + c.count[i]); }
  u32 next[16]; u32 v = 0; for (int i = 1; i < 16; i++) { v = (v + (i > 1 ? c.count[i - 1] : 0)) << 1; next[i] = v; }
  for (int i = 0; i < n; i++) if (l[i]) { c.sym[at[l[i]]++] = (u16)i; const int k = l[i]; u32 q = next[k]++; if (k <= 9) { u32 r = 0; for (int b = 0; b < k; b++) r |= (q >> b & 1) << (k - 1 - b); for (; r < 512; r += 1u << k) c.fast[r] = (u16)(k << 9 | i); } } return true;
}
static int decode(const Code& c) {
  need(15); const int f = c.fast[zb & 511]; if (f) { zb >>= f >> 9; zn -= f >> 9; return f & 511; }
  int code = 0, first = 0, index = 0; for (int l = 1; l < 16; l++) { code |= (int)(zb & 1); zb >>= 1; zn--; const int k = c.count[l]; if (code - k < first) return c.sym[index + (code - first)]; index += k; first = (first + k) << 1; code <<= 1; } bad = true; return 256;
}
static struct { u8 *line, *up, *luma; int i, n, y, w, rows, pass, filter; u8 corner[8]; bool done; } pr; // the row that is coming; corner: what stood left above, before it was written over
static void nextPass() { for (;;) { pr.pass++; if (pr.pass > 6) { pr.done = true; return; } pr.w = (it.w - PX[pr.pass] + PDX[pr.pass] - 1) / PDX[pr.pass]; pr.rows = (it.h - PY[pr.pass] + PDY[pr.pass] - 1) / PDY[pr.pass]; if (pr.w > 0 && pr.rows > 0) break; } }
static int rowBytes(int w) { const int ch = pn.color == 0 || pn.color == 3 ? 1 : pn.color == 2 ? 3 : pn.color == 4 ? 2 : 4; return (int)(((i64)w * ch * pn.depth + 7) / 8); }
static void pngRow() { // the row is whole: its brightness goes on
  u8 o[128]; int n = 0; const u8* p = pr.line; const int step = pn.depth == 16 ? 2 : 1, y = pr.y;
  for (int x = 0; x < pr.w; x++) { int v; switch (pn.color) {
      case 0: if (pn.depth < 8) { const int m = (1 << pn.depth) - 1; v = p[x * pn.depth >> 3] >> (8 - pn.depth - (x * pn.depth & 7)) & m; v = pn.key && v == pn.k[0] ? 255 : v * 255 / m; } else { v = p[0]; if (pn.key && (step == 2 ? p[0] << 8 | p[1] : p[0]) == pn.k[0]) v = 255; p += step; } break;
      case 3: v = pn.pal[pn.depth < 8 ? p[x * pn.depth >> 3] >> (8 - pn.depth - (x * pn.depth & 7)) & ((1 << pn.depth) - 1) : p[x]]; break;
      case 4: v = over(p[0], p[step]); p += 2 * step; break;
      default: v = luma(p[0], p[step], p[2 * step]); if (pn.color == 6) v = over(v, p[3 * step]), p += 4 * step; else { if (pn.key) { const bool k = step == 2 ? (p[0] << 8 | p[1]) == pn.k[0] && (p[2] << 8 | p[3]) == pn.k[1] && (p[4] << 8 | p[5]) == pn.k[2] : p[0] == pn.k[0] && p[1] == pn.k[1] && p[2] == pn.k[2]; if (k) v = 255; } p += 3 * step; } }
    o[n++] = (u8)v; if (n == (int)sizeof o) { if (pn.laced) { if (!keepRow(o, n)) bad = true; } else give(y, x + 1 - n, o, n, false); n = 0; } }
  if (pn.laced) { if (n && !keepRow(o, n)) bad = true; } else give(y, pr.w - n, o, n, true);
}
static inline void pngByte(u8 b) {
  if (pr.done) return; if (pr.i < 0) { pr.filter = b; if (b > 4) bad = true; pr.i = 0; memset(pr.corner, 0, sizeof pr.corner); return; }
  const int i = pr.i, k = pn.bpp, a = i >= k ? pr.line[i - k] : 0, u = pr.line[i], c = pr.corner[i % k]; int v = b; switch (pr.filter) { case 1: v += a; break; case 2: v += u; break; case 3: v += (a + u) >> 1; break; case 4: { const int p = a + u - c, x = iabs(p - a), y = iabs(p - u), z = iabs(p - c); v += x <= y && x <= z ? a : y <= z ? u : c; break; } default: break; }
  pr.corner[i % k] = (u8)u; pr.line[i] = (u8)v; if (++pr.i < pr.n) return; pngRow(); pr.i = -1;
  if (++pr.y == pr.rows) { if (!pn.laced) { pr.done = true; return; } nextPass(); pr.y = 0; pr.n = rowBytes(pr.w); memset(pr.line, 0, (__SIZE_TYPE__)rowBytes(it.w)); } else if (!pn.laced && pr.y >= toY) pr.done = true;
}
static Why inflate() {
  const int cmf = idat(), flg = idat(); if ((cmf & 15) != 8 || (cmf >> 4) > 7 || (cmf << 8 | flg) % 31 || flg & 32) return BROKEN; const int size = 1 << ((cmf >> 4) + 8), mask = size - 1; u8* win = room<u8>(size); Code *L = room<Code>(1), *D = room<Code>(1); if (!win || !L || !D) return WIDE; u32 wp = 0; zb = 0; zn = 0;
  static const u16 LB[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258}, DB[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
  static const u8 LX[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0}, DX[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13}, ORDER[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15}; u8 l[320];
  for (bool last = false; !last && !pr.done;) {
    last = bits(1); const int kind = bits(2); if (kind == 3 || in.end) return BROKEN;
    if (kind == 0) { zb >>= zn & 7; zn -= zn & 7; int n = bits(16); const int m = bits(16); if ((n ^ m) != 0xffff) return BROKEN; while (n-- && !pr.done) { const u8 b = (u8)bits(8); win[wp++ & (u32)mask] = b; pngByte(b); if (in.end) return BROKEN; } continue; }
    if (kind == 1) { int i = 0; for (; i < 144; i++) l[i] = 8; for (; i < 256; i++) l[i] = 9; for (; i < 280; i++) l[i] = 7; for (; i < 288; i++) l[i] = 8; codeSet(*L, l, 288); for (i = 0; i < 30; i++) l[i] = 5; codeSet(*D, l, 30); }
    else { const int nl = bits(5) + 257, nd = bits(5) + 1, nc = bits(4) + 4; if (nl > 286 || nd > 30) return BROKEN; memset(l, 0, 19); for (int i = 0; i < nc; i++) l[ORDER[i]] = (u8)bits(3); if (!codeSet(*L, l, 19)) return BROKEN;
      for (int i = 0; i < nl + nd;) { const int s = decode(*L); if (bad || in.end) return BROKEN; if (s < 16) { l[i++] = (u8)s; continue; } int p = 0, r; if (s == 16) { if (!i) return BROKEN; p = l[i - 1]; r = 3 + bits(2); } else r = s == 17 ? 3 + bits(3) : 11 + bits(7); if (i + r > nl + nd) return BROKEN; while (r--) l[i++] = (u8)p; }
      if (!l[256] || !codeSet(*D, l + nl, nd) || !codeSet(*L, l, nl)) return BROKEN; }
    while (!pr.done) { const int s = decode(*L); if (bad) return BROKEN; if (s < 256) { win[wp++ & (u32)mask] = (u8)s; pngByte((u8)s); if (in.end) return BROKEN; continue; } if (s == 256) break; if (s > 285) return BROKEN; int n = LB[s - 257] + bits(LX[s - 257]); const int d = decode(*D); if (bad || d > 29) return BROKEN; const u32 back = (u32)(DB[d] + bits(DX[d])); if (back > wp || back > (u32)size || in.end) return BROKEN;
      while (n-- && !pr.done) { const u8 b = win[(wp - back) & (u32)mask]; win[wp++ & (u32)mask] = b; pngByte(b); } }
  }
  return pr.done ? FINE : BROKEN;
}
static bool open2(const char* path) { hal_close(in.h); in.h = hal_open(path, 0); in.pos = 0; in.i = in.n = 0; in.end = false; return in.h >= 0; } // from here on the rows are read from there
static Why pngRead() {
  go(body); pn.left = big(4); big(4); const int rb = rowBytes(it.w); pr.line = room<u8>(rb); if (!pr.line) return WIDE; memset(pr.line, 0, (__SIZE_TYPE__)rb); pr.i = -1; pr.y = 0; pr.done = false; pr.w = it.w; pr.rows = it.h; pr.n = rb; pr.pass = -1;
  if (pn.laced) { out_ = hal_open(TEMP, 1); if (out_ < 0) return CARD; nextPass(); pr.n = rowBytes(pr.w); }
  Why w = inflate(); if (bad && w == FINE) w = pn.laced ? CARD : BROKEN; if (!pn.laced || w != FINE) return w; if (hal_close(out_) < 0) { out_ = -1; return CARD; } out_ = -1; if (!open2(TEMP)) return CARD;
  used = 0; u8* o = room<u8>(it.w); if (!o) return WIDE; u32 at[7]; int pw[7]; u32 a = 0; for (int p = 0; p < 7; p++) { pw[p] = hi(0, (it.w - PX[p] + PDX[p] - 1) / PDX[p]); at[p] = a; a += (u32)pw[p] * (u32)hi(0, (it.h - PY[p] + PDY[p] - 1) / PDY[p]); }
  for (int y = fromY; y < toY; y++) { for (int p = 0; p < 7; p++) { if (y < PY[p] || (y - PY[p]) % PDY[p] || !pw[p]) continue; go(at[p] + (u32)((y - PY[p]) / PDY[p]) * (u32)pw[p]); for (int i = 0, x = PX[p]; i < pw[p]; i++, x += PDX[p]) o[x] = (u8)get(); } if (in.end) return CARD; give(y, 0, o, it.w, true); } return FINE;
}

// ---------------------------------------------------------------- GIF: its first picture
static struct { u8 pal[256]; int clear; } gi;
static void gifPal(int n) { for (int i = 0; i < n; i++) { const int r = get(), g = get(), b = get(); gi.pal[i] = (u8)luma(r & 255, g & 255, b & 255); } }
static Why gifHead() { go(6); it.w = (int)small(2); it.h = (int)small(2); const int f = get(); get(); get(); memset(gi.pal, 0, sizeof gi.pal); gi.clear = -1; if (f & 128) gifPal(2 << (f & 7)); body = where(); if (in.end) return BROKEN;
  if (!it.w || !it.h) { for (;;) { const int c = get(); if (c == 0x2c) { small(4); it.w = (int)small(2); it.h = (int)small(2); break; } if (c != 0x21) return BROKEN; get(); for (int n; (n = get()) > 0;) go(where() + (u32)n); if (in.end) return BROKEN; } } return FINE; }
static Why gifRead() {
  go(body); for (;;) { const int c = get(); if (c == 0x2c) break; if (c != 0x21) return BROKEN; const int e = get(); for (int n; (n = get()) > 0;) { const u32 at = where() + (u32)n; if (e == 0xf9 && n >= 4) { const int f = get(); get(); get(); const int t = get(); if (f & 1) gi.clear = t; } go(at); } if (in.end) return BROKEN; }
  const int fx = (int)small(2), fy = (int)small(2), fw = (int)small(2), fh = (int)small(2), f = get(); if (f & 128) gifPal(2 << (f & 7)); if (gi.clear >= 0) gi.pal[gi.clear] = 255; const bool laced = f & 64; const int m = get(); if (m < 2 || m > 11 || !fw || !fh || in.end) return BROKEN;
  u16* pre = room<u16>(4096); u8 *suf = room<u8>(4096), *st = room<u8>(4097), *o = room<u8>(it.w); if (!o) return WIDE; if (laced) { out_ = hal_open(TEMP, 1); if (out_ < 0) return CARD; } memset(o, 255, (__SIZE_TYPE__)it.w); if (!laced) for (int y = 0; y < lo(fy, it.h); y++) give(y, 0, o, it.w, true);
  const int cl = 1 << m; int next = cl + 2, size = m + 1, old = -1, first = 0, x = 0, y = 0, block = 0; u32 b = 0; int bn = 0; bool over_ = false;
  while (y < fh && !over_) {
    while (bn < size) { if (!block) { block = get(); if (block <= 0) { over_ = true; break; } } const int c = get(); if (c < 0) { over_ = true; break; } block--; b |= (u32)c << bn; bn += 8; } if (over_) break; int c = (int)(b & ((1u << size) - 1)); b >>= size; bn -= size;
    if (c == cl) { next = cl + 2; size = m + 1; old = -1; continue; } if (c == cl + 1) break; int n = 0; const int was = c; if (old < 0) { if (c >= cl) return BROKEN; st[n++] = (u8)c; first = c; } else { if (c > next) return BROKEN; if (c == next) st[n++] = (u8)first, c = old; while (c >= cl) { if (n >= 4096 || c < cl + 2) return BROKEN; st[n++] = suf[c]; c = pre[c]; } st[n++] = (u8)c; first = c; if (next < 4096) { pre[next] = (u16)old; suf[next] = (u8)first; next++; if (next == 1 << size && size < 12) size++; } } old = was;
    while (n && y < fh) { const u8 v = gi.pal[st[--n]]; if (fx + x < it.w) o[fx + x] = v; if (++x == fw) { x = 0; if (laced) { if (!keepRow(o, it.w)) return CARD; } else if (fy + y < it.h) give(fy + y, 0, o, it.w, true); y++; } }
  }
  if (y < fh) return BROKEN; memset(o, 255, (__SIZE_TYPE__)it.w); if (!laced) { for (int k = fy + fh; k < it.h; k++) give(k, 0, o, it.w, true); return FINE; }
  if (hal_close(out_) < 0) { out_ = -1; return CARD; } out_ = -1; if (!open2(TEMP)) return CARD; const int a = (fh + 7) / 8, c = (fh + 3) / 8, d = (fh + 1) / 4;
  for (int k = fromY; k < toY; k++) { const int j = k - fy; if (j < 0 || j >= fh) memset(o, 255, (__SIZE_TYPE__)it.w); else { const int at = j % 8 == 0 ? j / 8 : j % 8 == 4 ? a + j / 8 : j % 4 == 2 ? a + c + j / 4 : a + c + d + j / 2; go((u32)at * (u32)it.w); for (int i = 0; i < it.w; i++) o[i] = (u8)get(); if (in.end) return CARD; } give(k, 0, o, it.w, true); } return FINE;
}

// ---------------------------------------------------------------- JPG
static const u8 ZZ[64] = {0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};
struct Raw { u8 bits[16]; u16 n; u8 vals[256]; }; // a table as it stands in the file; as many vals as it has
struct Fast { u16 at[256]; int end[17]; i16 off[17]; const u8* vals; }; // made ready: the first eight bits say it at once
struct Comp { u8 id, h, v, q, dc, ac; i16 pred; };
struct Scan { u32 at; u32 bb; i16 bn, pad; bool mark; u8 nc, c[4], ss, se, ah, al; i16 pred[4]; int left, eob; u16 every; const Raw *dc[4], *ac; };
static struct { Comp c[4]; int nc, hm, vm, y, adobe; bool steps; u16 every; const Raw *dc[4], *ac[4]; u16 q[4][64]; u8 qs; Scan* s; int ns; } jp; // y: the part that is the brightness
static u32 bb; static int bn, pad; static bool mark; // bits that wait, the first at the top; pad: how many of them the file didn't give
static void more() { while (bn <= 24) { int c = 0; if (!mark) { c = get(); if (c == 255) { int d = get(); while (d == 255) d = get(); if (d != 0) { mark = true; if (d > 0) go(where() - 2); c = 0; } } else if (c < 0) mark = true, c = 0; } if (mark) pad += 8; bb |= (u32)c << (24 - bn); bn += 8; } }
static inline int jbits(int n) { if (!n) return 0; if (bn < n) more(); const int v = (int)(bb >> (32 - n)); bb <<= n; bn -= n; return v; }
static inline int extend(int v, int n) { return n && v < 1 << (n - 1) ? v - (1 << n) + 1 : v; }
static void ready(Fast& f, const Raw* r) {
  memset(f.at, 0, sizeof f.at); int code = 0, k = 0; f.vals = r->vals; for (int l = 1; l <= 16; l++) { f.off[l] = (i16)(k - code); for (int i = 0; i < r->bits[l - 1]; i++, k++, code++) if (l <= 8 && code < 1 << l) for (int j = 0; j < 1 << (8 - l); j++) f.at[code << (8 - l) | j] = (u16)(l << 8 | r->vals[k]); f.end[l] = code << (16 - l); code <<= 1; }
}
static inline int symbol(const Fast& f) {
  if (bn < 16) more(); const int a = f.at[bb >> 24]; if (a) { bb <<= a >> 8; bn -= a >> 8; return a & 255; }
  const int v = (int)(bb >> 16); for (int l = 9; l <= 16; l++) if (v < f.end[l]) { bb <<= l; bn -= l; return f.vals[((v >> (16 - l)) + f.off[l]) & 255]; } bad = true; return 0;
}
static Why tables(u32 end) { for (; where() + 17 <= end;) { const int t = get(); Raw* r = (Raw*)take(18); if (!r) return WIDE; int k = 0; for (u8& b : r->bits) b = (u8)get(), k += b; if (k > 256) return BROKEN; r->n = (u16)k; if (!take(k)) return WIDE; for (int i = 0; i < k; i++) r->vals[i] = (u8)get(); if ((t & 15) > 3 || t >> 4 > 1) return BROKEN; (t >> 4 ? jp.ac : jp.dc)[t & 15] = r; } return in.end ? BROKEN : FINE; }
static Why jpgHead() {
  memset(&jp, 0, sizeof jp); jp.adobe = -1; go(2); bool frame = false; it.turned = 1;
  for (;;) {
    int c = get(); if (c < 0) return BROKEN; if (c != 255) continue; while (c == 255) c = get(); if (c <= 0 || (c >= 0xd0 && c <= 0xd8) || c == 1) continue; if (c == 0xd9) return BROKEN; const u32 at = where(), n = big(2); if (in.end || n < 2) return BROKEN;
    if (c == 0xc4) { const Why w = tables(at + n); if (w != FINE) return w; }
    else if (c == 0xdb) { for (; where() + 65 <= at + n;) { const int t = get(); if ((t & 15) > 3) return BROKEN; for (int i = 0; i < 64; i++) jp.q[t & 15][i] = (u16)big(t >> 4 ? 2 : 1); jp.qs |= (u8)(1 << (t & 15)); } }
    else if (c == 0xdd) jp.every = (u16)big(2);
    else if (c >= 0xc0 && c <= 0xcf && c != 0xc8 && c != 0xcc) { if (c > 0xc2) return STRANGE; if (frame) return BROKEN; frame = true; jp.steps = c == 0xc2; const int deep = get(); it.h = (int)big(2); it.w = (int)big(2); jp.nc = get(); if (deep != 8 || !it.h || (jp.nc != 1 && jp.nc != 3)) return STRANGE;
      for (int i = 0; i < jp.nc; i++) { Comp& k = jp.c[i]; k.id = (u8)get(); const int s = get(); k.h = (u8)(s >> 4); k.v = (u8)(s & 15); k.q = (u8)get(); if (!k.h || k.h > 4 || !k.v || k.v > 4 || k.q > 3) return BROKEN; if (jp.nc == 1) k.h = k.v = 1; jp.hm = hi(jp.hm, (int)k.h); jp.vm = hi(jp.vm, (int)k.v); } }
    else if (c == 0xee && n >= 14) { static const char A[] = "Adobe"; bool y = true; for (int i = 0; i < 5; i++) y = get() == A[i] && y; if (y) { big(6); jp.adobe = get(); } }
    else if (c == 0xe1 && n >= 16) { if (big(4) == 0x45786966 && big(2) == 0) { const u32 base = where(); const bool le = big(2) == 0x4949; auto num = [&](int k) { return le ? small(k) : big(k); }; num(2); const u32 d = num(4); if (d < n) { go(base + d); int k = (int)num(2); while (k-- > 0 && !in.end && where() < at + n) { const int tag = (int)num(2); num(2); num(4); const int v = (int)num(2); num(2); if (tag == 0x112 && v >= 1 && v <= 8) it.turned = (u8)v; } } } }
    else if (c == 0xda) { if (!frame) return BROKEN; body = at - 2; jp.y = jp.nc == 3 && (jp.adobe == 0 || (jp.adobe < 0 && jp.c[0].id == 'R' && jp.c[1].id == 'G' && jp.c[2].id == 'B')) ? 1 : 0; /* red, green and blue: green is nearest to what the eye calls bright */ const Comp& y = jp.c[jp.y]; if (y.h != jp.hm || y.v != jp.vm) return STRANGE; return FINE; }
    go(at + n);
  }
}
// The picture out of its waves, k x k dots of every 8 x 8: with fewer waves it comes out smaller, and clean
// (the numbers are 4096 cos: 1/sqrt 2 = 2896, and the odd sixteenths of half a turn)
static void wave2(const int* x, int s, int& a, int& b) { a = (x[0] + x[s]) * 2896; b = (x[0] - x[s]) * 2896; }
static void wave4(const int* x, int s, int* o) { int a, b; wave2(x, 2 * s, a, b); const int p = x[s], q = x[3 * s], c = p * 3784 + q * 1567, d = p * 1567 - q * 3784; o[0] = a + c; o[1] = b + d; o[2] = b - d; o[3] = a - c; }
static void wave8(const int* x, int s, int* o) { int e[4]; wave4(x, 2 * s, e); const int p = x[s], q = x[3 * s], r = x[5 * s], t = x[7 * s]; const int f[4] = {p * 4017 + q * 3406 + r * 2276 + t * 799, p * 3406 - q * 799 - r * 4017 - t * 2276, p * 2276 - q * 4017 + r * 799 + t * 3406, p * 799 - q * 2276 + r * 3406 - t * 4017}; for (int i = 0; i < 4; i++) o[i] = e[i] + f[i], o[7 - i] = e[i] - f[i]; }
static void unwave(const i16* c, const u16* q, int k, u8* to, int stride) { // c: k x k, q: by zigzag
  int d[64], t[64]; static u8 back[64]; if (!back[63]) for (int i = 0; i < 64; i++) back[ZZ[i]] = (u8)i; if (k == 1) { to[0] = (u8)clamp((c[0] * q[0] + 4 + 1024) >> 3, 0, 255); return; }
  for (int j = 0; j < k; j++) for (int i = 0; i < k; i++) d[j * k + i] = c[j * k + i] ? clamp(c[j * k + i] * (int)q[back[j * 8 + i]], -8191, 8191) : 0;
  for (int i = 0; i < k; i++) { int o[8]; bool flat = true; for (int j = 1; j < k; j++) flat = flat && !d[j * k + i]; if (flat) { const int v = (d[i] * 2896 + 256) >> 9; for (int j = 0; j < k; j++) t[j * k + i] = v; continue; } if (k == 8) wave8(d + i, k, o); else if (k == 4) wave4(d + i, k, o); else wave2(d + i, k, o[0], o[1]); for (int j = 0; j < k; j++) t[j * k + i] = clamp((o[j] + 256) >> 9, -32767, 32767); }
  for (int j = 0; j < k; j++) { int o[8]; if (k == 8) wave8(t + j * k, 1, o); else if (k == 4) wave4(t + j * k, 1, o); else wave2(t + j * k, 1, o[0], o[1]); for (int i = 0; i < k; i++) to[j * stride + i] = (u8)clamp((o[i] + (1 << 16) + (128 << 17)) >> 17, 0, 255); }
}
static struct { int k, bx0, bx1, wide, w; u8* lines; } jw; // blocks bx0 to bx1 are kept, k x k dots of each; wide: dots of a kept line
static void line(int y, const u8* p) { if (y < fromY || y >= toY) return; const int x = jw.bx0 * jw.k, a = hi(x, fromX), b = lo(x + jw.wide, toX); if (a < b) row_(y, a, p + (a - x), b - a, true); }
static bool again(int& left, u16 every, i16* pred, int* eob) { // the marks some files have, so that a fault doesn't go on for ever: everything begins anew there
  if (!every || --left > 0) return true; left = every; for (int i = 0; i < 4; i++) pred[i] = 0; if (eob) *eob = 0; bb = 0; bn = pad = 0; if (!mark) { int c; while ((c = get()) >= 0) if (c == 255) { do c = get(); while (c == 255); if (c >= 0xd0 && c <= 0xd7) return true; if (c != 0) break; } return false; } mark = false; int c = get(); if (c != 255) return false; do c = get(); while (c == 255); return c >= 0xd0 && c <= 0xd7;
}
static Why steady() { // all waves of a block together, one block after the other
  for (;;) { go(body + 2); const int n = (int)big(2), nc = get(); int c[4] = {}; bool mine = false; if (nc < 1 || nc > jp.nc) return BROKEN; for (int i = 0; i < nc; i++) { const int id = get(), t = get(); int k = 0; while (k < jp.nc && jp.c[k].id != id) k++; if (k == jp.nc || (t >> 4) > 3 || (t & 15) > 3) return BROKEN; c[i] = k; jp.c[k].dc = (u8)(t >> 4); jp.c[k].ac = (u8)(t & 15); mine = mine || k == jp.y; } go(body + 2 + (u32)n);
    if (mine) { // tables that are used twice are made ready once
      Fast *D[4] = {}, *A[4] = {}; for (int i = 0; i < nc; i++) { Comp& k = jp.c[c[i]]; const Raw *d = jp.dc[k.dc], *a = jp.ac[k.ac]; if (!d || !a || !(jp.qs >> k.q & 1)) return BROKEN; for (int j = 0; j < i; j++) { if (jp.c[c[j]].dc == k.dc) D[i] = D[j]; if (jp.c[c[j]].ac == k.ac) A[i] = A[j]; } if (!D[i]) { D[i] = room<Fast>(1); if (!D[i]) return WIDE; ready(*D[i], d); } if (!A[i]) { A[i] = room<Fast>(1); if (!A[i]) return WIDE; ready(*A[i], a); } }
      const Comp& Y = jp.c[jp.y]; const int H_ = nc > 1 ? Y.h : 1, V = nc > 1 ? Y.v : 1, cols = nc > 1 ? (it.w + 8 * jp.hm - 1) / (8 * jp.hm) : (it.w + 7) / 8, rows = nc > 1 ? (it.h + 8 * jp.vm - 1) / (8 * jp.vm) : (it.h + 7) / 8, k = jw.k; jw.lines = room<u8>(V * k * jw.wide); if (!jw.lines) return WIDE; i16 pred[4] = {}, co[64]; int left = jp.every; bb = 0; bn = pad = 0; mark = false; memset(jw.lines, 255, (__SIZE_TYPE__)(V * k * jw.wide)); bool first = true;
      for (int r = 0; r < rows; r++) { if (r * V * k >= toY) return FINE;
        for (int m = 0; m < cols; m++) { if (!first && !again(left, jp.every, pred, nullptr)) return BROKEN; first = false; for (int i = 0; i < nc; i++) { const Comp& q = jp.c[c[i]]; const int bh = nc > 1 ? q.h : 1, bv = nc > 1 ? q.v : 1; for (int b = 0; b < bh * bv; b++) { const int bx = m * H_ + b % bh, by = b / bh; const bool keep = c[i] == jp.y && bx >= jw.bx0 && bx < jw.bx1;
              int t = symbol(*D[i]); if (t > 15) return BROKEN; pred[i] = (i16)(pred[i] + extend(jbits(t), t)); if (keep) memset(co, 0, (__SIZE_TYPE__)(2 * k * k)), co[0] = pred[i];
              for (int z = 1; z < 64; z++) { const int s = symbol(*A[i]), len_ = s & 15, run = s >> 4; if (!len_) { if (run < 15) break; z += 15; continue; } z += run; const int v = jbits(len_); if (z > 63) { bad = true; break; } if (keep) { const int at = ZZ[z]; if ((at >> 3) < k && (at & 7) < k) co[(at >> 3) * k + (at & 7)] = (i16)extend(v, len_); } }
              if (bad) return BROKEN; if (keep) unwave(co, jp.q[Y.q], k, jw.lines + by * k * jw.wide + (bx - jw.bx0) * k, jw.wide); } } }
        if (pad > bn) return BROKEN; for (int i = 0; i < V * k; i++) line(r * V * k + i, jw.lines + i * jw.wide); }
      return FINE; }
    // this part holds only colours: on to the next
    int d = 0; for (;;) { d = get(); if (d < 0) return BROKEN; if (d != 255) continue; while (d == 255) d = get(); if (d <= 0 || (d >= 0xd0 && d <= 0xd7)) continue; if (d == 0xda) break; if (d == 0xd9) return BROKEN; const u32 at = where(); const int l = (int)big(2); if (d == 0xdd) jp.every = (u16)big(2); if (d == 0xc4) { const Why w = tables(at + (u32)l); if (w != FINE) return w; } go(at + (u32)l); } body = where() - 2; }
}
// In steps: the file holds the whole picture several times, each finer. All of its steps are read side by side, one row of blocks at a time, so that nothing has to be kept
static Why findSteps() {
  jp.s = room<Scan>(16); if (!jp.s) return WIDE; go(body); u32 whole[2] = {}; bool cut = false; for (;;) {
    int c = get(); if (c < 0) { cut = true; break; } if (c != 255) continue; while (c == 255) c = get(); if (c <= 0 || (c >= 0xd0 && c <= 0xd7)) continue; if (c == 0xd9) break; const u32 at = where(); const int n = (int)big(2);
    if (c == 0xdd) jp.every = (u16)big(2);
    else if (c == 0xdb) return STRANGE; else if (c == 0xc4) { const Why w = tables(at + (u32)n); if (w != FINE) return w; }
    else if (c == 0xda) { Scan s; memset(&s, 0, sizeof s); s.nc = (u8)get(); if (s.nc < 1 || s.nc > jp.nc) return BROKEN; bool mine = false; int t[4] = {}; for (int i = 0; i < s.nc; i++) { const int id = get(); t[i] = get(); int k = 0; while (k < jp.nc && jp.c[k].id != id) k++; if (k == jp.nc || (t[i] >> 4) > 3 || (t[i] & 15) > 3) return BROKEN; s.c[i] = (u8)k; mine = mine || k == jp.y; } s.ss = (u8)get(); s.se = (u8)get(); const int a = get(); s.ah = (u8)(a >> 4); s.al = (u8)(a & 15); if (s.se > 63 || s.ss > s.se || s.al > 13 || (s.ss && s.nc != 1)) return BROKEN;
      if (!s.ss && s.se) return BROKEN; s.at = at + (u32)n; s.every = jp.every; s.left = s.every; for (int i = 0; i < s.nc; i++) s.dc[i] = jp.dc[t[i] >> 4]; s.ac = jp.ac[t[0] & 15]; if (s.ss ? !s.ac : !s.ah) for (int i = 0; i < s.nc; i++) if (s.ss || !s.dc[i]) return BROKEN;
      if (mine && !s.al) for (int z = s.ss; z <= s.se; z++) whole[z >> 5] |= 1u << (z & 31);
      if (mine && !(s.ss && jw.k == 1)) { if (jp.ns >= 16) return STRANGE; jp.s[jp.ns++] = s; } }
    go(at + (u32)n);
  }
  if (cut && (whole[0] & whole[1]) != 0xffffffff) return BROKEN; // it ends before the finest step of its brightness: that is only a part of the file
  return jp.ns && !jp.s[0].ss ? FINE : BROKEN;
}
static void leaveScan(Scan& s) { s.bb = bb; s.bn = (i16)bn; s.pad = (i16)pad; s.mark = mark; s.at = where(); }
static void enter(const Scan& s) { go(s.at); bb = s.bb; bn = s.bn; pad = s.pad; mark = s.mark; }
static Why inSteps() {
  { const Why w = findSteps(); if (w != FINE) return w; } const Comp& Y = jp.c[jp.y]; if (!(jp.qs >> Y.q & 1)) return BROKEN; const int k = jw.k, kept = jw.bx1 - jw.bx0, bw = (it.w + 7) / 8, bh = (it.h + 7) / 8, mw = (it.w + 8 * jp.hm - 1) / (8 * jp.hm), mh = (it.h + 8 * jp.vm - 1) / (8 * jp.vm), full = mw * Y.h;
  Fast* F = room<Fast>(jp.nc); i16* dc = room<i16>(full * Y.v); u8* known = room<u8>(full * 8); i16* co = room<i16>(kept * k * k); jw.lines = room<u8>(k * jw.wide); if (!F || !dc || !known || !co || !jw.lines) return WIDE;
  auto keep = [&](int bx, int z) -> i16* { if (bx < jw.bx0 || bx >= jw.bx1) return nullptr; const int at = ZZ[z]; return (at >> 3) < k && (at & 7) < k ? co + (bx - jw.bx0) * k * k + (at >> 3) * k + (at & 7) : nullptr; };
  for (int r = 0; r < mh; r++) { if (r * Y.v * k >= toY) return FINE; memset(dc, 0, (__SIZE_TYPE__)(2 * full * Y.v));
    for (int i = 0; i < jp.ns; i++) { Scan& s = jp.s[i]; if (s.ss) continue; enter(s); if (!s.ah) for (int c = 0; c < s.nc; c++) ready(F[c], s.dc[c]);
      const bool alone = s.nc == 1; for (int v = 0; v < (alone ? Y.v : 1); v++) { if (alone && r * Y.v + v >= bh) break; for (int m = 0; m < (alone ? bw : mw); m++) { if ((r || v || m) && !again(s.left, s.every, s.pred, nullptr)) return BROKEN;
          for (int c = 0; c < s.nc; c++) { const Comp& q = jp.c[s.c[c]]; const int h_ = alone ? 1 : q.h, n = alone ? 1 : q.h * q.v; for (int b = 0; b < n; b++) { i16* at = s.c[c] != jp.y ? nullptr : alone ? dc + v * full + m : dc + (b / h_) * full + m * h_ + b % h_; if (!s.ah) { const int t = symbol(F[c]); if (t > 15) return BROKEN; s.pred[c] = (i16)(s.pred[c] + extend(jbits(t), t)); if (at) *at = (i16)(s.pred[c] * (1 << s.al)); } else { const int one = jbits(1); if (one && at) *at = (i16)(*at | 1 << s.al); } } } if (bad) return BROKEN; } }
      if (pad > bn) return BROKEN; leaveScan(s); }
    for (int v = 0; v < Y.v; v++) { const int row = r * Y.v + v; if (row >= bh) break; memset(known, 0, (__SIZE_TYPE__)(full * 8)); memset(co, 0, (__SIZE_TYPE__)(2 * kept * k * k));
      for (int i = 0; i < jp.ns; i++) { Scan& s = jp.s[i]; if (!s.ss) continue; enter(s); ready(F[0], s.ac); const int one = 1 << s.al;
        for (int m = 0; m < bw; m++) { if ((row || m) && !again(s.left, s.every, s.pred, &s.eob)) return BROKEN; u8* kn = known + m * 8;
          if (!s.ah) { if (s.eob) { s.eob--; continue; } for (int z = s.ss; z <= s.se; z++) { const int q = symbol(F[0]), n = q & 15, run = q >> 4; if (!n) { if (run < 15) { s.eob = (1 << run) - 1 + jbits(run); break; } z += 15; continue; } z += run; const int val = extend(jbits(n), n); if (z > 63) { bad = true; break; } kn[z >> 3] |= (u8)(1 << (z & 7)); if (i16* p = keep(m, z)) *p = (i16)(val * one); } }
          else { auto mend = [&](int z) { if (jbits(1)) if (i16* p = keep(m, z)) *p = (i16)(*p + (*p < 0 ? -one : one)); }; int z = s.ss; if (!s.eob) for (; z <= s.se; z++) { const int q = symbol(F[0]), n = q & 15; int run = q >> 4, val = 0; if (n) { if (n != 1) { bad = true; break; } val = jbits(1) ? one : -one; } else if (run < 15) { s.eob = (1 << run) + jbits(run); break; }
              for (; z <= s.se; z++) { if (kn[z >> 3] >> (z & 7) & 1) mend(z); else { if (!run) break; run--; } } if (val && z <= s.se) { kn[z >> 3] |= (u8)(1 << (z & 7)); if (i16* p = keep(m, z)) *p = (i16)val; } }
            if (s.eob) { for (; z <= s.se; z++) if (kn[z >> 3] >> (z & 7) & 1) mend(z); s.eob--; } }
          if (bad) return BROKEN; }
        if (pad > bn) return BROKEN; leaveScan(s); }
      if ((row + 1) * k > fromY) for (int b = 0; b < kept; b++) { i16* p = co + b * k * k; p[0] = dc[v * full + jw.bx0 + b]; unwave(p, jp.q[Y.q], k, jw.lines + b * k, jw.wide); } for (int i = 0; i < k; i++) line(row * k + i, jw.lines + i * jw.wide); } }
  return FINE;
}
static Why jpgRead(int most) { // the smallest it may come, or smaller still where the memory asks for it
  const int keepUsed = used; const u32 at = body; Why w = WIDE; const Need full = {fromX, toX, fromY, toY, most};
  for (less = most; less <= 8 && w == WIDE; less *= 2) { used = keepUsed; body = at; jp.ns = 0; bad = false; const int s = less; fromX = full.x0 / s; toX = (full.x1 + s - 1) / s; fromY = full.y0 / s; toY = (full.y1 + s - 1) / s; jw.k = 8 / s; jw.bx0 = fromX / jw.k; jw.bx1 = (toX + jw.k - 1) / jw.k; jw.wide = (jw.bx1 - jw.bx0) * jw.k; const Raw *d[4], *a[4]; memcpy(d, jp.dc, sizeof d); memcpy(a, jp.ac, sizeof a); const u16 ev = jp.every; w = jp.steps ? inSteps() : steady(); memcpy(jp.dc, d, sizeof d); memcpy(jp.ac, a, sizeof a); jp.every = ev; if (w != WIDE) break; }
  return w;
}

// ---------------------------------------------------------------- XTH and XTG, as Xteink's own programs make them for this glass
// XTG: a bit for each dot, 1 is white. XTH: two layers of bits, one after the other; in each the columns from right to left, eight dots of a column in a byte
static Why xtHead() {
  const bool four = it.kind == K_XTH; go(4); it.w = (int)small(2); it.h = (int)small(2); small(1); const int packed = get(); if (in.end) return BROKEN; if (packed) return STRANGE; if (!it.w || !it.h) return BROKEN;
  const u32 most = four ? 2u * (u32)it.w * (u32)((it.h + 7) / 8) : (u32)((it.w + 7) / 8) * (u32)it.h; it.ready = true; return hal_size(in.h) < XHEAD + most ? BROKEN : FINE;
}
static Why xthRead() { // rows out of columns: as many as the workshop holds, then the file from the front again
  static const u8 TONE[4] = {255, 85, 170, 0}; const int tall = (it.h + 7) / 8, w = toX - fromX; u8* line = room<u8>(w); const int most = line ? lo(tall, (PBYTES - used - 4) / (2 * w)) : 0; u8* g = most > 0 ? room<u8>(2 * w * most) : nullptr; if (!g) return WIDE;
  for (int r = fromY / 8; r * 8 < toY; r += most) { const int k = lo(most, (toY + 7) / 8 - r);
    for (int p = 0; p < 2; p++) for (int x = toX - 1; x >= fromX; x--) { go(XHEAD + (u32)(p * it.w + it.w - 1 - x) * (u32)tall + (u32)r); for (int i = 0; i < k; i++) { const int b = get(); if (b < 0) return BROKEN; g[(p * most + i) * w + x - fromX] = (u8)b; } }
    for (int y = hi(fromY, r * 8); y < lo(toY, (r + k) * 8); y++) { const u8 *a = g + (y / 8 - r) * w, *b = a + most * w; const int s = 7 - (y & 7); for (int x = 0; x < w; x++) line[x] = TONE[(a[x] >> s & 1) << 1 | (b[x] >> s & 1)]; give(y, fromX, line, w, true); } }
  return FINE;
}
static Why xtgRead() {
  const int w = toX - fromX, wide = (it.w + 7) / 8; u8* line = room<u8>(w); if (!line) return WIDE;
  for (int y = fromY; y < toY; y++) { go(XHEAD + (u32)y * (u32)wide + (u32)(fromX / 8)); int b = 0; for (int x = fromX; x < toX; x++) { if (x == fromX || !(x & 7)) if ((b = get()) < 0) return BROKEN; line[x - fromX] = b >> (7 - (x & 7)) & 1 ? 255 : 0; } give(y, fromX, line, w, true); }
  return FINE;
}

// ----------------------------------------------------------------
static Why head(const char* path) {
  used = 0; bad = false; it = Info(); it.turned = 1; in.h = hal_open(path, 0); in.pos = 0; in.i = in.n = 0; in.end = false; if (in.h < 0) return CARD; u8 b[12]; for (u8& c : b) c = (u8)get(); auto is = [&](const char* s, int at) { for (int i = 0; s[i]; i++) if (b[at + i] != (u8)s[i]) return false; return true; };
  Why w = UNKNOWN; if (is("BM", 0)) it.kind = K_BMP, w = bmpHead(); else if (is("\x89PNG", 0)) it.kind = K_PNG, w = pngHead(); else if (is("GIF8", 0)) it.kind = K_GIF, w = gifHead(); else if (b[0] == 255 && b[1] == 0xd8 && b[2] == 255) it.kind = K_JPG, w = jpgHead(); else if (is("XT", 0) && (b[2] == 'H' || b[2] == 'G') && !b[3]) it.kind = b[2] == 'H' ? K_XTH : K_XTG, w = xtHead(); else if (is("XTGE", 0)) w = LOCKED; else if (is("RIFF", 0) && is("WEBP", 8)) w = WEBP; else if (is("ftyp", 4)) w = HEIC;
  if (w == FINE && (it.w <= 0 || it.h <= 0)) w = BROKEN; if (w == FINE && (it.w > 30000 || it.h > 30000)) w = WIDE; return w;
}
Why look(const char* path, Info& i) { const Why w = head(path); if (in.h >= 0) hal_close(in.h); i = it; return w; }
Why read(const char* path, const Need& n, Row row) {
  Why w = head(path); if (w == FINE) { row_ = row; less = 1; fromX = clamp(n.x0, 0, it.w - 1); toX = clamp(n.x1, fromX + 1, it.w); fromY = clamp(n.y0, 0, it.h - 1); toY = clamp(n.y1, fromY + 1, it.h); w = it.kind == K_BMP ? bmpRead() : it.kind == K_PNG ? pngRead() : it.kind == K_GIF ? gifRead() : it.kind == K_XTH ? xthRead() : it.kind == K_XTG ? xtgRead() : jpgRead(clamp(n.most, 1, 8)); }
  if (in.h >= 0) hal_close(in.h); if (out_ >= 0) hal_close(out_), out_ = -1; if (hal_stat(TEMP) == 0) hal_remove(TEMP); return w;
}
}
