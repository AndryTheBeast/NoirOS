// A keyboard over Bluetooth LE (the HID service, 0x1812), on NimBLE. Its memory is taken only while Bluetooth is on
#ifndef X3_EMULATOR
#include "board.h"
#include "hidmap.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
extern "C" void ble_store_config_init(void);
#undef min
#undef max
namespace {
struct Kb { ble_addr_t a; char name[34]; }; constexpr int KNOWN = 4; struct { u32 n; Kb k[KNOWN]; } mine; bool loaded; struct Near { Kb k; u32 at; } found[8]; int nFound; SemaphoreHandle_t lock;
bool want, resting, running; volatile bool synced, live, pairing, stopped; volatile int code = -1; volatile u16 conn = BLE_HS_CONN_HANDLE_NONE; Kb target; u8 own; volatile u32 lookedAt, since; HidMap map; KeysDown down;
struct Rep { u16 val, end, ccc, ref; u8 id, type; bool boot; } rep[10]; u16 modeAt, wakeAt; int strange; int nRep, at; u16 from, to, mapAt; u8 text[600]; int nText; enum { SVC, CHR, MAP, DSC, REF, SUB } stage; int nLast;
u32 ms() { return (u32)(esp_timer_get_time() / 1000); }
// What happened on the line lately, told only over the cable ("b"). What the keys said is kept only after somebody asked once: nobody's words lie about in the memory
struct Heard { u32 at; u16 a, b, c; i8 k; u8 kind, n, d[9]; } heard[48]; u32 nHeard; volatile bool keysToo;
void hear(char kind, int a = 0, int b = 0, int c = 0, int k = 0, const u8* d = nullptr, int n = 0) { Heard& h = heard[nHeard % COUNT(heard)]; h = {ms(), (u16)a, (u16)b, (u16)c, (i8)k, (u8)kind, (u8)n, {}}; if (d && keysToo) memcpy(h.d, d, (u32)lo(n, 9)); nHeard = nHeard + 1; }
struct Hold { Hold() { xSemaphoreTake(lock, portMAX_DELAY); } ~Hold() { xSemaphoreGive(lock); } };
bool same(const ble_addr_t& a, const ble_addr_t& b) { return a.type == b.type && !memcmp(a.val, b.val, 6); }
void load() { if (loaded) return; loaded = true; if (store::get("keybs", &mine, sizeof mine) != (int)sizeof mine || mine.n > KNOWN) memset(&mine, 0, sizeof mine); }
int known(const ble_addr_t& a) { for (int i = 0; i < (int)mine.n; i++) if (same(mine.k[i].a, a)) return i; return -1; }
void tell(int a) { post({Msg::EVENT, 0, 0, a << 8 | EV_BLE, 0}); }
int happened(ble_gap_event* e, void*);
void step();
int gotSvc(u16, const ble_gatt_error* e, const ble_gatt_svc* s, void*) { if (!e->status) { if (!from) from = s->start_handle, to = s->end_handle; } else if (e->status == BLE_HS_EDONE && from) stage = CHR, step(); else ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM); return 0; }
int gotChr(u16, const ble_gatt_error* e, const ble_gatt_chr* c, void*) {
  if (!e->status) { if (nLast >= 0) rep[nLast].end = (u16)(c->def_handle - 1); nLast = -1; const u16 u = ble_uuid_u16(&c->uuid.u); if (u == 0x2a4b) mapAt = c->val_handle; if (u == 0x2a4e) modeAt = c->val_handle; if (u == 0x2a4c) wakeAt = c->val_handle; if ((u == 0x2a4d || u == 0x2a22) && c->properties & BLE_GATT_CHR_PROP_NOTIFY && nRep < COUNT(rep)) { rep[nLast = nRep++] = {c->val_handle, to, 0, 0, 0, 1, u == 0x2a22}; } }
  else if (e->status == BLE_HS_EDONE) stage = mapAt ? MAP : DSC, at = 0, step(); return 0; }
