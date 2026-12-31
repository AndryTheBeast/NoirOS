// What is asked of the network once there is one: a page, and the time. It runs in the emulator too, over its network plug
#include "board.h"
#include <stdlib.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_timer.h"
#include "ff.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#ifdef X3_EMULATOR
constexpr int MOST = 250000; // its card is slow
#else
constexpr int MOST = 4 << 20; // no page is longer. What goes on for ever is not a page
#endif
static u32 clockAt; static u32 ms() { return (u32)(esp_timer_get_time() / 1000); }
void fetch::time() { // from the network, once a day: the clock chip drifts by a few seconds a month, and somebody has to set it the first time
  if (clockAt && ms() - clockAt < 20 * 3600000u && !board::clockWasLost()) return; addrinfo h = {}, *a = nullptr; h.ai_family = AF_INET; h.ai_socktype = SOCK_DGRAM; if (getaddrinfo("pool.ntp.org", "123", &h, &a) || !a) return; const int s = socket(a->ai_family, a->ai_socktype, 0);
  if (s >= 0) { u8 b[48] = {0x23}; timeval w = {}; w.tv_sec = 1; w.tv_usec = 500000; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &w, sizeof w); const i64 t0 = esp_timer_get_time(); if (sendto(s, b, 48, 0, a->ai_addr, a->ai_addrlen) == 48 && recv(s, b, 48, 0) == 48 && (b[0] & 7) == 4 && b[1] > 0 && b[1] < 16) {
    const i64 half = (esp_timer_get_time() - t0) / 2; const auto be = [&](int i) { return (u32)b[i] << 24 | (u32)b[i + 1] << 16 | (u32)b[i + 2] << 8 | b[i + 3]; }; const u32 sec = be(40) - 2208988800u; const u32 us = (u32)(((u64)be(44) * 1000000) >> 32) + (u32)half; if (sec > 1767225600u) { vTaskDelay(pdMS_TO_TICKS((1000000 - us % 1000000) / 1000)); board::setClock(sec + us / 1000000 + 1); clockAt = hi<u32>(1, ms()); printf("the time came from the network\n"); } } close(s); }
  freeaddrinfo(a);
}
static esp_http_client_handle_t ask(const char* url, const char* range) {
  esp_http_client_config_t c = {}; c.url = url; c.user_agent = "Mozilla/5.0 (compatible; FeedReader)"; c.timeout_ms = 8000; c.buffer_size = 2048; c.buffer_size_tx = 1536; c.crt_bundle_attach = esp_crt_bundle_attach; c.disable_auto_redirect = true; const esp_http_client_handle_t h = esp_http_client_init(&c); if (h && range) esp_http_client_set_header(h, "Range", range); return h;
}
// A server that sends a byte now and then is never silent, so no time limit of the client ends it. This does: once the time is up, the line is cut from outside.
constexpr int LONGEST = 60000; static SemaphoreHandle_t hold; static int line = -1; static bool late;
static void watch(int s) { xSemaphoreTake(hold, portMAX_DELAY); line = s; if (late && s >= 0) shutdown(s, SHUT_RDWR); xSemaphoreGive(hold); }
static void tooLong(void*) { xSemaphoreTake(hold, portMAX_DELAY); late = true; if (line >= 0) shutdown(line, SHUT_RDWR); xSemaphoreGive(hold); }
void fetch::cut() { if (hold) tooLong(nullptr); }
static esp_timer_handle_t timer() { // begun for each page
  static esp_timer_handle_t t; if (!hold) hold = xSemaphoreCreateMutex(); if (!t && hold) { esp_timer_create_args_t a = {}; a.callback = tooLong; a.name = "page"; if (esp_timer_create(&a, &t) != ESP_OK) t = nullptr; }
  if (t) { esp_timer_stop(t); xSemaphoreTake(hold, portMAX_DELAY); late = false; xSemaphoreGive(hold); if (esp_timer_start_once(t, LONGEST * 1000LL) != ESP_OK) return nullptr; } return t;
}
static void leave(esp_http_client_handle_t& h) { watch(-1); if (h) esp_http_client_close(h), esp_http_client_cleanup(h); h = nullptr; }
static esp_http_client_handle_t find(const char* url, const char* range, u32 seq, int& code) { // wherever it has moved to: an open line, and what the server said
  esp_http_client_handle_t h = nullptr; code = 0; static Str<640> to; to.set(url);
  for (int hop = 0; hop < 7; hop++) { // each step with a client of its own: a used one still holds what the page before said, and would put it in front of the next
    leave(h); code = 0; if (net::seq != seq || late || !(h = ask(to.s, range)) || esp_http_client_open(h, 0) != ESP_OK) break; watch(esp_http_client_get_socket(h)); esp_http_client_fetch_headers(h); code = esp_http_client_get_status_code(h); if (code != 301 && code != 302 && code != 303 && code != 307 && code != 308) break;
    if (esp_http_client_set_redirection(h) != ESP_OK || esp_http_client_get_url(h, to.s, sizeof to.s) != ESP_OK) break; to.s[sizeof to.s - 1] = 0; to.n = len(to.s);
  }
  return h;
}
int fetch::page(const char* url, u32 seq) { // -1 for everything but the whole thing
  const esp_timer_handle_t clock = timer(); if (!clock) return -1; int code; esp_http_client_handle_t h = find(url, nullptr, seq, code); // without a limit nothing is asked
  int all = -1; if (h && code == 200) {
    static FIL f; char* b = (char*)malloc(4096); if (b && f_open(&f, PART, FA_WRITE | FA_CREATE_ALWAYS) == FR_OK) {
      all = 0; while (all >= 0) { if (net::seq != seq || late) { all = -1; break; } const int n = esp_http_client_read(h, b, 4096); if (n < 0) { all = -1; break; } if (!n) { if (!esp_http_client_is_complete_data_received(h)) all = -1; break; } UINT put; if (f_write(&f, b, (UINT)n, &put) != FR_OK || put != (UINT)n || (all += n) > MOST) all = -1; }
      if (f_close(&f) != FR_OK) all = -1, card::stale = true; if (all < 0) f_unlink(PART);
    } free(b);
  }
  leave(h); esp_timer_stop(clock); if (all < 0) printf("not fetched: answer %d%s\n", code, late ? ", too slow" : ""); return all > 0 ? all : -1;
}
int fetch::piece(const char* url, const char* path, u32 at, u32 most, u32 seq) { // of something large. Only a server that gives exactly this piece will do; what came is kept, also when the rest doesn't follow
  const esp_timer_handle_t clock = timer(); if (!clock) return -1; int code; Str<48> range("bytes="); range.num((int)at).ch('-').num((int)(at + most - 1)); esp_http_client_handle_t h = find(url, range, seq, code); u32 all = 0; bool whole = false;
  if (h && code == 206) { static FIL f; char* b = (char*)malloc(4096); if (b && f_open(&f, path, FA_WRITE | (at ? FA_OPEN_ALWAYS : FA_CREATE_ALWAYS)) == FR_OK) {
      bool ok = f_size(&f) == at && f_lseek(&f, at) == FR_OK; u32 safe = 0; while (ok) { if (net::seq != seq || late) break; const int n = esp_http_client_read(h, b, (int)lo<u32>(4096, most - all)); if (n <= 0) break; UINT put; if (f_write(&f, b, (UINT)n, &put) != FR_OK || put != (UINT)n) { ok = false; break; } all += (u32)n; if (all >= most) { whole = true; break; } if (all - safe >= 65536) safe = all, ok = f_sync(&f) == FR_OK; }
      if (f_close(&f) != FR_OK) whole = false, card::stale = true; } free(b); }
  leave(h); esp_timer_stop(clock); if (!whole) printf("piece at %u: answer %d, %u of %u came\n", (unsigned)at, code, (unsigned)all, (unsigned)most); return whole ? (int)all : -1;
}
