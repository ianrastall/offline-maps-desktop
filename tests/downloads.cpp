// Getting maps from a server that is part of this test and does everything wrong a server can do
#include "maps_model.hpp"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QThread>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <cstdio>
#include <map>
#include <thread>
#include <winsqlite/winsqlite3.h>
#define NOMINMAX
#include <windows.h>

static int failures = 0;
static void expect(bool good, const char *what) { if (!good) { ++failures; fprintf(stderr, "Not as expected: %s\n", what); } }
static QByteArray get(const QString &name) { QFile f(name); return f.open(QFile::ReadOnly) ? f.readAll() : QByteArray(); }
static bool put(const QString &name, const QByteArray &text) { QFile f(name); return f.open(QFile::WriteOnly) && f.write(text) == text.size(); }

struct Served {
    QByteArray body, etag = "\"one\"", modified = "Sat, 12 Dec 2026 04:08:42 GMT", moved;
    int status = 200;
    qint64 stopAfter = -1;                               // bytes of the answer, and then
    bool hang = false;                                   //   nothing more, or the end of the connection
    bool ranges = true, wrongRange = false;
};
class Server {
public:
    std::map<QByteArray, Served> files;
    std::vector<QByteArray> asked;                       // "GET /path bytes=1-"
    int breakAt = -1;                                    // the connection breaks at this request with a body
    int refusing = 0;                                    // a status for everything
    explicit Server(const char *at = "127.0.0.1", quint16 port = 0) {
        expect(server_.listen(QHostAddress(at), port), "the server listens");
        QObject::connect(&server_, &QTcpServer::newConnection, &server_, [this] {
            while (QTcpSocket *s = server_.nextPendingConnection()) {
                QObject::connect(s, &QTcpSocket::disconnected, s, &QObject::deleteLater);
                QObject::connect(s, &QTcpSocket::readyRead, s, [this, s] {
                    const QByteArray all = s->property("asked").toByteArray() + s->readAll();
                    s->setProperty("asked", all);
                    if (all.endsWith("\r\n\r\n")) answer(*s, all);
                });
            }
        });
    }
    quint16 port() const { return server_.serverPort(); }
    QString address() const { return QString("http://127.0.0.1:%1").arg(server_.serverPort()); }
    int count(const QByteArray &start) const { return int(std::ranges::count_if(asked, [&](const QByteArray &a) { return a.startsWith(start); })); }
private:
    static QByteArray header(const QByteArray &all, const QByteArray &name) {
        for (const QByteArray &line : all.split('\n')) if (line.toLower().startsWith(name + ":")) return line.mid(name.size() + 1).trimmed();
        return {};
    }
    static qint64 lastOf(const QByteArray &range, const Served &f) { return range.endsWith('-') ? f.body.size() - 1 : std::min<qint64>(range.mid(range.indexOf('-') + 1).toLongLong(), f.body.size() - 1); }
    void answer(QTcpSocket &s, const QByteArray &all) {
        const QByteArray method = all.split(' ')[0], path = all.split(' ')[1], range = header(all, "range");
        asked.push_back(method + ' ' + path + (range.isEmpty() ? QByteArray() : QByteArray(" " + range)));
        expect(header(all, "user-agent").startsWith("OfflineMapsC17/") && header(all, "accept-encoding") == "identity", "says what program it is, and wants the file as it is");
        const auto it = files.find(path);
        const int status = refusing ? refusing : it == files.end() ? 404 : it->second.status;
        if (status != 200) {
            const QByteArray moved = status == 302 ? "Location: " + it->second.moved + "\r\n" : QByteArray();
            s.write("HTTP/1.1 " + QByteArray::number(status) + " No\r\n" + moved + "Content-Length: 4\r\nConnection: close\r\n\r\n" + QByteArray(method == "HEAD" ? "" : "Nope"));
            s.disconnectFromHost();
            return;
        }
        const Served &f = it->second;
        const qint64 from = f.ranges && range.startsWith("bytes=") && header(all, "if-range") == f.etag ? range.mid(6, range.indexOf('-') - 6).toLongLong() : 0;
        const bool part = !range.isEmpty() && f.ranges && (header(all, "if-range").isEmpty() || header(all, "if-range") == f.etag);
        QByteArray body = f.body.mid(from, (part ? lastOf(range, f) : f.body.size() - 1) - from + 1), top = part ? "HTTP/1.1 206 Partial Content\r\nContent-Range: bytes " + QByteArray::number(from + (f.wrongRange ? 1 : 0)) + "-" + QByteArray::number(lastOf(range, f)) + "/" + QByteArray::number(f.body.size()) + "\r\n" : QByteArray("HTTP/1.1 200 OK\r\n");
        top += "Content-Length: " + QByteArray::number(body.size()) + "\r\nConnection: close\r\n";
        if (!f.etag.isEmpty()) top += "ETag: " + f.etag + "\r\n";
        if (!f.modified.isEmpty()) top += "Last-Modified: " + f.modified + "\r\n";
        if (f.ranges) top += "Accept-Ranges: bytes\r\n";
        s.write(top + "\r\n");
        if (method == "HEAD") { s.disconnectFromHost(); return; }
        if (breakAt >= 0 && !breakAt--) { s.write(body.left(body.size() / 2)); s.disconnectFromHost(); return; }
        const bool cut = f.stopAfter >= 0 && f.stopAfter < body.size();
        s.write(cut ? body.left(f.stopAfter) : body);
        if (!cut || !f.hang) s.disconnectFromHost();
    }
    QTcpServer server_;
};

// Tiles of Andorra from zoom 8 to 14, as Geofabrik would send them
static QByteArray package(const QString &source, const QString &scratch, const QByteArray &version, const QByteArray &bounds = "1.4,42.42,1.79,42.66", int most = 14, const QByteArray &extra = {}) {
    const QString file = scratch + "/package.mbtiles";
    QFile::remove(file);
    sqlite3 *db = nullptr;
    const QByteArray from = QDir(source + "/tests/maps/ad/versions").entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot).at(0).filePath().toUtf8() + "/package.mbtiles";
    const QByteArray sql = "ATTACH '" + from + "' AS a; CREATE TABLE metadata (name TEXT, value TEXT);"
        "CREATE TABLE tiles (zoom_level INTEGER, tile_column INTEGER, tile_row INTEGER, tile_data BLOB); INSERT INTO tiles SELECT * FROM a.tiles WHERE zoom_level >= 8;"
        "INSERT INTO metadata VALUES ('name', 'Andorra \"test\"'), ('format', 'pbf'), ('minzoom', '0'), ('maxzoom', '" + QByteArray::number(most) + "'), ('version', '" + version + "'), ('bounds', '" + bounds + "'),"
        "('json', '{\"vector_layers\": [{\"fields\": {\"id\": \"String\"}, \"id\": \"streets\"}, {\"id\": \"ocean\"}]}'); DETACH a; " + extra;
    char *trouble = nullptr;
    sqlite3_open(file.toUtf8().constData(), &db);
    expect(sqlite3_exec(db, sql.constData(), nullptr, nullptr, &trouble) == SQLITE_OK, trouble ? trouble : "a map for the test");
    sqlite3_close(db);
    return get(file);
}
static QStringList versions(const QString &folder, const char *id) { return QDir(folder + '/' + id + "/versions").entryList(QDir::Dirs | QDir::NoDotAndDotDot); }
static QByteArray ask(const QString &file, const char *sql) {
    sqlite3 *db = nullptr;
    sqlite3_stmt *q = nullptr;
    QByteArray out;
    if (sqlite3_open_v2(file.toUtf8().constData(), &db, SQLITE_OPEN_READONLY, nullptr) == SQLITE_OK && sqlite3_prepare_v2(db, sql, -1, &q, nullptr) == SQLITE_OK && sqlite3_step(q) == SQLITE_ROW)
        out = reinterpret_cast<const char *>(sqlite3_column_text(q, 0));
    sqlite3_finalize(q);
    sqlite3_close(db);
    return out;
}

