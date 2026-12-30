#include "maps_model.hpp"
#include <QDir>
#include <QElapsedTimer>
#include <QLocale>
#include <QStorageInfo>
#include <algorithm>

QString sizeText(qint64 bytes) {
    if (bytes < 1'000'000) return QObject::tr("under 1 MB");
    return bytes < 999'500'000 ? QObject::tr("%1 MB").arg(QLocale().toString(qRound64(bytes / 1e6))) : QObject::tr("%1 GB").arg(QLocale().toString(bytes / 1e9, 'f', 1));
}
static QString filesText(int n) { return n == 1 ? QObject::tr("1 file") : QObject::tr("%1 files").arg(n); }
static QString dateText(const QDate &d) { return QLocale().toString(d, QObject::tr("MMM d, yyyy")); }

MapsModel::MapsModel(const QString &own, const QStringList &old, const Downloads::Settings &how, QObject *parent)
    : QAbstractTableModel(parent), own_(QDir::cleanPath(own)), old_(old), downloads_(how) {
    pool_.setMaxThreadCount(1);
    pool_.setThreadPriority(QThread::LowPriority);
    for (int kind = 0; kind < OM_KINDS; ++kind) for (int i = 0; i < om_offer_count(); ++i) {
        const om_offer o = om_offer_at(i);
        if (!o.bytes[kind]) continue;
        const QString name = QString::fromUtf8(o.name), country = QString::fromUtf8(o.country);
        rows_.push_back({.offer = o, .kind = om_kind(kind), .map = i, .name = name.startsWith("All of ") ? tr("%1 (all of it)").arg(country) : name == country || name.contains(country) ? name : country + ": " + name});
    }
}
MapsModel::~MapsModel() {
    if (stop_) *stop_ = true;
    pool_.waitForDone();
    quick_.waitForDone();
}

bool MapsModel::reachable() const {
    const QString at = folder();
    return QDir(at).exists() || (at.size() > 2 && at[1] == ':' && QDir(at.left(3)).exists());
}
qint64 MapsModel::free() const {
    QString at = folder();
    while (!QDir(at).exists()) { const QString up = QFileInfo(at).absolutePath(); if (up == at) return -1; at = up; }
    return QStorageInfo(at).bytesAvailable();
}

void MapsModel::use(const QString &folder) {
    const QString clean = folder.isEmpty() ? QString() : QDir::cleanPath(folder);
    if (clean != folder_ || turn_ == 0) { stop(); ready_ = false; said_.clear(); }
    folder_ = clean;
    const int turn = ++turn_;
    quick_.start([this, turn, at = this->folder()] {
        auto here = std::make_shared<std::vector<std::optional<Installed>>>();
        auto begun = std::make_shared<std::vector<Begun>>();
        for (const Row &r : rows_) { here->push_back(readInstalled(at, r.offer.id, r.kind)); begun->push_back(readBegun(at, r.offer.id, r.kind)); }      // neither changes
        QMetaObject::invokeMethod(this, [this, turn, here, begun] {
            if (turn != turn_) return;
            for (size_t i = 0; i < rows_.size(); ++i) {
                Row &r = rows_[i];
                if (!r.here || !(*here)[i] || r.here->version != (*here)[i]->version) { r.newer.reset(); r.same = false; }
                r.here = (*here)[i];
                r.begun = (*begun)[i];
            }
            ready_ = true;
            emit dataChanged(index(0, 0), index(rowCount() - 1, Columns - 1));
            emit changed();
        });
    });
}

