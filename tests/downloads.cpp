// Getting maps from a server that is part of this test and does everything wrong a server can do
#include "maps_model.hpp"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <cstdio>
#include <map>
#include <winsqlite/winsqlite3.h>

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
    int refusing = 0;                                    // a status for everything
    Server() {
        server_.listen(QHostAddress::LocalHost);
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
    QString address() const { return QString("http://127.0.0.1:%1").arg(server_.serverPort()); }
    int count(const QByteArray &start) const { return int(std::ranges::count_if(asked, [&](const QByteArray &a) { return a.startsWith(start); })); }
private:
    static QByteArray header(const QByteArray &all, const QByteArray &name) {
        for (const QByteArray &line : all.split('\n')) if (line.toLower().startsWith(name + ":")) return line.mid(name.size() + 1).trimmed();
        return {};
    }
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
        const qint64 from = f.ranges && range.startsWith("bytes=") && header(all, "if-range") == f.etag ? range.mid(6).chopped(1).toLongLong() : 0;
        QByteArray body = f.body.mid(from), top = from ? "HTTP/1.1 206 Partial Content\r\nContent-Range: bytes " + QByteArray::number(from + (f.wrongRange ? 1 : 0)) + "-" + QByteArray::number(f.body.size() - 1) + "/" + QByteArray::number(f.body.size()) + "\r\n" : QByteArray("HTTP/1.1 200 OK\r\n");
        top += "Content-Length: " + QByteArray::number(body.size()) + "\r\nConnection: close\r\n";
        if (!f.etag.isEmpty()) top += "ETag: " + f.etag + "\r\n";
        if (!f.modified.isEmpty()) top += "Last-Modified: " + f.modified + "\r\n";
        if (f.ranges) top += "Accept-Ranges: bytes\r\n";
        s.write(top + "\r\n");
        if (method == "HEAD") { s.disconnectFromHost(); return; }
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
    const auto run = [&] { steps.clear(); server.asked.clear(); stopping = false; return d.get(maps, ad, tell, stop); };
    const auto now = [&] { const auto i = readInstalled(maps, "ad"); return i ? ask(maps + "/ad/versions/" + i->version + "/package.mbtiles", "SELECT value FROM metadata WHERE name = 'version'") : QByteArray("none"); };
    const auto clean = [&] { return !QFile::exists(staging + "/package.part") && !QFile::exists(staging + "/download.json"); };

    // A server that breaks off, and then does so again after the rest was asked for
    f.stopAfter = 300'000;
    Outcome o = run();
    expect(o.trouble == Trouble::Network && server.count("GET") == 3 && server.asked[3] == "GET " + path + " bytes=300000-" && now() == "none", "a connection that breaks is taken up again, but not for ever");
    expect(readBegun(maps, "ad").here == 900'000 && readBegun(maps, "ad").all == first.size(), "and what came is kept");
    f.stopAfter = -1;
    o = run();
    expect(o.trouble == Trouble::None && !o.same && server.count("GET") == 1 && server.asked[1].endsWith("bytes=900000-") && now() == "1" && clean(), "the rest, and it is a map");
    expect(steps == std::vector{Downloads::Asking, Downloads::Loading, Downloads::Checking, Downloads::Indexing}, "says what it is doing");
    const auto one = readInstalled(maps, "ad");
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
    expect(om_lock_region(maps.toUtf8().constData(), "ad", &lock) == OM_OK && run().trouble == Trouble::Busy && server.asked.empty(), "not while another program does it");
    om_unlock_region(lock);
    expect(Downloads({.server = server.address(), .spare = qint64(1) << 60}).get(maps, ad, tell, stop).trouble == Trouble::Space && !QFile::exists(staging + "/package.part"), "not without room for it");

    f.stopAfter = 400'000;
    f.hang = true;
    server.asked.clear();
    stopping = false;
    loaded = 0;
    o = d.get(maps, ad, tell, [&] { return loaded == 400'000; });
    expect(o.trouble == Trouble::Stopped && server.count("GET") == 1 && readBegun(maps, "ad").here == 400'000 && now() == "1", "stopped, and what came is kept");
    f.stopAfter = 0;
    QElapsedTimer t;
    t.start();
    expect(run().trouble == Trouble::Network && t.elapsed() < 15'000 && readBegun(maps, "ad").here == 400'000, "a server that falls silent is left");
    // Meanwhile there is a third: nothing of the second is used for it.
    f = {.body = third, .etag = "\"three\"", .modified = "Tue, 15 Dec 2026 04:08:42 GMT"};
    f.stopAfter = 500'000;
    f.hang = true;
    loaded = 0;
    server.asked.clear();
    d.get(maps, ad, tell, [&] { return loaded == 500'000; });
    expect(server.count("GET") == 1 && server.asked[1] == "GET " + path && readBegun(maps, "ad").here == 500'000, "another file starts at its beginning");
    f.stopAfter = -1;
    f.wrongRange = true;
    o = run();
    expect(o.trouble == Trouble::None && now() == "3" && server.count("GET") == 2 && server.asked[3] == "GET " + path, "a wrong part is not used");
    f.wrongRange = false;

    // Two versions, of which the first is open
    expect(versions(maps, "ad").size() == 2 && om_tidy_region(maps.toUtf8().constData(), "ad") == 1 && QFile::exists(in + "/package.mbtiles") && now() == "3", "a map that is open stays");
    om_close(map);
    QDir().mkpath(maps + "/ad/versions/my own things");
    expect(om_tidy_region(maps.toUtf8().constData(), "ad") == 0 && versions(maps, "ad").size() == 2 && !QFile::exists(in) && now() == "3", "then it goes, and nothing else does");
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
    expect(!put(maps + "/file", "x") || d.get(maps + "/file", ad, tell, stop).trouble == Trouble::Disk, "a folder that cannot be written to");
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
    expect(m.folder() == maps && m.reachable() && m.free() > 0 && m.here() == 0 && m.canGet(row("ad")), "maps can go there");
    server.files[path("ad")] = {.body = package(source, scratch, "1")};
    m.get({row("ad"), row("mc"), row("ad")});
    expect(m.loading() && state("mc") == "Waiting" && m.doing().contains("1 more waiting"), "one after the other");
    until(idle, "both were tried");
    expect(installed == QStringList{"ad"} && m.here() == 1 && state("ad") == "Up to date" && state("mc") == "Geofabrik no longer has this map" && !m.canGet(row("ad")) && m.canGet(row("mc")), "one is here, one is not to be had");
    expect(m.doing().contains("Monaco") && m.doing().contains("1 map is up to date"), "and it says so");
    expect(m.index(row("ad"), MapsModel::Here).data().toString() == "Yes, of " + QLocale().toString(QDate(2026, 12, 12), "MMM d, yyyy"), "of what day it is");

    // A newer one
    server.files[path("ad")] = {.body = package(source, scratch, "2"), .etag = "\"two\"", .modified = "Mon, 14 Dec 2026 04:08:42 GMT"};
    server.asked.clear();
    m.check();
    until(idle, "asked");
    expect(m.newer() == 1 && server.asked.size() == 1 && server.count("HEAD") == 1 && state("ad").startsWith("Newer map of") && m.doing().contains("newer version of 1 map"), "only what is here is asked about");
    m.get({row("ad")});
    until(idle, "updated");
    expect(m.newer() == 0 && m.old() == QStringList{"ad"} && versions(maps, "ad").size() == 2, "the map before is noted");
    m.tidy();
    until([&] { return m.old().isEmpty(); }, "and removed");
    expect(versions(maps, "ad").size() == 1, "there is one again");

    // A server that refuses is asked once, not five hundred times.
    server.refusing = 403;
    server.asked.clear();
    m.get({row("mc"), row("li"), row("lu")});
    until(idle, "refused");
    expect(server.asked.size() == 1 && state("mc").contains("refuses") && state("li").isEmpty() && m.doing().contains("Geofabrik refuses this computer"), "refused, and the others are not tried");
    m.check();
    until(idle, "asked again");
    expect(m.newer() == 0 && m.doing().contains("Geofabrik refuses to answer this computer, so 1 map could not be checked"), "says that it could not find out");
    std::vector<om_offer> many;
    for (int i = 0; i < om_offer_count(); ++i) many.push_back(om_offer_at(i));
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
    expect(state("li").isEmpty() && state("ad").startsWith("Stopped") && m.here() == 1, "nothing is waiting, and the map before is there");
    {
        MapsModel other(maps, {}, {.server = server.address()});
        other.use({});
        until([&] { return other.ready(); }, "looked through again");
        expect(other.index(row("ad"), MapsModel::State).data().toString().endsWith("downloaded so far"), "what was begun is shown");
        other.get({row("ad")});
        until([&] { return other.loading() && other.permille() > 0; }, "goes on");
    }
    expect(readBegun(maps, "ad").here > 0, "closed in the middle, and the beginning is kept");
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir scratch;
    const QString source = QDir::fromNativeSeparators(app.arguments().value(1));
    QElapsedTimer t;
    t.start();
    if (app.arguments().value(2) == "--ask") {           // by hand: asks the real servers about some maps, and downloads nothing
        std::vector<om_offer> some;
        for (int i = 0; i < om_offer_count(); ++i) if (app.arguments().mid(3).contains(om_offer_at(i).id)) some.push_back(om_offer_at(i));
        Downloads().look(some, [&](size_t i, const Outcome &o) { printf("%s: %d, %lld bytes, %s, %s\n", some[i].id, int(o.trouble), o.remote.length, o.remote.etag.constData(), o.remote.modified.constData()); }, [] { return false; });
        return 0;
    }
    expect(dateOf("Sat, 14 Nov 2026 04:08:42 GMT") == QDate(2026, 11, 14) && !dateOf("soon").isValid(), "dates of the web");
    single(source, scratch.path());
    printf("one map: %lld ms\n", t.restart());
    several(source, scratch.path());
    printf("several: %lld ms\n", t.elapsed());
    printf("%d failures\n", failures);
    return failures != 0;
}
