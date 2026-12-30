#pragma once
#include <QJsonObject>
#include <QString>
#include <vector>

struct SavedPlace {
    qint64 id = 0;
    QString name, note;
    double lat = 0, lon = 0;
    QString created, updated;
};

// The places someone has saved, in a file of our own. Each change is written at once, all of it or nothing.
class SavedPlaces {
public:
    static constexpr int mostPlaces = 10000, mostName = 120, mostNote = 2000;

    // A file that cannot be read is put aside rather than overwritten; `trouble` then says so.
    explicit SavedPlaces(const QString &file);
    const std::vector<SavedPlace> &all() const { return places_; }
    const SavedPlace *find(qint64 id) const;
    const QString &trouble() const { return trouble_; }

    // Takes over what is new in the file of Offline Maps, which is only read. What was taken once and then removed here does not come back.
    int import(const QString &file);

    static QString tidyName(const QString &name);        // as it is kept
    qint64 add(SavedPlace place);                        // its id, or 0: `trouble` says why
    bool change(qint64 id, const QString &name, const QString &note);
    bool remove(qint64 id);
    bool restore(const SavedPlace &place);               // one that was just removed
private:
    bool write(std::vector<SavedPlace> places, qint64 next, QJsonObject taken);
    QString file_, trouble_;
    std::vector<SavedPlace> places_;
    qint64 next_ = 1;
    QJsonObject taken_;                                  // for each file that was imported: the ids below this are known
    bool locked_ = false;                                // the file is unreadable and could not be put aside
};
