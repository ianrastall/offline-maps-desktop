# Offline Maps C17

A map of the world that needs no internet, down to the street and the house number. A native preview of Offline Maps on the [Oberon](../README.md) stack: C17 core, C++23 view model, Qt 6 window. No browser engine inside.

![Chicago](docs/preview.png)

![Boulder, Colorado, with all layers](docs/layers.png)

![A search for Main Street in Louisville](docs/search.png)

It shows the maps on your disk, those of Offline Maps included, and a map of the world where there are none. Terrain shading, contour lines, public lands, flood zones, campgrounds, shelters, drinking water, toilets, fuel and charging are drawn where they are installed. You can search all of it for towns, streets, addresses and places, and save places of your own. Maps, and all that is laid on them, can be downloaded and updated in the program. What is still to come is in [the plan](docs/migration.md).

## Using it

Drag to move, scroll or double-click to zoom. **A−** and **A+** make the text on the map smaller or larger. **World** shows everything. **Layers** says what the colours and symbols mean and switches each layer on or off. Click a symbol to see what it is. Right-click saves a place or copies its coordinates.

**Search** at the top left takes a town, a street, an address, a kind of place such as "gas station", or coordinates; add a town to a street to find it there. Enter goes to the first result, and **Save Place…** keeps it. **Saved Places** lists what you have saved, also as stars on the map. Places saved in Offline Maps are taken over; its own file is not changed.

**Maps…** at the bottom right lists 540 countries and regions, and which are on this computer. Choose some and press **Download**. The other tabs do the same for what goes with a map: **Addresses and Places**, **Terrain**, and **Flood Zones and Lands** in the United States. A region needs its map first. **Check for Newer Versions** asks the servers about all that is here and lists what is newer. The one before stays in use until the new one is complete and checked. Stopping loses nothing: the download goes on from there next time.

When the program first runs, it lists all cities, towns and villages in the background. For all regions of the world that takes several minutes and 95 MB. Until then, places far away take longer to find.

 Ctrl+F goes to the search box. F11 fills the screen, Esc leaves it. The arrow keys, + and − and Home work too.

## Building

With MSVC, the Windows SDK, Qt 6.12, CMake and Ninja set up:

```powershell
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release
```

In the Oberon workspace: `pwsh -NoProfile -File D:\oberon\build.ps1 offline-maps Release`. Then `tools\preview.ps1` puts a copy that runs by itself into `build\preview`.

`installer\build.ps1` builds, tests and makes `OfflineMapsC17Setup.exe` with Inno Setup 6. It installs for the current user only, beside Offline Maps and without changing it. `installer\test.ps1` tries installing, updating and removing in a scratch folder. Removing the program keeps settings and saved places.

## Licence

The program is in the public domain ([Unlicense](LICENSE)). Maps, style and Qt have terms of their own: [NOTICE.md](NOTICE.md).
