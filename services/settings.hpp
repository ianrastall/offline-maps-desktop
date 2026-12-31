#pragma once
#include <QByteArray>
#include <QSettings>
#include <QString>

// What the program remembers, in a small text file. Values that make no sense are as if they were not there.
class Settings {
public:
    explicit Settings(const QString &file) : store_(file, QSettings::IniFormat) {}
    static QString defaultFile();
    // A path in our folder as it is now, if it is one from when the program had another name
    static QString moved(const QString &path, const QString &own);

    bool flag(const char *name, bool otherwise) const;
    int number(const char *name, int otherwise, int least, int most) const;
    QString text(const char *name) const { return store_.value(name).toString(); }
    QByteArray bytes(const char *name) const { return store_.value(name).toByteArray(); }
    void set(const char *name, const QVariant &value);      // written shortly after, and at the latest when closed
    QString file() const { return store_.fileName(); }
    void write() { store_.sync(); }
private:
    QSettings store_;
};
