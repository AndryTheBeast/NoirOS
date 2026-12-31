// Files: the whole card. Notes: the folder /notes with a pen.
#include "../reader.h"
using namespace gfx; using namespace ui;
static Path join(const char* a, const char* b) { Path p(a); if (p.n > 1) p.ch('/'); p.add(b); return p; }
static bool fits(const char* a, const char* b) { return len(a) + len(b) + 2 < 250; }
static const char* ext(const char* n) { const char* e = ""; for (; *n; n++) if (*n == '.') e = n + 1; return e; }
static Path plainName(const char* n) { Path o(n); const char* x = ext(n); if (*x && o.n > len(x) + 1) o.s[o.n -= len(x) + 1] = 0; return o; }
static bool isText(const char* n) { static const char* const T[] = {"txt", "md", "csv", "log", "json", "xml", "html", "htm", "ini", "yaml", "yml", "srt", "c", "cpp", "h", "js", "py", "go"}; for (auto t : T) if (eqi(ext(n), t)) return true; return false; }
static bool isPic(const char* n) { static const char* const T[] = {"jpg", "jpeg", "jpe", "jfif", "png", "gif", "bmp", "xth", "xtg", "xtge", "webp", "heic"}; for (auto t : T) if (eqi(ext(n), t)) return true; return false; } // the last three only to say what they are
static const char *const BIN = "/Bin", *const BINS = "/x3os/bin.txt"; // what is deleted lies in a folder of its own for a month; bin.txt: 20818 its name there|/Notes/where it was
int kindIcon(const char* n, bool dir) { return dir ? IC_FOLDER : isPic(n) ? IC_IMAGE : isText(n) ? IC_TEXT : IC_FILE; }
// a folder with all that is in it, without going deeper into the stack than one name
static bool removeAll(const char* path) {
  static DirEnt e; for (int guard = 0; guard < 100000; guard++) { Path p(path); for (;;) { int k = hal_stat(p); if (k < 0) return hal_card(); if (k == 0) { if (hal_remove(p) < 0) return false; break; } int h = hal_dir(p); if (h < 0) return false; int r = hal_next(h, &e); hal_close(h); if (r < 0) return false; if (r == 0) { if (hal_remove(p) < 0) return false; if (eq(p, path)) return true; break; } if (!fits(p, e.name)) return false; p = join(p, e.name); } } return false;
}
static int countIn(const char* path) { static DirEnt e; int h = hal_dir(path), n = 0; if (h < 0) return -1; while (hal_next(h, &e) == 1) n++; hal_close(h); return n; }