int MapsModel::all(om_kind kind) const { return int(std::ranges::count_if(rows_, [=](const Row &r) { return r.kind == kind; })); }
int MapsModel::here(om_kind kind) const { return int(std::ranges::count_if(rows_, [=](const Row &r) { return r.kind == kind && r.here; })); }
int MapsModel::newer(om_kind kind) const { return int(std::ranges::count_if(rows_, [=](const Row &r) { return r.kind == kind && r.newer; })); }
QString MapsModel::title(om_kind kind) { return kind == OM_KIND_MAP ? tr("Maps") : kind == OM_KIND_PLACES ? tr("Addresses and Places") : kind == OM_KIND_TERRAIN ? tr("Terrain") : tr("Flood Zones and Lands"); }
QString MapsModel::nameOf(int row) const { const Row &r = rows_[size_t(row)]; return r.kind == OM_KIND_MAP ? r.name : r.name + " (" + title(r.kind).toLower() + ')'; }
Wanted MapsModel::wanted(int row) const { const Row &r = rows_[size_t(row)], &map = rows_[size_t(r.map)]; return {r.offer, r.kind, r.here, map.here ? map.here->area : std::nullopt}; }
qint64 MapsModel::bytes(int row) const { const Row &r = rows_[size_t(row)]; return r.newer && r.newer->length > 0 ? r.newer->length : r.here && r.here->source.length > 0 ? r.here->source.length : r.offer.bytes[r.kind]; }
bool MapsModel::canGet(int row) const { const Row &r = rows_[size_t(row)]; return ready_ && !r.waiting && row != now_ && !(r.here && r.same) && (r.kind == OM_KIND_MAP || rows_[size_t(r.map)].here); }
void MapsModel::touch(int row) { emit dataChanged(index(row, 0), index(row, Columns - 1)); }

void MapsModel::get(const std::vector<int> &rows) {
    if (checking_ || !ready_) return;
    if (now_ < 0) { done_ = failed_ = 0; said_.clear(); }
    for (int row : rows) {
        if (!canGet(row)) continue;
        rows_[size_t(row)].waiting = true;
        rows_[size_t(row)].trouble.clear();
        waiting_.push_back(row);
        touch(row);
    }
    if (now_ < 0) next();
    emit changed();
}
void MapsModel::next() {
    now_ = -1;
    permille_ = -1;
    if (waiting_.empty()) return;
    now_ = waiting_.front();
    waiting_.pop_front();
    Row &r = rows_[size_t(now_)];
    r.waiting = false;
    step_ = Downloads::Asking;
    got_ = all_ = 0;
    stop_ = std::make_shared<std::atomic<bool>>(false);
    pool_.start([this, row = now_, offer = r.offer, kind = r.kind, at = folder(), stop = stop_] {
        QElapsedTimer since;
        Downloads::Step before = Downloads::Asking;
        const auto tell = [&](Downloads::Step step, qint64 done, qint64 all) {
            if (since.isValid() && since.elapsed() < 200 && step == before && done != all) return;
            since.start();
            before = step;
            QMetaObject::invokeMethod(this, [this, row, step, done, all] {
                if (row != now_) return;
                step_ = step;
                got_ = done;
                all_ = all;
                permille_ = all > 0 ? int(std::clamp<qint64>(done * 1000 / all, 0, 1000)) : -1;
                touch(row);
                emit changed();
            });
        };
        const Outcome o = downloads_.get(at, offer, kind, tell, [stop] { return stop->load(); });
        QMetaObject::invokeMethod(this, [this, row, o, at] { if (at == folder()) finished(row, o); else next(); });
    });
    touch(now_);
}
QString MapsModel::explain(const Outcome &o, const QString &server) {
    switch (o.trouble) {
        case Trouble::Stopped: return tr("Stopped; it goes on from there next time");
        case Trouble::Busy: return tr("Another program is updating it");
        case Trouble::Refused: return tr("%1 refuses this computer").arg(server);
        case Trouble::Missing: return tr("%1 does not have it").arg(server);
        case Trouble::Network: return tr("No connection to %1").arg(server);
        case Trouble::Disk: return tr("It could not be written to the disk");
        case Trouble::Space: return tr("Not enough room: %1 needed, %2 free").arg(sizeText(o.needed), sizeText(o.free));
        case Trouble::Changed: return tr("The file on the server was just replaced; please try again");
        case Trouble::NoMap: return tr("Get its map first");
        case Trouble::Damaged: return tr("The download was damaged and was removed");
        default: return {};
    }
}
static QString serverOf(const om_offer &o, om_kind kind) {
    const QString host = Downloads::home(o, kind).host();
    return host.endsWith("geofabrik.de") ? "Geofabrik" : host.endsWith("mapterhorn.com") ? "Mapterhorn" : "GitHub";
}
void MapsModel::finished(int row, const Outcome &o) {
    Row &r = rows_[size_t(row)];
    const QString server = serverOf(r.offer, r.kind);
    r.trouble = explain(o, server);
    r.begun = readBegun(folder(), r.offer.id, r.kind);
    if (o.trouble == Trouble::None) {
        ++done_;
        r.newer.reset();
        r.same = true;
        if (!o.same) {
            static const char *const parts[OM_KINDS] = {"", "/extras", "/terrain", "/overlays"};
            const QString id = QString(r.offer.id) + parts[r.kind];
            if (r.here && !old_.contains(id)) { old_ << id; emit oldChanged(); }
            r.here = readInstalled(folder(), r.offer.id, r.kind);
            if (r.kind == OM_KIND_MAP) emit dataChanged(index(0, 0), index(rowCount() - 1, Columns - 1));      // what goes with it can be had now
            emit installed(r.offer);
        }
    } else if (o.trouble != Trouble::Stopped) ++failed_;
    // What failed for this one fails for the others too.
    if (o.trouble == Trouble::Refused || o.trouble == Trouble::Stopped || o.trouble == Trouble::Disk) {
        std::deque<int> stay;
        for (int other : waiting_) {
            if (o.trouble == Trouble::Refused && serverOf(rows_[size_t(other)].offer, rows_[size_t(other)].kind) != server) { stay.push_back(other); continue; }
            rows_[size_t(other)].waiting = false;
            touch(other);
        }
        waiting_ = stay;
    }
    const QString name = nameOf(row);
    next();
    touch(row);
    if (now_ < 0) {
        const QString good = (done_ == 1 ? tr("%1 is up to date.") : tr("%1 are up to date.")).arg(filesText(done_));
        said_ = o.trouble != Trouble::None && failed_ <= 1 ? name + ": " + rows_[size_t(row)].trouble + "." : failed_ ? tr("%1 could not be downloaded. The list says why.").arg(filesText(failed_)) : done_ == 1 ? tr("%1 is ready.").arg(name) : good;
        if (done_ && (failed_ || o.trouble != Trouble::None)) said_ += " " + good;
    }
    emit changed();
}

