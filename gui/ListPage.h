#ifndef LISTPAGE_H
#define LISTPAGE_H

#include <QWidget>

#include "MovieRecommendationSystem.h"

class QLabel;
class MovieGrid;

// One screen for the user's personal movie lists. The same class is used for
// three tabs, only the data and the wording differ:
//   Watchlist       - Linked List (add / remove anywhere)
//   Favourites      - Linked List
//   RecentlyViewed  - Stack (newest on top, keeps the latest 10)
class ListPage : public QWidget {
    Q_OBJECT
public:
    enum Kind { Watchlist, Favourites, RecentlyViewed };

    ListPage(MovieRecommendationSystem& system, Kind kind, QWidget* parent = nullptr);

    // Re-reads the list from the signed-in user's profile and redraws the cards.
    void refresh();

signals:
    void movieClicked(int movieId);

private:
    MovieRecommendationSystem& sys;
    Kind kind;
    QLabel* countLabel;
    MovieGrid* grid;
};

#endif