struct Ent { u16 name; u8 dir; u32 size, time; };
struct Files { List l; Path path; int n, more; bool ok; Ent e[300]; char pool[9000]; int used; u8 view, shown; bool foreign, alone; i16 root; Reader r; }; static Files& F() { return os::mem<Files>(); } // view: 0 the list, 1 text, 2 a picture, 3 about a file. foreign: a kind the X3 can't open. alone, root: a file or a folder that was found elsewhere, and Back leads there again
static struct { Path from; bool cut, on; } clip_; // waits until it is put somewhere, also while Files is closed
static const char* nameAt(int i) { return F().pool + F().e[i].name; }
static bool before(const char* a, bool da, const char* b, bool db) { if (da != db) return da; for (; *a && *b; a++, b++) { if (isDigit(*a) && isDigit(*b)) { int u, v, x = toInt(a, &u), y = toInt(b, &v); if (x != y) return x < y; a += u - 1; b += v - 1; continue; } if (low(*a) != low(*b)) return (u8)low(*a) < (u8)low(*b); } return !*a && *b; } // 2 before 10
static Path sel(); static bool atBin(int i) { return F().path.n == 1 && F().e[i].dir && eq(nameAt(i), BIN + 1); } static bool inBin() { return eq(F().path, BIN) || starts(F().path, "/Bin/"); }
static void load(const char* want) {
  Files& f = F(); static DirEnt e; f.n = f.more = f.used = 0; int h = hal_dir(f.path); f.ok = h >= 0; if (f.ok) { int r; while ((r = hal_next(h, &e)) == 1) { if (e.name[0] == '.' || (!S.sysFiles && f.path.n == 1 && (eqi(e.name, BASE + 1) || eqi(e.name, "System Volume Information")))) continue; int k = len(e.name) + 1; if (f.n >= COUNT(f.e) || f.used + k > COUNT(f.pool)) { f.more++; continue; } int i = f.n++; while (i > 0 && before(e.name, e.dir, nameAt(i - 1), f.e[i - 1].dir)) { f.e[i] = f.e[i - 1]; i--; } memcpy(f.pool + f.used, e.name, k); f.e[i] = {(u16)f.used, e.dir, e.size, e.time}; f.used += k; } if (r < 0) f.ok = false; hal_close(h); }
  extern void fileRow(int, Row&); f.l.set(f.n + (f.more > 0), fileRow); if (want) for (int i = 0; i < f.n; i++) if (eq(nameAt(i), want)) { f.l.sel = (i16)i; f.l.settle(1); }
}
void fileRow(int i, Row& r) { Files& f = F(); if (i >= f.n) { r.title.num(f.more).add(" more do not fit here"); r.icon = IC_INFO; r.plain = r.own = true; return; } const Ent& e = f.e[i]; r.title.set(nameAt(i)); r.lines = 4; /* your names stand there whole */ r.icon = (u8)(atBin(i) ? IC_TRASH : kindIcon(nameAt(i), e.dir)); r.plain = !e.dir; if (e.dir) r.end = E_GO; else r.val.set(fmtSize(e.size)); }
static void openAt(int i); void filesOpen(int notes) { Files& f = F(); f.path.set(notes ? "/Notes" : "/"); if (notes < 0) { f.path = os::wanted; int i = f.path.n - 1; while (i > 0 && f.path.s[i] != '/') i--; static Str<250> name; name.set(f.path.s + i + 1); f.path.s[f.path.n = hi(1, i)] = 0; load(name); if (f.l.sel < f.n && eq(nameAt(f.l.sel), name)) f.alone = true, openAt(f.l.sel); if (f.view == 0) f.alone = false, f.root = (i16)f.path.n; return; } load(nullptr); }
static void showPic(int i) { Files& f = F(); f.l.sel = (i16)i; f.l.settle(1); os::busy(); if (const img::Why w = pic::toView(join(f.path, nameAt(i)))) { f.view = 0; tell("It can’t be shown", pic::why(w)); return; } os::grayNew(); f.view = 2; f.shown = (u8)gfx::turn; }
static bool pictured(int i) { Files& f = F(); const char* n = nameAt(i); if (f.e[i].dir) return false; if (isPic(n)) return true; if (isText(n)) return false; img::Info I; return img::look(join(f.path, n), I) != img::UNKNOWN; } // by what is in it, when the name doesn't say
constexpr int MONTH_ = 30; static int binLine(const char* name, Path& from, int& day); static Path wasIn; static int goes; static void showAbout() { Files& f = F(); const int i = f.l.sel; f.foreign = !f.e[i].dir && !isText(nameAt(i)) && !pictured(i); f.view = 3; goes = 0; if (eq(f.path, BIN) && binLine(nameAt(i), wasIn, goes) >= 0) { int k = wasIn.n - 1; while (k > 0 && wasIn.s[k] != '/') k--; wasIn.s[wasIn.n = hi(1, k)] = 0; goes += MONTH_; } }
static void go(const char* name) { Files& f = F(); if (!fits(f.path, name)) { toast("The path is too long"); return; } f.path = join(f.path, name); f.l.sel = f.l.top = 0; load(nullptr); }
static void openAt(int i) { Files& f = F(); if (i >= f.n) return; const char* n = nameAt(i); if (f.e[i].dir) { static Str<250> nm; nm.set(n); go(nm); } else if (pictured(i)) showPic(i); else if (isText(n)) { f.view = 1; f.r.open(join(f.path, n), 0, 0xffffffff, false, plainName(n), "", ""); } else f.l.sel = (i16)i, showAbout(); }
static Path sel() { return join(F().path, nameAt(F().l.sel)); }
static Path freeName(const char* dir, const char* name) { Path p = join(dir, name); const char* x = ext(name); int bl = len(name) - (*x ? len(x) + 1 : 0); for (int i = 2; exists(p) && i < 10000; i++) { Path q(dir); if (q.n > 1) q.ch('/'); q.add(name, bl).add(" (").num(i).ch(')'); if (*x) q.ch('.').add(x); p = q; } return p; }
// ---- the bin
static const char* lastPart(const char* p) { const char* l = p; for (; *p; p++) if (*p == '/') l = p + 1; return l; }
static int binLine(const char* name, Path& from, int& day) { Lines in(BINS); for (int no = 0; in.ok() && in.next(lineIn, sizeof lineIn); no++) { int u; day = toInt(lineIn, &u); char* bar = lineIn; while (*bar && *bar != '|') bar++; if (!u || !*bar || bar[1] != '/') continue; *bar = 0; if (eq(lineIn + u + 1, name)) { from.set(bar + 1); return no; } } return -1; }
static bool keeps(const char* path) { return !starts(path, "/Bin/") && !eq(path, BIN) && fits(BIN, lastPart(path)); }
static void binClock() { // the list begins with the day it was last looked at. A clock that jumps, or a summer in a drawer, throws nothing away: the month is counted in days the X3 was there
  const int d = now().day; int last = -1; { Lines in(BINS); if (in.ok() && in.next(lineIn, sizeof lineIn) && starts(lineIn, "# ")) last = toInt(lineIn + 2); } if (last == d) return; const bool had = exists(BINS); const int by = last >= 0 && iabs(d - last) > 3 ? d - last : 0; Path t(BINS); t.add(".new"); const int out = hal_open(t, 1); if (out < 0) return;
  Str<1600>& o = lineOut.clear(); o.add("# ").num(d).ch('\n'); bool ok = hal_write(out, o.s, o.n) == o.n; if (had) { Lines in(BINS); ok = ok && in.ok(); while (ok && in.next(lineIn, sizeof lineIn - 20)) { int u; const int day = toInt(lineIn, &u); if (starts(lineIn, "# ") || !u) continue; o.clear().num(day + by).add(lineIn + u).ch('\n'); ok = hal_write(out, o.s, o.n) == o.n; } ok = ok && !in.bad; }
  ok = hal_close(out) >= 0 && ok; if (ok) swapIn(t, BINS); else hal_remove(t);
}
static bool toBin(const char* path) { if (!keeps(path)) return removeAll(path); hal_mkdir(BIN); hal_mkdir(BASE); binClock(); const Path to = freeName(BIN, lastPart(path)); if (exists(to)) return false; Lent<Str<560>> lent_; auto& l = lent_.t; l.num(now().day).ch(' ').add(lastPart(to)).ch('|').add(path); return appendLine(BINS, l) && hal_rename(path, to) >= 0; } // the line first: without it the thing would lie there for ever
static void binTidy() { if (hal_stat(BIN) > 0 && countIn(BIN) == 0) { hal_remove(BIN); if (exists(BINS)) hal_remove(BINS); } }
static bool binEmpty(int age) { // all that has been in it for so many days
  static Path name; bool all = true; for (int guard = 0; guard < 20000; guard++) { int found = -1, no = 0; { Lines in(BINS); for (; in.ok() && in.next(lineIn, sizeof lineIn); no++) { if (starts(lineIn, "# ")) continue; int u; const int day = toInt(lineIn, &u); char* bar = lineIn; while (*bar && *bar != '|') bar++; if (!*bar || !u) { found = no; name.clear(); break; } *bar = 0; name.set(lineIn + u + 1); if (now().day - day >= age || !exists(join(BIN, name))) { found = no; break; } } } if (found < 0) break; if (name.n && !removeAll(join(BIN, name))) { all = false; break; } if (!replaceLine(BINS, found, nullptr)) { all = false; break; } } binTidy(); return all;
}
void binDaily() { static int seen = -1; const int d = now().day; if (d == seen) return; if (exists(BINS)) binClock(), binEmpty(MONTH_); seen = d; }
static void putBack() {
  static Path from; int day; const int no = binLine(nameAt(F().l.sel), from, day); if (no < 0) { toast("Nobody knows where it was"); return; } static Path dir; dir.set(from); int i = dir.n - 1; while (i > 0 && dir.s[i] != '/') i--; for (int k = 1; k <= i; k++) if (k == i || dir.s[k] == '/') { const char c = dir.s[k]; dir.s[k] = 0; hal_mkdir(dir); dir.s[k] = c; } dir.s[dir.n = hi(1, i)] = 0;
  const Path to = freeName(dir, lastPart(from)); if (exists(to) || hal_rename(sel(), to) < 0) { toast("It can’t be put back"); return; } replaceLine(BINS, no, nullptr); binTidy(); if (hal_stat(BIN) < 0) F().path.set("/"); load(nullptr); Str<300> s("It is in "); s.add(dir.n > 1 ? dir.s + 1 : "Files").add(" again"); toast(s);
}
static void pasteHere() {
  Files& f = F(); const char* nm = clip_.from; for (const char* p = clip_.from; *p; p++) if (*p == '/') nm = p + 1; if (hal_stat(clip_.from) < 0) { toast("It is not there any more"); clip_.on = false; return; } static Str<250> name; name.set(nm); if (!fits(f.path, name)) { toast("The path is too long"); return; }
  Path in(f.path); in.ch('/'); Path src(clip_.from); src.ch('/'); if (starts(in, src)) { toast("Not into itself"); return; } Path to = freeName(f.path, name); bool ok; if (clip_.cut) { if (eq(join(f.path, name), clip_.from)) { clip_.on = false; toast("It is here already"); return; } ok = hal_rename(clip_.from, to) >= 0; } else ok = !exists(to) && copyFile(clip_.from, to); if (ok && clip_.cut) clip_.on = false; if (!clip_.cut) clip_.on = false; toast(ok ? "Done" : "It didn’t work: is the card full?"); const char* last = to; for (const char* p = to; *p; p++) if (*p == '/') last = p + 1; load(last);
}
enum { F_LOCK, F_OWNP, F_LASTP, F_WIDP, F_REN, F_COPY, F_MOVE, F_DEL, F_INFO, F_PASTE, F_NEW, F_BACK, F_EMPTY }; static u8 act[12];
static bool ready(img::Why (*to)(const char*)) { os::busy(); const img::Why w = to(sel()); if (w) tell("It can’t be shown", pic::why(w)); else os::grayNew(); return !w; }
// ---- a picture that stays: which one it is, and whether the next in its folder comes tomorrow. /x3os/pictures.txt: lock 20818 /Pictures/sea.jpg (the day it came, or 0: always this one)
static const char *const PICS = "/x3os/pictures.txt", *const PKEY[pic::P_N] = {"lock", "behind", "off", "widget"}; static int came[pic::P_N];
static bool picLine(int what, Path& p, int& day) { Lines in(PICS); while (in.ok() && in.next(lineIn, sizeof lineIn)) { const int k = len(PKEY[what]); int u; if (!starts(lineIn, PKEY[what]) || lineIn[k] != ' ') continue; day = toInt(lineIn + k + 1, &u); if (!u || lineIn[k + 1 + u] != ' ' || lineIn[k + 2 + u] != '/') continue; p.set(lineIn + k + 2 + u); return true; } return false; }
static void picKeep(int what, const char* path, int day) { static Path p; Lent<Str<1200>> lent_; auto& o = lent_.t; int d; for (int i = 0; i < pic::P_N; i++) if (i == what || picLine(i, p, d)) o.add(PKEY[i]).ch(' ').num(i == what ? day : d).ch(' ').add(i == what ? path : p.s).ch('\n'); hal_mkdir(BASE); writeAll(PICS, o.s, o.n); came[what] = day; }
bool pic::chosen(int what, Path& path) { int d; return picLine(what, path, d) && exists(path); }
void picsLoad() { static Path p; for (int i = 0; i < pic::P_N; i++) { came[i] = 0; int d; if (picLine(i, p, d)) came[i] = d; } }
static bool used(int what) { switch (what) { case pic::P_LOCK: return S.face == F_PICTURE; case pic::P_OWN: return S.face == F_OWN && S.ownPic; case pic::P_OFF: return S.last == L_PICTURE; } for (int i = 0; i < S.homeN; i++) if (isWid(S.home[i]) && widOf(S.home[i]) == 18) return true; if (S.face == F_OWN) for (int i = 0; i < S.ownN; i++) if (widOf(S.own[i]) == 18) return true; return false; }
static img::Why (*const TO[pic::P_N])(const char*) = {pic::toLock, pic::toOwn, pic::toLast, pic::toWidget};
static bool following(const char* path, Path& next) { // the one after it by name, and after the last one the first
  static DirEnt e; static Path dir, first; dir.set(path); int i = dir.n - 1; while (i > 0 && dir.s[i] != '/') i--; const char* now = path + i + 1; dir.s[dir.n = hi(1, i)] = 0; int h = hal_dir(dir); if (h < 0) return false; next.clear(); first.clear();
  while (hal_next(h, &e) == 1) { if (e.dir || e.name[0] == '.' || !isPic(e.name) || eqi(ext(e.name), "webp") || eqi(ext(e.name), "heic") || !fits(dir, e.name)) continue; if (!first.n || before(e.name, false, first, false)) first.set(e.name); if (before(now, false, e.name, false) && !eq(now, e.name) && (!next.n || before(e.name, false, next, false))) next.set(e.name); }
  hal_close(h); if (!next.n) next = first; if (!next.n) return false; const Path f = join(dir, next); next = f; return true;
}
void pic::daily() { // one a minute at most: each takes a few seconds
  const int today = now().day; for (int what = 0; what < P_N; what++) { if (!came[what] || came[what] == today || !used(what)) continue; static Path p, q; int d; if (!picLine(what, p, d)) { came[what] = 0; continue; }
    for (int tries = 0; tries < 6 && following(p, q); tries++) { if (!TO[what](q)) { p = q; break; } p = q; } picKeep(what, p, today); os::grayNew(); return; } // what can't be shown is passed over
}
static int goal; static void stay(bool daily) {
  if (!ready(TO[goal])) return; static Path p; p = sel(); picKeep(goal, p, daily ? now().day : 0); switch (goal) { case pic::P_LOCK: S.face = F_PICTURE; break; case pic::P_OWN: S.ownPic = 1; S.face = F_OWN; break; case pic::P_OFF: S.last = L_PICTURE; break; }
  if (goal != pic::P_WID) saveSettings(); else if (!used(goal)) { tell("Where shall it stand?", "On Home, hold OK and choose “Add a widget”: it is the last one."); return; } static const char* const SAY[pic::P_N] = {"It is on the lock screen now", "It is behind your own face now", "It stays when the X3 is off", "It is in its widget now"}; toast(SAY[goal]);
}
static void toStay(int what) { // alone in its folder there is nothing to ask
  Files& f = F(); goal = what; int n = 0; for (int i = 0; i < f.n; i++) n += !f.e[i].dir && isPic(nameAt(i)); if (n < 2) { stay(false); return; } static const char* const it[2] = {"Always this one", "Another from here each day"}; static const u8 ic[2] = {IC_IMAGE, IC_CALENDAR}; menu(nameAt(f.l.sel), it, 2, 0, [](int i) { stay(i == 1); }, ic);
}
static void fileMenu() {
  Files& f = F(); static const char* it[12]; static u8 ic[12]; int n = 0; auto put = [&](const char* t, int i, int a) { it[n] = t; ic[n] = (u8)i; act[n++] = (u8)a; }; bool on = f.n && f.l.sel < f.n, dir = on && f.e[f.l.sel].dir;
  const bool the = on && atBin(f.l.sel), in = inBin(); if (the || (in && f.path.n == 4)) { Path w; int d; if (!the && on && binLine(nameAt(f.l.sel), w, d) >= 0) put("Put it back", IC_UNDO, F_BACK); if (on) put("About it", IC_INFO, F_INFO); if (!the && on) put("Delete for good", IC_TRASH, F_DEL); if (exists(BINS)) put("Empty the bin", IC_CLOSE, F_EMPTY); if (!n) return; } else {
  if (clip_.on) put(clip_.cut ? "Move it here" : "Copy it here", IC_PUT, F_PASTE); if (on && pictured(f.l.sel)) put("On the lock screen", IC_LOCK, F_LOCK), put("Behind your own face", IC_IMAGE, F_OWNP), put("When it is off", IC_POWER, F_LASTP), put("In a widget", IC_WIDGETS, F_WIDP); put("New folder", IC_PLUS, F_NEW); if (on) { put("Rename", IC_TEXT, F_REN); if (!dir) put("Copy", IC_COPY, F_COPY); put("Move", IC_MOVE, F_MOVE); put("About it", IC_INFO, F_INFO); put(in ? "Delete for good" : "Delete", IC_TRASH, F_DEL); } }
  menu(on ? nameAt(f.l.sel) : "This folder", it, n, 0, [](int i) { Files& f = F(); switch (act[i]) {
    case F_LOCK: case F_OWNP: case F_LASTP: case F_WIDP: toStay(act[i] - F_LOCK); break; case F_PASTE: pasteHere(); break; case F_COPY: case F_MOVE: clip_.from = sel(); clip_.cut = act[i] == F_MOVE; clip_.on = true; toast("Go to the place and hold OK"); break; case F_INFO: showAbout(); break;
    case F_REN: ask("New name", nameAt(f.l.sel), false, [](const char* s) { Files& f = F(); Path n = fileName(s); static Path a; a = sel(); if (eq(n, nameAt(f.l.sel))) return; if (exists(join(f.path, n)) && !eqi(n, nameAt(f.l.sel))) { toast("That name is taken"); return; } if (!fits(f.path, n) || hal_rename(a, join(f.path, n)) < 0) { toast("It can’t be renamed"); return; } load(n); }); break;
    case F_NEW: ask("New folder", "", false, [](const char* s) { Files& f = F(); Path n = fileName(s); if (!fits(f.path, n) || exists(join(f.path, n)) || hal_mkdir(join(f.path, n)) < 0) { toast("That name can’t be used"); return; } load(n); }); break;
    case F_BACK: putBack(); break; case F_EMPTY: confirm("Empty the bin?", "All that was deleted here goes for good.", "Delete", [](int) { os::busy(); const bool ok = binEmpty(-100000); if (hal_stat(BIN) < 0 && inBin()) F().path.set("/"); load(nullptr); toast(ok ? "The bin is empty" : "Not all of it could be deleted"); }); break;
    case F_DEL: { static Str<200> t; t.set(""); if (keeps(sel())) { confirm(Str<140>("Delete ").add(Str<100>().fit(nameAt(f.l.sel))).ch('?'), "It lies in the bin for a month.", "Delete", [](int) { Files& f = F(); const bool ok = toBin(sel()); const int s = f.l.sel; load(nullptr); f.l.sel = (i16)clamp(s, 0, hi(0, f.n - 1)); f.l.settle(1); toast(ok ? "It is in the bin" : "It can’t be deleted"); }); break; } int c = f.e[f.l.sel].dir ? countIn(sel()) : 0; if (c > 0) t.add("The folder and what lies in it (").num(c).add(c == 1 ? " thing" : " things").add(") go for good."); else t.set("It goes for good."); Str<100> nm; nm.fit(nameAt(f.l.sel)); Str<140> q("Delete "); q.add(nm).ch('?'); confirm(q, t, "Delete", [](int) { Files& f = F(); bool ok = removeAll(sel()); int s = f.l.sel; if (inBin()) binEmpty(100000), binTidy(); if (eq(f.path, BIN) && hal_stat(BIN) < 0) f.path.set("/"); load(nullptr); f.l.sel = (i16)clamp(s, 0, hi(0, f.n - 1)); f.l.settle(1); toast(ok ? "Deleted" : "It can’t be deleted"); }); break; } } }, ic);
}
static void about() {
  Files& f = F(); page("About it"); const Ent& e = f.e[f.l.sel]; const char* n = nameAt(f.l.sel); const Font &t = font(T_TITLE), &b = font(T_BODY); const int ic = kindIcon(n, e.dir), row = rowHigh(1);
  auto head = [&](int y) { icon(ic, 96, W, 2 * y + 96); probeAdd(PR_BOX, PF_MIDX | PF_ICON, {0, y, W, 96}, 0, 0, iconInk(ic, 96, W, 2 * y + 96)); return y + 96 + 36 + para(G, y + 96 + 36, IN, 4, n, t, 1, A_MID); };
  auto facts = [&](int y) { auto line_ = [&](const char* k, const char* v, bool last = false) { fact(y, k, v, last); };
    if (e.dir) { S48 s; int c = countIn(sel()); s.num(c).add(c == 1 ? " thing" : " things"); line_("In it", s); } else line_("Size", fmtSize(e.size)); S48 w; if (e.time) { Clock c = clockAt(S.city, e.time); w = fmtShort(c.day); w.ch(' ').num(dateOf(c.day).y).add(", ").add(fmtMin(c.h * 60 + c.m)); } else w.set("Not known"); line_("Changed", w); line_(goes ? "It was in" : "Folder", goes ? wasIn : f.path, e.dir && !goes); if (goes) line_("Goes for good", fmtShort(goes), e.dir); if (e.dir) return; Str<24> k; for (const char* p = ext(n); *p; p++) k.ch(*p >= 'a' && *p <= 'z' ? (char)(*p - 32) : *p); line_("Kind", k.n ? k.s : "–", true); if (f.foreign) para(G, y, IN, 4, "The X3 can’t open this kind. Copy, move and rename work all the same.", b, 1, A_EVEN); };
  if (turn) { const int L = split(); { Col c(0, L); int h = 96 + 36 + para(G, 0, IN, 4, n, t, 1, A_MID, false); head(TOP + (KEYS - TOP - h) / 2); } Col c(L, W - L); int h = ((e.dir ? 3 : 4) + (goes > 0)) * row - (row - b.cap) + (f.foreign ? row - b.cap + para(G, 0, IN, 4, "The X3 can’t open this kind. Copy, move and rename work all the same.", b, 1, A_EVEN, false) : 0); facts(TOP + (KEYS - TOP - h) / 2); }
  else facts(head(TOP + 40) + 40); keys("Back", Hint(), Hint(), Hint());
}
void filesDraw() {
  Files& f = F(); if (f.view == 1) { f.r.draw(); keys("Back", Hint(), f.r.top() ? Hint() : Hint(IC_LEFT), f.r.lastPage() ? Hint() : Hint(IC_RIGHT)); return; }
  if (f.view == 2) { if (!f.shown != !gfx::turn) { showPic(f.l.sel); if (f.view != 2) { filesDraw(); return; } } os::gray(pic::VIEW); os::reading(); return; } if (f.view == 3) { about(); return; }
  S48 s; const char* nm = "Files"; for (const char* p = f.path; *p; p++) if (*p == '/' && p[1]) nm = p + 1; if (f.path.n == 1) { u32 mb = hal_space(0); if (mb >= 1000) s.num((int)(mb / 1000)).ch('.').num((int)(mb % 1000 / 100)).add(" GB free"); else if (hal_card()) s.num((int)mb).add(" MB free"); } else s.num(f.n + f.more).add(f.n + f.more == 1 ? " thing" : " things"); page(nm, s);
  if (!f.ok && hal_card()) empty(IC_CARD, "It can’t be read", "This folder doesn’t answer."); else if (!f.ok) noCard("Put the memory card in, and its files are here."); else if (!f.n) empty(IC_FOLDER, "Nothing in here", clip_.on ? "Hold OK to put it here." : "Hold OK to make a folder."); else f.l.draw(TOP + XS, KEYS - XS - (clip_.on ? (S.big ? 60 : 54) + 1 : 0));
  bool paste = clip_.on && f.ok; if (paste) { const Font& b = font(T_SMALLB); int h = S.big ? 60 : 54, y = KEYS - h - 1; ui::strip = (i16)(h + 1); fill(0, y - 1, W, h + 2, 0); probeCover({0, (i16)(y - 1), W, (i16)(h + 2)}); fill(0, y, W, 2); Path t(clip_.cut ? "Move " : "Copy "); const char* last = clip_.from; for (const char* p = clip_.from; *p; p++) if (*p == '/') last = p + 1; t.add(last); const char* how = "Hold OK"; const int w = ink(how, b).r; putf({G, (i16)(y + 2), (i16)(IN - w - MD), (i16)(h - 2)}, t, b); putf({(i16)(W - G - w), (i16)(y + 2), (i16)w, (i16)(h - 2)}, how, b, 1, A_RIGHT); }
  listKeys(f.n ? Hint("Open") : Hint(), f.ok ? 2 : 0, f.n);
}
bool filesKey(Key k, Press p) {
  Files& f = F(); if (k == K_BACK && (f.alone || (!f.view && f.root && f.path.n <= f.root))) return false; if (f.view == 1) { if (k == K_BACK) { f.view = 0; return true; } return f.r.key(k); }
  if (f.view == 2) { if (k == K_BACK) { f.view = 0; return true; } if (k == K_OK) { static const char* const it[5] = {"On the lock screen", "Behind your own face", "When it is off", "In a widget", "Close it"}; static const u8 ic[5] = {IC_LOCK, IC_IMAGE, IC_POWER, IC_WIDGETS, IC_CLOSE}; menu(nameAt(f.l.sel), it, 5, 0, [](int i) { F().view = 0; F().alone = false; if (i < pic::P_N) toStay(i); }, ic); return true; } int d = k == K_LEFT || k == K_UP ? -1 : 1; for (int i = f.l.sel + d; i >= 0 && i < f.n; i += d) if (!f.e[i].dir && isPic(nameAt(i))) { showPic(i); break; } return true; }
  if (f.view == 3) { if (k == K_BACK || k == K_OK) f.view = 0; return true; }
  if (k == K_BACK) { if (f.path.n <= 1) return false; int i = f.path.n - 1; while (i > 0 && f.path.s[i] != '/') i--; static Str<250> was; was.set(f.path.s + i + 1); f.path.s[f.path.n = hi(1, i)] = 0; f.l.sel = f.l.top = 0; load(was); return true; }
  if (k == K_OK) { if (!f.ok) return true; if (p == P_LONG) fileMenu(); else openAt(f.l.sel); return true; } return f.l.key(k);
}

