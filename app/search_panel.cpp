#include "search_panel.hpp"
#include "marks.hpp"
#include <QClipboard>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QStyledItemDelegate>
#include <QVBoxLayout>

namespace {
enum { Caption = Qt::UserRole, Starred };
// A name, and in smaller letters what and where it is
class TwoLines final : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    static QFont small(QFont f) { f.setPointSizeF(f.pointSizeF() * .9); return f; }
    QSize sizeHint(const QStyleOptionViewItem &o, const QModelIndex &i) const override {
        const bool one = i.data(Caption).toString().isEmpty();
        return {100, QFontMetrics(o.font).height() + (one ? 0 : QFontMetrics(small(o.font)).height() + 1) + 12};
    }
    void paint(QPainter *p, const QStyleOptionViewItem &o, const QModelIndex &i) const override {
        const bool on = o.state & QStyle::State_Selected;
        if (on || o.state & QStyle::State_MouseOver) p->fillRect(o.rect, on ? o.palette.highlight() : o.palette.button());
        QRect room = o.rect.adjusted(12, 6, -10, -6);
        if (i.data(Starred).toBool()) {
            p->save();
            p->setRenderHint(QPainter::Antialiasing);
            drawStar(*p, QPointF(room.left() + 7, o.rect.center().y() + .5), 8);
            p->restore();
            room.setLeft(room.left() + 24);
        }
        const auto line = [&](const QFont &f, const QString &text, QPalette::ColorRole role) {
            p->setFont(f);
            p->setPen(o.palette.color(on ? QPalette::HighlightedText : role));
            p->drawText(room, Qt::AlignLeft | Qt::AlignTop | Qt::TextSingleLine, QFontMetrics(f).elidedText(text, Qt::ElideRight, room.width()));
            room.setTop(room.top() + QFontMetrics(f).height() + 1);
        };
        line(o.font, i.data(Qt::DisplayRole).toString(), QPalette::Text);
        line(small(o.font), i.data(Caption).toString(), QPalette::PlaceholderText);
    }
};
QLabel *label(QVBoxLayout *to, bool quiet) {
    auto *l = new QLabel;
    l->setTextFormat(Qt::PlainText);
    l->setWordWrap(true);
    if (quiet) l->setForegroundRole(QPalette::PlaceholderText);
    to->addWidget(l);
    return l;
}
void say(QLabel *l, const QString &text) { l->setText(text); l->setVisible(!text.isEmpty()); }
}

