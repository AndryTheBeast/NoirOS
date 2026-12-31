# Puts our firmware on the X3, beside the stock firmware, which stays whole.
#   python device/install.py rehearse     the same on a copy of the backup, started in the chip's emulator with the X3's own bootloader
#   python device/install.py rehearse-write   the writing below, with the real tool, into that copy: the emulator plays an X3 that waits for it
#   python device/install.py write COM7   the real thing. It changes what the X3 starts: only when its owner wants that
# Written are two things: app0 (0x10000, where a spare copy of the stock firmware lies) and one of the two start records (otadata). Never the
# bootloader, never the table, never app1, nvs or spiffs. The new record says "new": if our firmware does not say it is well, the X3's
# next start goes back to the stock firmware by itself.
import hashlib, os, re, struct, subprocess, sys, tempfile, time, zlib
from pathlib import Path

HERE, ESP = Path(__file__).resolve().parent, Path(os.environ.get("X3_ESP", Path.home() / "esp"))
WORK = ESP / os.environ.get("X3_WORK", "x3")  # where tools/port.js built it
KEEP = 64 * 1024  # our settings, at the end of app0 (port/x3/main/store.cpp)
WANT = {"nvs": (0x9000, 0x5000), "otadata": (0xE000, 0x2000), "app0": (0x10000, 0x770000), "app1": (0x780000, 0x770000)}
BACKUP = "4920c66778f88db6b8627761f4806fe27a680523cded36b7919931637a05e716"


def table(raw):
    out = {}
    for i in range(0, len(raw) - 31, 32):
        if raw[i : i + 2] != b"\xaa\x50":
            break
        at, size = struct.unpack_from("<II", raw, i + 4)
        out[raw[i + 12 : i + 28].rstrip(b"\0").decode()] = (at, size)
    return out


def records(raw):  # the two start records: (number, state) or None
    out = []
    for i in (0, 0x1000):
        seq, state, crc = struct.unpack_from("<I20xII", raw, i)
        out.append((seq, state) if seq != 0xFFFFFFFF and crc == zlib.crc32(struct.pack("<I", seq), 0xFFFFFFFF) else None)
    return out


def ours(head):  # what an image says about itself
    return head[0x20:0x24] == b"\x32\x54\xcd\xab" and head[0x50:0x70].rstrip(b"\0") == b"x3"


def plan(read, image):  # what to write where. Whatever is not exactly as expected ends it here
    t = table(read(0x8000, 0xC00))
    for name, place in WANT.items():
        if t.get(name) != place:
            sys.exit(f"this X3 is divided differently: {name} is {t.get(name)}, not {place}. Nothing was written")
    both = records(read(0xE000, 0x2000))
    good = [r for r in both if r and r[1] not in (3, 4)]
    if not good:
        sys.exit("no start record that counts. Nothing was written")
    if max(good)[0] % 2 and not ours(read(WANT["app0"][0], 0x100)):
        sys.exit("the X3 starts from app0, the place our firmware would take, and what lies there is not ours. Nothing was written")
    stock = [r for r in good if r[0] % 2 == 0]
    if not stock:
        sys.exit("no start record for the stock firmware to come back to. Nothing was written")
    now = max(stock)
    if image[0] != 0xE9 or not ours(image) or struct.unpack_from("<H", image, 12)[0] != 5 or len(image) > WANT["app0"][1] - KEEP:
        sys.exit("that is no firmware for this chip")
    if read(WANT["app1"][0], 1) != b"\xe9":
        sys.exit("there is no stock firmware in app1 to come back to. Nothing was written")
    new = max(r[0] for r in both if r) + 1  # app0 has the odd numbers
    new += 1 - new % 2
    which = 0 if both[1] == now else 1  # the stock firmware's record stays
    record = struct.pack("<I20sII", new, b"\xff" * 20, 0, zlib.crc32(struct.pack("<I", new), 0xFFFFFFFF)).ljust(0x1000, b"\xff")
    return [(WANT["app0"][0], image), (0xE000 + 0x1000 * which, record)]


