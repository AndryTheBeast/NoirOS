// Games: the list, the best results, and 2048 and Mines. The others have files of their own. Each keeps its state on the card when it is left.
#include "games.h"
#include "../pet.h"
using namespace gfx; using namespace ui;
Scores sc; static const char* const SF = "/x3os/games.txt";
extern void sudokuOpen(), sudokuDraw(), sudokuClose(), sudokuState(S96&), nonoOpen(), nonoDraw(), nonoClose(), nonoState(S96&), sokoOpen(), sokoDraw(), sokoClose(), sokoState(S96&), revOpen(), revDraw(), revClose(), revState(S96&), mazeOpen(), mazeDraw(), mazeClose(), mazeState(S96&); extern bool sudokuKey(Key, Press), nonoKey(Key, Press), sokoKey(Key, Press), revKey(Key, Press), mazeKey(Key, Press);
static int nums(const char* p, int* v, int n) { int k = 0; while (k < n && (isDigit(*p) || *p == '-')) { int u; v[k++] = toInt(p, &u); p += u; if (*p == ' ') p++; } return k; }
static bool had; // the card was there when Games was opened, and gave all it holds: only then may anything be written over
static void loadScores() {
  blank(sc); Lines in(SF); had = hal_card() && (in.ok() || !exists(SF)); struct Row { char l[400]; int v[LEVEL_N]; }; Lent<Row> lent_; auto& l = lent_.t.l; auto& v = lent_.t.v; while (in.ok() && in.next(l, sizeof l)) { const int e = find(l, '='); if (e < 0) continue; l[e] = 0; const int n = nums(l + e + 1, v, LEVEL_N); auto few = [&](u16* to, int m) { for (int i = 0; i < m && i < n; i++) to[i] = (u16)clamp(v[i], 0, 65535); };
    if (eq(l, "2048") && n) sc.best2048 = clamp(v[0], 0, 9999999); else if (eq(l, "mines")) few(&sc.mines, 1); else if (eq(l, "sudoku")) few(sc.sudoku, 4); else if (eq(l, "sudokus")) few(&sc.sudokus, 1); else if (eq(l, "maze")) few(&sc.maze, 1); else if (eq(l, "reversi")) few(sc.reversi[0], 9); else if (eq(l, "done") && n) sc.done = clamp(v[0], 0, 9999999);
    else if (eq(l, "sokoban")) { for (int i = 0; i < n; i++) sc.sokoban[i] = (u8)clamp(v[i], 0, 255); } else if (eq(l, "nonograms")) for (int i = 0; i < n; i++) if (v[i] > 0 && v[i] <= PIC_N) sc.pics[(v[i] - 1) >> 3] |= (u8)(1 << ((v[i] - 1) & 7)); }
  had = had && !in.bad;
}
void saveScores() {
  if (!had) return; Str<1600>& o = lineOut.clear(); auto row = [&](const char* n, const u16* v, int k) { o.add(n).ch('='); for (int i = 0; i < k; i++) { if (i) o.ch(' '); o.num(v[i]); } o.ch('\n'); }; o.add("2048=").num(sc.best2048).ch('\n'); row("mines", &sc.mines, 1); row("sudoku", sc.sudoku, 4); row("sudokus", &sc.sudokus, 1); row("maze", &sc.maze, 1); row("reversi", sc.reversi[0], 9);
  o.add("sokoban="); for (int i = 0; i < LEVEL_N; i++) { if (i) o.ch(' '); o.num(sc.sokoban[i]); } o.add("\nnonograms="); bool any = false; for (int i = 0; i < PIC_N; i++) if (sc.pics[i >> 3] >> (i & 7) & 1) { if (any) o.ch(' '); o.num(i + 1); any = true; } o.add("\ndone=").num(sc.done).ch('\n'); hal_mkdir(BASE); writeAll(SF, o.s, o.n);
}
int kept(const char* file) { Lines in(file); static char l[12]; return in.ok() && in.next(l, sizeof l) ? toInt(l) : -1; }
void ended() { sc.done++; saveScores(); pet::earn(pet::B_GAME); }

