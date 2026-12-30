#pragma once
#include "offline_maps.h"
#include <QByteArray>
#include <QDate>
#include <QString>
#include <QUrl>
#include <functional>
#include <optional>
#include <vector>

// What a server says about a file
struct Remote {
    qint64 length = -1;
    QByteArray etag, modified;                           // as in the headers
    bool ranges = false;
    QDate date() const;
};
// The map of a region that is in use
struct Installed {
    QString version;
    Remote source;                                       // as it was then
};
struct Begun { qint64 here = 0, all = 0; };              // an unfinished download
Begun readBegun(const QString &folder, const char *id);
std::optional<Installed> readInstalled(const QString &folder, const char *id);
QDate dateOf(const QByteArray &header);                  // of an HTTP date, or invalid
bool isNewer(const Remote &there, const Remote &here);   // neither the same file nor one that is older

enum class Trouble { None, Stopped, Busy, Refused, Missing, Network, Disk, Space, Damaged };
struct Outcome {
    Trouble trouble = Trouble::None;
    bool same = false;                                   // there is nothing newer
    Remote remote;
    qint64 needed = 0, free = 0;                         // Trouble::Space
};

// Gets maps from the servers and has them checked and put in their place. Every call returns when all is done, so it is for a background
// thread. An unfinished download stays in the folder and goes on the next time if the file is still the same.
class Downloads {
public:
    enum Step { Asking, Loading, Checking, Indexing };
    using Tell = std::function<void(Step, qint64 done, qint64 all)>;
    using Stop = std::function<bool()>;
    struct Settings {                                    // other than usual in tests only
        QString server;                                  // instead of all others
        int patience = 60'000;                           // milliseconds without a byte
        qint64 spare = qint64(256) << 20;                // left free on the disk
    };
    explicit Downloads(const Settings &s = {}) : set_(s) {}

    // Asks about several files, a few at a time. A server that refuses is not asked again.
    void look(const std::vector<om_offer> &offers, const std::function<void(size_t, const Outcome &)> &found, const Stop &stop) const;
    Outcome get(const QString &folder, const om_offer &offer, const Tell &tell, const Stop &stop) const;
private:
    Outcome load(const QString &folder, const om_offer &offer, const Remote &remote, Remote &got, const Tell &tell, const Stop &stop) const;
    QUrl address(const om_offer &offer) const;
    const Settings set_;
};
