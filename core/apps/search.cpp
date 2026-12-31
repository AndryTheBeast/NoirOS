// Search: one word finds notes, tasks, events, stories, cards, files and settings. What it finds opens where it belongs, and Back comes here again.
#include "../shell.h"
using namespace gfx; using namespace ui;
extern int setFind(int from, bool (*has)(const char* name, const char* group), const char** name, const char** group); extern void taskTick(const Task& t), taskMenu(const Task& t);
int kindIcon(const char* n, bool dir); // Files: the same drawing for the same kind
enum { K_SET, K_APP, K_NOTE, K_TASK, K_EVENT, K_STORY, K_CARD, K_FILE, KINDS }; static const char* const KIND[KINDS] = {"Settings", "Apps", "Notes", "To do", "Events", "News", "Wallet", "Files"}; static const u8 KICON[KINDS] = {IC_SETTINGS, IC_GRID, IC_NOTES, IC_TODO, IC_CALENDAR, IC_NEWS, IC_WALLET, IC_FILE};
constexpr int MOST = 56, FEW = 6; // of each kind, until one asks for all of it
struct Hit { u8 kind; i32 a; Str<92> t; Str<64> s; }; // a: a line, a day, a number, or where its path lies in the pool
struct Srch { List l; int n, rev, used, only; u16 found[KINDS]; Hit h[MOST]; struct { i8 head, hit, more; } it[MOST + 2 * KINDS]; int ni; char pool[3600]; bool full; }; static Srch& Q() { return os::mem<Srch>(); }
static Str<42> last; static u32 lastAt; static int lastSel, lastOnly = -1; // what was looked for the last time: whoever comes back finds it still there

// ---- are the words in it? Large and small letters, accents and hyphens make no difference
static Str<20> word[5]; static int nWord;
static u32 fold(const char*& p) { // the next letter that counts, 0 at the end
  static const char PLAIN[] = "aaaaaaaceeeeiiiidnooooo*ouuuuypsaaaaaaaceeeeiiiidnooooo/ouuuuypy"; for (;;) { if (!*p) return 0; const u32 c = utf8(p); if (c == '-' || c == '\'' || c == 0x2019 || c == 0x2010 || c == 0x2011 || c == 0xad) continue; if (c < 128) return (u32)(u8)low((char)c); if (c >= 0xc0 && c < 0x100) return (u32)(u8)PLAIN[c - 0xc0]; return c == 0x152 || c == 0x153 ? 'o' : c; }
}
static int where(const char* s, const char* w) { for (const char* p = s; *p; utf8(p)) { const char *a = p, *b = w; for (;;) { const u32 x = fold(b); if (!x) return (int)(p - s); if (fold(a) != x) break; } } return -1; }
static bool split_(const char* s) { nWord = 0; while (*s && nWord < COUNT(word)) { while (*s && (u8)*s <= ' ') s++; Str<20>& w = word[nWord].clear(); while ((u8)*s > ' ') w.ch(*s++); w.trimHalf(); const char* p = w; if (fold(p)) nWord++; } return nWord > 0; }
static u32 marks(const char* s) { u32 m = 0; for (int i = 0; i < nWord; i++) if (where(s, word[i]) >= 0) m |= 1u << i; return m; }
static bool has(const char* a, const char* b) { return (marks(a) | (b ? marks(b) : 0)) == (1u << nWord) - 1; }
static u32 inFile(const char* path, u32 from, u32 n, u32 got, Str<64>* around) { // the same over a file of any length; around: the words beside the first one that is found
  int h = hal_open(path, 0); if (h < 0) return got; Lent<char[1100]> lent_; auto& b = lent_.t; hal_seek(h, from); int keep = 0; const u32 all = (1u << nWord) - 1; bool shown = false;
  while (n && (got != all || !shown)) { const int k = hal_read(h, b + keep, (int)lo<u32>(n, sizeof b - 1 - (u32)keep)); if (k <= 0) break; n -= (u32)k; for (int i = keep; i < keep + k; i++) if (!b[i]) b[i] = ' '; const int e = keep + k; b[e] = 0;
    for (int i = 0; i < nWord; i++) if (!(got >> i & 1) || !shown) if (int p = where(b, word[i]); p >= 0) { got |= 1u << i; if (!shown && around) { shown = true; int q = p; while (q > 0 && p - q < 24 && (u8)b[q - 1] >= ' ') q--; while (q < p && q > 0 && (u8)b[q - 1] > ' ') q++; around->clear(); bool gap = false; for (; b[q]; q++) { if ((u8)b[q] <= ' ') { gap = around->n > 0; continue; } if (around->n > 56) { around->trimHalf(); around->add("…"); break; } if (gap) around->ch(' '), gap = false; around->ch(b[q]); } } if (!around) shown = true; }
    keep = lo(80, e); while (keep && ((u8)b[e - keep] & 0xc0) == 0x80) keep--; memmove(b, b + e - keep, (__SIZE_TYPE__)keep); }
  hal_close(h); return got;
}