// ---------------------------------------------------------------- Notes
struct Notes { List l; int n, more; bool read; Reader r; u16 name[80]; u32 time[80]; char pool[6000]; int used; Path cur; char text[8000]; }; static Notes& O() { return os::mem<Notes>(); } static bool ticking;
static const char* const DIR = "/Notes";
static Path notePath(const char* n) { return join(DIR, n); }
static void noteRow(int i, Row& r) { Notes& m = O(); if (i >= m.n) { r.title.num(m.more).add(m.more == 1 ? " older one, in Files" : " older ones, in Files"); r.icon = IC_FOLDER; r.end = E_GO; return; } r.title.set(plainName(m.pool + m.name[i])); r.lines = 4; r.sub.set(fmtAgo(m.time[i])); r.icon = IC_NOTES; }
static void notesLoad(const char* want) { // the newest first; what there is no room for are always the oldest
  Notes& m = O(); static DirEnt e; m.n = m.used = m.more = 0; for (int guard = 0; guard < 9; guard++) { Path p; const int h = hal_dir(DIR); if (h < 0) break; while (!p.n && hal_next(h, &e) == 1) if (const int k = len(e.name) - 4; !e.dir && k > 0 && eq(e.name + k, ".old")) { e.name[k] = 0; if (isText(e.name) && !exists(notePath(e.name))) p = notePath(e.name); } hal_close(h); if (!p.n) break; heal(p); } /* the power went while one was written over: what it was comes back */
  int h = hal_dir(DIR); if (h >= 0) { while (hal_next(h, &e) == 1) { const int k = len(e.name) + 1; if (e.dir || e.name[0] == '.' || !isText(e.name)) continue; auto full = [&] { return m.n >= COUNT(m.name) || m.used + k > COUNT(m.pool); };
    while (full() && m.n && m.time[m.n - 1] < e.time) { const int o = m.name[--m.n], q = len(m.pool + o) + 1; memmove(m.pool + o, m.pool + o + q, m.used - o - q); m.used -= q; for (int i = 0; i < m.n; i++) if (m.name[i] > o) m.name[i] = (u16)(m.name[i] - q); m.more++; } if (full()) { m.more++; continue; }
    int i = m.n++; while (i > 0 && m.time[i - 1] < e.time) { m.time[i] = m.time[i - 1]; m.name[i] = m.name[i - 1]; i--; } memcpy(m.pool + m.used, e.name, k); m.name[i] = (u16)m.used; m.time[i] = e.time; m.used += k; } hal_close(h); }
  m.l.set(m.n + (m.more > 0), noteRow); if (want) for (int i = 0; i < m.n; i++) if (eq(m.pool + m.name[i], want)) { m.l.sel = (i16)i; m.l.settle(1); }
}
static void readNote(); static bool alone; // opened from elsewhere: Back leads there again
void notesOpen(int one) { alone = ticking = false; notesLoad(one < 0 ? os::wanted.s : nullptr); if (one < 0 && exists(notePath(os::wanted))) O().cur = os::wanted, readNote(), alone = true; }
static void readNote() { Notes& m = O(); m.read = true; m.r.open(notePath(m.cur), 0, 0xffffffff, false, plainName(m.cur), "", ""); }
static Path nameFor(const char* p) { // its first words, and no half one
  Str<60> t; if (starts(p, "- [") && p[3] && p[4] == ']') p += 5; else if (starts(p, "- ")) p += 2; while (*p && (u8)*p <= ' ') p++; for (; *p && *p != '\n' && t.n < 40; p++) t.ch(*p); t.trimHalf(); if (*p > ' ') { int k = t.n; while (k > 12 && t.s[k - 1] != ' ') k--; if (k > 12) t.s[t.n = k] = 0; } Path f = fileName(t); f.add(".txt"); return freeName(DIR, f);
}
static void keepNew(const char* s) { hal_mkdir(DIR); const Path p = nameFor(s); if (exists(p) || !writeAll(p, s, len(s))) { toast("The card can’t be written"); edit("New note", O().text, sizeof O().text, keepNew); return; } toast("Kept"); const char* last = p; for (const char* q = p; *q; q++) if (*q == '/') last = q + 1; notesLoad(last); } // without a card the words stay on the glass
static void newNote(const char* start = "") { Notes& m = O(); Str<8> a(start); memcpy(m.text, a.s, a.n + 1); edit("New note", m.text, sizeof m.text, keepNew); }
static void keepOld(const char* s) { Notes& m = O(); if (!writeAll(notePath(m.cur), s, len(s))) { toast("The card can’t be written"); edit("Edit", m.text, sizeof m.text, keepOld); return; } if (m.read) readNote(); else notesLoad(m.cur); }
bool rescued() { // the power went while somebody was writing: a new note of it
  heal(DRAFT); int h = hal_open(DRAFT, 0); if (h < 0) return false; char b[160]; const int n = hal_read(h, b, sizeof b - 1); hal_close(h); if (n <= 0) { hal_remove(DRAFT); return false; } b[n] = 0; hal_mkdir(DIR); return hal_rename(DRAFT, nameFor(b)) >= 0;
}
static bool grab() { Notes& m = O(); int h = hal_open(notePath(m.cur), 0); if (h < 0) return false; u32 z = hal_size(h); int n = z < sizeof m.text - 200 ? hal_read(h, m.text, (int)z) : -1; hal_close(h); if (n < 0 || n != (int)z) return false; int k = 0; for (int i = 0; i < n; i++) if (m.text[i] != '\r' && m.text[i]) m.text[k++] = m.text[i]; m.text[k] = 0; return true; } // a longer one would lose its end in the editor
void notesNew() { newNote(); }
bool notesType(u32 c) { Notes& m = O(); if (m.read || ticking || c <= ' ') return false; char b[8] = {}; putUtf8(b, c); newNote(b); return true; } // someone just starts to write
static List tickL; static int tickN, tickMore; static u16 tickLine[120];
static void tickRow(int i, Row& r) { if (i >= tickN) { r.title.num(tickMore).add(" more do not fit here"); r.icon = IC_INFO; r.plain = r.own = true; return; } Lines in(notePath(O().cur)); char l[200]; for (int no = 0; in.ok() && in.next(l, sizeof l); no++) if (no == tickLine[i]) { r.title.set(l + 6); r.check = l[3] != ' ' ? 2 : 1; r.done = l[3] != ' '; r.plain = true; return; } }
static int ticks() { Lines in(notePath(O().cur)); char l[8]; tickN = tickMore = 0; for (int no = 0; in.ok() && in.next(l, sizeof l); no++) if (starts(l, "- [") && l[4] == ']' && l[5] == ' ') { if (tickN < COUNT(tickLine)) tickLine[tickN++] = (u16)no; else tickMore++; } return tickN; }
static void noteMenu() {
  static const char* it[6]; static u8 ic[6]; int n = 0; auto put = [&](const char* t, int i, int a) { it[n] = t; ic[n] = (u8)i; act[n++] = (u8)a; }; Notes& m = O(); const bool on = m.read || ticking || (m.n && m.l.sel < m.n); if (on && !m.read && !ticking) m.cur.set(m.pool + m.name[m.l.sel]); put("New note", IC_PLUS, 0); if (on) { put("Add a line", IC_ENTER, 1); put("Edit", IC_EDIT, 2); put("Rename", IC_TEXT, 3); put("Delete", IC_TRASH, 4); }
  menu(on ? plainName(m.cur).s : "Notes", it, n, m.read ? 1 : 0, [](int i) { Notes& m = O(); switch (act[i]) {
    case 0: m.read = false; newNote(); break; case 1: ask("Add a line", ticks() ? "- [ ] " : "", true, [](const char* s) { Notes& m = O(); if (!appendLine(notePath(m.cur), s)) toast("The card can’t be written"); if (m.read) readNote(); }); break;
    case 2: if (!grab()) tell("Too long to change here", "Up to 7800 letters fit. Lines can still be added, and a computer edits the rest."); else edit("Edit", m.text, sizeof m.text, keepOld); break;
    case 3: ask("New name", plainName(m.cur), false, [](const char* s) { Notes& m = O(); Path f(fileName(s)); f.add(".txt"); if (eq(f, m.cur)) return; if (!fits(DIR, f) || (exists(notePath(f)) && !eqi(f, m.cur)) || hal_rename(notePath(m.cur), notePath(f)) < 0) { toast("That name can’t be used"); return; } m.cur = f; if (m.read) readNote(); notesLoad(f); }); break;
    default: confirm("Delete this note?", "For a month it lies in Files, Bin.", "Delete", [](int) { Notes& m = O(); m.read = ticking = false; toast(toBin(notePath(m.cur)) ? "It is in the bin" : "It can’t be deleted"); notesLoad(nullptr); }); } }, ic);
}
void notesDraw() {
  Notes& m = O(); if (ticking) { page(plainName(m.cur)); tickL.draw(); listKeys("Tick", 2); return; } if (m.read) { m.r.draw(); keys("Back", "More", m.r.top() ? Hint() : Hint(IC_LEFT), m.r.lastPage() ? Hint() : Hint(IC_RIGHT)); return; }
  S48 s; if (m.n) s.num(m.n + m.more); page("Notes", s); if (!m.n) empty(IC_NOTES, "No notes yet", "Press OK to write one. They lie as plain text in the folder “Notes”."); else m.l.draw(); listKeys(m.n ? "Open" : "New", 2, m.n);
}
bool notesKey(Key k, Press p) {
  Notes& m = O(); if (ticking) { if (k == K_BACK) { ticking = false; return true; } if (k == K_OK) { if (p == P_LONG) { noteMenu(); return true; } Lines* in = nullptr; (void)in; if (tickL.sel >= tickN) return true; const int no = tickLine[tickL.sel]; { Lines f(notePath(m.cur)); bool there = false; for (int q = 0; f.ok() && f.next(lineIn, sizeof lineIn); q++) if (q == no) { there = !f.cut && starts(lineIn, "- ["); break; } if (!there) { toast("Too long to change here"); return true; } } lineIn[3] = lineIn[3] == ' ' ? 'x' : ' '; if (!replaceLine(notePath(m.cur), no, lineIn)) toast("The card can’t be written"); return true; } return tickL.key(k); }
  if (m.read) { if (k == K_BACK && alone) return false; if (k == K_BACK) { m.read = false; notesLoad(m.cur); return true; } if (k == K_OK) { noteMenu(); return true; } return m.r.key(k); }
  if (k == K_BACK) return false; if (k == K_OK) { if (!m.n) newNote(); else if (p == P_LONG) noteMenu(); else if (m.l.sel >= m.n) os::open(A_FILES, 1); else { m.cur.set(m.pool + m.name[m.l.sel]); if (ticks() > 1) { ticking = true; tickL.sel = tickL.top = 0; tickL.set(tickN + (tickMore > 0), tickRow); } else readNote(); } return true; } return m.l.key(k);
}
#ifdef X3_PROBE
extern "C" __attribute__((export_name("t_file"))) int t_file(int i) { static Path p; if (!i) p = F().n && F().l.sel < F().n ? sel() : F().path; return i <= p.n ? p.s[i] : 0; } // what the row stands for
#endif