void MapsModel::check() {
    if (busy() || !ready_) return;
    std::vector<Wanted> asked;
    auto rows = std::make_shared<std::vector<int>>();
    for (size_t i = 0; i < rows_.size(); ++i) if (rows_[i].here) { asked.push_back(wanted(int(i))); rows->push_back(int(i)); }
    if (asked.empty()) return;
    checking_ = true;
    checked_ = 0;
    permille_ = 0;
    stop_ = std::make_shared<std::atomic<bool>>(false);
    auto refused = std::make_shared<std::map<QString, int>>();
    auto broken = std::make_shared<int>(0);
    pool_.start([=, this, stop = stop_, at = folder()] {
        downloads_.look(asked, [&](size_t i, const Outcome &o) {
            QMetaObject::invokeMethod(this, [=, this, all = int(asked.size())] {
                if (at != folder()) return;
                const int row = (*rows)[i];
                Row &r = rows_[size_t(row)];
                r.newer.reset();
                r.same = false;
                r.trouble.clear();
                if (o.trouble == Trouble::Refused) { ++(*refused)[serverOf(r.offer, r.kind)]; r.trouble = explain(o, serverOf(r.offer, r.kind)); }
                else if (o.trouble != Trouble::None) { ++*broken; r.trouble = explain(o, serverOf(r.offer, r.kind)); }
                else if (r.here && !o.same) r.newer = o.remote;
                else r.same = true;
                permille_ = ++checked_ * 1000 / all;
                touch(row);
                emit changed();
            });
        }, [stop] { return stop->load(); });
        QMetaObject::invokeMethod(this, [=, this] {
            checking_ = false;
            permille_ = -1;
            if (at != folder()) { emit changed(); return; }
            qint64 bytes = 0;
            for (int i = 0; i < rowCount(); ++i) if (rows_[size_t(i)].newer) bytes += this->bytes(i);
            QStringList parts;
            int unknown = *broken;
            for (const auto &[server, count] : *refused) unknown += count;
            QStringList kinds;
            for (int kind = 0; kind < OM_KINDS; ++kind) if (const int n = newer(om_kind(kind))) kinds << title(om_kind(kind)) + ' ' + QString::number(n);
            if (!kinds.isEmpty()) parts << tr("Newer versions: %1 (%2).").arg(kinds.join(", "), sizeText(bytes));
            else if (stop->load()) parts << tr("Stopped.");
            else if (!unknown) parts << tr("Everything is up to date.");
            for (const auto &[server, count] : *refused) parts << tr("%1 refuses to answer this computer, so %2 could not be checked. Please try again another day.").arg(server, filesText(count));
            if (*broken) parts << (tr("%1 could not be checked.").arg(filesText(*broken)));
            say(parts.join(' '));
        });
    });
    emit changed();
}
void MapsModel::stop() {
    for (int row : waiting_) { rows_[size_t(row)].waiting = false; touch(row); }
    waiting_.clear();
    if (stop_) *stop_ = true;
    emit changed();
}
static int tidied(const QByteArray &folder, const QString &old) {
    const QString part = old.section('/', 1);
    return om_tidy_region(folder.constData(), old.section('/', 0, 0).toUtf8().constData(), part == "extras" ? OM_KIND_PLACES : part == "terrain" ? OM_KIND_TERRAIN : part == "overlays" ? OM_KIND_LANDS : OM_KIND_MAP);
}
void MapsModel::tidy() {
    if (old_.isEmpty() || !reachable()) return;
    quick_.start([this, all = old_, at = folder().toUtf8()] {
        QStringList gone;
        for (const QString &id : all) if (!tidied(at, id)) gone << id;
        QMetaObject::invokeMethod(this, [this, gone] {
            for (const QString &id : gone) old_.removeAll(id);
            if (!gone.isEmpty()) emit oldChanged();
        });
    });
}

