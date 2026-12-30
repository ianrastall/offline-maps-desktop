#include "saved_places.hpp"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <algorithm>
#include <cmath>
#include <optional>

namespace {
struct Content { std::vector<SavedPlace> places; qint64 next = 1; QJsonObject taken; };
constexpr double largestId = 9e15;                       // exact in a double

std::optional<qint64> idOf(const QJsonValue &v) {
    const double d = v.toDouble(-1);
    if (d < 1 || d > largestId || d != std::floor(d)) return {};
    return qint64(d);
}
std::optional<Content> parse(const QByteArray &bytes) {
    const QJsonObject o = QJsonDocument::fromJson(bytes).object();
    Content c;
    const auto next = idOf(o.value("next_id"));
    if (o.value("schema").toInt() != 1 || !o.value("places").isArray() || !next) return {};
    c.next = *next;
    c.taken = o.value("taken").toObject();
    for (const QJsonValue &v : o.value("places").toArray()) {
        const QJsonObject p = v.toObject();
        const auto id = idOf(p.value("id"));
        SavedPlace s{id.value_or(0), SavedPlaces::tidyName(p.value("name").toString()), p.value("note").toString().left(SavedPlaces::mostNote),
            p.value("latitude").toDouble(999), p.value("longitude").toDouble(999), p.value("created_at").toString(), p.value("updated_at").toString()};
        if (!id || s.name.isEmpty() || std::abs(s.lat) > 90 || std::abs(s.lon) > 180) return {};
        c.places.push_back(std::move(s));
        c.next = std::max(c.next, *id + 1);
    }
    return c;
}
std::optional<QByteArray> readAll(const QString &name) {
    QFile f(name);
    if (!f.open(QFile::ReadOnly) || f.size() > 64 << 20) return {};
    return f.readAll();
}
QString now() { return QDateTime::currentDateTimeUtc().toString(Qt::ISODate); }
QString tr(const char *text) { return QCoreApplication::translate("SavedPlaces", text); }
}

SavedPlaces::SavedPlaces(const QString &file) : file_(file) {
    if (!QFile::exists(file)) return;
    const auto bytes = readAll(file);
    if (auto c = bytes ? parse(*bytes) : std::nullopt) {
        places_ = std::move(c->places);
        next_ = c->next;
        taken_ = c->taken;
        return;
    }
    const QFileInfo info(file);
    const QString aside = info.dir().filePath(info.completeBaseName() + ".unreadable-" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz") + ".json");
    locked_ = !QFile::rename(file, aside);
    trouble_ = locked_ ? tr("Your saved places could not be read, and nothing can be saved:\n%1").arg(QDir::toNativeSeparators(file))
                       : tr("Your saved places could not be read. The file was kept:\n%1").arg(QDir::toNativeSeparators(aside));
}

const SavedPlace *SavedPlaces::find(qint64 id) const {
    const auto p = std::find_if(places_.begin(), places_.end(), [id](auto &s) { return s.id == id; });
    return p == places_.end() ? nullptr : &*p;
}
QString SavedPlaces::tidyName(const QString &name) {
    QString s = name.simplified();
    s.removeIf([](QChar c) { return c.category() == QChar::Other_Control; });
    s.truncate(mostName);
    if (!s.isEmpty() && s.back().isHighSurrogate()) s.chop(1);
    return s.trimmed();
}

bool SavedPlaces::write(std::vector<SavedPlace> places, qint64 next, QJsonObject taken) {
    if (locked_) return false;
    QJsonArray list;
    for (const SavedPlace &p : places)
        list.append(QJsonObject{{"id", p.id}, {"name", p.name}, {"note", p.note}, {"latitude", p.lat}, {"longitude", p.lon}, {"created_at", p.created}, {"updated_at", p.updated}});
    const QJsonObject all{{"schema", 1}, {"next_id", next}, {"places", list}, {"taken", taken}};
    QDir().mkpath(QFileInfo(file_).path());
    QSaveFile f(file_);
    const QByteArray bytes = QJsonDocument(all).toJson();
    if (!f.open(QFile::WriteOnly) || f.write(bytes) != bytes.size() || !f.commit()) {
        trouble_ = tr("Your places could not be saved: %1").arg(f.errorString());
        return false;
    }
    places_ = std::move(places);
    next_ = next;
    taken_ = std::move(taken);
    trouble_.clear();
    return true;
}

int SavedPlaces::import(const QString &file) {
    const QString key = QDir::cleanPath(QFileInfo(file).absoluteFilePath()).toLower();
    if (locked_ || QFileInfo(file_).absoluteFilePath().toLower() == key) return 0;
    const auto bytes = readAll(file);
    const auto theirs = bytes ? parse(*bytes) : std::nullopt;
    if (!theirs) return 0;
    const qint64 known = idOf(taken_.value(key)).value_or(1);
    if (theirs->next <= known) return 0;
    auto places = places_;
    qint64 next = next_;
    int count = 0;
    for (SavedPlace p : theirs->places) {
        const bool here = std::any_of(places.begin(), places.end(), [&](auto &q) { return q.name == p.name && q.lat == p.lat && q.lon == p.lon; });
        if (p.id < known || here || places.size() >= size_t(mostPlaces)) continue;
        p.id = next++;
        places.push_back(std::move(p));
        ++count;
    }
    auto taken = taken_;
    taken.insert(key, theirs->next);
    return write(std::move(places), next, std::move(taken)) ? count : 0;
}

qint64 SavedPlaces::add(SavedPlace p) {
    if (places_.size() >= size_t(mostPlaces)) { trouble_ = tr("There are already %1 saved places.").arg(mostPlaces); return 0; }
    p.name = tidyName(p.name);
    p.note = p.note.trimmed().left(mostNote);
    if (p.name.isEmpty() || !(std::abs(p.lat) <= 90) || !(std::abs(p.lon) <= 180)) return 0;
    p.id = next_;
    p.created = p.updated = now();
    auto places = places_;
    places.push_back(p);
    return write(std::move(places), next_ + 1, taken_) ? p.id : 0;
}
bool SavedPlaces::change(qint64 id, const QString &name, const QString &note) {
    const QString tidy = tidyName(name);
    auto places = places_;
    const auto p = std::find_if(places.begin(), places.end(), [id](auto &s) { return s.id == id; });
    if (p == places.end() || tidy.isEmpty()) return false;
    p->name = tidy;
    p->note = note.trimmed().left(mostNote);
    p->updated = now();
    return write(std::move(places), next_, taken_);
}
bool SavedPlaces::remove(qint64 id) {
    auto places = places_;
    return std::erase_if(places, [id](auto &s) { return s.id == id; }) && write(std::move(places), next_, taken_);
}
bool SavedPlaces::restore(const SavedPlace &p) {
    if (find(p.id) || p.id < 1 || p.id >= next_) return false;
    auto places = places_;
    places.push_back(p);
    std::sort(places.begin(), places.end(), [](auto &a, auto &b) { return a.id < b.id; });
    return write(std::move(places), next_, taken_);
}
