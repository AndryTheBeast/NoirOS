# The same questions as over the cable, over Wi-Fi: the computer's end of the X3's Remote testing (its other end is port/x3/main/air.cpp, where the
# way they talk is told). It works only while the owner has Remote testing turned on, on the X3 and by hand; nothing here can turn it on or make it longer.
#   python device/air.py pair       once, over the cable: throws a new key and gives it to the X3. The key stays in device/private, and never in git
#   python device/air.py find       where the X3 is
# device/talk.py and the tools built on it take this way by themselves when the X3 answers, else the cable. X3=cable or X3=air in the environment chooses
import hashlib, hmac, os, secrets, socket, struct, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
KEY, LAST = os.path.join(HERE, "private", "remote.key"), os.path.join(HERE, "private", "last.txt")
PORT, SEAL, MOST = 3113, 16, 1024


def mac(key, *parts):
    return hmac.new(key, b"".join(parts), hashlib.sha256).digest()


def key():
    try:
        with open(KEY, "rb") as f:
            k = f.read()
        return k if len(k) == 32 else None
    except OSError:
        return None


class Way:  # one direction of a call
    def __init__(self, code, seal):
        self.code, self.seal, self.n = code, seal, 0

    def turn(self, d):
        q = struct.pack("<I", self.n)
        k = b"".join(mac(self.code, q, struct.pack("<I", b)) for b in range((len(d) + 31) // 32))
        return bytes(a ^ b for a, b in zip(d, k))

    def close(self, d):
        return mac(self.seal, struct.pack("<I", self.n), struct.pack(">H", len(d)), d)[:SEAL]


class Gone(OSError):
    pass


class Air:  # looks like the cable's line to whoever uses it: write, read, close, and a timeout
    def __init__(self, host, k, port=PORT, wait=4):
        self.timeout, self.had = 0.2, b""
        self.s = socket.create_connection((host, port), timeout=wait)
        self.s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        hello = self.exactly(21, time.time() + wait)
        if hello[:5] != b"Noir1":
            raise Gone("that is not an X3 with Remote testing")
        mine = secrets.token_bytes(16)
        ks = [mac(k, b"Noir remote 1", bytes([i]), hello[5:], mine) for i in range(4)]
        self.out, self.inn = Way(ks[0], ks[1]), Way(ks[2], ks[3])
        self.s.sendall(mine)

    def exactly(self, n, end):
        while len(self.had) < n:
            left = end - time.time()
            if left <= 0:
                raise socket.timeout("nothing came")
            self.s.settimeout(left)
            d = self.s.recv(65536)
            if not d:
                raise Gone("the X3 hung up")
            self.had += d
        d, self.had = self.had[:n], self.had[n:]
        return d

    def write(self, d):
        c = self.out.turn(d)
        self.s.settimeout(5)
        self.s.sendall(struct.pack(">H", len(d)) + c + self.out.close(c))
        self.out.n += 1

    def read(self, _=0):  # all that has come and is whole, at most `timeout` seconds of waiting for the first
        end, o = time.time() + self.timeout, b""
        while True:
            if len(self.had) >= 2:
                n = struct.unpack(">H", self.had[:2])[0]
                if not 1 <= n <= MOST:
                    raise Gone("a wrong length")
                if len(self.had) >= 2 + n + SEAL:
                    c, seal = self.had[2:2 + n], self.had[2 + n:2 + n + SEAL]
                    if not hmac.compare_digest(self.inn.close(c), seal):
                        raise Gone("a wrong seal: that is not our X3")
                    o += self.inn.turn(c)
                    self.inn.n += 1
                    self.had = self.had[2 + n + SEAL:]
                    continue
            if o or time.time() >= end:
                return o
            self.s.settimeout(max(0.01, end - time.time()))
            try:
                d = self.s.recv(65536)
            except (socket.timeout, BlockingIOError):
                return o
            if not d:
                raise Gone("the X3 hung up")
            self.had += d

    def close(self):
        self.s.close()


def find(k, seconds=2.0, to=("255.255.255.255",), port=PORT):  # asks the whole network; only our X3 answers, and only us
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
    dice, end = secrets.token_bytes(16), time.time() + seconds
    try:
        while time.time() < end:
            for t in to:
                try:
                    s.sendto(b"X3?" + dice + mac(k, b"Noir where", dice)[:SEAL], (t, port))
                except OSError:
                    pass
            s.settimeout(0.4)
            try:
                while True:
                    d, who = s.recvfrom(64)
                    if d == b"X3!" + mac(k, b"Noir here", dice)[:SEAL]:
                        return who[0]
            except OSError:
                pass
        return None
    finally:
        s.close()


def nets():  # each network this computer is in, for the question to everybody there
    try:
        own = {a[4][0] for a in socket.getaddrinfo(socket.gethostname(), None, socket.AF_INET)}
    except OSError:
        own = set()
    return ["255.255.255.255"] + [a.rsplit(".", 1)[0] + ".255" for a in own if not a.startswith("127.")]


def line(seconds=2.0):  # a line to the X3 over Wi-Fi, or None
    k = key()
    if not k:
        return None
    try:
        with open(LAST) as f:
            last = f.read().strip()
    except OSError:
        last = ""
    host = find(k, seconds, nets() + ([last] if last else []))
    if not host:
        return None
    if host != last:
        with open(LAST, "w") as f:
            f.write(host)
    return Air(host, k)


def pair(p):  # p: the cable
    import talk
    k = secrets.token_bytes(32)
    said = k.hex() + mac(k, b"Noir key")[:4].hex()
    for _ in range(5):  # the cable may lose a byte; the X3 takes the key only when it is whole
        p.write(b"\np" + said.encode() + b"\n")
        if any(l == "paired" for l in talk.lines(p, 3)):
            os.makedirs(os.path.dirname(KEY), exist_ok=True)
            with open(KEY, "wb") as f:
                f.write(k)
            return True
    return False


if __name__ == "__main__":
    what = sys.argv[1] if len(sys.argv) > 1 else "find"
    if what == "pair":
        import talk
        sys.exit(None if pair(talk.cable()) and not print("the X3 has the key; now turn Remote testing on, on the X3: Settings, Network") else "the X3 did not take the key")
    k = key()
    print(find(k, 4, nets()) or "no answer: is Remote testing on?" if k else "no key yet: python device/air.py pair, with the cable in")
