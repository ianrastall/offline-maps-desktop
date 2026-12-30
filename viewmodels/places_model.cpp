#include "places_model.hpp"
#include "map_model.hpp"
#include <algorithm>

PlacesModel::PlacesModel(const QString &file, QObject *parent) : QObject(parent), places_(file) {}

void PlacesModel::import(const QString &file) { if (places_.import(file)) emit changed(); }
Spot PlacesModel::spotOf(const SavedPlace &p) { return {p.name, p.note.section('\n', 0, 0), {p.lon, p.lat}, 16, p.id}; }
std::vector<Spot> PlacesModel::saved() const {
    std::vector<Spot> all;
    for (const SavedPlace &p : places_.all()) all.push_back(spotOf(p));
    std::stable_sort(all.begin(), all.end(), [](auto &a, auto &b) { return QString::localeAwareCompare(a.title, b.title) < 0; });
    return all;
}
void PlacesModel::look(const Spot &spot) { spot_ = spot; new_ = false; turn(Looking); }
void PlacesModel::look(qint64 id) { if (const SavedPlace *p = places_.find(id)) look(spotOf(*p)); }
void PlacesModel::begin(const Spot &spot) { spot_ = spot; spot_.saved = 0; new_ = true; turn(Editing); }
void PlacesModel::edit() { if (state_ == Looking) turn(Editing); }
void PlacesModel::cancel() { if (state_ == Editing) { if (new_) close(); else turn(Looking); } }
bool PlacesModel::save(const QString &name, const QString &note) {
    if (state_ != Editing) return false;
    qint64 id = spot_.saved;
    if (id) { if (!places_.change(id, name, note)) id = 0; }
    else id = places_.add({0, name, note, spot_.at.y, spot_.at.x, {}, {}});
    if (!id) { emit changed(); return false; }
    look(id);
    return true;
}
void PlacesModel::remove() {
    const SavedPlace *p = savedOne();
    if (!p) return;
    const SavedPlace before = *p;
    if (!places_.remove(before.id)) { emit changed(); return; }
    gone_ = before;
    turn(Removed);
}
void PlacesModel::undo() {
    if (state_ != Removed) return;
    if (places_.restore(gone_)) look(gone_.id); else emit changed();
}
void PlacesModel::close() { spot_ = {}; turn(Nothing); }
