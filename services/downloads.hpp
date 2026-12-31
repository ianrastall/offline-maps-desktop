#pragma once
#include "offline_maps.h"
#include <QByteArray>
#include <QDate>
#include <QMutex>
#include <QNetworkRequest>
#include <QString>
#include <QUrl>
#include <array>
#include <functional>
#include <optional>
#include <vector>

// What a server says about a file
struct Remote {
    qint64 length = -1;
    QByteArray etag, modified;                           // as in the headers
    bool ranges = false;
    QDate day;                                           // of what is in it, if that is known
    QDate date() const;
};
using Area = std::array<double, 4>;                      // west, south, east, north
// What is in use of a region: its map, terrain and so on
struct Installed {
    QString version;
    Remote source;                                       // as it was then
    std::optional<Area> area;
    QByteArray sum, time;                                // of places: which file, and when the data in it are from
    int format = 0;
};
std::optional<Installed> readInstalled(const QString &folder, const char *id, om_kind kind);
struct Begun { qint64 here = 0, all = 0; };              // an unfinished download; terrain does not say how much it will be
Begun readBegun(const QString &folder, const char *id, om_kind kind);
QDate dateOf(const QByteArray &header);                  // of an HTTP date, or invalid
bool isNewer(const Remote &there, const Remote &here);   // neither the same file nor one that is older

enum class Trouble { None, Stopped, Busy, Refused, Missing, Network, Changed, Disk, Space, Damaged, NoMap };
struct Outcome {
    Trouble trouble = Trouble::None;
    bool same = false;                                   // there is nothing newer
    Remote remote;
    qint64 needed = 0, free = 0;                         // Trouble::Space
};
struct Wanted {
    om_offer offer;
    om_kind kind = OM_KIND_MAP;
    std::optional<Installed> here;
    std::optional<Area> area;                            // of its map, for terrain
};

// Gets maps and what goes with them from the servers, and has them checked and put in their place. Every call returns when all is done,
// so it is for a background thread. An unfinished download stays in the folder and goes on the next time if the file is still the same.
class Downloads {
public:
    enum Step { Asking, Loading, Checking, Indexing };
    using Tell = std::function<void(Step, qint64 done, qint64 all)>;
    using Stop = std::function<bool()>;
    struct Settings {                                    // other than usual in tests only
        QString server;                                  // instead of all others
        QStringList doors;                               // the addresses at which it can be reached, for Geofabrik
        int patience = 60'000;                           // milliseconds without a byte
        qint64 spare = qint64(256) << 20;                // left free on the disk
    };
    explicit Downloads(const Settings &s = {}) : set_(s) {}
    static QUrl home(const om_offer &offer, om_kind kind);

    // Asks whether there is something newer, a few at a time. A server that refuses is not asked again.
    void look(const std::vector<Wanted> &all, const std::function<void(size_t, const Outcome &)> &found, const Stop &stop) const;
    // `here` and `area` are read again.
    Outcome get(const QString &folder, const om_offer &offer, om_kind kind, const Tell &tell, const Stop &stop) const;
private:
    struct Job { const QString &staging; const om_offer &offer; om_kind kind; const Tell &tell; const Stop &stop; };
    Outcome load(const Job &job, const Remote &remote, Remote &got) const;
    Outcome getTerrain(const QString &folder, const Wanted &w, const Tell &tell, const Stop &stop) const;
    QUrl there(const QUrl &url) const;
    QNetworkRequest ask(const QUrl &url) const;
    void openDoor(const QUrl &url, const Stop &stop) const;
    const Settings set_;
    mutable QMutex mutex_;
    mutable QString door_;                               // the address of Geofabrik that is asked, or none in particular
};
