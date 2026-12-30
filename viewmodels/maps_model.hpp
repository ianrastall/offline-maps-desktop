#pragma once
#include "downloads.hpp"
#include <QAbstractTableModel>
#include <QStringList>
#include <QThreadPool>
#include <atomic>
#include <deque>
#include <memory>

// All that can be had for each region, first the maps and then what goes with them: what is here, and what is being downloaded.
// One is downloaded at a time.
class MapsModel final : public QAbstractTableModel {
    Q_OBJECT
public:
    enum Column { Name, Here, Size, State, Columns };
    enum Role { SortRole = Qt::UserRole, IsHereRole, IsNewerRole, KindRole };
    // `own`: where maps go if no folder was ever chosen. `old`: what was replaced and is still to be removed: "us-co" for a map,
    // "us-co/extras" and so on for the rest.
    MapsModel(const QString &own, const QStringList &old, const Downloads::Settings &how = {}, QObject *parent = nullptr);
    ~MapsModel() override;

    void use(const QString &folder);                     // looks through it in the background
    QString folder() const { return folder_.isEmpty() ? own_ : folder_; }
    bool ready() const { return ready_; }
    bool reachable() const;                              // the disk is there
    qint64 free() const;

    void get(const std::vector<int> &rows);              // or update; those that are waiting already stay where they are
    void check();                                        // for newer versions of all that is here
    void stop();                                         // whatever is running or waiting
    void tidy();                                         // removes the maps before, once nobody has them open
    QStringList old() const { return old_; }

    bool loading() const { return now_ >= 0; }
    bool checking() const { return checking_; }
    bool busy() const { return loading() || checking_; }
    QString doing() const;                               // what is going on, or how it ended
    int permille() const { return permille_; }           // -1: unknown
    int all(om_kind kind) const;
    int here(om_kind kind) const;
    int newer(om_kind kind) const;
    static QString title(om_kind kind);                  // "Terrain"
    qint64 bytes(int row) const;                         // to download
    bool canGet(int row) const;

    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : int(rows_.size()); }
    int columnCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : Columns; }
    QVariant data(const QModelIndex &index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
signals:
    void changed();
    void installed(const om_offer &offer);
    void oldChanged();
private:
    struct Row {
        om_offer offer;
        om_kind kind;
        int map;                                         // the row of its map
        QString name;
        std::optional<Installed> here;
        std::optional<Remote> newer;
        Begun begun;
        bool same = false, waiting = false;
        QString trouble;                                 // what went wrong the last time
    };
    void next();
    void finished(int row, const Outcome &o);
    void touch(int row);
    void say(const QString &text) { said_ = text; emit changed(); }
    static QString explain(const Outcome &o, const QString &server);
    QString nameOf(int row) const;                       // with what it is, unless it is the map
    Wanted wanted(int row) const;

    std::vector<Row> rows_;
    const QString own_;
    QString folder_, said_;
    QStringList old_;
    const Downloads downloads_;
    QThreadPool pool_;                                   // one thread: one thing after another
    QThreadPool quick_;                                  // for looking at the disk meanwhile
    using Flag = std::shared_ptr<std::atomic<bool>>;
    Flag stop_;
    std::deque<int> waiting_;
    int now_ = -1, permille_ = -1, turn_ = 0, done_ = 0, failed_ = 0, checked_ = 0;
    bool ready_ = false, checking_ = false;
    Downloads::Step step_ = Downloads::Asking;
    qint64 got_ = 0, all_ = 0;
};
QString sizeText(qint64 bytes);