def qemu(flash, seconds, until=None):
    exe = next((ESP / "tools/tools/qemu-riscv32").glob("*/qemu/bin/qemu-system-riscv32.exe"))
    log = Path(tempfile.mkdtemp()) / "serial.txt"
    p = subprocess.Popen([str(exe), "-display", "none", "-monitor", "none", "-serial", f"file:{log}", "-machine", "esp32c3", "-drive", f"file={flash},if=mtd,format=raw", "-no-reboot", "-global", "driver=timer.esp32c3.timg,property=wdt_disable,value=true"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    end = time.time() + seconds
    while time.time() < end and p.poll() is None and not (until and log.exists() and until in log.read_bytes()):
        time.sleep(0.3)
    p.kill()
    p.wait()
    text = log.read_bytes().decode("latin1")
    log.unlink()
    log.parent.rmdir()
    return text


def rehearse():
    stock = (HERE / "backup/x3-stock-1.bin").read_bytes()
    assert hashlib.sha256(stock).hexdigest() == BACKUP, "the backup is not what it was"
    image, copy = (WORK / "build-emulator/x3.bin").read_bytes(), HERE / "backup/rehearsal.bin"  # it holds the owner's Wi-Fi password too: it stays in backup, and goes when this ends
    flash, ok = bytearray(stock), []

    def say(what, good, more=""):
        ok.append(good)
        print(("good   " if good else "NOT GOOD   ") + what, more)

    def install(f):
        for at, data in plan(lambda a, n: bytes(f[a : a + n]), image):
            f[at : at + len(data)] = data

    try:
        install(flash)
        say("app1, nvs, spiffs, table and bootloader are untouched", all(flash[a:b] == stock[a:b] for a, b in [(0, 0xE000), (0x780000, 0x1000000)]))
        say("the place for settings is empty", stock[0x770000:0x780000] == b"\xff" * KEEP)
        copy.write_bytes(flash)
        a = qemu(copy, 60, b"\ndone: ")
        say("the X3's own bootloader starts our firmware", "runs from app0 at 0x10000" in a, " | ".join(re.findall(r"^(?:start|runs|settings|card).*", a, re.M)) or a[-600:])
        flash = bytearray(copy.read_bytes())
        say("it is on trial", max(filter(None, records(flash[0xE000:0x10000])))[1] == 1, records(flash[0xE000:0x10000]))
        b = qemu(copy, 12)
        flash = bytearray(copy.read_bytes())
        r = records(flash[0xE000:0x10000])
        say("started again without a word from it: back to the stock firmware", "runs from" not in b and max(filter(None, r))[1] == 4, r)
        c = qemu(copy, 12)
        say("and it stays there", "runs from" not in c, repr((c or "")[-160:]))
        for first, what in (((7, 1), "while the first try still stands in the record"), ((7, 2), "when an older one of ours is at home there")):
            f = bytearray(stock)
            f[0x10000 : 0x10000 + len(image)] = image
            f[0xE000:0xF000] = struct.pack("<I20sII", first[0], b"\xff" * 20, first[1], zlib.crc32(struct.pack("<I", first[0]), 0xFFFFFFFF)).ljust(0x1000, b"\xff")
            install(f)
            say("a new one goes in " + what, records(f[0xE000:0x10000]) == [(9, 0), (6, 2)] and f[0x780000:] == stock[0x780000:], records(f[0xE000:0x10000]))
        f = bytearray(stock)
        f[0xE000:0xF000] = struct.pack("<I20sII", 7, b"\xff" * 20, 2, zlib.crc32(struct.pack("<I", 7), 0xFFFFFFFF)).ljust(0x1000, b"\xff")
        try:
            install(f)
            say("the stock firmware in app0 is not written over while it is in use", False)
        except SystemExit as e:
            say("the stock firmware in app0 is not written over while it is in use", "not ours" in str(e))
        flash = bytearray(copy.read_bytes())
        install(flash)
        copy.write_bytes(flash)
        d = qemu(copy, 60, b"\ndone: ")
        flash = bytearray(copy.read_bytes())
        say("installed once more, and this time it says it is well", "says it is well" in d and max(filter(None, records(flash[0xE000:0x10000])))[1] == 2, records(flash[0xE000:0x10000]))
        e = qemu(copy, 60, b"\ndone: ")
        say("now it stays", "runs from app0" in e, " | ".join(re.findall(r"^(?:start|runs).*", e, re.M)))
        flash = bytearray(copy.read_bytes())
        say("the stock firmware and its settings are as they were", flash[0x9000:0xE000] == stock[0x9000:0xE000] and flash[0x780000:0xEF0000] == stock[0x780000:0xEF0000])
    finally:
        copy.unlink(missing_ok=True)
    print("the rehearsal went well" if all(ok) else "SOMETHING IS WRONG")
    return 0 if all(ok) else 1


def esptool(port, *a):
    sep = HERE / "esptool"
    env = {**os.environ, "PYTHONPATH": f"{sep / 'lib'};{sep / 'src/esptool-5.7.0'}", "PYTHONUTF8": "1"}
    r = subprocess.run([sys.executable, "-u", "-m", "esptool", "--chip", "esp32c3", "--port", port, *a], env=env, capture_output=True, text=True, encoding="utf8")
    if r.returncode:
        sys.exit("esptool: " + (r.stdout + r.stderr)[-1500:])
    return r.stdout


def rehearse_write():
    stock, copy = (HERE / "backup/x3-stock-1.bin").read_bytes(), HERE / "backup/rehearsal-write.bin"
    exe = next((ESP / "tools/tools/qemu-riscv32").glob("*/qemu/bin/qemu-system-riscv32.exe"))
    copy.write_bytes(stock)
    p = subprocess.Popen([str(exe), "-display", "none", "-monitor", "none", "-machine", "esp32c3", "-drive", f"file={copy},if=mtd,format=raw", "-global", "driver=esp32c3.gpio,property=strap_mode,value=0x02", "-global", "driver=timer.esp32c3.timg,property=wdt_disable,value=true", "-serial", "tcp:127.0.0.1:5555,server,nowait"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        time.sleep(2)
        write("socket://127.0.0.1:5555")
        p.kill()
        p.wait()
        got, image = copy.read_bytes(), (WORK / "build/x3.bin").read_bytes()
        end = 0x10000 + (len(image) + 0xFFF & ~0xFFF)
        good = got[0x10000 : 0x10000 + len(image)] == image and got[end:] == stock[end:] and got[:0xE000] == stock[:0xE000]
        r = records(got[0xE000:0x10000])
        print("start records", r, "| the firmware is there, and nothing else changed:", good)
        return 0 if good and r == [(7, 0), (6, 2)] else 1
    finally:
        p.kill()
        p.wait()
        copy.unlink(missing_ok=True)


def write(port):
    for n in ("1", "2"):
        if hashlib.sha256((HERE / f"backup/x3-stock-{n}.bin").read_bytes()).hexdigest() != BACKUP:
            sys.exit("the backup is not what it was. Nothing was written")
    image, tmp = (WORK / "build/x3.bin").read_bytes(), Path(tempfile.mkdtemp())
    first = ["--before", "no-reset"] if "://" in port else []
    s = esptool(port, *first, "--after", "no-reset", "get-security-info")
    if not re.search(r"Flags: 0x0+ ", s + " ") or not re.search(r"Secure Boot: *Disabled", s) or not re.search(r"Flash Encryption: *Disabled", s):
        sys.exit("this X3 may be locked. Nothing was written:\n" + s)

    def read(at, n):
        f = tmp / "part.bin"
        a, z = at & ~0xFFF, (at + n + 0xFFF) & ~0xFFF
        esptool(port, "--before", "no-reset", "--after", "no-reset", "read-flash", hex(a), hex(z - a), str(f))
        d = f.read_bytes()[at - a : at - a + n]
        f.unlink()
        return d

    print("start records before:", records(read(0xE000, 0x2000)))  # (number, state): 0 new, 1 on trial, 2 good, 3 bad, 4 gone back
    steps = plan(read, image)
    for at, data in steps:  # first the firmware, and only when all of it is there the record that starts it
        f = tmp / "new.bin"
        f.write_bytes(data)
        esptool(port, "--before", "no-reset", "--after", "no-reset", "write-flash", "--flash-mode", "keep", "--flash-freq", "keep", "--flash-size", "keep", hex(at), str(f))
        esptool(port, "--before", "no-reset", "--after", "no-reset", "verify-flash", hex(at), str(f))  # ends it all if one byte differs
        print("written and compared:", len(data), "bytes at", hex(at))
        f.unlink()
    tmp.rmdir()
    print("written. Three crashes, a restart before five keys were pressed, or Back held at the start: the stock firmware is back")
    if "://" in port:
        return esptool(port, "--before", "no-reset", "--after", "hard-reset", "flash-id") and None
    import talk

    log = HERE.parent / "build/last-start.txt"
    log.parent.mkdir(exist_ok=True)
    talk.watch(talk.cable, 95, log)


if __name__ == "__main__":
    if sys.argv[1:] == ["rehearse"]:
        sys.exit(rehearse())
    if sys.argv[1:] == ["rehearse-write"]:
        sys.exit(rehearse_write())
    if len(sys.argv) == 3 and sys.argv[1] == "write":
        sys.exit(write(sys.argv[2]))
    print(__doc__ or "rehearse, or write PORT")
