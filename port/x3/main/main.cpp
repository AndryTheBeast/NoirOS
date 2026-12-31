// The loop: keys and news of all kinds go into one queue, one task hands them to the OS one by one, and in between the X3 sleeps
#include "board.h"
#ifndef X3_EMULATOR
#include "panel.h"
#include "keys.h"
#include "trial.h"
#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "esp_task_wdt.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "hal/usb_serial_jtag_ll.h"
extern "C" { void x3_init(); void x3_key(int key, int press); void x3_tick(); int x3_next(); void x3_event(int type, int a); int x3_where(int what); }
int fetchedInto(); void wakeHolds();
static QueueHandle_t box; static int keysIn, typedIn; static int count(int& n, int by) { return __atomic_add_fetch(&n, by, __ATOMIC_RELAXED); } /* three tasks count here */ static volatile bool drawing; static int kind = panel::NONE; static u32 shows, slept, lastTouch; RTC_NOINIT_ATTR static u32 crashes, crashMark;
// ---------------------------------------------------------------- the queue
bool post(const Msg& m) { const bool typed = m.type == Msg::EVENT && (m.a & 255) == EV_TYPED; if (m.type == Msg::KEY) count(keysIn, 1); if (typed) count(typedIn, 1); if (xQueueSend(box, &m, 0) == pdTRUE) return true; if (m.type == Msg::KEY) count(keysIn, -1); if (typed) count(typedIn, -1); return false; }
bool waiting(Msg::Type t, int e) { return t == Msg::KEY ? count(keysIn, 0) > 0 : e == EV_TYPED && count(typedIn, 0) > 0; }
int hal_waiting() { return count(keysIn, 0) + count(typedIn, 0) > 0; }
static u32 began, drew, sent, tookAll; // of the last page: when the key came, how long it was drawn, sent, and until all was done
static bool hand = true; // the last key came from fingers, not from a computer
static Trial trial;
static void handle(const Msg& m) {
  drawing = true; began = hal_ms(); if (m.type == Msg::KEY) { count(keysIn, -1); lastTouch = hal_ms(); hand = !m.a; trial.key(hand, m.p == P_REPEAT); x3_key(m.k, m.p); } else if (m.type == Msg::EVENT) { if ((m.a & 255) == EV_TYPED) count(typedIn, -1), lastTouch = hal_ms(), hand = true, trial.key(true, m.a >> 24 & 1); x3_event(m.a & 255, m.a >> 8); }
  else if (m.seq == net::seq) { int n = m.a; if (n > 0 && fetchedInto() < 0) n = -1; x3_event(EV_FETCHED, n); } drawing = false; }
