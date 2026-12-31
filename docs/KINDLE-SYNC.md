# Kindle sync: a note for later

**Decided on 30 December 2026: this is one of the last features. The X3's own OS comes first, complete, tested and stable.**

What is wanted: the Kindle (KindleOS) is the comfortable place to plan the day; the X3 is always at hand, shows it all, and can make and change it too. Notes, tasks, events, drawings, backgrounds and more, over the home Wi-Fi, whenever both are awake.

## What KindleOS has already (read on 30 December 2026, nothing changed there)

- **Known Kindles** (`kernel/peers.go`): two devices pair once with a 6-digit PIN on the Receive screen (`POST /drop/pair {id, name, key, addr}`). Afterwards each proves itself with a 256-bit key (`X-Peer`, `X-Peer-Key`, `X-Peer-Port`); `GET /peer/hello?id=&nonce=` answers an HMAC-SHA256, so a device is found again after its address changed. The listener is on port 8021, on the Wi-Fi address only, and open while a device is known.
- That door takes single things: `/peer/note`, `/peer/file`, `/peer/recipe`, `/peer/share`. It never gives a list of what is there, so **fetching** notes, events and drawings is what is missing.
- **Shared lists** (`kernel/share.go`): one To-Do list in step on both sides, task by task, the last change wins, deleted ones kept as marks for 30 days. Up to 4 MB in one JSON: too much for the X3's memory, which reads in pieces.
- **Markdown folder sync** (`kernel/mdsync.go`): how a change on both sides is told apart for notes, and that nothing is lost.
- Notes are in kv `notes/items`, tasks in `todo/items`, events in `calendar/events`, subscribed ones in `calendar/feedEvents` (one entry per day, read only). Drawings can be written as SVG. The addresses under `/api` are not reachable from the network, and should stay so.

## What it will need

1. On KindleOS: a new, small door for a paired X3 (list what changed since a mark, one thing at a time, in pieces of a few KB; pictures already turned into the X3's size and four grays), and taking changes back with the same rules as the shared lists.
2. On the X3: pairing with the PIN, the sync itself, and what to do when both sides changed.
3. A prompt for the KindleOS session, written when the X3's side is designed.

Still to read then: the exact fields of `notes/items`, `todo/items` and `calendar/events`, how Sketch and the backgrounds are stored, and the Kids profile and app lock (what a locked app must not give away).
