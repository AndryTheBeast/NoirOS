// Settings, Memory card: four pages beside each other. What is on it, what kind of a card it is, how quick it is, and what may be done with it; and the page that makes a card new.
#include "../shell.h"
using namespace gfx; using namespace ui;
enum { C_ROOM, C_CARD, C_SPEED, C_SET, C_N }; static const char* const TAB[C_N] = {"Room", "Card", "Speed", "Options"};
enum { K_PICS, K_TEXT, K_OURS, K_REST, K_N }; static const char* const KIND[K_N] = {"Pictures", "Texts and books", "NoirOS", "The rest"};
enum { F_NO, F_ASK, F_KEYS, F_RUNS }; constexpr int DEEP = 10, PIECE = 8192; static const char *const TEST = "/x3os/speed.tmp", *const PAST = "/x3os/speed.txt"; constexpr u32 LONG = 2 << 20; // the test writes and reads two megabytes
struct Speed { int day; int write, read, find; };                 // KB/s, KB/s, hundredths of a millisecond
struct Crd { u8 tab, form, got, ask[3], run; bool shown, walked; List l; Speed s[4]; int ns; // form: F_*. run: which part of the test comes next, 0 none. walked: everything on it was counted
  u32 kb[K_N]; int files, depth, pos[DEEP]; i16 cut[DEEP]; Path at; alignas(8) u8 buf[PIECE]; };
static_assert(4096 + sizeof(Crd) <= os::ARENA); static Crd& C() { return *(Crd*)(os::arena + 4096); } // behind what Settings keeps
static int tabHigh() { return S.big ? 52 : 46; } static void rows();
static void loadSpeed() { Crd& c = C(); c.ns = 0; Lines in(PAST); char l[80]; while (in.ok() && in.next(l, sizeof l)) { if (len(l) < 12 || l[4] != '-' || l[10] != ' ') continue; Speed s = {daysOf(toInt(l), toInt(l + 5), toInt(l + 8)), 0, 0, 0}; const char* p = l + 11; int* const v[3] = {&s.write, &s.read, &s.find}; for (int i = 0; i < 3; i++) { int u; *v[i] = clamp(toInt(p, &u), 0, 99999); p += u; if (*p == ' ') p++; } if (!s.read) continue; memmove(c.s + 1, c.s, 3 * sizeof(Speed)); c.s[0] = s; c.ns = lo(c.ns + 1, 4); } } // the latest first
void cardOpen() { blank(C()); rows(); loadSpeed(); if (hal_stat(TEST) == 0) hal_remove(TEST); /* the power went in the middle of one */ }
static bool stopped() { Crd& c = C(); const bool was = c.run; if (was) hal_remove(TEST); c.run = 0; return was; }
void cardClose() { stopped(); }

// ---- how large things are
static S48 gb(u32 mb) { S48 s; if (mb >= 1000) s.num((int)(mb / 1000)).ch('.').num((int)(mb % 1000 / 100)).add(" GB"); else s.num((int)mb).add(" MB"); return s; }
static S48 kbs(u32 kb) { S48 s; if (kb >= 1000000) s.num((int)(kb / 1000000)).ch('.').num((int)(kb % 1000000 / 100000)).add(" GB"); else if (kb >= 1000) s.num((int)(kb / 1000)).ch('.').num((int)(kb % 1000 / 100)).add(" MB"); else s.num((int)kb).add(" KB"); return s; }

