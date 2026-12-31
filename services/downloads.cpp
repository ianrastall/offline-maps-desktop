#include "downloads.hpp"
#include <QDateTime>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QHash>
#include <QHostInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSaveFile>
#include <QSet>
#include <QStorageInfo>
#include <QThread>
#include <QTimeZone>
#include <QTimer>
#include <algorithm>
#include <io.h>
#include <memory>

namespace {
constexpr int atOnce = 4;
constexpr qint64 largest = qint64(8) << 30;
const QString releases = "https://github.com/ianrastall/offline-maps/releases/download/", placesList = releases + "extras/manifest.json", world = "https://download.mapterhorn.com/planet.pmtiles";
constexpr int placesFormat = 2;
bool ofGeofabrik(const QUrl &url) { return url.host() == "download.geofabrik.de"; }

QNetworkRequest asking(const QUrl &url, int patience) {
    QNetworkRequest r(url);
    r.setRawHeader("User-Agent", QByteArray("OfflineMapsC17/") + om_version());
    r.setRawHeader("Accept-Encoding", "identity");
    r.setRawHeader("Cache-Control", "no-cache");         // or the server answers with what it had last week
    r.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    r.setTransferTimeout(patience);
    return r;
}
Remote described(const QNetworkReply &r) {
    Remote s;
    bool ok = false;
    const qint64 n = r.rawHeader("Content-Length").trimmed().toLongLong(&ok);
    if (ok) s.length = n;
    s.etag = r.rawHeader("ETag").trimmed();
    s.modified = r.rawHeader("Last-Modified").trimmed();
    s.ranges = r.rawHeader("Accept-Ranges").trimmed().toLower() == "bytes";
    return s;
}
int statusOf(const QNetworkReply &r) { return r.attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt(); }
Trouble troubleOf(const QNetworkReply &r) {
    const int status = statusOf(r);
    if (status == 401 || status == 403 || status == 429 || status == 451) return Trouble::Refused;
    if (status == 404 || status == 410) return Trouble::Missing;
    return r.error() == QNetworkReply::NoError && (status == 200 || status == 206) ? Trouble::None : Trouble::Network;
}
bool strong(const QByteArray &etag) { return !etag.isEmpty() && !etag.startsWith("W/"); }

struct Staged { Remote remote; qint64 here = -1; };
Staged readStaged(const QString &folder) {
    Staged s;
    QFile f(folder + "/download.json");
    if (!f.open(QFile::ReadOnly) || f.size() > 1 << 16) return s;
    const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
    s.remote.etag = o.value("etag").toString().toUtf8();
    s.remote.modified = o.value("last_modified").toString().toUtf8();
    s.remote.length = o.value("total").toInteger(-1);
    const QFileInfo part(folder + "/package.part");
    if (part.exists()) s.here = part.size();
    return s;
}
bool writeStaged(const QString &folder, const QString &url, const Remote &r) {
    const auto text = [](const QByteArray &s) { return s.isEmpty() ? QJsonValue() : QJsonValue(QString::fromUtf8(s)); };
    QSaveFile f(folder + "/download.json");
    f.setDirectWriteFallback(false);
    const QByteArray all = QJsonDocument(QJsonObject{{"url", url}, {"etag", text(r.etag)}, {"last_modified", text(r.modified)}, {"total", r.length >= 0 ? QJsonValue(r.length) : QJsonValue()}}).toJson();
    return f.open(QFile::WriteOnly) && f.write(all) == all.size() && f.commit();
}
bool clearStaged(const QString &folder) {
    for (const char *name : {"/package.part", "/download.json"}) if (QFile::exists(folder + name) && !QFile::remove(folder + name)) return false;
    return true;
}
// Runs until the answer is complete, or somebody has had enough.
void await(QNetworkReply &r, const Downloads::Stop &stop) {
    QEventLoop loop;
    QTimer look;
    QObject::connect(&r, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    QObject::connect(&look, &QTimer::timeout, &loop, [&] { if (stop()) r.abort(); });
    look.start(100);
    if (!r.isFinished()) loop.exec();
}
}

QDate dateOf(const QByteArray &header) {
    // "Sat, 14 Nov 2026 04:08:42 GMT"
    const QString s = QString::fromLatin1(header).section(", ", 1);
    return QLocale::c().toDate(s.section(' ', 0, 2), "dd MMM yyyy");
}
QDate Remote::date() const { return day.isValid() ? day : dateOf(modified); }
static QDateTime timeOf(const QByteArray &header) {
    return {dateOf(header), QTime::fromString(QString::fromLatin1(header).section(' ', 4, 4), "hh:mm:ss"), QTimeZone::UTC};
}
bool isNewer(const Remote &there, const Remote &here) {
    if (there.length == here.length && (there.etag.isEmpty() || here.etag.isEmpty() ? there.modified == here.modified && !there.modified.isEmpty() : there.etag == here.etag)) return false;
    const QDateTime a = timeOf(there.modified), b = timeOf(here.modified);
    return !(a.isValid() && b.isValid() && a <= b);      // some caches answer with an older file
}

static QString baseOf(const QString &folder, const char *id, om_kind kind) {
    char out[1024];
    om_kind_folder(folder.toUtf8().constData(), id, kind, out, sizeof out);
    return QString::fromUtf8(out);
}
Begun readBegun(const QString &folder, const char *id, om_kind kind) {
    const QString staging = baseOf(folder, id, kind) + "/staging";
    if (kind == OM_KIND_TERRAIN) return {QFile::exists(staging + "/staging.json") ? QFileInfo(staging + "/terrain.part.mbtiles").size() : 0, 0};
    const Staged s = readStaged(staging);
    return s.here > 0 && s.remote.length >= s.here ? Begun{s.here, s.remote.length} : Begun{};
}
std::optional<Installed> readInstalled(const QString &folder, const char *id, om_kind kind) {
    const auto read = [](const QString &file) {
        QFile f(file);
        return f.open(QFile::ReadOnly) && f.size() < 1 << 20 ? QJsonDocument::fromJson(f.readAll()).object() : QJsonObject();
    };
    static const char *const files[OM_KINDS] = {"/package.mbtiles", "/extras.sqlite", "/terrain.mbtiles", "/overlays.mbtiles"};
    const QString base = baseOf(folder, id, kind);
    const QString version = read(base + "/active.json").value("version").toString();
    if (version.isEmpty() || version.contains('/') || version.contains('\\') || version.contains("..")) return {};
    const QFileInfo file(base + "/versions/" + version + files[kind]);
    if (!file.exists()) return {};
    const QJsonObject record = read(base + "/versions/" + version + "/record.json"), source = record.value("source").toObject();
    Installed i{.version = version, .source = {.length = file.size(), .etag = source.value("etag").toString().toUtf8(), .modified = source.value("last_modified").toString().toUtf8()}};
    if (kind == OM_KIND_MAP) i.source.length = record.value("byte_length").toInteger(-1);
    if (kind == OM_KIND_PLACES) {
        i.sum = record.value("prepared").toObject().value("sha256").toString().toLatin1();
        i.time = record.value("data_timestamp").toString().toLatin1();
        i.format = record.value("extract_version").toInt(1);
        i.source.day = QDate::fromString(QString::fromLatin1(i.time.left(10)), Qt::ISODate);
    }
    const QJsonObject box = (kind == OM_KIND_MAP ? record.value("metadata").toObject() : record).value("bounds").toObject();
    if (box.size() == 4) i.area = Area{box.value("west").toDouble(), box.value("south").toDouble(), box.value("east").toDouble(), box.value("north").toDouble()};
    return i;
}

namespace {
// The list of files with places, by region
struct Prepared { qint64 bytes; QByteArray sum, time; };
std::optional<QHash<QByteArray, Prepared>> readList(const QByteArray &json) {
    const QJsonObject o = QJsonDocument::fromJson(json).object(), all = o.value("extras").toObject();
    if (o.value("schema").toInt() != 1) return {};
    QHash<QByteArray, Prepared> list;
    for (auto i = all.begin(); i != all.end(); ++i) {
        const QJsonObject p = i->toObject();
        const Prepared f{p.value("bytes").toInteger(), p.value("sha256").toString().toLatin1(), p.value("data_timestamp").toString().toLatin1()};
        if (p.value("file").toString() == i.key() + "-extras.sqlite" && p.value("extras_schema").toInt() == 2 && p.value("extract_version").toInt() == placesFormat && f.bytes > 0 && f.sum.size() == 64) list.insert(i.key().toUtf8(), f);
    }
    return list;
}
bool isNewer(const Prepared &there, const Installed &here) {
    // The times are written in such a way that they can be compared as text.
    return here.format < placesFormat || (here.sum != there.sum && (there.time.isEmpty() || here.time.isEmpty() || there.time > here.time));
}
Remote describe(const Prepared &p) { return {.length = p.bytes, .day = QDate::fromString(QString::fromLatin1(p.time.left(10)), Qt::ISODate)}; }
bool newGround(const Remote &there, const Wanted &w) {
    const Remote &here = w.here->source;
    const bool same = there.etag.isEmpty() || here.etag.isEmpty() ? there.modified == here.modified && !there.modified.isEmpty() : there.etag == here.etag;
    return !same || (w.area && w.here->area && !om_same_ground(w.area->data(), w.here->area->data()));
}
}

QUrl Downloads::home(const om_offer &o, om_kind kind) {
    return kind == OM_KIND_MAP ? QUrl(QString::fromUtf8(o.url)) : kind == OM_KIND_TERRAIN ? QUrl(world) : QUrl(releases + QString(kind == OM_KIND_PLACES ? "extras/%1-extras.sqlite" : "overlays/%1-overlays.mbtiles").arg(o.id));
}
QUrl Downloads::there(const QUrl &url) const { return set_.server.isEmpty() ? url : QUrl(set_.server + url.path()); }
QNetworkRequest Downloads::ask(const QUrl &url) const {
    QUrl to = there(url);
    const QMutexLocker lock(&mutex_);
    if (!ofGeofabrik(url) || door_.isEmpty()) return asking(to, set_.patience);
    const QString name = to.host();
    const QByteArray host = to.authority().toLatin1();
    to.setHost(door_);
    QNetworkRequest r = asking(to, set_.patience);
    r.setRawHeader("Host", host);
    r.setPeerVerifyName(name);                           // the certificate must still be that of Geofabrik
    return r;
}
// Geofabrik has several servers under one name. In December 2026 two of six refused every map, while the others sent them.
// This finds one that knows the file. If all refuse, that is the answer.
void Downloads::openDoor(const QUrl &url, const Stop &stop) const {
    if (!ofGeofabrik(url)) return;
    QStringList doors = set_.doors;
    if (set_.server.isEmpty()) {
        auto all = QHostInfo::fromName(url.host()).addresses();
        std::ranges::stable_sort(all, {}, [](const QHostAddress &a) { return a.protocol() != QAbstractSocket::IPv4Protocol; });      // not every computer reaches the others
        for (const QHostAddress &a : all.first(std::min<qsizetype>(all.size(), 8))) doors << a.toString();
    }
    QNetworkAccessManager net;
    for (const QString &door : doors) {
        { const QMutexLocker lock(&mutex_); door_ = door; }
        const std::unique_ptr<QNetworkReply> r(net.head(ask(url)));
        await(*r, stop);
        if (stop()) return;
        if (const Trouble t = troubleOf(*r); t != Trouble::Refused && t != Trouble::Network) return;
    }
    const QMutexLocker lock(&mutex_);
    door_.clear();
}

void Downloads::look(const std::vector<Wanted> &all, const std::function<void(size_t, const Outcome &)> &found, const Stop &stop) const {
    // One question answers it for all terrain, and one for all places.
    struct Question { QUrl url; om_kind kind; std::vector<size_t> about; QString host; };
    std::vector<Question> questions;
    size_t shared[OM_KINDS] = {};
    for (size_t i = 0; i < all.size(); ++i) {
        const om_kind kind = all[i].kind;
        const bool alone = kind == OM_KIND_MAP || kind == OM_KIND_LANDS;
        if (alone || !shared[kind]) {
            const QUrl url = kind == OM_KIND_PLACES ? QUrl(placesList) : home(all[i].offer, kind);
            questions.push_back({url, kind, {}, there(url).host()});
            shared[kind] = questions.size();
        }
        questions[alone ? questions.size() - 1 : shared[kind] - 1].about.push_back(i);
    }
    if (const auto q = std::ranges::find_if(questions, [](const Question &a) { return ofGeofabrik(a.url); }); q != questions.end()) openDoor(q->url, stop);
    if (stop()) return;
    QNetworkAccessManager net;
    QEventLoop loop;
    QSet<QString> refused;
    size_t next = 0;
    int running = 0;
    bool stopped = false;
    const auto answer = [&](const Question &q, Trouble t, const Remote &remote, const QByteArray &body) {
        const auto list = q.kind == OM_KIND_PLACES && t == Trouble::None ? readList(body) : std::nullopt;
        if (q.kind == OM_KIND_PLACES && t == Trouble::None && !list) t = Trouble::Damaged;
        for (size_t i : q.about) {
            const Wanted &w = all[i];
            Outcome o{.trouble = t, .remote = remote};
            if (t == Trouble::None && q.kind == OM_KIND_PLACES) {
                const auto p = list->constFind(w.offer.id);
                if (p == list->constEnd()) o.trouble = Trouble::Missing;
                else { o.remote = describe(*p); o.same = w.here && !isNewer(*p, *w.here); }
            } else if (t == Trouble::None && q.kind == OM_KIND_TERRAIN) {
                o.same = w.here && !newGround(remote, w);
                o.remote.length = w.offer.bytes[OM_KIND_TERRAIN];
            } else if (t == Trouble::None) o.same = w.here && !isNewer(remote, w.here->source);
            found(i, o);
        }
    };
    std::function<void()> more = [&] {
        while (running < atOnce && next < questions.size() && !stopped) {
            const Question &q = questions[next++];
            if (refused.contains(q.host)) { answer(q, Trouble::Refused, {}, {}); continue; }
            QNetworkReply *r = q.kind == OM_KIND_PLACES ? net.get(ask(q.url)) : net.head(ask(q.url));
            ++running;
            QObject::connect(r, &QNetworkReply::finished, &loop, [&, r] {
                --running;
                r->deleteLater();
                if (!stopped) {
                    const Trouble t = troubleOf(*r);
                    if (t == Trouble::Refused) refused.insert(q.host);
                    answer(q, t, described(*r), q.kind == OM_KIND_PLACES ? r->read(8 << 20) : QByteArray());
                    more();
                }
                if (!running) loop.quit();
            });
        }
    };
    QTimer look;
    QObject::connect(&look, &QTimer::timeout, &loop, [&] {
        if (stopped || !stop()) return;
        stopped = true;
        for (QNetworkReply *r : net.findChildren<QNetworkReply *>()) r->abort();
        if (!running) loop.quit();
    });
    look.start(100);
    more();
    if (running) loop.exec();
}

Outcome Downloads::load(const Job &job, const Remote &remote, Remote &got) const {
    const QString &staging = job.staging;
    const QString url = home(job.offer, job.kind).toString();
    // What is there already is only of use if it is the beginning of the same file.
    const Staged s = readStaged(staging);
    qint64 from = 0;
    if (s.here > 0 && strong(remote.etag) && s.remote.etag == remote.etag && s.remote.length == remote.length && s.here <= remote.length && (remote.ranges || s.here == remote.length)) from = s.here;
    else if (!clearStaged(staging)) return {.trouble = Trouble::Disk};
    got = remote;
    if (remote.length > 0 && from == remote.length) return {};

    // The index for searching is up to a third as large as the map.
    const int part = job.kind == OM_KIND_MAP ? 3 : 100;
    const auto room = [&](qint64 length) -> Outcome {
        const qint64 needed = length - from + length / part + set_.spare, free = QStorageInfo(staging).bytesAvailable();
        return free < needed ? Outcome{.trouble = Trouble::Space, .needed = needed, .free = free} : Outcome{};
    };
    if (const Outcome o = room(remote.length); o.trouble != Trouble::None) return o;
    QFile file(staging + "/package.part");
    if (!writeStaged(staging, url, remote) || !file.open(QFile::ReadWrite) || !file.resize(from) || !file.seek(from)) return {.trouble = Trouble::Disk};

    QNetworkAccessManager net;
    QNetworkRequest request = ask(QUrl(url));
    if (from) {
        request.setRawHeader("Range", "bytes=" + QByteArray::number(from) + "-");
        request.setRawHeader("If-Range", remote.etag);
    }
    const std::unique_ptr<QNetworkReply> r(net.get(request));
    r->setReadBufferSize(8 << 20);                       // a slow disk slows the download down instead of filling the memory
    Outcome result;
    bool begun = false;
    qint64 at = from;
    const auto fail = [&](const Outcome &o) { result = o; r->abort(); };
    const auto begin = [&] {
        begun = true;
        const Remote now = described(*r);
        if (statusOf(*r) == 206) {
            // "bytes 100-199/200"
            const QByteArray range = r->rawHeader("Content-Range").trimmed();
            if (range != "bytes " + QByteArray::number(from) + "-" + QByteArray::number(remote.length - 1) + "/" + QByteArray::number(remote.length)) {
                file.close();
                clearStaged(staging);
                return fail({.trouble = Trouble::Network});
            }
            return;
        }
        // The whole file: at first, or because it was changed meanwhile
        from = at = 0;
        got = now;
        if (got.length <= 0 || got.length > largest) return fail({.trouble = Trouble::Network});
        if (const Outcome o = room(got.length); o.trouble != Trouble::None) return fail(o);
        if (!file.resize(0) || !file.seek(0) || !writeStaged(staging, url, got)) fail({.trouble = Trouble::Disk});
    };
    const auto take = [&] {
        if (result.trouble != Trouble::None || troubleOf(*r) != Trouble::None) return;
        if (!begun) begin();
        while (result.trouble == Trouble::None && r->bytesAvailable()) {
            const QByteArray some = r->read(1 << 20);
            if (some.isEmpty()) break;
            if (at + some.size() > got.length) { file.close(); clearStaged(staging); return fail({.trouble = Trouble::Network}); }
            if (file.write(some) != some.size() || !file.flush()) return fail({.trouble = Trouble::Disk});
            at += some.size();
            job.tell(Loading, at, got.length);
        }
    };
    QObject::connect(r.get(), &QNetworkReply::readyRead, r.get(), take);
    await(*r, job.stop);
    take();
    if (result.trouble != Trouble::None) return result;
    if (job.stop()) return {.trouble = Trouble::Stopped};
    if (const Trouble t = troubleOf(*r); t != Trouble::None) return {.trouble = t};
    if (at != got.length) return {.trouble = Trouble::Network};
    if (_commit(file.handle())) return {.trouble = Trouble::Disk};
    return {};
}

// Heights come in many small parts of one very large file. A part that does not arrive is asked for again.
Outcome Downloads::getTerrain(const QString &folder, const Wanted &w, const Tell &tell, const Stop &stop) const {
    if (!w.area) return {.trouble = Trouble::NoMap};
    struct Work {
        const Tell &tell;
        const Stop &stop;
        const QUrl url;
        const int patience;
        const bool hurry;
        QNetworkAccessManager net{nullptr};              // one, so that the connection is used again
        Remote remote;
        Trouble trouble = Trouble::None;
        qint64 done = 0, all = 0;
    } work{tell, stop, there(QUrl(world)), set_.patience, !set_.server.isEmpty()};
    {
        const std::unique_ptr<QNetworkReply> r(work.net.head(asking(work.url, set_.patience)));
        await(*r, stop);
        if (stop()) return {.trouble = Trouble::Stopped};
        if (const Trouble t = troubleOf(*r); t != Trouble::None) return {.trouble = t};
        work.remote = described(*r);
    }
    const Remote &remote = work.remote;
    const QByteArray mark = strong(remote.etag) ? remote.etag : remote.modified;
    if (remote.length <= 0 || mark.isEmpty()) return {.trouble = Trouble::Network};
    if (w.here && !newGround(remote, w)) return {.same = true, .remote = remote};

    const auto fetch = [](void *with, uint64_t from, uint32_t length, unsigned char *to) -> om_status {
        Work &k = *static_cast<Work *>(with);
        const QByteArray range = QByteArray::number(from) + "-" + QByteArray::number(from + length - 1);
        for (int tries = 0;; ++tries) {
            QNetworkRequest q = asking(k.url, k.patience);
            q.setRawHeader("Range", "bytes=" + range);
            q.setRawHeader("If-Range", strong(k.remote.etag) ? k.remote.etag : k.remote.modified);
            const std::unique_ptr<QNetworkReply> r(k.net.get(q));
            r->setReadBufferSize(1 << 20);
            uint32_t at = 0;
            const auto take = [&] {
                // Anything else than this part would be the whole world, 355 GB of it.
                if (r->error() != QNetworkReply::NoError) return;
                if (const int status = statusOf(*r); status != 206 || r->rawHeader("Content-Range").trimmed() != "bytes " + range + "/" + QByteArray::number(k.remote.length)) {
                    if (status == 200 || status == 206) k.trouble = Trouble::Changed;
                    r->abort();
                    return;
                }
                while (at < length) { const qint64 n = r->read(reinterpret_cast<char *>(to) + at, length - at); if (n <= 0) break; at += uint32_t(n); }
                if (k.all) k.tell(Loading, std::min(k.done + at, k.all), k.all);
            };
            QObject::connect(r.get(), &QNetworkReply::readyRead, r.get(), take);
            await(*r, k.stop);
            if (r->error() == QNetworkReply::NoError) take();
            if (k.stop()) return OM_STOPPED;
            if (k.trouble != Trouble::None) return OM_ERR_IO;
            const Trouble t = troubleOf(*r);
            if (t == Trouble::None && at == length) return OM_OK;
            if (t == Trouble::Refused || t == Trouble::Missing || tries >= 3) { k.trouble = t == Trouble::None ? Trouble::Network : t; return OM_ERR_IO; }
            for (int i = 0; i < 20 * (tries + 1) && !k.hurry; ++i) { if (k.stop()) return OM_STOPPED; QThread::msleep(100); }
        }
    };
    const QByteArray url = QUrl(world).toEncoded();
    const om_archive archive{{url.constData(), strong(remote.etag) ? remote.etag.constData() : nullptr, remote.modified.isEmpty() ? nullptr : remote.modified.constData(), nullptr}, uint64_t(remote.length), fetch, &work};
    uint64_t needed = 0;
    const om_status s = om_install_terrain(folder.toUtf8().constData(), w.offer.id, &archive, w.area->data(), uint64_t(set_.spare), &needed,
        [](void *with, om_step step, uint64_t done, uint64_t all) {
            Work &k = *static_cast<Work *>(with);
            k.done = qint64(done);
            k.all = qint64(all);
            k.tell(step == OM_STEP_LOAD ? Loading : Checking, k.done, k.all);
        }, &work, [](void *with) { return static_cast<Work *>(with)->stop(); }, &work);
    if (s == OM_ERR_SPACE) return {.trouble = Trouble::Space, .needed = qint64(needed), .free = QStorageInfo(folder).bytesAvailable()};
    return {.trouble = work.trouble != Trouble::None ? work.trouble : s == OM_OK ? Trouble::None : s == OM_STOPPED ? Trouble::Stopped : s == OM_ERR_FORMAT ? Trouble::Damaged : Trouble::Disk, .remote = remote};
}

// The record that the file of places brings along, with where it is from. Empty: it is not of this region.
static QByteArray placesRecord(const QString &file, const om_offer &offer, const QString &url, const Prepared &p, const QByteArray &now) {
    QByteArray text(1 << 16, 0);
    if (!om_places_record(file.toUtf8().constData(), text.data(), size_t(text.size()))) return {};
    QJsonObject record = QJsonDocument::fromJson(text.constData()).object();
    const QJsonObject box = record.value("bbox").toObject();
    const double at[] = {box.value("west").toDouble(), box.value("south").toDouble(), box.value("east").toDouble(), box.value("north").toDouble()};
    int i = 0;
    while (i < om_offer_count() && qstrcmp(om_offer_at(i).id, offer.id)) ++i;
    if (record.value("region_id").toString() != QLatin1StringView(offer.id) || record.value("extract_version").toInt() != placesFormat || box.size() != 4 || !om_offer_fits(i, at)) return {};
    record["downloaded_at"] = QString::fromLatin1(now);
    record["prepared"] = QJsonObject{{"url", url}, {"sha256", QString::fromLatin1(p.sum)}, {"byte_length", p.bytes}};
    return QJsonDocument(record).toJson();
}

Outcome Downloads::get(const QString &folder, const om_offer &offer, om_kind kind, const Tell &tell, const Stop &stop) const {
    const QByteArray to = folder.toUtf8();
    om_lock *held = nullptr;
    const om_status locked = om_lock_region(to.constData(), offer.id, kind, &held);
    if (locked != OM_OK) return {.trouble = locked == OM_ERR_BUSY ? Trouble::Busy : Trouble::Disk};
    const std::unique_ptr<om_lock, void (*)(om_lock *)> lock(held, om_unlock_region);
    const QString staging = baseOf(folder, offer.id, kind) + "/staging";
    const QUrl url = home(offer, kind);
    Wanted w{offer, kind, readInstalled(folder, offer.id, kind), {}};
    tell(Asking, 0, 0);
    if (kind == OM_KIND_TERRAIN) {
        if (const auto map = readInstalled(folder, offer.id, OM_KIND_MAP)) w.area = map->area;
        return getTerrain(folder, w, tell, stop);
    }
    Remote got;
    Outcome o;
    std::optional<Prepared> listed;
    // A connection that breaks is taken up again, as long as it brings something.
    qint64 before = -1;
    for (int tries = 0;; ++tries) {
        QNetworkAccessManager net;
        o = {};
        if (kind == OM_KIND_PLACES) {
            const std::unique_ptr<QNetworkReply> r(net.get(ask(QUrl(placesList))));
            await(*r, stop);
            if (stop()) return {.trouble = Trouble::Stopped};
            o.trouble = troubleOf(*r);
            if (o.trouble == Trouble::None) {
                const auto list = readList(r->read(8 << 20));
                if (!list) return {.trouble = Trouble::Damaged};
                const auto p = list->constFind(offer.id);
                if (p == list->constEnd()) return {.trouble = Trouble::Missing};
                listed = *p;
                if (w.here && !isNewer(*p, *w.here)) return {.same = true, .remote = describe(*p)};
            }
        }
        if (o.trouble == Trouble::None) {
            openDoor(url, stop);
            const std::unique_ptr<QNetworkReply> r(net.head(ask(url)));
            await(*r, stop);
            if (stop()) return {.trouble = Trouble::Stopped};
            o = {.trouble = troubleOf(*r), .remote = described(*r)};
        }
        if (o.trouble == Trouble::None && (o.remote.length <= 0 || o.remote.length > largest)) return {.trouble = Trouble::Network};
        if (o.trouble == Trouble::None && listed && o.remote.length != listed->bytes) return {.trouble = Trouble::Changed};       // the list and the files are not replaced in one go
        if (o.trouble == Trouble::None) {
            if (kind != OM_KIND_PLACES && w.here && !isNewer(o.remote, w.here->source)) { o.same = true; return o; }
            const Remote remote = o.remote;
            o = load({staging, offer, kind, tell, stop}, remote, got);
            o.remote = remote;
        }
        const qint64 now = QFileInfo(staging + "/package.part").size();
        if (now > before + (1 << 20)) tries = 0;
        before = std::max(before, now);
        if (o.trouble != Trouble::Network || tries >= 2) break;
        for (int i = 0; i < 20 * (tries + 1) && set_.server.isEmpty(); ++i) { if (stop()) return {.trouble = Trouble::Stopped}; QThread::msleep(100); }
        tell(Asking, 0, 0);
    }
    if (o.trouble != Trouble::None) return o;

    struct Both { const Tell &tell; const Stop &stop; } both{tell, stop};
    const om_progress progress = [](void *with, om_step step, uint64_t done, uint64_t all) { static_cast<Both *>(with)->tell(step == OM_STEP_INDEX ? Indexing : Checking, qint64(done), qint64(all)); };
    const om_stop ask = [](void *with) { return static_cast<Both *>(with)->stop(); };
    const QByteArray now = QDateTime::currentDateTimeUtc().toString("yyyy-MM-ddThh:mm:ssZ").toLatin1(), scratch = QDir::tempPath().toUtf8(), from = url.toEncoded();
    const om_origin origin{from.constData(), got.etag.isEmpty() ? nullptr : got.etag.constData(), got.modified.isEmpty() ? nullptr : got.modified.constData(), now.constData()};
    om_status s;
    if (kind == OM_KIND_MAP) {
        const bool quick = QStorageInfo(QDir::tempPath()).bytesAvailable() > got.length / 3 + (qint64(2) << 30);
        s = om_install_map(to.constData(), offer.id, &origin, quick ? scratch.constData() : nullptr, progress, &both, ask, &both);
    } else if (kind == OM_KIND_LANDS) s = om_install_lands(to.constData(), offer.id, &origin, progress, &both, ask, &both);
    else {
        const QByteArray record = placesRecord(staging + "/package.part", offer, url.toString(), *listed, now);
        s = record.isEmpty() ? OM_ERR_FORMAT : om_install_places(to.constData(), offer.id, listed->sum.constData(), record.constData(), progress, &both, ask, &both);
        if (record.isEmpty()) clearStaged(staging);
        got = describe(*listed);
    }
    o.remote = got;
    o.trouble = s == OM_OK ? Trouble::None : s == OM_STOPPED ? Trouble::Stopped : s == OM_ERR_FORMAT ? Trouble::Damaged : Trouble::Disk;
    return o;
}
