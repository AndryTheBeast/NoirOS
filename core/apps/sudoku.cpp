// Sudoku. Each one is made here, when it is asked for, and has one solution only: Easy and Normal can be done by looking alone, the others need notes.
#include "games.h"
using namespace gfx; using namespace ui;
enum { EASY, NORMAL, HARD, EXPERT, LEVELS_ }; static const char* const LEVEL[LEVELS_] = {"Easy", "Normal", "Hard", "Expert"}; static const u8 GIVE[LEVELS_] = {40, 33, 28, 24}; static const char* const FILE = "/x3os/sudoku.txt";
struct Work { u16 r[9], c[9], b[9], left[81]; u8 cell[81], v[81]; }; struct Undo { u8 at, v; u16 note; };
struct Sd { u8 v[81], sol[81], wrong[81]; bool give[81]; u16 note[81]; u8 x, y, level, pad, d, hints, uns; bool on, done; Watch t; Undo un[48]; List l; Work w; }; static Sd& D() { return os::mem<Sd>(); } // pad: a digit is being chosen; d: which, 0 to 8 to put in, 9 to 17 to note
static int boxOf(int i) { return i / 27 * 3 + i % 9 / 3; } static int bits(u32 m) { int n = 0; for (; m; m &= m - 1) n++; return n; } static int lowest(u32 m) { int n = 0; while (!(m & 1)) m >>= 1, n++; return n; }

