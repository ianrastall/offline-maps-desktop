#pragma once
#include "layers_panel.hpp"
#include "map_view.hpp"
#include "maps_window.hpp"
#include "search_panel.hpp"
#include <QLabel>
#include <QPushButton>

class MainWindow final : public QWidget {
    Q_OBJECT
public:
    MainWindow(MapModel &model, SearchModel &search, PlacesModel &places, MapsModel &maps, Settings &settings, const QString &overview, const Original &original);
    QString credits() const { return credit_->text(); }
    void openMaps(const QString &folder);
protected:
    void resizeEvent(QResizeEvent *) override;
    void showEvent(QShowEvent *) override;
    void changeEvent(QEvent *) override;
    void closeEvent(QCloseEvent *) override;
    void keyPressEvent(QKeyEvent *) override;
private:
    void keepOnScreen(bool middle);
    void placeOverlays();
    void showState();
    void chooseFolder();
    void showMaps();
    void showCredits();
    void fullScreen(bool on);
    MapModel &model_;
    SearchModel &search_;
    PlacesModel &places_;
    MapsModel &maps_;
    Settings &settings_;
    const QString overview_;
    const bool miles_;
    MapView *map_;
    LayersPanel *layers_;
    SearchPanel *find_;
    QPushButton *layersButton_, *mapsButton_;
    MapsWindow *mapsWindow_ = nullptr;
    QWidget *status_, *notice_, *buttons_;
    QLabel *where_, *bar_, *noticeText_, *credit_;
    QString credits_;
    QMetaObject::Connection room_;
    bool watching_ = false;
    QRect before_;                                      // the window before it filled the screen
};
