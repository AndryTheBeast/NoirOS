// Settings, System, Update: which version this is, whether there is a newer one, what is new in it, and the way back. And the page that stands there while one goes in
#include "../shell.h"
#include "../update.h"
using namespace gfx; using namespace ui; using update::Version;
enum { U_MAIN, U_NEW, U_ALL, U_SURE }; enum { D_GET, D_STOP, D_LOOK, D_NEW, D_AUTO, D_BACK, D_ALL, D_N }; constexpr int LEAVES = 24;
struct Upd { u8 page_, from, leaf, leaves, act[D_N]; List l, all, need; int n; u32 read; Version v[update::MOST], pick; u16 cut[LEAVES]; }; static_assert(4096 + sizeof(Upd) <= os::ARENA); static Upd& U() { return *(Upd*)(os::arena + 4096); } // behind what Settings keeps
static void rows(), row(int i, Row& r), old(int i, Row& r), needs(int i, Row& r);
static S48 mb(u32 b) { S48 s; const u32 t = (b + 50000) / 100000; return s.num((int)(t / 10)).ch('.').num((int)(t % 10)).add(" MB"); }
static bool mine(const Version& v) { return eq(v.v, VERSION); }
static void toNew(const Version& v) { Upd& u = U(); u.pick = v; u.from = u.page_; u.page_ = U_NEW; u.leaf = u.leaves = 0; } static void toSure(const Version& v) { Upd& u = U(); u.pick = v; u.from = u.page_; u.page_ = U_SURE; }
bool updateNew() { static Version v; return update::find(update::came, v) && update::number(v.v) == update::number(VERSION); }
void updOpen(int how) { Upd& u = U(); blank(u); update::stands = true; rows(); static Version v; if (how == 2 && update::find(VERSION, v)) toNew(v); }
void updClose() { update::stands = false; }

// ---- the page: the logo and what is known, then the lines
static int which(int i) { Upd& u = U(); return i < COUNT(u.act) ? (int)u.act[i] : (int)D_N; }
static void rows() { // what makes no sense just now isn't there
  Upd& u = U(); int n = 0; const bool on = update::busy(); Str<12> b; if (u.read != update::looked + 1) u.read = update::looked + 1, u.n = update::versions(u.v, update::MOST); if (on) u.act[n++] = D_STOP; else if (update::newer()) u.act[n++] = D_GET; if (!on) u.act[n++] = D_LOOK; if (u.n) u.act[n++] = D_NEW; u.act[n++] = D_AUTO; if (!on && update::back(b)) u.act[n++] = D_BACK; if (!on && u.n > 1) u.act[n++] = D_ALL; if (u.l.n != n) u.l.set(n, row);
}
static void row(int i, Row& r) {
  r.own = r.plain = true; r.end = E_GO; Upd& u = U(); static Version v; const char* n = update::newer(); switch (which(i)) {
    case D_GET: r.title.set("Install ").add(n); r.plain = false; if (update::find(n, v)) r.val.set(mb(v.size)); break; case D_STOP: r.title.set("Stop"); r.end = E_NONE; break; case D_LOOK: r.title.set("Look for a newer one"); r.end = E_NONE; break;
    case D_NEW: r.title.set("What is new"); r.val.set(u.v[0].v); break; case D_AUTO: r.title.set("Look by itself"); r.end = S.updates ? E_ON : E_OFF; break; case D_BACK: { Str<12> b; update::back(b); r.title.set("Go back to ").add(b); break; } case D_ALL: r.title.set("All versions"); r.val.num(u.n); break; }
}
static S48 date(int day, bool brief = false) { const Date d = dateOf(day); S48 s; return s.num(d.d).ch(' ').add(MONTH[d.m - 1], brief ? 3 : 20).ch(' ').num(d.y); }
static void known(int& y, bool draw) { // two lines: what is going on, and more about it
  const Font &t = font(T_TITLE), &b = font(T_BODY); S96 s, l; const char* n = update::newer(); const Clock c = clockAt(S.city, update::looked); using namespace update;
  const bool half = IN < 440; if (state == LOOKS) s.set(half ? "Looking" : "Looking for a newer one"), l.set("on the page of NoirOS"); else if (state == FETCHES) s.set(goal.v).add(" is on its way"), l.set(mb(done())).add(" of ").add(mb(goal.size)); else if (state == CHECKS) s.set("Checking ").add(goal.v), l.set("Is it whole, and is it ours?");
  else { if (n) s.set(n).add(" is here"); else s.set(looked ? "This is the newest" : "Version " OS_VERSION); if (!looked) { if (since) l.set(half ? "Since " : "Here since ").add(date(since, half)); } else { const S48 d = fmtRel(c.day); l.set("Looked ").add(d.s, 1); if (l.n && c.day >= now().day - 1) l.s[l.n - 1] = low(l.s[l.n - 1]); l.add(d.s + 1); if (c.day == now().day) l.add(" at ").add(fmtMin(c.h * 60 + c.m)); } }
  if (draw) putf({G, y, IN, t.cap}, s, sized(s, IN, t), 1, A_MID); y += t.cap + 20; if (state == FETCHES) { if (draw) bar({LG, y, W - 2 * LG, 14}, (int)(done() / 1024), (int)(goal.size / 1024)); y += 14 + 20; } if (draw && l.n) putf({G, y, IN, b.cap}, l, sized(l, IN, b), 1, A_MID); y += b.cap;
}
static void head(int y0, int y1) { const bool side = IN < 440; const int s = side ? 88 : 128; int h = 0; known(h, false); const int m = brand(0, s, false, false); int y = y0 + (y1 - y0 - m - 36 - h) / 2; brand(y, s); y += m + 36; known(y, true); }
static void mainPage() {
  Upd& u = U(); rows(); page("Update", VERSION); if (update::net()) os::wakeIn(1000); const int h = u.l.n * rowHigh(1); if (turn) { const int L = split(300); { Col c(0, L); head(TOP, KEYS); } Col c(L, W - L); edge = true; u.l.draw(hi(TOP, TOP + (KEYS - TOP - h) / 2)); edge = false; } else { const int y1 = KEYS - 12 - h; head(TOP, y1); u.l.draw(y1); }
  const int a = which(u.l.sel); listKeys(a == D_AUTO ? (S.updates ? "Turn off" : "Turn on") : a == D_LOOK ? "Look" : a == D_STOP ? "Stop" : "Open");
}

