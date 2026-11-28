#ifndef BROWSEPAGE_H
#define BROWSEPAGE_H

#include <QWidget>

#include "MovieRecommendationSystem.h"

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class MovieGrid;

// Browse screen: search by title / actor / genre / year / rating range,
// sort the results, and open a movie by clicking its card.
class BrowsePage : public QWidget {
    Q_OBJECT
public:
    explicit BrowsePage(MovieRecommendationSystem& system, QWidget* parent = nullptr);
    ~BrowsePage();

    void reloadGenres();   // refill the genre drop-down (call after catalogue edits)
    void showEverything(); // all movies, best rated first

signals:
    void movieClicked(int movieId);

private slots:
    void onSearch();
    void onSortChanged();
    void onShowMore();

private:
    void applySortToCurrent();
    void showResults();

    MovieRecommendationSystem& sys;
    ResultList* current;          // the latest search results (owned)
    int visibleLimit;             // how many cards are shown right now

    QComboBox* modeCombo;
    QStackedWidget* inputStack;
    QLineEdit* textEdit;
    QComboBox* genreCombo;
    QSpinBox* yearSpin;
    QDoubleSpinBox* minRatingSpin;
    QDoubleSpinBox* maxRatingSpin;
    QComboBox* sortCombo;
    QLabel* resultsLabel;
    MovieGrid* grid;
    QPushButton* moreButton;
};

#endif
