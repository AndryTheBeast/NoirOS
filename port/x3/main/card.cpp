// The memory card: FAT, names in UTF-8. It has power only while somebody needs it. In the chip's emulator a piece of flash stands in for it
#include "board.h"
#include "sys.h"
#include <stdlib.h>
#include "diskio_impl.h"
#include "esp_heap_caps.h"
#include "esp_task_wdt.h"
#include "ff.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#ifndef X3_EMULATOR
#include "diskio_sdmmc.h"
#include "driver/gpio.h"
#include "driver/sdspi_host.h"
#include "sdmmc_cmd.h"
#else
#include "esp_partition.h"
#endif
namespace {
FATFS fs; bool mounted, here, odd; struct Handle { u8 kind; u16 i, n; u8* b; union { FIL* f; FF_DIR* d; }; }; Handle hs[8]; // kind: 0 free, 1 read, 2 write, 3 folder
constexpr int BLOCK = 4096; // b: a block of the file, n letters long, i of them read. A card takes nearly as long for 512 bytes as for 4096. Without memory for it, it goes without
#ifndef X3_EMULATOR
constexpr gpio_num_t CS = GPIO_NUM_12, ON = GPIO_NUM_13; sdmmc_card_t sd; sdmmc_host_t host = SDSPI_HOST_DEFAULT(); bool slot;
bool powerUp() {
  gpio_set_level(ON, 1); vTaskDelay(pdMS_TO_TICKS(20)); if (!slot) { sdspi_device_config_t c = SDSPI_DEVICE_CONFIG_DEFAULT(); c.host_id = SPI2_HOST; c.gpio_cs = CS; sdspi_dev_handle_t h; if (sdspi_host_init() != ESP_OK || sdspi_host_init_device(&c, &h) != ESP_OK) return false; host.slot = h; host.max_freq_khz = SDMMC_FREQ_DEFAULT; slot = true; gpio_sleep_sel_dis(CS); }
  gpio_set_level(CS, 1); for (int i = 0; i < 2; i++) if (sdmmc_card_init(&host, &sd) == ESP_OK) { ff_diskio_register_sdmmc(0, &sd); return true; } return false;
}
void powerDown() { gpio_set_level(CS, 0); gpio_set_level(ON, 0); } // no line may feed it from behind
bool answers() { return sdmmc_get_status(&sd) == ESP_OK; }
#else
const esp_partition_t* flash; u8 block[4096]; u32 held = ~0u; bool fresh; DSTATUS st(BYTE) { return 0; } // block: the piece that is being written. It goes out when another one is asked for or FatFs says so, as on a real card
bool sick; bool out() { if (!fresh) return true; if (sick) return false; fresh = false; return esp_partition_erase_range(flash, held, 4096) == ESP_OK && esp_partition_write(flash, held, block, 4096) == ESP_OK; }
DRESULT rd(BYTE, BYTE* b, LBA_t s, UINT n) { if (!out()) return RES_ERROR; return esp_partition_read(flash, s * 512, b, n * 512) == ESP_OK ? RES_OK : RES_ERROR; }
DRESULT wr(BYTE, const BYTE* b, LBA_t s, UINT n) { while (n) { const u32 at = (u32)s * 512, from = at & ~4095u, k = lo<u32>(n, 8 - s % 8); if (held != from) { if (!out()) return RES_ERROR; held = ~0u; if (k < 8 && esp_partition_read(flash, from, block, 4096) != ESP_OK) return RES_ERROR; held = from; } memcpy(block + (at - from), b, k * 512); fresh = true; s += k; b += k * 512; n -= k; } return RES_OK; }
DRESULT ctl(BYTE, BYTE c, void* v) { if (c == CTRL_SYNC) return out() ? RES_OK : RES_ERROR; if (c == GET_SECTOR_COUNT) *(LBA_t*)v = flash->size / 512; else if (c == GET_SECTOR_SIZE) *(WORD*)v = 512; else if (c == GET_BLOCK_SIZE) *(DWORD*)v = 8; return RES_OK; }
// a card as large as wanted: it keeps the few pieces that are not empty, and every other one reads as zeros
u32 bigMB; struct Piece { u32 at; u8 b[512]; }; Piece* big; int nBig; constexpr int BIGS = 40;
Piece* piece(u32 s) { for (int i = 0; i < nBig; i++) if (big[i].at == s) return big + i; return nullptr; }
DRESULT rdBig(BYTE, BYTE* b, LBA_t s, UINT n) { for (; n; n--, s++, b += 512) if (const Piece* p = piece((u32)s)) memcpy(b, p->b, 512); else memset(b, 0, 512); return RES_OK; }
DRESULT wrBig(BYTE, const BYTE* b, LBA_t s, UINT n) { for (; n; n--, s++, b += 512) { Piece* p = piece((u32)s); bool any = false; for (int i = 0; i < 512 && !any; i++) any = b[i] != 0; if (!p && !any) continue; if (!p) { if (nBig == BIGS) return RES_ERROR; p = big + nBig++; p->at = (u32)s; } memcpy(p->b, b, 512); } return RES_OK; }
DRESULT ctlBig(BYTE, BYTE c, void* v) { if (c == GET_SECTOR_COUNT) *(LBA_t*)v = (LBA_t)((u64)bigMB * 1000000 / 512); else if (c == GET_SECTOR_SIZE) *(WORD*)v = 512; else if (c == GET_BLOCK_SIZE) *(DWORD*)v = 8; return RES_OK; }
bool powerUp() { if (bigMB) { static const ff_diskio_impl_t D = {st, st, rdBig, wrBig, ctlBig}; ff_diskio_register(0, &D); return true; } flash = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_FAT, "card"); static const ff_diskio_impl_t D = {st, st, rd, wr, ctl}; if (flash) ff_diskio_register(0, &D); return flash != nullptr; }
void powerDown() {} bool answers() { return true; }
#endif
void unmount() { if (!mounted) return; f_mount(nullptr, "0:", 0); ff_diskio_register(0, nullptr); mounted = false; }
Handle* at(int h, int a, int b) { return h >= 0 && h < COUNT(hs) && hs[h].kind >= a && hs[h].kind <= b && mounted ? &hs[h] : nullptr; }
bool flush(Handle& k) { UINT put; const UINT n = k.n; k.n = 0; return !n || (f_write(k.f, k.b, n, &put) == FR_OK && put == n); }
int slotOf(u8 kind, void* p) { for (int i = 0; i < COUNT(hs); i++) if (!hs[i].kind) { hs[i] = {kind, 0, 0, kind < 3 && heap_caps_get_free_size(MALLOC_CAP_INTERNAL) > 40000 ? (u8*)malloc(BLOCK) : nullptr, {(FIL*)p}}; return i; } return -1; }
u32 since1970(WORD d, WORD t) { static u32 off, when; if (const Clock c = now(); c.utc != when) when = c.utc, off = c.local - c.utc; const u32 v = (u32)(daysOf(1980 + (d >> 9), hi(1, d >> 5 & 15), hi(1, d & 31)) * 86400) + (u32)((t >> 11) * 3600 + (t >> 5 & 63) * 60 + (t & 31) * 2); return v - off; } // the card's times are local ones
}
volatile bool card::stale; int card::open() { int n = 0; for (Handle& h : hs) n += h.kind != 0; return n; }
void card::alive() { if (esp_task_wdt_status(nullptr) == ESP_OK) esp_task_wdt_reset(); } // whoever is not watched has nobody to tell
bool card::need() { alive(); /* deleting a thousand files is no hang */ if (mounted && stale && !open() && !net::fetching()) unmount(); /* FatFs still holds a file that could not be closed as open: after a new start it knows better */ if (mounted) return true; if (!here) return false; stale = false; board::at = "the card"; const FRESULT r = powerUp() ? f_mount(&fs, "0:", 1) : FR_NOT_READY; board::at = "the system"; odd = r == FR_NO_FILESYSTEM; if (r == FR_OK) return mounted = true; f_mount(nullptr, "0:", 0); ff_diskio_register(0, nullptr); powerDown(); return false; }
#ifdef X3_EMULATOR
void card::pretendSick(bool on) { sick = on; }
void card::pretend(u32 mb) { unmount(); if (!big) big = (Piece*)malloc(BIGS * sizeof(Piece)); bigMB = big ? mb : 0; nBig = 0; here = true; here = need(); }
#endif
bool card::there() { return here; }
void card::begin() { here = true; here = need(); }
void card::park() { if (open()) return; unmount(); powerDown(); }
bool card::poll() { // it has no switch that says it is in, so it is asked
  if (mounted) { if (answers() || answers()) return false; for (Handle& h : hs) if (h.kind) { if (h.kind == 3) { f_closedir(h.d); free(h.d); } else free(h.f); free(h.b); h = {}; } unmount(); powerDown(); here = odd = false; return true; }
  if (here) return need() ? false : (here = false, true); const bool was = odd; here = true; here = need(); return here || odd != was; // one that can't be read has to be told too
}
int hal_card() { return here && card::need(); } int hal_card_odd() { return odd; }
u32 hal_space(int total) {
#ifdef X3_EMULATOR
  return total ? 30436 : 30023; // as the simulator's says, whatever is on it: the two are compared
#endif
  FATFS* f; DWORD n; if (!card::need()) return 0; if (total) return (u32)((u64)(fs.n_fatent - 2) * fs.csize / 2048); return f_getfree("0:", &n, &f) == FR_OK ? (u32)((u64)n * fs.csize / 2048) : 0; }