// ---- looking
static bool room(int kind) { Srch& q = Q(); q.found[kind]++; return q.n < MOST && (q.only >= 0 || q.found[kind] <= FEW); }
static Hit& put_(int kind, i32 a, const char* t, const char* s = "") { Srch& q = Q(); Hit& h = q.h[q.n++]; h.kind = (u8)kind; h.a = a; h.t.fit(t); h.s.fit(s); return h; }
static int keepPath(const char* p) { Srch& q = Q(); const int k = len(p) + 1; if (q.used + k > (int)sizeof q.pool) return -1; memcpy(q.pool + q.used, p, (__SIZE_TYPE__)k); q.used += k; return q.used - k; }
static bool want(int kind) { return Q().only < 0 || Q().only == kind; }
static S48 whenSaid(const Event& e, int day) { S48 s(fmtRel(day)); if (e.from >= 0) s.add(", ").add(fmtMin(e.from)); if (e.again) s.add(e.yearly ? ", every year" : ", it repeats"); return s; }
static void files() { // folder by folder, those that wait lie one after the other in lineIn. A card with a hundred thousand files is not worth the wait: it stops, and says so
  static DirEnt e; char* const w = lineIn; const int W_ = sizeof lineIn; int used = 0, seen = 0; auto wait = [&](const char* p) { const int k = len(p) + 1; if (used + k <= W_) memcpy(w + used, p, (__SIZE_TYPE__)k), used += k; else Q().full = true; }; wait("/"); const u32 t0 = hal_ms();
  while (used) { Path dir(w); const int k = len(w) + 1; memmove(w, w + k, (__SIZE_TYPE__)(used - k)); used -= k; int h = hal_dir(dir); if (h < 0) continue;
    while (hal_next(h, &e) == 1) { if (e.name[0] == '.' || (dir.n == 1 && (eqi(e.name, BASE + 1) || eqi(e.name, "System Volume Information")))) continue; if (++seen > 6000 || hal_ms() - t0 > 12000) { Q().full = true; break; } if (dir.n + len(e.name) > 240) continue; Path p(dir); if (p.n > 1) p.ch('/'); p.add(e.name); if (e.dir) wait(p); if (eqi(dir, "/Notes") && endsi(e.name, ".txt")) continue; /* those stand under Notes */ if (!has(e.name, nullptr) || !room(K_FILE)) continue; const int at = keepPath(p); if (at < 0) { Q().full = true; continue; } S96 s; if (dir.n > 1) s.add("in ").add(dir + 1); else s.set(e.dir ? "A folder on the card" : "On the card"); put_(K_FILE, at, e.name, s).a = e.dir ? -1 - at : at; }
    hal_close(h); if (seen > 6000 || hal_ms() - t0 > 12000) break; }
}
static void row(int i, Row& r);
static void look() {
  Srch& q = Q(); q.n = q.used = q.ni = 0; q.full = false; memset(q.found, 0, sizeof q.found); q.only = lastOnly; q.rev = todo::rev + cal::rev; if (!split_(last)) { q.l.set(0, row); return; }
  if (want(K_SET)) { const char *n, *g; for (int k = -1; (k = setFind(k + 1, has, &n, &g)) >= 0;) if (room(K_SET)) put_(K_SET, k, n, g); }
  if (want(K_APP)) for (int i = 0; i < APP_N; i++) if (i != A_SETTINGS && has(APPS[i].name, nullptr) && room(K_APP)) put_(K_APP, i, APPS[i].name);
  if (want(K_NOTE)) { static DirEnt e; int h = hal_dir("/Notes"); if (h >= 0) { // the names first, then what is in them: one folder open and one file, no more
    while (hal_next(h, &e) == 1) { if (e.dir || e.name[0] == '.' || !endsi(e.name, ".txt") || len(e.name) > 230) continue; Path p("/Notes/"); p.add(e.name); Str<64> s; const u32 all = (1u << nWord) - 1; if (inFile(p, 0, 1u << 20, marks(e.name), &s) != all) continue; if (!s.n) s = fmtAgo(e.time).s; if (!room(K_NOTE)) continue; const int at = keepPath(p + 7); if (at < 0) { q.full = true; continue; } Path n(e.name); n.s[n.n -= 4] = 0; put_(K_NOTE, at, n, s); } hal_close(h); } }
  if (want(K_TASK)) { Task t; for (int no = -1; (no = todo::from(no + 1, t, has)) >= 0;) if (room(K_TASK)) put_(K_TASK, no, t.what, t.done ? "" : t.rep ? todo::EVERY[t.rep] : ""); }
  if (want(K_EVENT)) { Event e; int day; for (int no = -1; (no = cal::from(no + 1, e, day, has)) >= 0;) if (room(K_EVENT)) { S96 s(whenSaid(e, day)); if (e.where.n) s.add(" · ").add(e.where); put_(K_EVENT, day, e.what, s); } }
  if (want(K_STORY)) for (int kept = 0; kept < 2; kept++) { static Story s; for (int i = 0; news::nth(i, kept, s); i++) { if (kept && news::here(s.hash)) continue; const u32 m = marks(s.title) | marks(s.src); const char* const f = nullptr; (void)f; if (inFile(kept ? news::keptFile(s.hash) : news::bodyFile(news::slot), s.off, s.len, m, nullptr) != (1u << nWord) - 1 || !room(K_STORY)) continue; S96 l(s.src); l.add(" · ").add(fmtAgo(s.time)); put_(K_STORY, (i32)s.hash, s.title, l); } }
  if (want(K_CARD)) { Lines in("/x3os/wallet.txt"); for (int no = 0; in.ok() && in.next(lineIn, sizeof lineIn); no++) { const int b = find(lineIn, '|'); if (*lineIn == '#' || b < 1) continue; lineIn[b] = 0; Str<92> n(lineIn); n.trim(); if (has(n, nullptr) && room(K_CARD)) put_(K_CARD, no, n); } }
  if (want(K_FILE)) files();
  for (int k = 0; k < KINDS; k++) { int first = -1, n = 0; for (int i = 0; i < q.n; i++) if (q.h[i].kind == k) { if (first < 0) first = q.ni, q.it[q.ni++] = {(i8)k, -1, -1}; q.it[q.ni++] = {-1, (i8)i, -1}; n++; } if (q.found[k] > n && n) q.it[q.ni++] = {-1, -1, (i8)k}; }
  q.l.set(q.ni, row); q.l.sel = (i16)clamp(lastSel, 0, hi(0, q.ni - 1)); q.l.settle(1);
}
static void row(int i, Row& r) {
  Srch& q = Q(); auto& x = q.it[i]; if (x.head >= 0) { r.head = true; r.title.set(KIND[x.head]); return; } if (x.more >= 0) { int n = 0; for (int k = 0; k < q.n; k++) n += q.h[k].kind == x.more; r.title.num(q.found[x.more] - n).add(" more"); r.icon = IC_MORE; r.own = r.plain = true; if (q.only < 0) r.end = E_GO; return; }
  const Hit& h = q.h[x.hit]; r.title.set(h.t); r.sub.set(h.s); r.lines = 2; r.own = h.kind <= K_APP; r.icon = h.kind == K_APP ? APPS[h.a].icon : h.kind == K_FILE ? (u8)kindIcon(h.t, h.a < 0) : KICON[h.kind]; if (h.kind == K_TASK) { Task t; if (todo::from(h.a, t, nullptr) == h.a) { r.icon = 0; r.check = t.done ? 2 : 1; r.done = t.done; if (t.due && !t.done) r.val.set(fmtRel(t.due)); } }
}
static void ask_() { ask("Search", "", false, [](const char* s) { last.set(s); last.trim(); lastSel = 0; lastOnly = -1; os::busy(); look(); }, false, 40); }
void searchOpen(int back) { if (last.n && (back || hal_ms() - lastAt < 600000)) { os::busy(); look(); } else { last.clear(); lastOnly = -1; ask_(); } }
void searchClose() { lastSel = Q().l.sel; lastAt = hal_ms(); }
bool searchType(u32 c) { if (c <= ' ') return false; ask_(); return true; } // someone just starts to write
static const Hit* hit() { Srch& q = Q(); return q.ni && q.it[q.l.sel].hit >= 0 ? &q.h[q.it[q.l.sel].hit] : nullptr; }
void searchDraw() {
  Srch& q = Q(); if (last.n && q.rev != todo::rev + cal::rev) lastSel = q.l.sel, look(); page("Search", last.n ? last.s : nullptr);
  if (!last.n) empty(IC_SEARCH, "What do you look for?", "Press OK and write a word of it."); else if (!q.ni) empty(IC_SEARCH, "Nothing found", q.full ? "There are too many files to look at all of them." : "Another word, or only a part of it?"); else q.l.draw();
  const Hit* h = hit(); listKeys(!q.ni ? "Look" : h && h->kind == K_TASK ? h->t.n && [&] { Task t; return todo::from(h->a, t, nullptr) == h->a && t.done; }() ? "Undo" : "Done" : "Open", q.ni ? 2 : 0, q.ni);
}
static void menu_() { static const char* const it[2] = {"Search for something else", "Look again"}; static const u8 ic[2] = {IC_SEARCH, IC_REFRESH}; menu(last, it, 2, 0, [](int i) { if (!i) ask_(); else os::busy(), look(); }, ic); }
bool searchKey(Key k, Press p) {
  Srch& q = Q(); if (k == K_BACK) { if (q.only < 0) return false; lastOnly = -1; lastSel = 0; look(); return true; } if (k != K_OK) return q.l.key(k); if (!q.ni) { ask_(); return true; }
  auto& x = q.it[q.l.sel]; if (x.more >= 0 && p != P_LONG) { if (q.only < 0) { lastOnly = x.more; lastSel = 0; os::busy(); look(); } return true; } const Hit* h = hit(); if (h && h->kind == K_TASK) { Task t; if (todo::from(h->a, t, nullptr) == h->a) { if (p == P_LONG) taskMenu(t); else taskTick(t); } return true; } if (p == P_LONG) { menu_(); return true; } if (!h) return true;
  const int kind = h->kind; const i32 a = h->a; Path t(kind == K_NOTE ? q.pool + a : kind == K_FILE ? q.pool + (a < 0 ? -1 - a : a) : ""); os::wanted = t; int to = A_FILES, arg = -1; switch (kind) { case K_SET: to = A_SETTINGS; arg = 1000 + a; break; case K_APP: to = a; arg = 0; break; case K_NOTE: to = A_NOTES; break; case K_EVENT: to = A_TODAY; arg = a; break; case K_STORY: to = A_NEWS; arg = a; break; case K_CARD: to = A_WALLET; arg = a + 1; break; }
  os::openFrom(A_SEARCH, to, arg); return true;
}
#ifdef X3_PROBE
extern "C" __attribute__((export_name("t_search"))) int t_search(int what) { const Hit* h = hit(); return !what ? Q().l.sel : h ? h->kind : -1; }
#endif
