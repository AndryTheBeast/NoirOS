// Home: apps and widgets on one grid, in the order the owner gives them. The widget gallery. Quick settings over it. The welcome.
#include "shell.h"
using namespace gfx; using namespace ui;
// The grid. Upright 4 x 5 cells of 111 x 112, turned 6 x 3 of 104 x 124; 12 between them everywhere. An app takes one cell, a widget two or more.
struct Spot { i8 page, c, r, w, h; }; static Spot spot[HOME_MAX]; static int pages; static u8 map_[4][6][6]; // map_: the thing on each cell, 1 + its number
static int sel = -1, curR, curC; static bool moving; // curR, curC: the cell of a larger thing one stands on, so that the way back is the way there
static u8 before[HOME_MAX], beforeN; static int beforeSel;
static u8 vis[HOME_MAX], from[HOME_MAX]; static int visN; // what the category shows: the things themselves, and where each stands in S.home
static struct { u8 on, kind, size; i8 at; u8 look; } gal; enum { GAL_OFF, GAL_WIDGET, GAL_LOOK }; // at: the widget that is changed, -1 a new one
// The lock's own face is the same grid over the whole glass, with 24 all round: 4 x 6 cells of 111 x 114, turned 6 x 4 of 114 x 111. It is one page, and holds widgets only
static bool lk; static u8* things() { return lk ? S.own : S.home; } static u8& count() { return lk ? S.ownN : S.homeN; } static bool wid(int a) { return lk || isWid(a); }
constexpr int GAP = SM; static int cols() { return turn ? 6 : 4; } static int rows() { return lk ? turn ? 4 : 6 : turn ? 3 : 5; } static int cw() { return turn ? lk ? 114 : 104 : 111; } static int ch() { return lk ? turn ? 111 : 114 : turn ? 124 : 112; }
static int wide(int n) { return n * cw() + (n - 1) * GAP; } static int high(int n) { return n * ch() + (n - 1) * GAP; }
static const u8 SW[SZ_N] = {2, 4, 2, 4}, SH[SZ_N] = {1, 1, 2, 2};
static bool place(const u8* h, int n, Spot* out, bool keep, int C, int Q) { // each thing on the first place it fits: small ones fill what a large one leaves
  static u8 m[4][6][6]; memset(m, 0, sizeof m); int pg = 0; const int most = lk ? 1 : 4;
  for (int i = 0; i < n; i++) { int w = wid(h[i]) ? SW[sizeOf_(h[i])] : 1, t = wid(h[i]) ? SH[sizeOf_(h[i])] : 1; bool done = false; for (int p = 0; p < most && !done; p++) for (int r = 0; r + t <= Q && !done; r++) for (int c = 0; c + w <= C && !done; c++) { bool ok = true; for (int a = 0; a < t && ok; a++) for (int b = 0; b < w; b++) if (m[p][r + a][c + b]) { ok = false; break; } if (!ok) continue; for (int a = 0; a < t; a++) for (int b = 0; b < w; b++) m[p][r + a][c + b] = (u8)(i + 1); out[i] = {(i8)p, (i8)c, (i8)r, (i8)w, (i8)t}; pg = hi(pg, p); done = true; } if (!done) return false; }
  if (keep) memcpy(map_, m, sizeof m), pages = pg + 1; return true;
}
static bool fits(const u8* h, int n) { static Spot s[HOME_MAX]; return lk ? place(h, n, s, false, 4, 6) && place(h, n, s, false, 6, 4) : place(h, n, s, false, 4, 5) && place(h, n, s, false, 6, 3); } // whichever way the X3 is held
static int firstApp() { for (int i = 0; i < visN; i++) if (!wid(vis[i]) && !spot[i].page) return i; for (int i = 0; i < visN; i++) if (!spot[i].page) return i; return 0; } // on the first page
static bool tellsTime(int w) { return w == 5 || w == 15; } // Clock, In words
static bool belongs(int a) { if (lk || !S.cat) return true; if (isWid(a)) a = WIDGETS[widOf(a)].app; return a >= 0 && S.catOf[a] == S.cat - 1; } // a widget goes with the app it opens
static void gather() { for (;;) { visN = 0; for (int i = 0; i < count(); i++) if (belongs(things()[i])) vis[visN] = things()[i], from[visN++] = (u8)i; if (visN || lk || !S.cat) return; S.cat = 0; } }
static void settle() { static int t = -1; u8* const h = things(); u8& hn = count(); while (!fits(h, hn)) { int i = hn - 1; while (i > 0 && !wid(h[i])) i--; memmove(h + i, h + i + 1, hn - i - 1); hn--; } /* a file can ask for more than there is room for */ gather(); while (!place(vis, visN, spot, true, cols(), rows())) visN--; if (!visN) { sel = -1; return; } if (sel < 0 || sel >= visN) sel = firstApp(), t = -1; const Spot& s = spot[sel]; if (t != turn || curR < s.r || curR >= s.r + s.h || curC < s.c || curC >= s.c + s.w) curR = s.r, curC = s.c; t = turn; }
static int x0_() { return (W - wide(cols())) / 2; } static int y0_() { return lk ? (H - high(rows())) / 2 : pages > 1 ? TOP + MD : TOP + (KEYS - TOP - high(rows())) / 2; }
static Rect rect(const Spot& s) { return {x0_() + s.c * (cw() + GAP), y0_() + s.r * (ch() + GAP), wide(s.w), high(s.h)}; }
static void hold(Rect r, bool lift) { if (lift) rframe(r.x - XS, r.y - XS, r.w + 2 * XS, r.h + 2 * XS, R_CARD + XS, 5); else rframe(r.x - XS, r.y - XS, r.w + 2 * XS, r.h + 2 * XS, R_CARD + XS, 3); } // a ring is chosen, as in quick settings; a heavy one is in the hand
static void app(Rect r, int a, int look, bool on) { // the drawing, and its name
  const Font& f = F_b18; const int INK = 66, block = INK + SM + f.cap, y = r.y + (r.h - block) / 2; if (on) rfill(r.x, r.y, r.w, r.h, R_CARD); appIcon(a, look, 2 * r.x + r.w, 2 * y + INK, !on); probeAdd(PR_BOX, PF_MIDX, r, 0, 0, {r.x + (r.w - INK) / 2, y, INK + (r.w & 1), INK}); putf({r.x + 3, y + INK + SM, r.w - 6, f.cap}, APPS[a].name, f, !on, A_MID, false);
}
static void dotsAt(int cy, int n, int at) { if (n < 2) return; for (int i = 0; i < n; i++) { int cx = W + (2 * i - n + 1) * 18; if (i == at) disc(cx, cy, 10); else ring(cx, cy, 10, 2); } }

