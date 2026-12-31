#include "main_window.hpp"
#include "map_lettering.hpp"
#include "original.hpp"
#include "smoke.hpp"
#include "theme.hpp"
#include <QApplication>
#include <QDir>
#include <QTemporaryDir>
#include <windows.h>
#include <shobjidl.h>

int main(int argc, char **argv) {
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);      // never from the folder a file was opened in
    SetCurrentProcessExplicitAppUserModelID(L"Oberon.OfflineMaps");
    CreateMutexW(nullptr, FALSE, L"Oberon.OfflineMaps");      // tells the installer that it is open
    QApplication app(argc, argv);
    app.setApplicationName("Offline Maps");
    app.setApplicationVersion(om_version());
    app.setOrganizationName("Oberon");
    applyOberonDark(app);
    const QStringList args = app.arguments();
    // --smoke-test <maps> [<folder for pictures> [<view>]]: a check, which neither reads nor changes what the user has set
    const qsizetype smoke = args.indexOf("--smoke-test");
    QTemporaryDir scratch;
    Settings settings(smoke >= 0 ? scratch.filePath("settings.ini") : Settings::defaultFile());
    const Original original = smoke >= 0 ? Original{} : readOriginal();
    MapLettering lettering(app.font());
    MapModel model(lettering);
    const QDir own = QFileInfo(settings.file()).absoluteDir();
    SearchModel search(own.filePath("places"), original.miles);
    PlacesModel places(own.filePath("saved-places.json"));
    const QStringList replaced = settings.text("replaced").split(',', Qt::SkipEmptyParts);
    // The check neither asks a server nor writes to the maps it is given.
    MapsModel maps(own.filePath("Maps"), replaced, {.server = smoke >= 0 ? "http://127.0.0.1:9" : QString()});
    MainWindow window(model, search, places, maps, settings, app.applicationDirPath() + "/world-overview.mbtiles", original);
    bool ok = false;
    const double zoom = settings.text("zoom").toDouble(&ok);
    const om_point at{settings.text("longitude").toDouble(), settings.text("latitude").toDouble()};
    if (ok && zoom >= 0 && std::abs(at.x) <= 180 && std::abs(at.y) <= 86) model.show(at, zoom);
    else if (original.zoom >= 0) model.show({original.lon, original.lat}, original.zoom);
    else model.world();
    if (smoke >= 0) checkWindow(app, window, model, search, places, settings, args.value(smoke + 1), args.value(smoke + 2), args.value(smoke + 3));
    window.show();
    const QString chosen = Settings::moved(settings.text("maps"), own.path());
    window.openMaps(smoke >= 0 ? args.value(smoke + 1) : chosen.isEmpty() ? original.folder : chosen);
    return app.exec();
}
