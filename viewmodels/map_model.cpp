#include "map_model.hpp"
#include <algorithm>
#include <cmath>
#include <set>

namespace {
constexpr double margin = 160;                          // names are placed this far beyond the view
constexpr size_t mostPixels = 80'000'000;               // kept, 320 MB
bool isStopped(void *flag) { return static_cast<std::atomic<bool> *>(flag)->load(std::memory_order_relaxed); }
}

MapModel::MapModel(Lettering &lettering, QObject *parent) : QObject(parent), lettering_(lettering) {
    pool_.setMaxThreadCount(std::clamp(QThread::idealThreadCount() - 2, 2, 12));
    pool_.setThreadPriority(QThread::LowPriority);
    namers_.setMaxThreadCount(1);
    nameTimer_.setSingleShot(true);
    nameTimer_.setInterval(60);
    connect(&nameTimer_, &QTimer::timeout, this, &MapModel::name);
    zooming_.setDuration(160);
    zooming_.setEasingCurve(QEasingCurve::OutCubic);
    connect(&zooming_, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        const double zoom = v.toDouble(), a = 512 * std::pow(2, zoom);
        const QPointF off = around_ - QPointF(size_.width(), size_.height()) / 2;
        place({held_.x - off.x() / a, held_.y - off.y() / a}, zoom);
        emit changed();
    });
    connect(&zooming_, &QVariantAnimation::finished, this, &MapModel::refresh);
}
MapModel::~MapModel() {
    for (auto &[key, flag] : jobs_) *flag = true;
    if (naming_) *naming_ = true;
    pool_.waitForDone();
    namers_.waitForDone();
}

void MapModel::open(const QString &overview, const QString &folder) {
    folder_ = folder;
    overview_ = overview.toUtf8();
    keep_ = false;
    load();
}
void MapModel::reopen(const om_offer &o) {
    const om_point a = om_from_degrees(o.west, o.north), b = om_from_degrees(o.east, o.south);
    const double w = (size_.width() / 2 + margin) / across(), h = (size_.height() / 2 + margin) / across();
    bool seen = false;
    for (int turn = -1; turn <= 1; ++turn) seen |= a.x + turn < at_.x + w && b.x + turn > at_.x - w && a.y < at_.y + h && b.y > at_.y - h;
    keep_ = !seen && ready() && (keep_ || !reopening_);
    reopening_ = true;
    load();
}
void MapModel::load() {
    const int turn = ++opening_;
    // Not on the threads that draw: a slow disk would hold them up.
    namers_.start([this, turn, a = overview_, b = folder_.toUtf8()] {
        om_map *m = nullptr;
        const om_status s = om_open(a.constData(), b.constData(), &m);
        std::shared_ptr<om_map> map(m, om_close);
        QMetaObject::invokeMethod(this, [this, turn, map, s] {
            if (turn != opening_) return;
            reopening_ = false;
            if (!keep_ || s != OM_OK) {
                for (auto &[key, flag] : jobs_) *flag = true;
                jobs_.clear();
                kept_.clear();
                names_.clear();
                named_.zoom = -1;
                if (naming_) { *naming_ = true; naming_.reset(); }
            }
            map_ = s == OM_OK ? map : nullptr;
            failed_ = s != OM_OK;
            refresh();
            emit opened(s == OM_OK);
            emit changed();
        });
    });
}

// The zoom at which the squares are a whole number of pixels
double MapModel::settled(double zoom, qreal ratio, int *z, int *size) {
    *z = int(std::floor(zoom + 1e-9));
    *size = int(std::lround(512 * ratio * std::pow(2, zoom - *z)));
    const double exact = *z + std::log2(*size / (512 * ratio));
    if (*size >= std::lround(1024 * ratio)) { ++*z; *size = int(std::lround(512 * ratio)); }
    return exact;
}
double MapModel::leastZoom() const { return std::max(0.0, std::log2((size_.height() + 2) / 512)); }

