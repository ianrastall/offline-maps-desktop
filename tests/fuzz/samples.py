# Samples for the targets, from the maps that are kept for the tests. samples.py <folder>
import glob, gzip, hashlib, os, sqlite3, sys
to = sys.argv[1]
def put(kind, data):
    os.makedirs(f'{to}/samples-{kind}', exist_ok=True)
    open(f'{to}/samples-{kind}/{hashlib.md5(data).hexdigest()}', 'wb').write(data)
for f in glob.glob('tests/maps/**/*.mbtiles', recursive=True) + ['content/world-overview.mbtiles']:
    with sqlite3.connect(f'file:{f}?immutable=1', uri=True) as d:
        for (t,) in d.execute('SELECT tile_data FROM tiles ORDER BY LENGTH(tile_data) LIMIT 60'):
            if t[:4] == b'RIFF': put('webp', t[:60000])
            elif t[:2] == b'\x1f\x8b':
                plain = gzip.decompress(t)
                if len(t) < 60000: put('gzip', t)
                if len(plain) < 60000:
                    put('tile', (b'\1' if 'overview' in f else b'\0') + plain)
                    put('index', b'\x0e\7' + plain)
for a, w in ((b'\x40\0', 'West Main Street 12b, '), (b'\x20\1', 'Münchener Straße'), (b'\x10\1', '東京都 渋谷区'), (b'\x08\0', 'a'), (b'\xff\0', 'N.E. St. of the 5th ave'), (b'\x90\0', 'us-co'), (b'\x90\0', 'fuel')):
    put('words', a + w.encode())
# A small archive of heights: a header, a directory of four squares, and their pictures
import struct
def number(v):
    o = b''
    while v > 127: o += bytes([v & 127 | 128]); v >>= 7
    return o + bytes([v])
def ident(z, x, y):
    at, n = (4 ** z - 1) // 3, 1 << z
    s = n >> 1
    while s:
        rx, ry = int(x & s > 0), int(y & s > 0)
        at += s * s * (3 * rx ^ ry)
        if not ry:
            if rx: x, y = n - 1 - x, n - 1 - y
            x, y = y, x
        s >>= 1
    return at
picture = min((open(f, 'rb').read() for f in glob.glob(f'{to}/samples-webp/*')), key=len)
import math
for deep in (0, 6, 10):
    ids = []
    for z in range(deep + 1):
        n = 1 << z
        xs = [int((lon + 180) / 360 * n) for lon in (-105.4, -105.1)]
        ys = [int((1 - math.asinh(math.tan(math.radians(lat))) / math.pi) / 2 * n) for lat in (40.1, 39.9)]
        ids += [ident(z, x, y) for x in range(xs[0], xs[1] + 1) for y in range(ys[0], ys[1] + 1)]
    ids.sort()
    e = number(len(ids)) + b''.join(number(b - a) for a, b in zip([0] + ids, ids)) + number(1) * len(ids) + number(len(picture)) * len(ids) + number(1) * len(ids)
    for packed in (1, 2):
        d = e if packed == 1 else gzip.compress(e)
        head = b'PMTiles\3' + struct.pack('<11Q', 127, len(d), 0, 0, 0, 0, 127 + len(d), len(picture), len(ids), len(ids), 1) + bytes([1, packed, 1, 4, 0, deep]) + struct.pack('<4i', -1800000000, -850000000, 1800000000, 850000000) + bytes([0]) + struct.pack('<2i', 0, 0)
        put('archive', head + d + picture)
for kind, mode in (('gzip', 0), ('tile', 1), ('webp', 2)):
    for f in sorted(glob.glob(f'{to}/samples-{kind}/*'))[:25]:
        data = open(f, 'rb').read()
        if len(data) < 30000: put('map', bytes([mode | 0xfc, len(data) % 8, 255, 0]) + (data[1:] if kind == 'tile' else data))
for f in glob.glob('tests/maps/**/*.json', recursive=True): put('map', bytes([3, 3, 255, 0]) + open(f, 'rb').read()[:8000])
