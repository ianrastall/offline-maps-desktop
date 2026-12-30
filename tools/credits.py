"""Makes core/credits.inc: whose elevation data each region's terrain is made of. From the table of Offline Maps, which is only read.

python tools/credits.py D:/jupiter/offline-maps"""
import json, pathlib, re, sys
root = pathlib.Path(__file__).resolve().parent.parent
text = (pathlib.Path(sys.argv[1]) / 'crates/offline-maps-core/src/terrain_sources_data.rs').read_text('utf-8')
field = lambda block, name: json.loads(re.search(name + r':\s*("(?:[^"\\]|\\.)*")', block).group(1))
sources = [[field(b, n) for n in ('short', 'producer', 'license', 'notice')] for b in text[text.index('SOURCES'):text.index('REGIONS')].split('TerrainSource {')[1:]]
regions = re.findall(r'\(\s*"([^"]+)",\s*&\[([\d,\s]*)\],?\s*\)', text[text.index('REGIONS'):])
assert len(regions) == int(re.search(r'REGIONS: \[\(&str, &\[u16\]\); (\d+)\]', text).group(1)) and len(sources) == int(re.search(r'\[TerrainSource; (\d+)\]', text).group(1)) < 255
q = lambda s: json.dumps(s, ensure_ascii=False)
out = ['/* Made by tools/credits.py from the coverage index of Mapterhorn of ' + re.search(r'COVERAGE_DATE: &str = "([^"]+)"', text).group(1) + '. */',
       'static const struct { const char *name, *producer, *license, *notice; } sources[] = {'] + [f'    {{{", ".join(map(q, s))}}},' for s in sources]
most = max(len(r[1].split(',')) for r in regions)
out += ['};', f'static const struct {{ const char *region; uint8_t many, which[{most + 1}]; }} made_of[] = {{']
for name, which in sorted(regions): w = [x.strip() for x in which.split(',') if x.strip()]; out.append(f'    {{"{name}", {len(w)}, {{{", ".join(w)}}}}},')
(root / 'core/credits.inc').write_text('\n'.join(out + ['};', '']), 'utf-8', newline='\n')
print(len(sources), 'sources,', len(regions), 'regions, at most', most)
