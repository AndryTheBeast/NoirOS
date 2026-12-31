# How it is built

```
sim/  the simulator (JavaScript)      port/x3  the real X3 (C++, ESP-IDF)
          \                                /
           core/hal.h: 42 functions, all the OS asks of the device
                              |
                   core/: the whole OS, C++20
```
The same code draws the same pixels in both. The core has no idea where it runs.

## The core
| File | What it does |
|---|---|
| `base.h` | short strings, UTF-8, dates, small helpers |
| `hal.h` | what the device must be able to do. **The port to the X3 is this file, answered** |
| `gfx.cpp`, `gen/` | the picture (one bit a pixel), letters, icons, the three ways to hold it |
| `ui.cpp` | the parts of every screen: page, list, menu, keyboard, key strip |
| `sys.cpp` | settings, cities and summer time, files (written beside, then swapped) |
| `data.cpp` | weather, calendar, to-do, news, the fetch |
| `article.cpp` | the article out of a web page |
| `decode.cpp`, `picture.cpp` | JPG, PNG, GIF, BMP, XTH, XTG; into the glass's grays. An XTH as large as the glass goes over dot for dot |
| `power.cpp` | what the gauge says, kept over time: what went out and who took it, how long it lasts, when to warn, the measuring of what the battery holds |
| `start.cpp`, `welcome.cpp` | the start, power off and the last picture, the page of an empty battery; the first setup |
| `update.cpp` | newer versions: the sealed list, fetching piece by piece, checking, putting it into the other place, the way back |
| `pet.cpp`, `petdraw.cpp` | the Companion: how it lives (needs, moods, growing, the shop), and how it is drawn |
| `shell.cpp` | which page is open, the lock, timers, reminders, what goes to the glass |
| `home.cpp`, `widgets.cpp`, `lock.cpp`, `reader.cpp`, `hid.cpp`, `qr.cpp` | Home; the 19 widgets; the lock's faces; long texts; a keyboard's keys; codes |
| `apps/` | the apps: `games.cpp` leads to 2048, Mines and the four others (`sudoku`, `nonograms` with Sokoban, `reversi`, `maze`); `companion.cpp` with `petgames.cpp`; `battery.cpp`, `card.cpp` and `update.cpp` are pages of Settings; `search.cpp` |
| `gen/` | made by tools: fonts and icons (`bake.js`), puzzles (`puzzles.js`), the Companion's pictures (`pets.py`), the open half of the update key |
| `probe.cpp` | only for the tests: says where everything was drawn |

## Memory
No heap. Everything has its place from the start: 141 KB in all, 51 of it the picture. One app at a time lives in an arena of
20 KB that is wiped when it opens, so an app cannot leak. The X3's chip has 400 KB; Wi-Fi, Bluetooth and the system take their
share of the rest (`HARDWARE.md` has what was measured; when the room is short, Bluetooth steps back while Wi-Fi fetches). `tools/build.js --riscv` refuses more than 148 KB, `tools/port.js` a firmware that leaves less than 132 KB at its start.
**Two rooms are shared.** `Lent<T>` borrows 3.8 KB for the length of a block (reading or writing a settings file, one line of a diary); two borrowers at once stop the program, so a test finds it. `bigRoom` (14.5 KB) is the picture maker's, the story list's of a sync, or a whole article's page; when a picture is made in the middle of a sync, the list waits on the card (`news::aside()`, `back()`).
Flash: 1892 KB for the core, of the 7.4 MB an app may take on the owner's X3. The largest single stack frame is 1264 bytes. The X3's main task has 8 KB of stack for everything: the port's build refuses a function with more than 1600,
large things are `static`, and a struct is emptied with `blank(x)`, never with `x = X()`, which would build it on the stack first.

## The port to the X3
`port/x3/main`, built by `node tools/port.js`. ESP-IDF 5.5.7 and its compiler lie in the folder `esp` in the owner's home folder, outside of the
project because they can't stand a space in a path; the source is copied to `esp/x3` before each build.