// ---- the gallery: each widget as it will stand there, with what it says now
static int areaY() { return TOP + MD; }
static void drawGallery() {
  if (gal.on == GAL_LOOK) { // the looks of one icon
    const int a = vis[sel], n = looksOf(a); page(APPS[a].name, "icon"); const int C = lo(n, turn ? 4 : 2), R_ = (n + C - 1) / C, w = 150, h = 150, tw = C * w + (C - 1) * MD, th = R_ * h + (R_ - 1) * MD; for (int i = 0; i < n; i++) app({(W - tw) / 2 + i % C * (w + MD), TOP + (KEYS - TOP - th) / 2 + i / C * (h + MD), w, h}, a, i, i == gal.look);
    keys("Cancel", "This one", IC_LEFT, IC_RIGHT); return;
  }
  const Widget& w = WIDGETS[gal.kind]; page(gal.at < 0 ? "Add a widget" : "Change widget"); static const char* const NAME[SZ_N] = {"Small", "Wide", "Square", "Large"}; const char* nm[SZ_N]; int n = 0, at = 0; for (int z = 0; z < SZ_N; z++) if (widFits(gal.kind, z)) { if (z == gal.size) at = n; nm[n++] = NAME[z]; }
  const Font &t = font(T_TITLE), &g = font(T_BODY); const int foot = KEYS - 26, y2 = foot - 26 - pitch(g) - 14 - t.cap, ty = areaY(), y1 = ty + (n > 1 ? (S.big ? 52 : 46) + MD : 0); if (n > 1) tabs(ty, nm, n, at);
  Rect r = {0, 0, wide(SW[gal.size]), high(SH[gal.size])}; r.x = (i16)((W - r.w) / 2); r.y = (i16)(y1 + (y2 - MD - y1 - r.h) / 2); rframe(r.x, r.y, r.w, r.h, R_CARD); w.draw(r, gal.size);
  putf({G, y2, IN, t.cap}, w.name, sized(w.name, IN, t), 1, A_MID); putf({G, y2 + t.cap + 18, IN, g.cap}, w.line, sized(w.line, IN, g), 1, A_MID); dotsAt(2 * foot + 4, WID_N, gal.kind);
  keys("Cancel", gal.at < 0 ? "Add" : "This one", IC_LEFT, IC_RIGHT);
}
static void lift() { memcpy(before, things(), count()); beforeN = count(); beforeSel = sel; moving = true; toast("Move it with the arrows"); }
static void toSize(int d) { int z = gal.size; do z = (z + d + SZ_N) % SZ_N; while (!widFits(gal.kind, z)); gal.size = (u8)z; }
static void gallery(int at) { if (at >= 0) at = from[at]; gal.on = GAL_WIDGET; gal.at = (i8)at; gal.kind = at < 0 ? 0 : (u8)widOf(things()[at]); gal.size = at < 0 ? (u8)SZ_S : (u8)sizeOf_(things()[at]); }
static bool keyGallery(Key k, Press) {
  if (k == K_BACK) { gal.on = GAL_OFF; return true; }
  if (gal.on == GAL_LOOK) { const int a = vis[sel], n = looksOf(a); if (k == K_OK) { if (u8* l = lookOf(a)) *l = gal.look; saveSettings(); gal.on = GAL_OFF; } else gal.look = (u8)((gal.look + (k == K_LEFT || k == K_UP ? n - 1 : 1)) % n); return true; }
  if (k == K_LEFT || k == K_RIGHT) { gal.kind = (u8)((gal.kind + (k == K_LEFT ? WID_N - 1 : 1)) % WID_N); if (!widFits(gal.kind, gal.size)) gal.size = SZ_S, widFits(gal.kind, SZ_S) ? (void)0 : toSize(1); return true; }
  if (k == K_UP || k == K_DOWN) { toSize(k == K_UP ? -1 : 1); return true; }
  static u8 h[HOME_MAX]; u8* const all = things(); int n = count(); const int most = lk ? OWN_MAX : HOME_MAX; const char* full = lk ? "There is no more room" : "Home holds no more"; const bool bare = lk && (gal.kind == 5 || gal.kind >= 14); const u8 w = (u8)(widget(gal.kind, gal.size) & (bare ? 127 : 255)); memcpy(h, all, (__SIZE_TYPE__)n); int at = gal.at;
  if (at >= 0) h[at] = w; else { if (n >= most) { toast(full); return true; } at = 0; while (at < n && wid(h[at])) at++; memmove(h + at + 1, h + at, n - at); h[at] = w; n++; } // a new one comes after the other widgets
  if (!fits(h, n)) { toast(full); return true; }
  memcpy(all, h, (__SIZE_TYPE__)n); count() = (u8)n; if (!belongs(w)) S.cat = 0; /* where it can be seen */ saveSettings(); gal.on = GAL_OFF; const bool fresh = gal.at < 0; gather(); for (sel = 0; sel < visN - 1 && from[sel] != at;) sel++; settle(); if (fresh) { lift(); } return true;
}

