"""Turns the map style of Offline Maps into the tables of core/style.inc.

python tools/style.py
Fills and lines only: names have their own table in core/labels.c. What the tables cannot say is printed."""
import json, pathlib, re
root = pathlib.Path(__file__).resolve().parent.parent
style = json.loads((root / 'tools/style/offline-maps-dark.json').read_text('utf-8'))

FLAGS = ['tunnel', 'bridge', 'link', 'service', 'bicycle', 'disputed', 'maritime']
# Drawn from the overview, beneath everything else; `outside`: only where no map is installed
OVERVIEW = [
    ('water', 'fill', None, 'outside', '#water', [(0, 1)], None),
    ('rivers', 'line', None, 'outside', '#river', [(3, .5), (7, 1.2), (10, 2)], None),
    ('boundaries', 'line', ['state'], 'outside', '#border', [(2, .5), (7, 1), (10, 2)], [3, 1, 1, 1]),
    ('boundaries', 'line', ['country'], '', '#border', [(2, 1), (7, 2), (10, 3)], None),
    ('roads', 'line', '!', 'outside', '#trunk', [(4, .5), (7, 1.2), (10, 2)], None),
    ('roads', 'line', ['interstate', 'motorway'], 'outside', '#motorway', [(4, 1), (7, 2), (10, 3.5)], None),
]
# Flood zones, public lands and contour lines, beneath the water: only where they are switched on. '' is any other kind.
LAID = [
    ('contours', 'CONTOURS', 'line', ['minor'], 0xa08a6a, .4, [(0, .6)]), ('contours', 'CONTOURS', 'line', ['major'], 0xa08a6a, .7, [(0, 1.2)]),
    *[('public_lands', 'LANDS', how, k, c, a, w) for how, a, w in (('fill', .22, None), ('line', .7, [(9, .5), (14, 1.5)]))
      for k, c in ((['open'], 0x2f9e44), (['restricted'], 0xd9a400), (['closed'], 0x868e96), (['', 'unknown'], 0xadb5bd))],
    ('flood_zones', 'FLOOD', 'fill', ['floodway'], 0x1c4fa0, .4, None), ('flood_zones', 'FLOOD', 'fill', ['high'], 0x2f7fd8, .28, None),
    ('flood_zones', 'FLOOD', 'fill', ['moderate'], 0x74b4f0, .16, None), ('flood_zones', 'FLOOD', 'fill', ['', 'levee'], 0x9aa8c8, .16, None),
]
kinds, layers, conds, rules, notes = [], [], [], [], []

def number(name, table):
    if name not in table: table.append(name)
    return table.index(name)

def color(text):
    v = [float(x) for x in re.findall(r'[\d.]+', text)]
    return (int(v[0]) << 16 | int(v[1]) << 8 | int(v[2])), (v[3] if len(v) > 3 else 1.0)

def stops(v):
    """(base, [(zoom, value)])"""
    if v is None: return 1, []
    if isinstance(v, (int, float)): return 1, [(0, v)]
    assert v[0] == 'interpolate' and v[2] == ['zoom'], v
    return (1 if v[1][0] == 'linear' else v[1][1]), list(zip(v[3::2], v[4::2]))

def both(a, b):
    out = []
    for x in a:
        for y in b:
            ks = x['kinds'] if y['kinds'] is None else y['kinds'] if x['kinds'] is None else [k for k in x['kinds'] if k in y['kinds']]
            out.append(dict(kinds=ks, must=x['must'] | y['must'], no=x['no'] | y['no'], level=x['level'] or y['level']))
    return out

def one(**k): return [dict(dict(kinds=None, must=0, no=0, level=0), **k)]

def alternatives(f):
    if f is None: return one()
    op = f[0]
    if op == 'all':
        r = one()
        for x in f[1:]: r = both(r, alternatives(x))
        return r
    if op == 'any': return [c for x in f[1:] for c in alternatives(x)]
    if op == '!': return one(no=1 << FLAGS.index(f[1][1]))
    if op == 'has': return one(must=1 << FLAGS.index(f[1]))
    key = f[1][1]
    if op == 'in': assert key == 'kind'; return one(kinds=f[2][1])
    if key == 'kind': assert op == '=='; return one(kinds=[f[2]])
    if key == 'admin_level': return one(level=f[2])
    assert f[2] is True or f[2] == 'designated', f
    bit = 1 << FLAGS.index(key)
    return one(must=bit) if op == '==' else one(no=bit)

