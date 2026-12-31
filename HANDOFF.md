# Handoff

**State** 30 December 2026: version 0.8.0 (plain name, hardened; it removes the original after asking), steps 1 to 4 of [the plan](docs/migration.md) and the downloads of step 5. It is published at <https://github.com/ianrastall/offline-maps-desktop>. The original at <https://github.com/ianrastall/offline-maps> also serves the places, flood zones, lands and some of the maps: its releases `extras`, `overlays` and those of the maps must stay. Release and Debug 7/7.

## How it fits together

- `core/` (C17, no GUI): `map.c` finds the regions and keeps up to 256 MB of tiles that were read. `tile.c` reads a vector tile. `draw.c` draws one square by the rules in `style.inc`, all regions of a rule in one go, so that nothing counts twice where regions overlap. `raster.c` is the exact-coverage rasteriser, with SSE2 and a plain C version that must give the same pixels. `labels.c` decides which names a view shows; the shell only measures and paints them.
- What is laid on the map: `webp.c` reads the pictures of heights (lossless WebP only), `terrain.c` makes shading and contour lines from them, and flood zones and lands are vector tiles like the map. Places come from `extras.sqlite`. `om_square.show` and `om_view.show` say which layers are wanted. `credits.c` says whom to name for what is in view; its table is made by `tools/credits.py`.
- `viewmodels/map_model.*` (Qt Core only): the view, drawing in the background, up to 320 MB of finished squares. While something new is drawn, the old squares stay, stretched.
- `app/`: lettering, mouse and keyboard, the window. It opens inside the free part of the screen, wherever the taskbar is.
- `pois.c`: which shops, sights and services are drawn, as what, and from how close (its grade). They come from layer `pois` of the tiles, which exists at level 14 only and has no museums or attractions. A feature of it has its symbol + 1 as kind and its grade as level. House numbers there are not names.
- `app/layers_panel.*`: a box for each layer, its colours and symbols, and "none here" or "zoom in" when nothing of it can be seen.
- `core/search.c` finds: towns in lists of our own (`%LOCALAPPDATA%\Offline Maps\places`, one file per region and version, made by `om_finder_learn` and mapped into memory), everything else in `search.sqlite` and `extras.sqlite`, the nearest regions first and those with a town named in the query before others. It stops when no farther region can have anything better. `words.c` compares names; its tables and the names of regions come from `tools/words.py`.
- `viewmodels/search_model.*` runs one search at a time and shows the best so far. `viewmodels/places_model.*` holds the one spot that is looked at and what is saved; `app/search_panel.*` shows both.
- `services/saved_places.*`: `%LOCALAPPDATA%\Offline Maps\saved-places.json`, in the format of the original with `taken` added: up to which id the file of the original has been taken over.
- `installer/`: `build.ps1` builds, tests and makes `OfflineMapsSetup.exe`; `test.ps1` tries installing, updating and removing with an identity of its own in a scratch folder. The `AppId` in `OfflineMaps.iss` never changes.
- Looking after maps, in the folder layout of the original, so that either program can do it: `services/downloads.*` (Qt Network) asks, downloads and resumes; `core/store.c` holds the lock, checks the file, and puts it in its place; `core/index.c` makes `search.sqlite`; `viewmodels/maps_model.*` runs one download at a time, and `app/maps_window.*` shows it. The map before is removed by `om_tidy_region` after the new one was opened; what is still in use is tried again (`replaced` in the settings).
- There are four kinds (`om_kind`), each with a folder, versions and a lock of its own: the map, `extras` (addresses, fuel, outdoor places), `terrain` and `overlays` (flood zones, public lands). Places are taken ready-made from the GitHub release `extras`, whose `manifest.json` says which file is current and its checksum; the original can also make them itself, this program cannot. Terrain is cut out of one archive of the world at Mapterhorn (PMTiles, 355 GB) for the bounds of the installed map: `om_install_terrain` in `store.c` finds the squares and joins what lies close together, and gets each part through a function that `downloads.cpp` gives it. If the archive is replaced meanwhile, the download begins again.
- `services/original.*` reads the folder, the last view, miles or kilometres and which layers were on from the settings of the installed Offline Maps. Own settings: `%LOCALAPPDATA%\Offline Maps\settings.ini`.

## To know

