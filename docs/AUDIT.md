# The audit: everything the system can say, seen and measured

Written by `node tools/audit.js run`, not by hand. It takes every text out of the system's own code, runs all the quick tests with their eyes open, and notes for each text on which pages it stood. What is known besides (what was found, what ran on the X3) lies in `tools/audit-notes.json`.

**2761 texts in 315 parts of the code, 24 of them never on a page in any test** (listed below with the reason). Pages kept: 9364. The pictures are the sheets in `build/audit/sheets` (not in the repository, made anew with the same command): “paper 3, 12” is the twelfth page on the sheet `paper-03.png`.

## What “measured” means

Every page any test looks at goes through the same measuring (`faults()` in `tests/lib.js`), upright, turned both ways, in both text sizes, light and dark:

- in the middle to within one dot, across and down, measured on the drawn ink;
- nothing off the glass, nothing of the system’s own words cut, nothing half under the key bar;
- no two things on one another, at least 6 px between words, 5 px between a word and its frame or a line that stands, 7 px to a line that lies;
- the four drawings in the key bar are of one size, and no word stands there;
- shapes of one kind stand evenly; what stands side by side or in one column has one size of letters;
- no lonely word in the last line, no word in the smallest letters, no letter the font does not have.

## What was found, and what it is now

| Where | What was wrong | Now | Tested by |
|---|---|---|---|
| `core/start.cpp found` | Turned, the words of “If found” touched the line between the halves. | In their half, 24 from the line. | lib.js: too near a line that stands |
| `core/lock.cpp faceTab` | Turned, with no weather and no thought, the clock hung over an empty half. | It stands in the middle of its half. So do Agenda and News. | said.js: nothing more today |
| `core/ui.cpp drawText` | The caret hid up to 24 dots of the letter beside it. | It stands in the middle of the gap between two letters. | turn.js: the caret between letters |
| `core/ui.cpp fact` | Turned and large, the words of one column had two sizes. | A short value leaves the word more room, a long word got a shorter one. | lib.js: two sizes in one column |
| `core/ui.cpp para` | Sentences on the left ended in one lonely word (“stays.”, “Bin.”, “on.”). | Even lines, for every sentence of the system. | texts.js: end in no lonely word |
| `core/apps/card.cpp about` | Upright and large, the last line was half hidden by the key bar. | One short line where two do not fit. | lib.js: half under the bar |
| `core/apps/card.cpp formDraw` | After a card that could not be formatted, two pages lay on one another. | One page. | card.js: a card that can’t be read |
| `core/apps/battery.cpp health` | Turned, the main sentence was smaller than the one under it. | “99% of 650 when new”. | battery.js: every figure |
| `core/apps/battery.cpp figures` | On the cable and full it said “Goes out 0 mA”. | “Goes in”. | said.js: the battery, full on the cable |
| `core/apps/weather.cpp words` | The gusts could be weaker than the wind; the comparison with the day before stood in the smallest letters. | Never weaker than the wind; “2° colder than before”. | weather.js, lib.js: only fits in the smallest letters |
| `core/welcome.cpp tryKeys` | Turned, two of four captions stood in smaller letters. | Shorter words, one size. | lib.js: only fits in the smallest letters |
| `core/apps/sudoku.cpp field` | The stroke through a wrong digit counted as drawn over a text. | It says that it belongs there. | games.js |
| `core/apps/petgames.cpp stage` | The Companion’s games stood at the top, turned they were cramped. | In the middle; turned, in two halves. | pet.js |
| `core/apps/companion.cpp speech` | A sentence in two lines touched the frame of the room. | A smaller size when there would be no air. | pet.js |
| `core/apps/games.cpp minesDraw` | Turned: “Hold OK to set / a flag”, “In 1:00, your / best”. | “Hold OK: a flag”, even lines. | texts.js |
| `core/apps/games.cpp g2048` | “2048! And it goes / on.” | “2048! It goes on.” | said.js: 2048 and mines |
| `core/apps/nonograms.cpp sokoDraw` | How well a level was solved did not fit the line. | “Done with 8 pushes, the fewest there are”. | games.js: sokoban |
| `core/sys.cpp fmtSize` | “1 bytes”. | “1 byte”. | said.js: the bin and its corners |
| `core/sys.cpp CITIES` | “Sao Paulo”, “Bogota”. | “São Paulo”, “Bogotá”; the old spelling in a settings file is still understood. | unit.js |
| `core/apps/settings.cpp groupRow` | Turned and large, “Start and power off” was smaller than its neighbours. | “Start and off” there. | lib.js: two sizes in one column |
| `core/apps/files.cpp notesDo` | “It lies in the bin for a month: Files, / Bin.” | “For a month it lies in Files, Bin.” | texts.js |
| `core/shell.cpp status` | “87 %” in one place, “87%” in another. | “87%” everywhere. | texts.js |
| `core/base.h toInt` | A number of twenty digits in a file ran over: undefined in C++. | It stops at 999 999 999; hours, minutes and years at 9999. | fuzz.js, strict build |
| `core/update.cpp save` | When the system last looked was kept in a number that would have run over in 2038. | A day and a second. | update.js |
| `core/ui.cpp tabs` | On a page with tabs and no list, the side keys did nothing and nothing said so. | ‹ and › stand on the front keys, and the side keys change the tab too. | crawl.js: a key at the side goes where ‹ or › points |
| `core/apps/card.cpp` | The page put 8 KB on the stack of a task that has 8 KB: the X3 restarted. | Shared rooms; no function may take more than 1600 bytes. | tools/port.js |
| `core/data.cpp news` | With Remote testing on, the X3 had no 16 KB left in one piece, and no news came. | The big rooms are shared: 32.7 KB more are free. | tools/build.js --riscv, tools/port.js, pictures.js |
| `core/apps/weather.cpp graph` | Numbers stood on the gray band. | They clear a place for themselves. | weather.js: numbers on the gray |
| `core/apps/weather.cpp explained` | “Dots: chance, up to 0%”, with a row of dots on the line. | Nothing is said and drawn about nothing. | weather.js: a day without anything |
| `core/apps/reversi.cpp revKey` | From a begun game there was no way to a new one, or to another strength. | Hold OK: Start again, Easier or harder. | games.js: from a begun one to another |
| `core/article.cpp named` | Words meant for a screen reader stood in the text (“he wrote, external on X”). | They are left out. | article.js: words for those who listen |
| `core/apps/games.cpp saveScores` | Opened without the card, the games wrote empty scores over the real ones once it was back. | Nothing is written over what was not read. | lost.js: games begun without a card |
| `core/data.cpp keep` | A story read while newer news came in was kept with the words of another one. | It is taken from the file its list came from. | lost.js: news that comes in while one is read |
| `core/data.cpp hash` | Two stories with one headline shared their read mark and their place under Kept. | The address counts too. What was marked as read before is new once more. | lost.js: two with one headline |
| `core/data.cpp full` | A full card was blamed on the news source. | It says that the card can’t be written. | lost.js: the card is full when the news comes |
| `core/shell.cpp` | After a clock that ran ahead the news was not fetched until that day came. | A fetch from the future counts as none. | lost.js: fetched in a time to come |
| `core/pet.cpp` | A Companion whose file could not be read was written over with an egg; a clock set back made it hatch again. | Its file stays, and is read again later. | lost.js: a Companion that cannot be read |
| `core/power.cpp note` | The three months of the battery were written over when the file could not be read, and days of a wrong clock stayed. | They stay, and days still to come go. | lost.js: the battery’s days and a wrong clock |
| `core/apps/files.cpp binClock` | A clock that jumped by a month emptied the bin at once. | The month is counted in days the X3 was there. | lost.js: the bin and a wrong clock |
| `core/data.cpp cal::parse` | “22:00-01:00” ended before it began. | It goes on to midnight. | lost.js: what goes on past midnight |
| `core/apps/files.cpp notesLoad` | A note whose writing was cut off by an empty battery was gone from the list. | The one before comes back. | lost.js: a note that was being written over |
| `core/apps/settings.cpp GR` | Thirteen groups in one long list, and lines where nobody looks for them: news under Network, your name under Start. | Four headings with three groups each; as a list, tiles or chapters. | settings.js |
| `port/x3/main/main.cpp` | The chip went into light sleep in the same moment as Wi-Fi began on the lock. It may be why the X3 stood still at five in the morning. | It looks again after each tick, and never sleeps while Wi-Fi is on. | none: the emulator has no Wi-Fi and no sleep |
| `port/x3/main/ble.cpp` | A line that broke while it was being made safe made the X3 forget the keyboard. | It forgets one only while you pair. | none: the emulator has no Bluetooth |
| `port/x3/main/net.cpp hal_join` | Choosing a network failed with “The network said no” while the X3 still tried the old one. | The old try gives way. | none: the emulator has no Wi-Fi |
| `port/x3/main/card.cpp hal_close` | A file that could not be closed once stayed locked until the next start. | The card is read in anew. | format.js |
| `port/x3/main/hidmap.cpp read` | A keyboard that asks for four thousand million keys stopped the X3. | Such a description is left at that point. | device.js |
| `port/x3/main/board.cpp hal_off` | Off and Format took the card away while the news was still being written. | They wait until nobody writes. | none: the emulator fetches in one piece |
| `core/shell.cpp behind` | In the night the clocks go forward, an appointment just after the hour that is left out got no reminder. | The minutes that really went by count, and it says how many are left. | lost.js |
| `core/apps/games.cpp Mines` | The time went on while the X3 was locked, and a clock set back made a best of one second. | It counts as Sudoku does: two minutes for one key at most. | games.js |
| `core/apps/reversi.cpp think` | On Easy it mixed up what its moves were worth, and sometimes took a bad one it didn’t mean to. | It takes one of the good ones, as it was meant. | games.js |
| `core/apps/nonograms.cpp` | Opening another picture or level without playing it threw away the one that was begun. So did “Another level” in Sokoban, and a game of more than 1200 steps. | All three keep it. | games.js |
| `core/shell.cpp lock` | A game was written to the card only when it was left. If the X3 stopped on the lock, it was gone. | It is written when the X3 locks. | games.js |
| `core/start.cpp If found` | Turned, the words beside the code stood on the left of their half, and before that right at the line. No test measured a line that a message covers in part. | They stand in the middle of their half, as do the words beside a Sudoku, a picture, the mines, a code and the egg. A line counts as long as a piece of it can be seen. | start.js, and the rules every page is measured by |
| `core/apps/time.cpp Habits` | If the page stood open past midnight, or the X3 lay on the lock overnight, the next tick moved every ticked day by one. A clock that was set back took the days ahead of it away. | It reads the days anew when the day changes, and keeps what lies ahead. | lost.js |
| `core/apps/time.cpp Focus` | The week stayed on yesterday when the page stood open overnight, and after a restart a rest was counted as a round of work. | The week goes along, and the rest is written down with its timer. | lost.js |
| `core/apps/plan.cpp Today` | Left open overnight it said “Yesterday” in the morning. | It goes along to the new day. Another day that was looked at stays. | lost.js |
| `core/decode.cpp PNG` | A piece of a PNG that says it is almost 4 GB long pointed back into the file, and the X3 went round in it for ever. Such a file can come with an article from the web. | A piece longer than the format allows is damaged, and the page says so. | pictures.js |
| `core/start.cpp logoAt` | While the night came in over the logo, its edge just missed a stem of the N and left a sliver of a few dots. | The edge goes through the middle of the stems. | start.js |
| `core/shell.cpp setup` | Holding Back on “Your own face” in a setup opened once more left Home drawing the lock’s widgets, over one another, and read past the list of apps. Back on “Hello” did nothing. | The page is closed properly, and Back on Hello goes Home. | lost.js |
| `core/reader.cpp` | A text of more than 64 KB jumped to its first page when the X3 was turned or the letters got another size. | It keeps its place, and going back from there leaves no word out. | lost.js |
| `core/shell.cpp the unlock keys` | Asked for once and not answered, they stood there all night in the place of the clock, and the X3 did not sleep properly. | After a minute the lock is there again, with what was missed. | lost.js |
| `core/data.cpp tidy` | A whole article was deleted while it was read, when a fetch brought a list without it. The pages went blank. | The one that is open stays until it is left. A file that is gone says so. | lost.js |
| `core/shell.cpp alerts` | A reminder that fell due while another alert stood was lost, and a second alert wiped the first away. An arrow that was held took an alert away before it was seen. | One comes after the other, the lock says how many were missed, and a held key takes nothing away. | lost.js |
| `core/apps/tools.cpp Calculator` | Some thirty brackets in one another took more stack than the X3 has. | Twelve are the most, and it says so. | lost.js |
| `core/apps/settings.cpp unlock keys` | In the very first setup, holding Back counted as one of the five keys and did not leave the page. | It leaves it. | lost.js |
| `core/apps/weather.cpp` | Left open on the last day over midnight, one page showed an eighth day out of nowhere. | It stands on the last day there is. | lost.js |
| `core/apps/petgames.cpp Catch` | An arrow held a little too long counted as a second catch. | Once is once. | pet.js |
| `core/apps/news.cpp` | A fetch that ended under an open menu changed the list: “Keep it” kept another story. The sixty-first story that was kept cost the oldest without a word. | The list waits for the menu, and with sixty it says so. | lost.js |
| `core/shell.cpp timers` | When the clock was set, a timer ran on for as much longer or ended at once. | What runs goes on for as long as it was meant to. | lost.js |
| `core/shell.cpp screenshot` | On a full card half a picture stayed. | It is taken away. | lost.js |

