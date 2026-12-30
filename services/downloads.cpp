#include "downloads.hpp"
#include <QDateTime>
#include <QDir>
#include <QEventLoop>
#include <QFile>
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
#include <io.h>
#include <memory>

namespace {
constexpr int atOnce = 4;
constexpr qint64 largest = qint64(8) << 30;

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
bool writeStaged(const QString &folder, const char *url, const Remote &r) {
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
QDate Remote::date() const { return dateOf(modified); }
static QDateTime timeOf(const QByteArray &header) {
    return {dateOf(header), QTime::fromString(QString::fromLatin1(header).section(' ', 4, 4), "hh:mm:ss"), QTimeZone::UTC};
}
bool isNewer(const Remote &there, const Remote &here) {
    if (there.length == here.length && (there.etag.isEmpty() || here.etag.isEmpty() ? there.modified == here.modified && !there.modified.isEmpty() : there.etag == here.etag)) return false;
    const QDateTime a = timeOf(there.modified), b = timeOf(here.modified);
    return !(a.isValid() && b.isValid() && a <= b);      // some caches answer with an older file
}

Begun readBegun(const QString &folder, const char *id) {
    const Staged s = readStaged(folder + '/' + id + "/staging");
    return s.here > 0 && s.remote.length >= s.here ? Begun{s.here, s.remote.length} : Begun{};
}
std::optional<Installed> readInstalled(const QString &folder, const char *id) {
    const auto read = [](const QString &file) {
        QFile f(file);
        return f.open(QFile::ReadOnly) && f.size() < 1 << 20 ? QJsonDocument::fromJson(f.readAll()).object() : QJsonObject();
    };
    const QString base = folder + '/' + id;
    const QString version = read(base + "/active.json").value("version").toString();
    if (version.isEmpty() || version.contains('/') || version.contains('\\') || version.contains("..")) return {};
    const QJsonObject record = read(base + "/versions/" + version + "/record.json");
    if (!QFile::exists(base + "/versions/" + version + "/package.mbtiles")) return {};
    const QJsonObject source = record.value("source").toObject();
    return Installed{version, {record.value("byte_length").toInteger(-1), source.value("etag").toString().toUtf8(), source.value("last_modified").toString().toUtf8(), false}};
}

QUrl Downloads::address(const om_offer &o) const {
    const QUrl url(QString::fromUtf8(o.url));
    return set_.server.isEmpty() ? url : QUrl(set_.server + url.path());
}

void Downloads::look(const std::vector<om_offer> &offers, const std::function<void(size_t, const Outcome &)> &found, const Stop &stop) const {
    QNetworkAccessManager net;
    QEventLoop loop;
    QSet<QString> refused;
    size_t next = 0;
    int running = 0;
    bool stopped = false;
    std::function<void()> more = [&] {
        while (running < atOnce && next < offers.size() && !stopped) {
            const size_t i = next++;
            const QUrl url = address(offers[i]);
            if (refused.contains(url.host())) { found(i, {.trouble = Trouble::Refused}); continue; }
            QNetworkReply *r = net.head(asking(url, set_.patience));
            ++running;
            QObject::connect(r, &QNetworkReply::finished, &loop, [&, r, i, host = url.host()] {
                --running;
                r->deleteLater();
                if (!stopped) {
                    const Trouble t = troubleOf(*r);
                    if (t == Trouble::Refused) refused.insert(host);
                    found(i, {.trouble = t, .remote = described(*r)});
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

Outcome Downloads::load(const QString &staging, const om_offer &offer, const Remote &remote, Remote &got, const Tell &tell, const Stop &stop) const {
    // What is there already is only of use if it is the beginning of the same file.
    const Staged s = readStaged(staging);
    qint64 from = 0;
    if (s.here > 0 && strong(remote.etag) && s.remote.etag == remote.etag && s.remote.length == remote.length && s.here <= remote.length && (remote.ranges || s.here == remote.length)) from = s.here;
    else if (!clearStaged(staging)) return {.trouble = Trouble::Disk};
    got = remote;
    if (remote.length > 0 && from == remote.length) return {};

    // The index for searching is up to a third as large as the map.
    const auto room = [&](qint64 length) -> Outcome {
        const qint64 needed = length - from + length / 3 + set_.spare, free = QStorageInfo(staging).bytesAvailable();
        return free < needed ? Outcome{.trouble = Trouble::Space, .needed = needed, .free = free} : Outcome{};
    };
    if (const Outcome o = room(remote.length); o.trouble != Trouble::None) return o;
    QFile file(staging + "/package.part");
    if (!writeStaged(staging, offer.url, remote) || !file.open(QFile::ReadWrite) || !file.resize(from) || !file.seek(from)) return {.trouble = Trouble::Disk};

    QNetworkAccessManager net;
    QNetworkRequest request = asking(address(offer), set_.patience);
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
        if (!file.resize(0) || !file.seek(0) || !writeStaged(staging, offer.url, got)) fail({.trouble = Trouble::Disk});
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
            tell(Loading, at, got.length);
        }
    };
    QObject::connect(r.get(), &QNetworkReply::readyRead, r.get(), take);
    await(*r, stop);
    take();
    if (result.trouble != Trouble::None) return result;
    if (stop()) return {.trouble = Trouble::Stopped};
    if (const Trouble t = troubleOf(*r); t != Trouble::None) return {.trouble = t};
    if (at != got.length) return {.trouble = Trouble::Network};
    if (_commit(file.handle())) return {.trouble = Trouble::Disk};
    return {};
}

Outcome Downloads::get(const QString &folder, const om_offer &offer, const Tell &tell, const Stop &stop) const {
    const QByteArray to = folder.toUtf8();
    om_lock *held = nullptr;
    const om_status locked = om_lock_region(to.constData(), offer.id, &held);
    if (locked != OM_OK) return {.trouble = locked == OM_ERR_BUSY ? Trouble::Busy : Trouble::Disk};
    const std::unique_ptr<om_lock, void (*)(om_lock *)> lock(held, om_unlock_region);
    const QString staging = folder + '/' + offer.id + "/staging";
    const auto here = readInstalled(folder, offer.id);
    Remote got;
    Outcome o;
    // A connection that breaks is taken up again, as long as it brings something.
    qint64 before = -1;
    for (int tries = 0;; ++tries) {
        tell(Asking, 0, 0);
        QNetworkAccessManager net;
        const std::unique_ptr<QNetworkReply> r(net.head(asking(address(offer), set_.patience)));
        await(*r, stop);
        if (stop()) return {.trouble = Trouble::Stopped};
        o = {.trouble = troubleOf(*r), .remote = described(*r)};
        if (o.trouble == Trouble::None && (o.remote.length <= 0 || o.remote.length > largest)) return {.trouble = Trouble::Network};
        if (o.trouble == Trouble::None) {
            if (here && !isNewer(o.remote, here->source)) { o.same = true; return o; }
            const Remote remote = o.remote;
            o = load(staging, offer, remote, got, tell, stop);
            o.remote = remote;
        }
        const qint64 now = QFileInfo(staging + "/package.part").size();
        if (now > before + (1 << 20)) tries = 0;
        before = std::max(before, now);
        if (o.trouble != Trouble::Network || tries >= 2) break;
        for (int i = 0; i < 20 * (tries + 1) && set_.server.isEmpty(); ++i) { if (stop()) return {.trouble = Trouble::Stopped}; QThread::msleep(100); }
    }
    if (o.trouble != Trouble::None) return o;

    struct Both { const Tell &tell; const Stop &stop; } both{tell, stop};
    const QByteArray now = QDateTime::currentDateTimeUtc().toString("yyyy-MM-ddThh:mm:ssZ").toLatin1(), scratch = QDir::tempPath().toUtf8();
    const om_origin from{offer.url, got.etag.isEmpty() ? nullptr : got.etag.constData(), got.modified.isEmpty() ? nullptr : got.modified.constData(), now.constData()};
    const bool quick = QStorageInfo(QDir::tempPath()).bytesAvailable() > got.length / 3 + (qint64(2) << 30);
    const om_status s = om_install_map(to.constData(), offer.id, &from, quick ? scratch.constData() : nullptr,
        [](void *with, om_step step, uint64_t done, uint64_t all) { static_cast<Both *>(with)->tell(step == OM_STEP_CHECK ? Checking : Indexing, qint64(done), qint64(all)); }, &both,
        [](void *with) { return static_cast<Both *>(with)->stop(); }, &both);
    o.remote = got;
    o.trouble = s == OM_OK ? Trouble::None : s == OM_STOPPED ? Trouble::Stopped : s == OM_ERR_FORMAT ? Trouble::Damaged : Trouble::Disk;
    return o;
}
