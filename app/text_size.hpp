#pragma once
#include "map_model.hpp"
#include "settings.hpp"
#include <QHBoxLayout>
#include <QPushButton>
#include <algorithm>
#include <iterator>
#include <tuple>

// Two buttons side by side that make the names on the map smaller and larger. The size is remembered.
class TextSize final : public QWidget {
    Q_OBJECT
public:
    TextSize(MapModel &model, Settings &settings, QWidget *parent = nullptr) : QWidget(parent), model_(model), settings_(settings) {
        auto *row = new QHBoxLayout(this);
        row->setContentsMargins(0, 0, 0, 0);
        row->setSpacing(4);
        for (auto [b, text, by] : {std::tuple(&smaller_, tr("A−"), -1), std::tuple(&larger_, tr("A+"), 1)}) {
            *b = new QPushButton(text);
            (*b)->setFocusPolicy(Qt::TabFocus);
            (*b)->setCursor(Qt::ArrowCursor);
            (*b)->setMinimumWidth(fontMetrics().horizontalAdvance(text) + 14);       // or two would be wider than the others
            (*b)->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
            (*b)->setFixedHeight(34);
            row->addWidget(*b, 1);
            connect(*b, &QPushButton::clicked, this, [this, by] { step(by); });
        }
        model_.setTextSize(settings_.number("text", 100, *std::begin(MapModel::textSizes), *std::rbegin(MapModel::textSizes)));
        tell();
    }
private:
    void step(int by) {
        const auto *at = std::ranges::find(MapModel::textSizes, model_.textSize()) + by;
        if (at < std::begin(MapModel::textSizes) || at >= std::end(MapModel::textSizes)) return;
        model_.setTextSize(*at);
        settings_.set("text", *at);
        tell();
    }
    void tell() {
        for (auto [b, name, last] : {std::tuple(smaller_, tr("Smaller text on the map"), *std::begin(MapModel::textSizes)), std::tuple(larger_, tr("Larger text on the map"), *std::rbegin(MapModel::textSizes))}) {
            b->setAccessibleName(name);
            b->setToolTip(tr("%1 (now %2 %)").arg(name).arg(model_.textSize()));
            b->setEnabled(model_.textSize() != last);
        }
    }
    MapModel &model_;
    Settings &settings_;
    QPushButton *smaller_ = nullptr, *larger_ = nullptr;
};
