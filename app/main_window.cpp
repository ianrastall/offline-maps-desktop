#include "main_window.hpp"
#include "placement.hpp"
#include <QCloseEvent>
#include <QDir>
#include <QFileDialog>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QPainter>
#include <QScreen>
#include <QVBoxLayout>
#include <QWindow>

namespace {
// How long a round distance is on the map
class ScaleBar final : public QLabel {
public:
    ScaleBar(MapModel &model, bool miles, QWidget *parent) : QLabel(parent), model_(model), miles_(miles) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        resize(170, fontMetrics().height() + 12);
        connect(&model_, &MapModel::changed, this, [this] { if (text() != now().text || width_ != now().width) { width_ = now().width; setText(now().text); update(); } });
    }
private:
    MapModel::Bar now() const { return model_.scaleBar(150, miles_); }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const qreal y = height() - 4;
        const QPointF line[] = {{3, y - 6}, {3, y}, {3 + width_, y}, {3 + width_, y - 6}};
        for (const auto &[color, thick] : {std::pair(QColor(0, 0, 0, 190), 4.0), std::pair(QColor("#dedef0"), 1.6)}) {
            p.setPen(QPen(color, thick, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
            p.drawPolyline(line, 4);
        }
        p.setPen(QColor("#dedef0"));
        p.drawText(QRectF(8, 0, width() - 8, height() - 7), Qt::AlignLeft | Qt::AlignVCenter, text());
    }
    MapModel &model_;
    bool miles_;
    double width_ = 0;
};

// Text that is cut off rather than making the window wider. All of it is in its tooltip.
class ShortLabel final : public QLabel {
public:
    using QLabel::QLabel;
    QSize minimumSizeHint() const override { return {0, QLabel::minimumSizeHint().height()}; }
private:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setPen(palette().color(foregroundRole()));
        p.drawText(rect(), Qt::AlignRight | Qt::AlignVCenter, fontMetrics().elidedText(text(), Qt::ElideRight, width()));
    }
};
}

