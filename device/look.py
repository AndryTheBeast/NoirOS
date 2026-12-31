# Are the two copies the same, and what do they hold? python device/look.py . It never prints what lies in the settings (nvs): the Wi-Fi password is there.
import hashlib, os, struct, sys
D = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'backup'); a, b = (open(os.path.join(D, f'x3-stock-{i}.bin'), 'rb').read() for i in (1, 2))
print('sizes', len(a), len(b), 'sixteen MB:', len(a) == len(b) == 16 << 20)
for n, d in (('first ', a), ('second', b)): print(n, hashlib.sha256(d).hexdigest())
print('THE SAME, byte for byte' if a == b else 'DIFFERENT')
KIND = {(0, 0): 'factory', (0, 16): 'ota_0', (0, 17): 'ota_1', (1, 0): 'otadata', (1, 1): 'phy', (1, 2): 'nvs', (1, 3): 'coredump', (1, 0x81): 'fat', (1, 0x82): 'spiffs', (1, 0x83): 'littlefs'}; parts = []
if a != b:
    diff = [i for i in range(0, len(a), 4096) if a[i:i + 4096] != b[i:i + 4096]]; print(len(diff), 'blocks of 4 KB differ, at', ' '.join(hex(i) for i in diff[:40]))
print('bootloader at 0:', 'yes' if a[0] == 0xE9 else 'NO', '- chip', struct.unpack('<H', a[12:14])[0], '(5 is the C3) - speed/size byte', hex(a[3]))
for i in range(0x8000, 0x8C00, 32):
    m, t, s, at, size = struct.unpack('<HBBII', a[i:i + 12])
    if m != 0x50AA: break
    parts.append((a[i + 12:i + 28].split(b'\0')[0].decode(), t, s, at, size))
for name, t, s, at, size in parts:
    d = a[at:at + size]; used = len(d.rstrip(b'\xff')); more = ''
    if t == 0 and d[:1] == b'\xe9' and d[32:36] == bytes.fromhex('3254cdab'):
        f = lambda x, n: d[32 + x:32 + x + n].split(b'\0')[0].decode('utf8', 'replace'); more = f'project "{f(48, 32)}", version "{f(16, 32)}", built {f(96, 16)} {f(80, 16)}, IDF {f(112, 32)}'
    elif t == 0: more = 'no firmware here' if used == 0 else 'starts with ' + d[:4].hex()
    if (t, s) == (1, 0): seq = [struct.unpack('<I', d[k:k + 4])[0] for k in (0, 4096)]; more = f'counters {[hex(q) for q in seq]}, so it starts from ota_{(max([q for q in seq if q != 0xffffffff] or [1]) - 1) % 2}'
    print(f'{name:10} {KIND.get((t, s), (t, s))!s:9} at {at:#09x} {size / 1024:7.0f} KB, used to {used / 1024:6.0f} KB  {more}')
