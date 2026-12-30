#pragma once
#include "offline_maps.h"
#include <QObject>
#include <QPointF>
#include <QRectF>
#include <QSizeF>
#include <QString>
#include <QThreadPool>
#include <QTimer>
#include <QVariantAnimation>
#include <atomic>
#include <map>
#include <memory>
#include <vector>

// How names look is up to the shell. It is asked from another thread, but never from two at once.
class Lettering {
public:
    virtual ~Lettering() = default;
    virtual void measure(const om_label &label, float &width, float &height) = 0;
    virtual std::shared_ptr<const void> dress(const om_label &label, qreal ratio) = 0;
};

// The view of the map: where it is, what is drawn of it, and which names are on it.
// Squares and names are made in the background; until they are there, the ones before stay.
class MapModel final : public QObject {
    Q_OBJECT
public:
    struct Picture { int z, x, y, size, step; std::vector<uint32_t> pixels; };       // step: of the zoom
    struct Shown { std::shared_ptr<const Picture> picture; QRectF at; bool exact; };  // where, in pixels of the screen
    struct Name { om_label label; QString text; std::shared_ptr<const void> look; };

    explicit MapModel(Lettering &lettering, QObject *parent = nullptr);
    ~MapModel() override;

    void open(const QString &overview, const QString &folder);
    void reopen(const om_offer &changed);                        // this map was replaced or added; what is seen stays if it lies elsewhere
    bool ready() const { return map_ != nullptr; }
    bool failed() const { return failed_; }
    int regions() const { return map_ ? om_region_count(map_.get()) : 0; }
    QString folder() const { return folder_; }
    std::shared_ptr<const om_map> map() const { return map_; }

    void resize(QSizeF size, qreal ratio);
    QSizeF size() const { return size_; }
    qreal ratio() const { return ratio_; }
    om_point center() const { return center_; }                  // in degrees
    double zoom() const { return zoom_; }
    double leastZoom() const;
    static constexpr double mostZoom = 19;

    void show(om_point degrees, double zoom);                    // at once
    void pan(QPointF by);                                        // the map follows the pointer
    void magnify(double by, QPointF around);                     // smoothly
    void world();
    void setLayers(uint32_t show);                               // OM_SHOW_…, and OM_FEET
    uint32_t layers() const { return show_; }
    static constexpr int textSizes[] = {80, 100, 125, 150, 175, 200};
    void setTextSize(int percent);                               // of names; becomes the closest of these
    int textSize() const { return text_; }
    uint32_t available() const;                                  // what is installed where the view is
    QString credits(QString *full) const;                        // for what is laid on the map in this view
    bool moving() const { return zooming_.state() == QAbstractAnimation::Running; }

    QPointF toScreen(om_point world) const;                      // in the Mercator square
    om_point toDegrees(QPointF screen) const;
    std::vector<Shown> pictures() const;                         // to be drawn in this order
    const std::vector<Name> &names() const { return names_; }
    bool complete() const { return ready() && jobs_.empty() && !naming_ && !nameTimer_.isActive() && !moving(); }

    struct Bar { double width; QString text; };
    Bar scaleBar(double most, bool miles) const;                 // how long a round distance is
    static QString coordinates(om_point degrees);
signals:
    void opened(bool ok);
    void changed();
private:
    struct Key { int z, x, y, size, step; uint32_t show; auto operator<=>(const Key &) const = default; };
    struct Kept { std::shared_ptr<const Picture> picture; quint64 turn; };
    using Flag = std::shared_ptr<std::atomic<bool>>;
    void load();
    void place(om_point world, double zoom);
    void refresh();
    void name();
    static double settled(double zoom, qreal ratio, int *z, int *size);
    std::vector<std::pair<Key, QPointF>> wanted() const;         // and where its corner is
    om_view view(double around) const;
    double across() const { return 512 * std::pow(2, zoom_); }

    Lettering &lettering_;
    std::shared_ptr<om_map> map_;
    QString folder_;
    bool failed_ = false;
    int opening_ = 0;
    QByteArray overview_;
    bool reopening_ = false;
    bool keep_ = false;                                          // the pictures, while opening again
    QThreadPool pool_, namers_;
    QSizeF size_{800, 600};
    qreal ratio_ = 1;
    om_point at_{.5, .5}, center_{};
    double zoom_ = 1, goal_ = 1;
    uint32_t show_ = 0;
    int text_ = 100;
    QPointF around_;
    om_point held_{};                                            // what stays under the pointer while zooming
    QVariantAnimation zooming_;
    std::map<Key, Kept> kept_;
    std::map<Key, Flag> jobs_;
    quint64 turn_ = 0;
    std::vector<Name> names_;
    QTimer nameTimer_;
    Flag naming_;
    struct { om_point at; double zoom = -1; QSizeF size; qreal ratio = 0; uint32_t show = 0; int text = 0; } named_;
};