void MapModel::resize(QSizeF size, qreal ratio) {
    if ((size == size_ && ratio == ratio_) || size.isEmpty()) return;
    size_ = size;
    ratio_ = ratio;
    show(center_, zoom_);
}
// Neither beyond the poles nor out of reach
void MapModel::place(om_point world, double zoom) {
    zoom_ = std::clamp(zoom, leastZoom(), mostZoom);
    const double half = std::min(.5, size_.height() / 2 / across());
    at_ = {world.x - std::floor(world.x), std::clamp(world.y, half, 1 - half)};
    center_ = om_to_degrees(at_);
}
void MapModel::show(om_point degrees, double zoom) {
    zooming_.stop();
    int z, size;
    place(om_from_degrees(degrees.x, degrees.y), settled(std::clamp(zoom, leastZoom(), mostZoom), ratio_, &z, &size));
    goal_ = zoom_;
    refresh();
    emit changed();
}
void MapModel::pan(QPointF by) {
    if (moving()) { zooming_.stop(); int z, size; place(at_, settled(goal_, ratio_, &z, &size)); goal_ = zoom_; }
    place({at_.x - by.x() / across(), at_.y - by.y() / across()}, zoom_);
    refresh();
    emit changed();
}
void MapModel::magnify(double by, QPointF around) {
    int z, size;
    const double to = settled(std::clamp((moving() ? goal_ : zoom_) + by, leastZoom(), mostZoom), ratio_, &z, &size);
    if (std::abs(to - zoom_) < 1e-6 && !moving()) return;
    zooming_.stop();
    const QPointF off = around - QPointF(size_.width(), size_.height()) / 2;
    around_ = around;
    held_ = {at_.x + off.x() / across(), at_.y + off.y() / across()};
    goal_ = to;
    zooming_.setStartValue(zoom_);
    zooming_.setEndValue(to);
    zooming_.start();
}
void MapModel::setLayers(uint32_t show) {
    if (show == show_) return;
    show_ = show;
    refresh();
    emit changed();
}
void MapModel::setTextSize(int percent) {
    const int size = *std::ranges::min_element(textSizes, {}, [=](int s) { return std::abs(s - percent); });
    if (size == text_) return;
    text_ = size;
    refresh();
    emit changed();
}
om_view MapModel::view(double around) const { return {at_, zoom_, float(size_.width() + 2 * around), float(size_.height() + 2 * around), show_, float(text_) / 100}; }
uint32_t MapModel::available() const { return om_available(map_.get(), view(0)); }
QString MapModel::credits(QString *full) const {
    char line[600] = "", all[8000] = "";
    om_credits(map_.get(), view(0), line, sizeof line, all, sizeof all);
    if (full) *full = QString::fromUtf8(all);
    return QString::fromUtf8(line);
}
void MapModel::world() { show({center_.x, 20}, leastZoom()); }

QPointF MapModel::toScreen(om_point w) const {
    return {(w.x - at_.x) * across() + size_.width() / 2, (w.y - at_.y) * across() + size_.height() / 2};
}
om_point MapModel::toDegrees(QPointF p) const {
    om_point w{at_.x + (p.x() - size_.width() / 2) / across(), at_.y + (p.y() - size_.height() / 2) / across()};
    w.x -= std::floor(w.x);
    return om_to_degrees(w);
}

std::vector<std::pair<MapModel::Key, QPointF>> MapModel::wanted() const {
    int z, size;
    const double zoom = settled(zoom_, ratio_, &z, &size);
    const int step = int(std::lround(zoom * 4096)), columns = 1 << z;
    const double w = size_.width() * ratio_, h = size_.height() * ratio_, whole = double(size) * columns;
    // Whole pixels, or everything would be a little blurred
    const double left = std::round(at_.x * whole - w / 2), top = std::round(at_.y * whole - h / 2);
    // Only what is painted: symbols and names are on top of the squares.
    const uint32_t show = show_ & (OM_SHOW_SHADING | OM_SHOW_CONTOURS | OM_SHOW_FLOOD | OM_SHOW_LANDS | OM_FEET);
    std::vector<std::pair<Key, QPointF>> all;
    for (int y = std::max(0, int(std::floor(top / size))); y < columns && y * double(size) < top + h; ++y)
        for (int x = int(std::floor(left / size)); x * double(size) < left + w; ++x)
            all.push_back({{z, ((x % columns) + columns) % columns, y, size, step, show}, {x * double(size) - left, y * double(size) - top}});
    const QPointF middle(w / 2 - size / 2.0, h / 2 - size / 2.0);
    std::stable_sort(all.begin(), all.end(), [&](auto &a, auto &b) { return QPointF(a.second - middle).manhattanLength() < QPointF(b.second - middle).manhattanLength(); });
    return all;
}

void MapModel::refresh() {
    if (!map_ || moving()) return;
    ++turn_;
    std::set<Key> needed;
    for (const auto &[key, at] : wanted()) {
        if (!needed.insert(key).second) continue;
        if (const auto k = kept_.find(key); k != kept_.end()) { k->second.turn = turn_; continue; }
        if (jobs_.contains(key)) continue;
        Flag flag = std::make_shared<std::atomic<bool>>(false);
        jobs_[key] = flag;
        pool_.start([this, key, flag, map = map_, ratio = ratio_] {
            if (*flag) return;
            auto p = std::make_shared<Picture>(Picture{key.z, key.x, key.y, key.size, key.step, std::vector<uint32_t>(size_t(key.size) * key.size)});
            const om_square q{key.z, key.x, key.y, key.size, float(key.step / 4096.0), float(ratio), key.show};
            const om_status s = om_draw(map.get(), q, p->pixels.data(), size_t(key.size), isStopped, flag.get());
            if (s == OM_STOPPED || *flag) return;
            QMetaObject::invokeMethod(this, [this, key, flag, p] {
                if (*flag) return;
                jobs_.erase(key);
                kept_[key] = {p, turn_};
                size_t pixels = 0;
                for (const auto &[k, v] : kept_) pixels += v.picture->pixels.size();
                while (pixels > mostPixels) {
                    const auto oldest = std::min_element(kept_.begin(), kept_.end(), [](auto &a, auto &b) { return a.second.turn < b.second.turn; });
                    if (oldest->second.turn == turn_) break;
                    pixels -= oldest->second.picture->pixels.size();
                    kept_.erase(oldest);
                }
                emit changed();
            });
        });
    }
    for (auto j = jobs_.begin(); j != jobs_.end();) {
        if (needed.contains(j->first)) { ++j; continue; }
        *j->second = true;
        j = jobs_.erase(j);
    }
    const QPointF off((at_.x - named_.at.x) * across(), (at_.y - named_.at.y) * across());
    if (named_.zoom != zoom_ || named_.size != size_ || named_.ratio != ratio_ || named_.show != show_ || named_.text != text_ || std::abs(off.x()) > margin / 2 || std::abs(off.y()) > margin / 2) {
        if (!nameTimer_.isActive()) nameTimer_.start();
    }
}

