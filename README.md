# Offline Maps C17

A map of the world for Windows that needs no internet once your maps are downloaded, down to the street and the house number. It is a new, native version of [Offline Maps](https://github.com/ianrastall/offline-maps), with a C17 core and a C++23 window made with Qt 6, and no browser engine inside. It is an early version, called **Offline Maps C17** so that both can be installed.

![Chicago](docs/preview.png)

![Boulder, Colorado, with all layers](docs/layers.png)

![A search for Main Street in Louisville](docs/search.png)

## Install

Download `OfflineMapsC17Setup.exe` from the [latest release](https://github.com/ianrastall/offline-maps-c17/releases/latest) and run it. It is for 64-bit Windows 10 or 11, installs for the current user, needs no administrator rights, and adds **Offline Maps C17** to the Start menu. It is not signed, so Windows may warn about it.

It comes with a simple map of the world. For streets, press **Maps…** at the bottom right, choose a country or region and press **Download**. If you already have Offline Maps, its maps are used as they are. All detailed maps together take 140 GB; most countries take far less.

**Downloading** was tested with the real servers on 30 December 2026: maps, addresses and places, terrain, and flood zones and lands, for regions of up to 93 MB, also after an interruption. Much larger maps have not been tried yet. In version 0.7.0 a map from Geofabrik may be refused, because two of its six servers currently turn down every map. A later try may reach one that works. If something else goes wrong, please [say so](https://github.com/ianrastall/offline-maps-c17/issues).

## What it does

It shows the maps on your disk, those of Offline Maps included, and a map of the world where there are none. Terrain shading, contour lines, public lands, flood zones, campgrounds, shelters, drinking water, toilets, fuel and charging are drawn where they are installed. You can search all of it for towns, streets, addresses and places, and save places of your own. Maps, and all that is laid on them, can be downloaded and updated in the program. What is still to come is in [the plan](docs/migration.md).

## Using it

Drag to move, scroll or double-click to zoom. **A−** and **A+** make the text on the map smaller or larger. **World** shows everything. **Layers** says what the colours and symbols mean and switches each layer on or off. Click a symbol to see what it is. Right-click saves a place or copies its coordinates.

**Search** at the top left takes a town, a street, an address, a kind of place such as "gas station", or coordinates; add a town to a street to find it there. Enter goes to the first result, and **Save Place…** keeps it. **Saved Places** lists what you have saved, also as stars on the map. Places saved in Offline Maps are taken over; its own file is not changed.

**Maps…** at the bottom right lists 540 countries and regions, and which are on this computer. Choose some and press **Download**. The other tabs do the same for what goes with a map: **Addresses and Places**, **Terrain**, and **Flood Zones and Lands** in the United States. A region needs its map first. **Check for Newer Versions** asks the servers about all that is here and lists what is newer. The one before stays in use until the new one is complete and checked. Stopping loses nothing: the download goes on from there next time.

When the program first runs, it lists all cities, towns and villages in the background. For all regions of the world that takes several minutes and 95 MB. Until then, places far away take longer to find.

Ctrl+F goes to the search box. F11 fills the screen, Esc leaves it. The arrow keys, + and − and Home work too.

## Building

This needs Visual Studio 2026 with C++, CMake 3.28, Ninja, PowerShell 7 and Qt 6.12 for MSVC (x64). In an x64 developer prompt of Visual Studio, with `Qt6_ROOT` set to the folder of Qt:

```powershell
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release
```

`tools\preview.ps1` puts a copy that runs by itself into `build\preview`. `installer\build.ps1` builds, tests and makes `OfflineMapsC17Setup.exe` (needs Inno Setup 6). It installs beside Offline Maps and without changing it. `installer\test.ps1` tries installing, updating and removing in a scratch folder. Removing the program keeps settings and saved places. See [HANDOFF.md](HANDOFF.md) for how it fits together.

## Licence

The program is in the public domain ([Unlicense](LICENSE)). Maps, style and Qt have terms of their own: [NOTICE.md](NOTICE.md).
