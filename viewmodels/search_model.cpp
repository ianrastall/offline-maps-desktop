#include "search_model.hpp"
#include "map_model.hpp"
#include <QLocale>
#include <QRegularExpression>
#include <cmath>

namespace {
constexpr int most = 50;
constexpr double wideBelow = 6;                          // the zoom from which on near is better than big
bool isStopped(void *flag) { return static_cast<std::atomic<bool> *>(flag)->load(std::memory_order_relaxed); }

QString sentence(QString s) {
    s.replace('_', ' ');
    if (!s.isEmpty()) s[0] = s[0].toUpper();
    return s;
}
QString described(const om_hit &h) {
    const QString c = QString::fromUtf8(h.category);
    if (h.kind == OM_FIND_STREET) return SearchModel::tr("Street");
    if (h.kind == OM_FIND_ADDRESS) return SearchModel::tr("Address");
    if (c == "state_capital") return SearchModel::tr("State or provincial capital");
    if (c == "fuel") return SearchModel::tr("Fuel station");
    if (c == "camp_site") return SearchModel::tr("Campground");
    if (c.isEmpty()) return h.kind == OM_FIND_TRANSIT ? SearchModel::tr("Station or stop") : h.kind == OM_FIND_WATER ? SearchModel::tr("Water") : SearchModel::tr("Place");
    return sentence(c);
}
double zoomFor(const om_hit &h) {
    const QByteArrayView c(h.category);
    switch (h.kind) {
        case OM_FIND_PLACE: return c == "city" || c == "capital" || c == "state_capital" ? 11 : c == "town" ? 12 : c == "village" ? 13 : 14;
        case OM_FIND_ADDRESS: return 18;
        case OM_FIND_WATER: return 13;
        default: return 16;
    }
}
}

SearchModel::SearchModel(const QString &lists, bool miles, QObject *parent) : QObject(parent), lists_(lists.toUtf8()), miles_(miles) {
    searcher_.setMaxThreadCount(1);
    learner_.setMaxThreadCount(1);
    wait_.setSingleShot(true);
    wait_.setInterval(180);
    connect(&wait_, &QTimer::timeout, this, &SearchModel::search);
}
SearchModel::~SearchModel() {
    stop();
    if (stopLearning_) *stopLearning_ = true;
    searcher_.waitForDone();
    learner_.waitForDone();
}
void SearchModel::stop() {
    wait_.stop();
    if (stopSearch_) *stopSearch_ = true;
    stopSearch_.reset();
    searching_ = false;
}

void SearchModel::use(const std::shared_ptr<const om_map> &map, om_point at) {
    stop();
    if (stopLearning_) *stopLearning_ = true;
    finder_.reset();
    results_.clear();
    om_finder *f = nullptr;
    if (map && om_region_count(map.get()) && om_finder_open(map.get(), lists_.constData(), &f) == OM_OK) {
        finder_.reset(f, om_finder_close);
        Flag flag = stopLearning_ = std::make_shared<std::atomic<bool>>(false);
        learner_.start([this, flag, finder = finder_, at] {
            om_finder_learn(finder.get(), at, isStopped, flag.get());
            QMetaObject::invokeMethod(this, [this] { emit changed(); });
        });
    }
    if (!text_.isEmpty()) { fresh_ = false; search(); }
    emit changed();
}

void SearchModel::setText(const QString &text, om_point at, double zoom) {
    const QString tidy = text.simplified().left(75);     // at most four bytes for a letter
    near_ = at;
    zoom_ = zoom;
    if (tidy == text_) return;
    stop();
    text_ = tidy;
    fresh_ = false;
    trouble_ = false;
    om_point there;
    if (tidy.isEmpty()) { results_.clear(); fresh_ = true; }
    else if (readCoordinates(tidy, &there)) { results_ = {{MapModel::coordinates(there), tr("Coordinates"), there, 16}}; fresh_ = true; }
    else { searching_ = true; wait_.start(); }
    emit changed();
}

