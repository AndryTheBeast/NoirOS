// The first and the last thing on the glass. It starts with the logo, all day, and the night comes in from the left until it has its half; switched off,
// the night goes on until it covers all of it, and then one picture stays, for weeks and without power.
#include "shell.h"
#include "qr.h"
using namespace gfx; using namespace ui;
const char* const LAST[LASTS] = {"Nothing", "The logo", "Powered off", "Your words", "If found", "A thought", "A picture"};
static int markSize() { return turn ? 144 : 176; }
static void logoAt(int y, int night) { const int s = markSize(); logo((W - s) / 2, y, s, night); probeAdd(PR_BOX, PF_MIDX | PF_ICON, {0, (i16)y, W, (i16)s}, 0, 0, {(i16)((W - s) / 2), (i16)y, (i16)s, (i16)s}); }
void drawStart(int step) { // 0 to 2: day, the night comes, half and half with the name. 3 to 5: the same, more night, all night. Each stands where the last one stood, so that only the night moves
  const int s = markSize(), h = brand(0, s, false, false), y = (H - h) / 2; if (step == 2 || step == 3) brand(y, s); else { static const u8 NIGHT[6] = {0, 3, 5, 5, 7, 10}; logoAt(y, (s * NIGHT[step] + 5) / 10); } // its edge goes through the middle of the N's stems: beside them a sliver would be left
}
static const Font* whole(const char* s, int w, int room, const Font* const* f, int& th) { // the largest of four in which all of it stands
  for (int i = 0;; i++) { th = para(0, 0, w, 30, s, *f[i], 1, A_MID, false); if (th <= room || i == 3) return f[i]; }
}
static const Font *const TEXT[4] = {&F_r34, &F_r30, &F_r26, &F_r22}, *const LINE[4] = {&F_r30, &F_r26, &F_r22, &F_r22}, *const HEAD_[4] = {&F_b40, &F_b34, &F_b26, &F_b22};
static void words(int y0, int y1, const char* t) { int th; const Font* f = whole(t, W - 2 * LG, y1 - y0, TEXT, th); para(LG, y0 + (y1 - y0 - th) / 2, W - 2 * LG, 30, t, *f, 1, A_MID); }
static void found() { // who finds it reads whose it is, or holds a phone over it
  const bool any = S.found.n > 0; const char* say = any ? S.found.s : "Write how to reach you: a number, an address."; const int max = turn ? 260 : 300, k = any ? qrSize(say, max) : 0, q = k ? 4 * qrQuiet(say, max) : 0, side = k - 2 * q; // what is black of it counts for the middle, not its white rim
  S96 head; if (S.name.n) head.add("This is ").add(S.name).add("’s"); else head.set("Found me?"); int hh, th;
  if (turn && k) { const int L = split(340, 0); { Col c(0, L); qrDraw(say, W / 2, (H - side) / 2 - q, max); } Col c(L, W - L); const Font *t = whole(head, IN, 130, HEAD_, hh), *g = whole(say, IN, H - 2 * LG - 40 - hh, LINE, th); const int y = (H - hh - 40 - th) / 2; para(G, y, IN, 30, head, *t, 1, A_MID); para(G, y + hh + 40, IN, 30, say, *g, 1, A_MID); return; } // each in the middle of its half
  const int wide = W - 2 * LG; const Font *t = whole(head, wide, 90, HEAD_, hh), *g = whole(say, wide, H - 2 * LG - hh - 40 - (k ? side + 40 : 0) - 60, LINE, th); int y = (H - hh - 40 - (k ? side + 40 : 0) - th) / 2;
  para(LG, y, wide, 30, head, *t, 1, A_MID); y += hh + 40; if (k) qrDraw(say, W / 2, y - q, max), y += side + 40; para(LG, y, wide, 30, say, *g, 1, A_MID);
}
void drawLast(int what, bool look) { // look: in Settings, where an empty one says what belongs there
  const Font& b = F_r30; const int s = markSize();
  if (what == L_NOTHING) { dark = false; clear(); return; }
  if (what == L_PICTURE) { if (exists(pic::lastFile())) { os::gray(pic::lastFile()); return; } if (!look) what = L_OFF; else { const Font& f = F_b40; const char* say = "In Files, open a picture and choose “When it is off”."; const int th = para(LG, 0, W - 2 * LG, 3, say, b, 1, A_MID, false), h = 96 + 34 + f.cap + 24 + th; int y = (H - h) / 2; icon(IC_IMAGE, 96, W, 2 * y + 96); probeAdd(PR_BOX, PF_MIDX | PF_ICON, {0, (i16)y, W, 96}, 0, 0, iconInk(IC_IMAGE, 96, W, 2 * y + 96)); y += 96 + 34; putf({G, (i16)y, IN, f.cap}, "No picture yet", f, 1, A_MID); para(LG, y + f.cap + 24, W - 2 * LG, 3, say, b, 1, A_MID); return; } }
  if (what == L_FOUND) { if (look || S.found.n) { found(); return; } what = L_OFF; }
  if (what == L_THOUGHT) { static Str<220> q; q.set(quoteOf(now().day)); words(LG, H - LG, q); return; }
  const char* say = what == L_OFF ? "Powered off" : what == L_WORDS ? S.words.n ? S.words.s : look ? "Here your words will stand." : "" : ""; const int m = brand(0, s, false, false); int th = 0; const Font* f = *say ? whole(say, W - 2 * LG, H - 2 * LG - 60 - m - 48, LINE, th) : &b; const int y = (H - m - (th ? 48 + th : 0)) / 2;
  brand(y, s, false, true, s); if (th) para(LG, y + m + 48, W - 2 * LG, 30, say, *f, 1, A_MID); // the night has come over all of it
}
void drawEmpty() { // the battery is as good as empty: it says so before it can't any more, and nothing old stays on the glass
  const Font &f = F_b40, &b = F_r30; const char* say = "Connect the cable, wait a little, then press Power."; const int bw = 176, bh = 84, th = para(LG, 0, W - 2 * LG, 3, say, b, 1, A_MID, false), h = bh + 44 + f.cap + 26 + th; int y = (H - h) / 2; const int x = (W - bw - 12) / 2;
  rframe(x, y, bw, bh, 18, 6); rfill(x + bw + 2, y + bh / 2 - 16, 10, 32, 4); rfill(x + 16, y + 16, 14, bh - 32, 4); probeAdd(PR_BOX, PF_MIDX | PF_ICON, {0, (i16)y, W, bh}, 0, 0, {(i16)x, (i16)y, bw + 12, bh}); y += bh + 44; putf({G, (i16)y, IN, f.cap}, "The battery is empty", sized("The battery is empty", IN, f), 1, A_MID); para(LG, y + f.cap + 26, W - 2 * LG, 3, say, b, 1, A_MID);
}
