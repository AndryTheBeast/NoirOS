#include "ui.h"
#include "shell.h"
#include "data.h"
#include "words.inc"
namespace os { int front(); }
using namespace gfx;
namespace ui {
static bool B() { return S.big; }
const Font& font(Role r) {
  switch (r) {
    case T_CAPS: return B() ? F_b22 : F_b18; case T_SMALL: return B() ? F_r26 : F_r22; case T_SMALLB: return B() ? F_b26 : F_b22; case T_BODY: return B() ? F_r30 : F_r26;
    case T_BODYB: return B() ? F_b30 : F_b26; case T_TITLE: return B() ? F_b34 : F_b30; case T_H2: return F_b40; default: return F_b56;
  }
}
int pitch(const Font& f) { return f.size * 5 / 4; }
void putf(Rect b, const char* s, const Font& f, int c, Align a, bool mayCut) {
  if (!s || !*s) return; int n = 1 << 30; bool cut = false; Ink k = ink(s, f); int dots = 0; Ink e = ink("…", f);
  if ((a == A_LEFT ? k.r : k.r - k.l) > b.w) { cut = true; dots = width("…", f); n = fit(s, f, b.w - e.r); while (n > 0 && (u8)s[n - 1] <= ' ') n--; k = ink(s, f, n); int pen = width(s, f, n); k.r = pen + e.r; if (n == 0) k.l = e.l; }
  int w = k.r - k.l, x = a == A_LEFT ? b.x : a == A_MID ? b.x + (b.w - w) / 2 - k.l : b.r() - k.r, base = b.y + (b.h + f.cap) / 2;
  if (n) text(s, x, base, f, c, n); if (cut) text("…", x + width(s, f, n), base, f, c), probeCut(s); (void)dots;
  probeAdd(PR_TEXT, (cut ? PF_CUT | (mayCut ? 0 : PF_ICON) : 0) | (a == A_MID ? PF_MIDX : 0) | PF_MIDY, b, base, f.cap, {(i16)(x + k.l), (i16)(base - f.cap), (i16)w, f.cap});
}
const Font& sized(const char* s, int w, const Font& f) {
  static const Font* const R[] = {&F_r34, &F_r30, &F_r26, &F_r22, &F_r20 /* only for a word that finds no other place */, &F_b18}, * const Z[] = {&F_b176, &F_b96, &F_b56, &F_b40, &F_b34, &F_b30, &F_b26, &F_b22, &F_b18}; const Font* const* t = R; int n = COUNT(R); bool in = false; for (auto p : Z) in = in || p == &f; if (in) t = Z, n = COUNT(Z);
  for (int i = 0; i < n; i++) if (t[i]->size <= f.size) { Ink k = ink(s, *t[i]); if (k.r <= w || i == n - 1) { if (!in && t[i] == &F_b18) probeSmall(s); return *t[i]; } } return f;
}
int split(int at, int top) { fill(at - 1, top + MD, 2, H - top - 2 * MD); return at; }
void put(Rect b, const char* s, Role r, int c, Align a) { putf(b, s, font(r), c, a); }
int lineEnd(const char* s, const Font& f, int w, int* next) { // breaks at a space, after a hyphen, or in a word that is wider than the line
  int n = fit(s, f, w), nl = -1; for (int i = 0; i <= n && s[i]; i++) if (s[i] == '\n') { nl = i; break; } if (nl >= 0) { *next = nl + 1; return nl; } if (!s[n]) { *next = n; return n; }
  int k = n; if (s[k] != ' ') { while (k > 0 && s[k - 1] != ' ' && !(s[k - 1] == '-' && k > 1)) k--; }
  if (k == 0) { if (n == 0) { const char* p = s; utf8(p); n = (int)(p - s); } for (int j = n; j > 2; j--) if (find("/?&=_.", s[j - 1]) >= 0 && s[j] != '/') { n = j; break; } *next = n; return n; }
  int e = k; while (e > 0 && s[e - 1] == ' ') e--; while (s[k] == ' ') k++; *next = k; return e;
}
int para(int x, int y, int w, int max, const char* s, const Font& f, int c, Align a, bool draw) {
  int base = y + f.cap, i = 0, p = pitch(f);
  if (a == A_MID || a == A_EVEN) { // no lonely last word: as narrow as it goes with the same number of lines
    const auto lines = [&](int v) { int n = 0, nx; for (const char* q = s;; q += nx) { lineEnd(q, f, v, &nx); n++; if (!q[nx] || n > max) return n; } };
    if (const int n = lines(w); n > 1 && n <= max) { int no = w / 2, yes = w; while (yes - no > 4) { const int v = (no + yes) / 2; (lines(v) == n ? yes : no) = v; } if (a == A_MID) x += (w - yes) / 2; w = yes; }
  }
  for (;; i++) {
    int nx, e = lineEnd(s, f, w, &nx); bool last = i == max - 1 && s[nx];
    if (draw) { if (last) { Str<260> t; t.add(s, 250); int q = find(t, '\n'); if (q >= 0) t.s[t.n = q] = 0; Str<8> dot("…"); int m = lo(e, fit(t, f, w - ink(dot, f).r)); while (m > 0 && ((u8)t.s[m - 1] <= ' ' || t.s[m - 1] == ',')) m--; t.s[t.n = m] = 0; t.trimHalf(); t.add(dot); probeCut(s); Ink k = ink(t, f); int ox = a == A_MID ? x + (w - (k.r - k.l)) / 2 - k.l : x; text(t, ox, base, f, c); probeAdd(PR_TEXT, PF_CUT | (a == A_MID ? PF_MIDX : 0), {(i16)x, (i16)(base - f.cap), (i16)w, f.cap}, base, f.cap, {(i16)(ox + k.l), (i16)(base - f.cap), (i16)(k.r - k.l), f.cap}); }
      else if (e) { Ink k = ink(s, f, e); int ox = a == A_MID ? x + (w - (k.r - k.l)) / 2 - k.l : x; text(s, ox, base, f, c, e); probeAdd(PR_TEXT, a == A_MID ? PF_MIDX : 0, {(i16)x, (i16)(base - f.cap), (i16)w, f.cap}, base, f.cap, {(i16)(ox + k.l), (i16)(base - f.cap), (i16)(k.r - k.l), f.cap}); } }
    if (!s[nx] || last) break; s += nx; base += p;
  }
  return base - y;
}
// One battery for the whole OS: 36 x 20 in the status line and in a list, 48 x 26 in a widget. As full as it is. While it charges the lightning
// stands in its middle, cut out of the charge; the charge stops before it or goes on past it, so the lightning is never drawn in two halves
static void bolt(int x, int y, bool big, int c) {
  static const u16 S[12] = {0x0c, 0x18, 0x18, 0x38, 0x70, 0xff, 0xff, 0x0e, 0x1c, 0x18, 0x18, 0x30}, B[14] = {0x006, 0x00c, 0x01c, 0x038, 0x078, 0x0f0, 0x1ff, 0x3fe, 0x03c, 0x078, 0x070, 0x0e0, 0x0c0, 0x180};
  const int w = big ? 10 : 8, h = big ? 14 : 12; for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if ((big ? B : S)[j] >> (w - 1 - i) & 1) fill(x + i, y + j, 1, 1, c);
}
Rect battery(int x, int cy, int pc, bool big, int c) {
  const int w = big ? 40 : 32, h = big ? 26 : 20, d = big ? 4 : 2, r = big ? 6 : 5, cap = big ? 8 : 6, g = big ? 6 : 4, bw = big ? 10 : 8, bh = big ? 14 : 12, in = w - 2 * g, y = cy - h / 2; const bool on = hal_charging() > 0;
  rframe(x, y, w, h, r, d, c); rfill(x + w + d, cy - cap / 2, d, cap, 0, c); int n = pc <= 0 ? 0 : clamp((pc * in + 50) / 100, big ? 4 : 2, in); const int before = (in - bw) / 2 - 2, past = (in + bw) / 2 + 2; if (on && n > before && n < past) n = pc < 50 ? before : past;
  rfill(x + g, y + g, n, h - 2 * g, lo(2, n / 2), c); if (on) bolt(x + (w - bw) / 2, y + (h - bh) / 2, big, n >= past ? !c : c); return {(i16)x, (i16)y, (i16)(w + 2 * d), (i16)h};
}
// The status line, from the right: the battery, the percentage if it is wanted, the net. The clock stands in the middle of
// what is left between the page's name (it ends at left) and the first of those, wherever they begin
void status(int left) {
  int x = W - G, cy = 31; const int pc = hal_battery(); const Rect q = battery(x - 36, cy, pc, false); probeAdd(PR_ICON, 0, q, 0, 0, q); x -= 36;
  const Font& f = F_b22; if (S.percent || pc < 0) { Str<8> t; if (pc >= 0) t.num(pc).ch('%'); else t.add("?"); const Ink k = ink(t, f); x -= 10; putf({x - (k.r - k.l), 14, k.r - k.l, 34}, t, f, 1, A_MID); x -= k.r - k.l; }
  const int net = sync::busy() || update::net() ? IC_REFRESH : remote::till ? IC_REMOTE : hal_net() == 2 ? IC_WIFI : 0; if (net) { Rect r = iconInk(net, 24, 0, 0); x -= 14; icon(net, 24, 2 * x - r.w, 2 * cy); probeAdd(PR_ICON, 0, {(i16)(x - r.w), 14, r.w, 34}, 0, 0, {(i16)(x - r.w), (i16)(cy - r.h / 2), r.w, r.h}); x -= r.w; }
  if (left >= 0) { const Clock n = now(); putf({left, 14, x - left, 34}, fmtTime(n.h, n.m, false), f, 1, A_MID); }
}
static int tabRight(bool clock) { return W - G - 36 - (S.percent ? 10 + 56 : 0) - 14 - 24 - (clock ? 14 + (S.h12 ? 66 : 62) : 0) - 14; }
S48 longDate(int day, bool clock) { Date t = dateOf(day); int room = tabRight(clock) - G - 22; S48 o; for (int k = 0; k < 4; k++) { o.clear().add(DAY[weekday(day)], k < 2 ? 20 : 3).add(", ").num(t.d).ch(' ').add(MONTH[t.m - 1], k == 0 || k == 2 ? 20 : 3); if (ink(o, F_b30).r <= room) break; } return o; }
Rect page(const char* title, const char* sub, bool clock) {
  const Font& g = F_r22; int right = tabRight(clock), room = right - G - 22; Str<120> t(title); const Font& f = ink(t, F_b30).r <= room ? F_b30 : ink(t, F_b26).r <= room ? F_b26 : F_b22;
  int tw = ink(t, f).r, sw = sub && *sub ? ink(sub, g).r + 14 : 0; if (tw + sw > room) { if (sw && tw <= room) sw = 0; else if (sw) { sw = 0; tw = room; } else tw = room; }
  int w = G + tw + sw + 22; rfill(0, 6, w, 50, 18, 1, C_TR); fill(0, 56, W, 2);
  putf({G, 6, (i16)tw, 50}, t, f, 0); if (sw) { int base = 6 + (50 + f.cap) / 2; text(sub, G + tw + 14, base, g, 0); probeAdd(PR_TEXT, 0, {(i16)(G + tw + 14), 6, (i16)(sw - 14), 50}, base, g.cap, {(i16)(G + tw + 14), (i16)(base - g.cap), (i16)(sw - 14), g.cap}); }
  status(clock ? w : -1); return {0, TOP, W, KEYS - TOP};
}
// What the front keys can do, and its drawing: the bar shows drawings only, one for each meaning, so what OK does with the chosen thing always looks the same
static const struct { const char* t; u8 ic; } BARWORD[] = {{"Back", IC_RETURN}, {"Open", IC_SELECT}, {"Choose", IC_SELECT}, {"Press", IC_SELECT}, {"Type", IC_SELECT}, {"Done", IC_CHECK}, {"Fine", IC_CHECK}, {"Yes", IC_CHECK}, {"Set", IC_CHECK}, {"Take it", IC_CHECK}, {"This one", IC_CHOSEN}, {"Cancel", IC_CLOSE}, {"No", IC_CLOSE}, {"Read", IC_READ}, {"Show", IC_SHOW}, {"Look", IC_SEARCH}, {"Search", IC_SEARCH}, {"Connect", IC_LINK},
  {"Change", IC_SWAP}, {"Next", IC_GO}, {"Start", IC_PLAY}, {"Go on", IC_PLAY}, {"Pause", IC_PAUSE}, {"Stop", IC_STOP}, {"Skip", IC_SKIP}, {"Lap", IC_FLAG}, {"Again", IC_AGAIN}, {"Fetch", IC_REFRESH}, {"Whole", IC_DOWNLOAD}, {"Sources", IC_RSS}, {"New", IC_PLUS}, {"Add", IC_PLUS}, {"More", IC_MENU}, {"Event", IC_MENU}, {"Turn on", IC_OFF}, {"Turn off", IC_ON}, {"Tick", IC_TODO}, {"Undo", IC_UNDO}, {"Drop", IC_PUT}, {"Delete", IC_TRASH}, {"Remove", IC_TRASH},
  {"Search", IC_SEARCH}, {"Capture", IC_CAMERA}, {"Clean", IC_DROP}, {"Power off", IC_POWER}, {"Format", IC_AGAIN}, {"Focus", IC_FOCUS}};
i16 strip; u8 pair, hints;
// Back, OK, Left, Right: one strip of the glass, at the same place and as thick whichever way the X3 is held. Its lines, words and dots
// never move; only drawings turn, to stand upright for the eye. With its top to the left Right is the upper key, so the arrows change places
void keys(Hint a, Hint b, Hint c, Hint d, int holds) {
  if (os::front() >= 0 && !modal()) holds |= 1; // held in an app, Back always goes Home, and the bar always says so
  pair = holds & 4 || c.ic == IC_UP || d.ic == IC_DOWN ? 1 : c.ic == IC_MINUS || d.ic == IC_PLUS ? 2 : 0; if (pair == 2 && turn) { Hint q = c; c = d; d = q; pair = 1; } // one above the other, more is the upper one
  hints &= 16; if (hints && !modal() && !c.ic && !c.t && !d.ic && !d.t) c = Hint(IC_LEFT), d = Hint(IC_RIGHT), hints |= 32; // nothing goes up or down there: then the arrows change the tab too
  const Hint *h[4] = {&a, &b, turn == 1 ? &d : &c, turn == 1 ? &c : &d}; probeCover(turn ? Rect(turn == 3 ? -RAIL : W, 0, RAIL, H) : Rect(0, BAR, PW, RAIL)); lay = true; fill(0, BAR, PW, RAIL, 0); fill(0, BAR, PW, 2); auto used = [&](int i) { return h[i]->ic || h[i]->t; }; for (int i = 0; i < 4; i++) if (used(i)) hints |= (u8)(1 << i); for (int i = 1; i < 4; i++) if (used(i - 1) && used(i)) fill(132 * i - 1, BAR + 16, 2, 28); // only between two that hold something
  for (int i = 0; i < 4; i++) {
    int ic = h[i]->ic; const char* t = h[i]->t; if (t && !ic) { for (auto& w : BARWORD) if (eq(w.t, t)) { ic = w.ic; break; } if (!ic) probeAdd(PR_MISSING, 1, {(i16)KEYX[i], BAR, 0, 0}, 0, 0, {}), ic = IC_SELECT; } const Rect r = {KEYX[i] - 65, BAR + 2, 130, 56}; const int cx = 2 * r.x + r.w, cy = 2 * r.y + r.h;
    if (ic) { lay = false; Point p = glassAt(cx, cy); icon(ic, 28, p.x, p.y); Rect q = turn ? Rect((p.x - r.h) / 2, (p.y - r.w) / 2, r.h, r.w) : r; probeAdd(PR_BOX, PF_MIDX | PF_MIDY | PF_ICON, q, 0, 0, iconInk(ic, 28, p.x, p.y)); lay = true; }
    if (((i == 0 && holds & 1) || (i == 1 && holds & 2)) && ic) for (int k = -1; k <= 1; k++) disc(cx + k * 18, cy + 42, 4);
  }
  lay = false;
}
void listKeys(Hint ok, int holds, bool any) { keys("Back", ok, any ? Hint(IC_UP) : Hint(), any ? Hint(IC_DOWN) : Hint(), 5 | holds); }
void sides(int cy, int x0, int x1) { hints |= 16; if (!x1) x0 = G / 2, x1 = W - G / 2; icon(IC_LEFT, 24, 2 * x0, 2 * cy); icon(IC_RIGHT, 24, 2 * x1, 2 * cy); }
void fact(int& y, const char* k, const char* v, bool last) { // the OS's own word keeps its size as long as it can, a long value gives way first
  const Font &b = font(T_BODY), &bb = font(T_BODYB); const int pad = (rowHigh(1) - b.cap) / 2, kw = lo(ink(k, b).r, hi(IN * 6 / 10, IN - 16 - ink(v, bb).r)); /* a short value leaves the word more room: all words of a column have one size */ const Font &fv = sized(v, IN - kw - 16, bb), &fk = sized(k, kw, b); const int vw = lo(ink(v, fv).r, IN - kw - 16); putf({G, y + b.cap - fk.cap, kw, fk.cap}, k, fk); putf({W - G - vw, y + b.cap - fv.cap, vw, fv.cap}, v, fv, 1, A_RIGHT); /* a smaller one stands on the same line */ if (!last) dots(G, y + b.cap + pad - 1, IN); y += rowHigh(1);
}
int section(int y, const char* s, const char* right) {
  const Font& f = font(T_CAPS); Str<64> u; for (const char* p = s; *p;) { u32 c = utf8(p); if (c >= 'a' && c <= 'z') c -= 32; else if (c >= 0xe0 && c <= 0xfe && c != 0xf7) c -= 32; u.uni(c); }
  int base = y + f.cap; text(u, G, base, f, 1, 1 << 30, 1); Ink k = ink(u, f, 1 << 30, 1); probeAdd(PR_TEXT, 0, {G, (i16)y, IN, f.cap}, base, f.cap, {(i16)(G + k.l), (i16)y, (i16)(k.r - k.l), f.cap});
  if (right) putf({(i16)(G + k.r + 20), (i16)(y - 4), (i16)(IN - k.r - 20), (i16)(f.cap + 8)}, right, font(T_SMALL), 1, A_RIGHT); fill(G, base + 10, IN, 1); return base + 11;
}
void card(Rect r, bool sel) { if (sel) rfill(r.x, r.y, r.w, r.h, R_CARD); else rframe(r.x, r.y, r.w, r.h, R_CARD); }
void tile(Rect r, int ic, const char* label, const char* state, bool sel) {
  int c = sel ? 0 : 1; if (sel) rfill(r.x, r.y, r.w, r.h, R_CARD); const int size = 48; const Font &f = F_b22, &g = F_r22; // one size for all of them, also in Large: the longest name just fits
  const int INK = 40; // what an icon of 48 draws; its own margin is no part of the block, or the block would hang too low
  int block = INK + 14 + f.cap + (state ? 10 + g.cap : 0), y = r.y + (r.h - block) / 2; Rect q; if (ic == IC_BATTERY) q = battery(r.x + (r.w - 48) / 2, y + INK / 2, hal_battery(), true, c); /* with what is in it */ else icon(ic, size, 2 * r.x + r.w, 2 * y + INK, c), q = iconInk(ic, size, 2 * r.x + r.w, 2 * y + INK); probeAdd(PR_BOX, PF_MIDX | PF_ICON, r, 0, 0, q); y += INK + 14;
  putf({(i16)(r.x + 3), (i16)y, (i16)(r.w - 6), f.cap}, label, f, c, A_MID, false); y += f.cap + 10; if (state) putf({(i16)(r.x + 4), (i16)y, (i16)(r.w - 8), g.cap}, state, g, c, A_MID);
}
void button(Rect r, int ic, const char* label, bool on, bool sel) {
  if (sel) rframe(r.x - XS, r.y - XS, r.w + 2 * XS, r.h + 2 * XS, R_CARD + XS, 3); if (on) rfill(r.x, r.y, r.w, r.h, R_CARD); else rframe(r.x, r.y, r.w, r.h, R_CARD);
  icon(ic, 48, 2 * r.x + r.w, 2 * r.y + r.h, !on); probeAdd(PR_BOX, PF_MIDX | PF_MIDY | PF_ICON, r, 0, 0, iconInk(ic, 48, 2 * r.x + r.w, 2 * r.y + r.h)); putf({(i16)(r.x - 10), (i16)(r.b() + SM + XS), (i16)(r.w + 20), F_b18.cap}, label, F_b18, 1, A_MID, false);
}
void tabs(int y, const char* const* nm, int n, int sel) {
  sides(y + (B() ? 26 : 23));
  int h = B() ? 52 : 46; const Font& f = font(T_SMALLB); rframe(G, y, IN, h, R_CARD); int all = 0, w[8] = {}; const Font* s = &f; for (int pass = 0; pass < 2; pass++) { all = 0; for (int i = 0; i < n; i++) all += w[i] = ink(nm[i], *s).r - ink(nm[i], *s).l; if (IN - all >= 20 * n) break; s = &F_b22; } bool even = true; for (int i = 0; i < n; i++) even = even && w[i] + 16 <= IN / n; // cells of one width, or, where a word is too long for that, the same air beside every word
  int b = G, sum = 0; for (int i = 0; i < n; i++) { sum += w[i]; const int a = b; b = even ? G + IN * (i + 1) / n : G + sum + (IN - all) * (i + 1) / n; if (i && i != sel && i - 1 != sel) fill(a - 1, y, 2, h); if (i == sel) rfill(a, y, b - a, h, R_CARD, 1, (i == 0 ? C_TL | C_BL : 0) | (i == n - 1 ? C_TR | C_BR : 0)); putf({(i16)a, (i16)y, (i16)(b - a), (i16)h}, nm[i], *s, i != sel, A_MID, false); }
}
void bar(Rect r, int v, int max, int c) { int k = r.h / 2; rframe(r.x, r.y, r.w, r.h, k, 2, c); if (max > 0 && v > 0) rfill(r.x, r.y, clamp((int)((i64)r.w * v / max), (int)r.h, (int)r.w), r.h, k, c); }
void tick(int x, int cy, bool on, int c) { if (on) { rfill(x, cy - 14, 28, 28, R_SMALL, c); icon(IC_CHECK, 24, 2 * x + 28, 2 * cy, !c); } else rframe(x, cy - 14, 28, 28, R_SMALL, 2, c); }
void todoBox(int x, int y, int d) { rframe(x, y, d, d, 5, 2); }
void toggle(int right, int cy, bool on, int c) { int x = right - 56; if (on) { rfill(x, cy - 15, 56, 30, 9, c); rfill(right - 5 - 20, cy - 10, 20, 20, 5, !c); } else { rframe(x, cy - 15, 56, 30, 9, 2, c); rfill(x + 5, cy - 10, 20, 20, 5, c); } }
int figure(int x, int y, int w, const char* big, const char* unit, Align a, int* wide) { // its font has digits and a few signs only, so the unit is a word of its own on the same line
  const Font &F = F_b96, &t = font(T_TITLE); const Ink k = ink(big, F), u = ink(unit, t); const int nw = k.r - k.l, gap = u.r > u.l ? 10 : 0, all = nw + gap + u.r - u.l, x0 = a == A_MID ? x + (w - all) / 2 : a == A_RIGHT ? x + w - all : x, base = y + F.cap; if (wide) *wide = all; text(big, x0 - k.l, base, F); probeAdd(PR_TEXT, 0, {x0, y, nw, F.cap}, base, F.cap, {x0, y, nw, F.cap});
  if (gap) { const int ux = x0 + nw + gap; text(unit, ux - u.l, base, t); probeAdd(PR_TEXT, 0, {ux, base - t.cap, u.r - u.l, t.cap}, base, t.cap, {ux, base - t.cap, u.r - u.l, t.cap}); } if (a == A_MID) probeAdd(PR_BOX, PF_MIDX, {x, y, w, F.cap}, 0, 0, {x0, y, all, F.cap}); return F.cap;
}
void noCard(const char* l) { if (hal_card_odd()) empty(IC_CARD, "This card can’t be read", "It has to be FAT32. Settings, Memory card, makes it so; that empties it."); else empty(IC_CARD, "No card", l); }
void logo(int x, int y, int s, int at) { // its measures are parts of 120: rim 8, corner 28, the letter 26 from the edge, its uprights 18 wide, its slant 20
  const int rim = (s * 8 + 60) / 120, m = (s * 26 + 60) / 120, up = (s * 18 + 60) / 120, r = (s * 28 + 60) / 120; const auto in = [&](int cx, int cy, int e) { const int k = 2 * (r - e), q = s - 2 * e - k, dx = cx - q, dy = cy - q; return cx < s - 2 * e && cy < s - 2 * e && (dx <= 0 || dy <= 0 || dx * dx + dy * dy <= k * k); };
  for (int j = 0; j < s; j++) for (int i = 0; i < s; i++) { // from the middle, in half dots: what is so on one side is so on the other
    const int cx = 2 * i + 1 - s, cy = 2 * j + 1 - s, ax = cx < 0 ? -cx : cx, ay = cy < 0 ? -cy : cy; if (!in(ax, ay, 0)) continue; const int slant = cx * 1478 - cy * 1000;
    const bool letter = ax < s - 2 * m && ay < s - 2 * m && (ax > s - 2 * m - 2 * up || (slant < 0 ? -slant : slant) < 246 * s); px(x + i, y + j, i < at ? !letter : letter || !in(ax, ay, rim)); }
}
int brand(int y, int s, bool beside, bool draw, int night) {
  const Font &f = F_b56, &g = F_l56; const int gap = s >= 120 ? LG : s >= 96 ? MD : SM, h = beside ? s : s + gap + f.cap; if (!draw) return h;
  constexpr int A = 4; const char* const os = &OS_NAME[A]; const int pen = width(OS_NAME, f, A), l = ink(OS_NAME, f, A).l, w = pen + ink(os, g).r - l; // Noir, and its OS in thin letters
  const int all = beside ? s + MD + w : s, x = (W - all) / 2, x0 = beside ? x + s + MD : (W - w) / 2, base = beside ? y + (s + f.cap) / 2 : y + h; logo(x, y, s, night < 0 ? s / 2 : night); text(OS_NAME, x0 - l, base, f, 1, A); text(os, x0 - l + pen, base, g);
  const Rect word = {(i16)x0, (i16)(base - f.cap), (i16)w, f.cap}, mark = {(i16)x, (i16)y, (i16)s, (i16)s}; if (beside) probeAdd(PR_BOX, PF_MIDX, {0, (i16)y, W, (i16)s}, 0, 0, {(i16)x, (i16)y, (i16)all, (i16)s}); // the two of them stand in the middle
  probeAdd(PR_BOX, beside ? PF_ICON : PF_MIDX | PF_ICON, {0, (i16)y, W, (i16)s}, 0, 0, mark); probeAdd(PR_TEXT, beside ? PF_MIDY : PF_MIDX, beside ? Rect{(i16)x0, (i16)y, (i16)w, (i16)s} : Rect{G, (i16)(base - f.cap), IN, f.cap}, base, f.cap, word); return h;
}
void empty(int ic, const char* t, const char* l) {
  const Font &f = font(T_TITLE), &g = font(T_BODY); int th = para(LG, 0, W - 2 * LG, 3, l, g, 1, A_MID, false), h = 96 + 28 + f.cap + 18 + th, y = TOP + (KEYS - TOP - h) / 2;
  icon(ic, 96, W, 2 * y + 96); probeAdd(PR_BOX, PF_MIDX | PF_ICON, {0, (i16)y, W, 96}, 0, 0, iconInk(ic, 96, W, 2 * y + 96)); y += 96 + 28; putf({G, (i16)y, IN, f.cap}, t, f, 1, A_MID); y += f.cap + 18; para(LG, y, W - 2 * LG, 3, l, g, 1, A_MID);
}
void scroll(int from, int shown, int n, int y0, int y1) { if (shown >= n || n <= 0) return; int a = y0 + (edge ? MD - XS : 8), z = edge ? KEYS - MD - a : y1 - y0 - 16, h = hi(28, z * shown / n), y = a + (z - h) * from / hi(1, n - shown); rfill(edge ? W - 3 : W - 8, y, edge ? 6 : 4, h, 2); }
}  // namespace ui
using namespace ui;

