# The Companion's pictures, anew: python tools/pets.py. Needs the KindleOS folder beside this project (KINDLEOS=... for another place; it is only read) and Go.
# KindleOS draws its animals as SVG, in Go. This takes a copy of its kernel, changes in it what a page of 528 dots and seven tones needs (tools/pets/kindleos.patch), puts the
# baker beside it (tools/pets/x3bake_test.go.txt) and lets it draw every picture as rows of runs into core/gen/pets.h and pets.inc.
import os, re, shutil, subprocess, sys
R = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')); K = os.path.join(os.environ.get('KINDLEOS', os.path.join(R, '..', 'KindleOS')), 'kernel'); W = os.path.join(R, 'build', 'pet-bake'); S = os.path.join(W, 'kernel'); O = os.path.join(W, 'gen')
if not os.path.isdir(K): sys.exit(f'KindleOS is not at {K}: say where with KINDLEOS=')
shutil.rmtree(W, ignore_errors=True); shutil.copytree(K, S, ignore=shutil.ignore_patterns('*.exe', '.git', 'node_modules')); os.makedirs(O)
for part in re.split(r'(?m)^--- a/', open(os.path.join(R, 'tools/pets/kindleos.patch'), encoding='utf8').read())[1:]:
    name = part.split('\n', 1)[0].strip(); path = os.path.join(S, name); s = open(path, encoding='utf8', newline='').read().replace('\r\n', '\n')
    for hunk in re.split(r'(?m)^@@ .*@@.*\n', part)[1:]:
        lines = [l for l in hunk.split('\n') if l[:1] in (' ', '-', '+') and l]; old, new = '\n'.join(l[1:] for l in lines if l[0] != '+'), '\n'.join(l[1:] for l in lines if l[0] != '-')
        if s.count(old) != 1: sys.exit(f'{name} of KindleOS is another one now: a change no longer fits. What it looked for:\n{old[:300]}')
        s = s.replace(old, new)
    open(path, 'w', encoding='utf8', newline='').write(s)
shutil.copy(os.path.join(R, 'tools/pets/x3bake_test.go.txt'), os.path.join(S, 'x3bake_test.go'))
go = shutil.which('go') or r'C:\Program Files\Go\bin\go.exe'; r = subprocess.run([go, 'test', '-v', '-run', 'TestX3Bake', '.'], cwd=S, env={**os.environ, 'GOFLAGS': '-mod=mod', 'GOPROXY': 'off', 'X3_OUT': O}, capture_output=True, text=True, encoding='utf8') # GOPROXY=off: nothing is fetched
said = [l.strip() for l in (r.stdout + r.stderr).split('\n') if 'pictures' in l or '.go:' in l]; print('\n'.join(said[:8]))
if r.returncode or not os.path.exists(os.path.join(O, 'pets.inc')): sys.exit((r.stdout + r.stderr)[-1500:])
for f in ('pets.h', 'pets.inc'):
    a, b = os.path.join(O, f), os.path.join(R, 'core/gen', f); same = open(a, 'rb').read() == open(b, 'rb').read(); shutil.copy(a, b); print(f, 'as it was' if same else 'is another one now')
