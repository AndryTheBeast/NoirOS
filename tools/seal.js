// The project's seal under the list of versions, and the list itself: for tools/release.js and for the tests, each with a key of its own
const crypto = require('crypto'), b64 = h => Buffer.from(h, 'hex').toString('base64url');
exports.pair = secret => { const e = crypto.createECDH('prime256v1'); if (secret) e.setPrivateKey(secret, 'hex'); else e.generateKeys(); return { secret: e.getPrivateKey('hex').padStart(64, '0'), open: e.getPublicKey('hex').slice(2) }; }; // open: what every X3 knows; secret: what only the maker has
exports.seal = (k, data) => crypto.sign('sha256', data, { key: crypto.createPrivateKey({ key: { kty: 'EC', crv: 'P-256', d: b64(k.secret), x: b64(k.open.slice(0, 64)), y: b64(k.open.slice(64)) }, format: 'jwk' }), dsaEncoding: 'ieee-p1363' }).toString('hex');
exports.sum = b => crypto.createHash('sha256').update(b).digest('hex');
exports.list = (k, versions) => { const body = Buffer.from([...versions].sort((a, b) => num(b.v) - num(a.v)).map(v => `version ${v.v} ${v.day} ${v.bytes ? v.bytes.length : v.size} ${v.bytes ? exports.sum(v.bytes) : v.sum} ${v.file || `noiros-${v.v}.bin`} ${v.data ?? 1}\n${(v.notes || '').trim()}\n`).join('')); return Buffer.concat([Buffer.from(`NoirOS versions 1 ${exports.seal(k, body)}\n`), body]); };
const num = exports.num = v => v.split('.').reduce((n, x) => n * 1000 + +x, 0);
exports.TEST = exports.pair(exports.sum('a key that opens nothing: for the tests of NoirOS alone')); // the simulator and the emulator know this one, no X3 does
