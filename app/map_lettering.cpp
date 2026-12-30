#include "map_lettering.hpp"
#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>
#include <cmath>

// A disc with a picture in it, 32 across
void drawSymbol(QPainter &p, om_symbol symbol, const QRectF &at) {
    static const QRgb fills[OM_SYMBOL_COUNT] = {0xfffbbf24, 0xff15803d, 0xff92400e, 0xff0369a1, 0xff166534, 0xff475569};
    const QColor fill = QColor::fromRgb(fills[symbol]), ink(symbol == OM_SYMBOL_FUEL ? Qt::black : Qt::white);
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(at.topLeft());
    p.scale(at.width() / 32, at.height() / 32);
    p.setPen(QPen(Qt::white, 2));
    p.setBrush(fill);
    p.drawEllipse(QPointF(16, 16), 14.5, 14.5);
    p.setPen(Qt::NoPen);
    p.setBrush(ink);
    const QPen thick(ink, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    QPainterPath path;
    switch (symbol) {
        case OM_SYMBOL_FUEL:
            p.drawRoundedRect(QRectF(9.5, 8, 9, 16), 1.2, 1.2);
            p.fillRect(QRectF(11.3, 10, 5.4, 4.4), fill);
            path.moveTo(19, 16); path.lineTo(21, 16); path.lineTo(21, 20.5); path.cubicTo(21, 23, 24, 23, 24, 20.5); path.lineTo(24, 13); path.lineTo(21.5, 10);
            p.strokePath(path, QPen(ink, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            break;
        case OM_SYMBOL_CHARGING: {
            const QPointF bolt[] = {{18, 6}, {9, 18}, {15, 18}, {13, 26}, {23, 13}, {17, 13}, {19, 6}};
            p.drawPolygon(bolt, 7);
            break;
        }
        case OM_SYMBOL_SHELTER:
            path.moveTo(8, 17); path.lineTo(16, 9); path.lineTo(24, 17);
            path.moveTo(11, 15); path.lineTo(11, 23); path.lineTo(21, 23); path.lineTo(21, 15);
            p.strokePath(path, thick);
            break;
        case OM_SYMBOL_WATER:
            path.moveTo(16, 7); path.cubicTo(16, 7, 9, 15, 9, 19); path.cubicTo(9, 23, 12, 25, 16, 25); path.cubicTo(20, 25, 23, 23, 23, 19); path.cubicTo(23, 15, 16, 7, 16, 7);
            p.drawPath(path);
            break;
        case OM_SYMBOL_CAMP: {
            const QPointF tent[] = {{16, 8}, {25, 24}, {7, 24}}, door[] = {{16, 15}, {19, 24}, {13, 24}};
            p.drawPolygon(tent, 3);
            p.setBrush(fill);
            p.drawPolygon(door, 3);
            break;
        }
        default: {
            QFont f(p.font());
            f.setPixelSize(12);
            f.setBold(true);
            p.setFont(f);
            p.setPen(ink);
            p.drawText(QRectF(0, 0, 32, 32), Qt::AlignCenter, QStringLiteral("WC"));
        }
    }
    p.restore();
}

// Long names of places take several lines; along a street there is only one.
MapLettering::Lines MapLettering::lines(const om_label &l) const {
    Lines out;
    out.font = font_;
    out.font.setPointSizeF(l.size * .75);
    if (l.kind == OM_LABEL_SHIELD) out.font.setWeight(QFont::DemiBold);
    if (l.kind == OM_LABEL_REGION) out.font.setLetterSpacing(QFont::AbsoluteSpacing, l.size * .1);
    QString text = QString::fromUtf8(l.text).simplified();
    if (l.upper) text = text.toUpper();
    const QFontMetricsF m(out.font);
    const bool wraps = l.kind != OM_LABEL_SHIELD && l.kind != OM_LABEL_STREET && l.kind != OM_LABEL_HEIGHT && l.kind != OM_LABEL_NUMBER && l.angle == 0;
    const qreal most = l.size * 10, all = m.horizontalAdvance(text);
    if (wraps && all > most) {
        const qreal goal = all / std::ceil(all / most) * 1.1;          // lines of about the same length
        QString line;
        for (const QString &word : text.split(' ')) {
            const QString longer = line.isEmpty() ? word : line + ' ' + word;
            if (!line.isEmpty() && m.horizontalAdvance(longer) > goal) { out.text.append(line); line = word; }
            else line = longer;
        }
        out.text.append(line);
    } else out.text.append(text);
    for (const QString &line : out.text) { out.widths.append(m.horizontalAdvance(line)); out.width = std::max(out.width, out.widths.last()); }
    out.line = m.height() * .92;
    out.ascent = m.ascent();
    out.height = m.height() + out.line * qreal(out.text.size() - 1);
    if (l.kind == OM_LABEL_SHIELD) { out.width = std::max(out.width + 9, out.height + 4); out.height += 3; }
    return out;
}

void MapLettering::measure(const om_label &l, float &width, float &height) {
    const QString key = QStringLiteral("%1 %2 %3").arg(int(l.kind)).arg(std::lround(l.size * 16)).arg(QString::fromUtf8(l.text));
    if (sizes_.size() > 20000) sizes_.clear();
    auto s = sizes_.constFind(key);
    if (s == sizes_.constEnd()) { const Lines n = lines(l); s = sizes_.insert(key, QSizeF(n.width, n.height)); }
    width = float(s->width());
    height = float(s->height());
}

std::shared_ptr<const void> MapLettering::dress(const om_label &l, qreal ratio) {
    if (l.kind == OM_LABEL_SYMBOL) {
        auto look = std::make_shared<NameLook>();
        look->corner = {-l.size / 2.0 - 1, -l.size / 2.0 - 1};
        look->picture = QImage((QSizeF(l.size + 2, l.size + 2) * ratio).toSize() + QSize(1, 1), QImage::Format_ARGB32_Premultiplied);
        look->picture.fill(Qt::transparent);
        QPainter p(&look->picture);
        p.setFont(font_);
        p.scale(ratio, ratio);
        drawSymbol(p, l.symbol, QRectF(1, 1, l.size, l.size));
        return look;
    }
    const Lines n = lines(l);
    const QRectF box(-n.width / 2, -n.height / 2, n.width, n.height);
    QTransform turn;
    turn.rotate(l.angle);
    const QRectF room = turn.mapRect(box.adjusted(-3, -3, 3, 3));
    auto look = std::make_shared<NameLook>();
    look->corner = room.topLeft();
    look->picture = QImage((room.size() * ratio).toSize() + QSize(2, 2), QImage::Format_ARGB32_Premultiplied);
    look->picture.fill(Qt::transparent);
    QPainter p(&look->picture);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(ratio, ratio);
    p.translate(-room.topLeft());
    p.setTransform(turn, true);
    p.setOpacity(l.opacity);
    if (l.kind == OM_LABEL_SHIELD) {
        // The signs along the road: interstate, U.S., state, Mexican federal, any other
        static const struct { QRgb fill, border, cap; int radius; } signs[] = {{0xffeeeeee, 0xff777777, 0, 3}, {0xff1d4f9c, 0xffffffff, 0xffc8102e, 6},
            {0xffffffff, 0xff111111, 0, 6}, {0xffffffff, 0xff111111, 0, 1}, {0xffffffff, 0xff111111, 0xff111111, 3}};
        const auto &s = signs[l.shield];
        QPainterPath shape;
        shape.addRoundedRect(box, s.radius, s.radius);
        p.fillPath(shape, QColor::fromRgb(s.fill));
        if (s.cap) { p.save(); p.setClipPath(shape); p.fillRect(QRectF(box.topLeft(), QSizeF(box.width(), 3.5)), QColor::fromRgb(s.cap)); p.restore(); }
        p.setPen(QPen(QColor::fromRgb(s.border), 1.2));
        p.drawPath(shape);
    }
    QPainterPath path;
    for (qsizetype i = 0; i < n.text.size(); ++i) {
        const qreal down = l.kind == OM_LABEL_SHIELD ? 1.5 : 0;
        path.addText(QPointF(-n.widths[i] / 2, box.top() + down + n.ascent + n.line * qreal(i)), n.font, n.text[i]);
    }
    if (l.kind != OM_LABEL_SHIELD) p.strokePath(path, QPen(QColor(0, 0, 0, 205), l.kind == OM_LABEL_NUMBER || l.kind == OM_LABEL_HEIGHT ? 2 : 3.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.fillPath(path, QColor::fromRgb(l.color));
    return look;
}
