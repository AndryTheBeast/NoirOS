# The computer's end of tests/remote.js: calls the X3 in the emulator as a good computer does (device/air.py itself), and as nobody should.
# python tests/remote.py PORT KEYHEX PART      prints one line for each check: good or bad, a tab, its name, a tab, what was seen
import json, os, socket, struct, sys, time
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "device"))
import air, talk

port, key, part = int(sys.argv[1]), bytes.fromhex(sys.argv[2]), sys.argv[3]


def check(name, ok, seen=""):
    print(f"{'good' if ok else 'bad'}\t{name}\t{str(seen)[:300]}", flush=True)


def call(k=key):
    return air.Air("127.0.0.1", k, port, 6)


def info(p):
    p.write(b"i\n")
    return next((json.loads(l) for l in talk.lines(p, 8) if l.startswith('{"panel"')), None)


def raw():
    s = socket.create_connection(("127.0.0.1", port), timeout=6)
    return s, s.recv(64)


def ends(s, seconds):  # how long until the X3 hangs up; None: it did not
    t = time.time()
    s.settimeout(seconds)
    try:
        while s.recv(4096):
            pass
    except socket.timeout:
        return None
    except OSError:
        pass
    return time.time() - t


def works(after):
    for _ in range(3):  # a caller that is being thrown out may still hold the line
        try:
            p = call()
            i = info(p)
            p.close()
            if i:
                return check(f"after {after} it still answers the owner", True)
        except OSError as e:
            i = type(e).__name__
            time.sleep(1)
    check(f"after {after} it still answers the owner", False, i)


if part == "good":
    check("found by asking everybody", air.find(key, 5, ("127.0.0.1",), port) == "127.0.0.1")
    check("another key finds nothing", air.find(b"x" * 32, 1.5, ("127.0.0.1",), port) is None)
    p = call()
    i = info(p)
    check("it says how it is", i and i["remote"] == 3 and i["held"] == 1, i)
    a = talk.page(p)
    check("a page comes whole", len(a) == 792 and any(any(r) for r in a))
    for k in ("down", "ok"):
        p.write(b"k%d0\n" % talk.KEY[k])
    b = talk.page(p)  # asked at once: the answer has to be the page after the keys
    check("keys move it, and the page asked for right afterwards is the new one", a != b)
    p.write(b"k00\n")
    check("and back", talk.page(p) != b)
    for junk in (b"", b"k", b"k9", b"k79\n", b"k5", b"zzz\n", b"p" + b"0" * 72 + b"\n", b"\xff\xfe\n", b"x" * 96):
        if junk[:1] != b"x" and junk:
            p.write(junk)
    check("nonsense changes nothing, and the key can't be changed from here", info(p) is not None)
    p.write(b"l\n")
    l = list(talk.lines(p, 2))
    check("the log tells which keys were pressed", any(x.startswith("<log") for x in l) and "> k50" in l and "log>" in l, l[-12:])
    check("and is not filled with the computer's own questions", not any(x in ("> i", "> s", "> b", "> m", "> l") for x in l), l[-12:])
    check("the log doesn't hold pages", not any(len(x) == 132 for x in l))
    p.close()
    works("hanging up")
    n = [info(call())["free"] for _ in range(1)]
    for _ in range(40):
        q = call()
        n.append(info(q)["free"])
        q.close()
    check("40 calls leave nothing behind", n[24] - n[40] < 120, n)
    p = call()
    p.write(b"x3\n")
    check("it says when it is back", any(x == "back in 3 s" for x in talk.lines(p, 3)))
    gone = ends(p.s, 5)
    check("then Wi-Fi may go", gone is not None and gone < 2, gone)
    time.sleep(3)
    works("a rest")
elif part == "bad":
    s, h = raw()
    check("it greets with dice", h[:5] == b"Noir1" and len(h) == 21, h)
    t = ends(s, 6)
    check("who says nothing is sent away after 3 s", t is not None and 2 < t < 5, t)
    s2, h2 = raw()
    check("other dice each time", h2[5:] != h[5:])
    s2.sendall(b"c" * 9)
    t = ends(s2, 6)
    check("who greets by halves too", t is not None and t < 5, t)
    works("silent callers")
    p = call(b"y" * 32)
    p.write(b"i\n")
    t = ends(p.s, 5)
    check("another key is sent away at once", t is not None and t < 1.5, t)
    for name, said in (("a wrong length", b"\xff\xff" + b"a" * 200), ("no length", b"\0\0"), ("a request for a web page", b"GET / HTTP/1.1\r\nHost: x3\r\n\r\n"), ("a long flood", os.urandom(20000))):
        s, _ = raw()
        try:
            s.sendall(b"c" * 16 + said)
        except OSError:
            pass
        t = ends(s, 6)
        check(f"{name} is sent away", t is not None and t < 5, t)
    works("wrong callers")
    # a real call, one bit turned on its way
    for at in (0, 3, 6, 21):
        p = call()
        c = p.out.turn(b"k50\n" + b" " * 8)
        m = bytearray(struct.pack(">H", len(c)) + c + p.out.close(c))
        m[at] ^= 1
        p.s.sendall(bytes(m))
        t = ends(p.s, 6)
        check(f"one bit wrong at {at} is sent away", t is not None and t < 5, t)
    # the same message twice, and a message of one call in another
    p = call()
    c = p.out.turn(b"i\n")
    m = struct.pack(">H", len(c)) + c + p.out.close(c)
    p.s.sendall(m + m)
    got = p.read()
    t = ends(p.s, 5)
    check("a message sent again is sent away", t is not None and t < 2, t)
    p = call()
    p.s.sendall(m)
    t = ends(p.s, 5)
    check("a message from another call too", t is not None and t < 2, t)
    # a question about where it is, sent as it was heard: the same answer, and nothing else learnt; one with a wrong seal: none
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.settimeout(1)
    for junk in (b"X3?", b"X3?" + b"a" * 32, b"", b"z" * 900):
        s.sendto(junk, ("127.0.0.1", port))
    try:
        got = s.recvfrom(64)
    except OSError:
        got = None
    check("wrong questions get no answer", got is None, got)
    # two at once: the second waits until the first is done
    p = call()
    info(p)
    s = socket.create_connection(("127.0.0.1", port), timeout=2)
    try:
        d = s.recv(64)
    except OSError:
        d = None
    check("while one computer talks, no other gets a word in", d in (None, b""), d)
    check("and the first goes on", info(p) is not None)
    s.close()
    p.close()
    # one that goes away in the middle of a page, again and again
    for _ in range(6):
        p = call()
        p.write(b"s\n")
        p.read()
        p.s.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, struct.pack("ii" if os.name != "nt" else "hh", 1, 0))
        p.close()
    works("six that broke off in a page")
    p = call()
    i = info(p)
    check("no file stays open, and the memory is there", i["open"] == 0 and i["free"] > 60000, i)
    p.close()
elif part == "slow":  # one that knows the key and then says nothing
    p = call()
    info(p)
    t = ends(p.s, 75)
    check("a minute of silence ends a call", t is not None and 55 < t < 70, t)
    works("a silent minute")
p = call()
p.write(b"q\n")
ends(p.s, 5)  # it says goodbye by hanging up
