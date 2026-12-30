#pragma once
#include "maps_model.hpp"
#include <QComboBox>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QTabBar>
#include <QTableView>

// Which maps are on this computer and what goes with them, and getting more or newer ones
class MapsWindow final : public QDialog {
    Q_OBJECT
public:
    MapsWindow(MapsModel &model, QWidget *parent);
signals:
    void folderWanted();
protected:
    void showEvent(QShowEvent *) override;
private:
    class Filter;
    enum Show { All, Here, NotHere, Newer };
    void refresh();
    void act();
    std::vector<int> chosen() const;                     // what the button would get
    MapsModel &model_;
    om_kind kind() const { return om_kind(kinds_->currentIndex()); }
    Filter *filter_;
    QTabBar *kinds_;
    QLabel *where_, *doing_;
    QLineEdit *find_;
    QComboBox *show_;
    QTableView *table_;
    QProgressBar *progress_;
    QPushButton *check_, *get_, *stop_;
    bool wasChecking_ = false;
};
