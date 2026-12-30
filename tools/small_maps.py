"""Cuts the small maps in tests/maps out of installed regions. They are only read.

python tools/small_maps.py <map folder> es-cataluna
Andorra around its capital, and what the region next to it has of the same squares. And the edge of the mountains at
Boulder, Colorado, with its heights, flood zones, public lands, places and addresses; and names to search for in both."""
import json, math, pathlib, sqlite3, sys
source, to = pathlib.Path(sys.argv[1]), pathlib.Path(__file__).resolve().parent.parent / 'tests/maps'
LON, LAT = 1.5218, 42.5075
def square(z, lon=LON, lat=LAT): n = 1 << z; return int((lon + 180) / 360 * n), int((1 - math.asinh(math.tan(math.radians(lat))) / math.pi) / 2 * n)
BOULDER = (-105.29, 40.013)
def words(db, out, table, where, values):
    """The rows of a table with its index of words. That one keeps no text, so the words are read back from it."""
    for name in [table, 'addresses'] if table == 'address_streets' else [table]:
        for (sql,) in db.execute("SELECT sql FROM sqlite_master WHERE tbl_name=? AND sql IS NOT NULL ORDER BY type='index'", (name,)): out.execute(sql)
    out.execute(db.execute("SELECT sql FROM sqlite_master WHERE name=?", (table + '_fts',)).fetchone()[0])
    rows = db.execute(f'SELECT * FROM {table} WHERE {where} ORDER BY id', values).fetchall()
    if not rows: return
    out.executemany(f"INSERT INTO {table} VALUES ({','.join('?' * len(rows[0]))})", rows)
    if table == 'address_streets':
        for r in rows: out.executemany('INSERT INTO addresses VALUES (?,?,?,?,?,?)', db.execute('SELECT * FROM addresses WHERE street_id=?', (r[0],)).fetchall())
    found, ids = {}, {r[0] for r in rows}
    db.execute(f"CREATE VIRTUAL TABLE temp.{table}_words USING fts5vocab(main, {table}_fts, instance)")
    for term, doc, at in db.execute(f'SELECT term, doc, "offset" FROM temp.{table}_words'):
        if doc in ids: found.setdefault(doc, []).append((at, term))
    out.executemany(f'INSERT INTO {table}_fts(rowid, terms) VALUES (?,?)', [(i, ' '.join(t for _, t in sorted(found[i]))) for i in sorted(found)])
def names(region, around, at=(LON, LAT), least=2):
    """The index for searching: all around, and all places as important as this"""
    version = json.loads((source / region / 'active.json').read_text())['version']
    file = to / region / 'versions' / version / 'search.sqlite'
    file.unlink(missing_ok=True)
    out, db = sqlite3.connect(file), sqlite3.connect(f"file:{(source / region / 'versions' / version / 'search.sqlite').as_posix()}?immutable=1&mode=ro", uri=True)
    words(db, out, 'entries', f"(kind='place' AND tier<={least}) OR (lat BETWEEN ? AND ? AND lon BETWEEN ? AND ?)", (at[1] - around, at[1] + around, at[0] - around, at[0] + around))
    out.commit(); out.execute('VACUUM'); out.close()
    print(region, 'names', file.stat().st_size)
def cut(region, part, name, around, at=(LON, LAT), most=400_000):
    """part: '' for the map itself, or the folder of what is laid on it"""
    base, target = source / region / part, to / region / part
    version = json.loads((base / 'active.json').read_text())['version']
    old, folder = base / 'versions' / version, target / 'versions' / version
    folder.mkdir(parents=True, exist_ok=True)
    (target / 'active.json').write_text(json.dumps({'schema': 1, 'version': version}) + '\n', newline='\n')
    r = json.loads((old / 'record.json').read_text('utf-8'))
    keep = {k: r[k] for k in ('schema', 'region_id', 'attribution', 'license', 'license_url', 'bounds') if k in r}
    if 'bounds' in r.get('metadata', {}): keep['metadata'] = {'bounds': r['metadata']['bounds']}
    (folder / 'record.json').write_text(json.dumps(keep, indent=2, ensure_ascii=False) + '\n', 'utf-8', newline='\n')
    file = folder / name
    file.unlink(missing_ok=True)
    out, db = sqlite3.connect(file), sqlite3.connect(f'file:{(old / name).as_posix()}?immutable=1&mode=ro', uri=True)
    if part == 'extras':
        words(db, out, 'entries', "lat BETWEEN ? AND ? AND lon BETWEEN ? AND ?", (at[1] - around, at[1] + around, at[0] - around, at[0] + around))
        words(db, out, 'address_streets', "lat BETWEEN ? AND ? AND lon BETWEEN ? AND ?", (at[1] - around, at[1] + around, at[0] - around, at[0] + around))
    else:
        out.execute('CREATE TABLE tiles (zoom_level integer, tile_column integer, tile_row integer, tile_data blob)')
        out.execute('CREATE UNIQUE INDEX tile_index on tiles (zoom_level, tile_column, tile_row)')
        for z, n in around.items():
            x, y = square(z, *at)
            row = (1 << z) - 1 - y
            for t in db.execute('SELECT * FROM tiles WHERE zoom_level=? AND tile_column BETWEEN ? AND ? AND tile_row BETWEEN ? AND ?', (z, x - n, x + n, row - n, row + n)):
                if len(t[3]) < most: out.execute('INSERT INTO tiles VALUES (?,?,?,?)', t)
    out.commit(); out.execute('VACUUM'); out.close()
    print(region, part, file.stat().st_size)
cut('ad', '', 'package.mbtiles', {14: 2, 13: 1, 12: 1, 11: 1, 10: 1, 9: 1, 8: 1, 7: 1, 6: 1})
cut(sys.argv[2], '', 'package.mbtiles', {14: 0, 11: 0, 8: 0, 6: 0})
cut('us-co', '', 'package.mbtiles', {14: 1, 12: 0}, BOULDER)
cut('us-co', 'terrain', 'terrain.mbtiles', {12: 0, 11: 0, 10: 0, 9: 0}, BOULDER)
cut('us-co', 'overlays', 'overlays.mbtiles', {14: 1, 12: 0}, BOULDER)
cut('us-co', 'extras', 'extras.sqlite', .03, BOULDER)
names('ad', .02)
names('us-co', .02, BOULDER)
names(sys.argv[2], .02, least=0)
