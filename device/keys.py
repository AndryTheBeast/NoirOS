# Listens while somebody presses the keys of the X3: the voltage of each press, and what page it led to.  python device/keys.py [SECONDS] [FOLDER]
import json, sys, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import talk

seconds, to = float(sys.argv[1]) if len(sys.argv) > 1 else 90, Path(sys.argv[2] if len(sys.argv) > 2 else "build/keys")
to.mkdir(parents=True, exist_ok=True)
begin, p, rest, was, shows, quiet, n = time.time(), talk.port(), b"", None, None, 0, 0
print("listening", flush=True)
while time.time() - begin < seconds:
    p.write(b"i\n")
    end, got = time.time() + 1.5, None
    while time.time() < end and got is None:
        rest += p.read(p.in_waiting or 1)
        *whole, rest = rest.split(b"\n")
        for w in whole:
            l = w.decode("latin1").strip()
            if l.startswith('{"panel"'):
                got = json.loads(l)
            elif l:
                print(f"{time.time() - begin:5.1f} s  {l}", flush=True)
    if not got:
        continue
    now = (got["front"], got["side"], got["power"])
    if max(got["front"], got["side"]) < 4000 or min(got["front"], got["side"]) < 4000 or got["power"]:
        print(f"{time.time() - begin:5.1f} s  front {now[0]:4d}  side {now[1]:4d}  power {now[2]}", flush=True)
        quiet = 0
    if shows is not None and got["shows"] != shows:
        quiet = 1
        print(f"{time.time() - begin:5.1f} s  drawn {got['shows'] - shows}, faults {got['faults']}, free {got['free']}", flush=True)
    elif quiet:
        quiet += 1
        if quiet == 4:  # it stands: what does it show?
            n, quiet = n + 1, 0
            f = to / f"{n:02d}.bmp"
            talk.bmp(talk.page(p), f)
            print(f"{time.time() - begin:5.1f} s  page {f}", flush=True)
    shows = got["shows"]
    time.sleep(0.03)
print(json.dumps(got))
p.close()