QString MapsModel::doing() const {
    if (checking_) return tr("Asking for newer versions…");
    if (now_ < 0) return said_;
    const QString name = nameOf(now_);
    QString text = step_ == Downloads::Asking ? tr("%1: asking the server…").arg(name) : step_ == Downloads::Loading ? tr("%1: %2 of %3").arg(name, sizeText(got_), sizeText(all_)) :
        step_ == Downloads::Checking ? tr("%1: checking the download…").arg(name) : tr("%1: preparing the search…").arg(name);
    if (!waiting_.empty()) text += waiting_.size() == 1 ? tr("  ·  1 more waiting") : tr("  ·  %1 more waiting").arg(waiting_.size());
    return text;
}
QVariant MapsModel::headerData(int section, Qt::Orientation orientation, int role) const {
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole) return {};
    return section == Name ? tr("Region") : section == Here ? tr("On this computer") : section == Size ? tr("Size") : tr("State");
}
QVariant MapsModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() >= rowCount()) return {};
    const Row &r = rows_[size_t(index.row())];
    if (role == IsHereRole) return r.here.has_value();
    if (role == IsNewerRole) return r.newer.has_value();
    if (role == KindRole) return r.kind;
    if (role == Qt::TextAlignmentRole && index.column() == Size) return int(Qt::AlignRight | Qt::AlignVCenter);
    if (role == Qt::ToolTipRole && index.column() == State) return data(index, Qt::DisplayRole);
    if (role == SortRole && index.column() == Size) return bytes(index.row());
    if (role == SortRole && index.column() == Here) return r.here ? r.here->source.date() : QDate(1, 1, 1);
    if (role != Qt::DisplayRole && role != SortRole) return {};
    switch (index.column()) {
        case Name: return r.name;
        case Here: return !ready_ ? QString() : !r.here ? tr("No") : r.here->source.date().isValid() ? tr("Yes, of %1").arg(dateText(r.here->source.date())) : tr("Yes");
        case Size: return sizeText(bytes(index.row()));
        case State:
            if (index.row() == now_) return step_ == Downloads::Loading && permille_ >= 0 ? tr("Downloading, %1 %").arg(permille_ / 10) : step_ == Downloads::Asking || step_ == Downloads::Loading ? tr("Downloading") : tr("Almost ready");
            if (r.waiting) return tr("Waiting");
            if (!r.trouble.isEmpty()) return r.trouble;
            if (r.newer) return r.newer->date().isValid() ? tr("Newer version of %1").arg(dateText(r.newer->date())) : tr("Newer version");
            if (r.kind != OM_KIND_MAP && !rows_[size_t(r.map)].here) return ready_ ? tr("Get its map first") : QString();
            if (r.begun.here) return !r.begun.all ? tr("%1 downloaded so far").arg(sizeText(r.begun.here)) : tr("%1 of %2 downloaded so far").arg(sizeText(r.begun.here), sizeText(r.begun.all));
            return r.same ? tr("Up to date") : QString();
    }
    return {};
}