// ---- what is new: the version's own words, from the list, page by page
static int words(int leaf, bool draw) { // draws one page of it, or counts them: gives how many there are
  Upd& u = U(); Lines in(update::LIST); static char l[600]; bool on = false; const Font &b = font(T_BODY); const int top = TOP + 24, end = KEYS - 24; int y = top, at = 0;
  while (in.ok() && in.next(l, sizeof l)) { if (starts(l, "version ")) { if (on) break; const char* p = l + 8; on = starts(p, u.pick.v) && p[u.pick.v.n] == ' '; continue; } if (!on || !*l) continue;
    const bool dot = starts(l, "- "); const char* t = dot ? l + 2 : l; const int x = dot ? 28 : 0, th = para(G + x, 0, IN - x, 14, t, b, 1, A_LEFT, false); if (y > top && y + th > end) at++, y = top; if (draw && at == leaf) { if (dot) disc(2 * G + 12, 2 * y + b.cap, 10); para(G + x, y, IN - x, 14, t, b); } y += th + (dot ? 24 : 30); }
  return at + 1;
}
static void newPage() {
  Upd& u = U(); S48 at; if (!u.leaves) u.leaves = (u8)lo(words(-1, false), 99); if (u.leaves > 1) at.num(u.leaf + 1).add(" of ").num(u.leaves); S48 t(u.pick.v); page(t, u.leaves > 1 ? at.s : nullptr); words(u.leaf, true); pair = 1;
  keys("Back", mine(u.pick) ? Hint() : Hint(IC_DOWNLOAD), u.leaves > 1 ? Hint(IC_UP) : Hint(), u.leaves > 1 ? Hint(IC_DOWN) : Hint());
}