// ---- making one
static void put(Work& w, int i, int d, bool in) { const u16 m = (u16)(1 << d); u16* const q[3] = {&w.r[i / 9], &w.c[i % 9], &w.b[boxOf(i)]}; for (u16* p : q) *p = (u16)(in ? *p | m : *p & ~m); w.v[i] = (u8)(in ? d + 1 : 0); }
static u16 may(const Work& w, int i) { return (u16)(511 & ~(w.r[i / 9] | w.c[i % 9] | w.b[boxOf(i)])); }
static void start(Work& w, const u8* v) { blank(w); for (int i = 0; i < 81; i++) if (v[i]) put(w, i, v[i] - 1, true); }
static bool plain(const u8* v) { // looking alone is enough: a place that takes one digit only, or a digit that has one place only
  Work& w = D().w; start(w, v); int open = 0; for (int i = 0; i < 81; i++) open += !w.v[i]; for (bool more = true; more && open;) { more = false; for (int i = 0; i < 81; i++) if (!w.v[i]) { const u16 m = may(w, i); if (!m) return false; if (!(m & (m - 1))) put(w, i, lowest(m), true), open--, more = true; }
    for (int u = 0; u < 27; u++) { u16 once = 0, twice = 0; auto at = [&](int k) { return u < 9 ? u * 9 + k : u < 18 ? k * 9 + u - 9 : (u - 18) / 3 * 27 + (u - 18) % 3 * 3 + k / 3 * 9 + k % 3; }; for (int k = 0; k < 9; k++) if (const int i = at(k); !w.v[i]) { const u16 m = may(w, i); twice |= once & m; once |= m; } once &= (u16)~twice; for (int k = 0; once && k < 9; k++) if (const int i = at(k); !w.v[i]) if (const u16 m = (u16)(may(w, i) & once)) { put(w, i, lowest(m), true); once &= (u16)~m; open--; more = true; } } }
  return !open;
}
static int solutions(const u8* v) { // 0, 1, or 2 for more than one: every way is tried, the place with the fewest digits first. What takes too long counts as more than one
  Work& w = D().w; start(w, v); int deep = 0, found = 0; for (int steps = 0; steps < 500; steps++) { int best = -1, few = 10; for (int i = 0; i < 81 && few > 1; i++) if (!w.v[i]) if (const int n = bits(may(w, i)); n < few) few = n, best = i; if (best < 0) { if (++found == 2) return 2; } else if (few) w.cell[deep] = (u8)best, w.left[deep++] = may(w, best);
    while (deep) { const int i = w.cell[deep - 1]; if (w.v[i]) put(w, i, w.v[i] - 1, false); u16& m = w.left[deep - 1]; if (m) { const int d = lowest(m); m &= (u16)(m - 1); put(w, i, d, true); break; } deep--; } if (!deep) return found; } return 2;
}
static void deal(int* a, int n) { for (int i = n - 1; i > 0; i--) swap(a[i], a[hal_dice() % (u32)(i + 1)]); }
static void make(int level) {
  Sd& g = D(); const u8 x = 4, y = 4; const i16 sel = g.l.sel; for (int go = 0; go < 4; go++) {
    int name[9], rows[9], cols[9], order[41]; auto lines = [](int* o) { int b[3] = {0, 1, 2}; deal(b, 3); for (int i = 0; i < 3; i++) { int k[3] = {0, 1, 2}; deal(k, 3); for (int j = 0; j < 3; j++) o[i * 3 + j] = b[i] * 3 + k[j]; } }; for (int i = 0; i < 9; i++) name[i] = i + 1; for (int i = 0; i < 41; i++) order[i] = i; deal(name, 9); lines(rows); lines(cols); deal(order, 41); const bool lie = hal_dice() & 1;
    for (int i = 0; i < 81; i++) { const int r = rows[lie ? i % 9 : i / 9], c = cols[lie ? i / 9 : i % 9]; g.v[i] = g.sol[i] = (u8)name[(3 * (r % 3) + r / 3 + c) % 9]; }
    int left = 81; for (int i : order) { const int j = 80 - i; if (left - (i == j ? 1 : 2) < GIVE[level]) continue; const u8 a = g.v[i], b = g.v[j]; g.v[i] = g.v[j] = 0; if (level < HARD ? plain(g.v) : solutions(g.v) == 1) left -= i == j ? 1 : 2; else g.v[i] = a, g.v[j] = b; } // two that face each other go together: it looks better
    if (level < HARD || !plain(g.v)) break; } // a hard one that looking alone solves is none
  for (int i = 0; i < 81; i++) g.give[i] = g.v[i] != 0, g.note[i] = 0, g.wrong[i] = 0; g.x = x; g.y = y; g.level = (u8)level; g.pad = g.d = g.hints = g.uns = 0; g.on = true; g.done = false; g.t = Watch(); g.t.ms = 0; g.t.on(); g.l.sel = sel;
}
// ---- the card
static bool right() { Sd& g = D(); for (int i = 0; i < 81; i++) if (g.v[i] != g.sol[i]) return false; return true; }
static void load() {
  Sd& g = D(); Lines in(FILE); static char l[300]; if (!in.ok() || !in.next(l, sizeof l)) return; int v[3] = {}; { const char* p = l; for (int& k : v) { int u; k = toInt(p, &u); p += u; if (*p == ' ') p++; } } if (!in.next(l, sizeof l) || len(l) < 81) return; for (int i = 0; i < 81; i++) { const char c = l[i]; g.give[i] = c >= 'a' && c <= 'i'; g.v[i] = (u8)(g.give[i] ? c - 'a' + 1 : c >= '1' && c <= '9' ? c - '0' : 0); }
  if (!in.next(l, sizeof l) || len(l) < 81) return; for (int i = 0; i < 81; i++) { g.sol[i] = (u8)(l[i] - '0'); if (l[i] < '1' || l[i] > '9' || (g.give[i] && g.v[i] != g.sol[i])) return; } start(g.w, g.sol); for (int i = 0; i < 9; i++) if (g.w.r[i] != 511 || g.w.c[i] != 511 || g.w.b[i] != 511) return; // half a file is no game
  if (in.next(l, sizeof l) && len(l) >= 243) for (int i = 0; i < 81; i++) { int n = 0; for (int k = 0; k < 3; k++) n = n * 8 + (l[i * 3 + k] & 7); g.note[i] = (u16)n; } g.level = (u8)clamp(v[0], 0, LEVELS_ - 1); g.t.ms = (u32)clamp(v[1], 0, 999999) * 1000; g.hints = (u8)clamp(v[2], 0, 81); g.x = g.y = 4; g.on = !right();
}
static void levelRow(int i, Row& r) { r.title.set(LEVEL[i]); r.own = true; static const char* const SAY[LEVELS_] = {"Looking is enough", "Looking is enough, a little longer", "Notes help", "Notes, and patience"}; r.sub.set(SAY[i]); if (sc.sudoku[i]) r.val.set(timer::fmt(sc.sudoku[i])); r.end = E_GO; }
void sudokuOpen() { Sd& g = D(); load(); if (!g.on) { blank(g); g.l.sel = 0; } g.l.set(LEVELS_, levelRow); g.t.on(); }
void sudokuClose() {
  Sd& g = D(); if (!g.on || g.done) { if (exists(FILE)) hal_remove(FILE); return; } Str<1600>& o = lineOut.clear(); o.num(g.level).ch(' ').num(g.t.secs()).ch(' ').num(g.hints).ch('\n'); for (int i = 0; i < 81; i++) o.ch((char)(!g.v[i] ? '.' : (g.give[i] ? 'a' - 1 : '0') + g.v[i])); o.ch('\n'); rawLine(o, g.sol, 81); for (u16 n : g.note) o.ch((char)('0' + (n >> 6))).ch((char)('0' + (n >> 3 & 7))).ch((char)('0' + (n & 7))); o.ch('\n'); hal_mkdir(BASE); writeAll(FILE, o.s, o.n);
}
void sudokuState(S96& o) { if (hal_stat(FILE) == 0) o.set("One is begun"); else if (sc.sudokus) o.num(sc.sudokus).add(" solved"); }

