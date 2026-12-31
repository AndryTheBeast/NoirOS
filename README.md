<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/wordmark-dark.png">
    <source media="(prefers-color-scheme: light)" srcset="docs/wordmark-light.png">
    <img src="docs/wordmark-light.png" width="520" alt="NoirOS">
  </picture>
</p>
<p align="center"><b>An operating system of its own for the Xteink X3.</b><br>
News you can read whole, a day planner, a lock screen that is alive, weather, files, notes, seven games and a companion, on a 3.7″ E-Ink reader with seven keys. Written from scratch for this one device.<br>
By <a href="https://github.com/AndryTheBeast"><b>AndryTheBeast</b></a> · version 1.0.1 · the little brother of <a href="https://github.com/AndryTheBeast/KindleOS"><b>KindleOS</b></a><br>
<a href="https://andrythebeast.github.io/NoirOS/"><b>⬇️ Install it</b></a> · <a href="docs/MANUAL.md"><b>📖 The manual</b></a> · <a href="#building"><b>🛠️ Build it</b></a></p>

<p align="center"><i>Black, white, and nothing in between that isn't needed.</i></p>

> [!IMPORTANT]
> **This is a first release**, made by one person for one X3, and shared as it is, without any warranty. It is built and checked in a simulator and in an emulator of the X3's chip, and since December 2026 used on a real X3. Not everything has been seen on the device yet: [Known limits](#known-limits) says what.
>
> **Only for the Xteink X3**, and tested on one: the kind with the UC8253 display. Not for the X4, and not for an X3 whose USB port is locked. The installer looks first and stops if yours is one of those.
>
> **NoirOS takes the place of the X3's own system.** The installer first saves everything that is on it into a file on your computer. That file is the way back: keep it.

---

NoirOS is firmware: no Linux and no Android under it, only about 400 KB of memory and one small processor. It starts in four seconds, sleeps between two pages, and draws every page for E-Ink: black title tabs, clear pictograms, a key bar that shows what each key does, and nothing that moves without a reason.

## ✨ Highlights

- 🗞️ **News.** Feeds from anywhere. Headlines are never cut, and a source that sends only a summary gives you the whole article from its own page. Everything stays for reading without Wi‑Fi. A story opens on your phone by a QR code.
- 🔒 **A lock screen that is alive.** The time, the weather, your next event, tasks and headlines, new every minute while the X3 sleeps. Nine faces, and one you build yourself from widgets, with a picture behind it. Five keys of your choice unlock it.
- 🏠 **A Home of your own.** Icons that show the day, 19 widgets in up to four sizes, and categories you name yourself.
- 📅 **A day planner.** Today, Calendar, To‑Do, Notes, Habits, Focus and Clock, with things that repeat, reminders, timers and a clock for four cities.
- ⛅ **Weather.** Now, temperature, rain, wind and humidity, each with a page of its own, hour by hour and for the days to come.
- 🔋 **The battery, in full.** How long it will last, what goes out right now, a history of three months, how much it still holds, and a test that measures it.
- 💾 **The memory card, in full.** What takes the room, who made the card, how quick it is.
- 🖼️ **Files and pictures.** A file browser with a bin. JPG, PNG, GIF, BMP and Xteink's own XTG and XTH in smooth grays: on the lock screen, behind your own face, in a widget, or on the glass while the X3 is off.
- 🔍 **Search.** Everything you wrote, read and planned, every setting and every app, from one line.
- 🎲 **Seven games.** Sudoku, Nonograms, Sokoban, Reversi, 2048, Mines, and a Maze you play by tilting the X3.
- 🐾 **A companion.** A fox, an owl, a cat or a drop of ink hatches from an egg, grows with the days, wants a meal, a bath and a game, and keeps a diary. It never dies. What you do in your day earns it leaves for new things.
- ⌨️ **A real keyboard.** Over Bluetooth Low Energy, with seven layouts and shortcuts. Without one, a keyboard on the page that offers you words.
- 🔄 **Turn it.** Hold the X3 on its side and every page turns with it, with a layout made for that.
- 🌗 **Paper and Ink.** Dark on light, or light on dark. Normal letters or large ones.
- ⬇️ **Updates over Wi‑Fi.** NoirOS shows what is new and installs only when you say so. Every version is sealed; the one before comes back by itself if the new one doesn't start, and you can go back to it whenever you like.
- 📄 **Your things stay yours.** Everything you write lies on the card as plain text that any computer opens. No account, no server, no tracking.
- 🧪 **Remote testing.** A paired computer can read the page and press the keys, for a few hours, and only after you turned it on by hand.

