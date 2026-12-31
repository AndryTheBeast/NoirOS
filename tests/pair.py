# The computer's side of the pairing (device/air.py pair) on a cable that loses bytes, and what it keeps. python tests/pair.py: one line for each check, as tests/remote.py
import os, sys, tempfile
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "device"))
import air


class Cable:  # an X3 that takes a whole key and nothing else; the first messages lose a byte on the way, and the first answer too
    def __init__(self, lose, mute=0, deaf=False):
        self.lose, self.mute, self.deaf, self.key, self.out, self.asked, self.timeout = lose, mute, deaf, None, b"", 0, 0.01

    def write(self, d):
        self.asked += 1
        if self.lose:
            self.lose -= 1
            d = d[:30] + d[31:]
        for l in d.split(b"\n"):
            if l[:1] != b"p":
                continue
            said = l[1:].decode()
            k = bytes.fromhex(said[:64]) if len(said) == 72 else b""
            ok = len(k) == 32 and air.mac(k, b"Noir key")[:4].hex() == said[64:] and not self.deaf
            if ok:
                self.key = k
            if self.mute:
                self.mute -= 1
            else:
                self.out += b"motion of something else\n" + (b"paired\n" if ok else b"not paired\n")

    def read(self, n):
        d, self.out = self.out, b""
        return d


def check(name, ok, seen=""):
    print(f"{'good' if ok else 'bad'}\t{name}\t{seen}", flush=True)


talk = __import__("talk")
slow = talk.lines
talk.lines = lambda p, seconds: slow(p, 0.05)  # nobody waits for an answer that is there or never comes
with tempfile.TemporaryDirectory() as d:
    air.KEY = os.path.join(d, "private", "remote.key")
    check("without a key there is no line", air.key() is None and air.line() is None)
    for name, c in (("a good cable", Cable(0)), ("two messages that lose a byte", Cable(2)), ("an answer that gets lost", Cable(0, 1))):
        check(name + ": paired", air.pair(c) and c.key == air.key() and len(c.key) == 32, c.asked)
    was, c = air.key(), Cable(0, 0, True)
    check("an X3 that never takes it: said so, and the old key stays", not air.pair(c) and air.key() == was and c.asked == 5, c.asked)
    a, b = Cable(0), Cable(0)
    air.pair(a), air.pair(b)
    check("another key each time", a.key != b.key)
    open(air.KEY, "wb").write(b"half")
    check("half a key is none", air.key() is None)