// ---- what is on it: every folder is looked through, a little at a time, so that the keys stay quick
static int kindOf(const char* n) { static const char* const P[] = {".jpg", ".jpeg", ".png", ".bmp", ".gif", ".webp", ".xtge"}; static const char* const T[] = {".txt", ".md", ".epub", ".pdf", ".xtc", ".xtch", ".mobi", ".azw3", ".fb2", ".doc", ".docx", ".rtf", ".html"}; for (auto e : P) if (endsi(n, e)) return K_PICS; for (auto e : T) if (endsi(n, e)) return K_TEXT; return K_REST; }
static void walk() { // no folder stays open between two pieces: the card may sleep, and the lock may come
  Crd& c = C(); if (c.walked) return; const u32 t0 = hal_ms(); int n = 0; if (!c.depth) { c.at.set("/"); c.pos[0] = 0; c.cut[0] = 1; c.depth = 1; c.files = 0; memset(c.kb, 0, sizeof c.kb); }
  static DirEnt e; while (c.depth) { const int d = c.depth - 1, h = hal_dir(c.at); int r = 0; for (int i = 0; h >= 0 && i < c.pos[d] && (r = hal_next(h, &e)) > 0; i++) {} bool down = false;
    while (h >= 0 && (r = hal_next(h, &e)) > 0) { c.pos[d]++; if (!e.dir) { c.files++; c.kb[starts(c.at, "/x3os") ? K_OURS : kindOf(e.name)] += (e.size + 1023) / 1024; } else if (c.depth < DEEP && c.at.n + len(e.name) + 2 <= (int)sizeof c.at.s) { if (c.at.n > 1) c.at.ch('/'); c.at.add(e.name); c.pos[c.depth] = 0; c.cut[c.depth++] = (i16)c.at.n; down = true; break; } /* deeper than that, or too long a way: it counts as the rest */ if (++n >= 400 || hal_ms() - t0 > 300) break; }
    if (h >= 0) hal_close(h); if (!down && r <= 0) { c.depth--; if (d) c.at.n = c.cut[d - 1], c.at.s[c.at.n] = 0; } if (n >= 400 || hal_ms() - t0 > 300) break; }
  if (!c.depth) c.walked = true;
}
static void room(int y) {
  Crd& c = C(); walk(); if (!c.walked) os::wakeIn(30); const u32 all = hal_space(1), left = hal_space(0), used = all - lo(left, all); u32 kb[K_N]; memcpy(kb, c.kb, sizeof kb); { const u32 sum = kb[0] + kb[1] + kb[2] + kb[3], u = used * 1024; if (c.walked && u > sum) kb[K_REST] += u - sum; } // what lies deeper, and what the card itself needs
  const auto top = [&](int y) { const S48 f = gb(left); const int cut = find(f, ' '); S48 n; n.add(f, cut); y += figure(G, y, IN, n, f.s + cut + 1, A_MID) + 26; bar({G, y, IN, 18}, (int)(used / 16), (int)(all / 16)); y += 18 + 24; S48 o("free of "); o.add(gb(all)); const Font& b = font(T_BODY); putf({G, y, IN, b.cap}, o, b, 1, A_MID); return y + b.cap; };
  const auto list = [&](int y, int end) { S48 n; if (c.walked) n.num(c.files).add(c.files == 1 ? " file" : " files"); else n.set("counting"); y = section(y, "On it", n) + 24; const Font &b = font(T_BODY), &v = font(T_BODYB); u32 most = 1; for (u32 k : kb) most = hi(most, k); const int step = lo(b.cap + 14 + 12 + 30, (end - y + 30) / K_N);
    for (int i = 0; i < K_N; i++, y += step) { S48 t; if (c.walked) t = kbs(kb[i]); const int tw = ink(t, v).r; putf({G, y, IN - tw - 16, b.cap}, KIND[i], sized(KIND[i], IN - tw - 16, b)); if (tw) putf({W - G - tw, y, tw, v.cap}, t, v, 1, A_RIGHT); bar({G, y + b.cap + 14, IN, 12}, c.walked ? (int)(kb[i] / 64) : 0, (int)(most / 64) + 1); } };
  if (turn) { const int L = W / 2; fill(L - 1, y, 2, KEYS - y - MD); { Col k(0, L); const int h = F_b96.cap + 26 + 18 + 24 + font(T_BODY).cap; top(y + (KEYS - MD - y - h) / 2); } Col k(L, W - L); list(y, KEYS - MD); } else list(top(y + 8) + 48, KEYS - MD);
}

