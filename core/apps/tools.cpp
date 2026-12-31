// Calculator, Wallet, Level.
#include "../shell.h"
#include "../qr.h"
using namespace gfx; using namespace ui;

// ---------------------------------------------------------------- Calculator: what is typed stands there whole, and × comes before +
struct Calc { Str<64> e; int row, col; bool fresh, bad, huge; Str<64> old[3]; Str<24> res[3]; int n; }; static Calc& K() { return os::mem<Calc>(); }
static double num(const char*& p) { double v = 0, f = 1; while (isDigit(*p)) v = v * 10 + (*p++ - '0'); if (*p == '.') { p++; while (isDigit(*p)) { f /= 10; v += f * (*p++ - '0'); } } return v; }
static bool is(const char*& p, const char* s) { if (!starts(p, s)) return false; p += len(s); return true; }
static double factor(const char*& p, bool& ok) { if (is(p, "–")) return -factor(p, ok); double v; if (*p == '(') { double sumOf(const char*&, bool&); p++; v = sumOf(p, ok); if (*p == ')') p++; } else { if (!isDigit(*p) && *p != '.') { ok = false; return 0; } v = num(p); } while (*p == '%') v /= 100, p++; return v; }
static double term(const char*& p, bool& ok) { double v = factor(p, ok); for (;;) { if (is(p, "×")) v *= factor(p, ok); else if (is(p, "÷")) { double d = factor(p, ok); if (d == 0) ok = false; else v /= d; } else return v; } }
double sumOf(const char*& p, bool& ok) { double v = term(p, ok); for (;;) { if (is(p, "+")) { double w = term(p, ok); int n = len(p); (void)n; v += w; } else if (is(p, "–")) v -= term(p, ok); else return v; } }
static Str<24> write(double v) { // ten digits, no needless zeros
  Str<24> o; if (v != v || v > 9.9e14 || v < -9.9e14) { o.set("Too large"); return o; } if (v < 0) o.add("–"), v = -v; int dec = 10; double t = v; while (t >= 1 && dec > 0) t /= 10, dec--; if (v >= 1e10) dec = 0; double p = 1; for (int i = 0; i < dec; i++) p *= 10; u64 n = (u64)(v * p + 0.5), pp = (u64)p, w = n / pp, f = n % pp; char b[24]; int k = 0; do b[k++] = (char)('0' + w % 10), w /= 10; while (w); while (k) { o.ch(b[--k]); if (k && k % 3 == 0) o.add(" "); } if (f) { o.ch('.'); while (dec--) { pp /= 10; o.ch((char)('0' + f / pp)); f %= pp; if (!f) break; } } if (eq(o, "–0")) o.set("0"); return o;
}
static const char* const KEYS_[5][4] = {{"C", "( )", "%", "÷"}, {"7", "8", "9", "×"}, {"4", "5", "6", "–"}, {"1", "2", "3", "+"}, {"0", ".", "", "="}};
void calcOpen(int) { K().row = 2; K().col = 1; }
static bool value(const char* e, double& v) { if (!*e) return false; bool ok = true; const char* p = e; v = sumOf(p, ok); return ok && !*p; }
static void calcKeys(int KY, int bw, int step, int KH_) { Calc& c = K(); for (int r = 0; r < 5; r++) for (int k = 0; k < 4; k++) { Rect b = {G + k * (bw + 12), KY + r * step, bw, KH_}; bool on = c.row == r && c.col == k; if (on) rfill(b.x, b.y, b.w, b.h, R_CARD); else rframe(b.x, b.y, b.w, b.h, R_CARD); if (*KEYS_[r][k]) putf(b, KEYS_[r][k], F_b34, !on, A_MID); else { icon(IC_BACKSPACE, 36, 2 * b.x + b.w, 2 * b.y + b.h, !on); probeAdd(PR_BOX, PF_MIDX | PF_MIDY | PF_ICON, b, 0, 0, iconInk(IC_BACKSPACE, 36, 2 * b.x + b.w, 2 * b.y + b.h)); } } }
static void calcNow(int y, int room, int step = 0) { // what is being worked out, and under it what it comes to so far. step: each on a row of keys of its own
  Calc& c = K(); const Font& g = font(T_SMALL); const Font& f0 = sized(c.e, IN, F_b56); const Font& f = f0.size < 26 ? F_b26 : f0; double v; Str<24> live; const char* s = c.bad ? c.huge ? "That is too large" : "That can’t be worked out" : c.e.n ? c.e.s : "0"; const Font& u = c.bad ? sized(s, IN, font(T_BODY)) : f; bool op = false; for (const char* p = c.e; *p; p++) if (p != c.e.s && !isDigit(*p) && *p != '.') op = true; if (!c.bad && !c.fresh && op && value(c.e, v)) live.add("= ").add(write(v)); const int h = u.cap + (live.n ? 18 + g.cap : 0), ty = y + (room - (step ? u.cap : h)) / 2, ly = step ? y + step + (room - g.cap) / 2 : ty + u.cap + 18;
  if (!c.bad && ink(s, u).r > IN) { while (*s && ink(s, u).r > IN - 24) { utf8(s); } Str<80> t("…"); t.add(s); putf({G, ty, IN, u.cap}, t, u, 1, A_RIGHT); } else putf({G, ty, IN, u.cap}, s, u, 1, A_RIGHT); if (live.n) putf({G, ly, IN, g.cap}, live, g, 1, A_RIGHT);
}
void calcDraw() {
  Calc& c = K(); page("Calculator"); const Font &g = font(T_SMALL), &gb = font(T_SMALLB);
  if (turn) { // what was worked out on the left, the keys on the right
    const int L = split(), KY = TOP + (KEYS - TOP - 5 * 88 + 12) / 2, h = 2 * g.cap + 14; { Col k(0, L); for (int i = 0; i < 3; i++) { int q = c.n - 3 + i, y = KY + i * 88 + (76 - h) / 2; if (q >= 0) { S48 r("= "); r.add(c.res[q]); putf({G, y, IN, g.cap}, c.old[q], g, 1, A_RIGHT); putf({G, y + g.cap + 14, IN, g.cap}, r, gb, 1, A_RIGHT); dots(G, KY + i * 88 + 81, IN); } } calcNow(KY + 3 * 88, 76, 88); } // each beside a row of keys
    Col k(L, W - L); calcKeys(KY, (IN - 36) / 4, 88, 76);
  } else { const int KH_ = 82, KY = KEYS - 12 - 5 * KH_; int y = TOP + 22; for (int i = 0; i < 3; i++) { int q = c.n - 3 + i; if (q >= 0) { Str<100> l(c.old[q]); l.add(" = ").add(c.res[q]); putf({G, y, IN, g.cap}, l, g, 1, A_RIGHT); } y += g.cap + 17; } calcNow(y, KY - 14 - y); fill(G, KY - 14, IN, 2); calcKeys(KY, 111, KH_, KH_ - 12); }
  keys("Back", "Press", IC_LEFT, IC_RIGHT, 3);
}
static bool endsOp(const Str<64>& e) { return !e.n || !(isDigit(e.s[e.n - 1]) || e.s[e.n - 1] == '.' || e.s[e.n - 1] == ')' || e.s[e.n - 1] == '%'); }
static void equals() { Calc& c = K(); double v; if (!c.e.n) return; int open = 0; for (const char* p = c.e; *p; p++) open += *p == '(' ? 1 : *p == ')' ? -1 : 0; while (open-- > 0) c.e.ch(')'); c.huge = false; if (!value(c.e, v)) { c.bad = true; return; } Str<24> r = write(v); if (r.s[0] == 'T') { c.bad = c.huge = true; return; } if (c.n == 3) { for (int i = 0; i < 2; i++) c.old[i] = c.old[i + 1], c.res[i] = c.res[i + 1]; c.n = 2; } c.old[c.n] = c.e; c.res[c.n++] = r; c.e.clear(); for (const char* p = r; *p; p++) if (*p != ' ') c.e.ch(*p); c.fresh = true; }
static void press(const char* t);
bool calcKey(Key k, Press p) {
  Calc& c = K(); if (k == K_BACK) return false; if (k == K_LEFT) { c.col = (c.col + 3) % 4; return true; } if (k == K_RIGHT) { c.col = (c.col + 1) % 4; return true; } if (k == K_UP) { c.row = (c.row + 4) % 5; return true; } if (k == K_DOWN) { c.row = (c.row + 1) % 5; return true; }
  if (p == P_LONG) equals(); else press(KEYS_[c.row][c.col]); return true;
}
bool calcType(u32 u) { // from a real keyboard: the key it stands for moves along
  char b[5] = {}; putUtf8(b, u); const char* t = u == '*' || u == 'x' ? "×" : u == '/' || u == ':' ? "÷" : u == '-' ? "–" : u == ',' ? "." : u == ')' || u == '(' ? "( )" : u == '\n' ? "=" : u == 8 ? "" : u == 'c' ? "C" : b; for (int r = 0; r < 5; r++) for (int k = 0; k < 4; k++) if (eq(KEYS_[r][k], t)) { K().row = r; K().col = k; press(KEYS_[r][k]); return true; } return false;
}
static void press(const char* t) {
  Calc& c = K(); if (c.bad) { c.bad = false; if (*t != 'C' && *t) c.e.clear(); } if (*t == 'C') { c.e.clear(); c.fresh = false; return; } if (!*t) { if (c.fresh) c.e.clear(); else c.e.chop(); c.fresh = false; return; } if (*t == '=') { equals(); return; }
  if (c.e.n > 56) { toast("That is long enough"); return; } bool digit = isDigit(*t) || *t == '.'; if (c.fresh && (digit || *t == '(')) c.e.clear(); c.fresh = false;
  if (*t == '(') { int open = 0; for (const char* q = c.e; *q; q++) open += *q == '(' ? 1 : *q == ')' ? -1 : 0; if (open > 0 && !endsOp(c.e)) c.e.ch(')'); else if (open >= 12) toast("That is deep enough"); /* each one takes room on the stack */ else { if (!endsOp(c.e)) c.e.add("×"); c.e.ch('('); } return; }
  if (*t == '.') { int i = c.e.n; while (i > 0 && isDigit(c.e.s[i - 1])) i--; if (i > 0 && c.e.s[i - 1] == '.') return; if (i == c.e.n) c.e.ch('0'); c.e.ch('.'); return; }
  if (digit) { if (c.e.n && (c.e.s[c.e.n - 1] == ')' || c.e.s[c.e.n - 1] == '%')) c.e.add("×"); c.e.add(t); return; } if (*t == '%') { if (!endsOp(c.e)) c.e.ch('%'); return; }
  if (endsOp(c.e)) { if (eq(t, "–")) { if (!c.e.n || c.e.s[c.e.n - 1] == '(' || !(c.e.n >= 3 && eq(c.e.s + c.e.n - 3, "–"))) c.e.add(t); } else if (c.e.n && c.e.s[c.e.n - 1] != '(') { while (c.e.n && endsOp(c.e) && c.e.s[c.e.n - 1] != '(') c.e.chop(); if (!endsOp(c.e)) c.e.add(t); } return; } c.e.add(t); return;
}

