#pragma once
#include "saved_places.hpp"
#include "search_model.hpp"

// The one spot that is looked at, and the places that are saved. Removing one can be taken back until something else is looked at.
class PlacesModel final : public QObject {
    Q_OBJECT
public:
    enum State { Nothing, Looking, Editing, Removed };
    explicit PlacesModel(const QString &file, QObject *parent = nullptr);

    void import(const QString &file);                    // from Offline Maps
    std::vector<Spot> saved() const;                     // by name
    const SavedPlace *savedOne() const { return places_.find(spot_.saved); }      // the one that is looked at, if it is one of them
    State state() const { return state_; }
    const Spot &spot() const { return spot_; }
    QString trouble() const { return places_.trouble(); }

    void look(const Spot &spot);
    void look(qint64 saved);
    void begin(const Spot &spot);                        // to save it under a name yet to be given
    void edit();
    void cancel();
    bool save(const QString &name, const QString &note);
    void remove();
    void undo();
    void close();
signals:
    void changed();
private:
    static Spot spotOf(const SavedPlace &p);
    void turn(State state) { state_ = state; emit changed(); }
    SavedPlaces places_;
    State state_ = Nothing;
    Spot spot_;
    SavedPlace gone_;
    bool new_ = false;                                   // the spot was only chosen to be saved
};