static volatile u32 beat; // the loop sets it to 0, the key task counts it up
static void keyTask(void*) { for (;;) { vTaskDelay(pdMS_TO_TICKS(10)); board::look(!drawing && !uxQueueMessagesWaiting(box)); if (const u32 b = beat = beat + 1; b % 300 == 0) printf("waiting for %s since %u s\n", board::at, (unsigned)b / 100); } }
// ---------------------------------------------------------------- the glass
void hal_present(int x, int y, int w, int h, int mode) { shows++; const u32 t = hal_ms(); drew = began ? t - began : 0; began = 0; /* 0: no key asked for this page, the minute did */ panel::show(x, y, w, h, mode); tookAll = hal_ms() - t; sent = board::movedAt - t; }
int hal_gray(int planes) { shows++; return panel::gray(planes); }
int hal_tones(u16* t) { static const u16 T[4] = {0, 17694, 45219, 65535}; memcpy(t, T, sizeof T); return 4; } // how much light each gray gives back, as others measured it: docs/HARDWARE.md
// ---------------------------------------------------------------- the way back
static void otherSystem(const char* why) { const esp_partition_t* o = esp_ota_get_next_update_partition(nullptr); printf("to the other system: %s\n", why); crashes = 0; if (o && esp_ota_set_boot_partition(o) == ESP_OK) esp_restart(); printf("there is none\n"); }
static bool onTrial() { esp_ota_img_states_t s; return esp_ota_get_state_partition(esp_ota_get_running_partition(), &s) == ESP_OK && s == ESP_OTA_IMG_PENDING_VERIFY; }
static void isWell() { if (hal_ms() > 60000) crashes = 0; if (trial.well(hal_ms())) { esp_ota_mark_app_valid_cancel_rollback(); printf("this system is well: it stays\n"); } } // until then every restart goes back to the system before
void goesOff() { if (trial.off()) esp_ota_mark_app_valid_cancel_rollback(); }
// ---------------------------------------------------------------- what the cable may ask: device/talk.py. Nothing of what lies on the card
static void info() {
  int t[3] = {}; board::rawTilt(t); printf("{\"panel\":%d,\"faults\":%d,\"i2c\":%d,\"trial\":%d,\"shows\":%u,\"front\":%d,\"side\":%d,\"power\":%d,\"battery\":%d,\"mv\":%d,\"ma\":%d,\"tilt\":[%d,%d,%d],\"card\":%d,\"open\":%d,\"free\":%u,\"least\":%u,\"block\":%u,\"stack\":%u,\"ms\":%u,\"slept\":%u,\"utc\":%u,\"lost\":%d,\"net\":%d,\"ble\":%d,\"drew\":%u,\"sent\":%u,\"moved\":%u,\"all\":%u}\n", kind, panel::faults, board::i2cFaults, onTrial(), (unsigned)shows, board::rawFront(), board::rawSide(), board::rawPower(), hal_battery(), hal_millivolts(), hal_milliamps(), t[0], t[1], t[2], card::there(), card::open(), (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL), (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL), (unsigned)uxTaskGetStackHighWaterMark(nullptr), (unsigned)hal_ms(), (unsigned)slept, (unsigned)hal_utc(), board::clockWasLost(), hal_net(), hal_ble(), (unsigned)drew, (unsigned)sent, (unsigned)board::moved, (unsigned)tookAll); }