void MapModel::name() {
    if (!map_ || moving()) return;
    if (naming_) *naming_ = true;
    Flag flag = naming_ = std::make_shared<std::atomic<bool>>(false);
    named_ = {at_, zoom_, size_, ratio_, show_, text_};
    const om_view view = this->view(margin);
    namers_.start([this, flag, view, map = map_, ratio = ratio_] {
        om_labels *found = nullptr;
        auto measure = [](void *with, const om_label *l, float *w, float *h) { static_cast<Lettering *>(with)->measure(*l, *w, *h); };
        om_place_labels(map.get(), view, measure, &lettering_, isStopped, flag.get(), &found);
        const std::unique_ptr<om_labels, void (*)(om_labels *)> hold(found, om_labels_close);
        auto names = std::make_shared<std::vector<Name>>();
        names->reserve(size_t(om_label_count(found)));
        for (int i = 0; i < om_label_count(found) && !*flag; ++i) {
            const om_label &l = *om_label_at(found, i);
            names->push_back({l, QString::fromUtf8(l.text), lettering_.dress(l, ratio)});
            names->back().label.text = nullptr;
        }
        if (*flag) return;
        QMetaObject::invokeMethod(this, [this, flag, names] {
            if (*flag) return;
            names_ = std::move(*names);
            naming_.reset();
            emit changed();
        });
    });
}

std::vector<MapModel::Shown> MapModel::pictures() const {
    std::vector<Shown> now, before;
    const double w = size_.width() * ratio_, h = size_.height() * ratio_;
    std::set<Key> used;
    bool whole = !moving();
    if (whole) for (const auto &[key, at] : wanted()) {
        const auto k = kept_.find(key);
        used.insert(key);
        if (k == kept_.end()) { whole = false; continue; }
        now.push_back({k->second.picture, QRectF(at, QSizeF(key.size, key.size)), true});
    }
    if (whole) return now;
    // What was drawn for other views fills the gaps, the latest on top.
    std::vector<const Kept *> others;
    for (const auto &[key, k] : kept_) if (!used.contains(key)) others.push_back(&k);
    std::stable_sort(others.begin(), others.end(), [](auto *a, auto *b) { return a->turn < b->turn; });
    const double all = across() * ratio_;
    for (const Kept *k : others) {
        const Picture &p = *k->picture;
        const double side = all / (1 << p.z), y = p.y * side - at_.y * all + h / 2;
        if (y > h || y + side < 0) continue;
        for (int turn = -2; turn <= 2; ++turn) {
            const double x = (turn + double(p.x) / (1 << p.z) - at_.x) * all + w / 2;
            if (x < w && x + side > 0) before.push_back({k->picture, QRectF(x, y, side, side), false});
        }
    }
    before.insert(before.end(), now.begin(), now.end());
    return before;
}

MapModel::Bar MapModel::scaleBar(double most, bool miles) const {
    const double meters = 40075016.686 * std::cos(center_.y * 3.14159265358979 / 180) / across();       // in one unit of the screen
    const double unit = miles ? (meters * most >= 1609.344 ? 1609.344 : .3048) : (meters * most >= 1000 ? 1000 : 1);
    const double room = meters * most / unit, ten = std::pow(10, std::floor(std::log10(room)));
    const double round = room / ten >= 5 ? 5 * ten : room / ten >= 2 ? 2 * ten : ten;
    const char *name = miles ? (unit > 1 ? "mi" : "ft") : (unit > 1 ? "km" : "m");
    return {round * unit / meters, QStringLiteral("%1 %2").arg(QString::number(round, 'g', 6), QLatin1String(name))};
}
QString MapModel::coordinates(om_point p) {
    return QStringLiteral("%1° %2  %3° %4").arg(std::abs(p.y), 0, 'f', 5).arg(p.y < 0 ? 'S' : 'N').arg(std::abs(p.x), 0, 'f', 5).arg(p.x < 0 ? 'W' : 'E');
}
