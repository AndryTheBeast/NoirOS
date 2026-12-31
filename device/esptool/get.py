# esptool 5.7.0 as its source and the finished packages it needs, each checked against the fingerprint PyPI publishes. Nothing is built or installed into Python itself.
import json, hashlib, os, re, subprocess, sys, tarfile, urllib.request
here = os.path.dirname(os.path.abspath(__file__)); VERSION = '5.7.0'
j = json.load(urllib.request.urlopen(f'https://pypi.org/pypi/esptool/{VERSION}/json', timeout=30)); f = [u for u in j['urls'] if u['packagetype'] == 'sdist'][0]
d = urllib.request.urlopen(f['url'], timeout=60).read(); h = hashlib.sha256(d).hexdigest(); assert h == f['digests']['sha256'], 'the fingerprint is wrong'
p = os.path.join(here, f['filename']); open(p, 'wb').write(d); print(f['filename'], len(d), 'bytes', h)
with tarfile.open(p) as t: t.extractall(os.path.join(here, 'src'), filter='data')
need = [re.sub(r'\s', '', q.split(';')[0]) for q in j['info']['requires_dist'] or [] if 'extra' not in q]; print('needs', need)
sys.exit(subprocess.call([sys.executable, '-m', 'pip', 'install', '--disable-pip-version-check', '--no-input', '--only-binary', ':all:', '--target', os.path.join(here, 'lib'), *need]))
