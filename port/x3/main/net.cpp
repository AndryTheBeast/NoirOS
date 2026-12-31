// Wi-Fi: on only when something is fetched or looked for, off soon afterwards. A task of its own does the waiting
#ifndef X3_EMULATOR
#include "board.h"
#include <stdlib.h>
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
namespace {
struct Known { char name[33], pass[65]; }; constexpr int KNOWN = 8; struct { u32 n; Known k[KNOWN]; } mine; bool loaded; // the one used last stands first
struct Seen { char name[33]; i8 rssi; u8 locked; } seen[20]; int nSeen;
enum { OFF, GOING, UP, NONE }; volatile u8 state; volatile bool want, radio; volatile u32 offAt; TaskHandle_t task; SemaphoreHandle_t air; EventGroupHandle_t bits; enum { B_UP = 1, B_DOWN = 2, B_REFUSED = 4, B_ASKED = 8 }; /* ASKED: somebody at the keys waits for the radio */ volatile u32 done; volatile bool atWork;
struct { Str<640> url; Str<64> path; u32 seq, at, most; } job; /* most: only so much from at, straight into the file; 0 for a whole page */ portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED; esp_netif_t* face; constexpr size_t ROOM = 95000; // what Wi-Fi, an encrypted connection and a little air take together. Measured on the X3: Wi-Fi and a call of Remote testing 47 KB; in the emulator: an encrypted page 40 KB
constexpr size_t BLE = 60000; // and what Bluetooth takes, measured there
bool wanted() { return want || net::held; } u32 noneAt;
u32 ms() { return (u32)(esp_timer_get_time() / 1000); }
void load() { if (loaded) return; loaded = true; if (store::get("nets", &mine, sizeof mine) != (int)sizeof mine || mine.n > KNOWN) memset(&mine, 0, sizeof mine); }
int known(const char* n) { load(); for (int i = 0; i < (int)mine.n; i++) if (eq(mine.k[i].name, n)) return i; return -1; }
void copy(char* o, const char* s, int max) { int i = 0; while (i < max - 1 && s[i]) o[i] = s[i], i++; o[i] = 0; }
void first(const char* n, const char* p) { Known k = {}; copy(k.name, n, sizeof k.name); copy(k.pass, p, sizeof k.pass); int i = known(n); if (i == 0 && eq(mine.k[0].pass, k.pass)) return; if (i < 0) i = mine.n < KNOWN ? (int)mine.n++ : KNOWN - 1; memmove(mine.k + 1, mine.k, (u32)i * sizeof(Known)); mine.k[0] = k; store::put("nets", &mine, sizeof mine); }
void happened(void*, esp_event_base_t base, int32_t id, void* data) {
  if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) xEventGroupSetBits(bits, B_UP);
  if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) { const int r = ((wifi_event_sta_disconnected_t*)data)->reason; const bool no = r == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT || r == WIFI_REASON_HANDSHAKE_TIMEOUT || r == WIFI_REASON_MIC_FAILURE || r == WIFI_REASON_802_1X_AUTH_FAILED; xEventGroupClearBits(bits, B_UP); xEventGroupSetBits(bits, B_DOWN | (no ? B_REFUSED : 0)); printf("wi-fi: let go, reason %d\n", r); }
}
bool byOs() { return xTaskGetCurrentTaskHandle() != task; } // called from Settings, by the task that also looks after Bluetooth
bool radioOn() {
  if (radio) return true; if (heap_caps_get_free_size(MALLOC_CAP_INTERNAL) < ROOM + (ble::busy() ? 0 : BLE)) { net::cramped = true; /* also when it only rests just now: it must not wake up in the middle */ if (byOs()) ble::rest(true); for (int i = 0; i < 60 && ble::busy(); i++) vTaskDelay(pdMS_TO_TICKS(50)); } // the keyboard steps back while the news comes in, and is looked for again afterwards
  static bool once; if (!once) { once = true; esp_netif_init(); esp_event_loop_create_default(); face = esp_netif_create_default_wifi_sta(); esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, happened, nullptr); esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, happened, nullptr); }
  wifi_init_config_t c = WIFI_INIT_CONFIG_DEFAULT(); if (esp_err_t e = esp_wifi_init(&c); e != ESP_OK) { printf("wi-fi: %s\n", esp_err_to_name(e)); net::cramped = false; return false; } esp_wifi_set_storage(WIFI_STORAGE_RAM); esp_wifi_set_mode(WIFI_MODE_STA); if (esp_wifi_start() != ESP_OK) { esp_wifi_deinit(); net::cramped = false; return false; } return radio = true;
}
void radioOff() { if (!radio) return; esp_wifi_disconnect(); esp_wifi_stop(); esp_wifi_deinit(); radio = false; state = OFF; net::cramped = false; }
bool connect(const char* name, const char* pass, u32 most) {
  if (!radioOn()) return false; wifi_config_t c = {}; copy((char*)c.sta.ssid, name, 33); if (len(name) == 32) memcpy(c.sta.ssid, name, 32); memcpy(c.sta.password, pass, (u32)lo(len(pass), 64)); c.sta.scan_method = WIFI_ALL_CHANNEL_SCAN; c.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL; c.sta.threshold.authmode = *pass ? WIFI_AUTH_WPA_PSK : WIFI_AUTH_OPEN; c.sta.pmf_cfg.capable = true;
  esp_wifi_disconnect(); vTaskDelay(pdMS_TO_TICKS(50)); esp_wifi_set_config(WIFI_IF_STA, &c); const u32 t = ms(); int refused = 0; for (int i = 0; i < 4 && ms() - t < most; i++) { xEventGroupClearBits(bits, B_UP | B_DOWN | B_REFUSED); if (esp_wifi_connect() != ESP_OK) return false; const EventBits_t b = xEventGroupWaitBits(bits, B_UP | B_DOWN | B_ASKED, pdFALSE, pdFALSE, pdMS_TO_TICKS(hi<int>(1, (int)(most - (ms() - t))))); if (b & B_UP) return true; if (b & B_ASKED) { esp_wifi_disconnect(); /* else it could not look around */ return false; } if (b & B_REFUSED && ++refused == 2) return false; } return false;
}
int look() { // what is in reach, the strongest first, each name once
  if (!radioOn()) return 0; wifi_scan_config_t c = {}; c.scan_time.active.min = 60; c.scan_time.active.max = 150; if (esp_wifi_scan_start(&c, true) != ESP_OK) return 0; u16 n = 40; wifi_ap_record_t* r = (wifi_ap_record_t*)calloc(n, sizeof *r); nSeen = 0; if (!r) { esp_wifi_clear_ap_list(); return 0; }
  if (esp_wifi_scan_get_ap_records(&n, r) == ESP_OK) for (int i = 0; i < n && nSeen < COUNT(seen); i++) { const char* s = (const char*)r[i].ssid; if (!*s) continue; bool had = false; for (int k = 0; k < nSeen; k++) had = had || eq(seen[k].name, s); if (had) continue; Seen& q = seen[nSeen++]; copy(q.name, s, 33); q.rssi = r[i].rssi; q.locked = r[i].authmode != WIFI_AUTH_OPEN; } free(r); return nSeen;
}
bool bringUp() { // the one used last, else whichever known one is in reach
  load(); state = GOING; if (mine.n && connect(mine.k[0].name, mine.k[0].pass, 9000)) { state = UP; return true; } if (xEventGroupGetBits(bits) & B_ASKED) return false; if (mine.n > 1) { const int n = look(); for (int i = 0; i < n && wanted(); i++) { const int k = known(seen[i].name); if (k > 0) { const Known q = mine.k[k]; if (connect(q.name, q.pass, 8000)) { first(q.name, q.pass); state = UP; return true; } } if (xEventGroupGetBits(bits) & B_ASKED) return false; } } noneAt = ms(); if (wanted()) state = NONE; return false;
}
void run(void*) {
  for (;;) { ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000)); xSemaphoreTake(air, portMAX_DELAY);
    if (wanted() && state != UP && (state != NONE || (net::held && ms() - noneAt > 30000))) { if (bringUp()) fetch::time(); } if (state == UP && !(xEventGroupGetBits(bits) & B_UP)) state = wanted() ? GOING : OFF; // it went away
    static Str<640> url; static Str<64> path; portENTER_CRITICAL(&lock); const u32 s = job.seq, at = job.at, most = job.most; url = job.url; path = job.path; portEXIT_CRITICAL(&lock); if (s && s != done) { atWork = true; done = s; const int n = state != UP || !want ? -1 : most ? fetch::piece(url, path, at, most, s) : fetch::page(url, s); atWork = false; if (net::seq == s) post({Msg::FETCHED, 0, 0, n, s}); }
    if (!wanted() && radio && (!offAt || (i32)(ms() - offAt) >= 0)) { radioOff(); offAt = 0; } if (!wanted() && !radio) state = OFF; xSemaphoreGive(air); }
}
bool ready() { if (task) return true; if (!air) air = xSemaphoreCreateMutex(); if (!bits) bits = xEventGroupCreate(); return air && bits && xTaskCreate(run, "net", 8192, nullptr, 4, &task) == pdPASS; }
bool take(u32 most) { if (!ready()) return false; xEventGroupSetBits(bits, B_ASKED); /* a try to connect gives way */ const bool got = xSemaphoreTake(air, pdMS_TO_TICKS(most)) == pdTRUE; xEventGroupClearBits(bits, B_ASKED); return got; } void letGo() { if (task) xSemaphoreGive(air); } void give() { offAt = hi<u32>(1, ms() + 45000); xSemaphoreGive(air); }
}
volatile u32 net::seq; volatile bool net::cramped, net::held;
bool net::fetching() { return atWork || (job.seq && job.seq != done); }
bool net::quiet(u32 most) { if (!task) return true; net::seq = net::seq + 1; fetch::cut(); return take(most); } void net::loud() { letGo(); }
bool net::busy() { if (held && !task) ready(); return radio || wanted(); }
int hal_net() { return state; }
void hal_net_set(int on) { if (!ready()) return; if (on && state == NONE) state = OFF; want = on != 0; if (!on) offAt = 0, net::seq = net::seq + 1; xTaskNotifyGive(task); }
static int order(const char* u, const char* p, u32 at, u32 most) { if (!ready()) return -1; card::need(); /* it lies parked on the lock; the task that fetches only writes */ portENTER_CRITICAL(&lock); net::seq = net::seq + 1; if (!net::seq) net::seq = 1; job.url.set(u); job.path.set(p); job.at = at; job.most = most; job.seq = net::seq; portEXIT_CRITICAL(&lock); xTaskNotifyGive(task); return 0; }
int hal_fetch(const char* u, const char* p) { return order(u, p, 0, 0); } int hal_fetch_on(const char* u, const char* p, u32 at, u32 most) { return most ? order(u, p, at, most) : -1; }
int fetchedInto() { if (job.most) return 0; hal_remove(job.path); return hal_rename(fetch::PART, job.path); } // by the task that runs the OS, so that nobody reads it meanwhile
int hal_scan() { if (!take(6000)) return nSeen; const bool was = state == UP; look(); if (was && !(xEventGroupGetBits(bits) & B_UP)) state = OFF; give(); return nSeen; }
int hal_network(int i, char* n, int max) { if (i < 0 || i >= nSeen) return -1; const Seen& s = seen[i]; copy(n, s.name, max); return (s.rssi > -56 ? 3 : s.rssi > -67 ? 2 : s.rssi > -78 ? 1 : 0) | (s.locked ? 4 : 0) | (known(s.name) >= 0 ? 8 : 0); }
int hal_join(const char* n, const char* p) { if (net::fetching()) fetch::cut(); /* what is on its way could not go on over another network anyway */ if (!take(12000)) return -1; const int k = known(n); char pass[65]; copy(pass, *p || k < 0 ? p : mine.k[k].pass, 65); state = GOING; const bool ok = connect(n, pass, 14000); state = ok ? UP : OFF; if (ok) first(n, pass), fetch::time(); give(); return ok ? 0 : -1; }
void hal_forget(const char* n) { const int i = known(n); if (i < 0) return; if (i == 0 && state == UP && take(2000)) { esp_wifi_disconnect(); state = OFF; give(); } mine.n--; memmove(mine.k + i, mine.k + i + 1, (u32)(mine.n - (u32)i) * sizeof(Known)); memset(mine.k + mine.n, 0, sizeof(Known)); store::put("nets", &mine, sizeof mine); }
int hal_joined(char* n, int max) { load(); copy(n, mine.n ? mine.k[0].name : "", max); return len(n); }
#endif
