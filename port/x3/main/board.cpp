#ifndef X3_EMULATOR
#include "board.h"
#include "tilt.h"
#include "panel.h"
#include "keys.h"
#include "sys.h"
#include <initializer_list>
#include <sys/time.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/spi_master.h"
#include "driver/usb_serial_jtag.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_heap_caps.h"
#include "esp_random.h"
#include "esp_rom_sys.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "hal/gpio_ll.h"
namespace {
constexpr gpio_num_t SCL = GPIO_NUM_0, FRONT = GPIO_NUM_1, SIDE = GPIO_NUM_2, POWER = GPIO_NUM_3, DC = GPIO_NUM_4, RST = GPIO_NUM_5, BUSY = GPIO_NUM_6, MISO = GPIO_NUM_7, SCLK = GPIO_NUM_8, MOSI = GPIO_NUM_10, CARD_CS = GPIO_NUM_12, ALIVE = GPIO_NUM_13, SDA = GPIO_NUM_20, CS = GPIO_NUM_21;
constexpr u64 bit(gpio_num_t p) { return 1ull << p; }
adc_oneshot_unit_handle_t adc; spi_device_handle_t glass; i2c_master_bus_handle_t wires; i2c_master_dev_handle_t rtc, gauge, motion; Keys keys; SemaphoreHandle_t keyLock;
void ms(int n) { vTaskDelay(pdMS_TO_TICKS(n)); }
u32 now_() { return (u32)(esp_timer_get_time() / 1000); }
bool get(i2c_master_dev_handle_t d, u8 reg, u8* b, int n) { for (int i = 0; i < 2; i++) if (d && i2c_master_transmit_receive(d, &reg, 1, b, (size_t)n, 50) == ESP_OK) return true; board::i2cFaults++; return false; }
bool put(i2c_master_dev_handle_t d, const u8* b, int n) { for (int i = 0; i < 2; i++) if (d && i2c_master_transmit(d, b, (size_t)n, 50) == ESP_OK) return true; board::i2cFaults++; return false; }
int adcRead(adc_channel_t c) { int v = 4095; return adc_oneshot_read(adc, c, &v) == ESP_OK ? v : 4095; }
}
int board::i2cFaults; volatile bool board::dozing; const char* volatile board::at = "the start"; unsigned board::movedAt, board::moved;
// ---------------------------------------------------------------- the glass
int board::panelKind() { // which chip drives it: the way the stock firmware asks. Without an answer, the older one
  gpio_config_t o = {}; o.pin_bit_mask = bit(CS) | bit(DC) | bit(RST) | bit(SCLK) | bit(MOSI) | bit(CARD_CS); o.mode = GPIO_MODE_OUTPUT; gpio_config(&o); gpio_config_t i = {}; i.pin_bit_mask = bit(BUSY); i.mode = GPIO_MODE_INPUT; gpio_config(&i);
  gpio_set_level(CS, 1); gpio_set_level(CARD_CS, 1); gpio_set_level(SCLK, 0); epd_reset(); for (int k = 0; k < 300 && !gpio_get_level(BUSY); k++) ms(1);
  u8 got[3] = {}; const auto tick = [] { esp_rom_delay_us(2); }; gpio_set_level(DC, 0); gpio_set_level(CS, 0); tick(); for (int b = 7; b >= 0; b--) { gpio_set_level(MOSI, 0x70 >> b & 1); tick(); gpio_set_level(SCLK, 1); tick(); gpio_set_level(SCLK, 0); }
  gpio_set_level(DC, 1); gpio_set_direction(MOSI, GPIO_MODE_INPUT); gpio_set_pull_mode(MOSI, GPIO_PULLUP_ONLY); tick(); for (u8& v : got) for (int b = 0; b < 8; b++) { gpio_set_level(SCLK, 1); tick(); v = (u8)(v << 1 | gpio_get_level(MOSI)); gpio_set_level(SCLK, 0); tick(); }
  gpio_set_level(CS, 1); gpio_set_pull_mode(MOSI, GPIO_FLOATING); gpio_set_direction(MOSI, GPIO_MODE_OUTPUT); printf("panel says %02x %02x %02x\n", got[0], got[1], got[2]); return got[2] == 0x66 ? panel::UC8279 : panel::UC8253;
}
static void out(const u8* d, int n, int dc) { gpio_set_level(DC, (u32)dc); spi_transaction_t t = {}; t.length = (size_t)n * 8; if (n <= 4) t.flags = SPI_TRANS_USE_TXDATA, memcpy(t.tx_data, d, (size_t)n); else t.tx_buffer = d; if (spi_device_polling_transmit(glass, &t) != ESP_OK) panel::faults++; }
extern "C" {
void epd_send(int c, const u8* d, int n) { // the select line stays down from a command to the end of its data, as others do it. Meanwhile the bus is ours alone: the card hangs on it too
  const u8 b = (u8)c; spi_device_acquire_bus(glass, portMAX_DELAY); gpio_set_level(CS, 0); out(&b, 1, 0); if (n) out(d, n, 1); gpio_set_level(CS, 1); spi_device_release_bus(glass); }
void epd_reset() { gpio_set_level(RST, 1); ms(10); gpio_set_level(RST, 0); ms(50); gpio_set_level(RST, 1); ms(50); }
void epd_pause(int n) { ms(n); }
static int waitFor(int begin, int most, u32* first) { // BUSY is low while it works
  const u32 t = now_(); while (gpio_get_level(BUSY)) { const u32 d = now_() - t; if (d > (u32)begin) return 1; if (d < 3) esp_rom_delay_us(20); else ms(1); } *first = now_() - t;
  while (!gpio_get_level(BUSY)) { const u32 d = now_() - t; if (d > (u32)(begin + most)) return 2; if (board::dozing && !net::busy() && d + 20 < (u32)most) board::nap((u32)most - d, false); else ms(1); } return 0;
}
int epd_wait(int begin, int most) { static int told; board::at = "the screen"; u32 first = 0; const u32 t = now_(); const int r = waitFor(begin, most, &first); if (most > 10000) board::movedAt = t, board::moved = now_() - t; board::at = "the system"; if (r || told < 8) told++, printf("screen: %s, busy after %u ms, done after %u ms\n", r == 1 ? "NEVER BUSY" : r ? "NOT DONE" : "good", (unsigned)first, (unsigned)(now_() - t)); return r; }
u8* epd_room(int* bytes) { for (int n = 264 * 99; n >= 64 * 99; n /= 2) if (heap_caps_get_free_size(MALLOC_CAP_DMA) > (size_t)n + 24000) if (u8* p = (u8*)heap_caps_malloc((size_t)n, MALLOC_CAP_DMA)) { *bytes = n; return p; } return nullptr; }
void epd_room_back(u8* p) { heap_caps_free(p); }
}
// ---------------------------------------------------------------- the battery
void board::stayOn() { // GPIO13 is the card's power and, on the same wire, what keeps the battery on: the Power key gives power only while it is down. Low on battery, and the X3 is off at once; on the cable nobody notices
  gpio_set_level(ALIVE, 1); gpio_config_t o = {}; o.pin_bit_mask = bit(ALIVE); o.mode = GPIO_MODE_OUTPUT; gpio_config(&o); gpio_hold_dis(ALIVE); gpio_deep_sleep_hold_dis();
}
// ---------------------------------------------------------------- all of it
void board::begin() {
  spi_bus_config_t b = {}; b.mosi_io_num = MOSI; b.miso_io_num = MISO; b.sclk_io_num = SCLK; b.quadwp_io_num = b.quadhd_io_num = -1; b.max_transfer_sz = 264 * 99; ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &b, SPI_DMA_CH_AUTO));
  spi_device_interface_config_t d = {}; d.clock_speed_hz = 16000000; d.spics_io_num = -1; d.queue_size = 1; ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &d, &glass));
  i2c_master_bus_config_t w = {}; w.i2c_port = I2C_NUM_0; w.sda_io_num = SDA; w.scl_io_num = SCL; w.clk_source = I2C_CLK_SRC_DEFAULT; w.glitch_ignore_cnt = 7; w.flags.enable_internal_pullup = true; ESP_ERROR_CHECK(i2c_new_master_bus(&w, &wires)); const i2c_master_bus_handle_t bus = wires;
  const auto at = [&](int addr) { i2c_master_dev_handle_t h = nullptr; if (i2c_master_probe(bus, (u16)addr, 50) != ESP_OK) return h; i2c_device_config_t c = {}; c.dev_addr_length = I2C_ADDR_BIT_LEN_7; c.device_address = (u16)addr; c.scl_speed_hz = 400000; i2c_master_bus_add_device(bus, &c, &h); return h; };
  rtc = at(0x68); gauge = at(0x55); motion = at(0x6b); if (!motion) motion = at(0x6a); printf("clock %d, gauge %d, motion %d\n", rtc != nullptr, gauge != nullptr, motion != nullptr);
  adc_oneshot_unit_init_cfg_t u = {}; u.unit_id = ADC_UNIT_1; ESP_ERROR_CHECK(adc_oneshot_new_unit(&u, &adc)); adc_oneshot_chan_cfg_t c = {}; c.atten = ADC_ATTEN_DB_12; c.bitwidth = ADC_BITWIDTH_12; adc_oneshot_config_channel(adc, ADC_CHANNEL_1, &c); adc_oneshot_config_channel(adc, ADC_CHANNEL_2, &c);
  gpio_config_t p = {}; p.pin_bit_mask = bit(POWER); p.mode = GPIO_MODE_INPUT; p.pull_up_en = GPIO_PULLUP_ENABLE; gpio_config(&p);
  for (gpio_num_t g : {SCL, FRONT, SIDE, POWER, DC, RST, BUSY, MISO, SCLK, MOSI, CARD_CS, ALIVE, SDA, CS}) gpio_sleep_sel_dis(g); // in light sleep the chip would let go of every wire: the X3 would lose its battery, and the panel's reset would float
  keyLock = xSemaphoreCreateMutex(); keys.key = [](int k, int p) { post({Msg::KEY, (u8)k, (u8)p, 0, 0}); }; keys.shot = [] { post({Msg::EVENT, 0, 0, EV_SHOT, 0}); };
}
// ---------------------------------------------------------------- keys
int board::rawFront() { return adcRead(ADC_CHANNEL_1); } int board::rawSide() { return adcRead(ADC_CHANNEL_2); } bool board::rawPower() { return !gpio_get_level(POWER); }
void board::look(bool idle) { if (xSemaphoreTake(keyLock, 0) != pdTRUE) return; keys.feed(now_(), rawFront(), rawSide(), rawPower(), idle); xSemaphoreGive(keyLock); }
bool board::touched() { return keys.down(); }
// ---------------------------------------------------------------- sleep
static u32 powerAt; static bool powered; static int percent = -1, volts = -1, amps; // what the gauge said last
static void askGauge(u32 old) { if (powerAt && now_() - powerAt < old) return; powerAt = hi<u32>(1, now_()); u8 b[2]; const auto two = [&](u8 r, int* v) { if (!get(gauge, r, b, 2)) return false; *v = b[0] | b[1] << 8; return true; }; int v; percent = two(0x2c, &v) && v <= 100 ? v : -1; volts = two(0x08, &v) ? v : -1; amps = two(0x0c, &v) ? (i16)v : 0; powered = amps > 5; }
bool board::outside() { askGauge(2000); return powered || usb_serial_jtag_is_connected(); }
int hal_battery() { askGauge(20000); return percent; } int hal_millivolts() { askGauge(5000); return volts; } int hal_milliamps() { askGauge(5000); return amps; } int hal_charging() { return board::outside(); }
int hal_gauge(int what) { // each value is asked for at most every five seconds: more than two rounds a second would restart the gauge
  static const u8 REG[GA_COUNT] = {0x06, 0x10, 0x12, 0x14, 0x16, 0x18, 0x2a, 0x2e, 0x3c}; static u32 at[GA_COUNT]; static int kept[GA_COUNT]; if (what < 0 || what >= GA_COUNT || !gauge) return GA_NONE; if (at[what] && now_() - at[what] < 5000) return kept[what];
  at[what] = hi<u32>(1, now_()); u8 b[2]; if (!get(gauge, REG[what], b, 2)) return kept[what] = GA_NONE; const int v = b[0] | b[1] << 8; return kept[what] = what == GA_TEMP ? v - 2731 : what == GA_AVERAGE ? (i16)v : what == GA_EMPTY || what == GA_CHARGED ? v == 0xffff ? GA_NONE : v : what == GA_HEALTH ? v & 0xff : v;
}
void board::sayGauge() { printf("{\"gauge\":{"); u8 b[2]; for (int r = 0; r < 0x40; r += 2) { if (r) printf(","); if (get(gauge, (u8)r, b, 2)) printf("\"%02x\":%d", r, b[0] | b[1] << 8); else printf("\"%02x\":-1", r); ms(3); } printf("}}\n"); }
void board::sayWires() { printf("{\"wires\":["); bool any = false; for (int a = 8; a < 0x78; a++) if (i2c_master_probe(wires, (u16)a, 20) == ESP_OK) printf("%s%d", any ? "," : "", a), any = true; printf("]}\n"); }
static void sensor(bool on);
board::Woke board::nap(u32 n, bool deep) { // the keys that lie on ground when pressed wake it: Power, Right and the lower side key
  if (deep) sensor(false); const gpio_num_t K[3] = {POWER, FRONT, SIDE}; if (dozing && !deep) gpio_wakeup_enable(BUSY, GPIO_INTR_HIGH_LEVEL); else { for (gpio_num_t g : K) { gpio_ll_input_enable(&GPIO, g); if (!gpio_get_level(g)) { for (gpio_num_t q : {FRONT, SIDE}) gpio_ll_input_disable(&GPIO, q); return KEYS_; } } for (gpio_num_t g : K) gpio_wakeup_enable(g, GPIO_INTR_LOW_LEVEL); }
  esp_sleep_enable_gpio_wakeup(); esp_sleep_enable_timer_wakeup((u64)n * 1000); esp_light_sleep_start(); const bool pin = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_GPIO; esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
  if (dozing && !deep) { gpio_wakeup_disable(BUSY); return PANEL; } for (gpio_num_t g : K) gpio_wakeup_disable(g); for (gpio_num_t g : {FRONT, SIDE}) gpio_ll_input_disable(&GPIO, g); if (deep) board::clock(); return pin ? KEYS_ : TIME;
}
void goesOff(); // main.cpp
void hal_off() { // until Power. The glass keeps the last picture by itself
  goesOff(); panel::off(); net::quiet(4000); card::park(); sensor(false); while (board::rawPower()) ms(20); ms(50); gpio_set_level(CARD_CS, 0); /* no line may feed the card from behind */ gpio_set_level(ALIVE, 0); /* on battery everything ends here, and Power is a cold start. On the cable it goes on to sleep */ gpio_hold_en(ALIVE); gpio_deep_sleep_hold_en(); esp_deep_sleep_enable_gpio_wakeup(bit(POWER), ESP_GPIO_WAKEUP_GPIO_LOW); esp_deep_sleep_start();
}
// ---------------------------------------------------------------- the time: the chip's own count, held to the clock chip's seconds
static i64 ahead = 1798588800ll * 1000000; static u32 told; static bool lost; static portMUX_TYPE timeLock = portMUX_INITIALIZER_UNLOCKED; // utc in microseconds, less the count since the start. Until a clock says better: the day this was written
static i64 micros() { portENTER_CRITICAL(&timeLock); const i64 v = ahead; portEXIT_CRITICAL(&timeLock); return v + esp_timer_get_time(); }
static void setAhead(i64 v) { portENTER_CRITICAL(&timeLock); ahead = v; portEXIT_CRITICAL(&timeLock); }
static void tellFiles() { const Clock c = now(); timeval t = {}; t.tv_sec = (time_t)c.local; settimeofday(&t, nullptr); } // a card carries local time, as computers write it
u32 hal_utc() { const u32 v = (u32)(micros() / 1000000); if (told > v && told - v < 3) return told; return told = v; } // never back by a second or two: a minute would come twice
static int bcd(u8 v) { return (v >> 4) * 10 + (v & 15); } static u8 dec(int v) { return (u8)(v / 10 << 4 | v % 10); }
void board::clock() {
  u8 b[7], s = 0x80; if (!get(rtc, 0, b, 7) || !get(rtc, 0x0f, &s, 1)) { lost = true; return; } lost = s >> 7; const int d = daysOf(2000 + bcd(b[6]), bcd(b[5] & 0x1f), bcd(b[4] & 0x3f)) - daysOf(1970, 1, 1); const u32 t = (u32)d * 86400 + (u32)(bcd(b[2] & 0x3f) * 3600 + bcd(b[1] & 0x7f) * 60 + bcd(b[0] & 0x7f)); if (t < 1767225600) { lost = true; return; } // before 2026: it was never set
  const u32 have = (u32)(micros() / 1000000); if (t > have) setAhead((i64)t * 1000000 - esp_timer_get_time()); else if (t < have) setAhead((i64)t * 1000000 + 999999 - esp_timer_get_time()); if (t + 5 < told) told = t; tellFiles();
}
void board::setClock(u32 t) {
  setAhead((i64)t * 1000000 - esp_timer_get_time()); told = t; const Date d = dateOf((int)(t / 86400) + daysOf(1970, 1, 1)); const int s = (int)(t % 86400), w = (int)((t / 86400 + 4) % 7) + 1;
  const u8 b[8] = {0, dec(s % 60), dec(s / 60 % 60), dec(s / 3600), (u8)w, dec(d.d), dec(d.m), dec(d.y % 100)}; put(rtc, b, 8); u8 st[2] = {0x0f, 0}; if (get(rtc, 0x0f, st + 1, 1)) st[1] &= 0x7f, put(rtc, st, 2); lost = false; tellFiles();
}
bool board::clockWasLost() { return lost; } void hal_set_utc(u32 t) { board::setClock(t); }
u32 hal_ms() { return now_(); } u32 hal_dice() { return esp_random(); }
// ---------------------------------------------------------------- how it is held
static bool sensing; static u32 tiltAt; static i16 raw[3];
static u8 reg(u8 r) { u8 v = 0xee; get(motion, r, &v, 1); return v; } static void setReg(u8 r, u8 v) { const u8 b[2] = {r, v}; put(motion, b, 2); }
static void sensor(bool on) { // the stock firmware leaves it in a state of its own, in which it takes the settings and measures nothing: so once a full reset, and it is set up only while it is off
  if (on == sensing || !motion) return; sensing = on; static bool known; if (!known) { known = true; setReg(0x60, 0xb0); ms(20); }
  setReg(0x08, 0); if (!on) { setReg(0x02, 0x41); return; } setReg(0x02, 0x40); ms(2); setReg(0x03, 0x06); setReg(0x08, 1); u8 s = 0; for (int i = 0; i < 30 && !(s & 1); i++) ms(3), s = reg(0x2e);
}
void board::sayMotion() { printf("motion sensor: who %02x, rev %02x, ctrl1 %02x ctrl2 %02x ctrl7 %02x, status %02x %02x, reset %02x\n", reg(0), reg(1), reg(2), reg(3), reg(8), reg(0x2d), reg(0x2e), reg(0x4d)); }
void board::rawTilt(int* o) { hal_tilt(0); for (int i = 0; i < 3; i++) o[i] = raw[i]; }
int hal_tilt(int a) { if (!motion || a < 0 || a > 2) return -9999; sensor(true); if (!tiltAt || now_() - tiltAt > 25) { u8 b[6]; if (!get(motion, 0x35, b, 6)) return -9999; for (int i = 0; i < 3; i++) raw[i] = (i16)(b[2 * i] | b[2 * i + 1] << 8); tiltAt = hi<u32>(1, now_()); } return tilted(raw, a); }
#endif