void SearchModel::search() {
    if (!finder_) { searching_ = false; fresh_ = true; results_.clear(); emit changed(); return; }
    searching_ = true;
    Flag flag = stopSearch_ = std::make_shared<std::atomic<bool>>(false);
    searcher_.start([this, flag, finder = finder_, text = text_.toUtf8(), at = near_, wide = zoom_ < wideBelow] {
        if (*flag) return;
        struct With { SearchModel *model; Flag flag; } with{this, flag};
        const auto tell = [](void *p, const om_hit *hits, int32_t count, bool done) {
            const With &w = *static_cast<With *>(p);
            std::vector<Spot> found;
            for (int i = 0; i < count; ++i) found.push_back(spot(hits[i], w.model->miles_));
            QMetaObject::invokeMethod(w.model, [model = w.model, flag = w.flag, found = std::move(found), done]() mutable {
                if (*flag) return;
                if (found.empty() && !done) return;
                model->results_ = std::move(found);
                model->fresh_ = true;
                if (done) model->searching_ = false;
                emit model->changed();
            });
        };
        const om_status s = om_search(finder.get(), text.constData(), at, wide, most, tell, &with, isStopped, flag.get());
        QMetaObject::invokeMethod(this, [this, flag, s] {
            if (*flag) return;
            trouble_ = s != OM_OK && s != OM_STOPPED;
            if (searching_) results_.clear();            // it never got to the end
            searching_ = false;
            fresh_ = true;
            emit changed();
        });
    });
}

QString SearchModel::note() const {
    if (text_.isEmpty()) return {};
    if (searching_) {
        int32_t ready = 0, all = 0;
        om_finder_progress(finder_.get(), &ready, &all);
        return ready < all ? tr("Searching… Faster once all towns are listed (%1 of %2 maps)").arg(ready).arg(all) : tr("Searching…");
    }
    if (trouble_) return tr("Some of the maps could not be searched");
    if (results_.empty()) return finder_ ? tr("Nothing found") : tr("There are no maps to search");
    return {};
}

Spot SearchModel::spot(const om_hit &h, bool miles) {
    Spot s;
    s.title = QString::fromUtf8(h.name);
    const QString number = QString::fromUtf8(h.reference), place = QString::fromUtf8(h.within), detail = QString::fromUtf8(h.detail);
    if (!number.isEmpty() && !s.title.contains(number.section('\n', 0, 0), Qt::CaseInsensitive)) s.title += " (" + QString(number).replace('\n', '/') + ")";
    QStringList parts{described(h)};
    if (!place.isEmpty()) parts << (h.kind == OM_FIND_PLACE || h.kind == OM_FIND_ADDRESS ? place : tr("near %1").arg(place));
    const double far = miles ? h.kilometers * .621371 : h.kilometers;
    parts << QLocale().toString(far, 'f', far < 10 ? 1 : 0) + (miles ? " mi" : " km");
    if (!detail.isEmpty()) parts << QString(detail).replace('\n', ' ');
    s.caption = parts.join(QStringLiteral(" · "));
    s.at = h.at;
    s.zoom = zoomFor(h);
    return s;
}

// "42.5075, 1.5218", and as they are copied from the map: "42.50750° N  1.52180° E"
bool SearchModel::readCoordinates(const QString &text, om_point *degrees) {
    static const QRegularExpression plain(QStringLiteral(R"(^([+-]?\d{1,2}(?:\.\d+)?)\s*(?:,\s*|\s)([+-]?\d{1,3}(?:\.\d+)?)$)")),
        marked(QStringLiteral(R"(^(\d{1,2}(?:\.\d+)?)\s*°?\s*([NS])\s*,?\s*(\d{1,3}(?:\.\d+)?)\s*°?\s*([EW])$)"), QRegularExpression::CaseInsensitiveOption);
    double lat, lon;
    if (const auto m = marked.match(text.simplified()); m.hasMatch()) {
        lat = m.captured(1).toDouble() * (m.captured(2).toUpper() == "S" ? -1 : 1);
        lon = m.captured(3).toDouble() * (m.captured(4).toUpper() == "W" ? -1 : 1);
    } else if (const auto p = plain.match(text.simplified()); p.hasMatch() && (text.contains(',') || (p.captured(1).contains('.') && p.captured(2).contains('.')))) {
        lat = p.captured(1).toDouble();
        lon = p.captured(2).toDouble();
    } else return false;
    if (std::abs(lat) > 85.05 || std::abs(lon) > 180) return false;      // beyond, there is no map
    *degrees = {lon, lat};
    return true;
}