// ---- what kind of a card it is, as it says itself
static const char* maker(int m) { static const struct { u8 id; const char* n; } M[] = {{1, "Panasonic"}, {2, "Toshiba"}, {3, "SanDisk"}, {0x1b, "Samsung"}, {0x1d, "ADATA"}, {0x27, "Phison"}, {0x28, "Lexar"}, {0x31, "Silicon Power"}, {0x41, "Kingston"}, {0x74, "Transcend"}, {0x76, "Patriot"}, {0x82, "Sony"}, {0xad, "Longsys"}}; for (auto& q : M) if (q.id == m) return q.n; return nullptr; }
static void hexa(S48& s, u32 v, int n) { while (n--) s.ch("0123456789ABCDEF"[v >> 4 * n & 15]); }
static void about(int y) {
  struct { const char* n; S48 v; } f[8]; int k = 0; char nm[16]; const int m = hal_card_fact(CA_MAKER), yr = hal_card_fact(CA_YEAR), mo = hal_card_fact(CA_MONTH), mb = hal_card_fact(CA_MB), fat = hal_card_fact(CA_FAT), cl = hal_card_fact(CA_CLUSTER), hz = hal_card_fact(CA_KHZ); S48 v;
  if (m >= 0) { if (maker(m)) v.set(maker(m)); else v.set("Number "), hexa(v, (u32)m, 2); f[k++] = {"Maker", v}; } if (hal_card_name(nm, sizeof nm) > 0) v.set(nm), f[k++] = {"Its name", v}; if (mb > 0) f[k++] = {"Size", gb((u32)mb)}; if (yr >= 2000 && mo >= 1 && mo <= 12) f[k++] = {"Made in", v.clear().add(MONTH[mo - 1], turn ? 3 : 20).ch(' ').num(yr)};
  if (m >= 0) { v.clear(); hexa(v, (u32)hal_card_fact(CA_SERIAL), 8); f[k++] = {"Serial number", v}; } if (fat > 0) f[k++] = {"File system", v.clear().add("FAT").num(fat)}; if (cl > 0) f[k++] = {"In pieces of", v.clear().num(cl / 1024).add(" KB")}; if (hz > 0) f[k++] = {"Its wire", v.clear().num(hz / 1000).add(" MHz")};
  const Font& g = font(T_SMALL); const char* const say = "This is what the card says of itself. Forged ones lie."; const int rh = rowHigh(1); if (turn) { const int L = W / 2, a = (k + 1) / 2; fill(L - 1, y, 2, KEYS - y - MD - g.cap - 24); { Col c(0, L); int q = y + 8; for (int i = 0; i < a; i++) fact(q, f[i].n, f[i].v, i == a - 1); } { Col c(L, W - L); int q = y + 8; for (int i = a; i < k; i++) fact(q, f[i].n, f[i].v, i == k - 1); } putf({G, KEYS - MD - g.cap, IN, g.cap}, say, sized(say, IN, g), 1, A_MID); return; }
  y += 8; for (int i = 0; i < k; i++) fact(y, f[i].n, f[i].v, i == k - 1); (void)rh; const int th = para(LG, 0, W - 2 * LG, 3, say, g, 1, A_MID, false); if (y + 8 + th <= KEYS - SM) para(LG, y + 8, W - 2 * LG, 3, say, g, 1, A_MID); else { const char* const s = "A forged card lies here."; putf({G, y + (KEYS - y - g.cap) / 2, IN, g.cap}, s, sized(s, IN, g), 1, A_MID); }
}

