#include "BrowsePage.h"
#include "GuiHelpers.h"
#include "MovieGrid.h"

#include <QComboBox>
#include <QCompleter>
#include <QDoubleSpinBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSet>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStringListModel>
#include <QVBoxLayout>

static const int PAGE_SIZE = 48;

// Positions in the "Search by" drop-down.
enum SearchMode { BY_TITLE = 0, BY_ACTOR = 1, BY_GENRE = 2, BY_YEAR = 3, BY_RATING = 4 };

BrowsePage::BrowsePage(MovieRecommendationSystem& system, QWidget* parent)
    : QWidget(parent), sys(system), current(nullptr), visibleLimit(PAGE_SIZE) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 12);
    layout->setSpacing(12);

    QLabel* heading = new QLabel(QStringLiteral("Browse the catalogue"), this);
    heading->setObjectName("heading");
    layout->addWidget(heading);

    // ----- search panel -----
    QFrame* panel = new QFrame(this);
    panel->setObjectName("panel");
    QVBoxLayout* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(16, 16, 16, 16);
    panelLayout->setSpacing(10);

    QHBoxLayout* searchRow = new QHBoxLayout();
    searchRow->setSpacing(10);

    modeCombo = new QComboBox(panel);
    modeCombo->addItem(QStringLiteral("Title"));
    modeCombo->addItem(QStringLiteral("Actor"));
    modeCombo->addItem(QStringLiteral("Genre"));
    modeCombo->addItem(QStringLiteral("Year"));
    modeCombo->addItem(QStringLiteral("Rating range"));
    modeCombo->setMinimumWidth(150);
    searchRow->addWidget(modeCombo);

    // One input page per search mode.
    inputStack = new QStackedWidget(panel);
    textEdit = new QLineEdit(inputStack);
    textEdit->setPlaceholderText(QStringLiteral("Search movie titles..."));
    genreCombo = new QComboBox(inputStack);
    yearSpin = new QSpinBox(inputStack);
    yearSpin->setRange(1888, 2100);
    yearSpin->setValue(2010);

    QWidget* ratingBox = new QWidget(inputStack);
    ratingBox->setObjectName("transparent");
    QHBoxLayout* ratingLayout = new QHBoxLayout(ratingBox);
    ratingLayout->setContentsMargins(0, 0, 0, 0);
    minRatingSpin = new QDoubleSpinBox(ratingBox);
    maxRatingSpin = new QDoubleSpinBox(ratingBox);
    QDoubleSpinBox* spins[2] = { minRatingSpin, maxRatingSpin };
    for (int i = 0; i < 2; i++) {
        spins[i]->setRange(0.0, 10.0);
        spins[i]->setDecimals(1);
        spins[i]->setSingleStep(0.1);
    }
    minRatingSpin->setValue(7.0);
    maxRatingSpin->setValue(10.0);
    ratingLayout->addWidget(new QLabel(QStringLiteral("From"), ratingBox));
    ratingLayout->addWidget(minRatingSpin);
    ratingLayout->addWidget(new QLabel(QStringLiteral("to"), ratingBox));
    ratingLayout->addWidget(maxRatingSpin);
    ratingLayout->addStretch();

    inputStack->addWidget(textEdit);     // BY_TITLE and BY_ACTOR share this page
    inputStack->addWidget(genreCombo);
    inputStack->addWidget(yearSpin);
    inputStack->addWidget(ratingBox);
    searchRow->addWidget(inputStack, 1);

    QPushButton* searchButton = new QPushButton(QStringLiteral("SEARCH"), panel);
    searchButton->setProperty("role", "primary");
    searchButton->setCursor(Qt::PointingHandCursor);
    searchRow->addWidget(searchButton);
    panelLayout->addLayout(searchRow);

    QHBoxLayout* sortRow = new QHBoxLayout();
    sortRow->setSpacing(10);
    sortRow->addWidget(new QLabel(QStringLiteral("Sort by"), panel));
    sortCombo = new QComboBox(panel);
    sortCombo->addItem(QStringLiteral("Highest rated"));
    sortCombo->addItem(QStringLiteral("Lowest rated"));
    sortCombo->addItem(QStringLiteral("Newest first"));
    sortCombo->addItem(QStringLiteral("Oldest first"));
    sortCombo->addItem(QStringLiteral("Title A-Z"));
    sortCombo->addItem(QStringLiteral("Title Z-A"));
    sortRow->addWidget(sortCombo);
    QPushButton* showAllButton = new QPushButton(QStringLiteral("Show all movies"), panel);
    showAllButton->setCursor(Qt::PointingHandCursor);
    sortRow->addWidget(showAllButton);
    sortRow->addStretch();
    panelLayout->addLayout(sortRow);
    layout->addWidget(panel);

    // ----- results -----
    resultsLabel = new QLabel(this);
    resultsLabel->setObjectName("sectionTitle");
    layout->addWidget(resultsLabel);

    grid = new MovieGrid(this);
    layout->addWidget(grid, 1);

    moreButton = new QPushButton(QStringLiteral("SHOW MORE"), this);
    moreButton->setCursor(Qt::PointingHandCursor);
    moreButton->hide();
    layout->addWidget(moreButton, 0, Qt::AlignHCenter);

    // ----- wiring -----
    connect(modeCombo, &QComboBox::currentIndexChanged, this, [this](int mode) {
        // Title and Actor use the text box (page 0); the others have their own page.
        int page = (mode == BY_TITLE || mode == BY_ACTOR) ? 0 : (mode - 1);
        inputStack->setCurrentIndex(page);
        if (mode == BY_TITLE) textEdit->setPlaceholderText(QStringLiteral("Search movie titles..."));
        if (mode == BY_ACTOR) textEdit->setPlaceholderText(QStringLiteral("Actor name, e.g. Johnny Depp"));
        useSuggestionsFor(mode);
    });

    // Suggestions while typing (movie titles or actor names, matching any part of the name).
    suggestionModel = new QStringListModel(this);
    completer = new QCompleter(suggestionModel, this);
    completer->setFilterMode(Qt::MatchContains);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    completer->setMaxVisibleItems(10);
    textEdit->setCompleter(completer);
    connect(completer, QOverload<const QString&>::of(&QCompleter::activated), this, [this](const QString& chosen) {
        textEdit->setText(chosen);
        onSearch();                       // picking a suggestion searches straight away
    });
    connect(searchButton, &QPushButton::clicked, this, &BrowsePage::onSearch);
    connect(textEdit, &QLineEdit::returnPressed, this, &BrowsePage::onSearch);
    connect(showAllButton, &QPushButton::clicked, this, &BrowsePage::showEverything);
    connect(sortCombo, &QComboBox::currentIndexChanged, this, &BrowsePage::onSortChanged);
    connect(moreButton, &QPushButton::clicked, this, &BrowsePage::onShowMore);
    connect(grid, &MovieGrid::movieClicked, this, &BrowsePage::movieClicked);

    reloadGenres();
    reloadSuggestions();
    showEverything();
}

