#include "map_lettering.hpp"
#include "marks.hpp"
#include <QCoreApplication>
#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>
#include <cmath>

QString symbolName(om_symbol symbol) {
    static const char *const names[OM_SYMBOL_COUNT] = {QT_TRANSLATE_NOOP("Symbols", "Fuel"), QT_TRANSLATE_NOOP("Symbols", "Charging"), QT_TRANSLATE_NOOP("Symbols", "Shelter"),
        QT_TRANSLATE_NOOP("Symbols", "Drinking water"), QT_TRANSLATE_NOOP("Symbols", "Campground"), QT_TRANSLATE_NOOP("Symbols", "Toilets"),
        QT_TRANSLATE_NOOP("Symbols", "Restaurant"), QT_TRANSLATE_NOOP("Symbols", "Café"), QT_TRANSLATE_NOOP("Symbols", "Bar"), QT_TRANSLATE_NOOP("Symbols", "Groceries"),
        QT_TRANSLATE_NOOP("Symbols", "Other shop"), QT_TRANSLATE_NOOP("Symbols", "Sight or monument"), QT_TRANSLATE_NOOP("Symbols", "Viewpoint"),
        QT_TRANSLATE_NOOP("Symbols", "Theater or cinema"), QT_TRANSLATE_NOOP("Symbols", "Place of worship"), QT_TRANSLATE_NOOP("Symbols", "Church"),
        QT_TRANSLATE_NOOP("Symbols", "Mosque"), QT_TRANSLATE_NOOP("Symbols", "Synagogue"), QT_TRANSLATE_NOOP("Symbols", "Buddhist temple"),
        QT_TRANSLATE_NOOP("Symbols", "Hotel"), QT_TRANSLATE_NOOP("Symbols", "Hospital or doctor"), QT_TRANSLATE_NOOP("Symbols", "Pharmacy"), QT_TRANSLATE_NOOP("Symbols", "Bank or ATM"),
        QT_TRANSLATE_NOOP("Symbols", "Post office"), QT_TRANSLATE_NOOP("Symbols", "Police"), QT_TRANSLATE_NOOP("Symbols", "School or library")};
    return QCoreApplication::translate("Symbols", names[symbol]);
}

