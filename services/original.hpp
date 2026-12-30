#pragma once
#include <QString>

// What the installed Offline Maps has set. Its file is only read.
struct Original {
    QString folder;                      // the maps, or empty
    double lon = 0, lat = 0, zoom = -1;  // the last view; zoom -1: none
    bool miles = false;
    bool shading = true, contours = true, flood = true, lands = true, outdoor = true;     // what is laid on the map
};
Original readOriginal(const QString &file = {});       // empty: where the program keeps it