BrowsePage::~BrowsePage() {
    delete current;
}

void BrowsePage::reloadGenres() {
    genreCombo->clear();
    std::string genres[100];
    int count = sys.listGenres(genres, 100);
    for (int i = 0; i < count; i++) genreCombo->addItem(qs(genres[i]));
}

// Collects every distinct movie title and actor name (A-Z) for the suggestion list.
void BrowsePage::reloadSuggestions() {
    titleNames.clear();
    actorNames.clear();
    QSet<QString> seenTitles, seenActors;

    ResultList all(sys.getMovieSlotCount());
    sys.getSortedMovies(MovieSortField::TITLE, false, all);          // titles come out A-Z
    for (int i = 0; i < all.count; i++) {
        const Movie* movie = sys.getMovie(all.ids[i]);
        if (movie == nullptr) continue;
        QString title = qs(movie->title).trimmed();
        if (!title.isEmpty() && !seenTitles.contains(title.toLower())) {
            seenTitles.insert(title.toLower());
            titleNames.append(title);
        }
        for (int a = 0; a < movie->actorCount; a++) {
            QString actor = qs(movie->actors[a]).trimmed();
            if (!actor.isEmpty() && !seenActors.contains(actor.toLower())) {
                seenActors.insert(actor.toLower());
                actorNames.append(actor);
            }
        }
    }
    actorNames.sort(Qt::CaseInsensitive);
    useSuggestionsFor(modeCombo->currentIndex());
}

