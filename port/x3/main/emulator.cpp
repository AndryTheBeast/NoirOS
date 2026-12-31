// The core on the X3's kind of chip, in Espressif's emulator: no glass, no keys, no radio. A script on the card says what to press, time goes on
// only as the script says, and after each line it prints what the glass would show, as one number. tests/emulator.js does the same in the simulator
#ifdef X3_EMULATOR
#include "board.h"
#include "sys.h"
#include "update.h"
#include <sys/time.h>
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_eth.h"
#include "esp_eth_mac_openeth.h"
#include "esp_event.h"
#include "esp_netif.h"
// The emulator is three times slower when code that runs and data that is written share a page of 4 KB, as the end of the one and the start of the other do. This fills the page up; tools/port.js checks it after each build
extern "C" __attribute__((used, section(".iram1.room"), aligned(4))) const u8 iramRoom[0xf00] = {1};
extern "C" { void x3_init(); void x3_key(int key, int press); void x3_tick(); int x3_next(); void x3_event(int type, int a); }
static int bleOn; static i64 skew; static u32 t, due, seed = 12345, sum = 2166136261u, fetchAt; static int netUp, grays; constexpr u32 UTC0 = 1798634468;
const char* volatile board::at = "";
bool board::clockWasLost() { return true; } void board::setClock(u32 v) { printf("the network says it is %u\n", (unsigned)v); }
static void mix(const u8* p) { for (int i = 0; i < 66; i++) sum = (sum ^ p[i]) * 16777619u; }
bool post(const Msg&) { return true; } bool waiting(Msg::Type, int) { return false; } volatile u32 net::seq; volatile bool net::cramped, net::held; bool net::busy() { return false; } bool net::fetching() { return false; } bool net::quiet(u32) { return true; } void net::loud() {}
u32 hal_utc() { return (u32)(UTC0 + t / 1000 + skew); } void hal_set_utc(u32 v) { skew += (i64)v - hal_utc(); } u32 hal_ms() { return t; } int hal_battery() { return 87; } int hal_charging() { return 0; } int hal_millivolts() { return 3300 + 87 * 9; } int hal_milliamps() { return -3; } int hal_gauge(int w) { static const int V[GA_COUNT] = {231, 562, 646, -3, GA_NONE, GA_NONE, 14, 99, 650}; return w < 0 || w >= GA_COUNT ? GA_NONE : V[w]; } int hal_waiting() { return 0; }
void hal_present(int x, int y, int w, int h, int mode) { sum = (sum ^ (u32)(x * 7 + y * 11 + w * 13 + h * 17 + mode)) * 16777619u; for (int i = 0; i < 792; i++) mix(x3_row(i)); static u8 c[792]; if (x3_cols(x, c)) for (u8 v : c) sum = (sum ^ v) * 16777619u; }
int hal_tones(u16* o) { static const u16 T[4] = {0, 17694, 45219, 65535}; memcpy(o, T, sizeof T); return 4; } int hal_gray(int planes) { grays++; for (int n = 0; n < planes; n++) for (int i = 0; i < 792; i++) mix(x3_gray(n, i)); return 0; }
int hal_net() { return netUp; } void hal_net_set(int on) { netUp = on ? 2 : 0; } int hal_scan() { return 0; } int hal_network(int, char*, int) { return -1; } int hal_join(const char*, const char*) { return -1; } void hal_forget(const char*) {} int hal_joined(char* n, int) { *n = 0; return 0; } static bool wired; static struct { Str<640> url; Str<64> path; u32 at, most; } job; int hal_fetch_on(const char* u, const char* p, u32 at, u32 most) { job.url.set(u); job.path.set(p); job.at = at; job.most = most; fetchAt = t + 600; return 0; } int hal_fetch(const char* u, const char* p) { return hal_fetch_on(u, p, 0, 0); }
static int bring() { if (!wired) return -1; if (job.most) return fetch::piece(job.url, job.path, job.at, job.most, net::seq); const int n = fetch::page(job.url, net::seq); hal_remove(job.path); return n > 0 && hal_rename(fetch::PART, job.path) == 0 ? n : -1; } // only a script about updates has a network
int hal_tilt(int a) { static const int T[3] = {0, 880, 480}; return T[a]; } int hal_ble() { return bleOn; } void hal_ble_set(int on) { bleOn = on != 0; } int hal_ble_scan() { return 0; } int hal_ble_found(int, char*, int) { return -1; } int hal_ble_pair(int) { return -1; } int hal_ble_code() { return -1; } void hal_ble_forget(int) {}
u32 hal_dice() { seed = seed * 1664525u + 1013904223u; return seed ^ seed >> 13; } static bool wentOff; void hal_off() { wentOff = true; } // the script presses Power for it
static void files() { timeval v = {}; v.tv_sec = (time_t)now().local; settimeofday(&v, nullptr); } // the time a file gets
static void run(u32 ms) { const u32 end = t + ms; for (;;) { if (!(due > t)) due = t + (u32)hi(1, x3_next()); u32 at = due; const bool f = fetchAt && fetchAt <= at; if (f) at = hi(t, fetchAt); if (at > end) { t = end; return; } t = at; due = 0; files(); if (f) fetchAt = 0, x3_event(EV_FETCHED, bring()); else x3_tick(); } }
// The emulator's network plug. A script that begins with w only fetches: each line is an address, and it says what came and what memory that took
static size_t room() { return heap_caps_get_free_size(MALLOC_CAP_INTERNAL); }
static void wire() {
  esp_netif_init(); esp_event_loop_create_default(); const esp_netif_config_t nc = ESP_NETIF_DEFAULT_ETH(); esp_netif_t* face = esp_netif_new(&nc); eth_mac_config_t mc = ETH_MAC_DEFAULT_CONFIG(); eth_phy_config_t pc = ETH_PHY_DEFAULT_CONFIG(); pc.autonego_timeout_ms = 100;
  esp_eth_config_t ec = ETH_DEFAULT_CONFIG(esp_eth_mac_new_openeth(&mc), esp_eth_phy_new_dp83848(&pc)); esp_eth_handle_t eth = nullptr; if (esp_eth_driver_install(&ec, &eth) != ESP_OK) { printf("no plug\n"); return; }
  esp_netif_attach(face, esp_eth_new_netif_glue(eth)); esp_eth_start(eth); esp_netif_ip_info_t ip = {}; for (int i = 0; i < 100 && !ip.ip.addr; i++) { vTaskDelay(pdMS_TO_TICKS(100)); esp_netif_get_ip_info(face, &ip); } printf("network %d\n", ip.ip.addr != 0);
}
// A script that begins with n is the X3 with Remote testing on: the first line is the key as it comes over the cable, then it answers whoever calls. q ends it
static bool byHand = true, quit; int hal_by_hand() { return byHand; }
void air::command(const char* l, bool cable) {
  if (known(l, cable)) return; if (*l == 'i') printf("{\"panel\":-1,\"free\":%u,\"open\":%d,\"remote\":%d,\"till\":%u,\"held\":%d}\n", (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), card::open(), hal_remote(), (unsigned)hal_remote_till(), net::held);
  else if (*l == 'k' && l[1] >= '0' && l[1] <= '6' && l[2] >= '0' && l[2] <= '2') byHand = cable, due = 0, x3_key(l[1] - '0', l[2] - '0'), byHand = true; else if (*l == 'q') quit = true;
}
static void listens(char* p) { wire(); netUp = 2; air::keepLog(); hal_remote_set(hal_utc() + 3600); for (int line = 0; *p;) { char* e = p; while (*e && *e != '\n') e++; const bool more = *e; *e = 0; printf("= %d ", ++line); air::command(p + 2, true); p = more ? e + 1 : e; } printf("listens\n"); for (int i = 0; i < 20000 && !quit; i++) { air::tick(); vTaskDelay(pdMS_TO_TICKS(10)); } hal_remote_set(0); air::tick(); printf("= off %d %u\n", hal_remote(), (unsigned)hal_remote_till()); }
static void fetches(char* p) {
  wire(); fetch::time(); for (int line = 0; *p;) { char* e = p; while (*e && *e != '\n') e++; const bool more = *e; *e = 0; const size_t was = room(); heap_caps_monitor_local_minimum_free_size_start(); const u32 at = esp_log_timestamp(); const int n = fetch::page(p + 2, net::seq);
    const size_t low = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL); heap_caps_monitor_local_minimum_free_size_stop(); u32 h = 2166136261u; if (n > 0) { const int f = hal_open(fetch::PART, 0); static u8 b[1024]; for (int k; (k = hal_read(f, b, sizeof b)) > 0;) for (int i = 0; i < k; i++) h = (h ^ b[i]) * 16777619u; hal_close(f); }
    vTaskDelay(pdMS_TO_TICKS(300)); printf("= %d %d %08x took %d of %d, left behind %d, open %d, ms %u\n", ++line, n, (unsigned)h, (int)(was - low), (int)was, (int)(was - room()), card::open(), (unsigned)(esp_log_timestamp() - at)); p = more ? e + 1 : e; }
}
// A script that begins with f makes cards new: each line is a size in MB, 0 is the one in the flash. It says what came of it, and whether a file is kept on it
static void formats(char* p) {
  for (int line = 0; *p;) { char* e = p; while (*e && *e != '\n') e++; const bool more = *e; *e = 0; const u32 mb = (u32)toInt(p + 2); card::pretend(mb); const int odd = hal_card_odd(), was = hal_card(), r = hal_card_format(); static u8 b[3000]; bool ok = hal_mkdir("/x3os") == 0; int h = hal_open("/x3os/A long name that is kept.txt", 1); for (int i = 0; i < 3000; i++) b[i] = (u8)(i * 7); ok = ok && h >= 0 && hal_write(h, b, 3000) == 3000; ok = hal_close(h) == 0 && ok; memset(b, 0, sizeof b); card::park(); h = hal_open("/x3os/A long name that is kept.txt", 0); ok = ok && hal_read(h, b, 3000) == 3000; hal_close(h); for (int i = 0; i < 3000; i++) ok = ok && b[i] == (u8)(i * 7);
    if (!mb) { const char* const S = "/x3os/sick.txt"; h = hal_open(S, 1); hal_write(h, b, 700); card::pretendSick(true); const int shut = hal_close(h); card::pretendSick(false); h = hal_open(S, 1); const int again = h >= 0, put = hal_write(h, b, 700), good = hal_close(h); card::park(); h = hal_open(S, 0); printf("a file that could not be closed: %d, opened again %d %d %d, %u of it\n", shut, again, put, good, (unsigned)hal_size(h)); hal_close(h); }
    int things = 0; h = hal_dir("/"); static DirEnt d; while (hal_next(h, &d) > 0) things++; hal_close(h); printf("= %d %u before %d %d format %d fat %d pieces %d kept %d things %d open %d\n", ++line, (unsigned)mb, was, odd, r, hal_card_fact(CA_FAT), hal_card_fact(CA_CLUSTER), ok, things, card::open()); p = more ? e + 1 : e; }
}
extern "C" void t_open(int app);
static void os_(void*) {
  store::begin(); { u32 n = 0; const int had = store::get("starts", &n, 4); n++; store::put("starts", &n, 4); printf("start %u of this flash, %d\n", (unsigned)n, had); } const esp_partition_t* me = esp_ota_get_running_partition(); esp_ota_img_states_t st = ESP_OTA_IMG_UNDEFINED; esp_ota_get_state_partition(me, &st); printf("runs from %s at 0x%x, state %x\n", me->label, (unsigned)me->address, (unsigned)st); { u32 n = 0; store::get("starts", &n, 4); u8 mute = 0; store::get("mute", &mute, 1); if (st == ESP_OTA_IMG_PENDING_VERIFY && n >= 2 && !mute) printf("says it is well: %d\n", esp_ota_mark_app_valid_cancel_rollback()); } // the first time it keeps quiet: device/install.py rehearse wants to see both
  files(); card::begin(); printf("card %d, free %u\n", hal_card(), (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL)); x3_init(); run(20000); printf("= 0 start %08x\n", (unsigned)sum); int h = hal_open("/script.txt", 0); static char all[6000]; const int n = h < 0 ? 0 : hal_read(h, all, sizeof all - 1); if (h >= 0) hal_close(h); all[hi(0, n)] = 0; int line = 0; if (*all == 'w') { fetches(all); *all = 0; } if (*all == 'n') { listens(all); *all = 0; } if (*all == 'f') { formats(all); *all = 0; }
  if (*all == 'u') { // about updates: the first line says where the page is. The chip starts again in the middle of it, and then the next script is there
    hal_remove("/script.txt"); hal_rename("/script-2.txt", "/script.txt"); hal_rename("/script-3.txt", "/script-2.txt"); hal_rename("/script-4.txt", "/script-3.txt"); char* e = all; while (*e && *e != '\n') e++; const bool more = *e; *e = 0; update::from.set(all + 2); if (all[2]) wire(), wired = true; char v[24]; const int o = hal_other(v, sizeof v); printf("this is %s, beside it %d %s, came %s, fell %s\n", VERSION, o, v, update::came.s, update::fell.s); memmove(all, more ? e + 1 : e, strlen(more ? e + 1 : e) + 1); }
  for (char* p = all; *p;) { char* e = p; while (*e && *e != '\n') e++; const bool more = *e; *e = 0; if (*p == 'k') due = 0, x3_key(p[1] - '0', p[2] - '0'); else if (*p == 'r') run((u32)toInt(p + 1)); else if (*p == 'w') { for (int i = 0; i < 1200 && update::busy(); i++) { const u32 was = update::done(); const int s = update::state; run(250); if (update::done() / 100000 != was / 100000 || update::state != s) printf("at %u of %u, %d\n", (unsigned)update::done(), (unsigned)update::goal.size, update::state); } printf("over: %d %d, %s\n", update::state, update::why, update::newer() ? update::newer() : "none"); } else if (*p == 'b') { store::put("kept", p + 1, len(p)); } else if (*p == 'm') { const u8 one = 1; store::put("mute", &one, 1); } else if (*p == 'x') { fflush(stdout); esp_restart(); } else if (*p == 'g') { char b[32] = {}; const int n = store::get("kept", b, 31); printf("kept: %d %s\n", n, b); } else if (*p == 'o') due = 0, t_open(toInt(p + 1)), x3_event(EV_NET, 0); /* an app, straight away, through the simulator's own door */ if (wentOff) wentOff = false, due = 0, x3_init(); printf("= %d %s %08x\n", ++line, p, (unsigned)sum); p = more ? e + 1 : e; }
  printf("done: %d grays, %d open, least free %u, least stack %u, ms %u\n", grays, card::open(), (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL), (unsigned)uxTaskGetStackHighWaterMark(nullptr), (unsigned)(esp_log_timestamp())); for (;;) vTaskDelay(1000);
}
extern "C" void app_main() { asm volatile("" : : "r"(iramRoom)); xTaskCreate(os_, "os", CONFIG_ESP_MAIN_TASK_STACK_SIZE, nullptr, 5, nullptr); /* as much as it has on the X3 */ vTaskDelete(nullptr); }
#endif