// ---- how quick it is
static S48 mbs(int kb) { S48 s; s.num(kb / 1000).ch('.').num(kb % 1000 / 100); return s; }
static bool part(int n, u32& ms, Speed& s) { // one part of the test, two or three seconds long; the keys wait
  Crd& c = C(); const u32 t0 = hal_ms(); if (n == 1) { for (int i = 0; i < PIECE; i++) c.buf[i] = (u8)(i * 167 + (i >> 8)); const int h = hal_open(TEST, 1); if (h < 0) return false; bool ok = true; for (u32 k = 0; ok && k < LONG; k += PIECE) ok = hal_write(h, c.buf, PIECE) == PIECE; ok = hal_close(h) >= 0 && ok; ms = hi(1u, hal_ms() - t0); s.write = (int)(LONG / 1024 * 1000 / ms); return ok; }
  const int h = hal_open(TEST, 0); if (h < 0) return false; bool ok = hal_size(h) == LONG; if (n == 2) { for (u32 k = 0; ok && k < LONG; k += PIECE) ok = hal_read(h, c.buf, PIECE) == PIECE && c.buf[100] == (u8)(100 * 167) && c.buf[PIECE - 1] == (u8)((PIECE - 1) * 167 + ((PIECE - 1) >> 8)); ms = hi(1u, hal_ms() - t0); s.read = (int)(LONG / 1024 * 1000 / ms); }
  else { u32 at = 12345; const u32 t1 = hal_ms(); for (int i = 0; ok && i < 100; i++) { at = at * 1103515245u + 12345u; ok = hal_seek(h, (at >> 8) % (LONG / 512) * 512) >= 0 && hal_read(h, c.buf, 512) == 512; } s.find = (int)(hal_ms() - t1); } // a hundred places all over it: the milliseconds are the hundredths for one
  return hal_close(h) >= 0 && ok;
}
static void testOn() { // the page is on the glass, now the part it speaks of
  Crd& c = C(); static Speed s; u32 ms; if (c.run == 1) s = Speed(); if (!hal_card() || !part(c.run, ms, s)) { stopped(); toast(hal_card() ? "The card didn’t keep what was written" : "The card was taken out"); return; } if (c.run < 3) { c.run++; return; }
  hal_remove(TEST); c.run = 0; s.day = now().day; const Date t = dateOf(s.day); S96 l; l.num(t.y, 4).ch('-').num(t.m, 2).ch('-').num(t.d, 2).ch(' ').num(s.write).ch(' ').num(s.read).ch(' ').num(s.find); appendLine(PAST, l); loadSpeed();
}
static void speed(int y) {
  Crd& c = C(); static const char* const DOES[3] = {"Writing", "Reading", "Finding places"}; if (c.run) { if (c.shown) testOn(); if (c.run) { c.shown = true; os::wakeIn(10); S48 s; s.num(c.run).add(" of 3"); empty(IC_CARD, DOES[c.run - 1], s); return; } }
  if (!c.ns) { empty(IC_CARD, "How quick is it?", "OK writes two megabytes, reads them and takes them away again. Your files are left alone."); return; } const Speed& s = c.s[0]; const char* say = s.read >= 1500 && s.write >= 700 ? "As quick as the X3 can ask for." : s.read >= 700 && s.write >= 250 ? "Quick enough for everything here." : s.read >= 700 ? "It reads well and writes slowly: fetching takes longer." : "Slow. Pictures and long lists take their time.";
  const Font &b = font(T_BODY), &m = font(T_SMALL); const auto top = [&](int y) { y += figure(G, y, IN, mbs(s.read), "MB/s", A_MID) + 26; putf({G, y, IN, b.cap}, "Reading", b, 1, A_MID); y += b.cap + 22; return y + para(G, y, IN, 3, say, m, 1, A_MID); };
  const auto facts = [&](int y) { fact(y, "Writing", mbs(s.write).add(" MB/s")); S48 f; f.num(s.find / 100).ch('.').num(s.find / 10 % 10).add(" ms"); fact(y, "Finding a place", f, true); return y; }; const auto before = [&](int y) { if (c.ns < 2) return; y = section(y, "Before") + 24; const int k = lo(c.ns, 1 + (KEYS - MD - y + rowHigh(1) - b.cap) / rowHigh(1)); for (int i = 1; i < k; i++) { S48 v = mbs(c.s[i].read); v.add(" and ").add(mbs(c.s[i].write)); fact(y, fmtShort(c.s[i].day), v, i == k - 1); } };
  if (turn) { const int L = W / 2; fill(L - 1, y, 2, KEYS - y - MD); { Col k(0, L); const int h = F_b96.cap + 26 + b.cap + 22 + para(G, 0, IN, 3, say, m, 1, A_MID, false); top(y + (KEYS - MD - y - h) / 2); } Col k(L, W - L); before(facts(y + 8) + 8); return; } y = top(y + 8) + 44; y = section(y, "Also") + 24; before(facts(y) + 8);
}

