#ifndef MOVIEDETAILSDIALOG_H
#define MOVIEDETAILSDIALOG_H

#include <QDialog>

#include "MovieRecommendationSystem.h"

class QLabel;
class QPushButton;

// Pop-up with the full record of one movie and buttons for the user's lists.
class MovieDetailsDialog : public QDialog {
    Q_OBJECT
public:
    MovieDetailsDialog(MovieRecommendationSystem& system, int movieId, QWidget* parent = nullptr);

signals:
    void similarRequested(int movieId);   // "Find similar movies" was pressed
    void listsChanged();                  // watchlist or favourites changed

private slots:
    void toggleWatchlist();
    void toggleFavourite();

private:
    void refreshButtons();

    MovieRecommendationSystem& sys;
    int id;
    QPushButton* watchButton;
    QPushButton* favouriteButton;
    QLabel* statusLabel;
};

#endif