MainWindow::MainWindow(MapModel &model, SearchModel &search, PlacesModel &places, Settings &settings, const QString &overview, const Original &original)
    : model_(model), search_(search), places_(places), settings_(settings), overview_(overview), miles_(original.miles) {
    setWindowTitle(tr("Offline Maps C17"));
    setMinimumSize(560, 420);
    auto *all = new QVBoxLayout(this);
    all->setContentsMargins(0, 0, 0, 0);
    all->setSpacing(0);
    map_ = new MapView(model_, places_);
    all->addWidget(map_, 1);

    status_ = new QWidget;
    auto *row = new QHBoxLayout(status_);
    row->setContentsMargins(12, 4, 6, 4);
    where_ = new QLabel;
    credit_ = new ShortLabel;
    credit_->setForegroundRole(QPalette::PlaceholderText);
    auto *folder = new QPushButton(tr("Map &Folder…"));
    folder->setToolTip(tr("Choose where your maps are"));
    row->addWidget(where_);
    row->addSpacing(16);
    row->addWidget(credit_, 1);
    row->addSpacing(8);
    row->addWidget(folder);
    all->addWidget(status_);
    connect(folder, &QPushButton::clicked, this, &MainWindow::chooseFolder);

    buttons_ = new QWidget(map_);
    auto *column = new QVBoxLayout(buttons_);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(6);
    const auto add = [&](const QString &text, const QString &name, auto act) {
        auto *b = new QPushButton(text);
        b->setAccessibleName(name);
        b->setToolTip(name);
        b->setFocusPolicy(Qt::TabFocus);
        b->setCursor(Qt::ArrowCursor);
        column->addWidget(b);
        connect(b, &QPushButton::clicked, this, act);
        return b;
    };
    const auto middle = [this] { return QRectF(map_->rect()).center(); };
    for (auto *b : {add("+", tr("Zoom in"), [=, this] { model_.magnify(1, middle()); }), add("−", tr("Zoom out"), [=, this] { model_.magnify(-1, middle()); })}) {
        QFont big = b->font();
        big.setPointSizeF(big.pointSizeF() * 1.6);
        b->setFont(big);
        b->setFixedHeight(40);
    }
    add(tr("World"), tr("Show the whole world"), [this] { model_.world(); })->setFixedHeight(34);

    layersButton_ = new QPushButton(tr("&Layers"), map_);
    layersButton_->setToolTip(tr("Choose what is laid on the map"));
    layersButton_->setCheckable(true);
    layersButton_->setFocusPolicy(Qt::TabFocus);
    layersButton_->setCursor(Qt::ArrowCursor);
    layers_ = new LayersPanel(model_, settings_, original, map_);
    layers_->hide();
    connect(layersButton_, &QPushButton::toggled, this, [this](bool on) { layers_->setVisible(on); placeOverlays(); });

    find_ = new SearchPanel(model_, search_, places_, map_);
    connect(map_, &MapView::saving, find_, &SearchPanel::saveHere);

    bar_ = new ScaleBar(model_, miles_, map_);

    notice_ = new QWidget(map_);
    notice_->setAutoFillBackground(true);
    notice_->setAttribute(Qt::WA_NoMousePropagation);
    notice_->setCursor(Qt::ArrowCursor);
    auto *inside = new QVBoxLayout(notice_);
    inside->setContentsMargins(24, 18, 24, 20);
    inside->setSpacing(14);
    noticeText_ = new QLabel;
    noticeText_->setAlignment(Qt::AlignCenter);
    auto *choose = new QPushButton(tr("&Choose Map Folder…"));
    choose->setMinimumHeight(34);
    inside->addWidget(noticeText_);
    inside->addWidget(choose);
    connect(choose, &QPushButton::clicked, this, &MainWindow::chooseFolder);
    notice_->hide();

    connect(map_, &MapView::pointed, this, [this](const QString &at) { if (at.isEmpty()) showState(); else where_->setText(at); });
    connect(&model_, &MapModel::opened, this, [this] {
        if (!model_.folder().isEmpty()) places_.import(QDir(model_.folder()).filePath("saved-places.json"));
        search_.use(model_.map(), model_.center());
        showState();
    });
    connect(&model_, &MapModel::changed, this, &MainWindow::showCredits);
    showCredits();
    showState();
    map_->setFocus();

    const QRect room = screen()->availableGeometry();
    resize(QSize(1280, 820).boundedTo(room.size() * .9));
    const bool again = restoreGeometry(settings_.bytes("window"));
    keepOnScreen(!again);
}

void MainWindow::openMaps(const QString &folder) {
    model_.open(overview_, folder);
    showState();
}
void MainWindow::showState() {
    const int n = model_.regions();
    where_->setText(model_.failed() ? tr("The map of the world is missing or damaged. Please install Offline Maps again.")
                    : !model_.ready() ? tr("Opening your maps…")
                    : n ? (n == 1 ? tr("1 map in %1") : tr("%1 maps in %2").arg(n)).arg(QDir::toNativeSeparators(model_.folder()))
                        : tr("Only the map of the world"));
    const bool none = model_.ready() && !n;
    if (none) noticeText_->setText(model_.folder().isEmpty() ? tr("Where are your maps?") : tr("There are no maps in\n%1").arg(QDir::toNativeSeparators(model_.folder())));
    notice_->setVisible(none);
    placeOverlays();
}
void MainWindow::showCredits() {
    QString full;
    const QString base = tr("© OpenStreetMap contributors (ODbL) · Geofabrik · Natural Earth"), laid = model_.credits(&full);
    const QString text = laid.isEmpty() ? base : base + " · " + laid;
    if (text == credit_->text() && full == credits_) return;
    credits_ = full;
    credit_->setText(text);
    credit_->setToolTip(full.isEmpty() ? base : base + "\n" + full);
}
void MainWindow::chooseFolder() {
    const QString folder = QFileDialog::getExistingDirectory(this, tr("Choose Map Folder"), model_.folder());
    if (folder.isEmpty()) return;
    settings_.set("maps", folder);
    openMaps(folder);
}