// ---- what may be done
enum { O_SYS, O_FORMAT, O_ALL }; static void setRow(int i, Row& r) { static const char* const N[O_ALL] = {"Show system files", "Format it"}; r.title.set(N[i]); r.own = r.plain = true; r.end = i == O_SYS ? (S.sysFiles ? E_ON : E_OFF) : E_GO; }
static void options(int y) {
  static const char* const SAY[O_ALL] = {"The folder “x3os” in Files: what NoirOS keeps for itself, all of it plain text.", "Makes the card empty and new, as FAT32. For a card that can’t be read, or one that comes from another device."}; Crd& c = C(); c.l.set(O_ALL, setRow); const Font& g = font(T_BODY); const char* s = SAY[c.l.sel];
  if (turn) { const int L = W * 56 / 100; { Col k(0, L); c.l.draw(y); } fill(L - 1, y, 2, KEYS - y - MD); Col k(L, W - L); const int th = para(LG, 0, W - 2 * LG, 8, s, g, 1, A_MID, false); para(LG, y + (KEYS - y - MD - th) / 2, W - 2 * LG, 8, s, g, 1, A_MID); return; } const int end = y + O_ALL * rowHigh(1); c.l.draw(y, end + 1); fill(G, end + SM, IN, 1); para(LG, end + SM + LG, W - 2 * LG, 8, s, g, 1, A_MID);
}
static void rows() { Crd& c = C(); c.l.sel = c.l.top = 0; c.l.set(O_ALL, setRow); }

// ---- a new card: said, asked, and three keys that nobody presses by accident
static const u8 ARROW[4] = {IC_LEFT, IC_RIGHT, IC_UP, IC_DOWN};
static void toForm() { Crd& c = C(); const int pc = hal_battery(); if (!hal_by_hand()) { toast("Only by hand, on the X3"); return; } if (pc >= 0 && pc < 20 && hal_charging() <= 0) { toast("Charge it to 20% first"); return; } if (sync::busy() || update::net()) { toast(sync::busy() ? "The news is still on its way" : "An update is on its way"); return; } c.walked = false; c.depth = 0; c.form = F_ASK; }
static void middle(int ic, const char* t, const char* l, bool three) {
  const Font &f = font(T_TITLE), &g = font(T_BODY); const int th = para(LG, 0, W - 2 * LG, 6, l, g, 1, A_MID, false), h = 96 + 28 + f.cap + 20 + th + (three ? 40 + 72 : 0); int y = TOP + (KEYS - TOP - h) / 2; icon(ic, 96, W, 2 * y + 96); probeAdd(PR_BOX, PF_MIDX | PF_ICON, {0, y, W, 96}, 0, 0, iconInk(ic, 96, W, 2 * y + 96)); y += 96 + 28; putf({G, y, IN, f.cap}, t, sized(t, IN, f), 1, A_MID); y += f.cap + 20; y += para(LG, y, W - 2 * LG, 6, l, g, 1, A_MID) + 40;
  if (three) for (int i = 0; i < 3; i++) { Crd& c = C(); const int x = W / 2 - 36 + (i - 1) * 104; const Rect r = {x, y, 72, 72}; if (i < c.got) rfill(x, y, 72, 72, R_CARD); else rframe(x, y, 72, 72, R_CARD); icon(ARROW[c.ask[i]], 36, 2 * x + 72, 2 * y + 72, i >= c.got); probeAdd(PR_BOX, PF_MIDX | PF_MIDY | PF_ICON, r, 0, 0, iconInk(ARROW[c.ask[i]], 36, 2 * x + 72, 2 * y + 72)); }
}
static void formDraw() {
  Crd& c = C(); page("Format"); const bool odd = hal_card_odd(); if (c.form == F_ASK) { S96 l; if (!odd) { walk(); if (!c.walked) os::wakeIn(30); if (!c.walked) l.set("Counting what is on it."); else { const u32 all = hal_space(1), left = hal_space(0); l.num(c.files).add(c.files == 1 ? " file, " : " files, ").add(gb(all - lo(left, all))).add(c.files == 1 ? ". It can’t be brought back." : ". They can’t be brought back."); } } else l.set("Whatever is on it can’t be brought back."); middle(IC_CARD, "Everything on it goes", l, false); keys("Cancel", odd || c.walked ? Hint("Next") : Hint(), Hint(), Hint()); return; }
  if (c.form == F_KEYS) { middle(IC_CARD, "To be sure", "Press these three keys, one after another. Any other key leaves the card as it is.", true); keys("Cancel", Hint(), IC_LEFT, IC_RIGHT); return; }
  middle(IC_CARD, "It is being formatted", "Leave the card in. This can take a minute.", false); keys(Hint(), Hint(), Hint(), Hint()); if (!c.shown) { c.shown = true; os::wakeIn(50); return; }
  const bool ok = hal_card_format() >= 0; blank(c); rows(); if (ok) { hal_mkdir(BASE); saveSettings(); os::newCard(); toast("The card is empty and new"); } else tell("It can’t be formatted", "It may be worn out, or its small switch is on “lock”.");
}