## Never on a page in a test

| Where | Text | Why |
|---|---|---|
| `core/apps/battery.cpp:16` | "It takes a day without the cable" | **not explained yet** |
| `core/apps/files.cpp:54` | "It can’t be put back" | only when the card fails in the middle of it |
| `core/apps/files.cpp:94` | "Not all of it could be deleted" | only when the card fails in the middle of it |
| `core/apps/tools.cpp:60` | " \| ean" | **not explained yet** |
| `core/apps/tools.cpp:60` | " \| bars" | **not explained yet** |
| `core/apps/tools.cpp:60` | " \| qr" | **not explained yet** |
| `core/data.cpp:158` | "# One source a line: Name \| address of its RSS or Atom feed" | **not explained yet** |
| `core/data.cpp:167` | "OElig" | **not explained yet** |
| `core/data.cpp:167` | "Scaron" | **not explained yet** |
| `core/data.cpp:169` | "nbsp iexcl cent pound curren yen brvbar sect uml copy ordf laquo not shy reg macr deg plusmn sup2 sup3 acute micro para middot cedil sup1 ordm raquo frac14 frac12 frac34 iquest Agrave Aacute Acirc Atilde Auml Aring AElig Ccedil Egrave Eacute Ecirc Euml Igrave Iacute Icirc Iuml ETH Ntilde Ograve Oacute Ocirc Otilde Ouml times Oslash Ugrave Uacute Ucirc Uuml Yacute THORN szlig agrave aacute acirc atilde auml aring aelig ccedil egrave eacute ecirc euml igrave iacute icirc iuml eth ntilde ograve oacute ocirc otilde ouml divide oslash ugrave uacute ucirc uuml yacute thorn yuml" | **not explained yet** |
| `core/data.cpp:191` | "EDT" | **not explained yet** |
| `core/data.cpp:191` | "PST" | **not explained yet** |
| `core/data.cpp:191` | "PDT" | **not explained yet** |
| `core/home.cpp:78` | "Study" | **not explained yet** |
| `core/home.cpp:78` | "Favourites" | **not explained yet** |
| `core/home.cpp:78` | "Daily" | **not explained yet** |
| `core/pet.cpp:8` | "Autumn, worn" | **not explained yet** |
| `core/pet.cpp:127` | "So tired…" | **not explained yet** |
| `core/shell.cpp:68` | "One moment" | stands for a moment only, while something is done: drawn by the same part as every message at the foot |
| `core/shell.cpp:110` | "Remote testing is off" | **not explained yet** |
| `core/shell.cpp:136` | " minute, at " | **not explained yet** |
| `core/sys.cpp:70` | "It needs a name" | **not explained yet** |
| `core/update.cpp:38` | "The card is too full" | **not explained yet** |
| `core/welcome.cpp:19` | "None yet" | **not explained yet** |