// ---- parts that more than one of them has
static int across() { return turn ? 9 : 6; }
void numbers(int n, int sel, void (*cell)(int i, Rect r, bool on)) {
  const int A = across(), D = 70, P = 8, w = A * D + (A - 1) * P, x0 = (W - w) / 2, room = (KEYS - TOP - 2 * MD + P) / (D + P), rows = (n + A - 1) / A, top = clamp(sel / A - room / 2, 0, hi(0, rows - room)), see = lo(rows, room), y0 = TOP + (KEYS - TOP - see * (D + P) + P) / 2;
  for (int i = top * A; i < n && i < (top + see) * A; i++) { const Rect r = {x0 + i % A * (D + P), y0 + (i / A - top) * (D + P), D, D}; const bool on = i == sel; if (on) rfill(r.x, r.y, D, D, R_CARD); else rframe(r.x, r.y, D, D, R_CARD, 1); cell(i, r, on); } if (rows > see) scroll(top, see, rows, y0, y0 + see * (D + P) - P);
}
bool numbersKey(int n, u8& sel, Key k) { const int A = across(); if (k == K_LEFT) sel = (u8)((sel + n - 1) % n); else if (k == K_RIGHT) sel = (u8)((sel + 1) % n); else if (k == K_UP) { if (sel >= A) sel = (u8)(sel - A); } else if (k == K_DOWN) { if (sel + A < n) sel = (u8)(sel + A); else if (sel / A < (n - 1) / A) sel = (u8)(n - 1); } else return false; return true; }
void under(int y, const char* s) { putf({G, y, IN, KEYS - y}, s, sized(s, IN, font(T_BODY)), 1, A_MID); }

struct G2 { u8 c[16], back[16]; int score, backScore; bool over, won, undo; }; static G2& T() { return os::mem<G2>(); } static const char* const GF = "/x3os/2048.txt";
static void drop() { G2& g = T(); int n = 0; for (u8 v : g.c) n += !v; if (!n) return; int k = (int)(hal_dice() % (u32)n); for (u8& v : g.c) if (!v && k-- == 0) { v = hal_dice() % 10 ? 1 : 2; return; } }
static bool canMove() { G2& g = T(); for (int i = 0; i < 16; i++) { if (!g.c[i]) return true; if (i % 4 < 3 && g.c[i] == g.c[i + 1]) return true; if (i < 12 && g.c[i] == g.c[i + 4]) return true; } return false; }
static void fresh() { G2& g = T(); blank(g); drop(); drop(); }
static void g2048Open() { G2& g = T(); Lines in(GF); char l[80]; bool ok = false; if (in.ok() && in.next(l, sizeof l)) { const char* p = l; int u; g.score = toInt(p, &u); p += u; ok = u > 0; for (int i = 0; i < 16; i++) { if (*p == ' ') p++; int v = toInt(p, &u); if (!u || v < 0 || v > 16) ok = false; g.c[i] = (u8)v; p += u; } } if (!ok) fresh(); g.over = !canMove(); }
static void g2048Close() { G2& g = T(); Str<120> o; o.num(g.score); for (u8 v : g.c) o.ch(' ').num(v); o.ch('\n'); hal_mkdir(BASE); writeAll(GF, o.s, o.n); saveScores(); }
static void g2048Draw() {
  G2& g = T(); page("2048"); const Font &c = font(T_CAPS), &f = F_b40; S48 a, b; a.num(g.score); b.num(sc.best2048); const int S_ = turn ? 98 : 111, P = 12; int y = turn ? TOP + (KEYS - TOP - 4 * S_ - 3 * P) / 2 : TOP + (KEYS - TOP - c.cap - 14 - f.cap - 30 - 4 * S_ - 3 * P) / 2; const char* say = g.over ? "No move is left. OK deals again." : g.won ? "2048! It goes on." : ""; const Font& s = font(T_BODY);
  if (!turn) { putf({G, y, 200, c.cap}, "SCORE", c); putf({W - G - 200, y, 200, c.cap}, "BEST", c, 1, A_RIGHT); y += c.cap + 14; putf({G, y, 220, f.cap}, a, f); putf({W - G - 220, y, 220, f.cap}, b, f, 1, A_RIGHT); y += f.cap + 30; }
  int most = 0; for (int i = 0; i < 16; i++) most = hi(most, (int)g.c[i]); const Font& nf = most < 7 ? F_b56 : most < (turn ? 10 : 14) ? F_b40 : turn && most >= 14 ? F_b30 : F_b34; // one size for all: the largest number has to fit
  for (int i = 0; i < 16; i++) { Rect r = {G + i % 4 * (S_ + P), y + i / 4 * (S_ + P), S_, S_}; int v = g.c[i]; if (!v) { rframe(r.x, r.y, r.w, r.h, R_CARD, 1); continue; } bool dark_ = v >= 7; if (dark_) rfill(r.x, r.y, r.w, r.h, R_CARD); else rframe(r.x, r.y, r.w, r.h, R_CARD, v < 3 ? 2 : v < 5 ? 4 : 7); S48 n; n.num(1 << v); putf(r, n, nf, !dark_, A_MID, false); }
  if (turn) { Col k(4 * S_ + 3 * P + G, W - 4 * S_ - 3 * P - G); int yy = y; for (int i = 0; i < 2; i++) { putf({G, yy, IN, c.cap}, i ? "BEST" : "SCORE", c); yy += c.cap + 14; putf({G, yy, IN, f.cap}, i ? b : a, sized(i ? b : a, IN, f)); yy += f.cap + 24; fill(G, yy, IN, 1); yy += 24; } if (*say) para(G, yy, IN, 6, say, s, 1, A_EVEN); }
  else { y += 4 * S_ + 3 * P; if (*say) putf({G, y, IN, KEYS - y}, say, sized(say, IN, s), 1, A_MID); } keys("Back", g.undo && !g.over ? "Undo" : "Again", IC_LEFT, IC_RIGHT, 3);
}
static bool g2048Key(Key k, Press p) {
  G2& g = T(); if (k == K_BACK) return false; if (p == P_REPEAT) return true; if (k == K_OK) { if (g.over) fresh(); else if (!g.undo && !g.score) fresh(); else if (p == P_LONG || !g.undo) confirm("Start again?", "This game is thrown away. The best score stays.", "Start", [](int) { fresh(); }); else if (g.undo) { memcpy(g.c, g.back, 16); g.score = g.backScore; g.undo = false; } return true; } if (g.over) return true;
  u8 was[16]; memcpy(was, g.c, 16); int had = g.score; for (int r = 0; r < 4; r++) { u8* q[4]; for (int i = 0; i < 4; i++) { int j = k == K_LEFT || k == K_UP ? i : 3 - i; q[i] = &g.c[k == K_LEFT || k == K_RIGHT ? r * 4 + j : j * 4 + r]; } int at = 0; u8 last = 0, o[4] = {}; for (int i = 0; i < 4; i++) { u8 v = *q[i]; if (!v) continue; if (v == last) { o[at - 1]++; g.score += 1 << (v + 1); if (v + 1 == 11) g.won = true; last = 0; } else o[at++] = last = v; } for (int i = 0; i < 4; i++) *q[i] = o[i]; }
  if (memcmp(was, g.c, 16)) { memcpy(g.back, was, 16); g.backScore = had; g.undo = true; drop(); if (g.score > sc.best2048) sc.best2048 = g.score; g.over = !canMove(); if (g.over) g.undo = true; } return true;
}

