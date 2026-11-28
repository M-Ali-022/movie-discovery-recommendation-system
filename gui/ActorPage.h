#ifndef ACTORPAGE_H
#define ACTORPAGE_H

#include <QStringList>
#include <QWidget>

#include "MovieRecommendationSystem.h"

class QCompleter;
class QLabel;
class QLineEdit;
class QStringListModel;
class MovieGrid;

// Actors tab: type an actor and see every movie they appear in, oldest first.
// The lookup uses the hash table (actor name -> movie IDs); the list is then
// ordered with Merge Sort by year.
class ActorPage : public QWidget {
    Q_OBJECT
public:
    explicit ActorPage(MovieRecommendationSystem& system, QWidget* parent = nullptr);

    void reloadActors();             // rebuild the name suggestions (after catalogue edits)
    void clearResult();
    void showActor(const QString& name);

signals:
    void movieClicked(int movieId);

private slots:
    void onSearch();

private:
    MovieRecommendationSystem& sys;
    QStringList actorNames;          // every distinct actor, A-Z (used for suggestions only)
    QStringListModel* suggestionModel;
    QLineEdit* nameEdit;
    QLabel* statusLabel;
    QLabel* resultsTitle;
    MovieGrid* grid;
};

#endif