## Every part

How many of its texts were on a measured page: upright, turned, in large letters, dark. “On the X3”: this part ran there on 31 December 2026 and its pages were looked at; “partly”: only some of its texts stood there, or it has changed since; “not yet”: nobody has seen it there.


### `core/apps/battery.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `lists` (line 4) | 4 | all | all | all | all | paper 1, 2 | partly |
| `head` (line 16) | 6 | 5 of 6 | 5 of 6 | 5 of 6 | 5 of 6 | paper 1, 6 | yes |
| `volts` (line 20) | 1 | all | all | all | all | paper 1, 2 | yes |
| `figures` (line 22) | 14 | all | all | all | all | paper 1, 2 | yes |
| `now_` (line 28) | 1 | all | all | all | all | paper 1, 2 | yes |
| `takers` (line 52) | 8 | all | 7 of 8 | all | all | paper 1, 19 | yes |
| `past` (line 57) | 5 | all | 4 of 5 | 3 of 5 | 4 of 5 | paper 2, 8 | yes |
| `age` (line 65) | 4 | all | all | all | all | paper 1, 7 | yes |
| `healthRow` (line 67) | 3 | all | all | all | all | paper 1, 13 | yes |
| `health` (line 69) | 22 | 21 of 22 | 14 of 22 | 19 of 22 | 20 of 22 | paper 1, 6 | partly |
| `testPage` (line 77) | 27 | all | 22 of 27 | 22 of 27 | 22 of 27 | paper 1, 13 | not yet |
| `setRow` (line 85) | 5 | all | all | all | all | paper 1, 9 | yes |
| `options` (line 87) | 5 | all | all | all | all | paper 1, 9 | yes |
| `battDraw` (line 97) | 5 | all | all | all | all | paper 1, 2 | yes |
| `battKey` (line 101) | 12 | all | 10 of 12 | 10 of 12 | 10 of 12 | paper 3, 8 | partly |