constexpr int MW = 9, MH = 10, MINES = 13; struct Mi { u8 c[MW * MH]; u8 x, y; bool dealt, over, won; Watch t; int took; }; static Mi& M() { return os::mem<Mi>(); } // c: 1 a mine, 2 open, 4 flag
static int around(int x, int y, int bit) { int n = 0; for (int j = hi(0, y - 1); j <= lo(MH - 1, y + 1); j++) for (int i = hi(0, x - 1); i <= lo(MW - 1, x + 1); i++) if ((i != x || j != y) && M().c[j * MW + i] & bit) n++; return n; }
static void open1(int x, int y) { static u8 st[MW * MH]; int n = 0; Mi& m = M(); auto push = [&](int i, int j) { u8& c = m.c[j * MW + i]; if (c & 6) return; c |= 2; if (c & 1) { m.over = true; return; } if (!around(i, j, 1)) st[n++] = (u8)(j * MW + i); }; push(x, y); while (n) { int q = st[--n], a = q % MW, b = q / MW; for (int j = hi(0, b - 1); j <= lo(MH - 1, b + 1); j++) for (int i = hi(0, a - 1); i <= lo(MW - 1, a + 1); i++) push(i, j); } }
static void check() { Mi& m = M(); m.took = m.t.secs(); if (m.over) return; int o = 0; for (u8 c : m.c) o += (c & 3) == 2; if (o == MW * MH - MINES) { m.won = m.over = true; if (!sc.mines || m.took < sc.mines) sc.mines = (u16)lo(m.took, 65535); ended(); } }
static void again() { Mi& m = M(); blank(m); m.x = MW / 2; m.y = MH / 2; } static const char* const MF = "/x3os/mines.txt"; // 90 fields, x, y, seconds played
static void minesOpen() { again(); Mi& m = M(); Lines in(MF); char l[120]; if (!in.ok() || !in.next(l, sizeof l) || len(l) < MW * MH + 6) return; int mines = 0; for (int i = 0; i < MW * MH; i++) { if (l[i] < '0' || l[i] > '7') { again(); return; } m.c[i] = (u8)(l[i] - '0'); mines += m.c[i] & 1; } if (mines != MINES) { again(); return; } int u; const char* p = l + MW * MH + 1; m.x = (u8)clamp(toInt(p, &u), 0, MW - 1); p += u; if (*p) p++; m.y = (u8)clamp(toInt(p, &u), 0, MH - 1); p += u; if (*p) p++; m.t.ms = (u32)clamp(toInt(p), 0, 360000) * 1000; m.t.on(); m.dealt = true; }
static void minesClose() { Mi& m = M(); if (!m.dealt || m.over) { if (exists(MF)) hal_remove(MF); return; } Str<120> o; for (u8 c : m.c) o.ch((char)('0' + c)); o.ch(' ').num(m.x).ch(' ').num(m.y).ch(' ').num(m.t.secs()).ch('\n'); hal_mkdir(BASE); writeAll(MF, o.s, o.n); }
static void minesDraw() {
  Mi& m = M(); int fl = 0; for (u8 c : m.c) fl += (c & 4) != 0; S48 s; if (m.won) s.set("All clear"); else if (m.over) s.set("Boom"); else s.num(MINES - fl).add(" left"); page("Mines", s); const int C_ = turn ? 46 : 53, x0 = turn ? G : (W - MW * C_ + 3) / 2, y0 = turn ? TOP + (KEYS - TOP - MW * C_ + 3) / 2 : TOP + (KEYS - TOP - MH * C_ + 3 - font(T_BODY).cap) / 3; // turned, the field lies on its side too
  for (int j = 0; j < MH; j++) for (int i = 0; i < MW; i++) { u8 c = m.c[j * MW + i]; Rect r = {x0 + (turn ? j : i) * C_, y0 + (turn ? i : j) * C_, C_ - 3, C_ - 3}; bool on = i == m.x && j == m.y, o = c & 2; if (m.over && c & 1) o = true; if (on) rfill(r.x, r.y, r.w, r.h, R_SMALL); else if (!o) { rframe(r.x, r.y, r.w, r.h, R_SMALL); tint(r.x + 5, r.y + 5, r.w - 10, r.h - 10, 4); } int q = !on; auto pic_ = [&](int ic) { if (!on && !o) fill(r.x + 8, r.y + 8, r.w - 16, r.h - 16, 0); icon(ic, 24, 2 * r.x + r.w, 2 * r.y + r.h, q); probeAdd(PR_BOX, PF_MIDX | PF_MIDY | PF_ICON, r, 0, 0, iconInk(ic, 24, 2 * r.x + r.w, 2 * r.y + r.h)); }; if (c & 4 && !(m.over && !(c & 1))) pic_(IC_FLAG); else if (o && c & 1) pic_(IC_MINE); else if (o) { int n = around(i, j, 1); if (n) { S48 t; t.num(n); putf(r, t, F_b30, q, A_MID); } else if (!on) disc(2 * r.x + r.w, 2 * r.y + r.h, 4); } }
  const Font& f = font(T_BODY); S96 l; if (m.won) { l.add("In ").add(timer::fmt(m.took)); if (m.took == sc.mines) l.add(", your best"); } else if (m.over) l.set("OK deals again"); else l.set(m.dealt ? "Hold OK: a flag" : "The first one is always safe"); if (turn) { Col k(MH * C_ - 3 + G, W - MH * C_ + 3 - G); int th = para(G, 0, IN, 8, l, f, 1, A_MID, false); para(G, y0 + (MW * C_ - 3 - th) / 2, IN, 8, l, f, 1, A_MID); } else { int y = y0 + MH * C_ - 3; putf({G, y, IN, KEYS - y}, l, sized(l, IN, f), 1, A_MID); } keys("Back", m.over ? "Again" : "Open", IC_LEFT, IC_RIGHT, 3);
}
static bool minesKey(Key k, Press p) {
  Mi& m = M(); if (m.dealt && !m.over) m.t.key(); if (k == K_BACK) return false; if (turn) k = k == K_LEFT ? K_UP : k == K_RIGHT ? K_DOWN : k == K_UP ? K_LEFT : k == K_DOWN ? K_RIGHT : k; if (k == K_LEFT) m.x = (u8)((m.x + MW - 1) % MW); else if (k == K_RIGHT) m.x = (u8)((m.x + 1) % MW); else if (k == K_UP) m.y = (u8)((m.y + MH - 1) % MH); else if (k == K_DOWN) m.y = (u8)((m.y + 1) % MH);
  else if (m.over) again(); else { u8& c = m.c[m.y * MW + m.x]; if (p == P_LONG) { if (!(c & 2)) c ^= 4; return true; } if (c & 4) return true; if (!m.dealt) { m.dealt = true; m.t.ms = 0; m.t.on(); for (int n = 0, g = 0; n < MINES && g < 20000; g++) { int q = (int)(hal_dice() % (MW * MH)), a = q % MW, b = q / MW; if (m.c[q] & 1 || (iabs(a - m.x) < 2 && iabs(b - m.y) < 2)) continue; m.c[q] |= 1; n++; } }
    if (c & 2) { int n = around(m.x, m.y, 1); if (n && around(m.x, m.y, 4) == n) for (int j = hi(0, m.y - 1); j <= lo(MH - 1, m.y + 1); j++) for (int i = hi(0, m.x - 1); i <= lo(MW - 1, m.x + 1); i++) open1(i, j); } else open1(m.x, m.y); check(); } return true;
}

