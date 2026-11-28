#ifndef HOMEPAGE_H
#define HOMEPAGE_H

#include <QWidget>

#include "MovieRecommendationSystem.h"

class QComboBox;
class QLabel;
class MovieGrid;

// Home screen: pick a movie you liked, get similar movies (graph + BFS).
class HomePage : public QWidget {
    Q_OBJECT
public:
    explicit HomePage(MovieRecommendationSystem& system, QWidget* parent = nullptr);

    void reloadMovieList();            // refill the drop-down from the catalogue
    void resetResults();               // clear the grid (e.g. after switching profile)
    void recommendFor(int movieId);    // select this movie and show its recommendations

signals:
    void movieClicked(int movieId);

private slots:
    void onRecommendClicked();
    void onFavouritesClicked();

private:
    MovieRecommendationSystem& sys;
    QComboBox* movieCombo;
    QLabel* statusLabel;
    QLabel* resultsTitle;
    MovieGrid* grid;
};

#endif