SearchPanel::SearchPanel(MapModel &map, SearchModel &search, PlacesModel &places, QWidget *parent) : QWidget(parent), map_(map), search_(search), places_(places) {
    setAttribute(Qt::WA_NoMousePropagation);
    setCursor(Qt::ArrowCursor);
    auto *all = new QVBoxLayout(this);
    all->setContentsMargins(0, 0, 0, 0);
    all->setSpacing(6);
    auto *top = new QHBoxLayout;
    top->setSpacing(6);
    box_ = new QLineEdit;
    box_->setPlaceholderText(tr("Search for a town, street or address"));
    box_->setAccessibleName(tr("Search"));
    box_->setClearButtonEnabled(true);
    box_->setMaxLength(200);
    box_->setTextMargins(8, 0, 4, 0);
    box_->setFixedHeight(34);
    box_->installEventFilter(this);
    saved_ = new QPushButton(tr("&Saved Places"));
    saved_->setCheckable(true);
    saved_->setFixedHeight(34);
    saved_->setFocusPolicy(Qt::TabFocus);
    top->addWidget(box_, 1);
    top->addWidget(saved_);
    all->addLayout(top);

    list_ = new QListWidget;
    list_->setItemDelegate(new TwoLines(list_));
    list_->setMouseTracking(true);
    list_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    list_->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    list_->setFrameShape(QFrame::NoFrame);
    list_->installEventFilter(this);
    all->addWidget(list_);

    const auto panel = [&] {
        auto *w = new QWidget;
        w->setAutoFillBackground(true);
        auto *inside = new QVBoxLayout(w);
        inside->setContentsMargins(14, 10, 14, 12);
        inside->setSpacing(6);
        all->addWidget(w);
        return std::pair(w, inside);
    };
    const auto button = [this](QHBoxLayout *to, const QString &text, auto act) {
        auto *b = new QPushButton(text);
        to->addWidget(b);
        connect(b, &QPushButton::clicked, this, act);
        return b;
    };
    note_ = new QLabel;
    note_->setTextFormat(Qt::PlainText);
    note_->setWordWrap(true);
    note_->setAutoFillBackground(true);
    note_->setForegroundRole(QPalette::PlaceholderText);
    note_->setContentsMargins(12, 7, 12, 8);
    all->addWidget(note_);

    {
        auto [w, inside] = panel();
        card_ = w;
        auto *head = new QHBoxLayout;
        auto *lines = new QVBoxLayout;
        lines->setSpacing(3);
        title_ = label(lines, false);
        QFont big = title_->font();
        big.setPointSizeF(big.pointSizeF() * 1.25);
        big.setBold(true);
        title_->setFont(big);
        caption_ = label(lines, true);
        text_ = label(lines, false);
        where_ = label(lines, true);
        where_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        head->addLayout(lines, 1);
        auto *shut = button(head, QStringLiteral("✕"), [this] { places_.close(); });
        shut->setFlat(true);
        shut->setFixedSize(28, 28);
        shut->setToolTip(tr("Close"));
        shut->setAccessibleName(tr("Close"));
        head->setAlignment(shut, Qt::AlignTop);
        inside->addLayout(head);
        auto *row = new QHBoxLayout;
        save_ = button(row, tr("Save Place…"), [this] { places_.edit(); });
        edit_ = button(row, tr("Edit…"), [this] { places_.edit(); });
        remove_ = button(row, tr("Remove"), [this] { places_.remove(); });
        copy_ = button(row, tr("Copy Coordinates"), [this] { QGuiApplication::clipboard()->setText(MapModel::coordinates(places_.spot().at)); copy_->setText(tr("Copied")); });
        row->addStretch(1);
        inside->addLayout(row);
    }
    {
        auto [w, inside] = panel();
        form_ = w;
        inside->addWidget(new QLabel(tr("Name")));
        name_ = new QLineEdit;
        name_->setAccessibleName(tr("Name"));
        name_->setMaxLength(SavedPlaces::mostName);
        name_->setFixedHeight(30);
        inside->addWidget(name_);
        inside->addWidget(new QLabel(tr("Note (optional)")));
        remark_ = new QPlainTextEdit;
        remark_->setAccessibleName(tr("Note"));
        remark_->setTabChangesFocus(true);
        remark_->setFixedHeight(fontMetrics().height() * 3 + 14);
        inside->addWidget(remark_);
        auto *row = new QHBoxLayout;
        const auto keep = [this] { if (places_.save(name_->text(), remark_->toPlainText())) parentWidget()->setFocus(); };
        keep_ = button(row, tr("Save"), keep);
        button(row, tr("Cancel"), [this] { places_.cancel(); });
        row->addStretch(1);
        inside->addLayout(row);
        connect(name_, &QLineEdit::returnPressed, keep_, &QPushButton::click);
        connect(name_, &QLineEdit::textChanged, this, [this](const QString &t) { keep_->setEnabled(!SavedPlaces::tidyName(t).isEmpty()); });
    }
    {
        auto [w, inside] = panel();
        removed_ = w;
        auto *row = new QHBoxLayout;
        gone_ = new QLabel;
        gone_->setTextFormat(Qt::PlainText);
        gone_->setWordWrap(true);
        row->addWidget(gone_, 1);
        button(row, tr("Undo"), [this] { places_.undo(); });
        inside->addLayout(row);
    }
    trouble_ = new QLabel;
    trouble_->setTextFormat(Qt::PlainText);
    trouble_->setWordWrap(true);
    trouble_->setAutoFillBackground(true);
    trouble_->setContentsMargins(12, 7, 12, 8);
    all->addWidget(trouble_);

    enter_.setSingleShot(true);
    enter_.setInterval(2500);
    connect(&enter_, &QTimer::timeout, this, [this] { if (wanted_ && search_.fresh() && !rows_.empty()) choose(0); });
    connect(box_, &QLineEdit::textEdited, this, &SearchPanel::typed);
    connect(box_, &QLineEdit::textChanged, this, [this](const QString &t) { if (t.isEmpty()) typed(); });       // the button that empties it
    connect(box_, &QLineEdit::returnPressed, this, [this] {
        if (!open_ && !box_->text().isEmpty()) { open_ = true; saved_->setChecked(false); fill(); }
        if (list_->currentRow() >= 0) return choose(list_->currentRow());
        if (!search_.searching() && !rows_.empty()) return choose(0);
        // The best may be yet to come, but not for ever.
        wanted_ = true;
        enter_.start();
    });
    connect(list_, &QListWidget::itemClicked, this, [this](QListWidgetItem *i) { choose(list_->row(i)); });
    connect(saved_, &QPushButton::toggled, this, [this](bool on) { if (on) { open_ = false; if (places_.state() != PlacesModel::Nothing) places_.close(); } fill(); });
    connect(&search_, &SearchModel::changed, this, &SearchPanel::fill);
    connect(&places_, &PlacesModel::changed, this, &SearchPanel::fill);
    fill();
}