// ---- the list of them
static void state2048(S96& o) { if (sc.best2048) o.add("Best ").num(sc.best2048); } static void stateMines(S96& o) { if (sc.mines) o.add("Best ").add(timer::fmt(sc.mines)); }
static const Game GAMES[] = {
  {"Sudoku", "Each digit once in every line", IC_SUDOKU, sudokuOpen, sudokuDraw, sudokuKey, sudokuClose, sudokuState}, {"Nonograms", "A picture hidden in numbers", IC_PIXELS, nonoOpen, nonoDraw, nonoKey, nonoClose, nonoState}, {"Sokoban", "Push every box to its place", IC_CRATE, sokoOpen, sokoDraw, sokoKey, sokoClose, sokoState},
  {"Reversi", "Against the X3", IC_DISCS, revOpen, revDraw, revKey, revClose, revState}, {"2048", "Slide equal ones together", IC_TILES, g2048Open, g2048Draw, g2048Key, g2048Close, state2048}, {"Mines", "Find them all without a bang", IC_MINE, minesOpen, minesDraw, minesKey, minesClose, stateMines}, {"Maze", "Tilt the X3 and the ball rolls", IC_MAZE, mazeOpen, mazeDraw, mazeKey, mazeClose, mazeState}};
static List L; static i8 now_ = -1; // which one is being played
static void row(int i, Row& r) { const Game& g = GAMES[i]; r.title.set(g.name); r.icon = g.icon; r.own = true; r.lines = 1; S96 s; g.state(s); r.sub.set(s.n ? s.s : g.line); }
static void play(int i) { memset(os::arena, 0, os::ARENA); now_ = (i8)i; GAMES[i].open(); }
void gamesKeep() { if (now_ >= 0 && (had || !hal_card())) GAMES[now_].close(); } // to the card with it, and play goes on. Begun without a card, and now there is one: what lies on it is older and worth more
static void stop() { gamesKeep(); now_ = -1; memset(os::arena, 0, os::ARENA); L.set(COUNT(GAMES), row); }
void gamesOpen(int which) { loadScores(); now_ = -1; L.set(COUNT(GAMES), row); if (which > 0 && which <= COUNT(GAMES)) L.sel = (i16)(which - 1), L.settle(1), play(which - 1); }
void gamesClose() { stop(); }
void gamesDraw() { if (now_ >= 0) { os::reading(); GAMES[now_].draw(); return; } S48 s; if (sc.done) s.num(sc.done).add(" won"); page("Games", s); L.draw(); listKeys("Start"); }
bool gamesKey(Key k, Press p) { if (now_ >= 0) { if (!GAMES[now_].key(k, p) && k == K_BACK) stop(); return true; } if (k == K_BACK) return false; if (k == K_OK) { if (p == P_SHORT) play(L.sel); return true; } L.key(k); return true; }
