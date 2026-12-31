// Maze: tilt the X3 and the ball rolls until it comes to a wall or a side way. A refresh takes a third of a second, so it goes roll by roll; the arrows roll it too.
#include "games.h"
using namespace gfx; using namespace ui;
constexpr int MOST = 20 * 27; static const char* const FILE = "/x3os/maze.txt"; enum { EAST = 1, SOUTH = 2, SEEN = 4, DOT = 8 }; // open towards the right, open towards the bottom; made already; the ball was here
struct Mz { u8 c[MOST]; u16 st[MOST]; u8 w, h, x, y, gx, gy; bool done, zero, felt; int level, rolls; i16 nx, ny; u32 lastRoll; }; static Mz& D() { return os::mem<Mz>(); } // st: the way back while it is made. nx, ny: how the X3 was held when it began
static const int DX[4] = {0, 0, -1, 1}, DY[4] = {-1, 1, 0, 0}; // up, down, left, right
static bool open(int x, int y, int d) { const Mz& g = D(); const int a = x + DX[d], b = y + DY[d]; if (a < 0 || b < 0 || a >= g.w || b >= g.h) return false; return d == 0 ? g.c[b * g.w + x] & SOUTH : d == 1 ? g.c[y * g.w + x] & SOUTH : d == 2 ? g.c[y * g.w + a] & EAST : g.c[y * g.w + x] & EAST; }
static void dig(int x, int y, int d) { Mz& g = D(); g.c[(d == 0 ? y - 1 : y) * g.w + (d == 2 ? x - 1 : x)] |= d < 2 ? SOUTH : EAST; }
static void make(int level) { // the same number always gives the same maze
  Mz& g = D(); blank(g); g.level = level; g.w = (u8)lo(5 + level, 18); g.h = (u8)(g.w * 5 / 4 + 1); u32 s = (u32)level * 2654435761u + 77; auto dice = [&](int n) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (int)(s % (u32)n); }; for (int i = 0; i < 8; i++) dice(2);
  int n = 0; g.st[n++] = 0; g.c[0] = SEEN; while (n) { const int p = g.st[n - 1], x = p % g.w, y = p / g.w; int may[4], k = 0; for (int d = 0; d < 4; d++) { const int a = x + DX[d], b = y + DY[d]; if (a >= 0 && b >= 0 && a < g.w && b < g.h && !(g.c[b * g.w + a] & SEEN)) may[k++] = d; } if (!k) { n--; continue; } const int d = may[dice(k)], q = (y + DY[d]) * g.w + x + DX[d]; dig(x, y, d); g.c[q] |= SEEN; g.st[n++] = (u16)q; }
  for (int i = 0; i < g.w * g.h / 24; i++) { const int x = 1 + dice(g.w - 2), y = 1 + dice(g.h - 2), d = dice(4); dig(x, y, d); } // a few walls less: there is more than one way
  int a = 0, b = 0; for (u8& c : g.c) c &= (u8)~SEEN; g.st[b++] = 0; g.c[0] |= SEEN; int far = 0; while (a < b) { far = g.st[a++]; for (int d = 0; d < 4; d++) if (open(far % g.w, far / g.w, d)) { const int q = far + DY[d] * g.w + DX[d]; if (!(g.c[q] & SEEN)) g.c[q] |= SEEN, g.st[b++] = (u16)q; } } g.gx = (u8)(far % g.w); g.gy = (u8)(far / g.w); // the flag stands where the way is longest
}
void mazeOpen() { make(sc.maze + 1); Mz& g = D(); Lines in(FILE); char l[60]; if (in.ok() && in.next(l, sizeof l)) { int v[4] = {}; const char* p = l; for (int& k : v) { int u; k = toInt(p, &u); p += u; if (*p == ' ') p++; } if (v[0] == g.level && v[1] >= 0 && v[1] < g.w && v[2] >= 0 && v[2] < g.h) g.x = (u8)v[1], g.y = (u8)v[2], g.rolls = clamp(v[3], 0, 99999); } g.c[g.y * g.w + g.x] |= DOT; }
void mazeClose() { Mz& g = D(); if (g.done || !g.rolls) { if (exists(FILE)) hal_remove(FILE); return; } Str<60> o; o.num(g.level).ch(' ').num(g.x).ch(' ').num(g.y).ch(' ').num(g.rolls).ch('\n'); hal_mkdir(BASE); writeAll(FILE, o.s, o.n); }
void mazeState(S96& o) { if (sc.maze) o.add("Level ").num(sc.maze + 1); }
static bool roll(int d) { // until a wall, the flag, or a way to the side
  Mz& g = D(); if (g.done || !open(g.x, g.y, d)) return false; g.rolls++; const int s1 = d < 2 ? 2 : 0; do { g.x = (u8)(g.x + DX[d]); g.y = (u8)(g.y + DY[d]); g.c[g.y * g.w + g.x] |= DOT; } while (!(g.x == g.gx && g.y == g.gy) && open(g.x, g.y, d) && !open(g.x, g.y, s1) && !open(g.x, g.y, s1 + 1)); if (g.x == g.gx && g.y == g.gy) { g.done = true; sc.maze = (u16)lo(g.level, 65000); ended(); } return true;
}
static bool lean(int& x, int& y) { x = hal_tilt(0); y = hal_tilt(1); if (x == -9999) return false; if (turn) { const int a = x; x = turn == 1 ? -y : y; y = turn == 1 ? a : -a; } return true; } // as the picture stands
static int onGlass(int d) { return turn ? d ^ 2 : d; } // turned, the maze lies on its side too: what is right for the eye is down in it
static void feel() { // is it tilted, and which way does the ball want to go
  Mz& g = D(); int x, y; if (g.done || !(g.felt = lean(x, y))) return; if (!g.zero) { g.zero = true; g.nx = (i16)x; g.ny = (i16)y; return; } const int a = g.nx - x, b = y - g.ny; constexpr int LEAST = 140; const int first = iabs(a) >= iabs(b) ? (a > 0 ? 3 : 2) : (b > 0 ? 1 : 0), other = iabs(a) >= iabs(b) ? (b > 0 ? 1 : 0) : (a > 0 ? 3 : 2); if (hi(iabs(a), iabs(b)) < LEAST) return;
  if (roll(onGlass(first)) || (lo(iabs(a), iabs(b)) >= LEAST && roll(onGlass(other)))) os::touched();
}
void mazeDraw() {
  Mz& g = D(); os::still(); feel(); S48 s("level "); s.num(g.level); page("Maze", s); const Font& b = font(T_BODY); const int gw = turn ? g.h : g.w, gh = turn ? g.w : g.h, low_ = 2 * MD + b.cap, C = lo(IN / gw, (KEYS - TOP - MD - low_) / gh), x0 = (W - gw * C) / 2, y0 = TOP + MD + (KEYS - TOP - MD - low_ - gh * C) / 2, T = C > 40 ? 4 : 3; auto at = [&](int x, int y, int& px, int& py) { px = x0 + (turn ? y : x) * C; py = y0 + (turn ? x : y) * C; };
  rframe(x0 - T, y0 - T, gw * C + 2 * T, gh * C + 2 * T, 4, T); for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) { int px, py; at(x, y, px, py); const u8 c = g.c[y * g.w + x]; const bool r = x < g.w - 1 && !(c & EAST), d = y < g.h - 1 && !(c & SOUTH); if (turn ? d : r) fill(px + C - T / 2 - 1, py - T / 2 - 1, T, C + T); if (turn ? r : d) fill(px - T / 2 - 1, py + C - T / 2 - 1, C + T, T); if (c & DOT && !(x == g.x && y == g.y)) disc(2 * px + C - 1, 2 * py + C - 1, hi(3, C / 9)); }
  { int px, py; at(g.gx, g.gy, px, py); if (!g.done) icon(IC_FLAG, C >= 48 ? 36 : C >= 36 ? 28 : 24, 2 * px + C - 1, 2 * py + C - 1); at(g.x, g.y, px, py); disc(2 * px + C - 1, 2 * py + C - 1, C * 58 / 100 | 1); }
  S96 l; if (g.done) l.add("There! ").num(g.rolls).add(" rolls"); else if (g.rolls) l.num(g.rolls).add(g.rolls == 1 ? " roll" : " rolls"); else l.set(g.felt ? "Tilt it, or use the arrows" : "The arrows roll the ball"); under(KEYS - low_, l); if (!g.done && g.felt) os::wakeIn(180); keys("Back", g.done ? Hint("Next") : g.felt ? Hint(IC_LEVEL) : Hint(), IC_LEFT, IC_RIGHT, 0);
}
bool mazeKey(Key k, Press p) { Mz& g = D(); if (k == K_BACK) return false; if (k == K_OK) { if (g.done && p == P_SHORT) make(g.level + 1), D().c[0] |= DOT; else if (!g.done && g.felt) g.zero = false, toast("It is level as you hold it now"); return true; } roll(onGlass(k == K_UP ? 0 : k == K_DOWN ? 1 : k == K_LEFT ? 2 : 3)); return true; }
#ifdef X3_PROBE
extern "C" __attribute__((export_name("t_maze"))) int t_maze(int what) { const Mz& g = D(); return what >= 100 ? g.c[what - 100] & 3 : what == 0 ? g.w : what == 1 ? g.h : what == 2 ? g.x : what == 3 ? g.y : what == 4 ? g.gx : what == 5 ? g.gy : g.level; }
#endif