### `core/apps/card.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `lists` (line 4) | 8 | all | all | all | all | paper 1, 1 | partly |
| `gb` (line 18) | 2 | all | all | all | all | paper 1, 1 | yes |
| `kbs` (line 19) | 3 | all | all | all | all | paper 1, 1 | yes |
| `room` (line 32) | 5 | all | all | all | all | paper 1, 3 | yes |
| `maker` (line 39) | 13 | all | all | all | all | paper 5, 12 | partly |
| `about` (line 43) | 14 | all | 13 of 14 | all | all | paper 1, 1 | yes |
| `testOn` (line 58) | 2 | all | all | all | all | paper 5, 9 | yes |
| `speed` (line 62) | 19 | all | all | all | all | paper 6, 4 | yes |
| `setRow` (line 70) | 2 | all | all | all | all | paper 1, 8 | yes |
| `options` (line 72) | 2 | all | all | all | all | paper 1, 8 | yes |
| `toForm` (line 79) | 4 | 3 of 4 | 3 of 4 | 3 of 4 | 2 of 4 | paper 6, 12 | not yet |
| `formDraw` (line 85) | 14 | all | all | all | all | paper 1, 8 | not yet |
| `cardDraw` (line 93) | 12 | all | all | all | all | paper 1, 1 | yes |
| `cardKey` (line 98) | 3 | all | 1 of 3 | 1 of 3 | 1 of 3 | paper 6, 12 | partly |
| `cardBrief` (line 104) | 4 | 3 of 4 | all | all | all | paper 4, 19 | yes |

### `core/apps/companion.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `lists` (line 4) | 8 | all | all | all | all | paper 6, 8 | partly |
| `pickDraw` (line 13) | 15 | all | all | all | all | paper 5, 6 | partly |
| `knob` (line 19) | 6 | all | all | all | all | paper 1, 4 | not yet |
| `roomDraw` (line 22) | 11 | all | all | all | all | paper 3, 1 | not yet |
| `gamesMenu` (line 29) | 7 | all | all | all | all | paper 7, 14 | not yet |
| `playMenu` (line 31) | 9 | all | all | all | all | paper 5, 21 | not yet |
| `washMenu` (line 34) | 5 | all | all | all | all | paper 2, 21 | not yet |
| `healMenu` (line 35) | 4 | all | all | all | 3 of 4 | large 4, 1 | not yet |
| `placeMenu` (line 36) | 4 | 2 of 4 | all | all | all | large-turned 6, 12 | not yet |
| `diaryRow` (line 40) | 7 | all | all | all | all | paper 1, 10 | not yet |
| `bookMenu` (line 42) | 13 | all | all | all | all | paper 2, 7 | not yet |
| `roomKey` (line 50) | 1 | all | all | all | all | paper 7, 17 | not yet |
| `foodDraw` (line 59) | 11 | all | all | all | all | paper 1, 4 | not yet |
| `shopRow` (line 63) | 1 | all | all | all | all | paper 1, 1 | not yet |
| `goodsDraw` (line 68) | 13 | all | all | all | all | paper 10, 11 | not yet |
| `takeGood` (line 71) | 4 | all | all | all | 3 of 4 | paper 1, 1 | not yet |
| `howDraw` (line 73) | 1 | all | all | all | all | paper 2, 2 | not yet |
| `foundDraw` (line 74) | 4 | all | all | all | all | paper 1, 1 | not yet |
| `aboutDraw` (line 76) | 26 | all | 25 of 26 | all | 25 of 26 | large 4, 14 | not yet |
| `diaryDraw` (line 79) | 4 | all | all | all | all | paper 2, 7 | not yet |
| `petDraw` (line 80) | 3 | all | all | all | all | paper 10, 11 | partly |
| `petKey` (line 83) | 2 | all | all | all | all | paper 1, 1 | not yet |
| `t_speak` (line 94) | 1 | all | all | all | all | paper 1, 1 | not yet |

### `core/apps/files.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `isText` (line 8) | 9 | all | all | all | all | paper 3, 9 | yes |
| `isPic` (line 9) | 9 | all | all | 5 of 9 | 3 of 9 | paper 2, 9 | yes |
| `fileRow` (line 28) | 1 | all | all | all | all | paper 9, 18 | yes |
| `showPic` (line 30) | 1 | all | all | all | none | paper 4, 14 | yes |
| `go` (line 33) | 1 | all | all | all | all | paper 9, 20 | yes |
| `putBack` (line 53) | 5 | 4 of 5 | 4 of 5 | 4 of 5 | 4 of 5 | paper 9, 21 | not yet |
| `pasteHere` (line 57) | 6 | all | 5 of 6 | 5 of 6 | 5 of 6 | paper 10, 14 | yes |
| `ready` (line 61) | 5 | all | all | all | 4 of 5 | paper 4, 14 | partly |
| `stay` (line 81) | 6 | all | all | all | all | paper 7, 13 | not yet |
| `toStay` (line 84) | 2 | all | all | all | all | paper 3, 9 | not yet |
| `fileMenu` (line 88) | 43 | 42 of 43 | 35 of 43 | 35 of 43 | 34 of 43 | paper 11, 1 | partly |
| `about` (line 98) | 14 | all | all | 12 of 14 | 12 of 14 | paper 2, 9 | partly |
| `filesDraw` (line 106) | 16 | all | 14 of 16 | 14 of 16 | 14 of 16 | paper 2, 2 | yes |
| `filesKey` (line 115) | 5 | all | all | all | all | paper 2, 6 | partly |
| `noteRow` (line 125) | 2 | all | 1 of 2 | 1 of 2 | 1 of 2 | paper 12, 16 | yes |
| `keepNew` (line 139) | 3 | all | all | all | all | paper 12, 17 | yes |
| `newNote` (line 140) | 1 | all | all | all | all | paper 8, 8 | yes |
| `keepOld` (line 141) | 2 | all | all | all | all | paper 12, 17 | yes |
| `tickRow` (line 149) | 1 | all | all | all | all | paper 9, 18 | yes |
| `noteMenu` (line 152) | 18 | all | 16 of 18 | 15 of 18 | 15 of 18 | paper 8, 8 | partly |
| `notesDraw` (line 160) | 8 | all | all | all | all | paper 7, 19 | partly |
| `notesKey` (line 164) | 3 | all | all | all | all | paper 4, 4 | yes |

### `core/apps/games.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `g2048Draw` (line 38) | 9 | all | all | all | all | paper 10, 5 | partly |
| `g2048Key` (line 46) | 3 | all | 1 of 3 | 1 of 3 | 1 of 3 | paper 10, 6 | yes |
| `minesDraw` (line 59) | 12 | all | all | all | all | paper 12, 20 | partly |
| `state2048` (line 70) | 1 | all | all | all | all | paper 7, 5 | yes |
| `stateMines` (line 70) | 14 | all | all | all | all | paper 7, 5 | partly |
| `gamesDraw` (line 81) | 3 | all | all | all | all | paper 2, 21 | partly |

