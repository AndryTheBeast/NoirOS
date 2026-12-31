# Is this X3 locked? Asks the chip's own loader, and only asks: python tools/x3-check.py
# It restarts the X3 into its loader, reads the security flags and the fuses, and restarts it as usual. Its owner's OK first, each time.
# Only the three commands below can leave this file: none of them writes to the memory or to a fuse. Numbers and bits as in Espressif's esptool 5.7.0.
import struct, sys, time
import serial
from serial.tools import list_ports

SYNC, READ_REG, SECURITY = 0x08, 0x0A, 0x14
EFUSE = 0x60008800 + 0x2C  # word n of block 0 lies at EFUSE + 4 n
BITS = [  # word, first bit, how many, name, what it means when it is not nought
    (1, 11, 1, "DIS_USB_SERIAL_JTAG", "USB is switched off for good"),
    (1, 9, 1, "DIS_USB_JTAG", "no debugging over USB"),
    (1, 12, 1, "DIS_FORCE_DOWNLOAD", "running software can't start the loader"),
    (1, 16, 3, "SOFT_DIS_JTAG", "debugging switched off by software"),
    (1, 19, 1, "DIS_PAD_JTAG", "no debugging over the pins"),
    (2, 18, 3, "SPI_BOOT_CRYPT_CNT", "the memory is encrypted when an odd number of bits is set"),
    (3, 20, 1, "SECURE_BOOT_EN", "only signed firmware starts: LOCKED"),
    (4, 0, 1, "DIS_DOWNLOAD_MODE", "no loader at all: LOCKED"),
    (4, 4, 1, "DIS_USB_SERIAL_JTAG_DOWNLOAD_MODE", "no loader over USB: LOCKED"),
    (4, 5, 1, "ENABLE_SECURITY_DOWNLOAD", "the loader can't read the memory: no backup possible"),
    (4, 14, 16, "SECURE_VERSION", "older firmware may be refused"),
]


class Loader:
    def __init__(self, name):
        self.p = serial.serial_for_url(name, do_not_open=True, exclusive=True)
        self.p.baudrate, self.p.timeout, self.p.write_timeout = 115200, 0.1, 3
        self.p.rts = self.p.dtr = False  # both up before it opens, or opening it alone restarts the chip
        self.p.open()

    def lines(self, dtr=None, rts=None):
        if dtr is not None:
            self.p.setDTR(dtr)
        if rts is not None:
            self.p.setRTS(rts)
            self.p.setDTR(self.p.dtr)  # Windows passes DTR on only together with RTS

    def into(self):  # into the loader, over the chip's own USB
        for d, r, wait in [(None, False, 0), (False, None, 0.1), (True, None, 0), (None, False, 0.1), (None, True, 0), (False, None, 0), (None, True, 0.1), (False, None, 0), (None, False, 0)]:
            self.lines(d, r)
            time.sleep(wait)

    def out(self):  # and back to what it does by itself
        self.lines(rts=True)
        time.sleep(0.2)
        self.lines(rts=False)
        time.sleep(0.2)

    def frame(self, until):
        got, inside = bytearray(), False
        while time.time() < until:
            b = self.p.read(1)
            if not b:
                continue
            if b == b"\xc0":
                if inside and got:
                    return bytes(got).replace(b"\xdb\xdc", b"\xc0").replace(b"\xdb\xdd", b"\xdb")
                inside, got = True, bytearray()
            elif inside:
                got += b
        return None

    def ask(self, cmd, data=b"", wait=3.0):
        assert cmd in (SYNC, READ_REG, SECURITY)
        out = struct.pack("<BBHI", 0, cmd, len(data), 0) + data
        self.p.write(b"\xc0" + out.replace(b"\xdb", b"\xdb\xdd").replace(b"\xc0", b"\xdb\xdc") + b"\xc0")
        until = time.time() + wait
        while (f := self.frame(until)) is not None:
            if len(f) >= 8 and f[0] == 1 and f[1] == cmd:
                return struct.unpack("<I", f[4:8])[0], f[8:]
        return None

    def sync(self):
        for _ in range(8):
            self.p.reset_input_buffer()
            if self.ask(SYNC, b"\x07\x07\x12\x20" + 32 * b"\x55", 0.5):
                time.sleep(0.2)
                self.p.reset_input_buffer()
                return True
        return False


def main():
    found = [p.device for p in list_ports.comports() if (p.vid, p.pid) == (0x303A, 0x1001)]
    if len(found) != 1:
        sys.exit(f"{len(found)} chips of this kind on USB; it has to be exactly one")
    x = Loader(found[0])
    print("port", found[0])
    try:
        x.into()
        if not x.sync():
            sys.exit("the loader does not answer (nothing was changed)")
        print("the loader answers over USB")
        r = x.ask(SECURITY)
        if r and len(r[1]) >= 14 and r[1][-4 if len(r[1]) % 4 == 0 else -2] == 0:
            flags = struct.unpack("<I", r[1][:4])[0]
            print(f"security flags 0x{flags:08x}, encryption count {r[1][4]}, chip {struct.unpack('<I', r[1][12:16])[0] if len(r[1]) >= 20 else '?'} (5 is the ESP32-C3), {len(r[1])} bytes")
        else:
            print("no answer about security:", r and r[1].hex())
        words = []
        for i in range(6):
            r = x.ask(READ_REG, struct.pack("<I", EFUSE + 4 * i))
            if not r or r[1][:1] != b"\0":
                print("fuses can't be read:", r)
                break
            words.append(r[0])
        else:
            print("fuses", " ".join(f"{w:08x}" for w in words))
            for w, at, n, name, means in BITS:
                v = words[w] >> at & (1 << n) - 1
                print(f"  {name:34} {v}" + (f"   {means}" if v else ""))
    finally:
        x.out()
        x.p.close()
        print("restarted as usual")


main()
