#pragma once
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <cmath>

inline QPolygonF starShape(QPointF middle, qreal radius) {
    QPolygonF star;
    for (int i = 0; i < 10; ++i) {
        const double turn = i * 3.14159265358979 / 5, r = i % 2 ? radius * .45 : radius;
        star << middle + QPointF(std::sin(turn) * r, -std::cos(turn) * r);
    }
    return star;
}
inline void drawStar(QPainter &p, QPointF middle, qreal radius, const QColor &plain) {
    p.setPen(Qt::NoPen);
    p.setBrush(plain);
    p.drawPolygon(starShape(middle, radius));
}
// That of a saved place
inline void drawStar(QPainter &p, QPointF middle, qreal radius) {
    p.setPen(QPen(QColor(0, 0, 0, 220), radius * .22, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(QColor("#ffd257"));
    p.drawPolygon(starShape(middle, radius));
}
// Its point is at `tip`.
inline void drawPin(QPainter &p, QPointF tip) {
    QPainterPath drop(tip);
    drop.cubicTo(tip + QPointF(-3, -10), tip + QPointF(-11, -14), tip + QPointF(-11, -23));
    drop.arcTo(QRectF(tip.x() - 11, tip.y() - 34, 22, 22), 180, -180);
    drop.cubicTo(tip + QPointF(11, -14), tip + QPointF(3, -10), tip);
    p.setPen(QPen(QColor(0, 0, 0, 220), 1.6));
    p.setBrush(QColor("#ff6b5e"));
    p.drawPath(drop);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#401512"));
    p.drawEllipse(tip + QPointF(0, -23), 4, 4);
}
