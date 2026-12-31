#include "original.hpp"
#include "saved_places.hpp"
#include "search_model.hpp"
#include "settings.hpp"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <cstdio>

static int failures = 0;
static void expect(bool good, const char *what) { if (!good) { ++failures; fprintf(stderr, "Not as expected: %s\n", what); } }

static bool put(const QString &name, const QByteArray &text) { QFile f(name); return f.open(QFile::WriteOnly) && f.write(text) == text.size(); }
static QByteArray get(const QString &name) { QFile f(name); return f.open(QFile::ReadOnly) ? f.readAll() : QByteArray(); }
static void places(const QString &folder) {
    const QString file = folder + "/new/saved-places.json", theirs = folder + "/theirs.json";
    qint64 a = 0;
    {
        SavedPlaces s(file);
        expect(s.all().empty() && s.trouble().isEmpty(), "no places at first");
        a = s.add({0, QString::fromUtf8("  Caf\u00e9 \n am See "), " gut ", 47.5, 9.25, {}, {}});
        expect(a == 1 && s.add({0, "Second", {}, -33, 151, {}, {}}) == 2, "two places");
        expect(!s.add({0, " \t ", {}, 1, 1, {}, {}}) && !s.add({0, "x", {}, 91, 1, {}, {}}) && !s.add({0, "x", {}, qQNaN(), 1, {}, {}}), "neither without a name nor off the earth");
    }
    {
        SavedPlaces s(file);
        expect(s.all().size() == 2 && s.find(a) && s.find(a)->name == QString::fromUtf8("Caf\u00e9 am See") && s.find(a)->note == "gut" && s.find(a)->lon == 9.25, "they stay");
        expect(s.change(a, "Lake", "") && s.find(a)->name == "Lake" && !s.change(a, "", "") && !s.change(99, "x", ""), "a new name");
        const SavedPlace gone = *s.find(2);
        expect(s.remove(2) && !s.find(2) && !s.remove(2) && s.restore(gone) && s.find(2) && !s.restore(gone), "removed and brought back");
        expect(s.remove(2) && s.add({0, "Third", {}, 0, 0, {}, {}}) == 3, "an id is not used twice");
    }
    // From Offline Maps
    const QByteArray one = R"({"id":1,"name":"Home","note":"","latitude":40,"longitude":-105,"created_at":"2026-01-01T00:00:00Z","updated_at":"2026-01-01T00:00:00Z"})", two = QByteArray(one).replace("\"id\":1", "\"id\":2").replace("Home", "Work");
    const QByteArray first = R"({"schema":1,"next_id":2,"places":[)" + one + "]}";
    put(theirs, first);
    {
        SavedPlaces s(file);
        expect(s.import(theirs) == 1 && s.all().size() == 3 && s.all().back().name == "Home" && s.import(theirs) == 0, "taken over once");
        expect(s.remove(s.all().back().id) && s.import(theirs) == 0, "what was removed does not come back");
        expect(get(theirs) == first, "the other file is as it was");
        put(theirs, R"({"schema":1,"next_id":3,"places":[)" + one + "," + two + "]}");
    }
    {
        SavedPlaces s(file);
        expect(s.import(theirs) == 1 && s.all().back().name == "Work", "what was added there later is taken as well");
        put(theirs, "broken");
        expect(s.import(theirs) == 0 && s.import(folder + "/none.json") == 0, "a broken file or none");
    }
    put(file, "{ not json");
    {
        SavedPlaces s(file);
        const auto aside = QDir(folder + "/new").entryList({"saved-places.unreadable-*.json"});
        expect(s.all().empty() && !s.trouble().isEmpty() && aside.size() == 1 && get(folder + "/new/" + aside.value(0)) == "{ not json", "an unreadable file is kept");
        expect(s.add({0, "New", {}, 1, 2, {}, {}}) == 1, "and one can go on");
    }
    // A folder that cannot be written to
    put(folder + "/blocked", "a file");
    SavedPlaces s(folder + "/blocked/saved-places.json");
    expect(!s.add({0, "New", {}, 1, 2, {}, {}}) && s.all().empty() && !s.trouble().isEmpty(), "what could not be written is not shown as saved");
}
static void coordinates() {
    om_point p{};
    const auto at = [&](const char *t, double lat, double lon) { p = {}; return SearchModel::readCoordinates(QString::fromUtf8(t), &p) && std::abs(p.y - lat) < 1e-9 && std::abs(p.x - lon) < 1e-9; };
    expect(at("42.5075, 1.5218", 42.5075, 1.5218) && at("-33.9 151.2", -33.9, 151.2) && at("40,-105", 40, -105), "plain coordinates");
    expect(at("42.50750\u00b0 S  1.52180\u00b0 W", -42.5075, -1.5218) && at("42.5N 1.5e", 42.5, 1.5), "with directions, as they are copied");
    for (const char *t : {"5 10", "95, 10", "12, 190", "1500 pearl st", "12", "", "1.5 main"}) expect(!SearchModel::readCoordinates(t, &p), t);
}

