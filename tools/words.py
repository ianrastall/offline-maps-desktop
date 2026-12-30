"""Makes core/words.inc and core/regions.inc from the tables of Offline Maps, which is only read: how words are compared
when searching, by which words a kind of place is found, and what the regions are called.

python tools/words.py D:/jupiter/offline-maps"""
import json, pathlib, re, sys
root, source = pathlib.Path(__file__).resolve().parent.parent, pathlib.Path(sys.argv[1]) / 'crates/offline-maps-core/src'
text = (source / 'search.rs').read_text('utf-8')
q = lambda s: json.dumps(s, ensure_ascii=False)
part = lambda a, b: text[text.index(a):text.index(b, text.index(a))]

pairs = re.findall(r'\("(\w+)", "(\w+)"\)', part('const ABBREVIATIONS', '];'))
assert len(pairs) == int(re.search(r'ABBREVIATIONS: \[\(&str, &str\); (\d+)\]', text).group(1))
arms = re.findall(r'"(\w+)" => (?:concat!\((.*?)\)|("[^"]*"))\s*\.into\(\)', part('fn category_words', 'other =>'), re.S)
kinds = {name: ' '.join(''.join(re.findall(r'"([^"]*)"', many or one)).split()) for name, many, one in arms}
assert len(kinds) == len(re.findall(r'^\s+"\w+" =>', part('fn category_words', 'other =>'), re.M)) == 11
folds = {}
for block in (part('fn fold_letter', 'other => other'), part('fn fold(', 'other => out')):          # the second one wins
    for left, right in re.findall(r"((?:'[^']'(?:\s*\|\s*)?)+)\s*=>\s*(?:out\.push(?:_str)?\()?['\"](\w+)['\"]", block):
        for c in re.findall(r"'([^'])'", left): folds[c] = right
typed = {}
for left, right in re.findall(r"((?:'[^']'(?:\s*\|\s*)?)+)\s*=>\s*out\.push_str\(\"(\w+)\"\)", part('fn transliteration', 'other =>')):
    for c in re.findall(r"'([^'])'", left): typed[c] = right
assert folds['ß'] == 'ss' and folds['é'] == 'e' and folds['ł'] == 'l' and len(folds) > 80 and typed == {'ä': 'ae', 'ö': 'oe', 'ø': 'oe', 'ü': 'ue', 'å': 'aa'}, (len(folds), typed)
out = ['/* Made by tools/words.py. */', 'static const struct { const char *full, *brief; } abbreviations[] = {'] + [f'    {{{q(a)}, {q(b)}}},' for a, b in pairs]
out += ['};', 'static const struct { const char *category, *words; } synonyms[] = {'] + [f'    {{{q(a)}, {q(b)}}},' for a, b in kinds.items()]
out += ['};', '/* Letters without their marks, sorted; `typed`: as they are written on a keyboard that lacks them */', 'static const struct { int32_t letter; const char *plain, *typed; } letters[] = {']
out += [f'    {{{ord(c):#06x}, {q(folds[c])}, {q(typed.get(c, folds[c]))}}},' for c in sorted(folds)]
(root / 'core/words.inc').write_text('\n'.join(out + ['};', '']), 'utf-8', newline='\n')

prepared = dict(re.findall(r'\("([^"]+)", ([\d_]+)\)', (source / 'prepared_data.rs').read_text('utf-8')))
assert len(prepared) > 500
rows = []
for block in (b for f in ('regions_data.rs', 'package.rs') for b in (source / f).read_text('utf-8').split(': Region = Region {')[1:]):          # Illinois came first and is by itself
    get = lambda name: json.loads(re.search(r'\b' + name + r':\s*("(?:[^"\\]|\\.)*")', block).group(1))
    number = lambda name: float(re.search(r'\b' + name + r':\s*(-?[\d_.]+)', block).group(1).replace('_', ''))
    points = re.findall(r'\((-?[\d.]+), (-?[\d.]+)\)', block[block.index('required_points'):block.index('country:')])
    assert 1 <= len(points) <= 5 and get('package_url').startswith(('https://download.geofabrik.de/', 'https://github.com/ianrastall/offline-maps/releases/download/regions/')), get('id')
    # Since December 2026 each map of Geofabrik is in a folder of its own.
    url = re.sub(r'^(https://download\.geofabrik\.de/.*/)([^/]+)(-shortbread-1\.0\.mbtiles)$', r'\1\2/\2\3', get('package_url'))
    rows.append((get('id'), get('name'), get('country'), get('continent'), url, [int(number('package_bytes')), int(prepared.get(get('id'), '0').replace('_', '')), int(number('terrain_bytes')), int(number('overlay_bytes'))],
                 [number(k) for k in ('west', 'south', 'east', 'north')], points))
assert len({r[0] for r in rows}) == len(rows) > 500
out = ['/* Made by tools/words.py. */', '/* `outer`: what the map must lie in (west, south, east, north); `points`: what it must reach (longitude, latitude); `bytes`: of the map, the places, the terrain, and flood zones and lands, or 0 */',
       'static const struct { const char *id, *name, *country, *continent, *url; int64_t bytes[4]; double outer[4]; int32_t count; double points[5][2]; } regions[] = {']
out += [f'    {{{", ".join(map(q, r[:5]))}, {{{", ".join(map(str, r[5]))}}}, {{{", ".join(f"{x:.10g}" for x in r[6])}}}, {len(r[7])}, {{{", ".join(f"{{{a}, {b}}}" for a, b in r[7])}}}}},' for r in sorted(rows)]
(root / 'core/regions.inc').write_text('\n'.join(out + ['};', '']), 'utf-8', newline='\n')
print(len(pairs), 'abbreviations,', len(kinds), 'kinds,', len(folds), 'letters,', len(rows), 'regions')