def add(name, source, line, low, high, alts, rgb, alpha, width, opacity, dash, cap, shift, outside, show='0'):
    first = len(conds)
    for a in alts:
        mask = [0, 0, 0]
        if a['kinds'] is not None:
            for k in a['kinds']:
                n = number(k, kinds) + 1 if k else 0
                mask[n // 64] |= 1 << n % 64
        conds.append((mask if a['kinds'] is not None else [2 ** 64 - 1] * 3, a['must'], a['no'], a['level']))
    rules.append(dict(name=name, layer=number(source, layers), line=line, low=low, high=high, first=first, count=len(alts), rgb=rgb, alpha=alpha,
                      width=width, opacity=opacity, dash=dash or [], cap=cap, shift=shift, outside=outside, show=show))

by_name = {l['id']: l for l in style['layers']}
def paint_of(name, key): return by_name[name]['paint'][key]
taken = {'#water': paint_of('water-ocean', 'fill-color'), '#river': paint_of('water-river', 'line-color'), '#border': paint_of('boundary-country', 'line-color'),
         '#motorway': paint_of('street-motorway', 'line-color'), '#trunk': paint_of('street-trunk', 'line-color')}
for source, kind, ks, where, rgb, width, dash in OVERVIEW:
    c, a = color(taken[rgb])
    add('overview ' + source, 'overview_' + source, kind == 'line', 0, 99, one(kinds=ks if ks != '!' else None), c, a, (1, width), (1, []), dash, 0 if dash else 1, 0, where == 'outside')
overview_count = len(rules)
for l in style['layers']:
    if l['type'] not in ('fill', 'line'): continue
    if l['id'] == 'water-river':
        slot = len(rules)
        for source, show, how, ks, c, a, width in LAID:
            add(source, source, how == 'line', 9 if how == 'line' else 0, 99, one(kinds=ks), c, a, (1, width or []), (1, []), None, 1 if source == 'contours' else 0, 0, False, 'OM_SHOW_' + show)
    p, line = l.get('paint', {}), l['type'] == 'line'
    if 'fill-pattern' in p: notes.append(l['id'] + ': no pattern'); continue
    c, a = color(p[l['type'] + '-color'])
    cap = {'butt': 0, 'round': 1, 'square': 2}[l.get('layout', {}).get('line-cap', 'butt')]
    t = p.get('fill-translate', [0, 0])
    assert t[0] == t[1]
    add(l['id'], l['source-layer'], line, l.get('minzoom', 0), l.get('maxzoom', 99), alternatives(l.get('filter')), c, a,
        stops(p.get('line-width', 1)) if line else (1, []), stops(p.get(l['type'] + '-opacity')), p.get('line-dasharray'), cap, t[0], False)

# Layers and kinds that only names use
for s in 'place_labels street_labels street_labels_points water_lines_labels water_polygons_labels streets_polygons_labels addresses public_transport public_land_labels stations pois overview_places overview_labels'.split(): number(s, layers)
for k in ('capital state_capital city town village hamlet suburb quarter neighbourhood motorway trunk primary secondary tertiary residential unclassified living_street pedestrian '
          'minor major fuel charging_station shelter drinking_water camp_site toilets '
          'track river canal stream ditch glacier station halt aerodrome bus_stop tram_stop motorway_junction country state').split(): number(k, kinds)
assert len(kinds) < 191 and len(layers) < 64

def f(v): s = f'{v:.6g}'; return s + ('f' if '.' in s or 'e' in s else '.0f')
def table(t):
    base, s = t
    if len(s) > 12: raise SystemExit('too many stops')
    return '{' + f'{f(base)}, {len(s)}, {{' + ', '.join(f'{{{f(z)}, {f(v)}}}' for z, v in s) + '}}' if s else '{1.0f, 0, {{0}}}'
name_of = lambda s: re.sub(r'\W', '_', s).upper()
out = ['/* Made by tools/style.py from the VersaTiles "colorful-dark" style as changed for Offline Maps (MIT, see NOTICE.md). */', '#ifdef OM_STYLE_NAMES',
       'enum { ' + ', '.join(f'OM_L_{name_of(s)}' for s in layers) + ', OM_L_COUNT };',
       'enum { OM_K_NONE, ' + ', '.join(f'OM_K_{name_of(s)}' for s in kinds) + ', OM_K_COUNT };',
       'enum { ' + ', '.join(f'OM_F_{s.upper()} = {1 << i}' for i, s in enumerate(FLAGS)) + ' };', f'enum {{ OM_OVERVIEW_RULES = {overview_count}, OM_RULES = {len(rules)}, OM_SHADING_RULE = {slot} }};', '#else',
       'const char *const om_layer_names[] = {' + ', '.join(json.dumps(s) for s in layers) + '};',
       'const char *const om_kind_names[] = {"", ' + ', '.join(json.dumps(s) for s in kinds) + '};', 'const om_condition om_conditions[] = {']
out += [f'    {{{{{", ".join(hex(x) + "u" + "ll" for x in m)}}}, {a}, {b}, {c}}},' for m, a, b, c in conds]
out += ['};', 'const om_rule om_rules[] = {']
for r in rules:
    d = r['dash']
    out.append(f'    {{{r["layer"]}, {str(r["line"]).lower()}, {str(r["outside"]).lower()}, {r["show"]}, {r["cap"]}, {r["first"]}, {r["count"]}, {f(r["low"])}, {f(r["high"])}, 0x{r["rgb"]:06x}, {f(r["alpha"])}, {f(r["shift"])}, '
               f'{table(r["width"])}, {table(r["opacity"])}, {len(d)}, {{{", ".join(f(x) for x in d) or "0"}}}}},      /* {r["name"]} */')
out += ['};', '#endif', '']
(root / 'core/style.inc').write_text('\n'.join(out), 'utf-8', newline='\n')
print(len(layers), 'layers,', len(kinds), 'kinds,', len(rules), 'rules,', len(conds), 'conditions')
print(*notes, sep='\n')