// ---------------------------------------------------------------- lists
static Row row; static void fill(List& l, int i) { row.title.clear(); row.sub.clear(); row.val.clear(); row.icon = row.check = row.end = row.mark = 0; row.lines = 1; row.head = row.plain = row.done = row.off = row.own = false; l.fn(i, row); extern void snug(); if (row.own && row.val.n && !row.sub.n) snug(); }
static int textX() { return row.icon || row.check ? G + 36 + 18 : G; }
static const Font& titleFont() { return row.sub.n && !row.plain && !row.own ? font(T_BODYB) : font(T_BODY); }
static int textR() { int r = W - G; if (row.end == E_ON || row.end == E_OFF) r -= 56 + 16; else if (row.end == E_GO) r -= 14 + 14; if (row.val.n) r -= lo(ink(row.val, font(T_SMALL)).r, 230) + 16; if (row.mark) r -= 24 + 10; return r; }
void snug() { int room = textR() - textX(); if (ink(row.title, titleFont()).r > room) { row.sub.set(row.val); row.val.clear(); } }
static int rowPad() { return S.big ? 21 : 19; }
int rowHigh(int n) { return 2 * rowPad() + font(T_BODYB).cap + (n > 1 ? (S.big ? 17 : 15) + font(T_SMALL).cap : 0); }
static int titleH() { const Font& f = titleFont(); return row.lines > 1 ? para(0, 0, textR() - textX(), row.lines, row.title, f, 1, A_LEFT, false) : f.cap; }
static int rowH() { if (row.head) return font(T_CAPS).cap + 11 + 26 + XS; return 2 * rowPad() + titleH() + (row.sub.n ? (S.big ? 17 : 15) + font(T_SMALL).cap : 0); }
int List::heightAt(int i) { fill(*this, i); return rowH(); }
bool List::head(int i) { fill(*this, i); return row.head; }
static int roomOf(const List& l) { return l.y1_ ? l.y1_ - l.y0_ : KEYS - TOP - 2 * XS; }
void List::settle(int dir) { // the chosen row is a row, and it stands on the page
  if (n <= 0) { sel = top = 0; return; } int k = sel; while (k >= 0 && k < n && head(k)) k += dir; if (k < 0 || k >= n) { k = sel; while (k >= 0 && k < n && head(k)) k -= dir; } sel = (i16)clamp(k, 0, n - 1);
  const int room = roomOf(*this); if (sel < top) { top = sel; int h = heightAt(top); while (top > 0 && h + heightAt(top - 1) <= room) h += heightAt(--top); } // upwards: a page that ends with it
  for (int guard = 0; guard < 2; guard++) { int h = 0, i = top; while (i < n) { int q = heightAt(i); if (h + q + (row.head && i + 1 < n ? heightAt(i + 1) : 0) > room) break; h += q; i++; } // a heading comes with its first row, or not at all
    shown = (i16)hi(1, i - top); if (sel < top + shown) break; top = sel; while (top > 0 && head(top - 1)) top--; }
  if (top > 0 && top + shown >= n) { int h = 0; for (int i = top; i < n; i++) h += heightAt(i); while (top > 0 && h + heightAt(top - 1) <= room) { h += heightAt(--top); shown++; } } // the last page is a full one
}
void List::go(int d) { if (n <= 0) return; int k = sel + d; while (k >= 0 && k < n && head(k)) k += d; if (k < 0) { if (top > 0) { top = 0; settle(1); return; } k = n - 1; while (k > 0 && head(k)) k--; } else if (k >= n) { k = 0; top = 0; } sel = (i16)k; settle(d); }
void List::page(int d) { if (n <= 0) return; if (d > 0) { if (top + shown >= n) { sel = n - 1; } else { sel = top = top + shown; } settle(-1 + 2 * (top + shown < n || true)); } else { if (top == 0) sel = 0; else { const int room = roomOf(*this); int h = 0, t = top; while (t > 0) { int q = heightAt(t - 1); if (h + q > room) break; h += q; t--; } sel = top = (i16)t; } settle(1); } }
bool List::key(Key k) {
  switch (k) { case K_UP: go(-1); return true; case K_DOWN: go(1); return true; case K_LEFT: page(-1); return true; case K_RIGHT: page(1); return true; default: return false; }
}
void List::draw(int y0, int y1) {
  if (!y1) y1 = KEYS - XS; y0_ = (i16)y0; y1_ = (i16)y1; settle(1); int y = y0;
  for (int i = top; i < n; i++) {
    fill(*this, i); int h = rowH(); if (y + h > y1) break; if (row.head && i + 1 < n) { if (y + h + heightAt(i + 1) > y1) break; fill(*this, i); } if (row.head) { section(y + 26, row.title, row.sub.n ? row.sub.s : nullptr); y += h; continue; }
    bool on = i == sel && !faint; int c = on ? 0 : 1; if (on) rfill(SM, y + 1, W - 2 * SM, h - 2, R_ROW); else if (i == sel && faint == 1) rframe(SM, y + 1, W - 2 * SM, h - 2, R_ROW); Row me = row; // measuring the next row writes over it
    const bool nextHead = i + 1 < n && head(i + 1), more = i + 1 < n && y + h + heightAt(i + 1) <= y1; row = me; if ((faint == 2 || (i != sel && i + 1 != sel)) && more && !nextHead) dots(G, y + h - 1, IN); // a line stands between two rows, and under the last one nothing
    int tx = textX(), tr = textR(), th = titleH(), ty = y + rowPad(), mid = y + h / 2; const Font &f0 = titleFont(), &f = row.own && row.lines <= 1 ? sized(row.title, tr - tx, f0) : f0, &g = font(T_SMALL);
    if (row.icon == IC_BATTERY) { const Rect q = battery(G, mid, hal_battery(), false, c); probeAdd(PR_BOX, PF_ICON, {G, (i16)y, 36, (i16)h}, 0, 0, q); } else if (row.icon) { gfx::icon(row.icon, 36, 2 * G + 36, 2 * y + h, c); probeAdd(PR_BOX, PF_MIDY | PF_ICON, {G, (i16)y, 36, (i16)h}, 0, 0, iconInk(row.icon, 36, 2 * G + 36, 2 * y + h)); } else if (row.check) { tick(G + 4, mid, row.check == 2, c); probeAdd(PR_BOX, PF_MIDX | PF_MIDY | PF_ICON, {G, (i16)y, 36, (i16)h}, 0, 0, {G + 4, (i16)(mid - 14), 28, 28}); }
    if (row.lines > 1) para(tx, ty, tr - tx, row.lines, row.title, f, c); else putf({tx, ty, tr - tx, f0.cap}, row.title, f, c);
    if (row.done) { int w = lo(ink(row.title, f).r, tr - tx); gfx::fill(tx, ty + f.cap - f.xh / 2 - 1, w, 2, c); probeAgain(); }
    if (row.sub.n) putf({(i16)tx, (i16)(ty + th + (S.big ? 17 : 15)), (i16)(W - G - (row.end == E_GO ? 36 : row.end ? 72 : 0) - tx), g.cap}, row.sub, g, c);
    int r = W - G; if (row.end == E_GO) { gfx::icon(IC_CHEVRON, 24, 2 * r - 8, 2 * y + h, c); r -= 28; } else if (row.end) { toggle(r, mid, row.end == E_ON, c); probeAdd(PR_BOX, PF_MIDY | PF_ICON, {(i16)(r - 56), (i16)y, 56, (i16)h}, 0, 0, {(i16)(r - 56), (i16)(mid - 15), 56, 30}); r -= 72; }
    if (row.val.n) putf(row.sub.n || row.lines > 1 ? Rect((i16)(r - 230), (i16)ty, 230, f0.cap) : Rect((i16)(r - 230), (i16)y, 230, (i16)h), row.val, g, c, A_RIGHT);
    if (row.mark) { const int cy = row.sub.n || row.lines > 1 ? 2 * ty + f0.cap : 2 * y + h; if (row.val.n) r -= lo(ink(row.val, g).r, 230) + 10; const Rect q = iconInk(row.mark, 24, 0, 0); gfx::icon(row.mark, 24, 2 * r - q.w, cy, c); probeAdd(PR_BOX, PF_MIDY | PF_ICON, {(i16)(r - q.w), (i16)((cy - 24) / 2), q.w, 24}, 0, 0, iconInk(row.mark, 24, 2 * r - q.w, cy)); } y += h; // beside the name; what is under it has the whole width
  }
  ui::scroll(top, shown, n, y0, y1);
}

