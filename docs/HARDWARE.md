# The Xteink X3's hardware

Read on 30 December 2026 from the source of FreeInk SDK (MIT) and CrossPoint Reader (MIT for its own
code), and from the pull requests named below. **Nothing here was measured by us yet**, except what the owner's unit says about itself (whether it is locked, its table, its backup). "Measured" means measured by those projects on their X3.

| Part | What | Notes |
|---|---|---|
| Chip | ESP32-C3, RISC-V, one core, 160 MHz | 400 KB SRAM, no PSRAM, 16 MB flash, Wi-Fi 2.4 GHz, Bluetooth LE |
| Screen | 3.7", 528 × 792 upright (the panel is 792 × 528), about 259 ppi, E-Ink, no front light | one bit per pixel, four grays with a second pass |
| Panel chip | **two kinds:** UC8253 (first batches) and UC8279d (since about July 2026) | must be told apart at start (the third byte of command 0x70: 0x66 is the UC8279, 0xFF the UC8253); the wrong driver leaves the screen dead |
| Clock | DS3231 (I2C 0x68) | keeps the time while everything else sleeps |
| Fuel gauge | BQ27220 (I2C 0x55), 650 mAh | percent 0x2C, current 0x0C, voltage 0x08 |
| Motion | QMI8658 (I2C 0x6B, or 0x6A) | accelerometer and gyroscope; no interrupt line is known |
| NFC | present | CrossPoint has closed the request for it; how it is wired is not known yet |
| Card | microSD over SPI, 20 MHz | its power hangs on GPIO13, **the same wire that keeps the battery on**: see "One wire, two things" |
| Keys | Back, OK, Left, Right in the front below the screen; one on each side edge; Power | no touch, no sound, no vibration |
| Charging | magnetic pogo pins | |

## Pins

Screen: SCLK 8, MOSI 10, CS 21, DC 4, RST 5, BUSY 6 (16 MHz). Card: SCLK 8, MOSI 10, MISO 7, CS 12,
power 13. I2C: SDA 20, SCL 0 (400 kHz). Keys: two resistor ladders on GPIO1 and GPIO2, Power on GPIO3
(active low). GPIO20 is I2C here, so there is no pin that tells whether USB is in: the gauge's
current does.

| Key | Ladder | Reads about | Can wake the chip from sleep |
|---|---|---|---|
| Back | GPIO1 | 3512 | no |
| OK | GPIO1 | 2694 | no |
| Left | GPIO1 | 1493 | no |
| Right | GPIO1 | 5 (ground) | yes |
| Side, left edge | GPIO2 | 2242 | no |
| Side, right edge | GPIO2 | 5 (ground) | yes (measured, CrossPoint 2657) |
| Power | GPIO3 | – | yes |

The four front keys sit under x = 91, 207, 321 and 437 on the upright screen (from CrossPoint's
hints). The OS's key bar stands exactly there.

## Refreshing

| Mode | Waveform | Use |
|---|---|---|
| fast | differs from the last frame; only changed pixels move | everything, all the time |
| clean (half) | drives every pixel to its place, whatever was there | against ghosting |
| full | from white, with the flash | only when the panel's state is unknown (start, after gray) |

A window can be refreshed alone (commands 0x90 to 0x92). The controller forgets the last frame in its
own deep sleep: after that the old frame must be sent again before a fast refresh is right.

**What our driver does** (`port/x3/main/panel.cpp`, both kinds of chip, never seen right on glass). The commands and waveforms come from FreeInk SDK, which
read them out of the stock firmware. Compared with the owner's own backup: full, normal, clean and gray of the UC8253, and full, fast and gray of the
UC8279, stand in their stock firmware byte for byte. The *fast* one of the UC8253 does not; it is FreeInk's own. Two are ours and unproven: `HOLD`
(leaves every dot outside of the clock alone while a gray picture stands there) and `CLEAN79`.

**On the owner's X3, 31 December 2026:** command 0x70 answers `ff ff ff`: the UC8253. It said "busy" and "ready" when the voltage came on. The first version left a
mess and hung for good: it sent "data stop" (0x11) after every strip and switched the voltage on before a waveform was loaded; FreeInk SDK does neither. The second one runs:

