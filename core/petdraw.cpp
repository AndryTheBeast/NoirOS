// How the Companion gets onto the page. Its pictures are KindleOS's drawings, baked by tools/pets into rows of runs: a room, what stands in it, the
// animal, and for everything that can change only what it changes. They are laid over each other row by row, so nothing of it needs memory.
#include "pet.h"
#include "gen/pets.inc"
using namespace gfx;
namespace pet {
struct Run { const u8 *p, *row; int again; };             // a layer while its rows are read
static void rowOf(const Layer& l, Run& r, u8* out) {      // one more row, over what is there. 0 leaves a dot as it is
  const u8* p; if (r.again) r.again--, p = r.row; else if (*r.p == 253) r.again = r.p[1] - 1, r.p += 2, p = r.row; else p = r.row = r.p;
  const bool fresh = p == r.p; int x = 0; while (x < l.w) { const u8 b = *p++; if (b == 252) break; const int n = b % 28 + 1, c = b / 28; if (c) for (int i = x; i < x + n && i < l.w; i++) if (l.x + i >= 0 && l.x + i < SW) out[l.x + i] = (u8)c; x += n; } if (fresh) r.p = p;
}
static bool inked(int c, int x, int y) { // the tones: a quarter of the dots in each of two rows, and so on; from the page's own edge, so that they go on from one drawing to the next
  switch (c) { case 3: return !(y & 1) && ((x + (y & 2)) & 3) == 0; case 4: return ((x + (y & 1) * 2) & 3) == 0; case 5: return (x + y) & 1; case 6: return ((x + (y & 1) * 2) & 3) != 0; case 7: return true; } return false;
}
static bool rim; // only where it is, in white: what stands on a black page gets an edge of paper
void draw(const Pile& p, int x0, int y0, Rect a, int less) {
  static Run run[18]; static u8 row[SW], one[SW], black[SW], tone[SW], solid[SW]; for (int i = 0; i < p.n; i++) run[i] = {(const u8*)PET_BITS + p.l[i]->off, nullptr, 0}; if (less > 1) memset(black, 0, SW), memset(tone, 0, SW), memset(solid, 0, SW);
  const auto dot = [&](int x, int y, int c) { if (c > 1) px(x, y, rim ? 1 : inked(c, x, y) != dark); }; // in Ink a set dot is white: its colours stay what they are
  int first = 0; for (int i = 0; i < p.n; i++) first = lo(first, p.l[i]->y - p.up[i]); // what is held up may reach over the edge
  for (int y = first; y < a.b(); y++) {
    memset(row, 1, SW); for (int i = 0; i < p.n;) { const int g = p.g[i]; memset(one, 1, SW); for (; i < p.n && p.g[i] == g; i++) { const Layer& l = *p.l[i]; const int top = l.y - p.up[i]; if (y >= top && y < top + l.h) rowOf(l, run[i], one); } for (int x = a.x; x < a.r(); x++) if (one[x] > 1) row[x] = one[x]; }
    if (y < a.y) continue; if (less == 1) { for (int x = a.x; x < a.r(); x++) dot(x0 + x - a.x, y0 + y - a.y, row[x]); continue; }
    for (int x = a.x; x < a.r(); x++) { const int k = (x - a.x) / less; if (row[x] > 1) solid[k]++, tone[k] = (u8)(tone[k] + (row[x] < 7 ? row[x] - 2 : 0)), black[k] += row[x] == 7; }
    if ((y - a.y) % less == less - 1) { const int all = less * less; for (int k = 0; k < a.w / less; k++) if (solid[k] * 2 >= all) { const int rest = solid[k] - black[k]; dot(x0 + k, y0 + (y - a.y) / less, black[k] * 5 >= all * 2 || !rest ? 7 : 2 + (tone[k] + rest / 2) / rest); } else if (black[k] * 3 >= all) dot(x0 + k, y0 + (y - a.y) / less, 7); memset(black, 0, SW); memset(tone, 0, SW); memset(solid, 0, SW); }
  }
}
void picture(const Layer& l, int x, int y) { static Pile p; p.n = 0; static Layer q; q = l; q.x = q.y = 0; p.add(q, 0); draw(p, x, y, {0, 0, q.w, q.h}); } // on paper of its own
static const Layer& body() { return s.hatched ? PET[s.kind][age()] : PET_EGG[s.kind == PK_BLOT][clamp(s.warm / 2, 0, 3)]; }
static int mood() { // -1 calm
  if (s.tub) return s.tub == TUB_TOWEL ? LK_TOWEL : LK_TUB0; if (asleep()) return s.tucked ? (s.wear[SLOT_HAT] == WE_NIGHTCAP + 1 ? LK_BLANKET_CAP : LK_BLANKET) : LK_ASLEEP;
  switch (stillDoes() ? doing : DO_NOTHING) { case DO_EAT: case DO_CAKE: return LK_EATING; case DO_PLAY: return LK_PLAYING; case DO_HELD: case DO_GLAD: return LK_GLAD; case DO_BRUSH: return LK_EATING; }
  if (s.sick) return LK_SICK; if (s.due && s.at >= s.due) return LK_NEEDS; if (s.grumpy > s.at) return LK_GRUMPY; static const u8 W[N_N] = {LK_FOOD, LK_SLEEPY, LK_WASH, LK_PLAY, LK_CUDDLE}; const int w = wish(); if (w >= 0) return W[w]; return percent(N_CLOSE) > 80 && percent(N_FUN) > 60 ? LK_GLAD : -1;
}
static void animal(Pile& p, int m, int group, int up) { // the animal with its mood and its things
  const Layer& b = body(); p.add(b, group, up); if (!s.hatched) return; const int k = s.kind, a = age(); if (m == LK_BLANKET_CAP) p.add(PET_LOOK[k][a][LK_BLANKET], group, up); if (m >= 0) p.add(PET_LOOK[k][a][m], group, up);
  if (s.tub) { if (s.tub == TUB_SOAP && s.foam) p.add(PET_LOOK[k][a][LK_TUB0 + lo(3, s.foam)], group, up); if (s.tub == TUB_RINSED) p.add(PET_LOOK[k][a][LK_RINSED], group, up); return; } if (m == LK_BLANKET || m == LK_BLANKET_CAP) return;
  const bool sleeps = m == LK_ASLEEP || m == LK_ASLEEP_DARK; if (percent(N_CLEAN) < 40 && !sleeps) p.add(PET_LOOK[k][a][LK_DUSTY], group, up); if (a != PA_BABY) { if (s.wear[SLOT_NECK]) p.add(PET_WEAR[k][a][s.wear[SLOT_NECK] - 1], group, up); else if (s.shape && a > PA_CHILD) p.add(PET_WEAR[k][a][WE_ROUND + s.shape - 1], group, up); }
  if (s.wear[SLOT_EYES] && !sleeps) p.add(PET_WEAR[k][a][s.wear[SLOT_EYES] - 1], group, up); if (s.wear[SLOT_HAT] && (!sleeps || s.wear[SLOT_HAT] == WE_NIGHTCAP + 1)) p.add(PET_WEAR[k][a][s.wear[SLOT_HAT] - 1], group, up);
}
void scene(int x, int y) {
  static Pile p; p.n = 0; const int d = stillDoes() ? doing : DO_NOTHING, m = s.hatched ? mood() : -1; const bool dark = s.hatched && asleep() && s.tucked, sleeps = s.hatched && asleep(); int at = !s.hatched || sleeps ? AT_ROOM : s.tub || d == DO_BRUSH || d == DO_POTTY ? AT_BATH : d == DO_EAT ? AT_KITCHEN : s.sick && s.where == AT_GARDEN ? AT_ROOM : s.where;
  if (at == AT_GARDEN) { const Layer* g = PET_GARDEN[season()][night()]; const int k = sky(); p.add(g[0], 0); if (k) p.add(g[k], 0); }
  else if (at == AT_KITCHEN) p.add(PET_PLACE[PL_KITCHEN], 0); else if (at == AT_BATH) p.add(PET_PLACE[PL_BATH], 0); else if (at == AT_LIBRARY) p.add(PET_PLACE[PL_LIBRARY], 0); else if (dark) p.add(PET_PLACE[PL_DARK], 0);
  else { p.add(PET_PLACE[PL_ROOM], 0); if (!s.hatched) p.add(PET_PLACE[PL_EGG], 0); else { if (s.wear[SLOT_WALL]) p.add(PET_GOOD[s.wear[SLOT_WALL] - 1 - WE_ROUND], 0); if (night()) p.add(PET_PLACE[PL_NIGHT], 0); } }
  if (at == AT_ROOM && s.hatched) { if (!dark && s.wear[SLOT_RUG]) p.add(PET_GOOD[s.wear[SLOT_RUG] - 1 - WE_ROUND], 0); if (s.wear[SLOT_SHELF]) p.add(PET_GOOD[s.wear[SLOT_SHELF] - 1 - WE_ROUND], 0); if (s.wear[SLOT_WINDOW]) p.add(PET_GOOD[s.wear[SLOT_WINDOW] - 1 - WE_ROUND], 0); }
  if (at != AT_GARDEN && !dark) for (int i = 0; i < hasMess(); i++) p.add(PET_MESS[i][s.mess >> (2 * i) & 3 ? (s.mess >> (2 * i) & 3) - 1 : 0], 1);
  const int up = d == DO_HELD ? hi(0, lo(34, body().y - 6)) : 0; animal(p, m, 2, up);
  if (!sleeps && !s.tub) { if (d == DO_EAT) p.add(PET_FOOD[with], 3); if (d == DO_PLAY) p.add(PET_PROP[with], 3); if (d == DO_BRUSH) p.add(PET_PROP[PR_BRUSH], 3); if (d == DO_POTTY) p.add(PET_PROP[PR_POTTY], 3); if (d == DO_HEAL) p.add(PET_PROP[with], 3); if (d == DO_CAKE) p.add(PET_PROP[PR_BIRTHDAY], 3); }
  draw(p, x, y, {0, 0, SW, SH});
}
static Rect ofIt(int m) { const Layer& b = body(); int l = b.x, t = b.y, r = b.x + b.w, e = b.y + b.h; if (m >= 0 && s.hatched) { const Layer& k = PET_LOOK[s.kind][age()][m]; if (k.w) l = lo(l, (int)k.x), t = lo(t, (int)k.y), r = hi(r, k.x + k.w), e = hi(e, k.y + k.h); } if (s.hatched && s.wear[SLOT_HAT]) { const Layer& k = PET_WEAR[s.kind][age()][s.wear[SLOT_HAT] - 1]; l = lo(l, (int)k.x); t = lo(t, (int)k.y); r = hi(r, k.x + k.w); } return {hi(0, l), hi(0, t), r - hi(0, l), e - hi(0, t)}; }
static int plain(bool calm) { return !s.hatched || calm ? -1 : asleep() ? LK_ASLEEP : LK_EATING; } // outside its room it shows no wish, only whether it sleeps
Rect small(int less) { const Rect r = ofIt(plain(false)); return {0, 0, r.w / less, r.h / less}; }
void drawSmall(int x, int y, int less, bool calm) { static Pile p; p.n = 0; const int tub = s.tub; s.tub = 0; const Rect r = ofIt(plain(calm)); animal(p, plain(calm), 0, 0); s.tub = tub; if (dark) { rim = true; static const i8 AT[8][2] = {{-2, 0}, {2, 0}, {0, -2}, {0, 2}, {-1, -1}, {1, -1}, {-1, 1}, {1, 1}}; for (const auto& o : AT) draw(p, x + o[0], y + o[1], r, less); rim = false; } draw(p, x, y, r, less); }
int faceIcon() { static const u8 I[PK_N] = {IC_PET_OWL, IC_PET_FOX, IC_PET_BLOT, IC_PET_CAT}; return !any() ? (int)IC_PET : !on() ? (int)IC_PET_EGG : (int)I[s.kind]; }
}
