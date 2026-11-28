#ifndef CONNECTIONPAGE_H
#define CONNECTIONPAGE_H

#include <QWidget>

#include "MovieRecommendationSystem.h"

class QHBoxLayout;
class QLabel;
class QScrollArea;
class MoviePicker;

// Connections tab: pick two movies and see the shortest chain of
// "shares an actor / genre with" links between them (Graph + BFS).
class ConnectionPage : public QWidget {
    Q_OBJECT
public:
    explicit ConnectionPage(MovieRecommendationSystem& system, QWidget* parent = nullptr);

    void reloadMovieList();      // refill both drop-downs (after catalogue edits)
    void clearResult();

signals:
    void movieClicked(int movieId);

private slots:
    void onFindClicked();
    void onSwapClicked();

private:
    void clearPath();

    MovieRecommendationSystem& sys;
    MoviePicker* fromPicker;
    MoviePicker* toPicker;
    QLabel* statusLabel;
    QLabel* resultLabel;
    QScrollArea* pathArea;
    QWidget* pathContent;
    QHBoxLayout* pathLayout;
};

#endif