| File | What it does |
|---|---|
| `main.cpp` | the loop: one queue for everything that happens, one task for the OS, and the rules for sleep. The way back to the stock firmware |
| `board.cpp` | wires, clock chip, gauge, motion sensor, light and deep sleep |
| `panel.cpp` | the glass: both kinds of panel chip, quick, clean, full and gray refreshes |
| `keys.cpp` | voltages to keys |
| `trial.h` | when a new version may stay |
| `update.cpp` | the other place in the flash: writing it, checking it once more, starting from it |
| `fetch.cpp` | one page into one file, and the time from the network. A page may take a minute: a server that sends a byte now and then is never silent, so a timer cuts that line |
| `card.cpp` | the card (FAT, long names). On the lock it is let go of, but keeps its power: the same wire keeps the battery on (`board::stayOn`, `HARDWARE.md`) |
| `net.cpp`, `ble.cpp`, `hidmap.cpp` | Wi-Fi and fetching; the keyboard over Bluetooth; what its messages mean |
| `air.cpp` | Remote testing: the same questions as over the cable, over Wi-Fi |
| `tilt.h` | which way round the motion sensor sits |
| `store.cpp` | networks and keyboards it knows, in the last 64 KB of `app0`. The stock firmware's own settings are never touched |
| `emulator.cpp` | the same core in Espressif's emulator, without the X3's hardware |

**Sleep.** While somebody presses keys it is awake. Three seconds later it naps for 20 ms at a time and looks at the keys in between. On
the lock it sleeps until the next minute; only Power, Right and the lower side key can wake it, the others hang on voltages the
sleeping chip can't tell apart. With power from outside it never sleeps (others saw it freeze), nor with Wi-Fi or Bluetooth on, nor in the first
minute after a start. Whether it may sleep is asked again after each tick: the tick itself may have turned Wi-Fi on.

**Who gives way.** The page and the fetching are two tasks, and both use the card and the radio. Before the card is taken away (off, formatting) `net::quiet(ms)` asks the fetching to stop and waits until it has; `net::loud()` lets it go on. Somebody who
chooses a network goes before a connection that is only being tried: that one is cut off (`fetch::cut()`). A file that could not be closed makes the card *stale* (`card::stale`): it is mounted anew before the next use, for the driver would keep that file locked.
An unpaired computer may hold the line of Remote testing for half a second, then the next caller gets it. A keyboard is forgotten after a broken line only while one is being paired.

**The way back.** A new firmware counts as good only after somebody pressed five keys by hand (a computer's keys don't count) and it ran for 20 seconds. Restarted before that, or after
three crashes in a row, or with Back held at the start, the X3 goes back to the other system in its memory. A hang counts as a crash: after two minutes without a sign of life the chip starts anew.
While it is new it also goes back when the screen did not get done with the first page (`rehearse-screen.py` shows both ways).

**The cable.** `python device/talk.py info | page FILE.bmp | keys "down ok"` asks a running X3 how it is, reads its page dot by dot, and presses keys.
`listen` hears what it says by itself: how long the screen was busy, and every three seconds what the loop waits for if it waits. `motion` and `heard`
ask the motion sensor and the Bluetooth line, `log` gives the last 1500 signs of what it printed.

**Remote testing.** The same questions over Wi-Fi, after KindleOS's: `device/talk.py` and what is built on it take that way by themselves while it is on.
- *Who:* the owner turns it on for 4, 8 or 12 hours, by hand. The core asks `hal_by_hand()` before it opens the hours and again before it takes one; a key pressed by a computer, over cable or air, never counts. It ends
  by the clock of the day and by the hours that went by, whichever comes first, so setting the clock back makes it no longer (`namespace remote` in `shell.cpp`). Its end lies in the X3 itself and outlives a restart, never more than 12 hours ahead; a card can't turn it on.
- *How:* the X3 listens on TCP port 3113, for one caller at a time; the computer calls, so Windows needs no permission for its firewall. Both prove a key of 32 bytes that went over the cable once (`air.py pair`; on the X3
  in its settings, on the computer in `device/private`, never in git). Both throw dice for each call; what is said is unreadable to others and sealed, both with HMAC-SHA256, so nothing can be changed, sent again, or taken
  from one call into another. A wrong seal or length ends the call, three seconds without a proof too, a minute of silence too. Where the X3 is, it tells by UDP, and only to who has the key.
