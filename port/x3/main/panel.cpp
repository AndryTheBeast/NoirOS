// The commands, voltages and waveforms are those of the X3's stock firmware, as FreeInk SDK (MIT, github.com/Free-Ink/freeink-sdk) has
// written them down. The order of things is theirs too where they have seen it work on an X3. Ours: the windows, what happens around
// a gray picture, and the two quiet waveforms marked below.
#include "hal.h"
#include "panel.h"

namespace {
enum { PSR = 0x00, PWR = 0x01, POF = 0x02, PFS = 0x03, PON = 0x04, BTST = 0x06, DSLP = 0x07, DTM1 = 0x10, DRF = 0x12, DTM2 = 0x13, LUT = 0x20, PLL = 0x30, CDI = 0x50, TRES = 0x61, GSST = 0x65, VDCS = 0x82, PTL = 0x90, PTIN = 0x91, PTOUT = 0x92, LVSEL = 0xe1 };
constexpr int PW = 528, PH = 792, HIGH = PH / 8;
enum { WHITE = -1, PAGE = 0 };                       // what is sent: nothing but white, the page, or 1 and up: a plane of grays
int kind = panel::NONE; bool rails, inWindow, first, onGray;

// A waveform is five rows: what the common side does, and a dot that stays white, goes white, goes black, stays black (registers 0x20 to 0x24).
// UC8253: each group is four steps of two bits (01 towards black, 10 towards white, 00 nothing), their lengths, and how often
constexpr int N53 = 42; typedef u8 Row53[12];
const Row53 T_FULL = {0, 0x18, 0x04, 0x0e, 0x0a, 1, 0, 0x0a, 0, 0, 0, 1}, T_NORMAL = {0, 6, 1, 6, 6, 1, 0, 4, 1, 1, 0, 1}, T_FAST = {0, 4, 2, 4, 4, 1, 0, 4, 1, 0, 0, 1};
struct Wave53 { const Row53* times; u8 lead[5][2]; u8 cdi; };
const Wave53 FULL53 = {&T_FULL, {{0, 0}, {0x4a, 0}, {0x0a, 0}, {0x04, 0x40}, {0x84, 0x40}}, 0x29};           // through black and white, with the flash
const Wave53 CLEAN53 = {&T_NORMAL, {{0, 0}, {0xaa, 0xa0}, {0xaa, 0xa0}, {0x55, 0x50}, {0x55, 0x50}}, 0xa9};  // every dot to its place, wherever it was
const Wave53 NORMAL53 = {&T_NORMAL, {{0, 0}, {0x20, 0}, {0xaa, 0xa0}, {0x55, 0x50}, {0, 0x04}}, 0xa9};
const Wave53 FAST53 = {&T_FAST, {{0, 0}, {0x20, 0}, {0xaa, 0x80}, {0x55, 0x40}, {0x10, 0}}, 0x29};
const Wave53 HOLD53 = {&T_FAST, {{0, 0}, {0, 0}, {0xaa, 0x80}, {0x55, 0x40}, {0, 0}}, 0x29};                 // ours: FAST, but a dot that stays gets no push at all, so a gray beside the clock keeps its gray. Not yet seen on the glass
const u8 GRAY53[5][18] = { // common, white, light, dark, black
  {0, 8, 11, 2, 3, 1, 0, 12, 2, 7, 2, 1, 0, 1, 0, 2, 0, 1}, {0, 8, 11, 2, 3, 1, 0x4a, 12, 2, 7, 2, 1, 0x88, 1, 0, 2, 0, 1}, {0x80, 8, 11, 2, 3, 1, 0x62, 12, 2, 7, 2, 1, 0, 1, 0, 2, 0, 1}, {0x88, 8, 11, 2, 3, 1, 0x60, 12, 2, 7, 2, 1, 0, 1, 0, 2, 0, 1}, {0xa8, 8, 11, 2, 3, 1, 0x44, 12, 2, 7, 2, 1, 4, 1, 0, 2, 0, 1}};
// UC8279: each byte is one step, two bits for the direction and six for its length
constexpr int N79 = 42, G79 = 49;
const u8 FULL79[5][7] = {{1, 0x1a, 0x1a, 1, 0, 1, 1}, {1, 0x5a, 0x9a, 1, 0, 1, 1}, {1, 0x1a, 0x9a, 1, 0, 1, 1}, {1, 0x1a, 0x5a, 1, 0, 1, 1}, {1, 0x9a, 0x5a, 1, 0, 1, 1}};
const u8 FAST79[5][13] = {{1, 7, 1, 6, 6, 1, 1, 1, 6, 1, 0, 0, 1}, {1, 7, 0x81, 6, 6, 1, 1, 1, 6, 1, 0, 0, 1}, {1, 0x87, 0x81, 0x86, 0x86, 1, 1, 1, 0x86, 1, 0, 0, 1}, {1, 0x47, 0x41, 0x46, 0x46, 1, 1, 1, 0x46, 1, 0, 0, 1}, {1, 7, 1, 6, 6, 1, 1, 1, 6, 1, 0, 0, 1}};
const u8 CLEAN79[5] = {0, 2, 2, 3, 3}, HOLD79[5] = {0, 4, 2, 3, 4}, SAME[5] = {0, 1, 2, 3, 4}; // ours: rows of FAST79. CLEAN gives a dot that stays the push of one that goes there, as the UC8253's own does; HOLD gives it none. Not yet seen on the glass
const u8 GRAY79[5][35] = { // common, white, light, dark, black
  {1, 0x10, 6, 2, 3, 1, 1, 1, 1, 1, 2, 2, 1, 1, 1, 0x14, 3, 2, 3, 1, 1, 1, 1, 1, 1, 7, 1, 1, 1, 0, 0, 0, 0, 1, 1},
  {1, 0x10, 6, 0x82, 0x83, 1, 1, 1, 0x81, 1, 0x42, 0x42, 1, 1, 1, 0x54, 0x83, 0x82, 0x83, 1, 1, 1, 0x81, 0x81, 0x81, 0x87, 1, 1, 1, 0, 0, 0, 0, 1, 1},
  {1, 0x90, 6, 0x82, 0x83, 1, 1, 1, 1, 0x41, 0x42, 0x42, 1, 1, 1, 0x54, 0x83, 0x42, 0x83, 1, 1, 1, 1, 1, 1, 7, 1, 1, 1, 0, 0, 0, 0, 1, 1},
  {1, 0x90, 6, 0x82, 0x83, 1, 1, 1, 0x81, 0x41, 0x42, 0x42, 1, 1, 1, 0x54, 0x83, 2, 3, 1, 1, 1, 1, 1, 1, 7, 1, 1, 1, 0, 0, 0, 0, 1, 1},
  {1, 0x90, 0x86, 2, 3, 1, 1, 1, 1, 1, 2, 2, 1, 1, 1, 0x54, 0x83, 2, 0x83, 1, 1, 1, 0x81, 0x41, 0x41, 0x47, 1, 1, 1, 0, 0, 0, 0, 1, 1}};

void cmd(int c, const u8* d = nullptr, int n = 0) { epd_send(c, d, n); }
template <class... A> void put(int c, A... a) { const u8 d[] = {(u8)a...}; cmd(c, d, sizeof d); }
void row(int i, const u8* d, int n, int total) { u8 b[G79] = {}; memcpy(b, d, (u32)n); cmd(LUT + i, b, total); }
void load(const Wave53& w) { put(CDI, w.cdi, 0x07); for (int i = 0; i < 5; i++) { Row53 r; memcpy(r, *w.times, sizeof r); r[0] = w.lead[i][0]; r[6] = w.lead[i][1]; row(i, r, sizeof r, N53); } }
template <int N> void load79(const u8 (&t)[5][N], const u8* pick, int total) { put(CDI, first ? 0x97 : 0xd7); for (int i = 0; i < 5; i++) row(i, t[pick[i]], N, total); }
void window(int x, int y, int w, int h) { if (!inWindow) cmd(PTIN), inWindow = true; const int a = y & ~7, b = (y + h - 1) | 7, c = x, d = x + w - 1; put(PTL, a >> 8, a, b >> 8, b, c >> 8, c, d >> 8, d, 1); }
void leave() { if (inWindow) cmd(PTOUT), inWindow = false; }
void whole() { window(0, 0, PW, PH); if (kind == panel::UC8253) leave(); } // the UC8279 counts lines of 800 dots outside of a window
void waited(int r) { if (r) panel::faults++; }

// n columns of the glass from x, as the chip wants them: white is 1
void fill(u8* o, int x, int n, int from, int high, int what) {
  if (what == WHITE) { memset(o, 0xff, (u32)(n * high)); return; }
  if (u8 c[8 * HIGH]; what == PAGE && x3_cols(x, c)) { for (int at = 0; at < n; at += 8) { if (at) x3_cols(x + at, c); for (int k = 0; k < 8; k++) { const u8* q = c + k * HIGH + from; for (int j = 0; j < high; j++) *o++ = (u8)~q[j]; } } return; }
  memset(o, 0, (u32)(n * high)); for (int y = 0; y < high * 8; y++) { const u8* p = (what == PAGE ? x3_row(from * 8 + y) : x3_gray(what - 1, from * 8 + y)) + (x >> 3); const u8 m = (u8)(0x80 >> (y & 7)); u8* q = o + (y >> 3); for (int i = 0; i < n; i += 8) { const u8 v = (u8)~*p++; for (int k = 7; k >= 0; k--, q += high) if (v >> k & 1) *q |= m; } }
}
alignas(4) u8 small[48 * HIGH];
// After a strip there is no "data stop" (0x11), and no voltage before the first waveform is loaded: on an X3 both were only ever seen that way
void send(int to, int x, int y, int w, int h, int what) { // into one of the chip's two memories, a few columns at a time: the picture may come from the card, which hangs on the same wires
  const int from = y >> 3, high = ((y + h + 7) >> 3) - from; int room = 0; u8* more = what > PAGE ? epd_room(&room) : nullptr; u8* b = more && room > (int)sizeof small ? more : small; if (b == small) room = sizeof small; const int step = lo(w, (room / high) & ~7);
  for (int at = 0; at < w; at += step) { const int n = lo(step, w - at); fill(b, x + at, n, from, high, what); window(x + at, from * 8, n, high * 8); cmd(to, b, n * high); leave(); } if (more) epd_room_back(more);
}
void drive() { if (!rails) { cmd(PON); waited(epd_wait(1000, 3000)); rails = true; } cmd(DRF); waited(epd_wait(1000, 15000)); first = false; }
void page(int to) { send(to, 0, 0, PW, PH, PAGE); }
int settling; // quick refreshes still to come that take the place of the two that change nothing
void full(bool more) {
  if (kind == panel::UC8279) { page(DTM1); page(DTM2); window(0, 0, PW, PH); load79(FULL79, SAME, N79); drive(); leave(); return; } // both memories the same: each dot goes the long way round and ends where it belongs, as far to one side as to the other
  if (onGray) { load(CLEAN53); page(DTM2); whole(); drive(); }  // the grays first go where they will be, then the flash
  load(FULL53); send(DTM1, 0, 0, PW, PH, WHITE); page(DTM2); whole(); drive(); page(DTM1); if (more) { settling = 2; return; } // the first page and the last: what comes next is a change of its own, and the two passes below are not needed
  epd_pause(200); whole(); load(NORMAL53); drive(); epd_pause(200); load(FAST53); drive(); // others found the first quick refresh after a full one garbled: two that change nothing take it
}
}
int panel::faults;
int panel::start(int k) {
  kind = k; settling = 0; rails = inWindow = onGray = false; first = true; if (k == NONE) return -1; epd_reset();
  if (k == UC8253) {
    put(PSR, 0x3f, 0x0a); put(TRES, 0x03, 0x18, 0x02, 0x58); put(GSST, 0, 0, 0, 0); put(PFS, 0x20); put(PWR, 0x07, 0x17, 0x3f, 0x3f, 0x17); put(VDCS, 0x24); put(BTST, 0x25, 0x25, 0x3c, 0x37); put(PLL, 0x09); put(LVSEL, 0x02);
  } else { put(PSR, 0x3f, 0x4a); window(0, 0, PW, PH); put(PFS, 0x20); put(PWR, 0x43, 0x00, 0x78, 0x78, 0x17); put(VDCS, 0x24); put(BTST, 0x25, 0x25, 0x3c); put(PLL, 0x0f); put(LVSEL, 0x02); }
  return 0; // whether it answers shows with the first refresh: panel::faults
}
void panel::show(int x, int y, int w, int h, int mode) {
  if (kind == NONE || w <= 0 || h <= 0) return; if (mode == R_FULL || mode == R_FIRST) { settling = 0; full(mode == R_FIRST); onGray = false; return; }
  const bool all = w == PW && h == PH; if (settling) epd_pause(200); if (kind == UC8253) load(mode == R_CLEAN ? CLEAN53 : onGray ? HOLD53 : settling == 2 ? NORMAL53 : FAST53); if (settling) settling--; send(DTM2, x, y, w, h, PAGE); if (all) whole(); else window(x, y, w, h);
  if (kind == UC8279) load79(FAST79, mode == R_CLEAN ? CLEAN79 : onGray ? HOLD79 : SAME, N79);
  drive(); send(DTM1, x, y, w, h, PAGE); leave(); if (all && mode == R_CLEAN) onGray = false; // now the chip's "before" is what the glass shows
}
int panel::gray(int planes) {
  if (kind == NONE || planes != 2) return -1; if (kind == UC8253) put(PSR, 0x3f, 0x0a);
  send(DTM1, 0, 0, PW, PH, 1); send(DTM2, 0, 0, PW, PH, 2); window(0, 0, PW, PH); static const u8 ROWS[5] = {0, 1, 2, 3, 4};
  if (kind == UC8253) { put(CDI, 0xa9, 0x07); for (int i = 0; i < 5; i++) row(i, GRAY53[i], sizeof GRAY53[0], N53); } else load79(GRAY79, ROWS, G79);
  drive(); onGray = true; page(DTM1); page(DTM2); leave(); return 0; // from here on the chip counts each dot as the page's own row says
}
void panel::rest() { if (kind == NONE || !rails) return; cmd(POF); waited(epd_wait(1000, 3000)); rails = false; }
void panel::off() { if (kind == NONE) return; rest(); put(DSLP, 0xa5); kind = NONE; }
