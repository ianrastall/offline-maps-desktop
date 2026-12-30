#pragma once
#include "map_model.hpp"
#include "original.hpp"
#include "settings.hpp"
#include <QCheckBox>
#include <QLabel>
#include <QScrollArea>

// What is laid on the map: a box for each layer, what its colours and signs mean, and why nothing of it may be in view.
class LayersPanel final : public QScrollArea {
    Q_OBJECT
public:
    LayersPanel(MapModel &model, Settings &settings, const Original &original, QWidget *parent);
    void fit(int most);                                  // no higher than this
private:
    void apply();
    void explain();
    struct Row { uint32_t layer; const char *setting; QCheckBox *box; QLabel *hint; };
    MapModel &model_;
    Settings &settings_;
    const uint32_t units_;
    std::vector<Row> rows_;
};