**Learned from it on 31 December 2026, by asking and by reading its backup:**
- *On the I2C wires* answer 0x55, 0x68 and 0x6B and nothing else: there is no charger chip that takes orders, so the X3 can't stop charging at 80 %. Which charger it is could only be read off the chip, and the owner's X3 can't be opened.
- *The gauge* says 642 mAh by design, 100 % health, 0 cycles. So its count begins when it last lost its memory, not when the battery was made: NoirOS counts by itself, from its own first day. More than two rounds of questions a second would restart
  the gauge, so each value is asked for once in five seconds at most. The registers: 0x06 temperature, 0x08 voltage, 0x0C current now, 0x10 left, 0x12 full, 0x14 current on average, 0x16 until empty, 0x18 until charged, 0x2A cycles, 0x2C percent, 0x2E health, 0x3C design.
- *XTGE* is Xteink's encrypted wallpaper, made for one device (the words stand in the stock firmware). It is recognised and explained, not opened.
- *The first page and the last* go out as `R_FIRST`: as thorough as a full refresh, but without the passes that settle it, since the next picture follows at once. With the three steps of the start the page stands after 3.7 to 3.8 s (measured on the X3).
- *The main task has 8 KB of stack.* A page that put its 8 KB buffer there brought the X3 down (Settings, Memory card); the bootloader went back to the stock firmware by itself, as it should. Since then no function may take more than 1600 bytes (`-Werror=frame-larger-than=1600`).
- *Memory for Wi-Fi:* a sync with Remote testing on failed for want of 16 KB in one piece. The core's big buffers are shared since then (32.7 KB less in fixed places). Now, with Remote testing on: 74 to 78 KB free, 33 KB at the least while it fetched, the largest piece 36 to 49 KB.
- *The owner's card:* 1.2 MB a second read, 0.9 written, 4.4 ms to find a place, over the one-bit wires.
- *Cards:* how the card is asked who it is (CID, CSD) and how it is formatted was tried in the emulator only, with sizes up to 1 TB pretended.

