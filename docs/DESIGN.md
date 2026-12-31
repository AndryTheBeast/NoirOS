# How it looks, and why

One OS, one look. Every screen is made of the parts in `core/ui.h`; nothing is rebuilt inside an app. The numbers below are in
pixels of the glass (about 259 to the inch, so 24 px are 2.4 mm).

## The glass
| | Upright | Turned |
|---|---|---|
| Size | 528 × 792 | 734 × 528 for the page, the key strip beside it |
| Top line | 58 high, a 2 px line under it | the same |
| Page | between 58 and 734 | between 58 and 528 |
| Key strip | 58 thick, along the front keys | the same strip of the same glass, 58 thick |

The page stands in black and white: one bit a pixel. Only pictures have grays, the four true ones of the glass and fine dots between them.

## Steps
- Sides of the page 24. Gaps 6, 12, 24, 36 and nothing in between.
- Corners 14 (cards, tiles, sheets), 10 (the black bar in a list), 6 (small things).
- Inside a card 18 on every side.
- Rows: 57 high with one line, 88 with two; with large text 64 and 100. Icon at 24, 36 wide; words at 78. A dotted line between two rows, none beside the black bar.

## The logo
Day and night: an N in a square, light on the left where night has come, dark on the right where day still is. What is dark in one half is light in the other, half a turn away. `logo()` in `core/ui.cpp` draws it
from its measures at any size, dot by dot (rim 8, corner 28, the letter 26 from the edge, of 120); `brand()` puts the name under it: **Noir** in bold, OS in thin letters. It stands on the About page and on the
first page of all. Nothing is put beside it, it is never turned over, and never smaller than 24.

## Letters
Lato, three cuts, drawn for this glass at fixed sizes. Titles bold; a row's name is bold only where something stands under it, regular
where it stands alone. What is read has four sizes of its own (Settings → Display → Text when reading).

**Heights.** All digits and capitals stand on one line and reach up to one line, to the dot; small letters have their own line. Between two digits the colon
stands in the middle of their height (Lato's own sits low, for sentences). `tests/letters.js` draws every letter in every size and measures its dots.
**Sentences of the system** stand in the middle, or on the left in lines of about one length (`A_EVEN`): neither ends in one lonely word. What the owner or the web wrote runs as it comes.
**One column, one size.** What stands under one another as equals (names of facts, captions, days) has one size of letters; if one of them doesn't fit, it gets a shorter word, or all of them get smaller. The regular 20 is only for a word that
finds no other place, and nothing falls into the small bold of the icons' names.
**Signs.** 87% without a space, 15° without a letter behind it, curved apostrophes and quotation marks, – between two times. A message at the foot has no full stop; a sentence on a page has one.

**The OS's own words are never cut.** They get a smaller size, a second line, or shorter words. What the owner or the web wrote goes on in a second line; a list of headlines gives each as many lines as it needs.

## Black
- **Black is chosen** in a list, **black is on** in the quick settings. A double frame is what is chosen among tiles and widgets, so that both can be true at once.
- A menu lies on the page as a sheet. The page behind it goes pale (every second dot), so that one still sees where one is.
- Two themes: Paper (black on white) and Ink (white on black). Pictures are never turned to their negative.

## The top line
The page's name on a black tab at the left, the battery at the right, and the clock **in the middle of what is left between them**.
So it moves with the name, with the percentage (Settings → Battery) and with the small arrows while something is fetched. It is not
shown on Home when a clock widget is in sight. The battery's lightning stands inside it, white where the charge covers it, and the
charge never cuts it in two. Nothing else moves when charging begins.

## The key strip
- Four places, one for each front key. **Drawings only, never words**, all of one size (28), the same strip upright and turned: it never grows and never moves on the glass, only the drawings turn.
- Three small dots under a drawing: holding this key does more.
- The arrows point where the black bar goes: up and down in a list, left and right among tiles.
- One word has one drawing everywhere (`BARWORD` in `core/ui.cpp`, shown in `pictures/bar-icons-legend.png`). A test sees to it.
- A line stands only between two places that hold something.

## Icons
On a grid: every line, gap and radius falls on whole pixels at 28, 36, 48, 72 and 96. No two lines run together, no speck is left
inside. Home's icons are 72 with the name under them and nothing else. Some are alive: the weather, the day's number, the hands of
the clock, what is due, the habits' ring. What needs more words is a widget, and the owner chooses it.

## Two halves
Turned, a page with a drawing and words is two halves with a thin line between them, 24 clear on both sides of it, and each half stands in its own middle: also when there is little in it.

## Moving things
On this glass a step takes half a second, so an animation is a few still pictures that each look finished: three for the start, and three before the last picture when it is switched off.
The caret stands in the gap between two letters, never on one of them.
The Companion's pictures have true grays; its room keeps still, only the animal moves.

## Settings
Four headings with three groups each: **Connections** (Network, Keyboard, Memory card), **Look** (Display, Home screen, Lock screen), **Your day** (News, City and time, Reminders),
**The X3** (Keys, Battery, System). What a thing is set to stands beside it. A line stands in one place only: where one would look first, never at the end of the list. A thing that is not
one of the twelve goes into one of them; a thirteenth would break the grid. Files the system needs stay hidden unless asked for.

The owner chooses how they stand there, like in most apps by holding OK: a list under its headings (as at first), tiles, or chapters, which show the four headings first. The order is the
same in all three, and going from one to the other stays at the same place. `tests/settings.js` walks through all of it.

## Refreshing
Only what changed moves, and quickly. A quiet clean pass after a number of quick ones (Settings → Display → Clean the glass). The
flash comes at the start, each time it locks (so nothing of the last page stays for the night), and when nobody knows what the glass holds.

## How it is measured
`tests/lib.js` looks at every screen the tests come by and wants to see: every centred thing in the middle of its box by its ink (one
pixel at most, where the sum is odd); equal gaps in every row and column; no two texts closer than 6; nothing nearer than 5 to a
frame or 7 to a line; one letter size among neighbours; no word of the OS cut; no icon without a drawing; in the strip no word;
nothing nearer than 5 to a line that stands, nothing half under the strip, one size in one column, no word in the smallest letters. `docs/AUDIT.md` lists every part of the system with what was measured.
`node tools/measure.js` gives the numbers for a report.