// ---------------------------------------------------------------- Wallet: name | what the code says | qr, bars or ean
static const char* const WFILE = "/x3os/wallet.txt"; struct Cardx { Str<40> name; Str<224> code; u8 kind; u16 line; }; constexpr int CODE = 210; /* the longest a code of ours can say */ struct Wal { List l; int n; Cardx c[40]; bool show, only; }; static Wal& Z() { return os::mem<Wal>(); }
static const char* const KN[3] = {"QR code", "Bar code", "Shop bar code"};
static void walRow(int i, Row& r) { const Cardx& c = Z().c[i]; r.title.set(c.name); r.sub.set(KN[c.kind]); r.icon = c.kind ? IC_BARS : IC_QR; }
static void walLoad() { Wal& w = Z(); w.n = 0; Lines in(WFILE); char* const l = lineIn; for (int no = 0; in.ok() && in.next(l, sizeof lineIn); no++) { int a = find(l, '|'); if (*l == '#' || a < 1 || w.n >= COUNT(w.c)) continue; Cardx& c = w.c[w.n]; int b = -1; for (int i = a + 1; l[i]; i++) if (l[i] == '|') b = i; c.kind = 0; if (b > 0) { Str<12> k(l + b + 1); k.trim(); if (eqi(k, "bars")) c.kind = 1; else if (eqi(k, "ean")) c.kind = 2; else if (!eqi(k, "qr")) b = -1; } if (b > 0) l[b] = 0; l[a] = 0; c.name.fit(l); c.name.trim(); const char* q = l + a + 1; while (*q == ' ') q++; c.code.fit(q); c.code.trim(); c.line = (u16)no; if (c.name.n && c.code.n) w.n++; } w.l.set(w.n, walRow); }
static bool walLine(int no) { Lines in(WFILE); for (int k = 0; in.ok() && in.next(lineIn, sizeof lineIn); k++) if (k == no) return !in.cut && find(lineIn, '|') > 0; return false; } // its whole line, in lineIn
static const char* walName(const Cardx& c) { if (!walLine(c.line)) return c.name; int n = find(lineIn, '|'); while (n && lineIn[n - 1] == ' ') n--; lineIn[n] = 0; return lineIn; }
static void walRename(const char* s) { const Cardx& c = Z().c[Z().l.sel]; if (!walLine(c.line)) { toast("Too long to change here"); return; } lineOut.clear(); for (; *s; s++) lineOut.ch(*s == '|' || *s == '\n' ? ' ' : *s); lineOut.ch(' ').add(lineIn + find(lineIn, '|')); if (!replaceLine(WFILE, c.line, lineOut)) toast("The card can’t be written"); walLoad(); } // only the name: what the code says stays as it is
void walletOpen(int line) { walLoad(); Wal& w = Z(); if (line) for (int i = 0; i < w.n; i++) if (w.c[i].line == line - 1) w.l.sel = (i16)i, w.l.settle(1), w.show = w.only = true; }
static Str<40> newName; static u8 newKind; static void newCard() { if (Z().n >= COUNT(Z().c)) { toast("Forty cards is all it holds"); return; } static const u8 ic[3] = {IC_QR, IC_BARS, IC_BARS}; menu("What kind?", KN, 3, 0, [](int k) { newKind = (u8)k; ask("What is it called?", "", false, [](const char* s) { newName.clear(); for (const char* p = s; *p; p++) newName.ch(*p == '|' || *p == '\n' ? ' ' : *p); newName.trimHalf(); ask(newKind ? "The number on it" : "What does it say?", newKind ? "" : "https://", false, [](const char* s) { Str<1600>& l = lineOut; l.set(newName); l.add(" | "); for (const char* p = s; *p; p++) l.ch(*p == '|' || *p == '\n' ? ' ' : *p); l.add(newKind == 2 ? " | ean" : newKind ? " | bars" : " | qr"); hal_mkdir(BASE); toast(appendLine(WFILE, l) ? "Kept" : "The card can’t be written"); walLoad(); os::counts(); }, false, CODE); }, false, 38); }, ic); }
void codePage(const char* code, const char* say, const char* no) { // a code and what it is, together in the middle; turned, side by side
  const Font& f = font(T_BODY); const int R_ = KEYS - TOP, max = turn ? R_ : 440; int d = qrSize(code, max), q = 0; if (d) q = 4 * qrQuiet(code, max); if (!d) { empty(IC_QR, "It can’t be drawn", no); return; } const int k = d - 2 * q; // k: what is black
  if (turn) { const int gap = (R_ - k) / 2, L = gap + k + gap; { Col c(0, L); qrDraw(code, W / 2, TOP + gap - q, max); } Col c(L, W - L); int th = para(0, 0, W - G, 9, say, f, 1, A_MID, false); para(0, TOP + (R_ - th) / 2, W - G, 9, say, f, 1, A_MID); } // as far from the left as from above and below, and the words in the middle of what is left
  else { const int mid = q + MD, th = para(LG, 0, W - 2 * LG, 4, say, f, 1, A_MID, false), y = TOP + (R_ - k - mid - th) / 2; qrDraw(code, W / 2, y - q, max); para(LG, y + k + mid, W - 2 * LG, 4, say, f, 1, A_MID); }
}
void walletDraw() {
  Wal& w = Z(); if (!w.show) { page("Wallet"); if (!w.n) empty(IC_CARD, "No cards yet", "Library, gym, tickets: press OK and copy the number on the card."); else w.l.draw(); listKeys(w.n ? "Show" : "New", 2, w.n); return; }
  const Cardx& c = w.c[w.l.sel]; page(c.name); os::reading(); if (!c.kind) codePage(c.code, c.code, "It is too long for a code this screen can show.");
  else { const Font& f = font(T_BODY); int th = para(LG, 0, W - 2 * LG, 4, c.code, f, 1, A_MID, false), y = TOP + (KEYS - TOP - 240 - LG - th) / 2; if (barsDraw(c.code, c.kind == 2, W / 2, y, W - 24, 240)) para(LG, y + 240 + LG, W - 2 * LG, 4, c.code, f, 1, A_MID); else empty(IC_INFO, "It can’t be drawn", c.kind == 2 ? "A shop bar code has 13 digits, and the last one must fit the others." : "It is too long for a code this screen can show."); }
  bool many = w.n > 1; keys("Back", Hint(), many ? Hint(IC_LEFT) : Hint(), many ? Hint(IC_RIGHT) : Hint());
}
bool walletKey(Key k, Press p) {
  Wal& w = Z(); if (w.show) { if (k == K_BACK && w.only) return false; if (k == K_BACK) w.show = false; else if (k != K_OK && w.n) { w.l.sel = (i16)((w.l.sel + (k == K_LEFT || k == K_UP ? w.n - 1 : 1)) % w.n); w.l.settle(1); } return true; } if (k == K_BACK) return false; if (k == K_OK) { if (!w.n) newCard(); else if (p == P_LONG) { static const char* const it[3] = {"New card", "Rename", "Delete"}; static const u8 ic[3] = {IC_PLUS, IC_TEXT, IC_TRASH}; menu(w.c[w.l.sel].name, it, 3, 0, [](int i) { if (i == 0) newCard(); else if (i == 1) ask("New name", walName(Z().c[Z().l.sel]), false, walRename, false, 38); else confirm("Delete this card?", "Its number goes with it.", "Delete", [](int) { Wal& w = Z(); replaceLine(WFILE, w.c[w.l.sel].line, nullptr); walLoad(); os::counts(); }); }, ic); } else w.show = true; return true; } return w.l.key(k);
}

