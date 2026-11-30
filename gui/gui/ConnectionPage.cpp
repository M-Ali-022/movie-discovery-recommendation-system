#include "ConnectionPage.h"
#include "GuiHelpers.h"
#include "MoviePicker.h"
#include "PosterArt.h"
#include "PosterLoader.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

ConnectionPage::ConnectionPage(MovieRecommendationSystem& system, QWidget* parent)
    : QWidget(parent), sys(system) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 12);
    layout->setSpacing(12);

    QLabel* heading = new QLabel(QStringLiteral("How are two movies connected?"), this);
    heading->setObjectName("heading");
    layout->addWidget(heading);

    QLabel* subtitle = new QLabel(
        QStringLiteral("Two movies are linked when they share an actor or a genre. "
                       "We search the movie graph (breadth-first) for the shortest chain between them."), this);
    subtitle->setObjectName("subtitle");
    subtitle->setWordWrap(true);
    layout->addWidget(subtitle);

    // ----- picker panel -----
    QFrame* panel = new QFrame(this);
    panel->setObjectName("panel");
    QVBoxLayout* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(16, 16, 16, 16);
    panelLayout->setSpacing(10);

    QHBoxLayout* pickers = new QHBoxLayout();
    pickers->setSpacing(10);

    QVBoxLayout* fromColumn = new QVBoxLayout();
    fromColumn->addWidget(new QLabel(QStringLiteral("From"), panel));
    fromPicker = new MoviePicker(panel);
    fromColumn->addWidget(fromPicker);
    pickers->addLayout(fromColumn, 1);

    QPushButton* swapButton = new QPushButton(QStringLiteral("\u21C4"), panel);
    swapButton->setToolTip(QStringLiteral("Swap the two movies"));
    swapButton->setCursor(Qt::PointingHandCursor);
    pickers->addWidget(swapButton, 0, Qt::AlignBottom);

    QVBoxLayout* toColumn = new QVBoxLayout();
    toColumn->addWidget(new QLabel(QStringLiteral("To"), panel));
    toPicker = new MoviePicker(panel);
    toColumn->addWidget(toPicker);
    pickers->addLayout(toColumn, 1);
    panelLayout->addLayout(pickers);

    QPushButton* findButton = new QPushButton(QStringLiteral("FIND CONNECTION"), panel);
    findButton->setProperty("role", "primary");
    findButton->setMinimumHeight(44);
    findButton->setCursor(Qt::PointingHandCursor);
    panelLayout->addWidget(findButton);

    statusLabel = new QLabel(panel);
    statusLabel->setObjectName("subtitle");
    statusLabel->setWordWrap(true);
    panelLayout->addWidget(statusLabel);
    layout->addWidget(panel);

    // ----- result -----
    resultLabel = new QLabel(this);
    resultLabel->setObjectName("sectionTitle");
    resultLabel->setWordWrap(true);
    layout->addWidget(resultLabel);

    pathArea = new QScrollArea(this);
    pathArea->setWidgetResizable(true);
    pathArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    pathContent = new QWidget();
    pathContent->setObjectName("transparent");
    pathLayout = new QHBoxLayout(pathContent);
    pathLayout->setContentsMargins(4, 4, 4, 4);
    pathLayout->setSpacing(10);
    pathArea->setWidget(pathContent);
    layout->addWidget(pathArea, 1);

    connect(findButton, &QPushButton::clicked, this, &ConnectionPage::onFindClicked);
    connect(swapButton, &QPushButton::clicked, this, &ConnectionPage::onSwapClicked);

    reloadMovieList();
    clearResult();
}

void ConnectionPage::reloadMovieList() {
    fromPicker->reload(sys);
    toPicker->reload(sys);
}

// Deletes every card and arrow currently in the path row.
void ConnectionPage::clearPath() {
    while (QLayoutItem* item = pathLayout->takeAt(0)) {
        if (item->widget() != nullptr) delete item->widget();
        delete item;
    }
}

void ConnectionPage::clearResult() {
    clearPath();
    statusLabel->clear();
    resultLabel->setText(QStringLiteral("Pick two movies above to see how they are linked."));
}

void ConnectionPage::onSwapClicked() {
    QString fromText = fromPicker->currentText();
    fromPicker->setEditText(toPicker->currentText());
    toPicker->setEditText(fromText);
}

void ConnectionPage::onFindClicked() {
    int firstId = fromPicker->selectedMovieId();
    int secondId = toPicker->selectedMovieId();
    if (firstId < 0 || secondId < 0) {
        clearPath();
        resultLabel->clear();
        statusLabel->setText(QStringLiteral("Please pick both movies from the lists."));
        return;
    }
    statusLabel->clear();

    ResultList path(sys.getMovieSlotCount());
    int length = sys.findConnection(firstId, secondId, path);
    clearPath();

    if (length == 0) {
        resultLabel->setText(qs(sys.getLastMessage()));
        return;
    }
    if (length == 1) {
        resultLabel->setText(QStringLiteral("Those are the same movie. Pick two different movies."));
        return;
    }

    int between = length - 2;
    if (between == 0) {
        resultLabel->setText(QStringLiteral("Directly connected - they share an actor or genre."));
    } else {
        resultLabel->setText(QStringLiteral("Connected through %1 movie%2 in between (%3 steps).")
                                 .arg(between).arg(plural(between)).arg(length - 1));
    }

    for (int i = 0; i < length; i++) {
        const Movie* movie = sys.getMovie(path.ids[i]);
        if (movie == nullptr) continue;

        QString role = (i == 0) ? QStringLiteral("START")
                     : (i == length - 1) ? QStringLiteral("DESTINATION")
                     : QStringLiteral("STEP %1").arg(i);
        PosterCard* card = new PosterCard(movie->id, qs(movie->title), firstGenre(*movie),
                                          movie->rating, subtitleFor(*movie), role, pathContent,
                                          PosterLoader::imdbIdFromLink(qs(movie->imdbLink)));
        connect(card, &PosterCard::clicked, this, &ConnectionPage::movieClicked);
        pathLayout->addWidget(card, 0, Qt::AlignTop);

        // Between two cards: an arrow and WHY the two movies are linked.
        if (i + 1 < length) {
            QString why = qs(sys.describeConnection(path.ids[i], path.ids[i + 1]));
            why.replace(QStringLiteral(" | "), QStringLiteral("\n"));
            why = why.toHtmlEscaped();
            why.replace(QLatin1Char('\n'), QStringLiteral("<br>"));
            QLabel* link = new QLabel(QStringLiteral("<span style='font-size:26px; color:#e50914;'>\u2192</span><br>") + why,
                                      pathContent);
            link->setTextFormat(Qt::RichText);
            link->setObjectName("muted");
            link->setAlignment(Qt::AlignHCenter | Qt::AlignVCenter);
            link->setWordWrap(true);
            link->setFixedWidth(150);
            link->setFixedHeight(POSTER_HEIGHT);
            pathLayout->addWidget(link, 0, Qt::AlignTop);
        }
    }
    pathLayout->addStretch();
}
