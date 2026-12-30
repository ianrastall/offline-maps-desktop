#pragma once
#include "offline_maps.h"
#include <QObject>
#include <QString>
#include <QThreadPool>
#include <QTimer>
#include <atomic>
#include <memory>
#include <vector>

// Something that can be shown on the map: what a search found, a saved place, or a spot.
struct Spot {
    QString title, caption;
    om_point at{};                                       // in degrees
    double zoom = 16;                                    // to look at it
    qint64 saved = 0;                                    // the id of a saved place
    bool operator==(const Spot &o) const { return title == o.title && caption == o.caption && saved == o.saved && at.x == o.at.x && at.y == o.at.y; }
};

// Searches while something is typed. What is found first is shown at once, and better finds take their place.
class SearchModel final : public QObject {
    Q_OBJECT
public:
    SearchModel(const QString &lists, bool miles, QObject *parent = nullptr);        // a folder for lists of towns
    ~SearchModel() override;

    void use(const std::shared_ptr<const om_map> &map, om_point near_degrees);       // or none
    void setText(const QString &text, om_point near_degrees, double zoom);
    const QString &text() const { return text_; }
    const std::vector<Spot> &results() const { return results_; }
    bool searching() const { return searching_; }
    bool fresh() const { return fresh_; }                // the results are for the text
    QString note() const;                                // what to say beneath the results; may be empty

    static bool readCoordinates(const QString &text, om_point *degrees);
    static Spot spot(const om_hit &hit, bool miles);
signals:
    void changed();
private:
    using Flag = std::shared_ptr<std::atomic<bool>>;
    void search();
    void stop();
    const QByteArray lists_;
    const bool miles_;
    std::shared_ptr<om_finder> finder_;
    QThreadPool searcher_, learner_;
    Flag stopSearch_, stopLearning_;
    QTimer wait_;
    QString text_;
    om_point near_{};
    double zoom_ = 0;
    std::vector<Spot> results_;
    bool searching_ = false, fresh_ = true, trouble_ = false;
};
