#pragma once
#include "downloads.hpp"
#include <QAbstractTableModel>
#include <QStringList>
#include <QThreadPool>
#include <atomic>
#include <deque>
#include <memory>

// All maps that can be had: which of them are here, and which are being downloaded. One is downloaded at a time.
class MapsModel final : public QAbstractTableModel {
    Q_OBJECT
public:
    enum Column { Name, Here, Size, State, Columns };
    enum Role { SortRole = Qt::UserRole, IsHereRole, IsNewerRole };
    // `own`: where maps go if no folder was ever chosen. `old`: the regions whose maps before are still to be removed.
    MapsModel(const QString &own, const QStringList &old, const Downloads::Settings &how = {}, QObject *parent = nullptr);
    ~MapsModel() override;

    void use(const QString &folder);                     // looks through it in the background
    QString folder() const { return folder_.isEmpty() ? own_ : folder_; }
    bool ready() const { return ready_; }
    bool reachable() const;                              // the disk is there
    qint64 free() const;

    void get(const std::vector<int> &rows);              // or update; those that are waiting already stay where they are
    void check();                                        // for newer maps, of those that are here
    void stop();                                         // whatever is running or waiting
    void tidy();                                         // removes the maps before, once nobody has them open
    QStringList old() const { return old_; }

    bool loading() const { return now_ >= 0; }
    bool checking() const { return checking_; }
    bool busy() const { return loading() || checking_; }
    QString doing() const;                               // what is going on, or how it ended
    int permille() const { return permille_; }           // -1: unknown
    int here() const;
    int newer() const;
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
