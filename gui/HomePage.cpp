#include "HomePage.h"
#include "GuiHelpers.h"
#include "MovieGrid.h"

#include <QComboBox>
#include <QCompleter>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

static const int MAX_RECOMMENDATIONS = 24;

// "2 shared actors . 1 shared genre"
static QString sharedText(const Recommendation& rec) {
    QString text;
    if (rec.sharedActorCount > 0) {
        text += QStringLiteral("%1 shared actor%2").arg(rec.sharedActorCount).arg(plural(rec.sharedActorCount));
    }
    if (rec.sharedGenreCount > 0) {
        if (!text.isEmpty()) text += bullet();
        text += QStringLiteral("%1 shared genre%2").arg(rec.sharedGenreCount).arg(plural(rec.sharedGenreCount));
    }
    return text;
}

HomePage::HomePage(MovieRecommendationSystem& system, QWidget* parent)
    : QWidget(parent), sys(system) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 12);
    layout->setSpacing(12);

    QLabel* heading = new QLabel(QStringLiteral("Find your next favourite movie."), this);
    heading->setObjectName("heading");
    layout->addWidget(heading);

    QLabel* subtitle = new QLabel(QStringLiteral("Choose a movie you enjoyed. We'll find similar movies for you."), this);
    subtitle->setObjectName("subtitle");
    layout->addWidget(subtitle);

    // Panel with the movie picker.
    QFrame* panel = new QFrame(this);
    panel->setObjectName("panel");
    panel->setMaximumWidth(760);
    QVBoxLayout* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(16, 16, 16, 16);
    panelLayout->setSpacing(10);

    QLabel* selectLabel = new QLabel(QStringLiteral("Select a movie"), panel);
    panelLayout->addWidget(selectLabel);

    // Editable drop-down: type to filter, or open the list.
    movieCombo = new QComboBox(panel);
    movieCombo->setEditable(true);
    movieCombo->setInsertPolicy(QComboBox::NoInsert);
    movieCombo->setMaxVisibleItems(12);
    QCompleter* completer = new QCompleter(movieCombo->model(), movieCombo);
    completer->setFilterMode(Qt::MatchContains);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    movieCombo->setCompleter(completer);
    panelLayout->addWidget(movieCombo);

    QPushButton* recommendButton = new QPushButton(QStringLiteral("RECOMMEND MOVIES"), panel);
    recommendButton->setProperty("role", "primary");
    recommendButton->setMinimumHeight(44);
    recommendButton->setCursor(Qt::PointingHandCursor);
    panelLayout->addWidget(recommendButton);

    QPushButton* favouritesButton = new QPushButton(QStringLiteral("RECOMMEND FROM MY FAVOURITES"), panel);
    favouritesButton->setMinimumHeight(38);
    favouritesButton->setCursor(Qt::PointingHandCursor);
    panelLayout->addWidget(favouritesButton);

    statusLabel = new QLabel(panel);
    statusLabel->setObjectName("subtitle");
    statusLabel->setWordWrap(true);
    panelLayout->addWidget(statusLabel);

    layout->addWidget(panel);

    resultsTitle = new QLabel(QStringLiteral("Recommended for you"), this);
    resultsTitle->setObjectName("sectionTitle");
    layout->addWidget(resultsTitle);

    grid = new MovieGrid(this);
    layout->addWidget(grid, 1);

    connect(recommendButton, &QPushButton::clicked, this, &HomePage::onRecommendClicked);
    connect(favouritesButton, &QPushButton::clicked, this, &HomePage::onFavouritesClicked);
    connect(grid, &MovieGrid::movieClicked, this, &HomePage::movieClicked);

    reloadMovieList();
    resetResults();
}

void HomePage::reloadMovieList() {
    movieCombo->clear();
    ResultList all(sys.getMovieSlotCount());
    sys.getSortedMovies(MovieSortField::TITLE, false, all);   // Merge Sort, A-Z
    for (int i = 0; i < all.count; i++) {
        const Movie* movie = sys.getMovie(all.ids[i]);
        if (movie != nullptr) movieCombo->addItem(titleWithYear(*movie), all.ids[i]);
    }
    movieCombo->setCurrentIndex(-1);
    movieCombo->lineEdit()->setPlaceholderText(QStringLiteral("Type or choose a movie..."));
}

void HomePage::resetResults() {
    statusLabel->clear();
    resultsTitle->setText(QStringLiteral("Recommended for you"));
    grid->setMessage(QStringLiteral("Pick a movie above to see similar titles."));
}

void HomePage::recommendFor(int movieId) {
    int index = movieCombo->findData(movieId);
    if (index < 0) return;
    movieCombo->setCurrentIndex(index);
    onRecommendClicked();
}

void HomePage::onRecommendClicked() {
    // Find the movie that matches the text in the box (case-insensitive).
    int index = movieCombo->findText(movieCombo->currentText().trimmed(), Qt::MatchFixedString);
    if (index < 0) {
        statusLabel->setText(QStringLiteral("Please pick a movie from the list."));
        return;
    }
    int movieId = movieCombo->itemData(index).toInt();
    const Movie* chosen = sys.getMovie(movieId);
    if (chosen == nullptr) {
        statusLabel->setText(QStringLiteral("That movie no longer exists."));
        return;
    }

    Recommendation recs[MAX_RECOMMENDATIONS];
    int ids[MAX_RECOMMENDATIONS];
    int count = sys.getRecommendations(movieId, recs, MAX_RECOMMENDATIONS);

    QStringList extras;
    for (int i = 0; i < count; i++) {
        ids[i] = recs[i].movieId;
        extras.append(sharedText(recs[i]));
    }
    statusLabel->clear();
    resultsTitle->setText(QStringLiteral("Because you picked ") + qs(chosen->title));
    if (count == 0) grid->setMessage(QStringLiteral("No similar movies were found."));
    else grid->setMovies(sys, ids, count, extras);
}

void HomePage::onFavouritesClicked() {
    Recommendation recs[MAX_RECOMMENDATIONS];
    int ids[MAX_RECOMMENDATIONS];
    int count = sys.getRecommendationsFromFavourites(recs, MAX_RECOMMENDATIONS);

    resultsTitle->setText(QStringLiteral("Picked from your favourites"));
    if (count == 0) {
        statusLabel->clear();
        grid->setMessage(qs(sys.getLastMessage()));
        return;
    }

    QStringList extras;
    for (int i = 0; i < count; i++) {
        ids[i] = recs[i].movieId;
        const Movie* source = sys.getMovie(recs[i].becauseOfMovieId);
        extras.append(source != nullptr ? QStringLiteral("Because you liked ") + qs(source->title)
                                        : QString());
    }
    statusLabel->clear();
    grid->setMovies(sys, ids, count, extras);
}