// ---------------------------------------------------------------- on top of a page
enum { M_NONE, M_MENU, M_CONFIRM, M_TELL, M_AMOUNT, M_ASK, M_PICK };
static struct { u8 kind, n, sel, top; Str<140> title; Str<240> text; Str<20> yes; Str<44> item[12]; u8 icons[12]; bool hasIcons; Pick pick; Got got; int v, lo, hi, step; void (*fmt)(int, S48&); } M;
static List PL; static struct { char* s; int n, cap, at, top, goal; u8 page, shift, cur, sug, nsug, alt; i16 wx; bool lines, raw, onSug, fresh, newer, kept; u32 warned; Str<24> word[3]; } KB; /* fresh: something was written that nobody has kept yet. newer: than the draft on the card. kept: there is one. warned: when Back said what holding it does */ // at: where the next letter goes. shift: 1 for one letter, 2 for all
static Str<96> toastText; static u32 toastAt;
u8 ui::faint; bool ui::edge;
static Str<1200> own; // what is written lies here, or where the one who asks has more room
bool ui::writing() { return M.kind == M_ASK; }
bool ui::modal() { return M.kind != M_NONE; }
void ui::closeModal() { M.kind = M_NONE; }
void ui::toast(const char* s) { toastText.set(s); toastAt = hal_ms(); }
u32 ui::toastLeft() { if (!toastText.n) return 0; u32 a = hal_ms() - toastAt; return a >= 2500 ? 1 : 2500 - a; }
bool ui::tickToast() { if (toastText.n && hal_ms() - toastAt >= 2500) { toastText.clear(); return true; } return false; }
static void titled(const char* t) { M.title.fit(t); }
void ui::menu(const char* t, const char* const* it, int n, int sel, Pick cb, const u8* ic) { M.kind = M_MENU; titled(t); M.n = (u8)lo(n, 12); for (int i = 0; i < M.n; i++) { M.item[i].set(it[i]); M.icons[i] = ic ? ic[i] : 0; } M.hasIcons = ic; M.sel = (u8)clamp(sel, 0, hi(0, M.n - 1)); M.pick = cb; }
void ui::confirm(const char* t, const char* x, const char* yes, Pick cb) { M.kind = M_CONFIRM; titled(t); M.text.set(x); M.yes.set(yes); M.pick = cb; }
void ui::tell(const char* t, const char* x) { M.kind = M_TELL; titled(t); M.text.set(x); }
void ui::amount(const char* t, int v, int l, int h, int step, void (*f)(int, S48&), Pick cb) { M.kind = M_AMOUNT; titled(t); M.v = v; M.lo = l; M.hi = h; M.step = step; M.fmt = f; M.pick = cb; }
void ui::pick(const char* t, int n, int s, RowFn fn, Pick cb) { M.kind = M_PICK; titled(t); M.pick = cb; PL.sel = (i16)s; PL.top = 0; PL.set(n, fn); }
static int sheetTop(int h) { int y = KEYS - h; fade(0, 0, W, y + 24); probeCover({0, 0, W, H}); const int a = turn == 3 ? -2 : 0, w = turn ? W + 2 : W; rfill(a, y, w, KEYS - y, 24, 0, C_TL | C_TR); rframe(a, y, w, KEYS - y + (turn ? 0 : 24), 24, 3, 1, C_TL | C_TR); if (turn) gfx::fill(a + 3, KEYS - 3, w - 6, 3, 0); rfill(W / 2 - 25, y + 12, 50, 6, 3); return y + 18; }
static int sheetTitle(int y, const Font& t, bool draw = true) { // what the sheet is about: a task or a file has its whole name, in up to three lines
  if (ink(M.title, t).r <= IN) { if (draw) ui::putf({G, (i16)y, IN, t.cap}, M.title, t); return t.cap; } return para(G, y, IN, 3, M.title, t, 1, A_LEFT, draw);
}

