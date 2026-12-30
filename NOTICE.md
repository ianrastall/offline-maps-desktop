# What Offline Maps is made of

**The program** is in the public domain. See LICENSE.

**Qt 6** (Core, Gui, Network, Widgets and the plugins for the Windows platform and its encryption) is used under the GNU Lesser General Public License, version 3: `LGPL-3.0-only.txt` and `GPL-3.0-only.txt`. It is linked dynamically: you may replace the Qt files beside the program with your own build of the same version. Its source is at <https://download.qt.io/archive/qt/>. Work of others inside Qt is listed in `Qt-third-party.txt`.

**The Microsoft Visual C++ runtime** is included under the terms of Visual Studio for redistributable files.

**The maps** are © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), prepared by [Geofabrik](https://www.geofabrik.de/) in the Shortbread schema, under the [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). So are fuel, charging and outdoor places. They do not come with the program; a few tiles are in `tests/maps`.

**Heights**, for shading and contour lines, come from [Mapterhorn](https://mapterhorn.com/attribution), which joins the elevation models of many countries. The window names those in view, and all of them with their licences when the pointer rests on the line. **Flood zones** are from the FEMA National Flood Hazard Layer and **public lands** from the USGS PAD-US, both in the public domain. They do not come with the program either.

**The map of the world** is made from [Natural Earth](https://www.naturalearthdata.com/), which is in the public domain.


**The colours and widths** come from VersaTiles Style 7.0.1 (`colorful-dark`), <https://github.com/versatiles-org/versatiles-style>, as changed for Offline Maps, under the MIT License:

```text
MIT License

Copyright (c) 2023-2026 yetzt, Michael Kreil

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