int hal_by_hand() { return hand; }
void air::command(const char* l, bool cable) { // i: how it is. s: the page as it stands. k51: key 5, held. m: the motion sensor. g: the battery's gauge. w: who is on the two wires. b: the Bluetooth line. l: the last things said here. x60: Wi-Fi rests for 60 s
  if (known(l, cable)) return; if (*l == 'i') info(); else if (*l == 'm') board::sayMotion(); else if (*l == 'g') board::sayGauge(); else if (*l == 'w') board::sayWires(); else if (*l == 'b') ble::say(); else if (*l == 'k' && l[1] >= '0' && l[1] <= '6' && l[2] >= '0' && l[2] <= '2') pressedKey(), post({Msg::KEY, (u8)(l[1] - '0'), (u8)(l[2] - '0'), 1, 0});
}
static void talk() { // each question ends with a new line
  static char l[96]; static int n; u8 b[16]; while (usb_serial_jtag_ll_rxfifo_data_available()) { const int k = (int)usb_serial_jtag_ll_read_rxfifo(b, sizeof b); for (int i = 0; i < k; i++) { if (b[i] != '\n') { if (n < (int)sizeof l - 1) l[n++] = (char)b[i]; continue; } l[n] = 0; n = 0; FILE* was = stdout; stdout = air::wire(); air::command(l, true); fflush(stdout); stdout = was; } }
}
// ---------------------------------------------------------------- the day
extern "C" void app_main() {
  const esp_reset_reason_t why = esp_reset_reason(); if (crashMark != 0x58334f53) crashMark = 0x58334f53, crashes = 0; if (why == ESP_RST_PANIC || why == ESP_RST_INT_WDT || why == ESP_RST_TASK_WDT || why == ESP_RST_WDT) crashes++; else crashes = 0;
  wakeHolds(); air::keepLog(); printf(OS_NAME " " OS_VERSION ", started because of %d, crashes %u\n", why, (unsigned)crashes); box = xQueueCreate(32, sizeof(Msg)); kind = board::panelKind(); board::begin(); if (crashes >= 3) otherSystem("three crashes, one after another");
  { int held = 0; while (held < 15 && Keys::frontKey(board::rawFront()) == K_BACK) held++, vTaskDelay(pdMS_TO_TICKS(100)); if (held == 15) otherSystem("Back was held at the start"); }
  store::begin(); board::clock(); card::begin(); panel::start(kind); { esp_task_wdt_config_t c = {}; c.timeout_ms = 120000; c.trigger_panic = true; esp_task_wdt_reconfigure(&c); esp_task_wdt_add(nullptr); } // if the OS hangs, it starts again; that counts as a crash. Sleep does not count, the card says that work goes on (card.cpp)
  xTaskCreate(keyTask, "keys", 4096, nullptr, 6, nullptr); printf("free before the start: %u\n", (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
  x3_init(); u32 due = 0, cardAt = hal_ms(), rested = 0, lockedAt = 0; bool have = false, power = board::outside(); lastTouch = hal_ms(); printf("up after %u ms, free %u\n", (unsigned)hal_ms(), (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
  if (panel::faults && onTrial()) { info(); printf("the screen did not answer in time: back to the system before, in 20 s\n"); for (int i = 0; i < 100; i++) talk(), esp_task_wdt_reset(), beat = 0, vTaskDelay(pdMS_TO_TICKS(200)); panel::off(); esp_ota_mark_app_invalid_rollback_and_reboot(); } // nobody should sit in front of a glass that shows a mess
  for (Msg m;;) {
    esp_task_wdt_reset(); beat = 0;
    while (xQueueReceive(box, &m, 0) == pdTRUE) handle(m), have = false;
    const bool locked = x3_where(0) == 2; const auto calm = [&] { return !net::busy() && !air::isOn() && !ble::busy() && !power && hal_ms() > 60000; }; /* asked anew each time: the tick itself may have begun to fetch, and the chip must not sleep then */ board::dozing = locked && calm() && hal_ms() - lastTouch > 3000;
    if (have && (i32)(hal_ms() - due) >= 0) { drawing = true; x3_tick(); drawing = false; have = false; } board::dozing = false; if (!have) due = hal_ms() + (u32)hi(1, x3_next()), have = true;
    const u32 t = hal_ms(); talk(); air::tick(); isWell(); ble::tick(); if (!locked) lockedAt = 0; else if (!lockedAt) lockedAt = hi<u32>(1, t); ble::rest(net::cramped || (lockedAt && t - lockedAt > 60000));
    if (const bool p = board::outside(); p != power) { power = p; have = false; x3_event(EV_POWER, p); continue; }
    if (!locked && !net::fetching() && !board::touched() && !card::open() && t - cardAt > (card::there() ? 3000u : 10000u)) { cardAt = t; if (card::poll()) { have = false; x3_event(EV_CARD, 0); continue; } }
    const u32 idle = t - lastTouch, left = (i32)(due - t) > 0 ? due - t : 0; if (idle > 2000 && rested != shows) panel::rest(), rested = shows; if (!left) continue;
    if (!calm() || idle < 3000 || board::touched()) { if (xQueueReceive(box, &m, pdMS_TO_TICKS(lo<u32>(left, 50))) == pdTRUE) handle(m), have = false; }
    else if (locked) { panel::rest(); rested = shows; card::park(); beat = 0; if (board::nap(left, true) == board::KEYS_) lastTouch = hal_ms(); slept += hal_ms() - t; } // the minutes go by
    else { static u8 turn; if (!(++turn & 31)) vTaskDelay(1); /* the chip's own housekeeping has its turn too */ board::nap(lo<u32>(left, 20), false); slept += hal_ms() - t; board::look(true); if (board::touched()) lastTouch = hal_ms(); } // somebody reads: a short sleep, a look at the keys, a short sleep
  }
}
#endif