void BrowsePage::useSuggestionsFor(int mode) {
    if (mode == BY_TITLE) suggestionModel->setStringList(titleNames);
    else if (mode == BY_ACTOR) suggestionModel->setStringList(actorNames);
    else suggestionModel->setStringList(QStringList());
}

void BrowsePage::showEverything() {
    delete current;
    current = new ResultList(sys.getMovieSlotCount());
    sys.getAllMovies(*current);
    visibleLimit = PAGE_SIZE;
    applySortToCurrent();
    showResults();
}

void BrowsePage::onSearch() {
    delete current;
    current = new ResultList(sys.getMovieSlotCount());

    int mode = modeCombo->currentIndex();
    if (mode == BY_TITLE) sys.searchByTitle(textEdit->text().toStdString(), *current);
    else if (mode == BY_ACTOR) sys.searchByActor(textEdit->text().toStdString(), *current);
    else if (mode == BY_GENRE) sys.searchByGenre(genreCombo->currentText().toStdString(), *current);
    else if (mode == BY_YEAR) sys.searchByYear(yearSpin->value(), *current);
    else sys.searchByRatingRange(minRatingSpin->value(), maxRatingSpin->value(), *current);

    visibleLimit = PAGE_SIZE;
    applySortToCurrent();
    showResults();
}

void BrowsePage::onSortChanged() {
    if (current == nullptr) return;
    applySortToCurrent();
    showResults();
}

void BrowsePage::onShowMore() {
    visibleLimit += PAGE_SIZE;
    showResults();
}

// Re-orders the results with Merge Sort according to the "Sort by" box.
void BrowsePage::applySortToCurrent() {
    if (current == nullptr) return;
    switch (sortCombo->currentIndex()) {
        case 0: sys.sortMovies(*current, MovieSortField::RATING, true);  break;
        case 1: sys.sortMovies(*current, MovieSortField::RATING, false); break;
        case 2: sys.sortMovies(*current, MovieSortField::YEAR, true);    break;
        case 3: sys.sortMovies(*current, MovieSortField::YEAR, false);   break;
        case 4: sys.sortMovies(*current, MovieSortField::TITLE, false);  break;
        default: sys.sortMovies(*current, MovieSortField::TITLE, true);  break;
    }
}

void BrowsePage::showResults() {
    if (current == nullptr) return;
    int total = current->count;
    if (total == 0) {
        resultsLabel->setText(QStringLiteral("0 movies"));
        QString reason = qs(sys.getLastMessage());
        grid->setMessage(reason.isEmpty() ? QStringLiteral("No movies found.") : reason);
        moreButton->hide();
        return;
    }
    int shown = total < visibleLimit ? total : visibleLimit;
    if (shown < total) {
        resultsLabel->setText(QStringLiteral("Showing %1 of %2 movies").arg(shown).arg(total));
    } else {
        resultsLabel->setText(QString::number(total) + (total == 1 ? QStringLiteral(" movie") : QStringLiteral(" movies")));
    }
    grid->setMovies(sys, current->ids, shown);
    moreButton->setVisible(shown < total);
}