// ---------------------------------------------------------------- Level: the motion sensor as a spirit level
static int root(int v) { int r = 0; for (int b = 1 << 15; b; b >>= 1) if ((i64)(r + b) * (r + b) <= v) r += b; return r; }
static int angle10(int s, int c) { // tenths of a degree from two sides, good to a tenth
  double a = iabs(s), b = iabs(c), t; if (a == 0 && b == 0) return 0; bool sw = a > b; t = sw ? b / a : a / b; double q = t * t, r = t * (0.9998660 + q * (-0.3302995 + q * (0.1801410 + q * (-0.0851330 + q * 0.0208351)))) * 572.957795; if (sw) r = 900 - r; int o = (int)(r + 0.5); return s < 0 ? -o : o; }
// OK holds the number still, for where the glass can't be seen while it is measured; Left calls this angle nought; Right counts in per cent
struct Lev { int zero, a, b; bool hold, slope, flat, set; int x, y, z; }; static Lev& V() { return os::mem<Lev>(); }
void levelOpen(int) {}
static int slope10(int a) { a = iabs(a); if (a >= 890) return 9999; const double t = a * 0.00174532925, q = t * t; double s = t * (1 - q / 6 * (1 - q / 20 * (1 - q / 42 * (1 - q / 72)))), c = 1 - q / 2 * (1 - q / 12 * (1 - q / 30 * (1 - q / 56 * (1 - q / 90)))); return lo(9999, (int)(s / c * 1000 + .5)); } // tenths of a per cent
void levelDraw() {
  Lev& v = V(); page("Level", v.zero ? "from your nought" : nullptr); if (!v.hold) v.x = hal_tilt(0), v.y = hal_tilt(1), v.z = hal_tilt(2); int x = v.x, y = v.y, z = v.z; if (z == -9999) { empty(IC_LEVEL, "No answer", "The motion sensor doesn’t answer."); keys("Back", Hint(), Hint(), Hint()); return; } if (turn) { int a = x; x = turn == 1 ? -y : y; y = turn == 1 ? a : -a; } // as the picture stands
  if (!v.hold) os::wakeIn(600); bool flat = iabs(z) > 700; int ax = angle10(x, root(y * y + z * z)), ay = angle10(y, root(x * x + z * z)); const int D = 400, gap = turn ? (KEYS - TOP - D) / 2 : (KEYS - TOP - D - F_b96.cap - 34 - font(T_BODY).cap) / 3, y0 = TOP + gap; // the same above, between and below
  if (flat != v.flat) v.zero = 0, v.flat = flat; // lying and standing are two different angles
  auto round = [&] { int cy = 2 * y0 + D, cx = W; ring(cx, cy, D, 3); if (flat) { ring(cx, cy, 84, 2); int dx = clamp(ax * 2, -300, 300), dy = clamp(-ay * 2, -300, 300), r = root(dx * dx + dy * dy); if (r > 300) dx = dx * 300 / r, dy = dy * 300 / r; disc(cx + dx, cy + dy, 72); fill(W / 2 - 200, cy / 2 - 1, 40, 2); fill(W / 2 + 160, cy / 2 - 1, 40, 2); fill(W / 2 - 1, cy / 2 - 200, 2, 40); fill(W / 2 - 1, cy / 2 + 160, 2, 40); }
    else { int a = angle10(x, iabs(y)); int n = root(x * x + y * y); n = hi(1, n); int ux = iabs(y) * 380 / n, uy = x * 380 / n; if (y > 0) uy = -uy; line(cx - ux, cy + uy, cx + ux, cy - uy, 8); disc(cx, cy, 20); ax = a; ay = 0; } };
  auto words = [&](int y) { const Font& F = F_b96; v.a = flat ? root(ax * ax + ay * ay) : ax; int t = iabs(v.a - v.zero); S48 s; if (v.slope) { const int p = slope10(t); if (p >= 9999) s.add("999"); else s.num(p / 10).ch('.').num(p % 10); s.add("%"); } else s.num(t / 10).ch('.').num(t % 10).add("°"); const char* say = v.hold ? "Held still" : t < 5 ? (v.zero ? "The same angle" : "Level") : flat ? "Lying down" : "On its edge"; const Font& g = sized(say, IN, font(T_BODY)); putf({G, y, IN, F.cap}, s, sized(s, IN, F), 1, A_MID); putf({G, y + F.cap + 34, IN, g.cap}, say, g, 1, A_MID); };
  if (turn) { { Col c(0, 448); round(); } Col c(424, W - 424); words(TOP + (KEYS - TOP - F_b96.cap - 34 - font(T_BODY).cap) / 2); } else { round(); words(y0 + D + gap); } keys("Back", v.hold ? "Go on" : "Pause", v.zero ? Hint(IC_UNDO) : Hint(IC_FOCUS), IC_SWAP);
}
bool levelKey(Key k, Press p) { Lev& v = V(); if (k == K_BACK) return false; if (p == P_REPEAT) return true; if (k == K_OK) v.hold = !v.hold; else if (k == K_LEFT || k == K_UP) v.zero = v.zero ? 0 : v.a; else v.slope = !v.slope; return true; }