### `core/apps/maze.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `mazeState` (line 17) | 1 | all | all | all | all | paper 5, 6 | yes |
| `mazeDraw` (line 28) | 10 | all | 9 of 10 | 9 of 10 | 9 of 10 | paper 5, 6 | yes |
| `mazeKey` (line 33) | 2 | all | all | all | all | paper 13, 4 | partly |

### `core/apps/news.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `N` (line 8) | 3 | all | all | all | all | paper 3, 18 | yes |
| `row` (line 9) | 1 | all | all | all | all | paper 1, 11 | yes |
| `feedRow` (line 19) | 33 | 17 of 33 | all | 31 of 33 | 15 of 33 | paper 13, 8 | yes |
| `knownRow` (line 25) | 2 | 1 of 2 | all | all | none | paper 3, 3 | yes |
| `wait` (line 27) | 1 | all | all | all | all | paper 6, 11 | yes |
| `addFeed` (line 28) | 4 | all | all | 1 of 4 | 1 of 4 | paper 13, 11 | yes |
| `feedPick` (line 30) | 9 | all | 8 of 9 | 6 of 9 | 5 of 9 | paper 4, 5 | yes |
| `sources` (line 33) | 1 | all | all | all | all | paper 2, 1 | yes |
| `more` (line 38) | 20 | all | 19 of 20 | 18 of 20 | 18 of 20 | paper 13, 21 | yes |
| `newsDraw` (line 47) | 26 | all | 24 of 26 | 21 of 26 | 21 of 26 | paper 13, 21 | yes |

### `core/apps/nonograms.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `nonoState` (line 13) | 3 | all | all | all | all | paper 1, 1 | not yet |
| `nonoDraw` (line 17) | 11 | all | all | all | all | paper 1, 1 | not yet |
| `nonoKey` (line 31) | 1 | all | all | all | all | paper 1, 1 | not yet |
| `sokoState` (line 50) | 3 | all | all | all | all | paper 1, 1 | not yet |
| `sokoDraw` (line 53) | 17 | all | all | all | all | paper 1, 1 | not yet |
| `sokoKey` (line 61) | 4 | all | all | 2 of 4 | 2 of 4 | paper 10, 6 | not yet |

### `core/apps/petgames.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `lists` (line 6) | 120 | 91 of 120 | 92 of 120 | 103 of 120 | 60 of 120 | paper 15, 7 | not yet |
| `turnsDraw` (line 27) | 33 | 32 of 33 | all | all | 29 of 33 | paper 7, 14 | not yet |
| `turnsKey` (line 43) | 3 | all | all | all | all | paper 17, 7 | not yet |

### `core/apps/plan.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `fmtStart` (line 8) | 1 | all | all | all | all | paper 16, 3 | yes |
| `often` (line 10) | 7 | all | 6 of 7 | 6 of 7 | all | paper 2, 13 | yes |
| `newEvent` (line 12) | 4 | all | 3 of 4 | all | all | paper 4, 2 | yes |
| `dueWords` (line 21) | 3 | all | all | 2 of 3 | all | paper 4, 2 | yes |
| `moreRow` (line 22) | 1 | all | all | all | all | paper 9, 18 | yes |
| `dueMenu` (line 26) | 4 | all | 3 of 4 | 3 of 4 | 3 of 4 | paper 17, 19 | yes |
| `tick` (line 30) | 2 | all | all | all | all | paper 1, 5 | yes |
| `repeatMenu` (line 32) | 7 | all | all | all | all | paper 2, 13 | partly |
| `newTodo` (line 33) | 4 | 3 of 4 | all | all | 3 of 4 | paper 4, 3 | yes |
| `clearDone` (line 34) | 2 | all | 1 of 2 | all | 1 of 2 | paper 11, 12 | yes |
| `taskMenu` (line 36) | 15 | all | all | all | all | paper 4, 3 | partly |
| `todoDraw` (line 40) | 7 | all | all | all | all | paper 2, 10 | yes |
| `D` (line 45) | 2 | all | all | all | all | paper 4, 2 | yes |
| `dayRow` (line 48) | 6 | all | 5 of 6 | 5 of 6 | 5 of 6 | paper 17, 10 | yes |
| `todayDraw` (line 58) | 8 | all | all | all | all | paper 18, 3 | yes |
| `addMenu` (line 71) | 6 | all | all | all | 5 of 6 | paper 4, 2 | yes |
| `changed` (line 72) | 2 | all | all | all | 1 of 2 | paper 12, 5 | yes |
| `eventMenu` (line 74) | 14 | all | 12 of 14 | all | 13 of 14 | paper 4, 2 | yes |
| `calDraw` (line 95) | 13 | all | all | all | all | paper 11, 15 | yes |
| `calKey` (line 102) | 5 | all | all | all | all | paper 4, 2 | yes |

### `core/apps/reversi.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `lists` (line 4) | 3 | all | all | all | all | paper 12, 18 | partly |
| `settle` (line 20) | 1 | all | all | all | none | paper 18, 6 | partly |
| `levelRow` (line 23) | 6 | all | all | all | 4 of 6 | paper 14, 17 | yes |
| `revState` (line 27) | 3 | all | all | all | 1 of 3 | paper 14, 17 | yes |
| `revDraw` (line 30) | 16 | 15 of 16 | all | all | 13 of 16 | paper 5, 21 | yes |
| `revKey` (line 42) | 5 | all | all | 3 of 5 | 3 of 5 | paper 10, 6 | partly |

### `core/apps/search.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `kindIcon` (line 6) | 8 | all | all | all | all | paper 3, 18 | yes |
| `whenSaid` (line 34) | 2 | all | 1 of 2 | 1 of 2 | 1 of 2 | paper 17, 10 | partly |
| `files` (line 38) | 3 | all | 2 of 3 | 2 of 3 | 2 of 3 | paper 1, 1 | partly |
| `row` (line 57) | 1 | all | all | all | all | paper 3, 19 | yes |
| `ask_` (line 60) | 1 | all | all | all | all | paper 5, 6 | partly |
| `searchDraw` (line 66) | 10 | all | all | 9 of 10 | 9 of 10 | paper 5, 6 | yes |
| `menu_` (line 70) | 2 | all | all | all | all | paper 10, 7 | partly |
| `searchKey` (line 78) | 1 | all | all | all | all | paper 1, 1 | yes |

