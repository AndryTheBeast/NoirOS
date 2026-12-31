#include "reader.h"
using namespace gfx; using namespace ui;
namespace {
struct Src { int h; u32 at, end, base; int n; u8 b[256]; // letters from anywhere in the file, 256 bytes at a time
  void open(const char* p, u32 a, u32 e) { h = hal_open(p, 0); at = a; end = e; base = 0; n = 0; }
  int get() { if (h < 0 || at >= end) return -1; if (at < base || at >= base + (u32)n) { hal_seek(h, at); base = at; n = hal_read(h, b, sizeof b); if (n <= 0) { n = 0; return -1; } } return b[at++ - base]; }
};
enum { BOLD = 1, QUOTE = 2, HEAD = 4, MIDLINE = 8 };
}
static const Font* const RF[4][3] = {{&F_r22, &F_b22, &F_b26}, {&F_r26, &F_b26, &F_b30}, {&F_r30, &F_b30, &F_b34}, {&F_r34, &F_b34, &F_b40}};
constexpr int Y0 = TOP + MD;
#define YE (KEYS - (gfx::turn ? 24 : 16)) // the last line may stand here; turned, there is no bar of keys below it
void Reader::open(const char* p, u32 f, u32 l, bool m, const char* nm, const char* t, const char* me) { path.set(p); from = f; marks = m; name.fit(nm); title.fit(t); meta.set(me); int h = hal_open(p, 0); failed = h < 0; u32 z = failed ? 0 : hal_size(h); if (h >= 0) hal_close(h); len = lo(l, z > f ? z - f : 0); page = 0; seen = f; seenSt = 0; lay(); }
void Reader::lay() { stride = 1; known = 1; pages = -1; mark[0] = from; state[0] = 0; size = S.readSize; big = S.big; wide = (i16)W; if (len <= 65536) { int p = 0; u8 st = 0; u32 at = from; while (p < 2000) { u32 nx = flow(at, st, false); if (nx >= from + len || nx <= at) { pages = p + 1; break; } p++; note(p, nx, st); at = nx; } } if (pages >= 0) page = lo(page, pages - 1); }
void Reader::note(int p, u32 at, u8 st) { if (p < known) return; known = p + 1; if (p % stride) return; if (p / stride >= COUNT(mark)) { for (int i = 0; i < COUNT(mark) / 2; i++) mark[i] = mark[2 * i], state[i] = state[2 * i]; stride *= 2; if (p % stride) return; } mark[p / stride] = at; state[p / stride] = st; }
u32 Reader::find_(int p, u8& st) { int i = p / stride; u32 at = mark[i]; st = state[i]; for (int q = i * stride; q < p; q++) at = flow(at, st, false); return at; }
u32 Reader::flow(u32 at, u8& st, bool draw) { // fills one page from at on, gives where the next one starts
  const Font *r = RF[size & 3][0], *b = RF[size & 3][1], *hd = RF[size & 3][2]; int p = r->size * 27 / 20, y = Y0;
  if (at == from && title.n) { const Font &f = F_b34, &g = font(T_SMALL); y += para(G, y, IN, 6, title, f, 1, A_LEFT, draw) + 20; if (meta.n) { if (draw) putf({G, (i16)y, IN, g.cap}, meta, g); y += g.cap + 20; } if (draw) fill(G, y, IN, 2); y += 2 + 26; }
  static Src s; s.open(path, at, from + len); if (s.h < 0) return from + len;
  int base = y + r->cap, x = 0; bool lineStart = !(st & MIDLINE), any = false, space = false; u32 full = 0; int indent = 0; u8 quoteFrom = 0; int qy = 0; Str<100> w;
  auto left = [&] { return G + indent + (st & QUOTE ? 22 : 0); }; auto fnt = [&]() -> const Font& { return st & HEAD ? *hd : st & BOLD ? *b : *r; };
  auto newLine = [&](int d) { if (draw && (st & QUOTE) && any) fill(G + 4, qy, 4, base + 4 - qy); base += d; x = 0; qy = base - r->cap - 4; }; qy = base - r->cap - 4; (void)quoteFrom;
  auto word = [&](u32 start, u8 s0) { // false: the page is full, and the next one starts with this word
    const Font& f = fnt(); const char* t = w; int sp = space && x ? glyph(f, ' ')->adv / 16 : 0; space = false;
    while (*t) { int room = W - G - left() - x - sp, k = ink(t, f).r; if (k > room && x) { newLine(p); sp = 0; if (base > YE) { full = start; st = s0; return false; } continue; } if (base > YE) { full = start; st = s0; return false; } int n = 1 << 30; if (k > room) n = hi(1, fit(t, f, room)); if (draw) { int q = left() + x + sp; text(t, q, base, f, 1, n); Ink i = ink(t, f, n); probeAdd(PR_TEXT, PF_RUN, {(i16)q, (i16)(base - f.cap), (i16)(W - G - q), f.cap}, base, f.cap, {(i16)(q + i.l), (i16)(base - f.cap), (i16)(i.r - i.l), f.cap}); } x += sp + width(t, f, n); sp = 0; any = true; if (n == 1 << 30) break; t += n; }
    return true; };
  u32 ws = at; u8 wst = st; int c; w.clear();
  for (;;) {
    u32 here = s.at; c = s.get(); bool end = c < 0;
    if (lineStart && !end && c != '\n' && c != '\r') { // what a line begins with
      lineStart = false; indent = 0; st &= (u8)~(HEAD | MIDLINE); if (marks) { st &= (u8)~QUOTE; if (c == 1) { st |= HEAD; if (any) { base += p / 3; } if (base + 2 * p > YE && any) { full = here; st = (u8)(st & BOLD); break; } ws = s.at; wst = st; continue; } if (c == 4) { st |= QUOTE; ws = s.at; wst = st; continue; } }
      else if (c == '#') { u32 k = s.at; int q = s.get(); while (q == '#') q = s.get(); if (q == ' ') { st |= HEAD; ws = s.at; wst = st; continue; } s.at = k; }
      else if (c == '-') { u32 k = s.at; char q[5]; for (char& z : q) z = (char)s.get(); if (q[0] == ' ' && q[1] == '[' && q[3] == ']' && q[4] == ' ') { if (base > YE) { full = here; break; } int d = r->cap + 6, ty = base - r->cap - 3; if (draw) { if (q[2] != ' ') { rfill(G, ty, d, d, 5); icon(IC_CHECK, 24, 2 * G + d, 2 * ty + d, 0); } else rframe(G, ty, d, d, 5); } indent = d + 14; any = true; ws = s.at; wst = st; continue; } if (q[0] == ' ') { s.at = k + 1; if (base > YE) { full = here; break; } if (draw) disc(2 * G + 12, 2 * base - r->xh, 12); indent = 24; any = true; ws = s.at; wst = st; continue; } s.at = k; }
      ws = here; wst = st;
    }
    bool brk = end || c <= ' '; if (marks && (c == 2 || c == 3)) { if (w.n && !word(ws, wst)) break; w.clear(); if (c == 2) st |= BOLD; else st &= (u8)~BOLD; ws = s.at; wst = st; continue; }
    if (!brk) { if (!w.n) ws = here, wst = st; if (w.n >= 90 && (c & 0xc0) != 0x80) { if (!word(ws, wst)) break; w.clear(); ws = here; wst = st; } w.ch((char)c); continue; }
    if (c == '\t' || c == ' ' || c == '\r') { if (w.n) { if (!word(ws, wst)) break; w.clear(); } if (c != '\r') space = true; continue; }
    if (c == '\n' || end) { if (w.n) { if (!word(ws, wst)) break; w.clear(); } if (end) { if (draw && (st & QUOTE) && any) fill(G + 4, qy, 4, base + 4 - qy); full = from + len; break; } space = false; if (lineStart) { if (any) base += p * 3 / 5, qy = base - r->cap - 4; } else { newLine(st & HEAD ? p * 6 / 5 : p); indent = 0; } if (!any && x == 0 && lineStart) { base = y + r->cap; qy = base - r->cap - 4; } lineStart = true; if (base > YE) { while ((c = s.get()) == '\n' || c == '\r') {} full = c < 0 ? from + len : s.at - 1; st &= BOLD; break; } }
  }
  hal_close(s.h); if (full > at || full >= from + len) { if (full < from + len && full == ws && !lineStart && full != at) st |= MIDLINE; } return full;
}
void Reader::here(u32 at, u8 st) { stride = known = 1; pages = -1; page = 0; mark[0] = at; state[0] = st; } // a long text is counted from this place on
void Reader::before() { // the page that ends where this one starts: the earliest word from which a page reaches that far
  const u32 to = mark[0]; u32 lo_ = to - from > 12000 ? to - 12000 : from, hi_ = to, best = from; u8 bestSt = 0, st = 0; if (flow(from, st, false) >= to) { here(from, 0); return; } best = to;
  while (lo_ < hi_) { const u32 mid = lo_ + (hi_ - lo_) / 2; u32 a = mid; u8 s0 = MIDLINE; { static Src s; s.open(path, mid ? mid - 1 : 0, to); int c, n = 0; while ((c = s.get()) >= 0 && (n < 400 ? c > ' ' : (c & 0xc0) == 0x80)) n++; /* no space for so long: then between two letters */ a = c < 0 ? to : c > ' ' ? s.at - 1 : s.at; if (c == '\n') s0 = 0; hal_close(s.h); }
    u8 e = s0; if (a >= to || flow(a, e, false) >= to) { if (a < best) best = a, bestSt = s0; hi_ = mid; } else lo_ = mid + 1; }
  if (best >= to) best = from, bestSt = 0; here(best, bestSt);
}
bool Reader::turn(int d) { int p = page + d; if (p < 0 && !top()) { before(); return true; } if (p < 0 || (pages >= 0 && p >= pages)) return false; if (d > 0 && p >= known) { u8 st; u32 at = find_(page, st), nx = flow(at, st, false); if (nx >= from + len || nx <= at) { pages = page + 1; return false; } note(p, nx, st); } page = p; return true; }
bool Reader::key(Key k) { if (k == K_LEFT || k == K_UP) { turn(-1); return true; } if (k == K_RIGHT || k == K_DOWN) { turn(1); return true; } return false; }
void Reader::draw() {
  if (size != S.readSize || big != S.big || wide != W) { const u32 at = seen; const u8 was = seenSt; lay(); int p = 0; if (pages < 0) { if (at > from) here(at, was); } else { while (p + 1 < pages) { u8 q; if (find_(p + 1, q) > at) break; p++; } } page = p; } const bool part = mark[0] != from; // the same words stay on the page. part: counted from a place within, so there is no number for a page
  { const int h = hal_open(path, 0); failed = h < 0; if (h >= 0) hal_close(h); } u8 st; u32 at = find_(page, st); seen = at; seenSt = st; S48 s; if (pages > 1 && !part) s.num(page + 1).add(" of ").num(pages); else if ((pages < 0 || part) && len) s.num((int)((u64)(at - from) * 100 / len)).add("%"); ui::page(name, s); os::reading();
  if (failed) { empty(IC_FILE, "It can’t be read", "The file is gone, or the card is out."); return; } if (!len && !title.n) { empty(IC_FILE, "Nothing in it", "This file is empty."); return; }
  flow(at, st, true); if (pages > 1 && !part) scroll(page, 1, pages, TOP, KEYS); else if (pages < 0 || part) scroll((int)((at - from) / 1024), 1, (int)(len / 1024) + 1, TOP, KEYS);
}
