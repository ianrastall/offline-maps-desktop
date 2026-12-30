#include "layers_panel.hpp"
#include "map_lettering.hpp"
#include <QGridLayout>
#include <QPainter>
#include <QScrollBar>

namespace {
// Colours or signs and what they mean, two in a row
class Legend final : public QWidget {
public:
    struct Entry { QColor color; int symbol; QString text; };
    Legend(std::vector<Entry> entries, QWidget *parent) : QWidget(parent), entries_(std::move(entries)) {
        QFont f = font();
        f.setPointSizeF(f.pointSizeF() * .92);
        setFont(f);
        const QFontMetrics m(f);
        row_ = std::max(20, m.height() + 5);
        for (const Entry &e : entries_) column_ = std::max(column_, 24 + m.horizontalAdvance(e.text) + 14);
        setMinimumSize(26 + column_ * 2, row_ * int(entries_.size() + 1) / 2);
        QStringList all;
        for (const Entry &e : entries_) all.append(e.text);
        setAccessibleName(all.join(", "));
    }
private:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        for (size_t i = 0; i < entries_.size(); ++i) {
            const Entry &e = entries_[i];
            const QRectF room(26 + int(i % 2) * column_, int(i / 2) * row_, column_, row_), sign(room.left(), room.center().y() - 8, 16, 16);
            if (e.symbol >= 0) drawSymbol(p, om_symbol(e.symbol), sign);
            else { p.setPen(QPen(e.color, 1.2)); QColor c = e.color; c.setAlpha(150); p.setBrush(c); p.drawRoundedRect(sign.adjusted(1.5, 2.5, -1.5, -2.5), 2, 2); }
            p.setPen(palette().color(QPalette::PlaceholderText));
            p.drawText(room.adjusted(24, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter, e.text);
        }
    }
    std::vector<Entry> entries_;
    int row_ = 0, column_ = 0;
};
}

LayersPanel::LayersPanel(MapModel &model, Settings &settings, const Original &original, QWidget *parent)
    : QScrollArea(parent), model_(model), settings_(settings), units_(original.miles ? OM_FEET : 0) {
    setWidgetResizable(true);
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setAttribute(Qt::WA_NoMousePropagation);
    setCursor(Qt::ArrowCursor);
    auto *all = new QWidget;
    auto *grid = new QGridLayout(all);
    grid->setContentsMargins(16, 12, 16, 14);
    grid->setHorizontalSpacing(18);
    grid->setVerticalSpacing(5);
    grid->setColumnStretch(0, 1);
    const auto add = [&](uint32_t layer, const char *setting, bool on, const QString &text, std::vector<Legend::Entry> legend) {
        const int at = grid->rowCount();
        if (at > 1) grid->setRowMinimumHeight(at, 5);
        auto *box = new QCheckBox(text);
        box->setChecked(settings_.flag(setting, on));
        auto *hint = new QLabel;
        hint->setForegroundRole(QPalette::PlaceholderText);
        grid->addWidget(box, at + 1, 0);
        grid->addWidget(hint, at + 1, 1, Qt::AlignRight);
        if (!legend.empty()) grid->addWidget(new Legend(std::move(legend), all), at + 2, 0, 1, 2);
        rows_.push_back({layer, setting, box, hint});
        connect(box, &QCheckBox::toggled, this, [this, box, setting] { settings_.set(setting, box->isChecked() ? "true" : "false"); apply(); });
    };
    const auto sign = [](om_symbol symbol) { return Legend::Entry{{}, symbol, symbolName(symbol)}; };
    // What is looked for most often comes first.
    add(OM_SHOW_SHOPS, "shops", true, tr("Food and shops"), {sign(OM_SYMBOL_RESTAURANT), sign(OM_SYMBOL_CAFE),
        sign(OM_SYMBOL_BAR), sign(OM_SYMBOL_GROCERY), sign(OM_SYMBOL_SHOP)});
    add(OM_SHOW_SIGHTS, "sights", true, tr("Sights"), {sign(OM_SYMBOL_SIGHT), sign(OM_SYMBOL_VIEWPOINT),
        sign(OM_SYMBOL_THEATRE), sign(OM_SYMBOL_WORSHIP)});
    add(OM_SHOW_SERVICES, "services", true, tr("Hotels and services"), {sign(OM_SYMBOL_HOTEL), sign(OM_SYMBOL_HOSPITAL),
        sign(OM_SYMBOL_PHARMACY), sign(OM_SYMBOL_BANK), sign(OM_SYMBOL_POST), sign(OM_SYMBOL_POLICE),
        sign(OM_SYMBOL_SCHOOL)});
    add(OM_SHOW_FUEL, "fuel", true, tr("Fuel and charging"), {sign(OM_SYMBOL_FUEL), sign(OM_SYMBOL_CHARGING)});
    add(OM_SHOW_OUTDOOR, "outdoor", original.outdoor, tr("Outdoor places"), {sign(OM_SYMBOL_CAMP), sign(OM_SYMBOL_SHELTER),
        sign(OM_SYMBOL_WATER), sign(OM_SYMBOL_TOILETS)});
    add(OM_SHOW_SHADING, "shading", original.shading, tr("Terrain shading"), {});
    add(OM_SHOW_CONTOURS, "contours", original.contours, original.miles ? tr("Contour lines, in feet") : tr("Contour lines, in meters"), {});
    add(OM_SHOW_LANDS, "lands", original.lands, tr("Public lands (USA)"), {{QColor("#2f9e44"), -1, tr("Open")}, {QColor("#d9a400"), -1, tr("Restricted")},
        {QColor("#868e96"), -1, tr("Closed")}, {QColor("#ced4da"), -1, tr("Not known")}});
    add(OM_SHOW_FLOOD, "flood", original.flood, tr("Flood zones (USA)"), {{QColor("#1c4fa0"), -1, tr("Floodway")}, {QColor("#2f7fd8"), -1, tr("High risk")},
        {QColor("#74b4f0"), -1, tr("Moderate risk")}, {QColor("#9aa8c8"), -1, tr("Behind a levee")}});
    // The hints change the text, not the size.
    int most = 0;
    for (const QString &s : {tr("none here"), tr("zoom in")}) most = std::max(most, fontMetrics().horizontalAdvance(s) + 4);
    grid->setColumnMinimumWidth(1, most);
    setWidget(all);
    connect(&model_, &MapModel::changed, this, &LayersPanel::explain);
    apply();
}
// All of it if there is room for that, and otherwise with a scroll bar
void LayersPanel::fit(int most) {
    const QSize whole = widget()->sizeHint();
    const bool scrolls = whole.height() > most;
    resize(whole.width() + (scrolls ? verticalScrollBar()->sizeHint().width() : 0), scrolls ? most : whole.height());
}
void LayersPanel::apply() {
    uint32_t show = units_;
    for (const Row &r : rows_) if (r.box->isChecked()) show |= r.layer;
    model_.setLayers(show);
    explain();
}
void LayersPanel::explain() {
    const uint32_t there = model_.available();
    for (const Row &r : rows_) {
        const QString text = !r.box->isChecked() || !model_.ready() ? QString() : !(there & r.layer) ? tr("none here") : model_.zoom() < om_shown_from(r.layer) ? tr("zoom in") : QString();
        if (r.hint->text() != text) r.hint->setText(text);
    }
}
