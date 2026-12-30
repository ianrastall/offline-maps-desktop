#pragma once
#include "map_model.hpp"
#include <QFont>
#include <QHash>
#include <QImage>

class QPainter;

// A name as a picture, ready to be put on the map
struct NameLook { QImage picture; QPointF corner; };     // of the picture, from the middle of the name, in units of the screen

// The signs of places, and what they mean
QString symbolName(om_symbol symbol);
void drawSymbol(QPainter &p, om_symbol symbol, const QRectF &at);

// Writes the names. Qt shapes every script and finds a font for it.
class MapLettering final : public Lettering {
public:
    explicit MapLettering(const QFont &font) : font_(font) { font_.setHintingPreference(QFont::PreferNoHinting); }
    void measure(const om_label &label, float &width, float &height) override;
    std::shared_ptr<const void> dress(const om_label &label, qreal ratio) override;
private:
    struct Lines { QStringList text; QList<qreal> widths; qreal width = 0, height = 0, line = 0, ascent = 0; QFont font; };
    Lines lines(const om_label &label) const;
    QFont font_;
    QHash<QString, QSizeF> sizes_;
};
