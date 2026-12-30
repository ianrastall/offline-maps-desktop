#include "settings.hpp"
#include <QDir>
#include <QStandardPaths>

QString Settings::defaultFile() {
    QString folder = qEnvironmentVariable("LOCALAPPDATA");
    if (folder.isEmpty()) folder = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    return QDir(folder).filePath("Offline Maps C17/settings.ini");
}

bool Settings::flag(const char *name, bool otherwise) const {
    const QString v = text(name);
    return v == "true" ? true : v == "false" ? false : otherwise;
}
int Settings::number(const char *name, int otherwise, int least, int most) const {
    bool ok = false;
    const int v = text(name).toInt(&ok);
    return ok && v >= least && v <= most ? v : otherwise;
}
void Settings::set(const char *name, const QVariant &value) {
    if (store_.value(name) != value) store_.setValue(name, value);
}