// ---- the keyboard, laid out as KindleOS's: 10, 9 and 7 letters, every row in the middle, Shift and Delete beside the last seven.
// Upright: keys of 44 with gaps of 8, and 8 to the edges: 10 x 44 + 9 x 8 = 9 x 44 + 8 x 8 + 2 x 26 = 7 x 44 + 6 x 8 + 2 x (70 + 8) = 512. Turned, the same with keys of 56.
enum { KF_CHAR, KF_SHIFT, KF_DEL, KF_PAGE, KF_SPACE, KF_ENTER, KF_DONE }; struct KKey { i16 x, w; u8 row, fn; u32 cp; };
constexpr int KG = 8, KH = 48; static int KU, KM, KSIDE, KY, KS; // KM: from the edge to the first key; KS: the line over the keyboard, the words that fit stand under it
static KKey KK[40]; static int nKK;
static const char* const ROWS[3][3] = {{"qwertyuiop", "asdfghjkl", "zxcvbnm"}, {"1234567890", "-/:;()$&@\"", ".,?!'"}, {"[]{}#%^*+=", "_\\|~<>€£¥•", ".,?!'"}};
static const char* const ALTS[] = {"aàáâãäåæ", "cç", "eèéêë", "iìíîï", "nñ", "oòóôõöøœ", "sß", "uùúûü", "yÿ", "-–—", "'‘’", "\"“”„«»", ".…", "?¿", "!¡", "0°", "$€£¥", "&§"};
static u32 upper(u32 c) { return (c >= 'a' && c <= 'z') || (c >= 0xe0 && c <= 0xfe && c != 0xf7) ? c - 32 : c == 0x153 ? 0x152 : c; }
static void layKeys() {
  KU = (W - 11 * KG) / 10 & ~1; KM = (W - 10 * KU - 9 * KG) / 2; KSIDE = (3 * KU + KG) / 2; KY = KEYS - KG - 4 * KH - 3 * KG; KS = KY - 58; // three letters and half a gap on each side, whatever the page
  nKK = 0; auto put = [&](int x, int w, int row, int fn, u32 cp) { KK[nKK++] = {(i16)x, (i16)w, (u8)row, (u8)fn, cp}; return x + w + KG; };
  for (int r = 0; r < 2; r++) { const char* p = ROWS[KB.page][r]; int n = 0; for (const char* q = p; *q; n++) utf8(q); int x = (W - n * KU - (n - 1) * KG) / 2; while (*p) x = put(x, KU, r + 1, KF_CHAR, utf8(p)); }
  const char* p = ROWS[KB.page][2]; int n = len(p), w = n == 7 ? KU : (7 * KU + 2 * KG) / 5, side = (W - 2 * KM - 2 * KG - n * w - (n - 1) * KG) / 2, x = put(KM, side, 3, KB.page ? KF_PAGE : KF_SHIFT, KB.page == 1 ? 2 : 1); while (*p) x = put(x, w, 3, KF_CHAR, utf8(p)); put(x, side, 3, KF_DEL, 0);
  bool abc = !KB.page; int sp = W - 2 * KM - 2 * KSIDE - 2 * KG - (abc ? 2 * (KU + KG) : 0) - (KB.lines ? KSIDE + KG : 0); x = put(KM, KSIDE, 4, KF_PAGE, abc ? 1 : 0); if (abc) x = put(x, KU, 4, KF_CHAR, KB.raw ? '/' : ','); x = put(x, sp, 4, KF_SPACE, ' '); if (abc) x = put(x, KU, 4, KF_CHAR, '.'); if (KB.lines) x = put(x, KSIDE, 4, KF_ENTER, '\n'); put(x, KSIDE, 4, KF_DONE, 0);
}
static u32 shown(u32 c) { return !KB.page && KB.shift ? upper(c) : c; }
static const char* altsOf(const KKey& k) { if (k.fn != KF_CHAR) return nullptr; for (const char* a : ALTS) if ((u8)a[0] == k.cp) return a + 1; return nullptr; }
static int nearest(int row, int x) { int best = 0, d = 1 << 20; for (int i = 0; i < nKK; i++) if (KK[i].row == row) { int q = iabs(2 * KK[i].x + KK[i].w - x); if (q < d) d = q, best = i; } return best; } // x in half pixels
static void toPage(int p) { KKey was = KK[KB.cur]; KB.page = (u8)p; layKeys(); KB.cur = (u8)nearest(was.row, 2 * was.x + was.w); }
static bool wordCh(u8 c) { return (c | 32) >= 'a' && (c | 32) <= 'z' ? true : c >= 0x80 || c == '\''; }
static int prefix() { int k = KB.at; while (k > 0 && wordCh((u8)KB.s[k - 1])) k--; return KB.at - k; }
static void suggest() {
  KB.nsug = 0; if (KB.raw || hal_ble() == 2 || (KB.at < KB.n && wordCh((u8)KB.s[KB.at]))) return; int p = prefix(); if (p < 1 || p > 20) return; const char* pre = KB.s + KB.at - p; auto offer = [&](const char* w, int n) { if (KB.nsug >= 3 || n <= p || n > 22) return; for (int i = 0; i < p; i++) if (low(w[i]) != low(pre[i])) return; Str<24> o; o.add(w, n); for (int i = 0; i < p; i++) o.s[i] = pre[i]; for (int i = 0; i < KB.nsug; i++) if (eqi(KB.word[i], o)) return; KB.word[KB.nsug++] = o; };
  for (int i = 0, a = 0; i <= KB.at - p; i++) if (i == KB.at - p || !wordCh((u8)KB.s[i])) { if (i - a > 3) offer(KB.s + a, i - a); a = i + 1; } // words already written here come first
  for (const char* w = WORDS; *w;) { int n = 0; while (w[n] && w[n] != ' ') n++; offer(w, n); w += n; while (*w == ' ') w++; }
}
static void write_(const char* t, bool lines, Got cb, bool raw) { M.kind = M_ASK; titled(t); M.got = cb; KB.at = KB.n; KB.top = 0; KB.goal = -1; KB.lines = lines; KB.raw = raw; KB.fresh = KB.newer = false; KB.warned = 0; KB.sug = KB.page = KB.alt = 0; KB.onSug = false; KB.shift = !KB.n && !raw; layKeys(); KB.cur = (u8)nearest(2, W); KB.wx = (i16)W; suggest(); }
void ui::ask(const char* t, const char* start, bool lines, Got cb, bool raw, int max) { own.set(start); KB.s = own.s; KB.n = own.n; KB.cap = max ? lo(hi(max, own.n) + 1, (int)sizeof own.s) : (int)sizeof own.s; write_(t, lines, cb, raw); }
void ui::edit(const char* t, char* text, int cap, Got cb) { KB.s = text; KB.n = len(text); KB.cap = cap; write_(t, true, cb, false); }
void ui::draft(int how) { // never an address or a password (raw), and nothing as short as a name: that is written again sooner than it is found
  if (M.kind != M_ASK) { if (KB.kept) KB.kept = false, hal_remove(DRAFT); return; }
  if (how && KB.fresh && KB.newer && !KB.raw && KB.n >= (KB.lines ? 8 : 24) && hal_card()) { hal_mkdir(BASE); if (writeAll(DRAFT, KB.s, KB.n)) KB.newer = false, KB.kept = true; } if (how == 2) KB.kept = false;
}
static bool insert(const char* t, int k) { if (KB.n + k >= KB.cap) { ui::toast("That is all it holds"); return false; } memmove(KB.s + KB.at + k, KB.s + KB.at, KB.n - KB.at + 1); memcpy(KB.s + KB.at, t, k); KB.n += k; KB.at += k; KB.goal = -1; KB.fresh = KB.newer = true; return true; }
static int before(int at) { if (at > 0) at--; while (at > 0 && ((u8)KB.s[at] & 0xc0) == 0x80) at--; return at; }
static int after(int at) { if (at < KB.n) at++; while (at < KB.n && ((u8)KB.s[at] & 0xc0) == 0x80) at++; return at; }
static void cut(int a, int b) { memmove(KB.s + a, KB.s + b, KB.n - b + 1); KB.fresh = KB.fresh || b > a; KB.newer = KB.newer || b > a; KB.n -= b - a; KB.at = a; KB.goal = -1; }
static int wordBack(int k) { while (k > 0 && (u8)KB.s[k - 1] <= ' ') k--; while (k > 0 && (u8)KB.s[k - 1] > ' ') k--; return k; }
static int wordOn(int k) { while (k < KB.n && (u8)KB.s[k] > ' ') k++; while (k < KB.n && (u8)KB.s[k] <= ' ') k++; return k; }
// the lines as they stand on the page: fn(number, where it starts, how much is seen, where the next one starts)
template <class Fn> static int eachLine(Fn fn) { const Font& f = font(T_BODY); int a = 0, i = 0, nx; for (;; i++) { int e = lineEnd(KB.s + a, f, IN - 8, &nx); bool last = a + nx >= KB.n; if (last && nx && KB.s[KB.n - 1] == '\n') { fn(i, a, e, KB.n); fn(i + 1, KB.n, 0, KB.n); return i + 2; } if (last) { fn(i, a, KB.n - a, KB.n); return i + 1; } fn(i, a, e, a + nx); a += nx; } }
static int lineOf(int at, int* start, int* n) { int l = 0; *n = eachLine([&](int i, int a, int, int) { if (a <= at) l = i, *start = a; }); return l; }
static void upDown(int d) { int st, n, l = lineOf(KB.at, &st, &n), to = l + d; const Font& f = font(T_BODY); if (KB.goal < 0) KB.goal = width(KB.s + st, f, KB.at - st); if (to < 0) { KB.at = 0; return; } if (to >= n) { KB.at = KB.n; return; } int g = KB.goal; eachLine([&](int i, int a, int e, int) { if (i != to) return; int k = a; while (k < a + e) { int q = after(k); if (width(KB.s + a, f, q - a) > g + 6) break; k = q; } KB.at = k; }); KB.goal = g; }
static void drawCaret(int st, int base, const Font& f) { // between two letters it stands in the middle of the gap: on a letter it would be read as a part of it
  const int at = KB.at, cx = G + width(KB.s + st, f, at - st); const bool a = at > st && (u8)KB.s[at - 1] > ' ', b = at < KB.n && (u8)KB.s[at] > ' '; const int l = a ? G + ink(KB.s + st, f, at - st).r : 0, r = b ? cx + ink(KB.s + at, f, after(at) - at).l : 0, w = a && b && r - l < 5 ? 2 : 3;
  gfx::fill(lo(a && b ? l + (r - l - w) / 2 : a ? l + 3 : b ? r - 5 : cx, W - G - 3), base - f.cap - 4, w, f.cap + 10); }
