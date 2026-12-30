#pragma once
#include "map_model.hpp"
#include "places_model.hpp"
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>

// The search box with what was found, the list of saved places, and the card of the one spot that is looked at.
class SearchPanel final : public QWidget {
    Q_OBJECT
public:
    SearchPanel(MapModel &map, SearchModel &search, PlacesModel &places, QWidget *parent);
    void setRoom(QSize most);                            // how large it may get
    void focusSearch();
    bool back();                                         // closes what was opened last; false if there is nothing
    void saveHere(om_point degrees);
protected:
    bool eventFilter(QObject *o, QEvent *e) override;
private:
    void typed();
    void fill();
    void arrange();
    void choose(int row);
    void go(const Spot &spot);
    MapModel &map_;
    SearchModel &search_;
    PlacesModel &places_;
    QLineEdit *box_, *name_;
    QPushButton *saved_, *save_, *edit_, *remove_, *copy_, *keep_;
    QListWidget *list_;
    QLabel *note_, *title_, *caption_, *text_, *where_, *gone_, *trouble_;
    QWidget *card_, *form_, *removed_;
    QPlainTextEdit *remark_;
    QTimer enter_;
    std::vector<Spot> rows_;
    QSize most_{400, 500};
    bool open_ = false, wanted_ = false;                 // the results are shown; Enter was pressed before there were any
    PlacesModel::State before_ = PlacesModel::Nothing;
};
