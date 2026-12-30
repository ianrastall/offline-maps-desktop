#include "original.hpp"
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

Original readOriginal(const QString &given) {
    Original o;
    const QString local = qEnvironmentVariable("LOCALAPPDATA");
    if (given.isEmpty() && local.isEmpty()) return o;
    QFile file(given.isEmpty() ? QDir(local).filePath("Jupiter/OfflineMaps/settings.json") : given);
    if (!file.open(QFile::ReadOnly) || file.size() > 1 << 20) return o;
    const QJsonObject s = QJsonDocument::fromJson(file.readAll()).object();
    QString folder = s.value("MapFolder").toString().trimmed();
    if (folder.isEmpty()) folder = QFileInfo(file).absoluteDir().filePath("Maps");
    folder = QDir::cleanPath(QDir::fromNativeSeparators(folder));
    if (QDir::isAbsolutePath(folder) && !folder.startsWith("//")) o.folder = folder;         // nothing from the network
    o.miles = s.value("Distances").toString() == "miles";
    o.shading = s.value("TerrainShading").toBool(true);
    o.contours = s.value("ContourLines").toBool(true);
    o.flood = s.value("FloodZones").toBool(true);
    o.lands = s.value("PublicLands").toBool(true);
    o.outdoor = s.value("OutdoorPlaces").toBool(true);
    const double lon = s.value("ViewLongitude").toDouble(999), lat = s.value("ViewLatitude").toDouble(999), zoom = s.value("ViewZoom").toDouble(-1);
    if (std::abs(lon) <= 180 && std::abs(lat) <= 85 && zoom >= 0 && zoom <= 24) { o.lon = lon; o.lat = lat; o.zoom = zoom; }
    return o;
}
