# Talks to our OS on the X3: over Wi-Fi while Remote testing is on (device/air.py), else over the cable. It never restarts the X3, and it writes
# nothing to it: it asks, and it presses keys.
#   python device/talk.py info             how it is: voltages of the keys, battery, motion sensor, memory
#   python device/talk.py page FILE.bmp    the page as it stands, dot by dot
#   python device/talk.py keys "down down ok back! wait2"    keys, ! is held, waitN is N seconds
#   python device/talk.py motion           what the motion sensor says about itself
#   python device/talk.py gauge            all that the battery's gauge says, by its registers
#   python device/talk.py wires            which parts answer on the X3's two wires (I2C)
#   python device/talk.py heard            what happened on the Bluetooth line lately (from the first time on also what the keys said)
#   python device/talk.py log              the last things the X3 said, and what was asked over Wi-Fi
#   python device/talk.py rest SECONDS     Wi-Fi lets go for so long, so that Bluetooth has the memory; then it comes back (over Wi-Fi only)
#   python device/talk.py listen [SECONDS]
import json, os, struct, sys, time

KEY = {"back": 0, "ok": 1, "left": 2, "right": 3, "up": 4, "down": 5, "power": 6}


def port():  # the X3, whichever way it answers
    way = os.environ.get("X3", "")
    if way != "cable":
        import air
        try:
            p = air.line()
        except OSError:
            p = None
        if p or way == "air":
            return p or sys.exit("no X3 over Wi-Fi: Remote testing is off, or it is in another network")
    return cable()


def cable():
    import serial
    from serial.tools import list_ports
    found = [p.device for p in list_ports.comports() if p.vid == 0x303A]
    if not found:
        sys.exit("no X3 on the cable (asleep, it is gone from USB: press Power)")
    p = serial.serial_for_url(found[0], do_not_open=True, exclusive=True)
    p.baudrate, p.timeout, p.write_timeout = 115200, 0.2, 3
    p.rts = p.dtr = False  # both up before it opens, or opening it alone restarts the chip
    p.open()
    return p


def lines(p, seconds):
    end, rest = time.time() + seconds, b""
    while time.time() < end:
        rest += p.read(4096)
        *whole, rest = rest.split(b"\n")
        for w in whole:
            yield w.decode("latin1").rstrip("\r")


def info(p):
    p.write(b"i\n")
    for l in lines(p, 5):
        if l.startswith('{"panel"'):
            return json.loads(l)
    sys.exit("no answer")


def page(p):
    p.write(b"s\n")
    rows, on = [], False
    for l in lines(p, 20):
        if l == "<page":
            on, rows = True, []
        elif l == "page>":
            break
        elif on and len(l) == 132:
            rows.append(bytes.fromhex(l))
    if len(rows) != 792:
        sys.exit(f"only {len(rows)} of 792 rows came")
    return rows


def bmp(rows, name):
    data = b"".join(bytes(255 - b for b in r) + b"\0\0" for r in reversed(rows))
    head = struct.pack("<2sIHHIIiiHHIIiiII", b"BM", 62 + len(data), 0, 0, 62, 40, 528, 792, 1, 1, 0, len(data), 10200, 10200, 2, 2)
    open(name, "wb").write(head + b"\0\0\0\0\xff\xff\xff\0" + data)


def watch(open_, seconds, log, ask=10):  # restarts the X3 once and hears all it says, over one line that stays open: opening it anew might restart it
    import serial
    begin, out = time.time(), open(log, "w", encoding="utf8")

    def say(text):
        l = f"{time.time() - begin:6.1f} s  {text}"
        print(l, flush=True)
        out.write(l + "\n")
        out.flush()

    p, rest, asked = open_(), b"", 0
    p.rts = True  # the chip's own cable part takes that for the reset key, as esptool does
    p.dtr = p.dtr  # Windows' own driver sends the one only together with the other
    time.sleep(0.2)
    p.rts = False
    p.dtr = p.dtr
    while time.time() - begin < seconds:
        try:
            if time.time() - begin - asked > ask:
                asked = time.time() - begin
                p.write(b"i\n")
            rest += p.read(4096)
        except (serial.SerialException, OSError) as e:
            say(f"the line broke ({type(e).__name__}): the X3 restarted or fell asleep")
            try:
                p.close()
            except Exception:
                pass
            p = None
            while p is None and time.time() - begin < seconds:
                time.sleep(0.2)
                try:
                    p = open_()
                    say("the line is back")
                except (serial.SerialException, OSError, SystemExit):
                    p = None
            if p is None:
                break
        *whole, rest = rest.split(b"\n")
        for w in whole:
            say(w.decode("latin1").rstrip("\r"))
    if p:
        p.close()
    out.close()


def main():
    what = sys.argv[1] if len(sys.argv) > 1 else "info"
    p = port()
    if what == "info":
        print(json.dumps(info(p), indent=1))
    elif what == "page":
        bmp(page(p), sys.argv[2])
        print(sys.argv[2])
    elif what == "keys":
        for k in sys.argv[2].split():
            if k.startswith("wait"):
                time.sleep(float(k[4:]))
                continue
            p.write(b"k%d%d\n" % (KEY[k.rstrip("!")], 1 if k.endswith("!") else 0))
            time.sleep(0.8)
    elif what in ("gauge", "wires"):
        p.write(what[:1].encode() + b"\n")
        print(next((l for l in lines(p, 8) if l.startswith('{"' + what)), "no answer"))
    elif what == "motion":
        p.write(b"m\n")
        print(next((l for l in lines(p, 5) if l.startswith("motion")), "no answer"))
    elif what == "heard":
        kept, head = {}, ""
        for _ in range(4):  # the cable may lose a line: ask again until each one is here
            p.write(b"b\n")
            for l in lines(p, 6):
                if l.startswith("<heard"):
                    head = l
                elif l == "heard>":
                    break
                elif l[:1].isdigit() and len(l.split()) >= 7:
                    kept[int(l.split()[0])] = l
            if head and kept and len(kept) >= max(kept) - min(kept) + 1:
                break
        print(head or "no answer")
        print("\n".join(kept[k] for k in sorted(kept)))
    elif what == "log":
        p.write(b"l\n")
        on = False
        for l in lines(p, 6):
            if l == "log>":
                break
            if on:
                print(l)
            on = on or l.startswith("<log")
    elif what == "rest":
        p.write(b"x%d\n" % int(sys.argv[2]))
        print(next((l for l in lines(p, 5) if l.startswith("back in")), "no answer"))
    elif what == "listen":
        for l in lines(p, float(sys.argv[2]) if len(sys.argv) > 2 else 10):
            print(l)
    p.close()


if __name__ == "__main__":
    main()
