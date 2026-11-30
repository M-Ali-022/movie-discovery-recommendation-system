#include "MovieDetailsDialog.h"
#include "GuiHelpers.h"
#include "PosterArt.h"
#include "PosterLoader.h"

#include <QDesktopServices>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QVBoxLayout>

MovieDetailsDialog::MovieDetailsDialog(MovieRecommendationSystem& system, int movieId, QWidget* parent)
    : QDialog(parent), sys(system), id(movieId), watchButton(nullptr),
      favouriteButton(nullptr), statusLabel(nullptr) {
    setMinimumWidth(960);

    // Opening a movie also records it in the user's "recently viewed" history.
    const Movie* movie = sys.openMovie(id);

    QVBoxLayout* outer = new QVBoxLayout(this);
    outer->setContentsMargins(24, 24, 24, 20);

    if (movie == nullptr) {
        setWindowTitle(QStringLiteral("Movie not found"));
        outer->addWidget(new QLabel(QStringLiteral("This movie no longer exists in the catalogue."), this));
        QPushButton* close = new QPushButton(QStringLiteral("Close"), this);
        connect(close, &QPushButton::clicked, this, &QDialog::reject);
        outer->addWidget(close);
        return;
    }

    setWindowTitle(qs(movie->title));

    QHBoxLayout* body = new QHBoxLayout();
    body->setSpacing(24);
    outer->addLayout(body);

    // Left: generated poster.
    body->addWidget(new PosterArt(qs(movie->title), firstGenre(*movie), movie->rating,
                                  POSTER_WIDTH, POSTER_HEIGHT, this,
                                  PosterLoader::imdbIdFromLink(qs(movie->imdbLink))), 0, Qt::AlignTop);

    // Right: text details.
    QVBoxLayout* right = new QVBoxLayout();
    right->setSpacing(8);
    body->addLayout(right, 1);

    QLabel* titleLabel = new QLabel(titleWithYear(*movie), this);
    titleLabel->setObjectName("heading");
    titleLabel->setWordWrap(true);
    right->addWidget(titleLabel);

    QLabel* meta = new QLabel(subtitleFor(*movie), this);
    meta->setObjectName("subtitle");
    right->addWidget(meta);

    QGridLayout* facts = new QGridLayout();
    facts->setHorizontalSpacing(16);
    facts->setVerticalSpacing(8);
    facts->setColumnStretch(1, 1);
    int row = 0;

    // Adds one "Label   value" row, skipping empty values.
    auto addRow = [&](const QString& label, const QString& value) {
        if (value.isEmpty()) return;
        QLabel* key = new QLabel(label, this);
        key->setObjectName("muted");
        key->setAlignment(Qt::AlignTop | Qt::AlignLeft);
        QLabel* text = new QLabel(value, this);
        text->setWordWrap(true);
        facts->addWidget(key, row, 0, Qt::AlignTop);
        facts->addWidget(text, row, 1);
        row++;
    };

    QString actors;
    for (int i = 0; i < movie->actorCount; i++) actors += (i > 0 ? QStringLiteral(", ") : QString()) + qs(movie->actors[i]);
    QString genres;
    for (int i = 0; i < movie->genreCount; i++) genres += (i > 0 ? QStringLiteral(", ") : QString()) + qs(movie->genres[i]);
    QString keywords = qs(movie->plotKeywords);
    keywords.replace(QLatin1Char('|'), QStringLiteral(", "));

    addRow(QStringLiteral("Director"), qs(movie->director));
    addRow(QStringLiteral("Cast"), actors);
    addRow(QStringLiteral("Genres"), genres);
    if (movie->duration > 0) addRow(QStringLiteral("Duration"), QString::number(movie->duration) + QStringLiteral(" min"));
    addRow(QStringLiteral("Rated"), qs(movie->contentRating));
    addRow(QStringLiteral("Country"), qs(movie->country));
    addRow(QStringLiteral("Language"), qs(movie->language));
    if (movie->numVotes > 0) addRow(QStringLiteral("Votes"), QLocale().toString(movie->numVotes));
    addRow(QStringLiteral("Keywords"), keywords);
    right->addLayout(facts);
    right->addStretch();

    // Buttons.
    statusLabel = new QLabel(this);
    statusLabel->setObjectName("subtitle");
    outer->addWidget(statusLabel);

    QHBoxLayout* buttons = new QHBoxLayout();
    buttons->setSpacing(10);
    watchButton = new QPushButton(this);
    favouriteButton = new QPushButton(this);
    QPushButton* similarButton = new QPushButton(QStringLiteral("FIND SIMILAR MOVIES"), this);
    similarButton->setProperty("role", "primary");
    QPushButton* closeButton = new QPushButton(QStringLiteral("Close"), this);
    buttons->addWidget(watchButton);
    buttons->addWidget(favouriteButton);
    QPushButton* netflixButton = new QPushButton(QStringLiteral("Search on Netflix"), this);
    netflixButton->setObjectName("netflixButton");
    netflixButton->setToolTip(QStringLiteral("Opens Netflix's search page for this title in your browser"));
    buttons->addWidget(netflixButton);
    buttons->addStretch();
    buttons->addWidget(similarButton);
    buttons->addWidget(closeButton);
    outer->addLayout(buttons);

    connect(watchButton, &QPushButton::clicked, this, &MovieDetailsDialog::toggleWatchlist);
    connect(favouriteButton, &QPushButton::clicked, this, &MovieDetailsDialog::toggleFavourite);
    connect(netflixButton, &QPushButton::clicked, this, [this]() {
        const Movie* current = sys.getMovie(id);
        if (current != nullptr) QDesktopServices::openUrl(netflixSearchUrl(qs(current->title)));
    });
    connect(similarButton, &QPushButton::clicked, this, [this]() {
        emit similarRequested(id);
        accept();
    });
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

    refreshButtons();
}

void MovieDetailsDialog::refreshButtons() {
    if (watchButton == nullptr) return;
    watchButton->setText(sys.isInWatchlist(id) ? QStringLiteral("Remove from Watchlist")
                                               : QStringLiteral("+ Add to Watchlist"));
    favouriteButton->setText(sys.isFavourite(id) ? QStringLiteral("\u2665 Remove from Favourites")
                                                 : QStringLiteral("\u2661 Add to Favourites"));
}

void MovieDetailsDialog::toggleWatchlist() {
    if (sys.isInWatchlist(id)) sys.removeFromWatchlist(id);
    else sys.addToWatchlist(id);
    statusLabel->setText(qs(sys.getLastMessage()));
    refreshButtons();
    emit listsChanged();
}

void MovieDetailsDialog::toggleFavourite() {
    if (sys.isFavourite(id)) sys.removeFromFavourites(id);
    else sys.addToFavourites(id);
    statusLabel->setText(qs(sys.getLastMessage()));
    refreshButtons();
    emit listsChanged();
}