### `core/apps/settings.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `Q` (line 10) | 117 | all | 112 of 117 | 116 of 117 | 116 of 117 | paper 3, 19 | partly |
| `stands_` (line 29) | 11 | all | all | all | all | paper 20, 3 | yes |
| `line` (line 35) | 1 | all | all | all | all | paper 6, 2 | yes |
| `updateIs` (line 38) | 2 | all | all | all | all | paper 4, 1 | yes |
| `groupRow` (line 41) | 15 | all | all | all | all | paper 2, 6 | partly |
| `row` (line 53) | 8 | all | all | all | all | paper 1, 1 | yes |
| `setFind` (line 62) | 1 | all | all | all | all | paper 3, 18 | yes |
| `netRow` (line 69) | 7 | all | all | all | all | paper 19, 1 | yes |
| `join` (line 70) | 2 | all | all | all | all | paper 19, 1 | yes |
| `bleRow` (line 71) | 2 | all | all | all | all | paper 19, 1 | yes |
| `catRow` (line 75) | 5 | all | all | all | all | paper 7, 9 | yes |
| `keyCats` (line 83) | 10 | all | all | all | 7 of 10 | paper 20, 14 | yes |
| `keyIn` (line 90) | 20 | all | all | all | all | paper 12, 10 | partly |
| `about_` (line 93) | 7 | all | 6 of 7 | all | all | paper 3, 6 | yes |
| `tiles` (line 99) | 4 | all | all | all | all | paper 3, 18 | yes |
| `firstPage` (line 104) | 7 | all | 6 of 7 | 6 of 7 | 6 of 7 | paper 6, 13 | partly |
| `listPage` (line 112) | 6 | all | all | all | all | paper 3, 18 | yes |
| `chooser` (line 117) | 8 | 5 of 8 | all | all | all | paper 1, 1 | yes |
| `setDraw` (line 127) | 39 | all | all | 32 of 39 | 32 of 39 | paper 1, 7 | yes |
| `askWords` (line 145) | 2 | all | all | all | all | paper 18, 12 | partly |
| `openItem` (line 149) | 12 | all | 11 of 12 | 11 of 12 | 11 of 12 | paper 15, 20 | partly |
| `keyList` (line 161) | 4 | all | all | all | all | paper 21, 6 | partly |
| `byHand` (line 168) | 1 | all | none | none | none | paper 6, 12 | yes |
| `keyRemote` (line 170) | 4 | all | all | 2 of 4 | 2 of 4 | paper 1, 21 | yes |
| `setKey` (line 175) | 14 | all | all | all | 13 of 14 | paper 21, 7 | yes |

### `core/apps/sudoku.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `lists` (line 4) | 4 | all | all | all | all | paper 12, 18 | partly |
| `levelRow` (line 38) | 4 | all | all | all | all | paper 12, 18 | yes |
| `sudokuState` (line 43) | 2 | all | all | all | all | paper 14, 16 | yes |
| `sudokuDraw` (line 55) | 16 | 15 of 16 | 15 of 16 | 15 of 16 | 15 of 16 | paper 5, 21 | yes |
| `look` (line 62) | 1 | all | all | all | all | paper 21, 8 | partly |
| `more` (line 65) | 13 | all | all | all | all | paper 21, 9 | partly |
| `sudokuKey` (line 75) | 1 | all | all | none | all | paper 7, 8 | partly |

### `core/apps/time.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `cityMenu` (line 10) | 3 | all | all | all | all | paper 13, 10 | yes |
| `worldRow` (line 16) | 6 | all | all | all | all | paper 1, 15 | yes |
| `clockDraw` (line 20) | 16 | 15 of 16 | all | all | all | paper 1, 16 | yes |
| `clockKey` (line 39) | 9 | all | all | 8 of 9 | 8 of 9 | paper 21, 19 | yes |
| `focusEnded` (line 51) | 5 | all | all | all | all | paper 4, 16 | yes |
| `focusRing` (line 56) | 2 | all | all | all | all | paper 1, 20 | yes |
| `focusChart` (line 59) | 1 | all | all | all | all | paper 21, 21 | yes |
| `focusDraw` (line 63) | 11 | all | all | all | all | paper 1, 15 | yes |
| `habSave` (line 81) | 2 | all | all | all | all | paper 4, 4 | yes |
| `newHabit` (line 88) | 3 | all | all | 2 of 3 | 2 of 3 | paper 8, 7 | yes |
| `habitsDraw` (line 91) | 12 | all | all | all | all | paper 1, 1 | yes |
| `habitsKey` (line 99) | 7 | all | all | all | all | paper 8, 7 | yes |

### `core/apps/tools.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `write` (line 14) | 2 | all | all | all | all | paper 22, 11 | yes |
| `calcNow` (line 21) | 2 | all | all | all | all | paper 22, 13 | partly |
| `calcDraw` (line 25) | 3 | all | all | all | all | paper 5, 6 | yes |
| `calcType` (line 40) | 1 | all | all | all | all | paper 1, 1 | yes |
| `press` (line 44) | 2 | all | 1 of 2 | 1 of 2 | 1 of 2 | paper 22, 14 | yes |
| `Z` (line 53) | 3 | all | all | all | all | paper 18, 16 | yes |
| `walRename` (line 58) | 2 | all | all | all | all | paper 4, 4 | yes |
| `newCard` (line 60) | 10 | 7 of 10 | 7 of 10 | 7 of 10 | 7 of 10 | paper 22, 18 | yes |
| `codePage` (line 62) | 1 | all | all | all | all | paper 14, 7 | yes |
| `walletDraw` (line 67) | 10 | all | all | all | 8 of 10 | paper 5, 6 | yes |
| `walletKey` (line 73) | 7 | all | all | all | all | paper 22, 20 | yes |
| `levelDraw` (line 85) | 13 | 12 of 13 | 10 of 13 | 10 of 13 | 11 of 13 | paper 5, 6 | yes |

