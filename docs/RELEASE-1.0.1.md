<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="https://raw.githubusercontent.com/AndryTheBeast/NoirOS/main/docs/wordmark-dark.png">
    <img src="https://raw.githubusercontent.com/AndryTheBeast/NoirOS/main/docs/wordmark-light.png" width="420" alt="NoirOS">
  </picture>
</p>
<p align="center"><b>NoirOS 1.0.1</b>: the X3 stays on when it is locked.</p>

## 🔧 What is new

**One bad fault is gone.** On battery, 1.0.0 switched the X3 off a minute or two after it was locked, and it had to be started anew each time. On the cable it didn't, so our tests had missed it. The X3 now stays on, also without a memory card.

**You have 1.0.0?** Settings → System → Update, with Wi‑Fi on. Keep the X3 on the cable while it updates, and press any five keys afterwards.

> [!IMPORTANT]
> **Tested on one X3**, the kind with the UC8253 display, in December 2026. The other display of the X3 (UC8279) is built in, but nobody has seen it work yet. **Not for the X4, and not for an X3 whose USB port is locked**: the installer looks first, and stops there.
>
> NoirOS takes the place of the X3's own system. The installer first saves all of it into a file on your computer. **Keep that file: it is the way back.** It comes without any warranty.

## ⬇️ Install it

Open **[the installer](https://andrythebeast.github.io/NoirOS/)** in Chrome or Edge, connect the X3 with a cable that carries data, and follow its four steps. Nothing has to be downloaded from here by hand.

## ✨ What it can do

🗞️ News, whole · 🔒 a lock screen that is alive · 📅 a day planner · ⛅ weather · 🔋 the battery and 💾 the card in full · 🖼️ pictures in smooth grays · 🔍 search · 🎲 seven games · 🐾 a companion · ⌨️ a Bluetooth keyboard (Low Energy) · 🔄 every page also on its side · ⬇️ updates over Wi‑Fi

[See it](https://github.com/AndryTheBeast/NoirOS#-screenshots) · [Try it in the browser](https://andrythebeast.github.io/NoirOS/try/sim/index.html) · [The manual](https://github.com/AndryTheBeast/NoirOS/blob/main/docs/MANUAL.md) · [Known limits](https://github.com/AndryTheBeast/NoirOS#known-limits)

## 📦 The files

| File | What |
|---|---|
| `noiros-1.0.1.bin` | the firmware, for the installer and for updates |
| `versions.txt` | the sealed list an X3 looks at |
| `SHA256SUMS.txt` | the sums of the other three |
| `licences.txt` | whose work is in it |