static void drawText(int bottom) { // as many lines as fit, with the one that is written on among them
  const int top = TOP + MD; const Font& f = font(T_BODY); int p = pitch(f), max = hi(1, (bottom - 20 - top - f.cap) / p + 1), st = 0, n, cl = lineOf(KB.at, &st, &n); KB.top = clamp(KB.top, cl - max + 1, cl); KB.top = clamp(KB.top, 0, hi(0, n - max)); if (KB.top) dots(G, top - 12, IN); drawCaret(st, top + f.cap + (cl - KB.top) * p, f);
  eachLine([&](int i, int a, int e, int) { if (i < KB.top || i >= KB.top + max || !e) return; int base = top + f.cap + (i - KB.top) * p; if (KB.s[a + e - 1] == '\n') e--; if (!e) return; text(KB.s + a, G, base, f, 1, e); Ink k = ink(KB.s + a, f, e); if (k.r > k.l) probeAdd(PR_TEXT, 0, {G, (i16)(base - f.cap), (i16)IN, f.cap}, base, f.cap, {(i16)(G + k.l), (i16)(base - f.cap), (i16)(k.r - k.l), f.cap}); });
  if (KB.top + max < n) scroll(KB.top, max, n, TOP, bottom);
}
static int words() { int n = 0; bool in = false; for (int i = 0; i < KB.n; i++) { bool c = (u8)KB.s[i] > ' '; n += c && !in; in = c; } return n; }
static void drawKeyboard() {
  clear(); if (hal_ble() == 2) { S48 s; if (KB.lines) s.num(words()).add(words() == 1 ? " word" : " words"); page(M.title, s); drawText(KEYS); keys("Cancel", "Done", IC_LEFT, IC_RIGHT, KB.lines && KB.n ? 1 : 0); return; } // a real keyboard: the whole page is for the words
  { KKey was = KK[KB.cur]; int w = KU; layKeys(); if (w != KU) KB.cur = (u8)nearest(was.row, W), KB.wx = (i16)W; } page(M.title); drawText(KS); gfx::fill(0, KS, W, 2);
  for (int i = 0; i < 3; i++) { if (i) vdots(W * i / 3, KS + 14, 26); if (i >= KB.nsug) continue; bool on = KB.onSug && KB.sug == i; if (on) rfill(W * i / 3 + KG, KS + 8, W / 3 - 2 * KG, 38, R_ROW); putf({(i16)(W * i / 3 + 14), (i16)(KS + 2), (i16)(W / 3 - 28), 50}, KB.word[i], F_b22, !on, A_MID); } dots(0, KY - 6, W);
  for (int i = 0; i < nKK; i++) {
    const KKey& k = KK[i]; Rect b = {k.x, (i16)(KY + (k.row - 1) * (KH + KG)), k.w, KH}; bool on = !KB.onSug && KB.cur == i; if (on) rfill(b.x, b.y, b.w, b.h, R_ROW); else rframe(b.x, b.y, b.w, b.h, R_ROW, 2);
    int ic = k.fn == KF_SHIFT ? (KB.shift == 2 ? IC_SHIFT_LOCK : IC_SHIFT) : k.fn == KF_DEL ? IC_BACKSPACE : k.fn == KF_ENTER ? IC_ENTER : 0;
    if (ic) { gfx::icon(ic, 28, 2 * b.x + b.w, 2 * b.y + b.h, !on); probeAdd(PR_BOX, PF_MIDX | PF_MIDY | PF_ICON, b, 0, 0, iconInk(ic, 28, 2 * b.x + b.w, 2 * b.y + b.h)); }
    else if (k.fn == KF_CHAR) { Str<8> t; t.uni(shown(k.cp)); putf(b, t, F_b30, !on, A_MID); } else putf(b, k.fn == KF_PAGE ? (k.cp == 0 ? "ABC" : k.cp == 1 ? "123" : "#+=") : k.fn == KF_SPACE ? "Space" : "Done", F_b22, !on, A_MID, false);
  }
  if (KB.alt) { // held: the letter's other forms, over it
    const KKey& k = KK[KB.cur]; const char* a = altsOf(k); int m = 0; for (const char* q = a; *q; m++) utf8(q); int w = m * KU + (m + 1) * KG, x = clamp(k.x + (k.w - w) / 2, KG, W - KG - w), y = KY + (k.row - 1) * (KH + KG) - KH - 3 * KG; probeCover({(i16)(x - 4), (i16)(y - 4), (i16)(w + 8), KH + 2 * KG + 8}); rfill(x - 4, y - 4, w + 8, KH + 2 * KG + 8, R_CARD + 4, 0); rframe(x, y, w, KH + 2 * KG, R_CARD, 3);
    for (int i = 0; i < m; i++) { Rect b = {(i16)(x + KG + i * (KU + KG)), (i16)(y + KG), KU, KH}; bool on = KB.alt == i + 1; if (on) rfill(b.x, b.y, b.w, b.h, R_ROW); Str<8> t; t.uni(shown(utf8(a))); putf(b, t, F_b30, !on, A_MID); }
  }
  keys(KB.alt ? Hint("Back") : KB.n ? Hint("Delete", IC_BACKSPACE) : Hint("Cancel"), "Type", IC_LEFT, IC_RIGHT, KB.alt ? 0 : 1 | (!KB.onSug && (altsOf(KK[KB.cur]) || KK[KB.cur].fn == KF_DEL) ? 2 : 0));
}
static void type(u32 c) { char b[4]; int k = putUtf8(b, shown(c)); if (!insert(b, k)) return; if (KB.shift == 1) KB.shift = 0; if (c == ' ') { if (KB.page) toPage(0); if (!KB.raw && !KB.shift && KB.at > 1 && find(".!?", KB.s[KB.at - 2]) >= 0) KB.shift = 1; } }
static void chop() { cut(before(KB.at), KB.at); if (!KB.n && !KB.raw && !KB.shift) KB.shift = 1; suggest(); if (!KB.nsug) KB.onSug = false; }
static void finish() { int a = 0; while (KB.n && (u8)KB.s[KB.n - 1] <= ' ') KB.s[--KB.n] = 0; while ((u8)KB.s[a] && (u8)KB.s[a] <= ' ' && !KB.lines) a++; if (!KB.s[a]) { ui::toast("Nothing written yet"); KB.at = lo(KB.at, KB.n); return; } M.kind = M_NONE; M.got(KB.s + a); }
static bool keyKeyboard(Key k, Press p) {
  if (k == K_BACK && KB.n && KB.fresh && !KB.alt && (p == P_LONG || (hal_ble() == 2 && KB.lines))) { // what was written goes only when it is said twice: one would hold Back to delete faster, too
    if (p == P_LONG && KB.warned && hal_ms() - KB.warned < 8000) M.kind = M_NONE; else { KB.warned = hi((u32)1, hal_ms()); toast(p == P_LONG ? "Hold Back again to throw it away" : "Hold Back to throw it away"); } return true; }
  if (hal_ble() == 2) { if (k == K_BACK) M.kind = M_NONE; else if (k == K_OK) finish(); else if (k == K_LEFT) KB.at = before(KB.at), KB.goal = -1; else if (k == K_RIGHT) KB.at = after(KB.at), KB.goal = -1; else upDown(k == K_UP ? -1 : 1); return true; }
  const KKey q = KK[KB.cur];
  if (KB.alt) { const char* a = altsOf(q); int m = 0; for (const char* c = a; *c; m++) utf8(c); if (k == K_LEFT) KB.alt = (u8)(KB.alt == 1 ? m : KB.alt - 1); else if (k == K_RIGHT) KB.alt = (u8)(KB.alt == m ? 1 : KB.alt + 1); else if (k == K_OK) { u32 c = 0; for (int i = 0; i < KB.alt; i++) c = utf8(a); KB.alt = 0; type(c); suggest(); } else KB.alt = 0; return true; }
  if (k == K_BACK) { if (p == P_LONG || !KB.n) { M.kind = M_NONE; return true; } if (KB.at) chop(); return true; }
  if (k == K_LEFT || k == K_RIGHT) { int d = k == K_LEFT ? -1 : 1; if (KB.onSug) { KB.sug = (u8)((KB.sug + d + KB.nsug) % hi(1, (int)KB.nsug)); KB.wx = (i16)(W * (2 * KB.sug + 1) / 3); return true; } int c = KB.cur; do c = (c + d + nKK) % nKK; while (KK[c].row != q.row); KB.cur = (u8)c; KB.wx = (i16)(2 * KK[c].x + KK[c].w); return true; }
  if (k == K_UP || k == K_DOWN) { int d = k == K_UP ? -1 : 1, r = ((KB.onSug ? 0 : q.row) + d + 5) % 5; if (r == 0 && !KB.nsug) r = d < 0 ? 4 : 1; KB.onSug = r == 0; if (r == 0) KB.sug = (u8)clamp(KB.wx * 3 / (2 * W), 0, KB.nsug - 1); else KB.cur = (u8)nearest(r, KB.wx); return true; }
  if (KB.onSug) { if (p == P_LONG) return true; int n = prefix(); Str<28> w(KB.word[KB.sug]); w.ch(' '); if (KB.n - n + w.n < KB.cap) { cut(KB.at - n, KB.at); insert(w, w.n); } KB.onSug = false; suggest(); return true; }
  if (p == P_LONG) { if (altsOf(q)) KB.alt = 1; else if (q.fn == KF_DEL) { cut(wordBack(KB.at), KB.at); suggest(); } return true; }
  switch (q.fn) {
    case KF_SHIFT: KB.shift = (u8)((KB.shift + 1) % 3); return true; case KF_DEL: if (KB.at) chop(); return true; case KF_PAGE: toPage((int)q.cp); return true; case KF_ENTER: insert("\n", 1); if (!KB.shift) KB.shift = 1; suggest(); return true;
    case KF_DONE: finish(); return true; default: type(q.cp); suggest(); return true; }
}
// ---- from a keyboard over Bluetooth
void ui::typed(u32 c) { if (M.kind != M_ASK) return; char b[4]; if (c == '\n' && !KB.lines) { finish(); return; } insert(b, putUtf8(b, c)); }
bool ui::typedNav(int u, bool ctrl) { // the keys that write nothing, by their USB numbers
  if (M.kind != M_ASK) return false; int st, n; switch (u) {
    case 0x28: case 0x58: if (ctrl || !KB.lines) finish(); else insert("\n", 1); break; case 0x29: if (KB.lines && KB.n) finish(); else M.kind = M_NONE; break; // Esc keeps a note, and leaves a name as it was
    case 0x2a: if (KB.at) cut(ctrl ? wordBack(KB.at) : before(KB.at), KB.at); break; case 0x4c: if (KB.at < KB.n) cut(KB.at, ctrl ? wordOn(KB.at) : after(KB.at)); break; case 0x2b: insert("  ", 2); break;
    case 0x50: KB.at = ctrl ? wordBack(KB.at) : before(KB.at); KB.goal = -1; break; case 0x4f: KB.at = ctrl ? wordOn(KB.at) : after(KB.at); KB.goal = -1; break; case 0x52: upDown(-1); break; case 0x51: upDown(1); break; case 0x4b: for (int i = 0; i < 8; i++) upDown(-1); break; case 0x4e: for (int i = 0; i < 8; i++) upDown(1); break;
    case 0x4a: KB.goal = -1; if (ctrl) KB.at = 0; else { lineOf(KB.at, &st, &n); KB.at = st; } break; case 0x4d: KB.goal = -1; if (ctrl) KB.at = KB.n; else { int l = lineOf(KB.at, &st, &n); eachLine([&](int i, int a, int e, int) { if (i == l) KB.at = a + e; }); } break; default: return false; }
  return true;
}
#ifdef X3_PROBE // what stands in the field, and where the next letter goes
extern "C" __attribute__((export_name("t_row"))) int t_row() { return rowHigh(1); }
extern "C" __attribute__((export_name("t_menu"))) int t_menu(int i) { return M.kind == M_MENU && i <= M.item[M.sel].n ? (u8)M.item[M.sel].s[i] : 0; } // the line of the menu that is chosen
extern "C" __attribute__((export_name("t_text"))) const char* t_text() { return M.kind == M_ASK ? KB.s : ""; }
extern "C" __attribute__((export_name("t_at"))) int t_at() { return KB.at; }
#endif
#ifdef X3_PROBE // what a person sees: 0 the page, 1 shift, 2 the row (0 the words), 3 the letter under the cursor or 1..6 for the others
extern "C" __attribute__((export_name("t_kb"))) int t_kb(int w) { const KKey& k = KK[KB.cur]; return w == 0 ? KB.page : w == 1 ? KB.shift : w == 2 ? (KB.onSug ? 0 : k.row) : k.fn == KF_CHAR ? (int)shown(k.cp) : k.fn; }
#endif
void ui::pill(const char* s, int y, bool up) { // one line, or two when the words need them. y: its top, or its foot when it stands on something
  const Font& f = font(T_SMALLB); const int one = S.big ? 60 : 54, need = ink(s, f).r, most = IN - 48; const bool two = need > most; int in = lo(most, need), th = 0;
  if (two) { th = para(0, 0, in, 2, s, f, 0, A_MID, false); while (in > 200 && para(0, 0, in - 8, 3, s, f, 0, A_MID, false) <= th) in -= 8; } // as narrow as two lines can be: then both are about as long
  const int w = in + 48, h = two ? th + one - f.cap : one, x = (W - w) / 2; if (up) y -= h;
  probeCover({(i16)(x - 4), (i16)(y - 4), (i16)(w + 8), (i16)(h + 8)}); gfx::rfill(x - 4, y - 4, w + 8, h + 8, R_CARD + 4, 0); rfill(x, y, w, h, R_CARD);
  if (two) para(x + 24, y + (h - th) / 2, in, 2, s, f, 0, A_MID); else putf({(i16)(x + 20), (i16)y, (i16)(w - 40), (i16)h}, s, f, 0, A_MID);
}
void ui::drawModal(bool toastOnly) { if (gfx::turn && !toastOnly && modal() && W == CW) gfx::stand(gfx::turn, true); /* over a page without keys it has them all the same */
  const Font &t = font(T_TITLE), &b = font(T_BODY);
  if (toastOnly) {}
  else if (M.kind == M_ASK) drawKeyboard();
  else if (M.kind == M_PICK) { clear(); page(M.title); if (PL.n) PL.draw(); listKeys(PL.n ? Hint("Choose") : Hint(), 0, PL.n); }
  else if (M.kind == M_MENU) {
    const int tt = sheetTitle(0, t, false);
    int rh = rowHigh(1), room = lo((int)M.n, lo(9, (KEYS - TOP - 70 - tt) / rh)), h = 18 + 20 + tt + 18 + room * rh + 14; if (M.sel < M.top) M.top = M.sel; if (M.sel >= M.top + room) M.top = (u8)(M.sel - room + 1); if (M.top + room > M.n) M.top = (u8)(M.n - room);
    int y = sheetTop(h) + 20; y += sheetTitle(y, t) + 18; const Font& f = font(T_BODY);
    for (int i = M.top; i < M.top + room; i++, y += rh) { bool on = i == M.sel; if (on) rfill(SM, y + 1, W - 2 * SM, rh - 2, R_ROW); else if (i > M.top && i - 1 != M.sel) dots(G, y - 1, IN); int x = G; if (M.hasIcons && M.icons[i]) { gfx::icon(M.icons[i], 36, 2 * G + 36, 2 * y + rh, !on); probeAdd(PR_BOX, PF_MIDY | PF_ICON, {G, (i16)y, 36, (i16)rh}, 0, 0, iconInk(M.icons[i], 36, 2 * G + 36, 2 * y + rh)); } if (M.hasIcons) x += 54; putf({(i16)x, (i16)y, (i16)(W - G - x), (i16)rh}, M.item[i], f, !on); }
    if (room < M.n) scroll(M.top, room, M.n, y - room * rh, y);
    keys("Back", "Choose", IC_UP, IC_DOWN);
  } else if (M.kind == M_CONFIRM || M.kind == M_TELL) {
    int th = para(G, 0, IN, 7, M.text, b, 1, A_EVEN, false), y = sheetTop(18 + 20 + sheetTitle(0, t, false) + 20 + th + 30) + 20; y += sheetTitle(y, t) + 20; para(G, y, IN, 7, M.text, b, 1, A_EVEN); if (M.kind == M_TELL) keys("Back", "Fine", Hint(), Hint()); else keys("No", M.yes.s, Hint(), Hint());
  } else if (M.kind == M_AMOUNT) {
    int y = sheetTop(18 + 20 + sheetTitle(0, t, false) + 36 + 40 + 32 + 18 + 34) + 20; y += sheetTitle(y, t) + 36; S48 s; if (M.fmt) M.fmt(M.v, s); else s.num(M.v); putf({G, (i16)y, IN, 40}, s, F_b56, 1, A_MID); y += 40 + 32; bar({G, (i16)y, IN, 18}, M.v - M.lo, M.hi - M.lo); keys("Back", "Set", IC_MINUS, IC_PLUS);
  }
  if (toastText.n) pill(toastText, (!toastOnly && M.kind == M_ASK && hal_ble() != 2 ? KS : KEYS - (modal() ? 0 : strip)) - 20, true); // over the keyboard, not on its keys
}
bool ui::keyModal(Key k, Press p) {
  if (toastText.n) toastText.clear(); if (M.kind == M_NONE) return false; if (M.kind == M_ASK) return keyKeyboard(k, p); if (k == K_BACK) { M.kind = M_NONE; return true; }
  if (M.kind == M_PICK) { if (k == K_OK) { if (PL.n) { M.kind = M_NONE; M.pick(PL.sel); } } else PL.key(k); }
  else if (M.kind == M_MENU) { if (k == K_UP || k == K_LEFT) M.sel = (u8)((M.sel + M.n - 1) % M.n); else if (k == K_DOWN || k == K_RIGHT) M.sel = (u8)((M.sel + 1) % M.n); else if (k == K_OK) { M.kind = M_NONE; M.pick(M.sel); } }
  else if (M.kind == M_CONFIRM || M.kind == M_TELL) { if (k == K_OK) { bool c = M.kind == M_CONFIRM; M.kind = M_NONE; if (c) M.pick(1); } }
  else if (M.kind == M_AMOUNT) { if (k == K_LEFT || k == K_DOWN) M.v = hi(M.lo, M.v - M.step); else if (k == K_RIGHT || k == K_UP) M.v = lo(M.hi, M.v + M.step); else if (k == K_OK) { M.kind = M_NONE; M.pick(M.v); } }
  return true;
}