### `core/apps/update.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `mb` (line 8) | 1 | all | all | all | all | paper 1, 1 | not yet |
| `row` (line 22) | 7 | all | all | all | 6 of 7 | paper 3, 19 | partly |
| `known` (line 28) | 14 | all | 13 of 14 | 13 of 14 | 11 of 14 | paper 4, 17 | partly |
| `mainPage` (line 34) | 4 | all | all | all | all | paper 3, 7 | yes |
| `newPage` (line 46) | 2 | all | all | all | all | paper 1, 1 | not yet |
| `old` (line 51) | 1 | all | all | all | all | paper 3, 9 | not yet |
| `needs` (line 53) | 14 | all | 13 of 14 | 13 of 14 | 13 of 14 | paper 1, 2 | not yet |
| `surePage` (line 58) | 7 | all | 6 of 7 | 6 of 7 | 6 of 7 | paper 3, 19 | not yet |
| `updDraw` (line 64) | 1 | all | all | all | all | paper 10, 1 | yes |
| `choose` (line 66) | 3 | all | 2 of 3 | 2 of 3 | 1 of 3 | paper 10, 1 | not yet |
| `drawChange` (line 77) | 3 | all | all | none | all | paper 23, 9 | not yet |

### `core/apps/weather.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `lists` (line 4) | 5 | all | all | all | all | paper 1, 2 | yes |
| `airWord` (line 9) | 9 | all | all | all | all | paper 17, 11 | partly |
| `windWord` (line 10) | 13 | all | all | all | all | paper 6, 21 | partly |
| `from8` (line 11) | 8 | all | all | all | all | paper 23, 15 | yes |
| `days` (line 52) | 3 | all | all | all | all | paper 1, 7 | partly |
| `words` (line 72) | 24 | all | all | all | all | paper 24, 6 | partly |
| `explained` (line 80) | 6 | 5 of 6 | all | all | all | paper 1, 15 | yes |
| `weatherDraw` (line 90) | 27 | all | 26 of 27 | all | all | paper 6, 8 | yes |

### `core/data.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `lists` (line 29) | 79 | 70 of 79 | 71 of 79 | 67 of 79 | 61 of 79 | paper 1, 18 | partly |
| `moonAt` (line 298) | 1 | all | all | all | all | paper 1, 1 | yes |
| `lunar` (line 301) | 10 | all | all | 6 of 10 | 1 of 10 | paper 25, 21 | yes |

### `core/gfx.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `lists` (line 88) | 2 | all | all | all | all | paper 1, 1 | partly |
| `probeAgain` (line 140) | 1 | all | all | all | all | paper 1, 1 | yes |
| `t_spoiled` (line 142) | 1 | all | all | all | all | paper 1, 1 | yes |
| `probeSmall` (line 143) | 1 | all | all | all | all | paper 1, 1 | yes |
| `probeCut` (line 146) | 1 | all | all | all | all | paper 1, 1 | yes |
| `probeCover` (line 151) | 1 | all | all | all | all | paper 1, 1 | yes |

### `core/home.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `drawGallery` (line 38) | 10 | all | all | all | all | paper 3, 6 | yes |
| `lift` (line 47) | 1 | all | all | all | all | paper 20, 15 | yes |
| `keyGallery` (line 55) | 2 | all | all | none | none | paper 3, 21 | yes |
| `drawHome` (line 65) | 2 | all | all | all | all | paper 6, 21 | yes |
| `catIcon` (line 78) | 14 | 11 of 14 | 11 of 14 | 11 of 14 | 11 of 14 | paper 1, 8 | yes |
| `catAsk` (line 80) | 3 | all | 2 of 3 | 2 of 3 | 2 of 3 | paper 6, 3 | yes |
| `categories` (line 86) | 4 | all | all | all | all | paper 1, 8 | yes |
| `moveCat` (line 90) | 6 | all | all | all | all | paper 6, 3 | yes |
| `homeMenu` (line 97) | 6 | all | all | all | all | paper 2, 9 | yes |
| `drawOwn` (line 117) | 2 | all | all | all | all | paper 11, 17 | yes |
| `ownOpen` (line 120) | 1 | all | all | all | all | paper 4, 6 | yes |
| `ownDraw` (line 123) | 2 | all | all | 1 of 2 | 1 of 2 | paper 11, 17 | yes |
| `ownMenu` (line 128) | 12 | all | 11 of 12 | 11 of 12 | 11 of 12 | paper 2, 9 | yes |
| `ownKey` (line 134) | 1 | all | all | all | all | paper 1, 1 | yes |
| `drawQuick` (line 141) | 15 | all | all | all | all | paper 5, 6 | partly |
| `keyQuick` (line 152) | 4 | all | all | 3 of 4 | all | paper 1, 17 | partly |

### `core/lock.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `lists` (line 4) | 9 | all | all | 7 of 9 | 7 of 9 | paper 1, 9 | partly |
| `weatherLine` (line 7) | 2 | all | all | 1 of 2 | 1 of 2 | paper 26, 11 | yes |
| `eventRows` (line 14) | 1 | all | all | all | all | paper 1, 7 | yes |
| `todoPart` (line 24) | 3 | all | all | all | all | paper 4, 3 | yes |
| `newsPart` (line 25) | 1 | all | all | all | all | paper 2, 6 | yes |
| `eventsPart` (line 27) | 3 | all | all | all | all | paper 3, 19 | yes |
| `weatherBox` (line 33) | 5 | all | all | all | 4 of 5 | paper 2, 1 | yes |
| `faceTab` (line 41) | 1 | all | all | all | all | paper 18, 3 | yes |
| `allEvents` (line 58) | 5 | all | all | all | all | paper 1, 15 | yes |
| `timeWords` (line 67) | 24 | 23 of 24 | 23 of 24 | 23 of 24 | 21 of 24 | paper 13, 11 | yes |
| `headlines` (line 75) | 4 | all | 3 of 4 | 3 of 4 | 3 of 4 | paper 3, 18 | yes |
| `facePicture` (line 84) | 2 | all | all | all | all | paper 2, 10 | yes |

### `core/pet.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `lists` (line 6) | 339 | 333 of 339 | 331 of 339 | 331 of 339 | 324 of 339 | paper 8, 12 | not yet |

### `core/picture.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `lists` (line 83) | 8 | all | all | 1 of 8 | none | paper 35, 7 | partly |

### `core/reader.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `draw` (line 55) | 5 | all | 2 of 5 | 2 of 5 | 2 of 5 | paper 1, 1 | yes |

