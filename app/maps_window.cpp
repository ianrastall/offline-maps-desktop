#include "maps_window.hpp"
#include "placement.hpp"
#include <QDir>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QScreen>
#include <QShowEvent>
#include <QTimer>
#include <QVBoxLayout>
#include <QWindow>

class MapsWindow::Filter final : public QSortFilterProxyModel {
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;
    void set(int show, const QString &words) {
        beginFilterChange();
        show_ = show;
        words_ = words.split(' ', Qt::SkipEmptyParts);
        endFilterChange(QSortFilterProxyModel::Direction::Rows);
    }
private:
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override {
        const QModelIndex i = sourceModel()->index(row, 0, parent);
        const bool here = i.data(MapsModel::IsHereRole).toBool();
        if ((show_ == Here && !here) || (show_ == NotHere && here) || (show_ == Newer && !i.data(MapsModel::IsNewerRole).toBool())) return false;
        const QString name = i.data().toString();
        return std::ranges::all_of(words_, [&](const QString &w) { return name.contains(w, Qt::CaseInsensitive); });
    }
    int show_ = All;
    QStringList words_;
};

MapsWindow::MapsWindow(MapsModel &model, QWidget *parent) : QDialog(parent), model_(model) {
    setWindowTitle(tr("Maps"));
    setMinimumSize(520, 360);
    auto *all = new QVBoxLayout(this);
    all->setContentsMargins(14, 12, 14, 14);
    all->setSpacing(10);

    auto *top = new QHBoxLayout;
    where_ = new QLabel;
    where_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    auto *folder = new QPushButton(tr("Change &Folder…"));
    folder->setToolTip(tr("Choose where your maps are"));
    top->addWidget(where_, 1);
    top->addWidget(folder);
    all->addLayout(top);

    auto *row = new QHBoxLayout;
    find_ = new QLineEdit;
    find_->setPlaceholderText(tr("Find a country or region"));
    find_->setClearButtonEnabled(true);
    find_->setAccessibleName(find_->placeholderText());
    show_ = new QComboBox;
    show_->setAccessibleName(tr("Which maps to show"));
    show_->addItems({tr("All maps"), tr("On this computer"), tr("Not on this computer"), tr("Newer version available")});
    row->addWidget(find_, 1);
    row->addWidget(show_);
    all->addLayout(row);

    filter_ = new Filter(this);
    filter_->setSourceModel(&model_);
    filter_->setSortRole(MapsModel::SortRole);
    filter_->setSortLocaleAware(true);
    table_ = new QTableView;
    table_->setModel(filter_);
    table_->setSortingEnabled(true);
    table_->sortByColumn(MapsModel::Name, Qt::AscendingOrder);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    table_->setAlternatingRowColors(true);
    table_->setShowGrid(false);
    table_->setWordWrap(false);
    table_->setTabKeyNavigation(false);
    table_->verticalHeader()->hide();
    table_->verticalHeader()->setDefaultSectionSize(fontMetrics().height() + 10);
    table_->horizontalHeader()->setHighlightSections(false);
    table_->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    const int em = fontMetrics().horizontalAdvance('n');
    table_->setColumnWidth(MapsModel::Name, em * 36);
    table_->setColumnWidth(MapsModel::Here, em * 22);
    table_->setColumnWidth(MapsModel::Size, em * 12);
    table_->horizontalHeader()->setStretchLastSection(true);
    all->addWidget(table_, 1);

    doing_ = new QLabel;
    doing_->setWordWrap(true);
    auto *going = new QHBoxLayout;
    progress_ = new QProgressBar;
    progress_->setTextVisible(false);
    progress_->setFixedHeight(8);
    progress_->setAccessibleName(tr("Progress"));
    stop_ = new QPushButton(tr("&Stop"));
    going->addWidget(progress_, 1);
    going->addWidget(stop_);
    all->addWidget(doing_);
    all->addLayout(going);

    auto *bottom = new QHBoxLayout;
    check_ = new QPushButton(tr("Check for &Newer Maps"));
    get_ = new QPushButton;
    get_->setDefault(true);
    for (auto *b : {check_, get_}) b->setMinimumHeight(32);
    bottom->addWidget(check_);
    bottom->addStretch(1);
    bottom->addWidget(get_);
    all->addLayout(bottom);

    const auto filter = [this] { filter_->set(show_->currentIndex(), find_->text()); refresh(); };
    connect(find_, &QLineEdit::textChanged, this, filter);
    connect(show_, &QComboBox::currentIndexChanged, this, filter);
    connect(folder, &QPushButton::clicked, this, &MapsWindow::folderWanted);
    connect(check_, &QPushButton::clicked, this, [this] { model_.check(); });
    connect(get_, &QPushButton::clicked, this, &MapsWindow::act);
    connect(stop_, &QPushButton::clicked, this, [this] { model_.stop(); });
    connect(table_->selectionModel(), &QItemSelectionModel::selectionChanged, this, &MapsWindow::refresh);
    connect(&model_, &MapsModel::changed, this, &MapsWindow::refresh);
    refresh();
    table_->setFocus();
    resize(QSize(em * 112, em * 80).boundedTo(parent->screen()->availableGeometry().size() * .85));
}