// ---- the page
static bool twice(int i) { Sd& g = D(); for (int k = 0; k < 81; k++) if (k != i && g.v[k] == g.v[i] && (k / 9 == i / 9 || k % 9 == i % 9 || boxOf(k) == boxOf(i))) return true; return false; } // the same digit is in its line or its box
static void field(int x0, int y0, int C) {
  Sd& g = D(); const Font &fg = turn ? F_b30 : F_b34, &fo = turn ? F_r30 : F_r34; const int cur = g.y * 9 + g.x, same = g.done ? 0 : g.v[cur]; for (int k = 0; k <= 9; k++) { const int t = k % 3 ? 1 : 3; fill(x0 + k * C - t / 2, y0 - 1, t, 9 * C + 3); fill(x0 - 1, y0 + k * C - t / 2, 9 * C + 3, t); }
  for (int i = 0; i < 81; i++) { const int a = i % 9, b = i / 9, l = a % 3 ? 1 : 2, t = b % 3 ? 1 : 2; const Rect r = {x0 + a * C + l, y0 + b * C + t, C - l - ((a + 1) % 3 ? 0 : 1), C - t - ((b + 1) % 3 ? 0 : 1)}; const bool on = i == cur && !g.done; if (on) rfill(r.x + 3, r.y + 3, r.w - 6, r.h - 6, R_SMALL); else if (same && g.v[i] == same) rframe(r.x + 3, r.y + 3, r.w - 6, r.h - 6, R_SMALL, 2);
    if (g.v[i]) { S48 s; s.num(g.v[i]); putf(r, s, g.give[i] ? fg : fo, !on, A_MID, false); if (!g.give[i] && (g.wrong[i] || twice(i))) line(2 * r.x + 20, 2 * (r.y + r.h) - 22, 2 * (r.x + r.w) - 20, 2 * r.y + 22, 6, !on), probeAgain(); } // struck out: it can't stay
    else if (g.note[i]) { const Font& f = F_b18; const int w = r.w / 3, h = r.h / 3; for (int d = 0; d < 9; d++) if (g.note[i] >> d & 1) { S48 s; s.num(d + 1); const Ink k = ink(s, f); text(s, r.x + (r.w - 3 * w) / 2 + d % 3 * w + (w - k.r + k.l) / 2 - k.l, r.y + (r.h - 3 * h) / 2 + d / 3 * h + (h + f.cap) / 2, f, !on); } } }
}
static void padCell(const Rect& r, int d, bool note, const int* n) { Sd& g = D(); const bool on = g.pad && g.d == d + (note ? 9 : 0), have = note && g.note[g.y * 9 + g.x] >> d & 1; if (on) rfill(r.x, r.y, r.w, r.h, R_SMALL); else if (have) rframe(r.x, r.y, r.w, r.h, R_SMALL, 2); if (!note && n[d] == 9 && !on) { disc(2 * r.x + r.w, 2 * r.y + r.h, 5); return; } S48 s; s.num(d + 1); putf(r, s, note ? F_b22 : F_b34, !on, A_MID, false); }
void sudokuDraw() {
  Sd& g = D(); if (!g.on) { page("Sudoku", "how hard?"); g.l.draw(); listKeys("Start"); return; } int n[9] = {}, left = 0; for (u8 v : g.v) if (v) n[v - 1]++; else left++; S48 s; if (g.done) s.set("solved"); else s.add(LEVEL[g.level]).add(", ").num(left).add(" left"); page("Sudoku", s);
  if (turn) { const int C = 49, y0 = TOP + (KEYS - TOP - 9 * C) / 2, X = G + 9 * C + G; field(G, y0, C); Col c(X, W - X); if (g.done) { S96 l("In "); l.add(timer::fmt(g.t.secs())); const Font &b = font(T_BODYB), &f = font(T_BODY); const char* const say = "OK deals another one."; const int a = para(G, 0, IN, 4, l, b, 1, A_MID, false), h = a + 28 + para(G, 0, IN, 5, say, f, 1, A_MID, false), y = y0 + (9 * C - h) / 2; para(G, y, IN, 4, l, b, 1, A_MID); para(G, y + a + 28, IN, 5, say, f, 1, A_MID); } else { const int w = 64, h = 52, hn = 42, P = 8, x = (W - 3 * w - 2 * P) / 2, all = 3 * h + 2 * P + 30 + font(T_CAPS).cap + 11 + 14 + 3 * hn + 2 * P; int y = y0 + (9 * C - all) / 2; for (int d = 0; d < 9; d++) padCell({x + d % 3 * (w + P), y + d / 3 * (h + P), w, h}, d, false, n); y += 3 * h + 2 * P + 30; y = section(y, "Notes") + 14; for (int d = 0; d < 9; d++) padCell({x + d % 3 * (w + P), y + d / 3 * (hn + P), w, hn}, d, true, n); } }
  else { const int C = 53, x0 = (W - 9 * C) / 2, capH = font(T_CAPS).cap + 11, all = 9 * C + 22 + 54 + 20 + capH + 10 + 44; int y = TOP + (KEYS - TOP - all) / 2; field(x0, y, C); y += 9 * C + 22; if (g.done) { S96 l("Solved in "); l.add(timer::fmt(g.t.secs())); if (!g.hints && sc.sudoku[g.level] == g.t.secs()) l.add(", your best"); under(y - 22, l); } else { for (int d = 0; d < 9; d++) padCell({x0 + d * C + 2, y, C - 4, 54}, d, false, n); y += 54 + 20; y = section(y, "Notes") + 10; for (int d = 0; d < 9; d++) padCell({x0 + d * C + 2, y, C - 4, 44}, d, true, n); } }
  keys("Back", g.done ? "Again" : g.pad ? "This one" : "Choose", IC_LEFT, IC_RIGHT, g.done ? 0 : g.pad ? 0 : 2);
}
// ---- the keys
static void keep(int i) { Sd& g = D(); if (g.uns == COUNT(g.un)) memmove(g.un, g.un + 1, sizeof(Undo) * --g.uns); g.un[g.uns++] = {(u8)i, g.v[i], g.note[i]}; }
static void look() { Sd& g = D(); for (u8 v : g.v) if (!v) return; if (!right()) { toast("Something is not right yet"); return; } g.done = true; sc.sudokus++; const int s = g.t.secs(); u16& b = sc.sudoku[g.level]; if (!g.hints && (!b || s < b)) b = (u16)lo(s, 65535); ended(); }
static void choose() { Sd& g = D(); const int i = g.y * 9 + g.x, d = g.d % 9; keep(i); g.wrong[i] = 0; if (g.d >= 9) { g.v[i] = 0; g.note[i] ^= (u16)(1 << d); return; } g.v[i] = (u8)(g.v[i] == d + 1 ? 0 : d + 1); g.pad = 0; look(); } // the same digit once more takes it away
static void more() {
  static const char* const T[] = {"Undo", "Check it", "A hint", "Write all notes", "Another one"}; static const u8 I[] = {IC_UNDO, IC_CHECK, IC_LEAF, IC_EDIT, IC_AGAIN}; menu("Sudoku", T, COUNT(T), 0, [](int k) { Sd& g = D(); const int c = g.y * 9 + g.x;
    if (k == 0) { if (!g.uns) { toast("Nothing to undo"); return; } const Undo u = g.un[--g.uns]; g.v[u.at] = u.v; g.note[u.at] = u.note; g.wrong[u.at] = 0; g.x = (u8)(u.at % 9); g.y = (u8)(u.at / 9); }
    else if (k == 1) { int n = 0; for (int i = 0; i < 81; i++) n += g.wrong[i] = g.v[i] && g.v[i] != g.sol[i]; S96 s; if (n) s.num(n).add(n == 1 ? " is wrong" : " are wrong"); else s.set("All right so far"); toast(s); }
    else if (k == 2) { int i = c; if (g.v[i] == g.sol[i]) { i = -1; Work& w = g.w; start(w, g.v); int few = 10; for (int j = 0; j < 81; j++) if (g.v[j] != g.sol[j]) if (const int n = g.v[j] ? 0 : bits(may(w, j)); n < few) few = n, i = j; } if (i < 0) return; keep(i); g.v[i] = g.sol[i]; g.wrong[i] = 0; g.x = (u8)(i % 9); g.y = (u8)(i / 9); g.hints++; look(); }
    else if (k == 3) { start(g.w, g.v); for (int i = 0; i < 81; i++) if (!g.v[i]) g.note[i] = may(g.w, i); }
    else confirm("Another one?", "This one is thrown away.", "Start", [](int) { Sd& q = D(); q.on = false; }); }, I);
}
bool sudokuKey(Key k, Press p) {
  Sd& g = D(); if (!g.on) { if (k == K_BACK) return false; if (k == K_OK) { if (p == P_SHORT) { os::busy(); make(g.l.sel); } } else g.l.key(k); return true; } g.t.key(); if (g.done) { if (k == K_BACK) return false; if (k == K_OK) g.on = false, g.done = false; return true; }
  if (g.pad) { const int a = turn ? 3 : 9; if (k == K_BACK) g.pad = 0; else if (k == K_OK) choose(); else g.d = (u8)((g.d + (k == K_LEFT ? 17 : k == K_RIGHT ? 1 : k == K_UP ? 18 - a : a)) % 18); return true; }
  if (k == K_BACK) return false; if (k == K_OK) { if (p == P_LONG) more(); else if (g.give[g.y * 9 + g.x]) toast("This one is given"); else g.pad = 1; return true; } if (k == K_LEFT) g.x = (u8)((g.x + 8) % 9); else if (k == K_RIGHT) g.x = (u8)((g.x + 1) % 9); else if (k == K_UP) g.y = (u8)((g.y + 8) % 9); else if (k == K_DOWN) g.y = (u8)((g.y + 1) % 9); return true;
}