## 📸 Screenshots

<p align="center"><i>From the simulator, dot for dot what the X3 shows. Paper is the light theme; Ink, the dark one.</i></p>

<table>
<tr><td align="center" width="25%"><img src="docs/screenshots/home.png" width="190" alt="Home"><br><sub><b>Home</b></sub></td><td align="center" width="25%"><img src="docs/screenshots/lock.png" width="190" alt="The lock screen"><br><sub><b>The lock screen</b></sub></td><td align="center" width="25%"><img src="docs/screenshots/news.png" width="190" alt="News"><br><sub><b>News</b></sub></td><td align="center" width="25%"><img src="docs/screenshots/article.png" width="190" alt="A story"><br><sub><b>A story</b></sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/screenshots/today.png" width="190" alt="Today"><br><sub><b>Today</b></sub></td><td align="center" width="25%"><img src="docs/screenshots/calendar.png" width="190" alt="Calendar"><br><sub><b>Calendar</b></sub></td><td align="center" width="25%"><img src="docs/screenshots/weather.png" width="190" alt="Weather"><br><sub><b>Weather</b></sub></td><td align="center" width="25%"><img src="docs/screenshots/todo.png" width="190" alt="To-Do"><br><sub><b>To-Do</b></sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/screenshots/widgets.png" width="190" alt="Your widgets"><br><sub><b>Your widgets</b></sub></td><td align="center" width="25%"><img src="docs/screenshots/own-face.png" width="190" alt="Your own lock"><br><sub><b>Your own lock</b></sub></td><td align="center" width="25%"><img src="docs/screenshots/battery.png" width="190" alt="Battery"><br><sub><b>Battery</b></sub></td><td align="center" width="25%"><img src="docs/screenshots/card.png" width="190" alt="Memory card"><br><sub><b>Memory card</b></sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/screenshots/search.png" width="190" alt="Search"><br><sub><b>Search</b></sub></td><td align="center" width="25%"><img src="docs/screenshots/sudoku.png" width="190" alt="Sudoku"><br><sub><b>Sudoku</b></sub></td><td align="center" width="25%"><img src="docs/screenshots/nonograms.png" width="190" alt="Nonograms"><br><sub><b>Nonograms</b></sub></td><td align="center" width="25%"><img src="docs/screenshots/companion.png" width="190" alt="The companion"><br><sub><b>The companion</b></sub></td></tr>
<tr><td align="center" width="25%"><img src="docs/screenshots/writing.png" width="190" alt="Writing"><br><sub><b>Writing</b></sub></td><td align="center" width="25%"><img src="docs/screenshots/quick.png" width="190" alt="Quick settings"><br><sub><b>Quick settings</b></sub></td><td align="center" width="25%"><img src="docs/screenshots/ink.png" width="190" alt="The theme Ink"><br><sub><b>The theme Ink</b></sub></td><td align="center" width="25%"><img src="docs/screenshots/maze.png" width="190" alt="Maze, by tilting"><br><sub><b>Maze, by tilting</b></sub></td></tr>
</table>

<p align="center"><img src="docs/screenshots/turned.png" width="480" alt="Home, turned on its side"><br><sub><b>Turned on its side</b></sub></p>

## 💾 Installation

You need an **Xteink X3**, a USB‑C cable that carries data, a computer with **Chrome** or **Edge**, and best a memory card in the X3.