int hal_card_fact(int w) { // what it said when it woke up
#ifdef X3_EMULATOR
  if (!big) { static const int V[CA_COUNT] = {3, 2024, 5, 31914, 0x7a3c91e4, 32, 32768, 20000}; return w >= 0 && w < CA_COUNT ? V[w] : -1; } // as the simulator's says; a pretended one is asked
#endif
  if (!card::need()) return -1; switch (w) { case CA_FAT: return fs.fs_type == FS_FAT32 ? 32 : 16; case CA_CLUSTER: return fs.csize * 512; }
#ifndef X3_EMULATOR
  switch (w) { case CA_MAKER: return sd.cid.mfg_id & 255; case CA_YEAR: return 2000 + (sd.cid.date >> 4 & 255); case CA_MONTH: return sd.cid.date & 15; case CA_MB: return (int)((u64)sd.csd.capacity * (u32)sd.csd.sector_size / 1000000); case CA_SERIAL: return sd.cid.serial; case CA_KHZ: return sd.real_freq_khz; }
#endif
  return -1; }
int hal_card_name(char* n, int max) {
#ifdef X3_EMULATOR
  if (!big && max > 5) { memcpy(n, "SC32G", 6); return 5; }
#endif
#ifndef X3_EMULATOR
  if (card::need()) { Str<12> s; for (int i = 0; i < 8 && sd.cid.name[i]; i++) if (sd.cid.name[i] > ' ' && sd.cid.name[i] < 127) s.ch(sd.cid.name[i]); if (max > s.n) { memcpy(n, s.s, (u32)s.n + 1); return s.n; } }
#endif
  if (max) *n = 0; return -1; }
