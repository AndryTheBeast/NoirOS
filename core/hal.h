// What the OS asks of the device. The simulator (sim/machine.js) and the X3 (port/x3) each answer all of it.
#pragma once
#include "base.h"
enum Refresh { R_FAST, R_CLEAN, R_FULL, R_FIRST = 4 }; // only what changed; every pixel, quietly; with the flash; the same, and the next two follow at once (the first page and the last)
enum Key { K_BACK, K_OK, K_LEFT, K_RIGHT, K_UP, K_DOWN, K_POWER };
enum Press { P_SHORT, P_LONG, P_REPEAT };            // Back, OK, Power: let go early, or held for half a second. Directions: at once, then again and again while held
enum HalEvent { EV_FETCHED, EV_CARD, EV_POWER, EV_NET, EV_SHOT, EV_TYPED, EV_BLE };   // EV_SHOT: Power and side Down together
enum Gauge { GA_TEMP, GA_LEFT, GA_FULL, GA_AVERAGE, GA_EMPTY, GA_CHARGED, GA_CYCLES, GA_HEALTH, GA_DESIGN, GA_COUNT }; constexpr int GA_NONE = -99999; // tenths of a degree; mAh now, when full; mA; minutes until empty, until full; charged so often; percent of what it was made for; that in mAh
enum CardFact { CA_MAKER, CA_YEAR, CA_MONTH, CA_MB, CA_SERIAL, CA_FAT, CA_CLUSTER, CA_KHZ, CA_COUNT }; // the maker's number; made in; how large it says it is; 16 or 32; bytes in one piece; how fast its wire runs
struct DirEnt { char name[256]; u32 size, time; u8 dir; };
extern "C" {
u32 hal_utc(); void hal_set_utc(u32 t);              // the clock chip, seconds since 1970
u32 hal_ms();
int hal_battery(); int hal_charging(); int hal_millivolts(); int hal_milliamps(); // percent, or -1 when it can't be read
int hal_gauge(int what);                             // what the battery's own gauge knows besides, GA_*; GA_NONE when it doesn't say
const u8* x3_row(int y);                             // the core's: one row of the glass, 66 bytes, whichever way the picture stands
int x3_cols(int x, u8* out);                         // the same by columns: eight from x, 99 bytes each from the top down; 0 when only x3_row can say it
void hal_present(int x, int y, int w, int h, int mode); // this window of the glass goes out, its rows from x3_row; x and w are multiples of 8
int hal_tones(u16* light);                           // the grays the glass can show: how many (4, 8 or 16), and how much light each gives back, from black 0 to white 65535
const u8* x3_gray(int plane, int y);                 // the core's: one row of the glass for a refresh in grays, one bit of each dot; 0 is white, all bits set is black
int hal_gray(int planes);                            // such a refresh, all of the glass; 0 when shown. Afterwards x3_row says what each dot counts as for the next quick one: a dot that doesn't change is left alone then, and keeps its gray
int hal_card();                                      // 1 when a card is in and reads
int hal_card_odd();                                  // 1 when one is in that can't be read, because it is not FAT16 or FAT32 (large ones come as exFAT)
u32 hal_space(int total);                            // in MB
int hal_card_fact(int what); int hal_card_name(char* name, int max); // what the card says of itself, CA_*; -1 when it doesn't. The name's length
int hal_card_format();                               // FAT32, and everything on it is gone. It takes up to a minute and nothing else goes on meanwhile; -1 when it couldn't be done
int hal_open(const char* path, int mode);            // 0 read, 1 write anew, 2 add at the end; a handle or -1
int hal_read(int h, void* b, int n); int hal_write(int h, const void* b, int n); int hal_seek(int h, u32 at); u32 hal_size(int h); int hal_close(int h);
int hal_stat(const char* path);                      // -1 nothing there, 0 a file, 1 a folder
int hal_remove(const char* path); int hal_rename(const char* a, const char* b); int hal_mkdir(const char* path);
int hal_dir(const char* path); int hal_next(int h, DirEnt* e); // 1 one more, 0 no more, -1 can't be read
int hal_net();                                       // 0 off, 1 on its way, 2 connected, 3 no network found
void hal_net_set(int on);
int hal_scan();                                      // how many networks are in reach, the strongest first
int hal_network(int i, char* name, int max);         // bars 0 to 3, +4 needs a password, +8 it is known; -1 nothing there
int hal_join(const char* name, const char* pass);    // 0 connected; "" takes the password that is known. They are kept in the chip, never on the card
void hal_forget(const char* name); int hal_joined(char* name, int max);
int hal_fetch(const char* url, const char* path);    // ends in x3_event(EV_FETCHED, size or -1)
int hal_fetch_on(const char* url, const char* path, u32 at, u32 most); // a piece of something large: so many bytes from at, added to the file, which is at long. The same end, with what came; what came before it broke off stays there
int hal_tilt(int axis);                              // thousandths of g; -9999 when there is no sensor. At rest the axis that points up reads +1000: 0 towards the right side key, 1 towards the top, 2 out of the glass
// a keyboard over Bluetooth LE. A key arrives as x3_event(EV_TYPED, usage | modifiers << 8 | again << 16), as the USB HID tables number them
int hal_ble(); void hal_ble_set(int on);             // 0 off, 1 on, 2 a keyboard is connected
int hal_ble_scan(); int hal_ble_found(int i, char* name, int max); // how many keyboards are in reach or known; +1 known, +2 connected; -1 nothing there
int hal_ble_pair(int i);                             // begins; -1 gives up what has begun; ends in x3_event(EV_BLE, 1 connected, -1 it said no). A keyboard that asks for a number: hal_ble_code() gives it
int hal_ble_code(); void hal_ble_forget(int i);
// Remote testing: the owner's own computer presses keys and sees the pages, over Wi-Fi. It has to have been on the cable once, for the key the two share
void hal_remote_set(u32 until); u32 hal_remote_till(); // until when, 0: off. It lies in the X3 itself and outlives a restart, not on the card: a card from somewhere else must not turn it on
int hal_remote();                                    // 0 off, 1 looks for a network, 2 waits for the computer, 3 the computer is there; -1 no computer was ever on the cable for this
int hal_remote_at(char* address, int max);           // its length, 0 while there is none
int hal_by_hand();                                   // 1 when the last key was pressed on the X3 or its keyboard, 0 when it came from a computer
int hal_waiting();                                   // 1 while more keys have come in, of its own or a keyboard's: only the page after the last one goes to the glass
// another version of this system (core/update.cpp). The flash has two places for one, and this one runs from one of them
int hal_signed(const char* path);                    // 1 when the first line of that file ends in the project's seal over all that follows it
int hal_sum(const char* path, u8* sum);              // its SHA-256, 32 bytes; -1 when it can't be read
int hal_place(const char* path, u32 at, u32 size, const u8* sum); // the next piece of it, from at, into the other place: how far that is now. The last one comes back only when all of it was read again and has that sum; -1 when not
int hal_other(char* version, int max);               // what the other place holds: 0 nothing that would start, 1 this system, and its version, 2 the maker's
int hal_go();                                        // starts from the other place, with all this one remembers. It only comes back, with -1, when that can't be done
u32 hal_dice();
void hal_off();                                      // deep sleep until Power
}
