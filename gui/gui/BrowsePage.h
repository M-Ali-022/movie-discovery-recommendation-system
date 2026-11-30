#ifndef BROWSEPAGE_H
#define BROWSEPAGE_H

#include <QStringList>
#include <QWidget>

#include "MovieRecommendationSystem.h"

class QCompleter;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QStringListModel;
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
    void reloadSuggestions(); // rebuild the typing suggestions (call after catalogue edits)

signals:
    void movieClicked(int movieId);

private slots:
    void onSearch();
    void onSortChanged();
    void onShowMore();

private:
    void applySortToCurrent();
    void useSuggestionsFor(int mode);
    void showResults();

    MovieRecommendationSystem& sys;
    ResultList* current;          // the latest search results (owned)
    int visibleLimit;             // how many cards are shown right now

    QComboBox* modeCombo;
    QStackedWidget* inputStack;
    QLineEdit* textEdit;
    QStringList titleNames;           // suggestions while searching by title
    QStringList actorNames;           // suggestions while searching by actor
    QStringListModel* suggestionModel;
    QCompleter* completer;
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