int gotMap(u16, const ble_gatt_error* e, ble_gatt_attr* a, void*) { if (!e->status) { u16 n = 0; if (a->offset < sizeof text) ble_hs_mbuf_to_flat(a->om, text + a->offset, (u16)(sizeof text - a->offset), &n); nText = hi(nText, a->offset + n); } else { map.read(text, nText); printf("keyboard: %d bytes about itself, %d parts with keys\n", nText, map.n); stage = DSC; at = 0; step(); } return 0; }
int gotDsc(u16, const ble_gatt_error* e, u16, const ble_gatt_dsc* d, void*) { if (!e->status) { const u16 u = ble_uuid_u16(&d->uuid.u); if (u == 0x2902) rep[at].ccc = d->handle; if (u == 0x2908) rep[at].ref = d->handle; } else stage = rep[at].ref ? REF : SUB, step(); return 0; }
int gotRef(u16, const ble_gatt_error* e, ble_gatt_attr* a, void*) { u8 b[2]; u16 n = 0; if (!e->status && !ble_hs_mbuf_to_flat(a->om, b, 2, &n) && n == 2) rep[at].id = b[0], rep[at].type = b[1]; stage = SUB; step(); return 0; }
int wrote(u16, const ble_gatt_error* e, ble_gatt_attr*, void*) { if (e->status) printf("keyboard: message %d not ordered, %d\n", at, e->status); at++; stage = DSC; step(); return 0; }
void done() { hear('r', nRep, modeAt, wakeAt); live = true; down.clear(); strange = 0;
  for (int i = 0; i < nRep; i++) printf("keyboard: message %d at %u, order at %u, number %d, kind %d%s\n", i, rep[i].val, rep[i].ccc, rep[i].id, rep[i].type, rep[i].boot ? ", the plain form" : "");
  static const u8 ONE = 1; if (modeAt) ble_gattc_write_no_rsp_flat(conn, modeAt, &ONE, 1); if (wakeAt) ble_gattc_write_no_rsp_flat(conn, wakeAt, &ONE, 1); // "in your own form, please", and "I am awake": some send nothing before that
  { Hold h; load(); int i = known(target.a); Kb k = target; if (i < 0) i = mine.n < KNOWN ? (int)mine.n++ : KNOWN - 1; memmove(mine.k + 1, mine.k, (u32)i * sizeof(Kb)); mine.k[0] = k; for (int j = 0; j < nFound; j++) if (same(found[j].k.a, k.a)) { memmove(found + j, found + j + 1, (u32)(--nFound - j) * sizeof(Near)); j--; } } store::put("keybs", &mine, sizeof mine); const bool asked = pairing; pairing = false; code = -1; tell(asked ? 1 : 0); }