// A disc with a picture in it, 32 across
void drawSymbol(QPainter &p, om_symbol symbol, const QRectF &at) {
    constexpr QRgb food = 0xffc2570c, shop = 0xff2563c9, sight = 0xff8543c4, slate = 0xff566479;
    static const QRgb fills[OM_SYMBOL_COUNT] = {0xfffbbf24, 0xff15803d, 0xff92400e, 0xff0369a1, 0xff166534, 0xff475569, food, food, food, shop, shop,
        sight, sight, sight, sight, sight, sight, sight, sight, 0xffb83280, 0xffd12d2d, 0xffd12d2d, slate, slate, slate, slate};
    const bool quiet = symbol >= OM_SYMBOL_RESTAURANT;                  // there are many of these
    const QColor fill = QColor::fromRgb(fills[symbol]), ink(symbol == OM_SYMBOL_FUEL ? Qt::black : Qt::white);
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.translate(at.topLeft());
    p.scale(at.width() / 32, at.height() / 32);
    p.setPen(quiet ? QPen(QColor(0, 0, 0, 170), 1.6) : QPen(Qt::white, 2));
    p.setBrush(fill);
    p.drawEllipse(QPointF(16, 16), 14.5, 14.5);
    p.setPen(Qt::NoPen);
    p.setBrush(ink);
    const QPen thick(ink, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    QPainterPath path;
    const auto stroke = [&](qreal width) { p.strokePath(path, QPen(ink, width, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin)); path.clear(); };
    const auto line = [&](std::initializer_list<QPointF> points) { bool first = true; for (QPointF q : points) { if (first) path.moveTo(q); else path.lineTo(q); first = false; } };
    switch (symbol) {
        case OM_SYMBOL_RESTAURANT:
            line({{9.5, 7.5}, {9.5, 12.5}, {12, 14.5}, {14.5, 12.5}, {14.5, 7.5}});
            line({{12, 7.5}, {12, 25}});
            stroke(1.7);
            path.moveTo(20, 25); path.lineTo(20, 7.5); path.cubicTo(24, 10, 24, 15, 22.6, 17.5); path.lineTo(20, 17.5);
            p.fillPath(path, ink);
            stroke(1.7);
            break;
        case OM_SYMBOL_CAFE:
            path.moveTo(8, 11); path.lineTo(20, 11); path.lineTo(20, 16.5); path.cubicTo(20, 21.5, 8, 21.5, 8, 16.5); path.closeSubpath();
            p.fillPath(path, ink);
            path.clear();
            path.moveTo(20, 12.5); path.cubicTo(25.5, 11.5, 25.5, 18, 19.5, 17.5);
            line({{8, 23.5}, {20, 23.5}});
            stroke(1.8);
            break;
        case OM_SYMBOL_BAR:
            line({{8.5, 9}, {23.5, 9}, {16, 17.5}, {8.5, 9}});
            p.fillPath(path, ink);
            line({{16, 17}, {16, 24}});
            line({{11.5, 24}, {20.5, 24}});
            stroke(1.9);
            break;
        case OM_SYMBOL_GROCERY:
            line({{7, 9}, {10, 9}, {12.5, 19}, {22, 19}, {24.2, 12}, {11, 12}});
            stroke(1.9);
            p.drawEllipse(QPointF(14, 23), 1.7, 1.7);
            p.drawEllipse(QPointF(20.8, 23), 1.7, 1.7);
            break;
        case OM_SYMBOL_SHOP:
            p.drawRoundedRect(QRectF(9, 12.5, 14, 11.5), 1.2, 1.2);
            path.moveTo(12.5, 13); path.cubicTo(12.5, 6, 19.5, 6, 19.5, 13);
            stroke(1.9);
            break;
        case OM_SYMBOL_SIGHT:
            line({{16, 7}, {24.5, 12.5}, {7.5, 12.5}, {16, 7}});
            p.fillPath(path, ink);
            path.clear();
            for (qreal x : {10.0, 14.6, 19.2}) p.drawRect(QRectF(x, 14, 2.8, 7));
            p.drawRect(QRectF(7.8, 22, 16.4, 2.4));
            break;
        case OM_SYMBOL_VIEWPOINT:
            path.moveTo(6.5, 16); path.cubicTo(11, 8.5, 21, 8.5, 25.5, 16); path.cubicTo(21, 23.5, 11, 23.5, 6.5, 16);
            stroke(2);
            p.drawEllipse(QPointF(16, 16), 3.6, 3.6);
            break;
        case OM_SYMBOL_THEATRE:
            path.moveTo(9, 8.5); path.cubicTo(13, 10, 19, 10, 23, 8.5); path.cubicTo(23.5, 17, 22, 22, 16, 25); path.cubicTo(10, 22, 8.5, 17, 9, 8.5);
            p.fillPath(path, ink);
            path.clear();
            p.setBrush(fill);
            p.drawEllipse(QPointF(12.9, 13.6), 1.6, 1.2);
            p.drawEllipse(QPointF(19.1, 13.6), 1.6, 1.2);
            path.moveTo(12, 17.3); path.cubicTo(14, 21.2, 18, 21.2, 20, 17.3); path.closeSubpath();
            p.fillPath(path, fill);
            break;
        case OM_SYMBOL_WORSHIP:                                         // a candle, for any other faith
            p.drawRoundedRect(QRectF(13, 15.5, 6, 9), .8, .8);
            path.moveTo(16, 6.5); path.cubicTo(19.8, 11, 18.5, 13.8, 16, 13.8); path.cubicTo(13.5, 13.8, 12.2, 11, 16, 6.5);
            p.fillPath(path, ink);
            break;
        case OM_SYMBOL_CROSS:
            p.drawRect(QRectF(14.5, 7, 3, 18));
            p.drawRect(QRectF(10.5, 11.5, 11, 3));
            break;
        case OM_SYMBOL_CRESCENT: {
            QPainterPath cut;
            path.addEllipse(QPointF(14.8, 16), 7.8, 7.8);
            cut.addEllipse(QPointF(17.6, 16), 6.3, 6.3);
            p.fillPath(path.subtracted(cut), ink);
            drawStar(p, QPointF(20.3, 16), 3.4, ink);
            break;
        }
        case OM_SYMBOL_STAR_OF_DAVID:
            for (qreal up : {-1.0, 1.0}) line({{16, 16 + up * 8.6}, {16 + 7.45, 16 - up * 4.3}, {16 - 7.45, 16 - up * 4.3}, {16, 16 + up * 8.6}});
            stroke(1.7);
            break;
        case OM_SYMBOL_WHEEL:
            path.addEllipse(QPointF(16, 16), 7.8, 7.8);
            for (int i = 0; i < 4; ++i) { const QPointF d(std::cos(i * .785398) * 7.8, std::sin(i * .785398) * 7.8); line({QPointF(16, 16) - d, QPointF(16, 16) + d}); }
            stroke(1.5);
            break;
        case OM_SYMBOL_HOTEL:
            line({{7.5, 9.5}, {7.5, 23}});
            line({{7.5, 19.5}, {24.5, 19.5}});
            line({{24.5, 23}, {24.5, 17}});
            stroke(2);
            p.drawEllipse(QPointF(11.3, 15), 2.3, 2.3);
            p.drawRoundedRect(QRectF(14.8, 12.6, 9.7, 5.4), 1.8, 1.8);
            break;
        case OM_SYMBOL_HOSPITAL:
            p.drawRect(QRectF(13.6, 8, 4.8, 16));
            p.drawRect(QRectF(8, 13.6, 16, 4.8));
            break;
        case OM_SYMBOL_PHARMACY:
            p.translate(16, 16);
            p.rotate(-45);
            path.addRoundedRect(QRectF(-9, -4.3, 18, 8.6), 4.3, 4.3);
            p.setClipRect(QRectF(-10, -6, 10, 12));
            p.fillPath(path, ink);
            p.setClipping(false);
            stroke(1.8);
            break;
        case OM_SYMBOL_BANK:
            p.drawRoundedRect(QRectF(7, 10.5, 18, 11), 1.2, 1.2);
            p.setBrush(fill);
            p.drawEllipse(QPointF(16, 16), 3, 3);
            p.drawEllipse(QPointF(10, 16), 1, 1);
            p.drawEllipse(QPointF(22, 16), 1, 1);
            break;
        case OM_SYMBOL_POST:
            p.drawRoundedRect(QRectF(7.5, 10, 17, 12), 1, 1);
            line({{7.8, 11}, {16, 17.3}, {24.2, 11}});
            p.strokePath(path, QPen(fill, 1.8, Qt::SolidLine, Qt::FlatCap, Qt::RoundJoin));
            break;
        case OM_SYMBOL_POLICE:
            path.moveTo(16, 7); path.cubicTo(18.5, 9, 21, 9.6, 23.5, 9.6); path.cubicTo(24, 17, 21.5, 22, 16, 25); path.cubicTo(10.5, 22, 8, 17, 8.5, 9.6); path.cubicTo(11, 9.6, 13.5, 9, 16, 7);
            p.fillPath(path, ink);
            drawStar(p, QPointF(16, 15.8), 4.8, fill);
            break;
        case OM_SYMBOL_SCHOOL:
            line({{16, 8.5}, {26, 13.2}, {16, 18}, {6, 13.2}, {16, 8.5}});
            p.fillPath(path, ink);
            path.clear();
            path.moveTo(10.5, 16.8); path.lineTo(10.5, 20.5); path.cubicTo(12.5, 23.3, 19.5, 23.3, 21.5, 20.5); path.lineTo(21.5, 16.8); path.lineTo(16, 19.6); path.closeSubpath();
            p.fillPath(path, ink);
            break;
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