### `core/shell.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `searchKey` (line 9) | 17 | all | all | all | all | paper 2, 6 | partly |
| `miss` (line 60) | 1 | all | all | all | all | paper 2, 10 | not yet |
| `busy` (line 68) | 1 | none | none | none | none | none, see above | yes |
| `shot` (line 77) | 4 | all | all | all | all | paper 4, 13 | yes |
| `stop` (line 110) | 1 | none | none | none | none | none, see above | yes |
| `behind` (line 127) | 10 | 9 of 10 | 6 of 10 | 6 of 10 | 6 of 10 | paper 35, 15 | yes |
| `drawAlert` (line 145) | 3 | all | all | all | all | paper 2, 2 | yes |
| `drawCode` (line 148) | 5 | all | 3 of 5 | 1 of 5 | 1 of 5 | paper 19, 20 | yes |
| `cleanGlass` (line 177) | 1 | all | all | all | all | paper 1, 1 | yes |
| `x3_init` (line 190) | 5 | all | 3 of 5 | 1 of 5 | 1 of 5 | paper 1, 1 | partly |
| `x3_event` (line 248) | 4 | all | all | 2 of 4 | 2 of 4 | paper 20, 5 | yes |

### `core/start.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `lists` (line 6) | 7 | all | all | all | all | paper 1, 12 | partly |
| `found` (line 18) | 4 | all | all | all | all | paper 20, 21 | not yet |
| `drawLast` (line 27) | 4 | all | all | all | all | paper 6, 15 | not yet |
| `drawEmpty` (line 34) | 3 | all | all | all | all | paper 3, 20 | not yet |

### `core/sys.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `lists` (line 2) | 19 | all | all | all | all | paper 1, 16 | partly |
| `daysIn` (line 9) | 53 | all | all | all | 43 of 53 | paper 1, 15 | partly |
| `fmtTime` (line 33) | 2 | all | all | all | all | paper 1, 1 | yes |
| `fmtRange` (line 36) | 1 | all | all | all | all | paper 11, 2 | yes |
| `fmtRel` (line 40) | 3 | all | all | all | all | paper 1, 15 | yes |
| `fmtSpan` (line 41) | 5 | all | all | all | all | paper 1, 15 | yes |
| `fmtAgo` (line 42) | 3 | all | all | all | all | paper 1, 2 | yes |
| `fmtSize` (line 43) | 5 | all | all | all | all | paper 1, 5 | partly |
| `fmtTemp` (line 48) | 16 | all | all | all | all | paper 2, 6 | partly |
| `appBy` (line 49) | 24 | all | all | all | all | paper 2, 21 | partly |
| `homeApp` (line 64) | 6 | all | all | all | all | paper 6, 3 | yes |
| `catWrong` (line 70) | 3 | 2 of 3 | 1 of 3 | 1 of 3 | 1 of 3 | paper 36, 8 | yes |
| `readCat` (line 80) | 7 | all | all | all | all | paper 20, 3 | yes |
| `cityBy` (line 85) | 2 | all | all | all | 1 of 2 | paper 35, 20 | not yet |
| `loadSettings` (line 90) | 4 | all | all | all | all | paper 21, 2 | yes |
| `fileName` (line 164) | 1 | all | all | all | all | paper 17, 18 | yes |

### `core/ui.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `lists` (line 78) | 47 | all | all | 46 of 47 | 46 of 47 | paper 2, 2 | partly |
| `insert` (line 252) | 1 | all | all | none | all | paper 36, 10 | yes |
| `drawKeyboard` (line 272) | 9 | all | all | all | all | paper 4, 2 | yes |
| `finish` (line 289) | 1 | all | all | all | all | paper 11, 21 | yes |
| `keyKeyboard` (line 292) | 2 | all | all | all | all | paper 10, 8 | yes |
| `typedNav` (line 316) | 1 | all | all | all | all | paper 1, 1 | yes |
| `t_row` (line 317) | 1 | all | all | all | all | paper 1, 1 | yes |
| `t_menu` (line 318) | 1 | all | all | all | all | paper 1, 1 | yes |
| `t_text` (line 319) | 1 | all | all | all | all | paper 1, 1 | yes |
| `t_at` (line 322) | 1 | all | all | all | all | paper 1, 1 | yes |
| `drawModal` (line 335) | 8 | all | all | all | all | paper 2, 1 | yes |

### `core/update.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `lists` (line 38) | 17 | 16 of 17 | 9 of 17 | 9 of 17 | 9 of 17 | paper 2, 1 | partly |

### `core/welcome.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `hello` (line 8) | 1 | all | all | all | all | paper 36, 12 | not yet |
| `tryKeys` (line 10) | 12 | all | all | all | 11 of 12 | paper 2, 2 | not yet |
| `ready` (line 19) | 12 | 11 of 12 | 11 of 12 | 11 of 12 | 11 of 12 | paper 4, 1 | not yet |
| `drawWelcome` (line 23) | 9 | all | all | all | all | paper 1, 1 | not yet |

### `core/widgets.cpp`

| Part | Texts | Upright | Turned | Large | Dark | Picture | On the X3 |
|---|---|---|---|---|---|---|---|
| `events` (line 45) | 2 | all | all | all | all | paper 1, 7 | yes |
| `agenda` (line 49) | 6 | all | all | all | all | paper 4, 2 | yes |
| `weatherNow` (line 52) | 3 | all | all | all | all | paper 11, 15 | yes |
| `tasks` (line 60) | 4 | all | all | all | all | paper 4, 3 | yes |
| `findNext` (line 68) | 15 | all | all | all | 14 of 15 | paper 36, 14 | yes |
| `wWeather` (line 76) | 10 | all | all | all | 9 of 10 | paper 1, 21 | yes |
| `wNext` (line 91) | 1 | all | all | all | all | paper 1, 17 | yes |
| `wNews` (line 94) | 4 | all | 3 of 4 | 3 of 4 | 3 of 4 | paper 3, 18 | yes |
| `wTodo` (line 99) | 5 | all | all | all | all | paper 4, 3 | yes |
| `wNote` (line 131) | 3 | all | all | all | all | paper 2, 4 | yes |
| `wHabits` (line 133) | 4 | all | all | all | 3 of 4 | paper 1, 1 | yes |
| `wFocus` (line 134) | 3 | all | all | all | all | paper 36, 14 | yes |
| `wSun` (line 136) | 4 | all | all | all | all | paper 1, 15 | yes |
| `wBattery` (line 139) | 3 | all | all | all | all | paper 35, 9 | yes |
| `wPet` (line 142) | 2 | all | all | all | all | paper 5, 6 | not yet |
| `wPicture` (line 148) | 40 | all | all | 22 of 40 | 21 of 40 | paper 1, 3 | partly |
