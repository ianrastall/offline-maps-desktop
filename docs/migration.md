# Offline Maps on Oberon

**From** `D:\jupiter\offline-maps` (Windows 0.23.0: WinUI 3, a Rust core, and MapLibre in a WebView2 browser). It stays untouched and installed.
**To** `D:\oberon\offline-maps` (C17 core, C++23, Qt 6 Widgets, MSVC).

There is no browser inside any more. The core reads the vector tiles and draws them itself; Qt writes the names, so that every script is shaped properly. The maps on disk are the same: nothing is downloaded again, and nothing in the map folder is ever changed.

The Android app stays in the old repository, with the Rust core it shares.

| Original | Oberon | State |
| --- | --- | --- |
| `store.rs`, `mbtiles.rs`, `mvt.rs`, `merge.rs` | `core/map.c`, `files_windows.c`, `tile.c`, `inflate.c` | Done for reading |
| `web/map.js` with MapLibre, `offline-maps-dark.json` | `core/draw.c`, `raster.c`, `labels.c`, `style.inc` (made by `tools/style.py`) | Done, except what is listed below |
| Overview of the world | the same file in `content/` | Done; borders are more complete when zoomed out |
| `MainWindow.Map` | `viewmodels/map_model.*`, `app/map_view.*`, `app/map_lettering.*` | Done |
| `search.rs`, `addresses.rs`, `places.rs` | `core/search.c`, `words.c`, `viewmodels/search_model.*`, `places_model.*`, `services/saved_places.*`, `app/search_panel.*` | Done for finding; making the indexes is step 5 |
| `extras.rs`, `terrain.rs`, `overlays.rs` | `core/map.c`, `webp.c`, `terrain.c`, `labels.c`, `credits.c`, `app/layers_panel.*` | Done for showing; making and downloading them is step 5 |
| Regions, downloads, updates | – | Step 5 |

## Steps

1. **The map.** All installed regions and the overview, dark, with names, road signs, scale and coordinates. Mouse, wheel and keyboard. It starts where the original was last, and then remembers its own place. *Done 30 December 2026.*
2. **Finding.** Search for towns, streets, addresses and places with the indexes that are already on disk, and the saved places. *Done 30 December 2026.*
3. **What lies on the map.** Fuel, charging and outdoor places, terrain shading, contour lines, flood zones, public lands. Each has a switch under **Layers**. *Done 30 December 2026, before step 2. Symbols for shops and sights are still to come.*
4. **Installable.** Notices, per-user installer with its own Start entry **Offline Maps C17**. *Done 30 December 2026, except a setting for the text size.*
5. **Looking after maps.** Regions window with downloads and updates, import and export, saving a map picture.
6. **Replacing the original.** Only once steps 2 to 5 are done.

## Different on purpose or not there yet

- Towns come from lists of our own, so they appear while typing. Results say in which region or country a town is, where that is certain.
- "Main Street Clinton" puts streets of that name in Clinton first, and "Springfield Illinois" is understood.
- Saved places are kept in a file of our own. Those of the original are taken over, also later ones; it does not get to know of ours.
- Dark only, as all of Oberon.
- Names along a street are straight and stand where the street is; MapLibre bends them.
- No hatching on danger areas, prisons and building sites, no arrows for one-way streets, no symbols for shops and sights.
- Long road signs such as "EJE CENTRAL" wait until zoom 13.5, or they would cover a city.
- Fuel and charging have a switch of their own; the original showed them always.
- The names of public lands are left out where there is no room, and places without a name show only their symbol.
- States and provinces are named from zoom 3.4 on, so that the names of countries have room.