- *Where:* in the loop, between two pages, without a task of its own. A command's `stdout` is the call for as long as it runs, so cable and air use the same code. After a pressed key the next question waits until that page is drawn.
- *Not offered:* reading files, writing firmware, turning it on. `talk.py rest 60` lets Wi-Fi go for a minute, so that Bluetooth has the memory and can be watched afterwards.
- *Tested* by `node tests/remote.js`: `air.cpp` in the emulator, `air.py` itself as the good computer, and callers nobody wants. The switch itself in `tests/turn.js`.

## Updates
The X3 has two places for a system, and a new version always goes into the one that is not running. `versions.txt` lies on the project's page: one line for each version (number, day, size, sum, file, the kind of data it reads) with what
is new under it, and on top a seal (ECDSA over P-256). `core/update.cpp` believes no list without the right seal, never lets a bad list take the place of a good one, and fetches in pieces to `/x3os/update`, so a broken line goes on where it
stopped. The sum is checked on the card, and once more in the flash. Then the *Way back* above decides. The secret half of the key lies in `device/private` and nowhere else: `tools/release.js key` makes the pair once, `make` puts a release together, `check`
looks at it as an X3 would. The open half stands in `core/gen/key.h`; the secret one is in no repository.

**The installer page** (`site/`, put together by `tools/site.js`) talks to the X3 over the browser's serial port: `chip.js` speaks the loader's language, `install.js` knows what must not happen (a locked unit, a table it doesn't know, no backup),
`page.js` is what one sees. It reads all 16 MB, lets the chip count them itself, and only then writes. `tests/installer.js` tries it against the emulator's loader.

## Time
The OS sleeps until something is due. `x3_next()` says how long, `x3_tick()` is called then, `x3_key()` and `x3_event()` in between.
On the lock that is once a minute. A page that wants to be drawn again by itself says so while it is drawn (`os::wakeIn`).

## What lies on the card
Everything is plain text and can be changed on a computer. A line the OS doesn't understand stays as it is.

| File | A line |
|---|---|
| `/x3os/settings.txt` | `key=value` |
| `/x3os/calendar.txt` | `2026-12-30 20:00-22:00 What \| Where`, `every mon 09:30 What`, `yearly 05-14 What` |
| `/x3os/todo.txt` | `- [ ] ! What @2026-12-31 every month, the 31` (one `!` or two: important; `every day`, `week`, `2 weeks`, `month`, `year`; the day behind it only when the month is too short for it) |
| `/x3os/feeds.txt` | `Name \| address` |
| `/x3os/habits.txt` | `Name: 2026-12-30 2026-12-29 …` |
| `/x3os/wallet.txt` | `Name \| what the code says \| qr, bars or ean` |
| `/Notes/*.txt` | your notes; `- [ ]` makes a tick box, `#` a heading |
| `/x3os/news/` | stories, whole articles (`whole-<number>.txt`), what was kept |
| `/Bin`, `/x3os/bin.txt` | what was deleted, and `20818 its name there\|/Notes/where it was` (the day's number since 1970) |
| `/x3os/draft.txt` | a text that was being written when the X3 locked or stopped |
| `/x3os/pictures.txt` | `lock 20818 /Pictures/sea.jpg`: which picture stays where, and since which day (0: always this one) |
| `/x3os/companion.txt`, `companion-diary.txt` | the Companion; its diary, a line a day |
| `/x3os/games.txt`, `sudoku.txt`, `sokoban.txt`, … | the best results; the game that was begun |
| `/x3os/battery/*.csv`, `power.txt` | a line for every ten minutes, one file a month, three of them; what was added up |
| `/x3os/update/` | `versions.txt`, the version that is being fetched, `state.txt` (`looked=DAY SECOND`) |
| `/x3os/*.x3g`, `widget*.x3b` | pictures ready for the glass: one bit plane after another, the lowest first |

Whatever is changed is written beside the old file and swapped, so an empty battery in the middle loses nothing. A file that could
not be read whole is never written over. One line of a file is read whole into `lineIn` and written from `lineOut` (1600 letters
each): what a list keeps in memory may be shorter (`Str::fit`), what goes back to the card never is.

## Alerts and long texts
Two alerts can wait at a time: a newer one stands on top (`al`), and the one below comes again after it (`older`); what nobody answers goes to the lock (`missed`). When the clock is set, by hand or by the net, `timer::clock` moves the end of what runs along with it.

A text over 64 KB is not laid out as a whole. The reader counts its pages from the place it stands on, so turning the X3 costs no more than one page, and going back it looks for the earliest word from which a page reaches that place.

## The fetch
Weather, then each source, then (if wanted) whole articles; one after another, then Wi-Fi goes off. An answer longer than 25 seconds
away counts as none. A source that stays silent keeps its old stories, and Sources says which one it was. Whole articles come by
themselves only above 15 % battery or on the cable. Sites that refuse automated readers are left in peace.

The article reader goes over the page twice, byte by byte, in the 13 KB of the story list. First it finds where the article stands
(`article`, `main`, `itemprop`, or the copy for search engines when the page itself holds much less), then it writes that part and
leaves out menus, adverts, forms, captions and what is said twice.

## Pictures
A picture is read in one pass, line by line, made smaller, and spread onto the grays the glass says it has (`hal_tones`: 4, 8 or 16),
by the light each really gives back. It is stored ready, so the lock shows it at once.

## The tests
`tests/run.js quick` is 193 runs with about 130,000 checks, on every way to hold it, in both themes and both text sizes: every screen that keys can reach (`crawl`), every app used as a person does (`apps`, `home`, `games`, `pet`,
`battery`, `card`, `weather`, `start`, `update`, `bin`), every rare message (`said`), odd situations (`odd`: no card, a full card, an empty battery, a clock set back), what must never be lost when the card fails in the middle (`lost`), the three looks of Settings (`settings`), a used card damaged at random (`fuzz`), hours and days on
the lock (`long`), keys at random (`monkey`), broken pictures and pages. Every page they come by is measured (`faults()` in `lib.js`; the export `t_…` functions of `core/probe.cpp` tell it what was drawn where).
`mutants.js` plants 176 faults to see that the tests can fail.

- **One test, one part:** `ONLY="search" node tests/apps.js`; `node tests/home.js 2 6` is the third of six parts; `SHOW=60` shows more faults than the first few.
- **Beside other work:** `JOBS=1 node tests/run.js quick` runs them one at a time and behind everything else.
- **Another build:** `X3_WASM=build/strict.wasm` before any test. `node tools/build.js --strict` makes that one: it stops at whatever C++ leaves undefined (a number that runs over, a step past the end of an array).
- **Another time:** `X3_MS0=4294960000` begins a few seconds before the chip's clock of milliseconds runs over, which happens after 49.7 days.
- **What was seen:** `node tools/audit.js run` runs them all with `X3_SEEN`, and writes `AUDIT.md`: every text of the system, on how many pages it stood, and which no test has met.

The port has tests of its own: `panel.js` (the screen driver against a panel chip made of code, both kinds), `device.js` (keys from noisy voltages, keyboards' descriptions of themselves, when a version may stay), `format.js` (a card made new, read by
another program) and, by hand because they need the emulator, `emulator.js`: the core and the card code on the X3's own kind of chip beside the simulator, page by page; `network.js`: fetching from a server that behaves well and badly (`live`: from
real ones); `remote.js`; `flash.js`: an update from a pretended project page into the other place, and the power cut on the way; `installer.js chip`.
**Traps with the emulator:** its watchdogs go by the PC's clock, so they are switched off, as Espressif does; after a restart from one system
into another it goes on running pieces of the first, so each start there has to be a cold one; it has no keys, card, screen or radio of an X3.

**What they do not prove:** anything about the glass (ghosting, contrast, speed), the radio, sleep, or memory with Wi-Fi on.