int main() {
    QTemporaryDir folder;
    const QString file = folder.filePath("original.json");
    auto read = [&](const char *text) {
        QFile f(file);
        if (f.open(QFile::WriteOnly)) f.write(text);
        f.close();
        return readOriginal(file);
    };
    Original o = read(R"({"MapFolder":"G:\\Maps\\","Distances":"miles","ViewLatitude":19.4367,"ViewLongitude":-99.1919,"ViewZoom":12.01,"ContourLines":false})");
    expect(!o.contours && o.shading && o.flood && o.lands && o.outdoor, "the layers that were on");
    expect(o.folder == "G:/Maps" && o.miles && o.zoom == 12.01 && o.lat == 19.4367, "folder, distances and view");
    o = read(R"({"Distances":"kilometers","ViewLatitude":190})");
    expect(o.folder == folder.filePath("Maps") && !o.miles && o.zoom < 0, "the folder beside it, and no view that makes no sense");
    expect(read(R"({"MapFolder":"\\\\server\\maps"})").folder.isEmpty(), "nothing from the network");
    expect(read(R"({"MapFolder":"maps"})").folder.isEmpty(), "no relative folder");
    expect(read("not json").zoom < 0 && readOriginal(folder.filePath("none")).folder.isEmpty(), "a damaged or missing file");
    {
        Settings s(folder.filePath("a/settings.ini"));
        s.set("maps", QString::fromUtf8("D:/Karten Übersicht"));
        s.set("zoom", "12.5000");
    }
    Settings s(folder.filePath("a/settings.ini"));
    expect(s.text("maps") == QString::fromUtf8("D:/Karten Übersicht") && s.text("zoom").toDouble() == 12.5 && s.text("nothing").isEmpty(), "settings stay");
    // The folder from when the program had another name comes along, once.
    {
        QTemporaryDir old;
        qputenv("LOCALAPPDATA", old.path().toUtf8());
        const QDir local(old.path());
        local.mkpath("Offline Maps C17/Maps");
        { QFile f(local.filePath("Offline Maps C17/settings.ini")); (void)f.open(QFile::WriteOnly); f.write("[General]\nzoom=5\n"); }
        const QString here = Settings::defaultFile();
        expect(here == local.filePath("Offline Maps/settings.ini") && Settings(here).text("zoom") == "5" && !local.exists("Offline Maps C17") && local.exists("Offline Maps/Maps"), "the folder of the old name comes along");
        local.mkpath("Offline Maps C17");
        expect(Settings::defaultFile() == here && local.exists("Offline Maps C17"), "but never over the new one");
        const QString own = QFileInfo(here).path();
        expect(Settings::moved(local.filePath("Offline Maps C17/Maps"), own) == own + "/Maps" && Settings::moved("G:/Maps", own) == "G:/Maps", "maps in it are found");
    }
    places(folder.path());
    coordinates();
    if (!failures) puts("Settings as expected");
    return failures != 0;
}
