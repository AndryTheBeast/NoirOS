// What the X3 remembers without a card: the networks and the keyboards it knows. It lies in the last 64 KB of the place this firmware runs
// from, so nothing of the stock firmware's own settings is ever touched. Wi-Fi and Bluetooth keep theirs there too: they ask for "nvs", and this is it. Another
// version gets a copy of it into its own place before it starts (update.cpp)
#include "board.h"
#include <string.h>
#include "esp_flash.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "nvs.h"
#include "nvs_flash.h"
static nvs_handle_t h; static bool ok;
void store::begin() {
  static esp_partition_t p; const esp_partition_t* self = esp_ota_get_running_partition(); constexpr u32 SIZE = 64 * 1024; esp_app_desc_t d; (void)d; if (!self || self->size < 3 * 1024 * 1024) { printf("no place for settings\n"); return; }
  p = *self; p.type = ESP_PARTITION_TYPE_DATA; p.subtype = ESP_PARTITION_SUBTYPE_DATA_NVS; p.address = self->address + self->size - SIZE; p.size = SIZE; p.readonly = false; strcpy(p.label, "nvs");
  esp_err_t e = nvs_flash_init_partition_ptr(&p); if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) { if (esp_flash_erase_region(p.flash_chip, p.address, p.size) == ESP_OK) e = nvs_flash_init_partition_ptr(&p); } // what lay there was not ours
  ok = e == ESP_OK && nvs_open("x3", NVS_READWRITE, &h) == ESP_OK; printf("settings at 0x%x: %s\n", (unsigned)p.address, ok ? "good" : esp_err_to_name(e));
}
int store::get(const char* k, void* b, int n) { size_t got = (size_t)n; return ok && nvs_get_blob(h, k, b, &got) == ESP_OK ? (int)got : -1; }
void store::put(const char* k, const void* b, int n) { if (ok && nvs_set_blob(h, k, b, (size_t)n) == ESP_OK) nvs_commit(h); }
