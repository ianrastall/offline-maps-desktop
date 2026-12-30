#include "map_view.hpp"
#include "map_lettering.hpp"
#include "marks.hpp"
#include <QClipboard>
#include <QContextMenuEvent>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

MapView::MapView(MapModel &model, PlacesModel &places, QWidget *parent) : QWidget(parent), model_(model), places_(places), stars_(places.saved()) {
    setAttribute(Qt::WA_OpaquePaintEvent);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(320, 240);
    setCursor(Qt::OpenHandCursor);
    setAccessibleName(tr("Map"));
    setAccessibleDescription(tr("Arrow keys move the map, plus and minus zoom, Home shows the world."));
    connect(&model_, &MapModel::changed, this, qOverload<>(&QWidget::update));
    connect(&places_, &PlacesModel::changed, this, [this] { stars_ = places_.saved(); update(); });
}
void MapView::resizeEvent(QResizeEvent *) { model_.resize(size(), devicePixelRatioF()); }

void MapView::paintEvent(QPaintEvent *) {
    const qreal d = devicePixelRatioF();
    if (d != model_.ratio()) QMetaObject::invokeMethod(this, [this] { model_.resize(size(), devicePixelRatioF()); }, Qt::QueuedConnection);     // moved to another screen
    QPainter p(this);
    p.fillRect(rect(), QColor("#282725"));
    if (!model_.ready()) return;
    p.save();
    p.scale(1 / d, 1 / d);
    for (const MapModel::Shown &s : model_.pictures()) {
        const int n = s.picture->size;
        const QImage image(reinterpret_cast<const uchar *>(s.picture->pixels.data()), n, n, qsizetype(n) * 4, QImage::Format_RGB32);
        if (s.exact) p.drawImage(s.at.topLeft(), image);
        else p.drawImage(s.at.toAlignedRect(), image);
    }
    p.restore();
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF room = rect();
    for (const MapModel::Name &n : model_.names()) {
        const auto *look = static_cast<const NameLook *>(n.look.get());
        for (int turn = -1; turn <= 1; ++turn) {
            const QPointF at = model_.toScreen({n.label.at.x + turn, n.label.at.y});
            const QSizeF size = QSizeF(look->picture.size()) / d;
            if (!room.intersects(QRectF(at + look->corner, size))) continue;
            if (n.label.dotted) {
                p.setPen(QPen(QColor(0, 0, 0, 205), 1));
                p.setBrush(QColor::fromRgb(n.label.color));
                p.drawEllipse(model_.toScreen({n.label.dot.x + turn, n.label.dot.y}), 2.75, 2.75);
            }
            // On whole pixels it stays sharp.
            const QPointF corner = (at + look->corner) * d;
            p.save();
            p.scale(1 / d, 1 / d);
            p.drawImage(QPoint(qRound(corner.x()), qRound(corner.y())), look->picture);
            p.restore();
        }
    }
    paintPlaces(p);
}
// The nearest copy of the world is enough for these: they are looked at one at a time.
static QPointF onScreen(const MapModel &m, om_point degrees) {
    om_point w = om_from_degrees(degrees.x, degrees.y);
    const double middle = om_from_degrees(m.center().x, 0).x;
    w.x += std::round(middle - w.x);
    return m.toScreen(w);
}
void MapView::paintPlaces(QPainter &p) {
    const QRectF room = QRectF(rect()).adjusted(-20, -20, 20, 40);
    const qreal larger = model_.textSize() / 100.0;
    QFont f = font();
    f.setPointSizeF(f.pointSizeF() * larger);
    p.setFont(f);
    const QFontMetrics m(f);
    for (const Spot &s : stars_) {
        const QPointF at = onScreen(model_, s.at);
        if (!room.contains(at)) continue;
        if (model_.zoom() >= 11) {
            const QString text = m.elidedText(s.title, Qt::ElideRight, int(200 * larger));
            const QRectF pill(at.x() + 13, at.y() - m.height() / 2.0 - 2, m.horizontalAdvance(text) + 12, m.height() + 4);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(20, 22, 26, 215));
            p.drawRoundedRect(pill, 4, 4);
            p.setPen(QColor("#ffe6a3"));
            p.drawText(pill, Qt::AlignCenter, text);
        }
        drawStar(p, at, places_.state() != PlacesModel::Nothing && places_.spot().saved == s.saved ? 13 : 10);
    }
    const bool there = places_.state() == PlacesModel::Looking || places_.state() == PlacesModel::Editing;
    if (there && !places_.spot().saved) drawPin(p, onScreen(model_, places_.spot().at));
}
qint64 MapView::savedAt(QPointF at) const {
    qint64 found = 0;
    double least = 14;
    for (const Spot &s : stars_) if (const double d = QLineF(onScreen(model_, s.at), at).length(); d < least) { least = d; found = s.saved; }
    return found;
}

