#include "MovieGrid.h"
#include "GuiHelpers.h"
#include "PosterLoader.h"

#include <QGridLayout>
#include <QLabel>
#include <QScrollBar>

static const int GRID_SPACING = 16;

MovieGrid::MovieGrid(QWidget* parent) : QScrollArea(parent), columns(0) {
    setWidgetResizable(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    content = new QWidget();
    content->setObjectName("transparent");
    grid = new QGridLayout(content);
    grid->setContentsMargins(4, 4, 4, 4);
    grid->setHorizontalSpacing(GRID_SPACING);
    grid->setVerticalSpacing(22);
    grid->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    setWidget(content);

    messageLabel = new QLabel(content);
    messageLabel->setObjectName("subtitle");
    messageLabel->setWordWrap(true);
    messageLabel->hide();
}

int MovieGrid::computeColumns() const {
    int available = viewport()->width() - 8;
    int count = (available + GRID_SPACING) / (POSTER_WIDTH + GRID_SPACING);
    return count < 1 ? 1 : count;
}

// Removes every item from the layout WITHOUT deleting the widgets.
void MovieGrid::takeAllLayoutItems() {
    while (QLayoutItem* item = grid->takeAt(0)) {
        delete item;
    }
}

void MovieGrid::deleteCards() {
    takeAllLayoutItems();
    // A card can be deleted while its own click is still being handled (clicking a card opens a
    // window; when that window closes, the lists are redrawn). Deleting it on the spot would
    // crash, so each card is hidden and detached now and freed once the event has finished.
    for (int i = 0; i < cards.size(); i++) {
        cards[i]->hide();
        cards[i]->setParent(nullptr);
        cards[i]->deleteLater();
    }
    cards.clear();
}

void MovieGrid::relayout() {
    columns = computeColumns();
    takeAllLayoutItems();
    for (int c = 0; c < 30; c++) grid->setColumnStretch(c, 0);
    for (int i = 0; i < cards.size(); i++) {
        grid->addWidget(cards[i], i / columns, i % columns);
        cards[i]->show();
    }
    grid->setColumnStretch(columns, 1);   // spare space goes to the right of the cards
}

void MovieGrid::setMovies(const MovieRecommendationSystem& system, const int* ids, int count,
                          const QStringList& extraLines) {
    deleteCards();
    messageLabel->hide();

    for (int i = 0; i < count; i++) {
        const Movie* movie = system.getMovie(ids[i]);
        if (movie == nullptr) continue;
        PosterCard* card = new PosterCard(movie->id, qs(movie->title), firstGenre(*movie),
                                          movie->rating, subtitleFor(*movie),
                                          extraLines.value(i), content,
                                          PosterLoader::imdbIdFromLink(qs(movie->imdbLink)));
        connect(card, &PosterCard::clicked, this, &MovieGrid::movieClicked);
        cards.append(card);
    }

    if (cards.isEmpty()) {
        setMessage(QStringLiteral("No movies to show."));
        return;
    }
    relayout();
    verticalScrollBar()->setValue(0);
}

void MovieGrid::setMessage(const QString& text) {
    deleteCards();
    messageLabel->setText(text);
    grid->addWidget(messageLabel, 0, 0);
    messageLabel->show();
}

void MovieGrid::resizeEvent(QResizeEvent* event) {
    QScrollArea::resizeEvent(event);
    if (!cards.isEmpty() && computeColumns() != columns) relayout();
}