int hal_card_format() { // the whole card: a table of its own and one FAT32 on it. Only core/apps/card.cpp asks for it, after three keys pressed by hand
  if (card::open() || (!here && !odd)) return -1; constexpr u32 ROOM = 16384; void* const b = malloc(ROOM); if (!b) return -1; if (!net::quiet(10000)) { free(b); return -1; } unmount(); struct Loud { ~Loud() { net::loud(); } } after; if (!powerUp()) { free(b); return -1; }
  const bool watched = esp_task_wdt_status(nullptr) == ESP_OK; if (watched) esp_task_wdt_delete(nullptr); board::at = "formatting"; MKFS_PARM how = {FM_FAT32, 0, 0, 0, 0}; FRESULT r = f_mkfs("0:", &how, b, ROOM); if (r == FR_MKFS_ABORTED) how.fmt = FM_FAT, r = f_mkfs("0:", &how, b, ROOM); /* too small for FAT32 */
  free(b); ff_diskio_register(0, nullptr); powerDown(); board::at = "the system"; if (watched) esp_task_wdt_add(nullptr); here = true; here = card::need(); return r == FR_OK && here ? 0 : -1; }
int hal_open(const char* p, int mode) {
  if (!card::need()) return -1; FIL* f = (FIL*)malloc(sizeof(FIL)); if (!f) return -1; const BYTE m = mode == 0 ? FA_READ : mode == 1 ? FA_WRITE | FA_CREATE_ALWAYS : FA_WRITE | FA_OPEN_APPEND; if (f_open(f, p, m) == FR_OK) { const int h = slotOf(mode ? 2 : 1, f); if (h >= 0) return h; f_close(f); } free(f); return -1; }
