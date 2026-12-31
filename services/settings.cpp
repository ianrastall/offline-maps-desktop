#include "settings.hpp"
#include <QDir>
#include <QStandardPaths>

// Up to 0.7.1 the program had another name, and so had its folder, which can hold downloaded maps as well.
static QString ownFolder(const QDir &local) {
    const QString now = local.filePath("Offline Maps"), before = local.filePath("Offline Maps C17");
    return QFileInfo::exists(now) || !QFileInfo::exists(before) || QDir().rename(before, now) ? now : before;
}

QString Settings::defaultFile() {
    QString folder = qEnvironmentVariable("LOCALAPPDATA");
    if (folder.isEmpty()) folder = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    return ownFolder(folder) + "/settings.ini";
}

QString Settings::moved(const QString &path, const QString &own) {
    const QString before = own + " C17/";
    return path.startsWith(before, Qt::CaseInsensitive) && !QFileInfo::exists(path) ? own + '/' + path.mid(before.size()) : path;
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
