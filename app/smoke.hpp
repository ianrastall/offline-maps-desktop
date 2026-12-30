#pragma once
#include "main_window.hpp"
#include <QApplication>

// Uses the window as a person would, once the maps are open, and ends the program with 0 if all went as expected.
// With a view ("longitude,latitude,zoom") it only takes a picture of that.
void checkWindow(QApplication &app, MainWindow &window, MapModel &model, SearchModel &search, PlacesModel &places, Settings &settings, const QString &maps, const QString &pictures, const QString &view);