void step() { // one question after another, each answer asks the next
  int r = 0; switch (stage) {
    case SVC: { static const ble_uuid16_t HID = BLE_UUID16_INIT(0x1812); from = to = mapAt = modeAt = wakeAt = 0; nRep = nText = 0; nLast = -1; r = ble_gattc_disc_svc_by_uuid(conn, &HID.u, gotSvc, nullptr); break; }
    case CHR: r = ble_gattc_disc_all_chrs(conn, from, to, gotChr, nullptr); break; case MAP: r = ble_gattc_read_long(conn, mapAt, 0, gotMap, nullptr); break;
    case DSC: if (at >= nRep) { if (nRep) done(); else ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM); return; } if (rep[at].end <= rep[at].val) { at++; step(); return; } r = ble_gattc_disc_all_dscs(conn, rep[at].val, rep[at].end, gotDsc, nullptr); break;
    case REF: r = ble_gattc_read(conn, rep[at].ref, gotRef, nullptr); break;
    case SUB: { if (rep[at].type != 1 || !rep[at].ccc) { at++; stage = DSC; step(); return; } static const u8 ON[2] = {1, 0}; r = ble_gattc_write_flat(conn, rep[at].ccc, ON, 2, wrote, nullptr); break; } }
  if (r) { printf("keyboard: step %d, %d\n", stage, r); ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM); }
}
bool join(Kb k) { ble_gap_disc_cancel(); const Kb was = target; target = k; since = ms(); const int r = ble_gap_connect(own, &k.a, 10000, nullptr, happened, nullptr); if (r) target = was; /* another one is still being tried */ return r == 0; }
void failed() { const bool asked = pairing; pairing = false; code = -1; if (asked) tell(-1); }
int happened(ble_gap_event* e, void*) {
  switch (e->type) {
    case BLE_GAP_EVENT_CONN_UPDATE: { ble_gap_conn_desc d = {}; ble_gap_conn_find(e->conn_update.conn_handle, &d); hear('u', d.conn_itvl, d.conn_latency, d.supervision_timeout, e->conn_update.status); break; }
    case BLE_GAP_EVENT_CONN_UPDATE_REQ: case BLE_GAP_EVENT_L2CAP_UPDATE_REQ: { const auto* q = e->conn_update_req.peer_params; if (q) hear('q', q->itvl_max, q->latency, q->supervision_timeout, e->type); break; } // what the keyboard asks for, it gets
    case BLE_GAP_EVENT_MTU: hear('m', e->mtu.value); break;
    case BLE_GAP_EVENT_DISC: { ble_hs_adv_fields f; const bool ok = !ble_hs_adv_parse_fields(&f, e->disc.data, e->disc.length_data); Kb k = {}; k.a = e->disc.addr; bool is = false, go = false; if (ok) { for (int i = 0; i < f.num_uuids16; i++) is = is || ble_uuid_u16(&f.uuids16[i].u) == 0x1812; is = is || (f.appearance_is_present && f.appearance == 0x03c1); if (f.name) memcpy(k.name, f.name, (u32)lo<int>(f.name_len, 33)); }
      { Hold h; const int m = known(k.a); if (m >= 0) k = mine.k[m], go = conn == BLE_HS_CONN_HANDLE_NONE && !pairing; else { int i = 0; while (i < nFound && !same(found[i].k.a, k.a)) i++; if (i < nFound) { found[i].at = ms(); if (k.name[0]) memcpy(found[i].k.name, k.name, 34); } else if (is && nFound < COUNT(found)) { if (!k.name[0]) memcpy(k.name, "Keyboard", 9); found[nFound++] = {k, ms()}; } } } if (go) join(k); break; }
    case BLE_GAP_EVENT_CONNECT: hear('c', e->connect.status); if (e->connect.status) { failed(); break; } conn = e->connect.conn_handle; since = ms(); if (ble_gap_security_initiate(conn)) ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM); break;
    case BLE_GAP_EVENT_DISCONNECT: { hear('d', e->disconnect.reason); conn = BLE_HS_CONN_HANDLE_NONE; const bool had = live; live = false; down.clear(); if (pairing) failed(); else if (had) tell(0); break; }
    case BLE_GAP_EVENT_ENC_CHANGE: hear('e', e->enc_change.status); if (!e->enc_change.status) { code = -1; stage = SVC; step(); break; } printf("keyboard: no, %d\n", e->enc_change.status); if (pairing) { /* only by hand: a line that breaks at the wrong moment must not make it forget the keyboard */ ble_gap_conn_desc d; if (!ble_gap_conn_find(conn, &d)) ble_store_util_delete_peer(&d.peer_id_addr); } ble_gap_terminate(conn, BLE_ERR_AUTH_FAIL); break;
    case BLE_GAP_EVENT_REPEAT_PAIRING: { ble_gap_conn_desc d; if (!ble_gap_conn_find(e->repeat_pairing.conn_handle, &d)) ble_store_util_delete_peer(&d.peer_id_addr); return BLE_GAP_REPEAT_PAIRING_RETRY; }
    case BLE_GAP_EVENT_PASSKEY_ACTION: { ble_sm_io io = {}; io.action = e->passkey.params.action; if (io.action == BLE_SM_IOACT_DISP) { io.passkey = esp_random() % 1000000; if (!ble_sm_inject_io(conn, &io)) code = (int)io.passkey, tell(0); } else if (io.action == BLE_SM_IOACT_NUMCMP) { io.numcmp_accept = 1; ble_sm_inject_io(conn, &io); } break; }
    case BLE_GAP_EVENT_NOTIFY_RX: { u8 b[32]; u16 n = 0; if (ble_hs_mbuf_to_flat(e->notify_rx.om, b, sizeof b, &n) && !n) break; int c = -2, i = 0; u8 k[14], m = 0; while (i < nRep && rep[i].val != e->notify_rx.attr_handle) i++;
      if (i < nRep) { static const HidMap PLAIN = {}; c = (rep[i].boot ? PLAIN : map).keys(rep[i].id, b, n, k, sizeof k, &m); if (c >= 0) { Hold h; down.feed(ms(), k, c, m); } } hear('k', e->notify_rx.attr_handle, i < nRep ? rep[i].id : 99, m, c, b, n); if (c < 0 && strange++ < 12) printf("keyboard: %u bytes at %u say nothing about keys, %d\n", n, e->notify_rx.attr_handle, c); break; }
    default: break;
  } return 0;
}
void begin() { ble_hs_util_ensure_addr(0); if (!ble_hs_id_infer_auto(0, &own)) synced = true; } void host(void*) { nimble_port_run(); stopped = true; nimble_port_freertos_deinit(); }
void start() {
  if (running) return; load(); if (nimble_port_init() != ESP_OK) { printf("bluetooth: no room\n"); return; } synced = stopped = live = pairing = false; conn = BLE_HS_CONN_HANDLE_NONE; code = -1; nFound = 0;
  ble_hs_cfg.sync_cb = begin; ble_hs_cfg.reset_cb = [](int) { synced = false; }; ble_hs_cfg.store_status_cb = ble_store_util_status_rr; ble_hs_cfg.sm_io_cap = BLE_HS_IO_DISPLAY_ONLY; ble_hs_cfg.sm_bonding = 1; ble_hs_cfg.sm_mitm = 1; ble_hs_cfg.sm_sc = 1; ble_hs_cfg.sm_our_key_dist = ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID; ble_store_config_init(); running = true; nimble_port_freertos_init(host);
}
void stop() { if (!running) return; if (conn != BLE_HS_CONN_HANDLE_NONE) { ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM); for (int i = 0; i < 50 && conn != BLE_HS_CONN_HANDLE_NONE; i++) vTaskDelay(pdMS_TO_TICKS(10)); } ble_gap_disc_cancel(); if (!nimble_port_stop()) nimble_port_deinit(); running = synced = live = pairing = false; code = -1; }
void apply() { if (!lock) { lock = xSemaphoreCreateMutex(); down.typed = [](int u, int m, int again) { post({Msg::EVENT, 0, 0, (u | m << 8 | again << 16) << 8 | EV_TYPED, 0}); }; } if (want && !resting) start(); else stop(); }
}
bool ble::busy() { return running; } void ble::rest(bool on) { if (on == resting) return; resting = on; if (want) apply(); }
void ble::tick() {
  if (!running || !synced) return; { Hold h; down.tick(ms(), !waiting(Msg::EVENT, EV_TYPED)); for (int i = 0; i < nFound; i++) if (ms() - found[i].at > 20000 && !(pairing && same(found[i].k.a, target.a))) { memmove(found + i, found + i + 1, (u32)(--nFound - i) * sizeof(Near)); i--; } }
  if (conn != BLE_HS_CONN_HANDLE_NONE) { if (!live && ms() - since > 60000) ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM); return; } if (ble_gap_conn_active()) return; static bool fast; const bool page = lookedAt && ms() - lookedAt < 6000; if (ble_gap_disc_active()) { if (page == fast) return; ble_gap_disc_cancel(); } if (!page && !mine.n) return; // wide open while somebody looks for one, else a look now and then for those it knows
  ble_gap_disc_params p = {}; p.itvl = page ? 160 : 512; p.window = page ? 144 : 48; p.passive = page ? 0 : 1; fast = page; ble_gap_disc(own, BLE_HS_FOREVER, &p, happened, nullptr);
}
void ble::say() { // c connected, e encrypted, r ready, q the keyboard asks for other times, u it has them (in 1.25 ms, how often it may stay silent, in 10 ms), k a message, d gone
  ble_gap_conn_desc d = {}; i8 far = 0; const u16 on = conn; const bool there = on != BLE_HS_CONN_HANDLE_NONE && !ble_gap_conn_find(on, &d); if (there) ble_gap_conn_rssi(on, &far);
  printf("<heard now %u, %u in all, live %d, every %u, silent %u, gone after %u, strength %d, stack left %u, room for %d messages\n", (unsigned)ms(), (unsigned)nHeard, live, d.conn_itvl, d.conn_latency, d.supervision_timeout, far, (unsigned)(xTaskGetHandle("nimble_host") ? uxTaskGetStackHighWaterMark(xTaskGetHandle("nimble_host")) : 0), os_msys_num_free());
  for (u32 i = nHeard > COUNT(heard) ? nHeard - COUNT(heard) : 0; i < nHeard; i++) { const Heard& h = heard[i % COUNT(heard)]; printf("%u %u %c %u %u %u %d", (unsigned)i, (unsigned)h.at, h.kind, h.a, h.b, h.c, h.k); if (h.kind == 'k') { printf(" %u:", h.n); for (int j = 0; j < h.n && j < 9; j++) printf(" %02x", h.d[j]); } printf("\n"); }
  printf("heard>\n"); keysToo = true;
}
int hal_ble() { return !want ? 0 : live ? 2 : 1; } void hal_ble_set(int on) { want = on != 0; apply(); } int hal_ble_code() { return code; }
int hal_ble_scan() { if (!want) return 0; lookedAt = hi<u32>(1, ms()); Hold h; load(); return (int)mine.n + nFound; }
int hal_ble_found(int i, char* o, int max) { if (!want || i < 0) return -1; Hold h; load(); const bool k = i < (int)mine.n; if (!k && i - (int)mine.n >= nFound) return -1; const Kb& b = k ? mine.k[i] : found[i - (int)mine.n].k; int n = 0; while (n < max - 1 && b.name[n]) o[n] = b.name[n], n++; o[n] = 0; return (k ? 1 : 0) | (live && same(b.a, target.a) ? 2 : 0); }
int hal_ble_pair(int i) {
  if (i < 0) { pairing = false; code = -1; if (conn != BLE_HS_CONN_HANDLE_NONE) ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM); else ble_gap_conn_cancel(); return 0; } if (!synced) return -1; Kb k; { Hold h; if (i < (int)mine.n) k = mine.k[i]; else if (i - (int)mine.n < nFound) k = found[i - (int)mine.n].k; else return -1; }
  if (live && same(k.a, target.a)) { tell(1); return 0; } if (conn != BLE_HS_CONN_HANDLE_NONE) { ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM); for (int n = 0; n < 50 && conn != BLE_HS_CONN_HANDLE_NONE; n++) vTaskDelay(pdMS_TO_TICKS(10)); } if (ble_gap_conn_active()) { ble_gap_conn_cancel(); for (int n = 0; n < 50 && ble_gap_conn_active(); n++) vTaskDelay(pdMS_TO_TICKS(10)); vTaskDelay(pdMS_TO_TICKS(20)); } /* another one was being called */ pairing = true; if (!join(k)) { pairing = false; return -1; } return 0;
}
void hal_ble_forget(int i) { Kb k; { Hold h; if (i < 0 || i >= (int)mine.n) return; k = mine.k[i]; mine.n--; memmove(mine.k + i, mine.k + i + 1, (mine.n - (u32)i) * sizeof(Kb)); memset(mine.k + mine.n, 0, sizeof(Kb)); } store::put("keybs", &mine, sizeof mine); if (running) { if (conn != BLE_HS_CONN_HANDLE_NONE && same(k.a, target.a)) ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM); ble_store_util_delete_peer(&k.a); } }
#endif