// ---- the page
void cardDraw() {
  Crd& c = C(); if (c.form) { formDraw(); if (c.form) return; clear(); } page("Memory card"); if (!hal_card()) { const bool odd = hal_card_odd(); c.depth = 0; c.walked = false; c.run = 0; if (odd) empty(IC_CARD, "This card can’t be read", "It has to be FAT32. OK makes it so, and that empties it."); else noCard("Put the memory card in: notes, news and pictures live on it."); keys("Back", odd ? Hint("Format") : Hint(), Hint(), Hint()); return; }
  int y = TOP + 16; tabs(y, TAB, C_N, c.tab); y += tabHigh() + (turn ? 24 : 36); switch (c.tab) { case C_ROOM: room(y); break; case C_CARD: about(y); break; case C_SPEED: speed(y); break; default: options(y - (turn ? 12 : 18)); }
  if (c.tab == C_SPEED) keys(c.run ? "Stop" : "Back", c.run ? Hint() : Hint(c.ns ? "Again" : "Start"), Hint(), Hint()); else if (c.tab == C_SET) listKeys(c.l.sel ? "Open" : S.sysFiles ? "Turn off" : "Turn on"); else keys("Back", Hint(), Hint(), Hint());
}
bool cardKey(Key k, Press p) { // false: Back leaves it
  Crd& c = C(); if (c.form == F_ASK) { if (k == K_BACK) c.form = F_NO; else if (k == K_OK && p == P_SHORT && (c.walked || hal_card_odd())) { if (!hal_by_hand()) { toast("Only by hand, on the X3"); return true; } c.form = F_KEYS; c.got = 0; const u32 d = hal_dice(); c.ask[0] = (u8)(d & 3); c.ask[1] = (u8)((c.ask[0] + 1 + (d >> 8) % 3) & 3); c.ask[2] = (u8)((c.ask[1] + 1 + (d >> 16) % 3) & 3); } return true; } // no two alike one after another
  if (c.form == F_KEYS) { if (p == P_REPEAT) return true; static const u8 KEY[4] = {K_LEFT, K_RIGHT, K_UP, K_DOWN}; if (k != KEY[c.ask[c.got]] || !hal_by_hand()) { c.form = F_NO; toast("Nothing was changed"); return true; } if (++c.got == 3) c.form = F_RUNS, c.shown = false; return true; } if (c.form) return true;
  if (k == K_BACK) { if (stopped()) return true; cardClose(); return false; } if (!hal_card()) { if (k == K_OK && p == P_SHORT && hal_card_odd()) toForm(); return true; } if (k == K_LEFT || k == K_RIGHT) { stopped(); c.tab = (u8)((c.tab + (k == K_LEFT ? C_N - 1 : 1)) % C_N); rows(); return true; }
  if (c.tab == C_SPEED) { if (k == K_OK && p == P_SHORT && !c.run) { if (hal_space(0) < 8) { toast("There is no room for it"); return true; } c.run = 1; c.shown = false; } return true; } if (c.tab != C_SET) return true; if (k != K_OK) { c.l.key(k); return true; } if (p != P_SHORT) return true; if (c.l.sel == O_SYS) S.sysFiles = !S.sysFiles, saveSettings(); else toForm(); return true;
}
void cardBrief(int y) { // turned, beside the list of settings
  if (!hal_card()) { noCard("Put the memory card in: notes, news and pictures live on it."); return; } const u32 all = hal_space(1), left = hal_space(0); const S48 f = gb(left); const int cut = find(f, ' '); S48 n; n.add(f, cut); y += 24; y += figure(G, y, IN, n, f.s + cut + 1, A_MID) + 26; bar({G, y, IN, 18}, (int)((all - lo(left, all)) / 16), (int)(all / 16)); y += 18 + 24; const Font& b = font(T_BODY); S48 o("free of "); o.add(gb(all)); putf({G, y, IN, b.cap}, o, b, 1, A_MID); y += b.cap + 50; S48 v; v.num(cnt.notes); fact(y, "Notes", v); v.clear().num(news::nFeeds); fact(y, "News sources", v, true);
}