void MainWindow::placeOverlays() {
    layersButton_->resize(std::max(layersButton_->sizeHint().width(), buttons_->sizeHint().width()), 34);
    layersButton_->move(map_->width() - layersButton_->width() - 14, 14);
    find_->move(14, 14);
    find_->setRoom({map_->width() - layersButton_->width() - 14 * 2 - 10, map_->height() - 14 - 40});
    layers_->adjustSize();
    // Beneath its button, or beside it where the window is low
    const int below = layersButton_->geometry().bottom() + 8;
    const bool fits = below + layers_->height() + 14 <= map_->height() - buttons_->sizeHint().height() - 14;
    layers_->move(map_->width() - layers_->width() - 14 - (fits ? 0 : layersButton_->width() + 8), fits ? below : 14);
    buttons_->adjustSize();
    buttons_->move(map_->width() - buttons_->width() - 14, map_->height() - buttons_->height() - 14);
    bar_->move(12, map_->height() - bar_->height() - 10);
    notice_->adjustSize();
    notice_->move((map_->width() - notice_->width()) / 2, (map_->height() - notice_->height()) / 3);
}
void MainWindow::resizeEvent(QResizeEvent *) { layout()->activate(); placeOverlays(); }

void MainWindow::keepOnScreen(bool middle) {
    if (windowState() & (Qt::WindowMaximized | Qt::WindowFullScreen | Qt::WindowMinimized)) return;
    winId();                                            // or the frame is not known yet
    const QMargins frame = windowHandle()->frameMargins();
    const QScreen *on = QGuiApplication::screenAt(frameGeometry().center());
    const QRect room = (on && !middle ? on : screen())->availableGeometry();
    const QSize size = this->size().boundedTo(room.marginsRemoved(frame).size()).expandedTo(minimumSize());
    const QPoint to = placed({pos(), size.grownBy(frame)}, room, middle).topLeft();
    if (size != this->size()) resize(size);
    if (to != pos()) move(to);
}
void MainWindow::showEvent(QShowEvent *e) {
    QWidget::showEvent(e);
    if (e->spontaneous() || watching_) return;
    // The taskbar may move, or the screen change, while the window is open.
    watching_ = true;
    auto watch = [this](QScreen *s) {
        disconnect(room_);
        if (s) room_ = connect(s, &QScreen::availableGeometryChanged, this, [this] { keepOnScreen(false); });
    };
    connect(windowHandle(), &QWindow::screenChanged, this, watch);
    watch(screen());
}
void MainWindow::changeEvent(QEvent *e) {
    QWidget::changeEvent(e);
    if (e->type() == QEvent::WindowStateChange && watching_) QMetaObject::invokeMethod(this, [this] { keepOnScreen(false); }, Qt::QueuedConnection);
}
void MainWindow::closeEvent(QCloseEvent *e) {
    if (isFullScreen()) fullScreen(false);
    settings_.set("window", saveGeometry());
    settings_.set("longitude", QString::number(model_.center().x, 'f', 6));
    settings_.set("latitude", QString::number(model_.center().y, 'f', 6));
    settings_.set("zoom", QString::number(model_.zoom(), 'f', 4));
    settings_.write();
    QWidget::closeEvent(e);
}
void MainWindow::fullScreen(bool on) {
    if (on) before_ = isMaximized() ? QRect() : geometry();
    status_->setVisible(!on);
    setWindowState(windowState().setFlag(Qt::WindowFullScreen, on));
    if (!on && before_.isValid()) setGeometry(before_);
}
void MainWindow::keyPressEvent(QKeyEvent *e) {
    if (e->key() == Qt::Key_F11) fullScreen(!isFullScreen());
    else if (e->key() == Qt::Key_Escape && layersButton_->isChecked()) layersButton_->setChecked(false);
    else if (e->key() == Qt::Key_Escape && find_->back()) return;
    else if (e->key() == Qt::Key_Escape && isFullScreen()) fullScreen(false);
    else if (e->matches(QKeySequence::Find)) find_->focusSearch();
    else QWidget::keyPressEvent(e);
}
