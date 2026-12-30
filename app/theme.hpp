#pragma once
#include <QApplication>
#include <QStyleHints>
#include <QAccessibilityHints>
#include <QPalette>
#include <QPushButton>

inline void applyOberonDark(QApplication &app) {
    app.setStyle("Fusion");
    app.styleHints()->setColorScheme(Qt::ColorScheme::Dark);
    if (app.styleHints()->accessibility()->contrastPreference() == Qt::ContrastPreference::HighContrast) return;
    QPalette p = app.palette();
    const QColor text("#e7ecf2"), panel("#22272d");
    p.setColor(QPalette::Window, panel);
    p.setColor(QPalette::Base, QColor("#181d22"));
    p.setColor(QPalette::AlternateBase, QColor("#1e242a"));
    p.setColor(QPalette::Button, QColor("#303941"));
    for (auto role : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText}) {
        p.setColor(role, text);
        p.setColor(QPalette::Disabled, role, QColor("#98a6b2"));
    }
    p.setColor(QPalette::PlaceholderText, QColor("#98a6b2"));
    p.setColor(QPalette::Highlight, QColor("#305e78"));
    p.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    p.setColor(QPalette::Link, QColor("#8acff5"));
    app.setPalette(p);
}

// The colour of a button; an invalid one takes it back.
inline void tint(QPushButton *b, const QColor &color) {
    QPalette p;
    if (color.isValid()) p.setColor(QPalette::Button, color);
    b->setPalette(p);
}