void SearchPanel::typed() {
    wanted_ = false;
    open_ = !box_->text().isEmpty();
    list_->setCurrentRow(-1);
    if (open_) saved_->setChecked(false);
    if (open_ && places_.state() != PlacesModel::Nothing) places_.close();
    search_.setText(box_->text(), map_.center(), map_.zoom());
    fill();
}
void SearchPanel::focusSearch() { box_->setFocus(Qt::ShortcutFocusReason); box_->selectAll(); }
void SearchPanel::saveHere(om_point at) {
    open_ = false;
    saved_->setChecked(false);
    places_.begin({{}, {}, at, map_.zoom()});
}
bool SearchPanel::back() {
    const auto state = places_.state();
    if (state == PlacesModel::Editing) places_.cancel();
    else if (state != PlacesModel::Nothing) places_.close();
    else if (saved_->isChecked()) saved_->setChecked(false);
    else if (open_ || !box_->text().isEmpty()) box_->clear();
    else if (box_->hasFocus()) parentWidget()->setFocus();
    else return false;
    if (!open_ && !box_->hasFocus()) parentWidget()->setFocus();
    return true;
}
void SearchPanel::choose(int row) {
    if (row < 0 || row >= int(rows_.size())) return;
    const Spot s = rows_[size_t(row)];
    wanted_ = false;
    open_ = false;
    saved_->setChecked(false);
    go(s);
    parentWidget()->setFocus();
}
void SearchPanel::go(const Spot &s) {
    map_.show(s.at, s.saved ? std::max(s.zoom, std::min(map_.zoom(), 18.0)) : s.zoom);
    if (s.saved) places_.look(s.saved); else places_.look(s);
}