int hal_read(int h, void* to, int n) {
  Handle* k = at(h, 1, 1); if (!k) return -1; if (n <= 0) return 0; UINT got; if (n >= BLOCK) card::alive(); if (!k->b || (n >= BLOCK && k->i == k->n)) return f_read(k->f, to, (UINT)n, &got) == FR_OK ? (int)got : -1;
  u8* o = (u8*)to; int done = 0; while (done < n) { if (k->i == k->n) { card::need(); k->i = k->n = 0; if (f_read(k->f, k->b, (UINT)(BLOCK - f_tell(k->f) % 512), &got) != FR_OK) return done ? done : -1; if (!got) break; k->n = (u16)got; } const int c = lo(n - done, k->n - k->i); memcpy(o + done, k->b + k->i, (size_t)c); k->i += c; done += c; } return done;
}
int hal_write(int h, const void* from, int n) {
  Handle* k = at(h, 2, 2); if (!k) return -1; if (n <= 0) return 0; if (n >= BLOCK) card::alive(); UINT put; if (!k->b || n >= BLOCK) return (!k->b || flush(*k)) && f_write(k->f, from, (UINT)n, &put) == FR_OK && put == (UINT)n ? n : -1;
  const u8* p = (const u8*)from; for (int left = n; left;) { const int c = lo(left, BLOCK - k->n); memcpy(k->b + k->n, p, (size_t)c); k->n += c; p += c; left -= c; if (k->n == BLOCK && !flush(*k)) return -1; } return n; // a full card is told here, or at the latest when it closes: every writer asks both
}
int hal_seek(int h, u32 to) {
  Handle* k = at(h, 1, 2); if (!k) return -1; if (k->kind == 1) { to = lo<u32>(to, f_size(k->f)); const u32 end = f_tell(k->f); if (k->b && to <= end && to + k->n >= end) { k->i = (u16)(k->n - (end - to)); return 0; } k->i = k->n = 0; } else if (k->b && !flush(*k)) return -1;
  return f_lseek(k->f, to) == FR_OK ? 0 : -1;
}
u32 hal_size(int h) { Handle* k = at(h, 1, 2); return !k ? 0 : (u32)f_size(k->f) + (k->kind == 2 ? k->n : 0); }
int hal_close(int h) { if (h < 0 || h >= COUNT(hs) || !hs[h].kind) return -1; Handle& k = hs[h]; const bool all = k.kind != 2 || !k.b || !mounted || flush(k); const FRESULT r = k.kind == 3 ? f_closedir(k.d) : f_close(k.f); if (r != FR_OK) card::stale = true; free(k.f); free(k.b); k = {}; return r == FR_OK && all && mounted ? 0 : -1; }
static bool isRoot(const char* p) { while (*p == '/') p++; return !*p; }
int hal_stat(const char* p) { if (!card::need()) return -1; if (isRoot(p)) return 1; FILINFO i; return f_stat(p, &i) != FR_OK ? -1 : i.fattrib & AM_DIR ? 1 : 0; }
int hal_remove(const char* p) { return card::need() && !isRoot(p) && f_unlink(p) == FR_OK ? 0 : -1; }
int hal_rename(const char* a, const char* b) { return card::need() && f_rename(a, b) == FR_OK ? 0 : -1; }
int hal_mkdir(const char* p) { return card::need() && f_mkdir(p) == FR_OK ? 0 : -1; }
int hal_dir(const char* p) { if (!card::need()) return -1; FF_DIR* d = (FF_DIR*)malloc(sizeof(FF_DIR)); if (!d) return -1; if (f_opendir(d, p) == FR_OK) { const int h = slotOf(3, d); if (h >= 0) return h; f_closedir(d); } free(d); return -1; }
int hal_next(int h, DirEnt* e) {
  Handle* k = at(h, 3, 3); if (!k) return -1; FILINFO i; do { if (f_readdir(k->d, &i) != FR_OK) return -1; if (!i.fname[0]) return 0; } while ((i.fattrib & (AM_HID | AM_SYS)) == (AM_HID | AM_SYS)); // what Windows keeps there for itself
  Str<256> n(i.fname); memcpy(e->name, n.s, (u32)n.n + 1); e->size = i.fattrib & AM_DIR ? 0 : (u32)i.fsize; e->time = since1970(i.fdate, i.ftime); e->dir = i.fattrib & AM_DIR ? 1 : 0; return 1;
}