// ---- Home itself
void drawHome() {
  settle(); if (gal.on) { drawGallery(); return; } const int pg = spot[sel].page; bool told = false; for (int i = 0; i < visN; i++) told = told || (spot[i].page == pg && isWid(vis[i]) && tellsTime(widOf(vis[i]))); if (S.cat) page(S.cats[S.cat - 1], nullptr, !told); else page(longDate(now().day, true), nullptr, !told); // one clock is enough
  for (int i = 0; i < visN; i++) { if (spot[i].page != pg) continue; Rect r = rect(spot[i]); const int a = vis[i]; const bool on = i == sel; if (isWid(a)) { rframe(r.x, r.y, r.w, r.h, R_CARD); WIDGETS[widOf(a)].draw(r, sizeOf_(a)); if (on) hold(r, moving); } else { u8* l = lookOf(a); app(r, a, l ? *l : 0, on && !moving); if (on && moving) hold(r, true); } }
  dotsAt(y0_() + high(rows()) + KEYS, pages, pg); if (moving) keys("Cancel", "Drop", IC_LEFT, IC_RIGHT); else keys(IC_SLIDERS, "Open", IC_LEFT, IC_RIGHT, 3);
}
static void shift(int a, int b) { a = from[a]; b = from[b]; u8* const h = things(); u8 t = h[a]; if (a < b) memmove(h + a, h + a + 1, b - a); else memmove(h + b + 1, h + b, a - b); h[b] = t; gather(); } // what the category hides keeps its order
static void carry(Key k) { // to the next place it can have that way; what was there makes room
  static u8 was[HOME_MAX]; static Spot s[HOME_MAX]; u8* const h = things(); const int hn = count(); memcpy(was, h, (__SIZE_TYPE__)hn); const Spot o = spot[sel]; const int R_ = rows(), line = o.page * R_ + o.r; int best = -1; long cost = 1 << 30;
  for (int j = 0; j < visN; j++) { if (j == sel) continue; shift(sel, j); if (fits(h, hn) && place(vis, visN, s, false, cols(), R_)) { const Spot& q = s[j]; const int l = q.page * R_ + q.r, dl = l - line, dc = q.c - o.c; const bool v = k == K_UP || k == K_DOWN, back = k == K_UP || k == K_LEFT; if (v ? (back ? dl < 0 : dl > 0) : (back ? dl < 0 || (!dl && dc < 0) : dl > 0 || (!dl && dc > 0))) { long c = v ? iabs(dl) * 100L + iabs(dc) : iabs(dl) * 100L + (dl ? (back ? cols() - q.c : q.c) : iabs(dc)); c = c * 64 + iabs(j - sel); if (c < cost) cost = c, best = j; } } memcpy(h, was, (__SIZE_TYPE__)hn); gather(); }
  if (best >= 0) shift(sel, best), sel = best; settle(); curR = spot[sel].r; curC = spot[sel].c;
}
static void go(Key k) { // from cell to cell, over the pages and round again
  const int C = cols(), R_ = rows(); const Spot s = spot[sel]; int p = s.page, r = curR, c = curC;
  if (k == K_LEFT || k == K_RIGHT) { const int d = k == K_LEFT ? -1 : 1; c = d < 0 ? s.c - 1 : s.c + s.w; for (int guard = 0; guard < 4 * 5 * 6 + 9; guard++, c += d) { bool turned = false; if (c < 0 || c >= C) { r += d; c = d < 0 ? C - 1 : 0; turned = true; if (r < 0 || r >= R_) { p = (p + d + pages) % pages; r = d < 0 ? R_ - 1 : 0; } } int q = map_[p][r][c]; if (!q || q - 1 == sel) continue; if (d > 0 && turned && spot[q - 1].r < r) { c = spot[q - 1].c + spot[q - 1].w - 1; continue; } sel = q - 1; curR = r; curC = c; return; } return; } // a tall one was passed in the row above
  const int d = k == K_UP ? -1 : 1; r = d < 0 ? s.r - 1 : s.r + s.h; for (int guard = 0; guard < 4 * 5 + 5; guard++, r += d) { if (r < 0 || r >= R_) { p = (p + d + pages) % pages; r = d < 0 ? R_ - 1 : 0; } int best = 0; for (int e = 0; e < C && !best; e++) { if (c - e >= 0 && map_[p][r][c - e]) best = map_[p][r][c - e], c = e ? c - e : c; else if (c + e < C && map_[p][r][c + e]) best = map_[p][r][c + e], c = c + e; } if (!best || best - 1 == sel) continue; sel = best - 1; curR = r; curC = c; return; }
}
int catIcon(const char* n) { static const struct { const char* n; u8 ic; } K[] = {{"All", IC_GRID}, {"Essentials", IC_STAR}, {"Productivity", IC_WORK}, {"Reading", IC_READ}, {"Tools", IC_SLIDERS}, {"Games", IC_DICE}, {"System", IC_SETTINGS}, {"Work", IC_WORK}, {"Home", IC_HOME}, {"School", IC_READ}, {"Study", IC_READ}, {"Favourites", IC_STAR}, {"Favorites", IC_STAR}, {"Fun", IC_DICE}, {"Daily", IC_SUN}}; for (auto& k : K) if (eqi(k.n, n)) return k.ic; return IC_FOLDER; } // one of the owner's own is a folder, unless its name says more
static Got catDone; void catAsk(const char* start, int but, Got done) { // its name, until it is one that can be
  static i8 b; b = (i8)but; catDone = done; ask(but < 0 ? "New category" : "Rename", start, false, [](const char* s) { Str<24> n; for (; *s && n.n < 20; s++) if (*s != ':' && *s != '\n') n.ch(*s); n.trimHalf(); n.trim(); const char* w = catWrong(n, b); if (!w && ink(n, F_b22).r > 220) w = "A shorter name, please"; /* the tab over Home has to hold it */ if (w) { catAsk(n, b, catDone); toast(w); return; } catDone(n); });
}
static const char* catItem[CAT_MAX + 2]; static u8 catIc[CAT_MAX + 2], catAt[CAT_MAX + 2];
extern void editCategories();
static void showCat(int c) { if (S.cat != c) S.cat = (u8)c, sel = -1, saveSettings(); settle(); }
void categories() { // which of them Home shows: Back held. Only those with something in them
  int n = 0, at = 0; auto put = [&](const char* s, int ic, int c) { catItem[n] = s; catIc[n] = (u8)ic; catAt[n++] = (u8)c; }; put("All", catIcon("All"), 0); for (int c = 0; c < S.catN; c++) if (catSize(c)) { if (S.cat == c + 1) at = n; put(S.cats[c], catIcon(S.cats[c]), c + 1); } put("Edit categories", IC_EDIT, 255);
  menu("Categories", catItem, n, at, [](int i) { if (catAt[i] == 255) editCategories(); else showCat(catAt[i]); }, catIc);
}
static void moveCat(int a) { // where an app belongs
  static u8 who; who = (u8)a; int n = 0, at = 0; auto put = [&](const char* s, int ic, int c) { if (S.catOf[who] == c) at = n; catItem[n] = s; catIc[n] = (u8)ic; catAt[n++] = (u8)c; }; for (int c = 0; c < S.catN; c++) put(S.cats[c], catIcon(S.cats[c]), c); put("Only in All", catIcon("All"), CAT_NONE); if (S.catN < CAT_MAX) put("New category", IC_PLUS, 254);
  menu(APPS[a].name, catItem, n, at, [](int i) { auto into = [](int c) { catPut(who, c); saveSettings(); S96 t; if (c == CAT_NONE) t.set("Only in All now"); else t.add("Now in ").add(S.cats[c]); toast(t); if (sel >= visN) sel = visN - 1; settle(); }; if (catAt[i] == 254) catAsk("", -1, [](const char* s) { const int c = catNew(s); catPut(who, c); saveSettings(); S96 t("Now in "); t.add(S.cats[c]); toast(t); settle(); }); else into(catAt[i]); }, catIc);
}
static void removeIt() { const int k = from[sel]; u8* const h = things(); memmove(h + k, h + k + 1, count() - k - 1); count()--; saveSettings(); gather(); if (sel >= visN) sel = visN - 1; settle(); if (sel >= 0) curR = spot[sel].r, curC = spot[sel].c; }
enum { H_MOVE, H_ADD, H_CHANGE, H_REMOVE, H_LOOK, H_CAT };
static void homeMenu() {
  static const char* it[5]; static u8 ic[5], what[5]; int n = 0; const int a = vis[sel]; auto put = [&](const char* s, int i, int w) { it[n] = s; ic[n] = (u8)i; what[n++] = (u8)w; };
  put("Move", IC_MOVE, H_MOVE); if (isWid(a)) put("Change", IC_SWAP, H_CHANGE); else { if (looksOf(a) > 1) put("Icon", IC_IMAGE, H_LOOK); put("Category", IC_FOLDER, H_CAT); } put("Add a widget", IC_PLUS, H_ADD); if (isWid(a)) put("Remove", IC_TRASH, H_REMOVE);
  menu(isWid(a) ? WIDGETS[widOf(a)].name : APPS[a].name, it, n, 0, [](int i) { switch (what[i]) { case H_MOVE: lift(); break; case H_ADD: gallery(-1); break; case H_CHANGE: gallery(sel); break; case H_CAT: moveCat(vis[sel]); break;
    case H_LOOK: { u8* l = lookOf(vis[sel]); gal.look = l ? *l : 0; gal.on = GAL_LOOK; break; } case H_REMOVE: removeIt(); break; } }, ic);
}
static void keyMoving(Key k) { if (k == K_BACK) { memcpy(things(), before, beforeN); count() = beforeN; moving = false; gather(); sel = beforeSel; settle(); if (sel >= 0) curR = spot[sel].r, curC = spot[sel].c; } else if (k == K_OK) { moving = false; saveSettings(); } else carry(k); }
bool keyHome(Key k, Press p) {
  settle(); if (gal.on) return keyGallery(k, p); if (moving) { keyMoving(k); return true; }
  if (k == K_BACK) { if (p != P_LONG) return false; categories(); return true; } if (k != K_OK) { go(k); return true; }
  if (p == P_LONG) { homeMenu(); return true; } const int a = vis[sel]; if (!isWid(a)) { os::open(a); return true; } int arg, to = widApp(widOf(a), &arg); if (to >= 0) os::open(to, arg); return true;
}
// ---- the lock's own face
static void widgetAt(Rect r, int a, bool pic) { const bool bare = !isWid(a); if (pic) { rfill(r.x, r.y, r.w, r.h, R_CARD, 0); probeCover(r); } if (!bare || S.ownPic) rframe(r.x, r.y, r.w, r.h, R_CARD); WIDGETS[widOf(a)].draw(r, sizeOf_(a)); }
static void notice(Rect r, const char* t) { // what nobody answered, in black: the hour, and what it was
  rfill(r.x, r.y, r.w, r.h, R_CARD, 1); probeCover(r); const int cx = 2 * (r.x + 18 + 24), cy = 2 * r.y + r.h; icon(IC_BELL, 48, cx, cy, 0); probeAdd(PR_BOX, PF_MIDY | PF_ICON, r, 0, 0, iconInk(IC_BELL, 48, cx, cy)); Str<8> a; while (*t && *t != ' ') a.ch(*t++); while (*t == ' ') t++;
  const int x = r.x + 18 + 48 + 16, w = r.r() - x - SM; const Font &f = F_b34, &g = font(T_SMALL); const int h = f.cap + 15 + g.cap, y = r.y + (r.h - h) / 2; putf({x, y, w, f.cap}, a, f, 0); putf({x, y + f.cap + 15, w, g.cap}, t, g, 0);
}
bool drawOwn(const char* t) { // as it stands on the lock. A notice stands among the widgets: where there is room, or in the place of the last one that isn't a clock. False: it found none
  static Spot s[OWN_MAX + 1]; static u8 h[OWN_MAX + 1]; const bool was = lk; lk = true; const bool pic = S.ownPic && exists(pic::ownFile()); if (pic) os::gray(pic::ownFile()); int n = S.ownN, at = -1; auto here = [&](int k) { return place(h, k, s, false, cols(), rows()); };
  while (n && !fits(S.own, n)) n--; memcpy(h, S.own, (__SIZE_TYPE__)n); const bool asked = t && *t;
  if (asked) { for (int gone = n; gone >= 0 && at < 0; gone--) { if (gone < n && (tellsTime(widOf(S.own[gone])))) continue; int k = 0; for (int i = 0; i < n; i++) if (i != gone) h[k++] = S.own[i]; for (int q = 0; q < 2; q++) { h[k] = (u8)widget(0, q ? SZ_S : SZ_W); if (at < 0 && here(k + 1)) { at = k; n = k + 1; break; } } } if (at < 0) memcpy(h, S.own, (__SIZE_TYPE__)n); }
  here(n); for (int i = 0; i < n; i++) if (i == at) notice(rect(s[i]), t); else widgetAt(rect(s[i]), h[i], pic); lk = was; if (!n && !pic) ui::empty(IC_LOCK, "Nothing here yet", "Settings, Lock screen, Your own face."); return !asked || at >= 0;
}
static int homeSel;
void ownOpen() { homeSel = sel; lk = true; sel = -1; moving = false; gal.on = GAL_OFF; settle(); toast("OK changes, Back is done"); }
void ownClose() { if (!lk) return; if (moving) keyMoving(K_BACK); lk = false; gal.on = GAL_OFF; sel = homeSel; }
void ownDraw() {
  settle(); if (gal.on) { drawGallery(); return; } if (turn) stand(turn, false); if (!visN) ui::empty(IC_WIDGETS, "Nothing here yet", "OK adds a widget."); // without the picture: a moment that shows it takes a second, and here everything moves
  for (int i = 0; i < visN; i++) { const Rect r = rect(spot[i]); widgetAt(r, vis[i], false); if (i == sel) hold(r, moving); }
}
enum { O_MOVE, O_CHANGE, O_FRAME, O_ADD, O_REMOVE, O_PIC, O_FIRST };
static void ownMenu() {
  static const char* it[7]; static u8 ic[7], what[7]; int n = 0; auto put = [&](const char* s, int i, int w) { it[n] = s; ic[n] = (u8)i; what[n++] = (u8)w; }; if (sel >= 0) { put("Move", IC_MOVE, O_MOVE); put("Change", IC_SWAP, O_CHANGE); if (!S.ownPic) put(isWid(vis[sel]) ? "Without a frame" : "With a frame", IC_STOP, O_FRAME); /* over a picture all of them are cards with an edge */ } put("Add a widget", IC_PLUS, O_ADD); if (sel >= 0) put("Remove", IC_TRASH, O_REMOVE); put(S.ownPic ? "No picture behind" : "A picture behind", IC_IMAGE, O_PIC); put("As at first", IC_UNDO, O_FIRST);
  menu(sel >= 0 ? WIDGETS[widOf(vis[sel])].name : "Your own face", it, n, 0, [](int i) { switch (what[i]) { case O_MOVE: lift(); break; case O_CHANGE: gallery(sel); break; case O_ADD: gallery(-1); break; case O_REMOVE: removeIt(); break; case O_FRAME: S.own[from[sel]] ^= 128; saveSettings(); break; case O_FIRST: ownDefault(); sel = -1; saveSettings(); settle(); break;
    case O_PIC: if (!S.ownPic && !exists(pic::OWN)) { tell("A picture behind", "Open one in Files, hold OK and choose “Behind your own face”."); break; } S.ownPic = !S.ownPic; saveSettings(); break; } }, ic);
}
bool ownKey(Key k, Press p) { settle(); if (gal.on) return keyGallery(k, p); if (moving) { keyMoving(k); return true; } if (k == K_BACK) return false; if (k == K_OK) ownMenu(); else if (visN) go(k); return true; }
#ifdef X3_PROBE
extern "C" __attribute__((export_name("t_home"))) int t_home(int what) { settle(); return what == 8 ? S.cat : what == 9 ? visN : what == 10 ? S.catN : what == 11 ? lk : what == 12 ? S.ownN : what >= 400 && what < 400 + S.ownN ? S.own[what - 400] : what >= 200 && what < 200 + visN ? vis[what - 200] : what >= 300 && what < 300 + APP_N ? S.catOf[what - 300] : what == 0 ? sel < 0 ? -1 : vis[sel] : what == 1 ? pages : what == 2 ? gal.on : what == 3 ? moving : what == 4 ? S.homeN : what == 5 ? spot[sel].page : what == 6 ? spot[sel].r : what == 7 ? spot[sel].c : what >= 100 && what < 100 + S.homeN ? S.home[what - 100] : -1; }
#endif