void SearchPanel::fill() {
    const auto state = places_.state();
    if (state == PlacesModel::Nothing && wanted_ && open_ && !search_.searching() && !search_.results().empty()) { rows_ = search_.results(); return choose(0); }
    std::vector<Spot> rows;
    const bool places = saved_->isChecked();
    if (places) rows = places_.saved();
    else if (open_) {
        // One's own places first
        const QString text = box_->text().simplified();
        if (text.size() >= 2) for (const Spot &s : places_.saved()) if (rows.size() < 5 && s.title.contains(text, Qt::CaseInsensitive)) rows.push_back(s);
        rows.insert(rows.end(), search_.results().begin(), search_.results().end());
    }
    if (rows != rows_ || list_->count() != int(rows.size())) {
        const int at = list_->currentRow();
        const Spot held = at >= 0 && at < int(rows_.size()) ? rows_[size_t(at)] : Spot{};
        const bool same = at >= 0;
        rows_ = std::move(rows);
        list_->clear();
        for (const Spot &s : rows_) {
            auto *i = new QListWidgetItem(s.title, list_);
            i->setData(Caption, s.caption);
            i->setData(Starred, s.saved != 0);
            i->setData(Qt::AccessibleTextRole, s.caption.isEmpty() ? s.title : s.title + ". " + s.caption);
        }
        if (same) for (size_t i = 0; i < rows_.size(); ++i) if (rows_[i] == held) list_->setCurrentRow(int(i));
        if (!same || list_->currentRow() < 0) list_->scrollToTop();
    }
    list_->setVisible(!rows_.empty());
    say(note_, places ? (rows_.empty() ? tr("Nothing saved yet. Right-click the map to save a place.") : QString()) : open_ ? search_.note() : QString());

    const Spot &s = places_.spot();
    const SavedPlace *p = places_.savedOne();
    say(title_, s.title);
    say(caption_, p ? QString() : s.caption);
    say(text_, p ? p->note : QString());
    where_->setText(MapModel::coordinates(s.at));
    if (state != before_ || state != PlacesModel::Looking) copy_->setText(tr("Copy Coordinates"));
    save_->setVisible(!p);
    edit_->setVisible(p);
    remove_->setVisible(p);
    gone_->setText(tr("“%1” was removed").arg(s.title));
    say(trouble_, places || state != PlacesModel::Nothing ? places_.trouble() : QString());
    card_->setVisible(state == PlacesModel::Looking);
    removed_->setVisible(state == PlacesModel::Removed);
    form_->setVisible(state == PlacesModel::Editing);
    if (state == PlacesModel::Editing && before_ != state) {
        name_->setText(p ? p->name : s.title);
        remark_->setPlainText(p ? p->note : QString());
        keep_->setEnabled(!name_->text().isEmpty());
        name_->selectAll();
        name_->setFocus();
    }
    before_ = state;
    arrange();
}

void SearchPanel::setRoom(QSize most) { if (most != most_) { most_ = most; arrange(); } }
void SearchPanel::arrange() {
    const int width = std::min(most_.width(), 420);
    int rows = 0;
    for (int i = 0; i < list_->count() && rows < most_.height(); ++i) rows += list_->sizeHintForRow(i);
    list_->setFixedHeight(std::min(std::max(most_.height() - box_->height() - 60, 60), rows));
    layout()->invalidate();
    resize(width, layout()->hasHeightForWidth() ? layout()->heightForWidth(width) : layout()->sizeHint().height());
}

bool SearchPanel::eventFilter(QObject *o, QEvent *e) {
    if (e->type() == QEvent::MouseButtonPress && o == box_ && !box_->text().isEmpty() && !open_) {
        open_ = true;                                    // what was found is still there
        saved_->setChecked(false);
        if (places_.state() != PlacesModel::Nothing) places_.close();
        fill();
    }
    if (e->type() != QEvent::KeyPress) return false;
    const int key = static_cast<QKeyEvent *>(e)->key(), step = key == Qt::Key_Down ? 1 : key == Qt::Key_Up ? -1 : 0;
    if (o == list_ && (key == Qt::Key_Return || key == Qt::Key_Enter)) { choose(list_->currentRow()); return true; }
    if (o != box_ || !step) return false;
    if (!open_ && !box_->text().isEmpty()) { open_ = true; saved_->setChecked(false); if (places_.state() != PlacesModel::Nothing) places_.close(); fill(); }
    if (list_->count()) list_->setCurrentRow(std::clamp(list_->currentRow() + step, 0, list_->count() - 1));
    return true;
}