static void single(const QString &source, const QString &scratch) {
    const QString maps = scratch + "/maps", staging = maps + "/ad/staging";
    const om_offer ad = om_offer_at([] { int i = 0; while (qstrcmp(om_offer_at(i).id, "ad")) ++i; return i; }());
    const QByteArray path = QUrl(ad.url).path().toUtf8(), first = package(source, scratch, "1"), second = package(source, scratch, "2"), third = package(source, scratch, "3");
    Server server;
    Served &f = server.files[path];
    f.body = first;
    const Downloads d({.server = server.address(), .patience = 1500});
    std::vector<Downloads::Step> steps;
    qint64 loaded = 0;
    const auto tell = [&](Downloads::Step s, qint64 done, qint64) { if (steps.empty() || steps.back() != s) steps.push_back(s); if (s == Downloads::Loading) loaded = done; };
    bool stopping = false;
    const auto stop = [&] { return stopping; };
    const auto run = [&] { steps.clear(); server.asked.clear(); stopping = false; return d.get(maps, ad, OM_KIND_MAP, tell, stop); };
    const auto now = [&] { const auto i = readInstalled(maps, "ad", OM_KIND_MAP); return i ? ask(maps + "/ad/versions/" + i->version + "/package.mbtiles", "SELECT value FROM metadata WHERE name = 'version'") : QByteArray("none"); };
    const auto clean = [&] { return !QFile::exists(staging + "/package.part") && !QFile::exists(staging + "/download.json"); };

    // A server that breaks off, and then does so again after the rest was asked for
    f.stopAfter = 300'000;
    Outcome o = run();
    expect(o.trouble == Trouble::Network && server.count("GET") == 3 && server.asked[3] == "GET " + path + " bytes=300000-" && now() == "none", "a connection that breaks is taken up again, but not for ever");
    expect(readBegun(maps, "ad", OM_KIND_MAP).here == 900'000 && readBegun(maps, "ad", OM_KIND_MAP).all == first.size(), "and what came is kept");
    f.stopAfter = -1;
    o = run();
    expect(o.trouble == Trouble::None && !o.same && server.count("GET") == 1 && server.asked[1].endsWith("bytes=900000-") && now() == "1" && clean(), "the rest, and it is a map");
    expect(steps == std::vector{Downloads::Asking, Downloads::Loading, Downloads::Checking, Downloads::Indexing}, "says what it is doing");
    const auto one = readInstalled(maps, "ad", OM_KIND_MAP);
    const QString in = one ? maps + "/ad/versions/" + one->version : QString();
    expect(get(in + "/package.mbtiles") == first && one->source.etag == f.etag && one->source.modified == f.modified && one->source.length == first.size() && one->source.date() == QDate(2026, 12, 12), "the very file, and where it is from");
    const QByteArray record = get(in + "/record.json"), sum = QCryptographicHash::hash(first, QCryptographicHash::Sha256).toHex();
    expect(record.contains("\"sha256\": \"" + sum + "\"") && record.contains("\"region_id\": \"ad\"") && record.contains("\"name\": \"Andorra \\\"test\\\"\"") && record.contains("\"west\": 1.4") && record.contains("[\"streets\", \"ocean\"]") && record.contains("\"14\": 25") && record.contains("\"total_tiles\": 54") && one->version.endsWith(QLatin1StringView(sum.left(12))), "the record");
    expect(ask(in + "/search.sqlite", "SELECT value FROM meta WHERE key = 'package_sha256'") == sum && ask(in + "/search.sqlite", "SELECT COUNT(*) FROM entries WHERE name = 'Andorra la Vella' AND kind = 'place'").toInt() == 1, "it can be searched");
    om_map *map = nullptr;
    expect(om_open((source + "/content/world-overview.mbtiles").toUtf8().constData(), maps.toUtf8().constData(), &map) == OM_OK && om_region_count(map) == 1, "it can be opened");
    std::vector<uint32_t> square(256 * 256);
    expect(om_draw(map, {14, 8261, 6051, 256, 14, 1}, square.data(), 256, nullptr, nullptr) == OM_OK, "and drawn");

    // Nothing newer
    o = run();
    expect(o.same && server.asked.size() == 1, "the same file is not downloaded again");
    f.modified = "Fri, 11 Dec 2026 04:08:42 GMT";
    f.etag = "\"zero\"";
    expect(run().same && now() == "1", "nor an older one");

    // Trouble on the way to the second
    f = {.body = second, .etag = "\"two\"", .modified = "Mon, 14 Dec 2026 04:08:42 GMT"};
    for (int status : {403, 429, 404, 500}) {
        f.status = status;
        const Trouble t = run().trouble;
        expect(t == (status == 404 ? Trouble::Missing : status == 500 ? Trouble::Network : Trouble::Refused) && server.asked.size() == (status == 500 ? 3u : 1u) && now() == "1", "a server that says no");
    }
    f.status = 200;
    om_lock *lock = nullptr;
    expect(om_lock_region(maps.toUtf8().constData(), "ad", OM_KIND_MAP, &lock) == OM_OK && run().trouble == Trouble::Busy && server.asked.empty(), "not while another program does it");
    om_unlock_region(lock);
    expect(Downloads({.server = server.address(), .spare = qint64(1) << 60}).get(maps, ad, OM_KIND_MAP, tell, stop).trouble == Trouble::Space && !QFile::exists(staging + "/package.part"), "not without room for it");

    f.stopAfter = 400'000;
    f.hang = true;
    server.asked.clear();
    stopping = false;
    loaded = 0;
    o = d.get(maps, ad, OM_KIND_MAP, tell, [&] { return loaded == 400'000; });
    expect(o.trouble == Trouble::Stopped && server.count("GET") == 1 && readBegun(maps, "ad", OM_KIND_MAP).here == 400'000 && now() == "1", "stopped, and what came is kept");
    f.stopAfter = 0;
    QElapsedTimer t;
    t.start();
    expect(run().trouble == Trouble::Network && t.elapsed() < 15'000 && readBegun(maps, "ad", OM_KIND_MAP).here == 400'000, "a server that falls silent is left");
    // Meanwhile there is a third: nothing of the second is used for it.
    f = {.body = third, .etag = "\"three\"", .modified = "Tue, 15 Dec 2026 04:08:42 GMT"};
    f.stopAfter = 500'000;
    f.hang = true;
    loaded = 0;
    server.asked.clear();
    d.get(maps, ad, OM_KIND_MAP, tell, [&] { return loaded == 500'000; });
    expect(server.count("GET") == 1 && server.asked[1] == "GET " + path && readBegun(maps, "ad", OM_KIND_MAP).here == 500'000, "another file starts at its beginning");
    f.stopAfter = -1;
    f.wrongRange = true;
    o = run();
    expect(o.trouble == Trouble::None && now() == "3" && server.count("GET") == 2 && server.asked[3] == "GET " + path, "a wrong part is not used");
    f.wrongRange = false;

    // Two versions, of which the first is open
    expect(versions(maps, "ad").size() == 2 && om_tidy_region(maps.toUtf8().constData(), "ad", OM_KIND_MAP) == 1 && QFile::exists(in + "/package.mbtiles") && now() == "3", "a map that is open stays");
    om_close(map);
    QDir().mkpath(maps + "/ad/versions/my own things");
    expect(om_tidy_region(maps.toUtf8().constData(), "ad", OM_KIND_MAP) == 0 && versions(maps, "ad").size() == 2 && !QFile::exists(in) && now() == "3", "then it goes, and nothing else does");
    QDir().rmdir(maps + "/ad/versions/my own things");

    // Files that are no map of Andorra
    const QByteArray before = get(maps + "/ad/active.json");
    QByteArray broken = second;
    for (qsizetype i = 40 * 4096; i < 60 * 4096; ++i) broken[i] = char(i * 7);
    const std::pair<const char *, QByteArray> bad[] = {
        {"a page instead of a map", "<!DOCTYPE html><html>Please sign in</html>"}, {"a damaged map", broken}, {"half a map", second.left(second.size() / 2)}, {"one of elsewhere", package(source, scratch, "4", "7.4,43.4,7.6,43.8")},
        {"one of only a part", package(source, scratch, "4", "1.5,42.5,1.6,42.55")}, {"one without its last zoom", package(source, scratch, "4", "1.4,42.42,1.79,42.66", 15)}, {"one with a gap", package(source, scratch, "4", "1.4,42.42,1.79,42.66", 14, "DELETE FROM tiles WHERE zoom_level = 11;")},
        {"one of other layers", package(source, scratch, "4", "1.4,42.42,1.79,42.66", 14, "UPDATE metadata SET value = '{\"vector_layers\": [{\"id\": \"roads\"}]}' WHERE name = 'json';")},
        {"one of pictures", package(source, scratch, "4", "1.4,42.42,1.79,42.66", 14, "UPDATE metadata SET value = 'png' WHERE name = 'format';")}};
    int n = 0;
    for (const auto &[what, body] : bad) {
        f = {.body = body, .etag = "\"bad" + QByteArray::number(++n) + "\"", .modified = "Wed, 16 Dec 2026 04:08:42 GMT"};
        expect(run().trouble == Trouble::Damaged && get(maps + "/ad/active.json") == before && clean() && versions(maps, "ad").size() == 1, what);
    }

    // A server without ranges and etags; and one that sends elsewhere, as GitHub does
    f = {.body = second, .etag = {}, .modified = "Thu, 17 Dec 2026 04:08:42 GMT", .ranges = false};
    expect(run().trouble == Trouble::None && now() == "2" && run().same, "a simple server");
    server.files["/elsewhere"] = {.body = package(source, scratch, "5"), .etag = "\"six\"", .modified = "Fri, 18 Dec 2026 04:08:42 GMT"};
    f = {.moved = server.address().toUtf8() + "/elsewhere", .status = 302};
    o = run();
    expect(o.trouble == Trouble::None && now() == "5" && server.count("GET /elsewhere") == 1, "a file that is elsewhere");
    expect(!put(maps + "/file", "x") || d.get(maps + "/file", ad, OM_KIND_MAP, tell, stop).trouble == Trouble::Disk, "a folder that cannot be written to");
}

static void several(const QString &source, const QString &scratch) {
    const QString maps = scratch + "/several";
    Server server;
    std::vector<QByteArray> gone;
    QByteArray andorra;
    MapsModel m(maps, {}, {.server = server.address()});
    QStringList installed;
    QObject::connect(&m, &MapsModel::installed, &m, [&](const om_offer &o) { installed << o.id; });
    const auto until = [&](auto done, const char *what) { QElapsedTimer t; t.start(); while (!done() && t.elapsed() < 20'000) QCoreApplication::processEvents(QEventLoop::AllEvents, 20); expect(done(), what); };
    const auto row = [&](const char *id) { for (int i = 0; i < om_offer_count(); ++i) if (!qstrcmp(om_offer_at(i).id, id)) return i; return -1; };
    const auto state = [&](const char *id) { return m.index(row(id), MapsModel::State).data().toString(); };
    const auto path = [&](const char *id) { return QUrl(om_offer_at(row(id)).url).path().toUtf8(); };
    const auto idle = [&] { return m.ready() && !m.busy(); };
    m.use({});
    until(idle, "a folder that is not there yet");
    expect(m.folder() == maps && m.reachable() && m.free() > 0 && m.here(OM_KIND_MAP) == 0 && m.canGet(row("ad")), "maps can go there");
    server.files[path("ad")] = {.body = package(source, scratch, "1")};
    m.get({row("ad"), row("mc"), row("ad")});
    expect(m.loading() && state("mc") == "Waiting" && m.doing().contains("1 more waiting"), "one after the other");
    until(idle, "both were tried");
    expect(installed == QStringList{"ad"} && m.here(OM_KIND_MAP) == 1 && state("ad") == "Up to date" && state("mc") == "Geofabrik does not have it" && !m.canGet(row("ad")) && m.canGet(row("mc")), "one is here, one is not to be had");
    expect(m.doing().contains("Monaco") && m.doing().contains("1 file is up to date"), "and it says so");
    expect(m.index(row("ad"), MapsModel::Here).data().toString() == "Yes, of " + QLocale().toString(QDate(2026, 12, 12), "MMM d, yyyy"), "of what day it is");

    // A newer one
    server.files[path("ad")] = {.body = package(source, scratch, "2"), .etag = "\"two\"", .modified = "Mon, 14 Dec 2026 04:08:42 GMT"};
    server.asked.clear();
    m.check();
    until(idle, "asked");
    expect(m.newer(OM_KIND_MAP) == 1 && server.asked.size() == 1 && server.count("HEAD") == 1 && state("ad").startsWith("Newer version of") && m.doing().contains("Newer versions: Maps 1 ("), "only what is here is asked about");
    m.get({row("ad")});
    until(idle, "updated");
    expect(m.newer(OM_KIND_MAP) == 0 && m.old() == QStringList{"ad"} && versions(maps, "ad").size() == 2, "the map before is noted");
    m.tidy();
    until([&] { return m.old().isEmpty(); }, "and removed");
    expect(versions(maps, "ad").size() == 1, "there is one again");

    // A server that refuses is asked once, not five hundred times.
    server.refusing = 403;
    server.asked.clear();
    m.get({row("mc"), row("li"), row("lu")});
    until(idle, "refused");
    expect(server.asked.size() == 1 && state("mc").contains("refuses") && state("li").isEmpty() && m.doing().contains("Geofabrik refuses to send it"), "refused, and the others are not tried");
    m.check();
    until(idle, "asked again");
    expect(m.newer(OM_KIND_MAP) == 0 && m.doing().contains("Geofabrik refuses to answer, so 1 file could not be checked"), "says that it could not find out");
    std::vector<Wanted> many;
    for (int i = 0; i < om_offer_count(); ++i) many.push_back({om_offer_at(i), OM_KIND_MAP, {}, {}});
    server.asked.clear();
    int refused = 0;
    Downloads({.server = server.address()}).look(many, [&](size_t, const Outcome &o) { refused += o.trouble == Trouble::Refused; }, [] { return false; });
    expect(refused == om_offer_count() && server.asked.size() <= 4, "hardly asked at all");
    server.refusing = 0;

    // Stopped, and closed in the middle
    server.files[path("ad")] = {.body = package(source, scratch, "3"), .etag = "\"three\"", .modified = "Tue, 15 Dec 2026 04:08:42 GMT", .stopAfter = 500'000, .hang = true};
    m.get({row("ad"), row("li")});
    until([&] { return state("ad").startsWith("Downloading, "); }, "under way");
    m.stop();
    until(idle, "stopped");
    expect(state("li").isEmpty() && state("ad").startsWith("Stopped") && m.here(OM_KIND_MAP) == 1, "nothing is waiting, and the map before is there");
    {
        MapsModel other(maps, {}, {.server = server.address()});
        other.use({});
        until([&] { return other.ready(); }, "looked through again");
        expect(other.index(row("ad"), MapsModel::State).data().toString().endsWith("downloaded so far"), "what was begun is shown");
        other.get({row("ad")});
        until([&] { return other.loading() && other.permille() > 0; }, "goes on");
    }
    expect(readBegun(maps, "ad", OM_KIND_MAP).here > 0, "closed in the middle, and the beginning is kept");
}


// ---- One name, several servers, and some of them refuse ----
static void doors(const QString &source, const QString &scratch) {
    int at = 0;
    while (qstrcmp(om_offer_at(at).id, "ad")) ++at;
    const om_offer ad = om_offer_at(at);
    const QByteArray path = QUrl(ad.url).path().toUtf8();
    Server one, two("127.0.0.2", one.port());
    for (Server *s : {&one, &two}) s->files[path].body = package(source, scratch, "1");
    const auto tell = [](Downloads::Step, qint64, qint64) {};
    const auto go = [] { return false; };
    const Downloads d({.server = one.address(), .doors = {"127.0.0.1", "127.0.0.2"}, .patience = 1500});
    one.refusing = 403;
    expect(d.get(scratch + "/doors", ad, OM_KIND_MAP, tell, go).trouble == Trouble::None && one.count("HEAD") == 1 && one.count("GET") == 0 && two.count("GET") == 1, "the other server sends it");
    one.asked.clear();
    two.asked.clear();
    std::vector<Wanted> some{{ad, OM_KIND_MAP, readInstalled(scratch + "/doors", "ad", OM_KIND_MAP), {}}};
    Outcome o{.trouble = Trouble::Busy};
    d.look(some, [&](size_t, const Outcome &a) { o = a; }, go);
    expect(o.trouble == Trouble::None && o.same && one.asked.size() == 1, "and says that there is nothing newer");
    two.refusing = 403;
    d.look(some, [&](size_t, const Outcome &a) { o = a; }, go);
    expect(o.trouble == Trouble::Refused, "if all refuse, that is the answer");
    one.asked.clear();
    two.asked.clear();
    expect(d.get(scratch + "/doors2", ad, OM_KIND_MAP, tell, go).trouble == Trouble::Refused && one.asked.size() + two.asked.size() <= 3, "without asking again and again");
}

// ---- What goes with a map ----
static om_offer offerOf(const char *id) { int i = 0; while (i < om_offer_count() && qstrcmp(om_offer_at(i).id, id)) ++i; return om_offer_at(i); }
static QString inside(const QString &folder) { return QDir(folder + "/versions").entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot).at(0).filePath(); }
static QByteArray made(const QString &file, const QByteArray &sql) {
    QFile::remove(file);
    sqlite3 *db = nullptr;
    char *trouble = nullptr;
    sqlite3_open(file.toUtf8().constData(), &db);
    expect(sqlite3_exec(db, sql.constData(), nullptr, nullptr, &trouble) == SQLITE_OK, trouble ? trouble : "a file for the test");
    sqlite3_close(db);
    return get(file);
}
static QByteArray hex(const QByteArray &data) { return QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex(); }
static const char *const bounds = "-109.0631,36.98943,-102.0355,41.00388";

static QByteArray lands(const QString &source, const QString &scratch, const QByteArray &version, const QByteArray &more = {}) {
    return made(scratch + "/lands.mbtiles", "ATTACH '" + inside(source + "/tests/maps/us-co/overlays").toUtf8() + "/overlays.mbtiles' AS a; CREATE TABLE metadata (name TEXT, value TEXT);"
        "CREATE TABLE tiles (zoom_level INTEGER, tile_column INTEGER, tile_row INTEGER, tile_data BLOB); INSERT INTO tiles SELECT * FROM a.tiles; INSERT INTO tiles SELECT 13, tile_column * 2, tile_row * 2, tile_data FROM a.tiles WHERE zoom_level = 12;"
        "INSERT INTO metadata VALUES ('name', 'Lands'), ('format', 'pbf'), ('minzoom', '5'), ('maxzoom', '14'), ('version', '" + version + "'), ('bounds', '" + bounds + "'), ('offline-us-maps:flood_product', 'NFHL_08'),"
        "('json', '{\"vector_layers\": [{\"id\": \"flood_zones\"}, {\"id\": \"public_lands\"}, {\"id\": \"public_land_labels\"}]}'); DETACH a; " + more);
}
static QByteArray places(const QString &source, const QString &scratch, const QByteArray &time, const QByteArray &region = "us-co", const QByteArray &more = {}) {
    const QByteArray record = R"({"schema":1,"region_id":")" + region + R"(","source":{"url":"https://example.org/x.osm.pbf","etag":null,"last_modified":null},"byte_length":388468306,"sha256":"00","data_timestamp":")" + time +
        R"(","downloaded_at":"2026-01-01T00:00:00Z","built_at":"2026-01-01T00:00:00Z","stats":{"addresses":12},"attribution":"OpenStreetMap","license":"ODbL-1.0","extract_version":2,"bbox":{"west":-109.0631,"south":36.56774,"east":-100.4637,"north":41.00403},"prepared":null})";
    const QString file = scratch + "/places.sqlite";
    QFile::remove(file);
    QFile::copy(inside(source + "/tests/maps/us-co/extras") + "/extras.sqlite", file);
    QFile::setPermissions(file, QFile::ReadOwner | QFile::WriteOwner);
    sqlite3 *db = nullptr;
    char *trouble = nullptr;
    sqlite3_open(file.toUtf8().constData(), &db);
    const QByteArray sql = "CREATE TABLE meta (key TEXT PRIMARY KEY, value TEXT NOT NULL); INSERT INTO meta VALUES ('extras_schema', '2'), ('record', '" + record + "'); CREATE TABLE stations (json TEXT NOT NULL);"
        "CREATE TABLE towns (name TEXT NOT NULL, lon REAL NOT NULL, lat REAL NOT NULL); INSERT INTO towns VALUES ('Boulder', -105.28, 40.01);" + more;
    expect(sqlite3_exec(db, sql.constData(), nullptr, nullptr, &trouble) == SQLITE_OK, trouble ? trouble : "places for the test");
    sqlite3_close(db);
    return get(file);
}
static QByteArray listOf(const QByteArray &file, const QByteArray &time) {
    return R"({"schema":1,"generated_at":"2026-12-01T00:00:00Z","extras":{"us-co":{"file":"us-co-extras.sqlite","bytes":)" + QByteArray::number(file.size()) + R"(,"sha256":")" + hex(file) + R"(","data_timestamp":")" + time + R"(","extras_schema":2,"extract_version":2}}})";
}

// The numbers along the curve, the slow way: each quarter is walked like the whole, turned
static uint64_t numberOf(int z, uint32_t x, uint32_t y) {
    uint64_t before = 0, d = 0;
    for (int i = 0; i < z; ++i) before += uint64_t(1) << (2 * i);
    for (int k = z - 1; k >= 0; --k) {
        const uint32_t half = 1u << k, right = x >= half, low = y >= half;
        d = d * 4 + (right ? low ? 2 : 3 : low ? 1 : 0);
        x &= half - 1;
        y &= half - 1;
        if (!low) { if (right) { x = half - 1 - x; y = half - 1 - y; } std::swap(x, y); }
    }
    return before + d;
}
struct Part { uint64_t id, from; uint32_t length, run; };
static QByteArray directoryOf(const std::vector<Part> &all, bool packed) {
    QByteArray out;
    const auto number = [&](uint64_t v) { while (v > 127) { out += char(v & 127 | 128); v >>= 7; } out += char(v); };
    number(all.size());
    uint64_t last = 0;
    for (const Part &p : all) { number(p.id - last); last = p.id; }
    for (const Part &p : all) number(p.run);
    for (const Part &p : all) number(p.length);
    for (size_t i = 0; i < all.size(); ++i) number(i && all[i].from == all[i - 1].from + all[i - 1].length ? 0 : all[i].from + 1);
    if (!packed) return out;
    uint32_t crc = ~0u;
    for (char c : out) { crc ^= uint8_t(c); for (int k = 0; k < 8; ++k) crc = crc >> 1 ^ (crc & 1 ? 0xedb88320u : 0); }
    crc = ~crc;
    const uint32_t size = uint32_t(out.size());
    return QByteArray("\x1f\x8b\x08\0\0\0\0\0\0\0", 10) + qCompress(out).mid(6).chopped(4) + QByteArray(reinterpret_cast<const char *>(&crc), 4) + QByteArray(reinterpret_cast<const char *>(&size), 4);
}
// An archive of the world: the heights at Boulder, some sea that is used many times, and gaps so that it takes several requests
static QByteArray world(const QString &source, bool packed, const QByteArray &gap, int *pictures) {
    sqlite3 *db = nullptr;
    sqlite3_stmt *q = nullptr;
    std::map<uint64_t, QByteArray> tiles;
    sqlite3_open_v2((inside(source + "/tests/maps/us-co/terrain") + "/terrain.mbtiles").toUtf8().constData(), &db, SQLITE_OPEN_READONLY, nullptr);
    sqlite3_prepare_v2(db, "SELECT zoom_level, tile_column, tile_row, tile_data FROM tiles", -1, &q, nullptr);
    QByteArray any;
    while (sqlite3_step(q) == SQLITE_ROW) {
        const int z = sqlite3_column_int(q, 0);
        any = QByteArray(static_cast<const char *>(sqlite3_column_blob(q, 3)), sqlite3_column_bytes(q, 3));
        tiles[numberOf(z, uint32_t(sqlite3_column_int(q, 1)), (1u << z) - 1 - uint32_t(sqlite3_column_int(q, 2)))] = any;
    }
    sqlite3_finalize(q);
    sqlite3_close(db);
    *pictures = int(tiles.size()) + 1;
    const om_point a = om_from_degrees(-108, 39);
    const uint64_t sea = numberOf(8, uint32_t(a.x * 256), uint32_t(a.y * 256));
    QByteArray data = any;
    std::vector<Part> first{{sea, 0, uint32_t(any.size()), 1}}, second;
    for (const auto &[id, picture] : tiles) {
        data += gap;
        (id < numberOf(11, 0, 0) ? first : second).push_back({id, uint64_t(data.size()), uint32_t(picture.size()), 1});
        data += picture;
    }
    const QByteArray leaf = directoryOf(second, packed);
    first.push_back({second[0].id, 0, uint32_t(leaf.size()), 0});
    const QByteArray root = directoryOf(first, packed);
    QByteArray head(127, 0);
    const auto set = [&](int at, uint64_t v) { memcpy(head.data() + at, &v, 8); };
    memcpy(head.data(), "PMTiles\x03", 8);
    set(8, 127); set(16, uint64_t(root.size())); set(40, uint64_t(127 + root.size())); set(48, uint64_t(leaf.size())); set(56, uint64_t(127 + root.size() + leaf.size())); set(64, uint64_t(data.size()));
    head[97] = packed ? 2 : 1; head[98] = 1; head[99] = 4; head[100] = 0; head[101] = 14;
    return head + root + leaf + data;
}

static void rest(const QString &source, const QString &scratch) {
    const QString maps = scratch + "/rest";
    const om_offer co = offerOf("us-co");
    Server server;
    const Downloads d({.server = server.address(), .patience = 1500});
    std::vector<Downloads::Step> steps;
    qint64 loaded = 0, whole = 0;
    const auto tell = [&](Downloads::Step s, qint64 done, qint64 all) { if (steps.empty() || steps.back() != s) steps.push_back(s); if (s == Downloads::Loading) { loaded = done; whole = all; } };
    const auto go = [] { return false; };
    const auto run = [&](om_kind kind) { steps.clear(); server.asked.clear(); return d.get(maps, co, kind, tell, go); };
    const auto at = [&](om_kind kind) { return Downloads::home(co, kind).path().toUtf8(); };
    const auto folder = [&](const char *part) { return maps + "/us-co/" + part; };
    const auto tidy = [&](om_kind kind) { return om_tidy_region(maps.toUtf8().constData(), "us-co", kind); };

    // Its map, as if it had been downloaded
    expect(run(OM_KIND_TERRAIN).trouble == Trouble::NoMap && server.asked.empty(), "terrain needs a map");
    const QString map = inside(source + "/tests/maps/us-co");
    const QString version = QFileInfo(map).fileName();
    QDir().mkpath(folder("versions/") + version);
    for (const char *f : {"/package.mbtiles", "/search.sqlite", "/record.json"}) QFile::copy(map + f, folder("versions/") + version + f);
    put(folder("active.json"), "{\"schema\":1,\"version\":\"" + version.toUtf8() + "\"}");
    const auto area = readInstalled(maps, "us-co", OM_KIND_MAP);
    expect(area && area->area && (*area->area)[0] == -109.0631, "where the map goes");

    // Flood zones and lands
    Served &l = server.files[at(OM_KIND_LANDS)];
    l.body = lands(source, scratch, "1");
    expect(at(OM_KIND_LANDS) == "/ianrastall/offline-maps/releases/download/overlays/us-co-overlays.mbtiles" && run(OM_KIND_LANDS).trouble == Trouble::None, "flood zones and lands");
    auto here = readInstalled(maps, "us-co", OM_KIND_LANDS);
    const QByteArray landsRecord = here ? get(inside(folder("overlays")) + "/record.json") : QByteArray();
    expect(here && here->version.endsWith(hex(l.body).left(12)) && landsRecord.contains("\"flood_product\": \"NFHL_08\"") && landsRecord.contains("\"west\": -109.0631") && QJsonDocument::fromJson(landsRecord).isObject(), "and their record");
    expect(run(OM_KIND_LANDS).same, "nothing newer");
    l = {.body = package(source, scratch, "1"), .etag = "\"map\"", .modified = "Mon, 14 Dec 2026 04:08:42 GMT"};
    expect(run(OM_KIND_LANDS).trouble == Trouble::Damaged && readInstalled(maps, "us-co", OM_KIND_LANDS)->version == here->version, "a map is not lands");
    l = {.body = lands(source, scratch, "1", "UPDATE metadata SET value = '10,40,11,41' WHERE name = 'bounds';"), .etag = "\"far\"", .modified = "Mon, 14 Dec 2026 04:08:42 GMT"};
    expect(run(OM_KIND_LANDS).trouble == Trouble::Damaged, "nor are those of elsewhere");
    l = {.body = lands(source, scratch, "2"), .etag = "\"two\"", .modified = "Mon, 14 Dec 2026 04:08:42 GMT"};
    {
        // Meanwhile a virus scanner looks at a file that is to be removed, and lets go of it a little later.
        const QString part = folder("overlays/staging/package.part"), note = folder("overlays/staging/download.json");
        std::jthread scanner;
        const Outcome looked = d.get(maps, co, OM_KIND_LANDS, [&](Downloads::Step step, qint64, qint64) {
            if (step != Downloads::Checking || scanner.joinable()) return;
            const HANDLE held = CreateFileW(reinterpret_cast<const wchar_t *>(note.utf16()), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
            expect(held != INVALID_HANDLE_VALUE, "the scanner has it");
            scanner = std::jthread([held, part] { for (int i = 0; i < 1000 && QFile::exists(part); ++i) QThread::msleep(5); QThread::msleep(150); CloseHandle(held); });
        }, go);
        expect(looked.trouble == Trouble::None && scanner.joinable() && !QFile::exists(note), "what is left over is removed even if a scanner has it open");
    }
    expect(tidy(OM_KIND_LANDS) == 0 && QDir(folder("overlays/versions")).entryList(QDir::Dirs | QDir::NoDotAndDotDot).size() == 1, "newer ones take their place");

    // Addresses and places
    const QByteArray listed = "/ianrastall/offline-maps/releases/download/extras/manifest.json", early = "2026-11-14T21:20:41Z", late = "2026-12-20T21:20:41Z";
    Served &p = server.files[at(OM_KIND_PLACES)], &list = server.files[listed];
    p.body = places(source, scratch, early);
    list = {.body = "<html>Sorry</html>"};
    expect(run(OM_KIND_PLACES).trouble == Trouble::Damaged && server.asked.size() == 1, "a list that is none");
    list.body = listOf(p.body, early);
    p.stopAfter = p.body.size() / 5;
    expect(run(OM_KIND_PLACES).trouble == Trouble::Network && !readInstalled(maps, "us-co", OM_KIND_PLACES), "a part of the places");
    p.stopAfter = -1;
    expect(run(OM_KIND_PLACES).trouble == Trouble::None && server.asked.back().contains("bytes="), "and the rest");
    here = readInstalled(maps, "us-co", OM_KIND_PLACES);
    const QJsonObject record = QJsonDocument::fromJson(get(inside(folder("extras")) + "/record.json")).object();
    expect(here && here->sum == hex(p.body) && here->time == early && here->source.date() == QDate(2026, 11, 14) && record["region_id"] == "us-co" && record["prepared"].toObject()["byte_length"].toInteger() == p.body.size() && record["byte_length"].toInteger() == 388468306 &&
        record["prepared"].toObject()["url"].toString().startsWith("https://github.com/") && record["downloaded_at"].toString() > "2026-06", "their record");
    expect(run(OM_KIND_PLACES).same && server.asked.size() == 1, "the list says that there is nothing newer");
    const auto offer = [&](const QByteArray &body, const QByteArray &time) { p.body = body; p.etag = "\"" + hex(body).left(8) + "\""; list.body = listOf(body, time); };
    offer(places(source, scratch, "2026-10-01T00:00:00Z"), "2026-10-01T00:00:00Z");
    expect(run(OM_KIND_PLACES).same, "nor older data");
    offer(places(source, scratch, late, "us-wy"), late);
    expect(run(OM_KIND_PLACES).trouble == Trouble::Damaged, "places of elsewhere");
    offer(places(source, scratch, late, "us-co", "DELETE FROM towns;"), late);
    expect(run(OM_KIND_PLACES).trouble == Trouble::Damaged, "addresses without towns");
    offer(places(source, scratch, late), late);
    p.body[p.body.size() / 2] = char(p.body[p.body.size() / 2] ^ 1);
    expect(run(OM_KIND_PLACES).trouble == Trouble::Damaged && readInstalled(maps, "us-co", OM_KIND_PLACES)->time == early, "a single wrong bit");
    p.body += "x";
    expect(run(OM_KIND_PLACES).trouble == Trouble::Changed, "a file that is not the one in the list");
    offer(places(source, scratch, late), late);
    expect(run(OM_KIND_PLACES).trouble == Trouble::None && readInstalled(maps, "us-co", OM_KIND_PLACES)->time == late && tidy(OM_KIND_PLACES) == 0, "newer places");

    // Terrain
    int pictures = 0;
    const QByteArray gap(700'000, 'x');
    Served &w = server.files[at(OM_KIND_TERRAIN)];
    w.body = world(source, true, gap, &pictures);
    server.breakAt = 5;
    Outcome o = run(OM_KIND_TERRAIN);
    expect(o.trouble == Trouble::None && server.count("HEAD") == 1 && server.count("GET") == 3 + pictures + 1, "terrain, with a part that had to be asked for again");
    here = readInstalled(maps, "us-co", OM_KIND_TERRAIN);
    const QString ground = here ? inside(folder("terrain")) : QString(), theirs = inside(source + "/tests/maps/us-co/terrain") + "/terrain.mbtiles";
    expect(ask(ground + "/terrain.mbtiles", "SELECT COUNT(*) FROM tiles").toInt() == pictures && ask(ground + "/terrain.mbtiles", "SELECT value FROM metadata WHERE name = 'attribution'").contains("U.S. Geological Survey"), "all its squares, and whose they are");
    {
        sqlite3 *db = nullptr;
        sqlite3_open_v2((ground + "/terrain.mbtiles").toUtf8().constData(), &db, SQLITE_OPEN_READONLY, nullptr);
        sqlite3_exec(db, ("ATTACH '" + theirs.toUtf8() + "' AS a").constData(), nullptr, nullptr, nullptr);
        sqlite3_stmt *q = nullptr;
        expect(sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM a.tiles x JOIN main.tiles y USING (zoom_level, tile_column, tile_row) WHERE x.tile_data = y.tile_data", -1, &q, nullptr) == SQLITE_OK && sqlite3_step(q) == SQLITE_ROW && sqlite3_column_int(q, 0) == pictures - 1, "each in its place");
        sqlite3_finalize(q);
        sqlite3_close(db);
    }
    const QJsonObject heights = QJsonDocument::fromJson(get(ground + "/record.json")).object();
    expect(heights["tiles"].toInt() == pictures && heights["max_zoom"].toInt() == 12 && heights["archive_length"].toInteger() == w.body.size() && heights["bounds"].toObject()["east"].toDouble() == -102.0355 && heights["attribution"].toString().startsWith("Terrain: Mapterhorn"), "the record of terrain");
    expect(run(OM_KIND_TERRAIN).same && server.asked.size() == 1, "nothing newer of terrain");

    w = {.body = world(source, false, gap, &pictures), .etag = "\"new\"", .modified = "Mon, 14 Dec 2026 04:08:42 GMT"};
    loaded = 0;
    server.asked.clear();
    o = d.get(maps, co, OM_KIND_TERRAIN, tell, [&] { return loaded > 0 && loaded < whole && server.count("GET") >= 5; });
    expect(o.trouble == Trouble::Stopped && readBegun(maps, "us-co", OM_KIND_TERRAIN).here > 0 && readInstalled(maps, "us-co", OM_KIND_TERRAIN)->version == here->version, "terrain is stopped");
    const int before = server.count("GET");
    expect(run(OM_KIND_TERRAIN).trouble == Trouble::None && server.count("GET") < 3 + pictures && before + server.count("GET") <= 2 * 3 + pictures + 1 && readInstalled(maps, "us-co", OM_KIND_TERRAIN)->version != here->version && !readBegun(maps, "us-co", OM_KIND_TERRAIN).here, "and goes on from there");
    expect(tidy(OM_KIND_TERRAIN) == 0, "one terrain is left");
    w.etag = "\"later\"";
    w.modified = "Tue, 15 Dec 2026 04:08:42 GMT";
    server.asked.clear();
    o = d.get(maps, co, OM_KIND_TERRAIN, [&](Downloads::Step, qint64, qint64) { if (server.count("GET") >= 5) server.refusing = 403; }, go);
    const int had = server.count("GET");
    server.refusing = 0;
    expect(o.trouble == Trouble::Refused && had >= 5, "the server gives up in the middle of the terrain");
    expect(run(OM_KIND_TERRAIN).trouble == Trouble::None && server.count("GET") < 3 + pictures && had + server.count("GET") <= 2 * 3 + pictures + 2, "and what had come is kept");
    expect(tidy(OM_KIND_TERRAIN) == 0, "still one terrain");
    here = readInstalled(maps, "us-co", OM_KIND_TERRAIN);
    const auto fails = [&](Trouble t, const char *what) { const Trouble got = run(OM_KIND_TERRAIN).trouble; expect(got == t && readInstalled(maps, "us-co", OM_KIND_TERRAIN)->version == here->version, what); if (got != t) fprintf(stderr, "  %d\n", int(got)); };
    w.etag = "\"3\"";
    w.ranges = false;
    fails(Trouble::Changed, "a server that would send the whole world");
    w.ranges = true;
    w.wrongRange = true;
    fails(Trouble::Changed, "another part than was asked for");
    w.wrongRange = false;
    w.status = 403;
    fails(Trouble::Refused, "refused terrain");
    w.status = 200;
    const QByteArray good = w.body;
    w.body = "PMTiles" + QByteArray(300, 'y');
    fails(Trouble::Damaged, "no archive");
    w.body = good;
    for (int i = 127; i < 160; ++i) w.body[i] = '\xff';
    fails(Trouble::Damaged, "a damaged directory");
    w.body = good;
    w.body.replace("RIFF", "RAFF");
    fails(Trouble::Damaged, "no pictures");
    w.body = good;
    expect(Downloads({.server = server.address(), .spare = qint64(1) << 60}).get(maps, co, OM_KIND_TERRAIN, tell, go).trouble == Trouble::Space, "no room for terrain");

    // Opened together, and drawn
    om_map *all = nullptr;
    std::vector<uint32_t> square(256 * 256), plain(256 * 256);
    expect(om_open((source + "/content/world-overview.mbtiles").toUtf8().constData(), maps.toUtf8().constData(), &all) == OM_OK, "all of it can be opened");
    const om_point town = om_from_degrees(-105.29, 40.013);
    const int x = int(town.x * 4096), y = int(town.y * 4096);
    expect(om_draw(all, {12, x, y, 256, 12, 1, OM_SHOW_SHADING}, square.data(), 256, nullptr, nullptr) == OM_OK && om_draw(all, {12, x, y, 256, 12, 1, 0}, plain.data(), 256, nullptr, nullptr) == OM_OK && square != plain, "hills are shaded");
    om_close(all);

    // The same through the list
    server.files[listed] = {.body = listOf(places(source, scratch, "2026-12-29T00:00:00Z"), "2026-12-29T00:00:00Z")};
    server.asked.clear();
    MapsModel m(maps, {}, {.server = server.address()});
    const auto until = [&](auto done, const char *what) { QElapsedTimer t; t.start(); while (!done() && t.elapsed() < 20'000) QCoreApplication::processEvents(QEventLoop::AllEvents, 20); expect(done(), what); };
    const auto idle = [&] { return m.ready() && !m.busy(); };
    const auto row = [&](const QString &name, om_kind kind) { for (int i = 0; i < m.rowCount(); ++i) if (m.index(i, 0).data() == name && m.index(i, 0).data(MapsModel::KindRole).toInt() == kind) return i; return -1; };
    m.use({});
    until(idle, "looked through");
    for (int k = 0; k < OM_KINDS; ++k) expect(m.here(om_kind(k)) == 1, "one of each kind");
    expect(m.all(OM_KIND_LANDS) == 52 && m.all(OM_KIND_TERRAIN) == 540 && row("Andorra", OM_KIND_LANDS) == -1, "lands are in the United States only");
    const int hills = row("United States: Colorado", OM_KIND_TERRAIN), away = row("Andorra", OM_KIND_TERRAIN);
    expect(!m.canGet(away) && m.index(away, MapsModel::State).data() == "Get its map first" && m.canGet(hills), "first the map");
    m.check();
    until(idle, "asked about all kinds");
    expect(server.asked.size() == 4 && m.newer(OM_KIND_PLACES) == 1 && m.newer(OM_KIND_TERRAIN) == 1 && m.newer(OM_KIND_LANDS) == 0 && m.doing().contains("Addresses and Places 1, Terrain 1 ("), "what is newer");
    m.get({hills});
    expect(m.doing().contains("Colorado (terrain)"), "says what it gets");
    until(idle, "terrain through the list");
    expect(m.newer(OM_KIND_TERRAIN) == 0 && m.old() == QStringList{"us-co/terrain"}, "what was replaced is noted");
    m.tidy();
    until([&] { return m.old().isEmpty(); }, "and removed");
    expect(QDir(folder("terrain/versions")).entryList(QDir::Dirs | QDir::NoDotAndDotDot).size() == 1 && m.here(OM_KIND_MAP) == 1, "only that");
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir scratch;
    const QString source = QDir::fromNativeSeparators(app.arguments().value(1));
    QElapsedTimer t;
    t.start();
    if (app.arguments().value(2) == "--ask") {           // by hand: asks the real servers about some maps, and downloads nothing
        std::vector<Wanted> some;
        for (int i = 0; i < om_offer_count(); ++i) if (app.arguments().mid(3).contains(om_offer_at(i).id)) for (int k = 0; k < OM_KINDS; ++k) if (k != OM_KIND_PLACES) some.push_back({om_offer_at(i), om_kind(k), {}, {}});
        Downloads().look(some, [&](size_t i, const Outcome &o) { printf("%s %s: %d, %lld bytes, %s, %s\n", some[i].offer.id, qPrintable(MapsModel::title(some[i].kind)), int(o.trouble), o.remote.length, o.remote.etag.constData(), o.remote.modified.constData()); }, [] { return false; });
        return 0;
    }
    if (app.arguments().value(2) == "--here") {          // by hand: the same about all but the places in a map folder, which is only read
        std::vector<Wanted> some;
        for (int i = 0; i < om_offer_count(); ++i) for (om_kind k : {OM_KIND_MAP, OM_KIND_TERRAIN, OM_KIND_LANDS}) {
            const om_offer o = om_offer_at(i);
            const auto here = readInstalled(app.arguments().value(3), o.id, k), map = readInstalled(app.arguments().value(3), o.id, OM_KIND_MAP);
            if (here) some.push_back({o, k, here, map ? map->area : std::nullopt});
        }
        int same[OM_KINDS] = {}, newer[OM_KINDS] = {}, silent[OM_KINDS] = {};
        Downloads().look(some, [&](size_t i, const Outcome &o) { ++(o.trouble != Trouble::None ? silent : o.same ? same : newer)[some[i].kind]; if (o.trouble == Trouble::None && !o.same) printf("newer: %s %s\n", some[i].offer.id, qPrintable(MapsModel::title(some[i].kind))); }, [] { return false; });
        for (om_kind k : {OM_KIND_MAP, OM_KIND_TERRAIN, OM_KIND_LANDS}) printf("%s: %d up to date, %d newer, %d without an answer\n", qPrintable(MapsModel::title(k)), same[k], newer[k], silent[k]);
        return 0;
    }
    if (app.arguments().value(2) == "--get") {           // by hand: really gets everything there is for some regions, into the folder given: --get <folder> <ids>
        const Downloads d;
        int bad = 0;
        for (const QString &id : app.arguments().mid(4)) for (int i = 0; i < om_offer_count(); ++i) if (id == om_offer_at(i).id) for (int k = 0; k < OM_KINDS; ++k) {
            const om_offer o = om_offer_at(i);
            if (!o.bytes[k]) continue;
            t.restart();
            qint64 loaded = 0;
            int last = -1;
            QString when;
            const Outcome a = d.get(app.arguments().value(3), o, om_kind(k), [&](Downloads::Step s, qint64 done, qint64) { if (s == Downloads::Loading) loaded = done; if (s != last) { last = s; when += QString(" %1@%2").arg(s).arg(double(t.elapsed()) / 1000, 0, 'f', 1); } }, [] { return false; });
            bad += a.trouble != Trouble::None;
            printf("%s %s: trouble %d, same %d, %.1f MB in %.1f s (steps%s), of %s\n", o.id, qPrintable(MapsModel::title(om_kind(k))), int(a.trouble), a.same, double(loaded) / 1e6, double(t.elapsed()) / 1000, qPrintable(when), qPrintable(a.remote.date().toString(Qt::ISODate)));
            fflush(stdout);
        }
        return bad;
    }
    expect(dateOf("Sat, 14 Nov 2026 04:08:42 GMT") == QDate(2026, 11, 14) && !dateOf("soon").isValid(), "dates of the web");
    single(source, scratch.path());
    printf("one map: %lld ms\n", t.restart());
    several(source, scratch.path());
    printf("several: %lld ms\n", t.restart());
    doors(source, scratch.path());
    printf("several servers: %lld ms\n", t.restart());
    rest(source, scratch.path());
    printf("what goes with a map: %lld ms\n", t.elapsed());
    printf("%d failures\n", failures);
    return failures != 0;
}
