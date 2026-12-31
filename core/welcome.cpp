// The first setup: hello, the keys tried once each, how it looks, where it is, Wi-Fi, news, the lock, and off you go. Every question can wait, and all of it
// can be changed later in Settings; the questions themselves are lines of Settings (core/apps/settings.cpp), so there is one way to do each thing.
#include "shell.h"
using namespace gfx; using namespace ui;
extern void setOpen(int), setDraw(); extern bool setKey(Key, Press);
static u8 pressed; // a bit for each key that was tried
void welcomeOpen(int step) { if (step == W_KEYS) pressed = 0; if (welcomeAsks(step)) setOpen(100 + step); if (step == W_READY && S.wifi && !sync::busy()) { char n[34]; if (hal_joined(n, sizeof n) >= 0 && *n) sync::start(false); } }
static void hello() { const Font& b = font(T_BODY); const int s = turn ? 120 : 144, h = brand(0, s, false, false) + 36 + b.cap; int y = TOP + (KEYS - TOP - h) / 2; y += brand(y, s) + 36; putf({G, (i16)y, IN, b.cap}, "Your X3, always awake", b, 1, A_MID); }
static void tryKeys() { // a line for each kind of key; a box fills when its key goes down
  static const struct { const char *k, *t; u8 a, b; } K[5] = {{"Back", "One step back. Held: Home", K_BACK, 255}, {"OK", "Do it. Held: more to do", K_OK, 255}, {"The two arrows", "Go where they point", K_LEFT, K_RIGHT}, {"The two sides", "Tabs, days and pages", K_UP, K_DOWN}, {"Power", "Lock. Held: quick settings", K_POWER, 255}};
  const Font &b = font(T_BODY), &f = font(T_BODYB), &g = font(T_SMALL); const bool all = pressed == 127; int y = TOP + LG; y += para(G, y, IN, 3, all ? "All seven work. OK goes on." : "Press each key once. OK, pressed again, goes on.", b, 1, A_EVEN) + 40;
  const int two = turn ? 2 : 1, cw = turn ? (IN - LG) / 2 : IN, row = f.cap + 14 + g.cap + 40;
  for (int i = 0; i < 5; i++) { // turned, in two columns
    const int x = G + i % two * (cw + LG), yy = y + i / two * row, mid = yy + (f.cap + 14 + g.cap) / 2, n = K[i].b == 255 ? 1 : 2, tw = cw - 28 * n - 12 * (n - 1) - 16; const Font &ff = sized(K[i].k, tw, f), &gg = sized(K[i].t, tw, g); putf({(i16)x, (i16)yy, (i16)tw, ff.cap}, K[i].k, ff); putf({(i16)x, (i16)(yy + f.cap + 14), (i16)tw, gg.cap}, K[i].t, gg);
    for (int k = 0; k < n; k++) tick(x + cw - 28 * (n - k) - 12 * (n - 1 - k), mid, pressed >> (k ? K[i].b : K[i].a) & 1); if (i / two < 4 / two) dots(x, yy + row - 20, cw); }
}
static void ready() { // what it knows now
  const Font& b = font(T_BODY); int y = TOP + (turn ? 24 : 36); y += brand(y, turn ? 64 : 96, turn) + (turn ? 28 : 44); char n[34]; hal_joined(n, sizeof n); const int pad = (rowHigh(1) - b.cap) / 2; y += pad;
  S48 nw; if (sync::busy()) nw.set("On its way"), os::wakeIn(2000); else if (news::unread) nw.num(news::unread).add(" new"); else nw.set(*n ? "None yet" : "Needs Wi-Fi"); S48 bt; const int pc = hal_battery(); if (pc >= 0) bt.num(pc).ch('%'); else bt.set("Not known");
  fact(y, "Place", CITIES[S.city].name); fact(y, "Wi-Fi", !S.wifi ? "Off" : *n ? n : "Later"); fact(y, "News", nw); fact(y, "Battery", bt, true); y += turn ? 0 : 20; if (KEYS - y > 2 * pitch(b)) para(G, y, IN, 3, "Three small dots under a key say that holding it does more. All of this can be changed in Settings.", b, 1, A_EVEN);
}
void drawWelcome(int step) {
  if (welcomeAsks(step)) { setDraw(); return; } Str<16> at; if (step == W_KEYS) at.num(1).add(" of ").num(W_STEPS - 1 - (hal_card() ? 1 : 0)); page(step == W_HELLO ? "Hello" : step == W_KEYS ? "The keys" : "Ready", at.n ? at.s : nullptr, step == W_READY); if (step == W_HELLO) hello(); else if (step == W_KEYS) tryKeys(); else ready();
  if (step == W_KEYS) keys("Back", pressed >> K_OK & 1 ? "Next" : "Press", IC_LEFT, IC_RIGHT); else keys(step || S.seen ? Hint("Back") : Hint(), "Start", Hint(), Hint());
}
int welcomeKey(int step, Key k, Press p) {
  if (p == P_REPEAT && !welcomeAsks(step)) return 0; if (step == W_KEYS) { const bool again = pressed >> k & 1; pressed |= (u8)(1 << k); return !again ? 0 : k == K_OK ? 1 : k == K_BACK ? -1 : 0; }
  if (welcomeAsks(step)) return setKey(k, p) ? 0 : -1; return k == K_OK ? 1 : k == K_BACK ? -1 : 0;
}
