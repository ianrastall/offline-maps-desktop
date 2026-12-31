# From the original Offline Maps to this one

**From** [Offline Maps](https://github.com/ianrastall/offline-maps) (Windows 0.23.0: WinUI 3, a Rust core, and MapLibre in a WebView2 browser). Its repository stays: the maps are downloaded from there.
**To** this repository (C17 core, C++23, Qt 6 Widgets, MSVC).

There is no browser inside any more. The core reads the vector tiles and draws them itself; Qt writes the names, so that every script is shaped properly. The maps on disk are the same: nothing is downloaded again, and the map folder is only changed where a map is downloaded or updated.

The Android app stays in the old repository, with the Rust core it shares.

| Original | Here | State |
| --- | --- | --- |
| `store.rs`, `mbtiles.rs`, `mvt.rs`, `merge.rs` | `core/map.c`, `files_windows.c`, `tile.c`, `inflate.c` | Done for reading |
| `web/map.js` with MapLibre, `offline-maps-dark.json` | `core/draw.c`, `raster.c`, `labels.c`, `style.inc` (made by `tools/style.py`) | Done, except what is listed below |
| Overview of the world | the same file in `content/` | Done; borders are more complete when zoomed out |
| `MainWindow.Map` | `viewmodels/map_model.*`, `app/map_view.*`, `app/map_lettering.*` | Done |
| `search.rs`, `addresses.rs`, `places.rs` | `core/search.c`, `words.c`, `viewmodels/search_model.*`, `places_model.*`, `services/saved_places.*`, `app/search_panel.*` | Done for finding; the index of a map is made by `core/index.c`, that of addresses is still to come |
| `extras.rs`, `terrain.rs`, `overlays.rs` | `core/map.c`, `webp.c`, `terrain.c`, `labels.c`, `credits.c`, `app/layers_panel.*` | Done for showing and downloading. Places are taken ready-made only; the original can also make them from raw data |
| `download.rs`, `update.rs`, `store.rs`, regions window | `services/downloads.*`, `core/store.c`, `index.c`, `viewmodels/maps_model.*`, `app/maps_window.*` | Done for maps and for terrain, places, flood zones and lands |

## Steps

1. **The map.** All installed regions and the overview, dark, with names, road signs, scale and coordinates. Mouse, wheel and keyboard. It starts where the original was last, and then remembers its own place. *Done 30 December 2026.*
2. **Finding.** Search for towns, streets, addresses and places with the indexes that are already on disk, and the saved places. *Done 30 December 2026.*
3. **What lies on the map.** Fuel, charging and outdoor places, terrain shading, contour lines, flood zones, public lands. Each has a switch under **Layers**. *Done 30 December 2026, before step 2. Symbols for food, shops, sights, hotels and services followed in 0.4.0.*
4. **Installable.** Notices, per-user installer with its own Start entry **Offline Maps**. *Done 30 December 2026; the size of the text followed in 0.7.0.*
5. **Looking after maps.** Downloads and updates of the detailed maps with their search, and of terrain, stations, addresses, flood zones and lands: *built and tried with real downloads of small regions 30 December 2026.* Then: removing maps; import and export; saving a map picture.
6. **Replacing the original.** Since 0.8.0 this one has the plain name, and its installer removes the original after asking. *Done 30 December 2026, before the rest of step 5.*

## Different on purpose or not there yet

- Towns come from lists of our own, so they appear while typing. Results say in which region or country a town is, where that is certain.
- "Main Street Clinton" puts streets of that name in Clinton first, and "Springfield Illinois" is understood.
- Saved places are kept in a file of our own. Those of the original are taken over, also later ones; it does not get to know of ours.
- Dark only.
- Names along a street are straight and stand where the street is; MapLibre bends them.
- No hatching on danger areas, prisons and building sites, no arrows for one-way streets.
- Long road signs such as "EJE CENTRAL" wait until zoom 13.5, or they would cover a city.
- Fuel and charging have a switch of their own; the original showed them always.
- Food, shops, sights and services have 20 coloured symbols, the most important from zoom 15 and all from 17. The original had about 100 grey ones, benches and waste baskets among them. The map files hold no museums or attractions, so neither program can show those.
- The names of public lands are left out where there is no room, and places without a name show only their symbol.
- States and provinces are named from zoom 3.4 on, so that the names of countries have room.
