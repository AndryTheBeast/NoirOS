# Walks through our system on a connected X3 by pressing keys over the cable, and keeps each page, how long it took, faults and memory.
#   python device/tour.py FOLDER "ok wait1 right*3 ok back!"      keys as in talk.py, *N repeats, waitN is N seconds, + keeps no page
import json, sys, time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
import talk


def info(p, wait=6):
    p.write(b"i\n")
    for l in talk.lines(p, wait):
        if l.startswith('{"panel"'):
            return json.loads(l)
        if l:
            print("      X3:", l, flush=True)
    return None


def main():
    to, p, n = Path(sys.argv[1]), talk.port(), 0
    to.mkdir(parents=True, exist_ok=True)
    was = info(p) or sys.exit("no answer")
    for k in [x for w in sys.argv[2].split() for x in ([w.split("*")[0]] * int(w.split("*")[1]) if "*" in w else [w])]:
        if k.startswith("wait"):
            time.sleep(float(k[4:]))
            continue
        keep, k = not k.startswith("+"), k.lstrip("+")
        t = time.time()
        p.write(b"k%d%d\n" % (talk.KEY[k.rstrip("!")], 1 if k.endswith("!") else 0))
        now = info(p)  # it answers when the page stands
        took = time.time() - t
        while now and now["shows"] == was["shows"] and time.time() - t < 0.6:
            now, took = info(p), time.time() - t
        if not now:
            sys.exit(f"after {k}: no answer")
        line = f"{k:7s} {'drawn ' + str(now['shows'] - was['shows']) if now['shows'] != was['shows'] else 'nothing':8s} {took * 1000:5.0f} ms  free {now['free']} least {now['least']} faults {now['faults']}/{now['i2c']} open {now['open']}"
        if keep:
            n += 1
            talk.bmp(talk.page(p), to / f"{n:03d}.bmp")
            line = f"{n:03d}  " + line
        print(line, flush=True)
        was = now
    p.close()


main()