// ---- all of them, and what one of them needs
static void old(int i, Row& r) { const Version& v = U().v[i]; r.title.set(v.v); r.own = true; r.plain = !mine(v); r.end = E_GO; r.sub = S96(date(v.day)); r.val.set(mine(v) ? "This one" : mb(v.size).s); }
static void needs(int i, Row& r) {
  const Version& v = U().pick; const bool in = update::isIn(v); r.own = true; const int pc = hal_battery(); S48 t; if (i == 0) { r.title.set("Battery"); r.sub.set("more than ").num(update::ENOUGH).ch('%'); r.check = pc > update::ENOUGH ? 2 : 1; if (pc >= 0) r.val.num(pc).ch('%'); else r.val.set("Not known"); }
  else if (i == 1) { r.title.set("The card"); const u32 need = v.size / 1000000 + 2, left = hal_card() ? hal_space(0) : 0; r.sub.num((int)need).add(" MB of room"); r.check = hal_card() && (in || left >= need) ? 2 : 1; if (!hal_card()) r.val.set("None"); else r.val.num(left >= 1000 ? (int)(left / 1000) : (int)left).add(left >= 1000 ? " GB" : " MB"); }
  else { r.title.set("Wi-Fi"); r.sub.set(in ? "not needed any more" : "to fetch "); if (!in) r.sub.add(mb(v.size)); r.check = in || S.wifi ? 2 : 1; r.val.set(in ? "It is here" : S.wifi ? "On" : "Off"); }
}
static void surePage() {
  Upd& u = U(); const Version& v = u.pick; const bool down = update::number(v.v) < update::number(VERSION); page(S48("Install ").add(v.v)); const Font& b = font(T_BODY); Str<300> s; char o[24]; const int other = hal_other(o, sizeof o);
  s.set("It is fetched to the card, checked, and put beside this version, which stays as the way back. That takes a few minutes."); if (other == 2) s.add(" It takes the place of Xteink’s own system."); if (v.data < update::DATA) s.add(" It can’t read everything this version keeps."); else if (down) s.add(" What you wrote stays.");
  u.need.set(3, needs); const int h = 3 * rowHigh(2), th = para(G, 0, IN, 12, s, b, 1, A_EVEN, false); faint = 2;
  if (turn) { const int L = split(300); { Col c(0, L); const int t2 = para(G, 0, IN, 14, s, b, 1, A_EVEN, false); para(G, TOP + (KEYS - TOP - t2) / 2, IN, 14, s, b, 1, A_EVEN); } Col c(L, W - L); edge = true; u.need.draw(TOP + (KEYS - TOP - h) / 2); edge = false; } else { const int y = TOP + (KEYS - TOP - h - 36 - th) / 2; u.need.draw(y); para(G, y + h + 36, IN, 12, s, b, 1, A_EVEN); }
  faint = 0; keys("Back", update::missing(v) == update::FINE ? Hint("Start") : Hint(), Hint(), Hint());
}
void updDraw() { switch (U().page_) { case U_MAIN: mainPage(); break; case U_NEW: newPage(); break; case U_ALL: { Upd& u = U(); page("All versions"); u.all.set(u.n, old); u.all.draw(); listKeys(); break; } case U_SURE: surePage(); break; } }

static void choose(const Version& v) { Str<12> b; static Str<12> way; if (mine(v)) { toNew(v); return; } if (update::back(b) && eq(b, v.v)) { way = b; S48 t("Go back to "); t.add(b).ch('?'); confirm(t, "It is in the X3 already and starts at once. What you wrote stays.", "Yes", [](int) { update::goBack(); }); return; } toSure(v); }
bool updKey(Key k, Press p) {
  Upd& u = U(); static Version v; if (p == P_LONG) return true; switch (u.page_) {
    case U_MAIN: { if (k == K_BACK) { updClose(); return false; } if (k != K_OK) { u.l.key(k); return true; } switch (which(u.l.sel)) { case D_GET: if (update::find(update::newer(), v)) toSure(v); break; case D_STOP: update::stop(); break; case D_LOOK: update::look(true); break; case D_NEW: toNew(u.v[0]); break; case D_AUTO: S.updates = !S.updates; saveSettings(); break;
      case D_BACK: { Str<12> b; if (update::back(b)) blank(v), v.v = b, choose(v); break; } case D_ALL: u.page_ = U_ALL; break; } return true; }
    case U_NEW: if (k == K_BACK) u.page_ = u.from; else if (k == K_OK) { if (!mine(u.pick)) { const u8 was = u.from; choose(u.pick); if (u.page_ == U_SURE) u.from = was; } } else if (const int to = u.leaf + (k == K_LEFT || k == K_UP ? -1 : 1); to >= 0 && to < u.leaves) u.leaf = (u8)to; return true;
    case U_ALL: if (k == K_BACK) u.page_ = U_MAIN; else if (k != K_OK) u.all.key(k); else toNew(u.v[u.all.sel]); return true;
    case U_SURE: if (k == K_BACK) u.page_ = u.from; else if (k == K_OK && update::start(u.pick)) u.page_ = U_MAIN; return true; }
  return true;
}
void drawChange() { // the night goes over the logo as far as the new version is in
  const int s = turn ? 144 : 176; const u32 all = hi(1u, update::goal.size), n = lo(update::done(), all); const int night = (int)((u64)n * 10 / all) * s / 10, h = brand(0, s, false, false); const Font &t = F_b34, &b = F_r26; const char* say = "Leave the card in. It starts anew by itself."; const int th = para(LG, 0, W - 2 * LG, 3, say, b, 1, A_MID, false); int y = (H - h - 48 - t.cap - 26 - th) / 2;
  brand(y, s, false, true, night); y += h + 48; S48 l; l.set(n >= all ? "Starting " : "Installing ").add(update::goal.v); putf({G, y, IN, t.cap}, l, t, 1, A_MID); y += t.cap + 26; para(LG, y, W - 2 * LG, 3, say, b, 1, A_MID);
}
