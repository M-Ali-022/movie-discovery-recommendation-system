#include "ListPage.h"
#include "GuiHelpers.h"
#include "MovieGrid.h"

#include <QLabel>
#include <QVBoxLayout>

ListPage::ListPage(MovieRecommendationSystem& system, Kind listKind, QWidget* parent)
    : QWidget(parent), sys(system), kind(listKind) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 12);
    layout->setSpacing(12);

    QString title, subtitleText;
    if (kind == Watchlist) {
        title = QStringLiteral("My Watchlist");
        subtitleText = QStringLiteral("Movies you plan to watch. Open a card to remove it or add more.");
    } else if (kind == Favourites) {
        title = QStringLiteral("My Favourites");
        subtitleText = QStringLiteral("Movies you love. They also power \"Recommend from my favourites\" on the Home tab.");
    } else {
        title = QStringLiteral("Recently Viewed");
        subtitleText = QStringLiteral("The movies you opened most recently, newest first (each movie is shown once).");
    }

    QLabel* heading = new QLabel(title, this);
    heading->setObjectName("heading");
    layout->addWidget(heading);

    QLabel* subtitle = new QLabel(subtitleText, this);
    subtitle->setObjectName("subtitle");
    subtitle->setWordWrap(true);
    layout->addWidget(subtitle);

    countLabel = new QLabel(this);
    countLabel->setObjectName("sectionTitle");
    layout->addWidget(countLabel);

    grid = new MovieGrid(this);
    layout->addWidget(grid, 1);
    connect(grid, &MovieGrid::movieClicked, this, &ListPage::movieClicked);

    refresh();
}

void ListPage::refresh() {
    if (!sys.hasCurrentUser()) {
        countLabel->clear();
        grid->setMessage(QStringLiteral("Choose a profile first."));
        return;
    }

    ResultList list(sys.getMovieSlotCount());
    if (kind == Watchlist) sys.getWatchlist(list);
    else if (kind == Favourites) sys.getFavourites(list);
    else sys.getRecentlyViewed(list);

    // The history stack records every time a movie is opened; the screen shows each movie once,
    // at the position of its most recent view (list is newest first).
    if (kind == RecentlyViewed) {
        int kept = 0;
        for (int i = 0; i < list.count; i++) {
            bool seen = false;
            for (int j = 0; j < kept && !seen; j++) seen = (list.ids[j] == list.ids[i]);
            if (!seen) list.ids[kept++] = list.ids[i];
        }
        list.count = kept;
    }

    if (list.count == 0) {
        countLabel->setText(QStringLiteral("0 movies"));
        if (kind == Watchlist) {
            grid->setMessage(QStringLiteral("Your watchlist is empty. Open any movie and press \"+ Add to Watchlist\"."));
        } else if (kind == Favourites) {
            grid->setMessage(QStringLiteral("No favourites yet. Open a movie and press \"Add to Favourites\"."));
        } else {
            grid->setMessage(QStringLiteral("Nothing viewed yet. Movies you open will appear here."));
        }
        return;
    }

    countLabel->setText(QString::number(list.count) + (list.count == 1 ? QStringLiteral(" movie") : QStringLiteral(" movies")));

    QStringList extras;
    if (kind == RecentlyViewed) {
        for (int i = 0; i < list.count; i++) {
            extras.append(i == 0 ? QStringLiteral("Viewed most recently") : QString());
        }
    }
    grid->setMovies(sys, list.ids, list.count, extras);
}
