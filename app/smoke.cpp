#include "smoke.hpp"
#include "text_size.hpp"
#include <QDir>
#include <QElapsedTimer>
#include <QMouseEvent>
#include <QScreen>
#include <QThread>
#include <QWheelEvent>
#include <cstdio>
#include <set>

static void check(QApplication &app, MainWindow &window, MapModel &model, SearchModel &search, PlacesModel &places, Settings &settings, bool opened, const QString &maps, const QString &pictures, const QString &view) {
    bool ok = true;
    auto *map = window.findChild<MapView *>();
    auto expect = [&](bool good, const char *what) { if (!good) { ok = false; fprintf(stderr, "Not as expected: %s\n", what); } };
    auto wait = [&](const char *what) {
        QElapsedTimer t;
        t.start();
        do { app.processEvents(QEventLoop::AllEvents, 20); QThread::msleep(1); } while (!model.complete() && t.elapsed() < 30000);
        expect(model.complete(), what);
        printf("%s: %lld ms, %zu names\n", what, t.elapsed(), model.names().size());
    };
    auto save = [&](const QString &name) {
        app.processEvents();
        const QImage shot = window.grab().toImage();
        if (!pictures.isEmpty()) shot.save(QDir(pictures).filePath(name + ".png"));
        std::set<QRgb> colors;
        for (int y = 0; y < shot.height(); y += 7) for (int x = 0; x < shot.width(); x += 7) colors.insert(shot.pixel(x, y));
        expect(colors.size() > 6, "a picture with something on it");
    };
    auto named = [&](const QString &name) { for (const auto &n : model.names()) if (n.text == name) return true; return false; };
    auto mouse = [&](QEvent::Type t, QPointF at, Qt::MouseButton button, Qt::MouseButtons held) {
        QMouseEvent e(t, at, map->mapToGlobal(at), button, held, Qt::NoModifier);
        app.sendEvent(map, &e);
    };
    auto press = [&](const QString &name) {
        for (auto *b : window.findChildren<QPushButton *>()) if (b->isVisible() && b->text().remove('&') == name) {
            if (window.childAt(b->mapTo(&window, b->rect().center())) != b) expect(false, "a button that is not covered");
            b->click();
            return;
        }
        expect(false, qPrintable("a button " + name));
    };
    auto *box = window.findChild<QLineEdit *>();
    auto *found = window.findChild<QListWidget *>();
    auto key = [&](QWidget *to, int code, const QString &text = {}) { QKeyEvent e(QEvent::KeyPress, code, Qt::NoModifier, text); app.sendEvent(to, &e); };
    auto look = [&](const QString &text) {
        box->clear();
        for (QChar c : text) key(box, 0, c);
        QElapsedTimer t;
        t.start();
        do { app.processEvents(QEventLoop::AllEvents, 20); QThread::msleep(1); } while (search.searching() && t.elapsed() < 30000);
        app.processEvents();
        printf("%s: %lld ms, %d found\n", qPrintable(text), t.elapsed(), found->count());
    };
    auto within = [&](QWidget *w) { return w->isVisible() && window.rect().contains(QRect(w->mapTo(&window, QPoint()), w->size())); };
    if (const QStringList v = view.split(','); v.size() >= 3) {          // and a fourth word: "layers", "places", "maps", or what to search for; and a fifth: go to the first
        model.show({v[0].toDouble(), v[1].toDouble()}, v[2].toDouble());
        if (v.size() > 3 && v[3] == "layers") press("Layers");
        else if (v.size() > 3 && v[3] == "places") { press("Saved Places"); printf("%d saved places\n", found->count()); }
        else if (v.size() > 3 && v[3] == "maps") {
            press("Maps…");
            auto *list = window.findChild<MapsWindow *>();
            QElapsedTimer t;
            t.start();
            while (t.elapsed() < 3000) app.processEvents(QEventLoop::AllEvents, 20);
            auto *tabs = list->findChild<QTabBar *>();
            for (int k = 0; k < tabs->count(); ++k) {
                tabs->setCurrentIndex(k);
                list->grab().toImage().save(QDir(pictures).filePath(QString("maps %1.png").arg(k)));
            }
        }
        else if (v.size() > 3) look(v[3]);
        if (v.size() > 4) key(box, Qt::Key_Return);
        wait("the view");
        save("view");
        app.exit(ok ? 0 : 1);
        return;
    }
    expect(opened && model.regions() >= 1, "maps are open");
    expect(window.palette().window().color().lightness() < 128, "a dark window");
    expect(window.screen()->availableGeometry().contains(window.frameGeometry()), "the window clear of the taskbar");
    wait("the world");
    save("world");
    expect(named("France") || named("Brazil") || named("Canada"), "names of countries");

    const om_point town{1.5218, 42.5075};
    model.show(town, 11);
    wait("a country");
    save("country");
    expect(named("Andorra la Vella"), "the name of the capital");
    model.show(town, 14);
    wait("a town");
    save("town");
    const om_point world = om_from_degrees(town.x, town.y);
    const QPointF at = model.toScreen(world), middle = QRectF(map->rect()).center();
    expect((at - middle).manhattanLength() < 2, "the town in the middle");
    mouse(QEvent::MouseButtonPress, middle, Qt::LeftButton, Qt::LeftButton);
    mouse(QEvent::MouseMove, middle + QPointF(120, 60), Qt::NoButton, Qt::LeftButton);
    mouse(QEvent::MouseButtonRelease, middle + QPointF(120, 60), Qt::LeftButton, Qt::NoButton);
    expect((model.toScreen(world) - middle - QPointF(120, 60)).manhattanLength() < 2, "a drag moves the map");
    wait("after a drag");
    const QPointF held = model.toScreen(world);
    QWheelEvent wheel(held, map->mapToGlobal(held), {}, {0, 240}, Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
    app.sendEvent(map, &wheel);
    wait("after the wheel");
    expect(std::abs(model.zoom() - 15) < .01 && (model.toScreen(world) - held).manhattanLength() < 2, "the wheel zooms around the pointer");
    save("streets");
    press("+");
    press("+");
    wait("two steps closer");
    expect(std::abs(model.zoom() - 17) < .01, "plus zooms in, and a second press is not lost");
    save("houses");
    press(QStringLiteral("−"));
    wait("a step back");
    expect(std::abs(model.zoom() - 16) < .01, "minus zooms out");
    for (int i = 0; i < 40; ++i) model.pan({i % 2 ? 300.0 : -900.0, 10});
    wait("far and fast");
    press("World");
    wait("the world again");
    expect(model.zoom() < 2.2, "World shows the world");
    model.show({-105.284, 40.013}, 14.6);
    wait("the foot of the mountains");
    auto symbols = [&](std::set<int> kinds) { int n = 0; for (const auto &l : model.names()) n += l.label.kind == OM_LABEL_SYMBOL && kinds.contains(int(l.label.symbol)); return n; };
    auto *panel = window.findChild<LayersPanel *>();
    expect(panel && !panel->isVisible(), "the panel of layers is closed");
    press("Layers");
    app.processEvents();
    expect(panel->isVisible() && QRect({}, map->size()).contains(panel->geometry()), "Layers opens it, all of it within the window");
    save("layers");
    expect(symbols({OM_SYMBOL_WATER, OM_SYMBOL_TOILETS}) && symbols({OM_SYMBOL_FUEL}), "outdoor places and fuel");
    expect(window.credits().contains("FEMA") && window.credits().contains("Mapterhorn"), "credits for what is laid on the map");
    const auto boxes = panel->findChildren<QCheckBox *>();
    expect(boxes.size() == 9, "a box for each layer");
    expect(symbols({OM_SYMBOL_THEATRE, OM_SYMBOL_GROCERY, OM_SYMBOL_SCHOOL}) == 0, "no shops from this far");
    for (auto *b : boxes) {
        expect(b->isChecked(), "every layer is on at first");
        panel->ensureWidgetVisible(b);                   // on a small screen it scrolls
        app.processEvents();
        const QPoint corner = b->mapTo(&window, QPoint(8, b->height() / 2));
        expect(window.childAt(corner) == b, "a box that is not covered");
        b->click();
    }
    wait("without layers");
    expect(!symbols({0, 1, 2, 3, 4, 5}) && !window.credits().contains("FEMA") && !window.credits().contains("Mapterhorn") && model.layers() == 0, "switched off");
    save("no layers");
    for (auto *b : boxes) b->click();
    wait("with layers again");
    expect(symbols({OM_SYMBOL_FUEL}), "and on again");
    QKeyEvent close(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    app.sendEvent(&window, &close);
    expect(!panel->isVisible(), "Esc closes the panel");
    model.show({-105.279, 40.0175}, 17.2);
    wait("a street with shops");
    save("shops");
    expect(symbols({OM_SYMBOL_RESTAURANT, OM_SYMBOL_CAFE}) > 3 && symbols({OM_SYMBOL_SHOP}) > 3 && symbols({OM_SYMBOL_BANK, OM_SYMBOL_HOTEL, OM_SYMBOL_POST}), "food, shops and services");
    for (const auto &n : model.names()) {
        const QPointF on = model.toScreen(n.label.at);
        if (n.label.kind != OM_LABEL_SYMBOL || n.text.isEmpty() || window.childAt(map->mapTo(&window, on.toPoint())) != map) continue;
        const QString name = n.text;
        mouse(QEvent::MouseButtonPress, on, Qt::LeftButton, Qt::LeftButton);
        mouse(QEvent::MouseButtonRelease, on, Qt::LeftButton, Qt::NoButton);
        expect(places.state() == PlacesModel::Looking && places.spot().title == name && !places.spot().caption.isEmpty(), "a click on a symbol says what it is");
        save("symbol");
        break;
    }
    expect(places.state() == PlacesModel::Looking, "there was one to click");
    places.close();

    // The size of the text on the map
    const auto sized = [&](const QString &text) { for (auto *b : window.findChildren<QPushButton *>()) if (b->text() == text) return b; return static_cast<QPushButton *>(nullptr); };
    const auto sizes = [&](bool symbol) { float most = 0; for (const auto &n : model.names()) if ((n.label.kind == OM_LABEL_SYMBOL) == symbol) most = std::max(most, n.label.size); return most; };
    model.show({-105.279, 40.0175}, 15.5);
    wait("text of the usual size");
    const float usual = sizes(false), signs = sizes(true);
    const size_t many = model.names().size();
    save("text 100");
    expect(model.textSize() == 100 && usual > 0, "the usual size at first");
    for (int i = 0; i < 5; ++i) if (sized("A+")->isEnabled()) press("A+");
    wait("large text");
    save("text 200");
    expect(model.textSize() == 200 && !sized("A+")->isEnabled() && sized("A−")->isEnabled(), "A+ up to twice the size");
    expect(std::abs(sizes(false) - 2 * usual) < .1 && sizes(true) == signs && model.names().size() < many, "names are twice as large, symbols as before");
    expect(settings.number("text", 0, 0, 999) == 200, "the size is remembered");
    model.setTextSize(100);
    { TextSize again(model, settings); }
    expect(model.textSize() == 200, "and used the next time");
    for (int i = 0; i < 9; ++i) if (sized("A−")->isEnabled()) press("A−");
    wait("small text");
    save("text 80");
    expect(model.textSize() == 80 && !sized("A−")->isEnabled() && settings.number("text", 0, 0, 999) == 80, "A− down to a little less than usual");
    press("A+");
    expect(model.textSize() == 100, "and back");
    model.show({179.9, 52}, 4);
    wait("across the 180th meridian");
    save("meridian");

    // Search
    model.show({1.6, 42.55}, 10);
    look("andorra la v");
    expect(found->count() >= 1 && found->item(0)->text() == "Andorra la Vella" && within(found), "a town is found by its beginning");
    save("found");
    key(box, Qt::Key_Return);
    wait("the town that was found");
    expect(std::abs(model.center().x - 1.5218) < .02 && std::abs(model.zoom() - 11) < .01 && !found->isVisible(), "Enter goes to the first");
    expect(places.state() == PlacesModel::Looking && places.spot().title == "Andorra la Vella", "and shows its card");
    save("card");
    press(QStringLiteral("Save Place…"));
    app.processEvents();
    auto edits = window.findChildren<QLineEdit *>();
    auto *name = edits.size() == 2 ? edits[1] : box;
    expect(name != box && within(name) && name->text() == "Andorra la Vella", "a form with the name filled in");
    name->setText("  Holiday \n 2027 ");
    save("form");
    press("Save");
    expect(places.saved().size() == 1 && places.saved()[0].title == "Holiday 2027" && places.state() == PlacesModel::Looking, "it is saved");
    save("saved");
    press("Remove");
    expect(places.saved().empty(), "and removed");
    app.processEvents();
    press("Undo");
    expect(places.saved().size() == 1, "and back again");
    key(map, Qt::Key_Escape);
    expect(places.state() == PlacesModel::Nothing, "Esc closes the card");
    const QPointF star = model.toScreen(om_from_degrees(places.saved()[0].at.x, places.saved()[0].at.y));
    mouse(QEvent::MouseButtonPress, star, Qt::LeftButton, Qt::LeftButton);
    mouse(QEvent::MouseButtonRelease, star, Qt::LeftButton, Qt::NoButton);
    expect(places.savedOne(), "a click on the star opens it");
    emit map->saving({1.53, 42.51});
    app.processEvents();
    expect(places.state() == PlacesModel::Editing && !places.savedOne(), "any spot can be saved");
    press("Cancel");
    expect(places.state() == PlacesModel::Nothing && places.saved().size() == 1, "or not");
    press("Saved Places");
    app.processEvents();
    expect(found->count() == 1 && within(found), "the list of saved places");
    save("places");
    emit found->itemClicked(found->item(0));
    expect(places.savedOne() && !found->isVisible(), "one of them is shown");
    look("42.5, 1.5");
    key(box, Qt::Key_Return);
    expect(std::abs(model.center().x - 1.5) < 1e-3 && std::abs(model.center().y - 42.5) < 1e-3, "coordinates are gone to");
    look("holiday");
    expect(found->count() >= 1 && found->item(0)->text() == "Holiday 2027", "saved places are found by name");
    look("qqqqxyzz");
    expect(found->count() == 0 && search.note() == "Nothing found", "nothing, and it says so");
    save("nothing");
    look("1500 pearl st boulder");
    expect(found->count() >= 1 && found->item(0)->text().contains("Pearl"), "an address");
    key(box, Qt::Key_Escape);
    expect(box->text().isEmpty() && !found->isVisible(), "Esc empties the box");
    while (window.findChild<SearchPanel *>()->back()) {}

    const QRect before = window.geometry();
    QKeyEvent full(QEvent::KeyPress, Qt::Key_F11, Qt::NoModifier);
    app.sendEvent(&window, &full);
    app.processEvents();
    expect(window.isFullScreen(), "F11 fills the screen");
    QKeyEvent leave(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    app.sendEvent(&window, &leave);
    app.processEvents();
    const QRect after = window.geometry();
    expect(!window.isFullScreen() && after == before, "Esc leaves it");
    if (after != before) fprintf(stderr, "  %d %d %d %d, not %d %d %d %d\n", after.x(), after.y(), after.width(), after.height(), before.x(), before.y(), before.width(), before.height());

    press("Maps…");
    auto *list = window.findChild<MapsWindow *>();
    expect(list && list->isVisible(), "the list of maps");
    if (list) {
        auto until = [&](auto done, const char *what) { QElapsedTimer t; t.start(); while (!done() && t.elapsed() < 20000) app.processEvents(QEventLoop::AllEvents, 20); app.processEvents(); expect(done(), what); };
        auto *table = list->findChild<QTableView *>();
        auto button = [&](const QString &start) -> QPushButton * { for (auto *b : list->findChildren<QPushButton *>()) if (b->isVisible() && b->text().remove('&').startsWith(start)) return b; return nullptr; };
        auto says = [&](const QString &text) { for (auto *l : list->findChildren<QLabel *>()) if (l->isVisible() && l->text().contains(text)) return true; return false; };
        auto shot = [&](const QString &name) { app.processEvents(); if (!pictures.isEmpty()) list->grab().toImage().save(QDir(pictures).filePath(name + ".png")); };
        until([&] { return button("Check for Newer Versions") && button("Check for Newer Versions")->isEnabled(); }, "the maps are looked through");
        expect(list->screen()->availableGeometry().contains(list->frameGeometry()), "the list clear of the taskbar");
        expect(table->model()->rowCount() == om_offer_count() && says("3 of 540 maps") && says("free"), "all maps, and which are here");
        expect(button("Download") && !button("Download")->isEnabled(), "nothing chosen, nothing to download");
        for (auto *b : list->findChildren<QPushButton *>()) if (b->isVisible()) expect(b->width() >= b->sizeHint().width() && list->rect().contains(QRect(b->mapTo(list, QPoint()), b->size())), "the buttons whole");
        shot("maps");
        auto *find = list->findChild<QLineEdit *>();
        find->setText("andor");
        expect(table->model()->rowCount() == 1 && table->model()->index(0, 1).data().toString().startsWith("Yes"), "Andorra is found, and is here");
        table->selectRow(0);
        expect(button("Update 1 Map (") && button("Update 1 Map (")->isEnabled(), "it can be updated");
        find->setText("united states");
        table->selectAll();
        expect(table->model()->rowCount() > 45 && button("Download") && button("Download")->text().contains("GB"), "several at once, and how much that is");
        shot("maps chosen");
        find->clear();
        table->clearSelection();
        auto *tabs = list->findChild<QTabBar *>();
        expect(tabs && tabs->count() == 4 && tabs->isVisible(), "a tab for each kind");
        const std::pair<const char *, const char *> kinds[] = {{"maps places", "House numbers"}, {"maps terrain", "Hill shading"}, {"maps lands", "Flood zones"}};
        for (int k = 1; k < tabs->count(); ++k) {
            tabs->setCurrentIndex(k);
            find->setText("colorado");
            table->selectRow(0);
            expect(table->model()->rowCount() == 1 && table->model()->index(0, 1).data().toString().startsWith("Yes") && button("Update 1 Region (") && button("Update 1 Region (")->isEnabled(), "Colorado has all of it");
            find->setText("alabama");
            table->selectRow(0);
            expect(table->model()->rowCount() == 1 && table->model()->index(0, 3).data().toString() == "Get its map first" && !button("Download")->isEnabled(), "Alabama needs its map first");
            find->clear();
            table->clearSelection();
            expect(says(kinds[k - 1].second) && says(k == 3 ? "for 1 of 52 regions" : "for 1 of 5"), "what it is, and how many have it");
            shot(kinds[k - 1].first);
        }
        tabs->setCurrentIndex(0);
        button("Check for Newer Versions")->click();
        until([&] { return says("6 files could not be checked"); }, "no connection, and it says so");
        shot("maps offline");
        list->close();
    }

    window.openMaps(QDir(maps).filePath("nothing here"));
    QElapsedTimer t;
    t.start();
    while (model.regions() && t.elapsed() < 5000) app.processEvents(QEventLoop::AllEvents, 20);
    wait("no maps");
    bool offered = false;
    for (auto *b : window.findChildren<QPushButton *>()) offered |= b->isVisible() && b->text().contains("Choose Map Folder");
    look("andorra");
    expect(search.note() == "There are no maps to search", "searching without maps says why");
    key(box, Qt::Key_Escape);
    expect(offered, "without maps, a button to choose the folder");
    press("Download Maps…");
    expect(list && list->isVisible(), "and one to download some");
    if (list) list->close();
    save("empty");
    window.close();
    app.exit(ok ? 0 : 1);
}

void checkWindow(QApplication &app, MainWindow &window, MapModel &model, SearchModel &search, PlacesModel &places, Settings &settings, const QString &maps, const QString &pictures, const QString &view) {
    QObject::connect(&model, &MapModel::opened, &window, [&app, &window, &model, &search, &places, &settings, maps, pictures, view](bool ok) {
        QTimer::singleShot(0, &window, [&app, &window, &model, &search, &places, &settings, maps, pictures, view, ok] { check(app, window, model, search, places, settings, ok, maps, pictures, view); });
    }, Qt::SingleShotConnection);
}