- The maps of neighbours overlap by up to 160 km with the same contents, so nothing says for certain in which region a town lies. Search names a region only if all that have the town agree; of two in one country it names the country.
- The size of the text (`text` in the settings, 80 to 200) is `om_view.text`: the core makes the names larger before it looks for room, so none lie on another, and fewer fit. Symbols stay as they are.
- `near` is a macro of `windows.h`; hence `om_hit.within`.
- Letters are compared with the ICU of Windows (`icu.dll`, from Windows 10 1903).
- Map packages are opened with `immutable=1` through the SQLite in Windows (`winsqlite3`): no locks, no writing. Keep it so. Only `store.c` and `downloads.cpp` write into the map folder. Test them with folders of their own, never with the maps of the user. Another program, such as a virus scanner, may have a new file open for a moment: `files_windows.c` tries again for half a second.
- Geofabrik has six servers under one name. On 30 December 2026 two of them (95.216.115.161 and 95.216.72.97) answered 403 for every map file, the others sent them. Which one a computer gets is chance, so `Downloads::openDoor` finds one that answers, by its address, and the certificate is still checked against the name. Real downloads of all four kinds were tried that day for us-dc, ad, li, american-oceania-w, mu and nl-utrecht (93 MB), also cut off and taken up again. What could be compared with the copies in the map folder of the original was the same.
- Since December 2026 each map of Geofabrik is in a folder of its own; `tools/words.py` changes the addresses.
- `downloads_test <source folder> --ask mc us-co` asks the real servers and downloads nothing; `--here <map folder>` does so for all but the places in that folder (34 seconds for 760 files); `--get <folder> <ids>` really downloads everything there is for these regions into that folder.
- Forcing data to a hard disk takes up to a second or more, longer than fetching a piece of terrain. `load_heights` therefore commits every five seconds, and when it stops for any reason.
- Our index of ten maps has the same entries as that of the original. Of three long streets or streams in Delaware it takes another point, and of a few words "I" in Greece and Cyprus it notes "interstate" differently.
- Visual C++ 14.52 at `/O2` takes the wrong branch for `if (kind < 2) … else if (kind == 3) …` on two bits just read. In `webp.c` that is a `switch`, which it gets right: leave it so. GCC and Clang, also with the undefined-behaviour checks, were right with both.
- In the table of `labels.c`, `least` is an area for water but a zoom for symbols.
- `core/style.inc` is generated: change `tools/style.py` or `tools/style/offline-maps-dark.json`.
- The overview file drops short pieces of borders and has no country names at zoom 0 and 1. `om_find(…, fine)` and `om_place_labels` take them from deeper levels.
- Pictures without a window: `offline-maps-cli … picture`, or `OfflineMaps --smoke-test <maps> <folder for pictures> <lon,lat,zoom>[,layers|places|maps|words to find[,go]]` with `QT_QPA_PLATFORM=offscreen`. Off screen, Qt only knows the fonts in `QT_QPA_FONTDIR`: boxes there do not mean boxes in the real window.
- `tests/maps` is cut from installed regions by `tools/small_maps.py`.

## Measured

16 threads, 2560 × 1640 pixels at 200 %, maps on `G:`. From nothing: Mexico City 0.6 s, Chicago 0.8 s, Delhi 0.4 s, and south-west Germany at zoom 6.4 1.6 s at half that size, since many large tiles meet there. These were single runs, some with others beside them.

Searching 536 regions on `G:`, a USB hard disk: towns anywhere after 0.2 s; what is near mostly within a second. To be sure that nothing better is farther away took 0.2 s to 5 s for common words, and up to 30 s where few fit, since then every region is asked. Making all lists took 5 min 40 s at normal priority; the window does it at low priority, which was not timed.

With all layers, a view of 1650 × 1200 pixels around Amsterdam took 0.2 s with the files in the cache of Windows, 0.1 s without layers. Read from `G:` for the first time it was 1.5 s. A tile of heights takes 1.9 ms.

293 tiles of heights from nine regions, and 39 made-up pictures, read exactly as Pillow reads them. Release and Debug drew eight views of the real maps alike.

## Not checked

The window has only run off screen so far. The real one, with mouse, screen and Windows fonts, still has to be tried.
- `bash tests/fuzz/run.sh [seconds] [seed]` feeds damaged tiles, archives, pictures, words and whole maps to the readers. Undefined behaviour or one byte beyond an allocation stops it.
- Up to 0.7.1 the program and its folders were called "Offline Maps C17". `services/settings.cpp` renames the data folder at the first start, and the installer removes the program under the old name.