std::vector<int> MapsWindow::chosen() const {
    std::vector<int> rows;
    const auto take = [&](const QModelIndex &i) { const int row = filter_->mapToSource(i).row(); if (model_.canGet(row)) rows.push_back(row); };
    const auto selected = table_->selectionModel()->selectedRows();
    for (const QModelIndex &i : selected) take(i);
    // With only the newer ones in the list, all of them are meant.
    if (selected.isEmpty() && show_->currentIndex() == Newer) for (int i = 0; i < filter_->rowCount(); ++i) take(filter_->index(i, 0));
    return rows;
}
void MapsWindow::act() { model_.get(chosen()); }

void MapsWindow::refresh() {
    const qint64 free = model_.free();
    where_->setText(!model_.reachable() || free < 0 ? tr("%1 cannot be reached").arg(QDir::toNativeSeparators(model_.folder()))
                    : tr("Your maps are in %1  ·  %2 free").arg(QDir::toNativeSeparators(model_.folder()), sizeText(free)));
    where_->setToolTip(where_->text());

    // After looking for newer maps, those are what matters.
    if (wasChecking_ && !model_.checking() && model_.newer()) { find_->clear(); table_->clearSelection(); show_->setCurrentIndex(Newer); }
    wasChecking_ = model_.checking();

    const std::vector<int> rows = chosen();
    qint64 bytes = 0;
    int updates = 0;
    for (int row : rows) { bytes += model_.bytes(row); updates += model_.index(row, 0).data(MapsModel::IsHereRole).toBool(); }
    const bool all = table_->selectionModel()->selectedRows().isEmpty();
    const int n = int(rows.size());
    get_->setText(!n ? tr("&Download") : n == 1 ? (updates ? tr("&Update 1 Map (%1)") : tr("&Download 1 Map (%1)")).arg(sizeText(bytes))
                  : (updates == n ? all ? tr("&Update All %1 Maps (%2)") : tr("&Update %1 Maps (%2)") : tr("&Download %1 Maps (%2)")).arg(n).arg(sizeText(bytes)));
    get_->setEnabled(n && !model_.checking() && model_.reachable());
    check_->setEnabled(!model_.busy() && model_.ready() && model_.here());

    const QString text = !model_.ready() ? tr("Looking through your maps…") : !model_.doing().isEmpty() ? model_.doing()
        : tr("%1 of %2 maps are on this computer. Choose maps in the list to download or update them.").arg(model_.here()).arg(model_.rowCount());
    doing_->setText(text);
    progress_->setVisible(model_.busy());
    stop_->setVisible(model_.busy());
    progress_->setRange(0, model_.permille() < 0 ? 0 : 1000);
    if (model_.permille() >= 0) progress_->setValue(model_.permille());
}
void MapsWindow::showEvent(QShowEvent *e) {
    QDialog::showEvent(e);
    if (e->spontaneous()) return;
    refresh();
    // Clear of the taskbar, wherever that is
    QTimer::singleShot(0, this, [this] { if (isVisible()) move(placed(frameGeometry(), screen()->availableGeometry(), false).topLeft()); });
}