const MapModel::Name *MapView::symbolAt(QPointF at) const {
    for (const MapModel::Name &n : model_.names()) {
        if (n.label.kind != OM_LABEL_SYMBOL) continue;
        for (int turn = -1; turn <= 1; ++turn)
            if (QLineF(model_.toScreen({n.label.at.x + turn, n.label.at.y}), at).length() <= n.label.size / 2 + 2) return &n;
    }
    return nullptr;
}

void MapView::mousePressEvent(QMouseEvent *e) {
    if (e->button() != Qt::LeftButton) return;
    held_ = true;
    moved_ = false;
    last_ = pressed_ = e->position();
    setCursor(Qt::ClosedHandCursor);
}
void MapView::mouseMoveEvent(QMouseEvent *e) {
    if (held_ && (moved_ || (e->position() - pressed_).manhattanLength() > 3)) { moved_ = true; model_.pan(e->position() - last_); last_ = e->position(); }
    if (!held_) setCursor(savedAt(e->position()) || symbolAt(e->position()) ? Qt::PointingHandCursor : Qt::OpenHandCursor);
    emit pointed(MapModel::coordinates(model_.toDegrees(e->position())));
}
void MapView::mouseReleaseEvent(QMouseEvent *e) {
    if (e->button() != Qt::LeftButton) return;
    const bool click = held_ && !moved_;
    held_ = false;
    setCursor(Qt::OpenHandCursor);
    if (!click) return;
    if (const qint64 id = savedAt(e->position())) return places_.look(id);
    if (const MapModel::Name *n = symbolAt(e->position())) {
        const QString what = symbolName(n->label.symbol);
        const double x = n->label.at.x;
        places_.look(Spot{n->text.isEmpty() ? what : n->text, n->text.isEmpty() ? QString() : what, om_to_degrees({x - std::floor(x), n->label.at.y}), std::max(model_.zoom(), 16.0)});
    }
}
void MapView::mouseDoubleClickEvent(QMouseEvent *e) { if (e->button() == Qt::LeftButton) model_.magnify(1, e->position()); }
void MapView::wheelEvent(QWheelEvent *e) {
    model_.magnify(e->angleDelta().y() / 240.0, e->position());
    e->accept();
}
void MapView::leaveEvent(QEvent *) { emit pointed({}); }
void MapView::keyPressEvent(QKeyEvent *e) {
    const QPointF middle = QRectF(rect()).center();
    switch (e->key()) {
        case Qt::Key_Left: model_.pan({90, 0}); break;
        case Qt::Key_Right: model_.pan({-90, 0}); break;
        case Qt::Key_Up: model_.pan({0, 90}); break;
        case Qt::Key_Down: model_.pan({0, -90}); break;
        case Qt::Key_Plus: case Qt::Key_Equal: model_.magnify(1, middle); break;
        case Qt::Key_Minus: model_.magnify(-1, middle); break;
        case Qt::Key_Home: model_.world(); break;
        default: QWidget::keyPressEvent(e);
    }
}
void MapView::contextMenuEvent(QContextMenuEvent *e) {
    const QPointF at = e->reason() == QContextMenuEvent::Mouse ? QPointF(e->pos()) : QRectF(rect()).center();
    const om_point spot = model_.toDegrees(at);
    const QString where = MapModel::coordinates(spot);
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->addAction(tr("Save This Place…"), this, [this, spot] { emit saving(spot); });
    menu->addAction(tr("Copy Coordinates (%1)").arg(where), this, [where] { QGuiApplication::clipboard()->setText(where); });
    menu->popup(mapToGlobal(at.toPoint()));
}
