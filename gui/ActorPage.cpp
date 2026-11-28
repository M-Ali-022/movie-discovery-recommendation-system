#include "ActorPage.h"
#include "GuiHelpers.h"
#include "MovieGrid.h"

#include <QCompleter>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSet>
#include <QStringListModel>
#include <QVBoxLayout>

ActorPage::ActorPage(MovieRecommendationSystem& system, QWidget* parent)
    : QWidget(parent), sys(system) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 12);
    layout->setSpacing(12);

    QLabel* heading = new QLabel(QStringLiteral("Actor filmography"), this);
    heading->setObjectName("heading");
    layout->addWidget(heading);

    QLabel* subtitle = new QLabel(QStringLiteral("Type an actor's name to see every movie they appear in, oldest first."), this);
    subtitle->setObjectName("subtitle");
    layout->addWidget(subtitle);

    QFrame* panel = new QFrame(this);
    panel->setObjectName("panel");
    panel->setMaximumWidth(760);
    QVBoxLayout* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(16, 16, 16, 16);
    panelLayout->setSpacing(10);

    QHBoxLayout* row = new QHBoxLayout();
    row->setSpacing(10);
    nameEdit = new QLineEdit(panel);
    nameEdit->setPlaceholderText(QStringLiteral("Actor name, e.g. Johnny Depp"));
    row->addWidget(nameEdit, 1);
    QPushButton* searchButton = new QPushButton(QStringLiteral("SHOW FILMOGRAPHY"), panel);
    searchButton->setProperty("role", "primary");
    searchButton->setCursor(Qt::PointingHandCursor);
    row->addWidget(searchButton);
    panelLayout->addLayout(row);

    statusLabel = new QLabel(panel);
    statusLabel->setObjectName("subtitle");
    statusLabel->setWordWrap(true);
    panelLayout->addWidget(statusLabel);
    layout->addWidget(panel);

    // Suggestions while typing.
    suggestionModel = new QStringListModel(this);
    QCompleter* completer = new QCompleter(suggestionModel, this);
    completer->setFilterMode(Qt::MatchContains);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    completer->setMaxVisibleItems(10);
    nameEdit->setCompleter(completer);

    resultsTitle = new QLabel(this);
    resultsTitle->setObjectName("sectionTitle");
    resultsTitle->setWordWrap(true);
    layout->addWidget(resultsTitle);

    grid = new MovieGrid(this);
    layout->addWidget(grid, 1);

    connect(searchButton, &QPushButton::clicked, this, &ActorPage::onSearch);
    connect(nameEdit, &QLineEdit::returnPressed, this, &ActorPage::onSearch);
    connect(completer, QOverload<const QString&>::of(&QCompleter::activated), this, [this](const QString& name) {
        nameEdit->setText(name);
        onSearch();
    });
    connect(grid, &MovieGrid::movieClicked, this, &ActorPage::movieClicked);

    reloadActors();
    clearResult();
}

// Collects every distinct actor name so the text box can suggest them.
// (Only used for the suggestion list; the search itself uses the hash table.)
void ActorPage::reloadActors() {
    QSet<QString> seen;
    actorNames.clear();
    int slotCount = sys.getMovieSlotCount();
    for (int id = 0; id < slotCount; id++) {
        const Movie* movie = sys.getMovie(id);
        if (movie == nullptr) continue;
        for (int a = 0; a < movie->actorCount; a++) {
            QString name = qs(movie->actors[a]);
            QString key = name.toLower();
            if (!seen.contains(key)) {
                seen.insert(key);
                actorNames.append(name);
            }
        }
    }
    actorNames.sort(Qt::CaseInsensitive);
    suggestionModel->setStringList(actorNames);
}

void ActorPage::clearResult() {
    statusLabel->clear();
    resultsTitle->clear();
    grid->setMessage(QStringLiteral("Search for an actor to see their movies."));
}

void ActorPage::onSearch() {
    QString text = nameEdit->text().trimmed();
    if (text.isEmpty()) {
        statusLabel->setText(QStringLiteral("Please type an actor name."));
        return;
    }

    // 1. An exact (case-insensitive) match wins.
    for (int i = 0; i < actorNames.size(); i++) {
        if (actorNames[i].compare(text, Qt::CaseInsensitive) == 0) {
            showActor(actorNames[i]);
            return;
        }
    }

    // 2. Otherwise look for names that contain the text.
    QStringList matches;
    for (int i = 0; i < actorNames.size(); i++) {
        if (actorNames[i].contains(text, Qt::CaseInsensitive)) matches.append(actorNames[i]);
    }
    if (matches.size() == 1) {
        showActor(matches[0]);
        return;
    }

    resultsTitle->clear();
    if (matches.isEmpty()) {
        statusLabel->setText(QStringLiteral("No actor matches \"%1\".").arg(text));
        grid->setMessage(QStringLiteral("No actor found. Check the spelling, or try just the surname."));
        return;
    }
    QString list;
    int shown = matches.size() < 8 ? matches.size() : 8;
    for (int i = 0; i < shown; i++) list += (i > 0 ? QStringLiteral(", ") : QString()) + matches[i];
    if (matches.size() > shown) list += QStringLiteral(" ... and %1 more").arg(matches.size() - shown);
    statusLabel->setText(QStringLiteral("%1 actors match. Did you mean: %2").arg(matches.size()).arg(list));
    grid->setMessage(QStringLiteral("Type the full name (or pick one from the suggestions) to see the filmography."));
}

void ActorPage::showActor(const QString& name) {
    nameEdit->setText(name);
    ResultList films(sys.getMovieSlotCount());
    int count = sys.getActorFilmography(name.toStdString(), films);   // hash table + Merge Sort by year
    if (count == 0) {
        statusLabel->clear();
        resultsTitle->setText(name);
        grid->setMessage(QStringLiteral("No movies found for this actor."));
        return;
    }

    // A few facts about the career, worked out from the list.
    int firstYear = 0, lastYear = 0, rated = 0;
    double ratingTotal = 0.0;
    QStringList extras;
    for (int i = 0; i < count; i++) {
        const Movie* movie = sys.getMovie(films.ids[i]);
        if (movie == nullptr) { extras.append(QString()); continue; }
        if (movie->year > 0) {
            if (firstYear == 0 || movie->year < firstYear) firstYear = movie->year;
            if (movie->year > lastYear) lastYear = movie->year;
        }
        if (movie->rating > 0.0) { ratingTotal += movie->rating; rated++; }
        extras.append(movie->director.empty() ? QString() : QStringLiteral("Directed by ") + qs(movie->director));
    }

    QString facts;
    if (firstYear > 0) {
        facts = firstYear == lastYear ? QString::number(firstYear)
                                      : QStringLiteral("%1 \u2013 %2").arg(firstYear).arg(lastYear);
    }
    if (rated > 0) {
        if (!facts.isEmpty()) facts += bullet();
        facts += QStringLiteral("average rating ") + QString::number(ratingTotal / rated, 'f', 1);
    }
    statusLabel->setText(facts);
    resultsTitle->setText(QStringLiteral("%1 \u2014 %2 movie%3").arg(name).arg(count).arg(plural(count)));
    grid->setMovies(sys, films.ids, count, extras);
}
