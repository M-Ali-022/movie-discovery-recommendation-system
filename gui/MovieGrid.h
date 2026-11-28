#ifndef MOVIEGRID_H
#define MOVIEGRID_H

#include <QList>
#include <QScrollArea>
#include <QStringList>

#include "MovieRecommendationSystem.h"
#include "PosterArt.h"

class QGridLayout;
class QLabel;

// A scrolling grid of poster cards. The number of columns adapts to the
// window width. Used by every screen that lists movies.
class MovieGrid : public QScrollArea {
    Q_OBJECT
public:
    explicit MovieGrid(QWidget* parent = nullptr);

    // Shows `count` movies. extraLines[i] (optional) is an extra caption for card i.
    void setMovies(const MovieRecommendationSystem& system, const int* ids, int count,
                   const QStringList& extraLines = QStringList());
    // Removes all cards and shows a short message instead (e.g. "No results").
    void setMessage(const QString& text);

signals:
    void movieClicked(int movieId);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    QWidget* content;
    QGridLayout* grid;
    QLabel* messageLabel;
    QList<PosterCard*> cards;
    int columns;

    int computeColumns() const;
    void takeAllLayoutItems();
    void deleteCards();
    void relayout();
};

#endif
