#pragma once
#include "map_model.hpp"
#include "places_model.hpp"
#include <QWidget>

// Shows the map, and passes the mouse and the keyboard on to the model.
class MapView final : public QWidget {
    Q_OBJECT
public:
    MapView(MapModel &model, PlacesModel &places, QWidget *parent = nullptr);
signals:
    void pointed(const QString &where);                  // empty: the pointer left
    void saving(om_point degrees);                       // wants to save this spot
protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void mouseDoubleClickEvent(QMouseEvent *) override;
    void wheelEvent(QWheelEvent *) override;
    void keyPressEvent(QKeyEvent *) override;
    void leaveEvent(QEvent *) override;
    void contextMenuEvent(QContextMenuEvent *) override;
private:
    void paintPlaces(QPainter &p);
    qint64 savedAt(QPointF at) const;                    // the star there, or 0
    const MapModel::Name *symbolAt(QPointF at) const;    // or none
    MapModel &model_;
    PlacesModel &places_;
    std::vector<Spot> stars_;
    bool held_ = false, moved_ = false;
    QPointF last_, pressed_;
};