// ---------------------------------------------------------------- quick settings: from any page
static i8 qs; void quickOpen() { qs = 0; }
enum { Q_WIFI, Q_KEYB, Q_ROTATE, Q_THEME, Q_TEXT, Q_QUIET, Q_SYNC, Q_FOCUS, Q_SEARCH, Q_SHOT, Q_CLEAN, Q_OFF, Q_N };
void drawQuick() { // black is on, a ring is chosen: nothing else has to be said
  const int A = 96, GAP = (480 - 4 * A) / 3, block = A + SM + XS + F_b18.cap, step = block + MD, x = (W - 480) / 2; int y = TOP + MD, h = y + 3 * step; if (!writing()) closeModal(); if (turn) { y = TOP + (KEYS - TOP - 3 * step + MD) / 2; h = KEYS; } probeCover({0, 0, W, H}); if (h < KEYS) fade(0, h, W, KEYS - h), fill(0, h, W, 3); fill(0, 0, W, h, 0); page("Quick settings");
  static const char* const NAME[Q_N] = {"Wi-Fi", "Keyboard", "Rotate", "Ink", "Large text", "Quiet", "Fetch", "Focus", "Search", "Capture", "Clean", "Power off"}; static const u8 IC[Q_N] = {IC_WIFI, IC_KEYBOARD, IC_ROTATE, IC_CONTRAST, IC_TEXT, IC_QUIET, IC_REFRESH, IC_FOCUS, IC_SEARCH, IC_CAMERA, IC_DROP, IC_POWER}; bool on[Q_N] = {S.wifi != 0, S.ble != 0, S.rotate != 0, S.dark != 0, S.big != 0, S.quiet != 0, sync::busy(), timer::t[1].on};
  for (int i = 0; i < Q_N; i++) button({x + i % 4 * (A + GAP), y + i / 4 * step, A, A}, i == Q_WIFI && !S.wifi ? (int)IC_WIFIOFF : IC[i], NAME[i], on[i], qs == i);
  keys("Back", qs <= Q_QUIET ? (on[qs] ? "Turn off" : "Turn on") : qs == Q_FOCUS && on[qs] ? "Open" : NAME[qs], IC_LEFT, IC_RIGHT);
}
static void offYes(int) { os::off(); }
extern void cleanGlass(); extern void bleSwitch(int on);
bool keyQuick(Key k, Press p) {
  if (k == K_BACK) return false; if (k == K_LEFT) qs = (i8)((qs + Q_N - 1) % Q_N); else if (k == K_RIGHT) qs = (i8)((qs + 1) % Q_N); else if (k == K_UP) qs = (i8)((qs + 8) % Q_N); else if (k == K_DOWN) qs = (i8)((qs + 4) % Q_N);
  else if (k == K_OK) switch (qs) {
    case Q_WIFI: S.wifi = !S.wifi; if (!S.wifi) remote::stop(false), hal_net_set(0); saveSettings(); break; case Q_KEYB: bleSwitch(!S.ble); break; case Q_ROTATE: S.rotate = !S.rotate; saveSettings(); break; case Q_THEME: S.dark = !S.dark; saveSettings(); break; case Q_TEXT: S.big = !S.big; saveSettings(); break; case Q_QUIET: S.quiet = !S.quiet; saveSettings(); break;
    case Q_SYNC: sync::start(true); return !toastLeft(); case Q_FOCUS: if (ui::writing()) { if (!timer::t[1].on) timer::start(1, timer::set(1) ? timer::left(1) : 1500); return false; } os::open(A_FOCUS, timer::t[1].on ? 1 : 2); return false; case Q_SEARCH: if (ui::writing()) toast("Finish writing first"); else os::open(A_SEARCH); return false; case Q_SHOT: { extern u8 shotSoon; shotSoon = 1; return false; } case Q_CLEAN: cleanGlass(); return false;
    case Q_OFF: confirm("Switch off?", "The lock screen keeps the time for weeks on one charge. Switched off, the X3 shows nothing new until you press Power.", "Power off", offYes); return false; }
  return true;
}