| | measured on the X3 |
|---|---|
| start until the page stands | 3.0 s |
| voltage on / off | 127 ms / 52 ms |
| full, with the flash | 932 ms, then 458 and 381 ms to settle |
| fast | 310 ms; from a key over the cable until all is done 0.42 s for a small change, 0.65 s for a page |
| free memory with the system up, no radio | 106 KB, largest piece 88 KB |
| motion sensor | with our first settings it stood still at 580, 183, -4043: the last value the stock firmware had measured (there 4096 is 1 g) |
| Bluetooth on | takes 58 KB: 48 KB stay free |
| the Rii 518BT | found, paired without a code, comes back by itself within 15 s; tells 165 bytes about itself, 2 parts with keys. No letters came in the first version |
| the cable in while it sleeps | it woke (others' X3s froze) |
| the four front keys | 3580 the first, 2731 the second; the others not read yet |
| the stock firmware's clock | one hour ahead of UTC: it keeps local time, or summer time |
| listening over the cable | opening the line does not restart it (as `talk.py` does it) |

## Grays

**All of this was found by other people taking the X3's own firmware apart.** Ours to prove: a photo in four grays looks good on the owner's X3 (UC8253, 31 December 2026). Whether the clock can change beside grays is not proven yet.

- The glass can show four grays with waveforms loaded into the panel chip for that one picture. It takes about a second.
- How much light each of the four gives back, on a scale from black to white: about 0, 0.27, 0.69 and 1. They are not evenly
  spread. `hal_tones` hands the OS these numbers, and the OS spreads a picture by them. That is why pictures are smooth here and
  grainy where they are spread as if the steps were even.
- Eight or sixteen grays have been shown by some with more passes. The OS can take 4, 8 or 16; four is what is planned.
- Wrong timing gives stripes across the picture (the first link has photos and the cure).
- After a gray picture the next refresh must be a full one. The lock's clock over a gray picture counts on a window being refreshed
  alone while the grays beside it stay. **That is the first thing about pictures to try on the X3.** If it does not hold, the picture
  has to be drawn again with each minute, or the clock gets a white field of its own.

Read: <https://www.serpentine.com/posts/2026/x3-stripes/>, CrossPoint
[3469](https://github.com/crosspoint-reader/crosspoint-reader/pull/3469),
[4301](https://github.com/crosspoint-reader/crosspoint-reader/issues/4301),
[4362](https://github.com/crosspoint-reader/crosspoint-reader/pull/4362),
[4580](https://github.com/crosspoint-reader/crosspoint-reader/pull/4580),
<https://github.com/Free-Ink/freeink-sdk>, <https://github.com/dmellok/eink-screens>, <https://xteink-tools.com/faq/>.

## Memory (counted in the finished firmware and read while it ran in Espressif's emulator; what was measured on the real X3 says so)

| What | KB |
|---|---|
| Code that has to lie in memory | 45 |
| Everything with a fixed place: the OS 141 (51 of it the picture), Wi-Fi, Bluetooth and the rest 28 | 169 |
| Free when our program begins | 136 |
| of that at the peak for one encrypted page (four real ones tried) | up to 50 |
| for a plain page | up to 18 |
| Bluetooth itself, with a keyboard, on the real X3 | 58: 106 free without it, 48 with it |
| What stays taken after Wi-Fi was on once, on the real X3 | 10: 48 free before, 38 afterwards, both with Bluetooth on |
| Wi-Fi itself while it is on | about 45. **An estimate:** the emulator has no radio |

The firmware file has about 3180 KB; its place on the X3 has 7616, the last 64 of them for its settings.

Bluetooth's radio code runs from flash instead of memory (20 KB won). The price: Espressif warns that the radio may stumble while flash is being erased,
which happens only when a network or a keyboard is remembered. When a fetch would find too little room (`ROOM` in `net.cpp`, an estimate), the keyboard
steps back until the fetch is over.

## Found while the port was written

- **Light sleep lets go of every wire** unless told otherwise (ESP-IDF isolates the pins). For the panel's reset and the card's select line that would be
  a reset in the middle of a picture. `board::begin` keeps each wire as it is (`gpio_sleep_sel_dis`).
- **Cards of 64 GB and more come as exFAT, and those are not read:** ESP-IDF's card code knows FAT16 and FAT32 only. Such a card has to be formatted as
  FAT32 on a computer, which wipes it. Whether the owner's card is FAT32 is not known yet.
- **The motion sensor's directions** (`port/x3/main/tilt.h`), measured in the owner's hand on 31 December 2026: held upright its x reads -1 g, on its side with the top to the left its y reads -1 g, flat with the glass up its z
  reads -1 g. So its x is our up and down, its y our left and right, and all three count the other way.
- **A Bluetooth keyboard asks questions too.** NimBLE answers them only with its peripheral role and GATT server built in; without them it throws them away, and a keyboard that gets no answer for 30 s has to fall silent (Bluetooth
  Core, ATT transaction), while the link stays up. That is what the owner's Rii did about 27 s after connecting. **Mended, not yet seen on the X3.** `tools/port.js` now stops when ESP-IDF drops one of our switches in silence.
- **A pause is no fault of the network:** in the emulator a page came in fits and starts because its card needs half a second for 4 KB. The port gathers what is
  written and read into blocks of 4 KB, because a card takes nearly as long for 512 bytes.
- The owner's two start records (otadata) say 5 for app0 and 6 for app1, both "good". Ours gets number 7 with the state "new", so the bootloader
  itself goes back to app1 if our firmware doesn't say that it is well. **Rehearsed** in the emulator with the X3's own bootloader out of the backup
  (`python device/install.py rehearse`): it starts ours, goes back when ours is silent, and keeps ours when it said it is well.

## What the port has to do that the simulator does by itself

- `hal_fetch`: -1 for every answer but 200; follow redirects; stop above about 4 MB and after a minute; do not ask for compressed answers (the OS does
  not unpack them); check the certificate.
- `hal_rename`, `hal_remove`: FAT does not replace a file by renaming onto it, and the OS does not count on it.
- Names on a FAT card make no difference between large and small letters. The simulator's card does.
- `hal_tones`: the four numbers above, until they were measured on the real glass.

## Power (measured by CrossPoint, pull request 2525, with a PPK2 on an X3)

| State | Draw |
|---|---|
| Deep sleep | 12.8 µA |
| Idle on a page, polling keys at 10 MHz | 9.68 mA |
| The same with 50 ms slices of light sleep | 2.78 mA |
| One page turn with a fast refresh, everything in | 28.98 mC |
| Lock and wake from deep sleep (a whole cold start) | 0.099 mAh (356 mC) |

**One wire, two things.** GPIO13 feeds the card and holds the battery's switch. The Power key gives the chip power only while it is down; from then on GPIO13 has to be high. Pulled low on
battery, the whole X3 is off at once, without a word: the next start says "started because of 1" (the power came). On the cable nothing happens, because USB feeds the chip. CrossPoint's source calls it
the card's power in one place and the battery's switch in another (`HalPowerManager.cpp`), and pull request 1298 tells how the stock firmware switches off with it. We had read only the first: NoirOS 1.0.0
let the card rest on the lock and switched the X3 off, a minute or two after locking. Found by the owner on 31 December 2026. Since then `board::stayOn` makes it high before anything else,
and only `hal_off` makes it low; `tests/device.js` watches that. So the card keeps its power on the lock. What it takes there is not measured yet.

**What this means for a lock screen that ticks every minute.** Waking from deep sleep each minute costs a
cold start: 1440 × 0.099 mAh = 143 mAh a day, a battery gone in four to five days. Staying in *light*
sleep keeps the memory, so a minute costs about one page turn: 1440 × 28.98 mC = 11.6 mAh a day, plus
about 3 mAh for light sleep itself (130 µA in the chip's data sheet, not measured on an X3), without what the card takes while nobody talks to it. That
is about 14.7 mAh a day, or **roughly six weeks from 650 mAh, before Wi-Fi**. A calculation, not a
measurement. The OS is built for it: no restart between lock and use.

**Caution:** CrossPoint took its light sleep out again (pull request 3077) because units froze when USB was
plugged in. So: no light sleep while there is outside power, and this is the first thing to test on the X3.

## Before anything is flashed

- Some units are **USB-locked**. On those, flashing foreign firmware can end the device for good
  (CrossPoint's README: units from third-party shops such as AliExpress can be locked at the factory). Nobody writes down how to
  tell by the chip; `esptool get-security-info` and the eFuses say whether downloading, reading and foreign code are allowed.
- **The owner's unit is open.** Read from its chip on 30 December 2026 with `python tools/x3-check.py` (it only asks; it restarts the
  X3): security flags 0, encryption count 0, and every fuse for secure boot, encryption, download mode, USB and debugging at 0. It runs
  the stock firmware. CrossPoint's README says that USB flashing can be locked again, so ask again before the first write.
- Asleep, the X3 is gone from USB. Power brings it back; it stays only as long as it is awake.
- Issue 3145 is about new panels: an older firmware has no driver for them, and the screen stays dead though the chip lives.
- **The backup exists** (30 December 2026, with the owner's OK): the whole 16 MB read twice with esptool 5.7.0, both copies equal byte
  for byte. `device/backup/x3-stock-1.bin` and `-2.bin`, write-protected, fingerprint in `SHA256.txt` beside them
  (4920c667…5e716). One read takes 90 seconds. It holds the owner's settings and Wi-Fi password: never into git, never shared.
- The way back to exactly that state, only with the owner's OK:
  `sh device/esptool/run.sh --chip esp32c3 --port COM7 write-flash 0 device/backup/x3-stock-1.bin`. **Never tried yet.**
- **How the owner's unit divides its memory** (read from the backup, `python device/look.py`). It is not what CrossPoint's sources led us
  to expect (6.25 MB each, the second one at 0x650000). **0x650000 is no place of its own here:** it lies in the unused end of `app0`, nothing
  would start from it, and a firmware of more than 1.2 MB written there would run over `app1`, the one in use.
  Always read the table from the unit itself before a write.

| Name | At | Size | What lies there |
|---|---|---|---|
| nvs | 0x009000 | 20 KB | settings of the stock firmware |
| otadata | 0x00E000 | 8 KB | which of the two starts: on 30 December the second (counters 5 and 6) |
| app0 | 0x010000 | 7616 KB | a stock firmware of 6345 KB, not the one in use |
| app1 | 0x780000 | 7616 KB | the stock firmware in use, 6346 KB |
| spiffs | 0xEF0000 | 1024 KB | files of the stock firmware |
| coredump | 0xFF0000 | 64 KB | empty |

- So the first place for our OS is **app0** (0x010000). What it replaces there is the stock firmware's spare copy; the one in use stays in app1.
- The chip is an ESP32-C3 revision v0.4. The stock firmware is built on IDF 5.5.4 with NimBLE and names "UC8179/UC8279" for the screen;
  that does not say which panel this unit has (its answer does: the UC8253).
- A panel driver for the wrong chip looks like a brick. Both drivers go into the first build.

## Xteink's own pictures
XTG (one bit) and XTH (four grays): 22 bytes (`XTH` and a zero, width, height, two zeros, the length, eight bytes of a sum), then the dots. XTG: rows, 1 is white. XTH: two layers, one after the other; in each the columns from
right to left, eight dots of a column in a byte, the uppermost first. White 00, dark gray 01, light gray 10, black 11 (first layer, second layer): just the two layers our own `.x3g` has, only standing on their side.
Read in [a description of the formats](https://gist.github.com/CrazyCoder/b125f26d6987c0620058249f59f1327d) (its author says it is partly made by a machine) and, saying the same, in
[CrossPoint's source](https://github.com/crosspoint-reader/crosspoint-reader). Seen on the glass with one of the owner's own files on 31 December 2026: it looks good, they say.