1. Open **[the installer](https://andrythebeast.github.io/NoirOS/)** and connect the X3.
2. **Save what is on it.** The page reads all 16 MB into one file and lets the X3 count them once more. Keep that file to yourself: your Wi‑Fi password is in it.
3. **Install.** NoirOS goes beside the system the X3 starts from now.
4. **Press any five keys** while you look around. Then the X3 knows that it works, and NoirOS stays. If the display stays wrong, press nothing: the next start brings back what was there before.

🔄 **Later versions** come over Wi‑Fi: Settings → System → Update.

↩️ **Back to the old system:** the installer's last part puts your file back, and the X3 is as it was on that day.

👀 **Without an X3:** [try it in the browser](https://andrythebeast.github.io/NoirOS/try/sim/index.html). It is the same code.

📖 **Everything else is in [the manual](docs/MANUAL.md).**

## 📖 Everything else

<details>
<summary><a name="building"></a><b>🛠️ Building</b></summary>

For the simulator: [Node](https://nodejs.org) and [LLVM](https://llvm.org) (clang with wasm‑ld), nothing else.

```sh
node tools/build.js        # the OS, for the simulator and the tests
node tools/serve.js        # the simulator, on http://localhost:5333
node tests/run.js quick    # the tests; "full" for all of them
```

For the X3: ESP‑IDF 5.5.7 as well, then `node tools/port.js`. It only builds; nothing is written to a device.

```
core/        the OS: C++ without a standard library, without a heap
  apps/      the apps, the games and the settings
  gen/       letters, icons and puzzles, made by tools/
port/x3/     what joins it to the chip: display, keys, card, Wi-Fi, Bluetooth, sleep
sim/         the simulator, in a browser
site/        the installer page
tests/       the tests, for the simulator and for the chip's emulator
tools/       the build, the pictures, the releases
device/      for a real X3 on the cable or over Wi-Fi
docs/        the manual, the design, the architecture, the hardware, ideas
```

[Architecture](docs/ARCHITECTURE.md) · [Design](docs/DESIGN.md) · [Hardware](docs/HARDWARE.md), what is known about the X3 · [Ideas](docs/IDEAS.md)

</details>

<details>
<summary><a name="known-limits"></a><b>⚠️ Known limits</b></summary>

**Seen on a real X3** (one of them, with the UC8253 display): all seven keys, every app, a Bluetooth keyboard, fetching over Wi‑Fi, news and whole articles, weather, photos in grays, turning, the battery's pages, the card's speed, starting, and staying on while locked, on battery.

**Built and tested, but not seen on a device yet:**
- the X3's other display (UC8279),
- the installer page with a real X3 on the cable; so far it has talked to an emulated chip and to a pretended one,
- an update over Wi‑Fi and the way back to the version before,
- switching it off with its last picture, the first setup, and a companion that hatches and grows,
- a whole night on the lock screen, the battery's long test, and formatting a card.

**How it is:**
- Wi‑Fi is 2.4 GHz only. While it fetches, a Bluetooth keyboard may have to wait for some seconds.
- Cards of 64 GB and more usually come as exFAT, which the X3 can't read. NoirOS offers to make FAT32 of it, which empties the card.
- The X3 has no sound and doesn't shake. A reminder fills the page, and stays as a line on the lock.
- Some news sites refuse to be read by a machine. Their stories stay as short as the source sends them.
- How long the battery will last is a guess in the first days. It gets better with each day it has seen.
- The X3 can't stop charging at 80 %: its charger takes no orders.
- It speaks English. Your own words can be in any language with Latin letters.
- It reads text files; EPUB books are not read yet.

</details>

<details>
<summary><b>🙏 Credits</b></summary>

- Letters: **Lato** by Łukasz Dziedzic (SIL Open Font License 1.1)
- Weather: **[Open‑Meteo.com](https://open-meteo.com)** (CC BY 4.0)
- Icons and the companion's animals: **[KindleOS](https://github.com/AndryTheBeast/KindleOS)** (MIT)
- Facts about the X3's hardware, and how its displays are driven: **FreeInk SDK** and **CrossPoint Reader** (MIT)
- Under it all: **ESP‑IDF** by Espressif (Apache 2.0)

The whole list, with every licence: [docs/CREDITS.md](docs/CREDITS.md). NoirOS has nothing to do with Xteink. There are other, smaller projects called NoirOS; this one has nothing to do with them either.

</details>

<details>
<summary><b>⚖️ Licence</b></summary>

[MIT](LICENSE). Use it, change it, share it.

</details>

<details>
<summary><b>👥 Authors</b></summary>

- **[AndryTheBeast](https://github.com/AndryTheBeast)**: NoirOS.

</details>
