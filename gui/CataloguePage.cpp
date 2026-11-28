#include "CataloguePage.h"
#include "GuiHelpers.h"

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>

static const int MAX_LIST_ROWS = 400;   // the list never shows more rows than this

CataloguePage::CataloguePage(MovieRecommendationSystem& system, QWidget* parent)
    : QWidget(parent), sys(system), selectedId(-1) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 12);
    layout->setSpacing(12);

    QLabel* heading = new QLabel(QStringLiteral("Manage the catalogue"), this);
    heading->setObjectName("heading");
    layout->addWidget(heading);

    QLabel* subtitle = new QLabel(
        QStringLiteral("Pick a movie on the left to edit or delete it, or fill the form and press "
                       "\"Add as new movie\"."), this);
    subtitle->setObjectName("subtitle");
    subtitle->setWordWrap(true);
    layout->addWidget(subtitle);

    QHBoxLayout* body = new QHBoxLayout();
    body->setSpacing(16);
    layout->addLayout(body, 1);

    // ===== left: filter + list of movies =====
    QFrame* listPanel = new QFrame(this);
    listPanel->setObjectName("panel");
    listPanel->setFixedWidth(340);
    QVBoxLayout* listLayout = new QVBoxLayout(listPanel);
    listLayout->setContentsMargins(12, 12, 12, 12);
    listLayout->setSpacing(8);

    filterEdit = new QLineEdit(listPanel);
    filterEdit->setPlaceholderText(QStringLiteral("Filter by title..."));
    listLayout->addWidget(filterEdit);

    list = new QListWidget(listPanel);
    listLayout->addWidget(list, 1);

    listInfo = new QLabel(listPanel);
    listInfo->setObjectName("muted");
    listInfo->setWordWrap(true);
    listLayout->addWidget(listInfo);
    body->addWidget(listPanel);

    // ===== right: the form (scrolls if the window is short) =====
    QScrollArea* formScroll = new QScrollArea(this);
    formScroll->setWidgetResizable(true);
    QWidget* formHolder = new QWidget();
    formHolder->setObjectName("transparent");
    QVBoxLayout* formOuter = new QVBoxLayout(formHolder);
    formOuter->setContentsMargins(0, 0, 8, 0);
    formOuter->setSpacing(10);

    formTitle = new QLabel(formHolder);
    formTitle->setObjectName("sectionTitle");
    formOuter->addWidget(formTitle);

    // Two columns: basic details on the left, the rest on the right.
    QHBoxLayout* columns = new QHBoxLayout();
    columns->setSpacing(24);
    QFormLayout* leftForm = new QFormLayout();
    QFormLayout* rightForm = new QFormLayout();
    QFormLayout* forms[2] = { leftForm, rightForm };
    for (int i = 0; i < 2; i++) {
        forms[i]->setHorizontalSpacing(12);
        forms[i]->setVerticalSpacing(8);
        forms[i]->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        forms[i]->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    }

    titleEdit = new QLineEdit(formHolder);
    titleEdit->setPlaceholderText(QStringLiteral("Required"));
    directorEdit = new QLineEdit(formHolder);
    for (int i = 0; i < MAX_ACTORS; i++) actorEdit[i] = new QLineEdit(formHolder);
    actorEdit[0]->setPlaceholderText(QStringLiteral("Lead actor"));
    genresEdit = new QLineEdit(formHolder);
    genresEdit->setPlaceholderText(QStringLiteral("Action, Sci-Fi (max %1)").arg(MAX_GENRES));
    keywordsEdit = new QLineEdit(formHolder);
    keywordsEdit->setPlaceholderText(QStringLiteral("e.g. space|future|war"));

    yearSpin = new QSpinBox(formHolder);
    yearSpin->setRange(0, 2100);
    yearSpin->setSpecialValueText(QStringLiteral("Unknown"));
    ratingSpin = new QDoubleSpinBox(formHolder);
    ratingSpin->setRange(0.0, 10.0);
    ratingSpin->setDecimals(1);
    ratingSpin->setSingleStep(0.1);
    ratingSpin->setSpecialValueText(QStringLiteral("Unknown"));
    durationSpin = new QSpinBox(formHolder);
    durationSpin->setRange(0, 999);
    durationSpin->setSuffix(QStringLiteral(" min"));
    durationSpin->setSpecialValueText(QStringLiteral("Unknown"));
    votesSpin = new QSpinBox(formHolder);
    votesSpin->setRange(0, 2000000000);
    votesSpin->setSpecialValueText(QStringLiteral("Unknown"));
    contentRatingEdit = new QLineEdit(formHolder);
    contentRatingEdit->setPlaceholderText(QStringLiteral("e.g. PG-13"));
    countryEdit = new QLineEdit(formHolder);
    languageEdit = new QLineEdit(formHolder);
    linkEdit = new QLineEdit(formHolder);

    leftForm->addRow(QStringLiteral("Title *"), titleEdit);
    leftForm->addRow(QStringLiteral("Director"), directorEdit);
    for (int i = 0; i < MAX_ACTORS; i++) leftForm->addRow(QStringLiteral("Actor %1").arg(i + 1), actorEdit[i]);
    leftForm->addRow(QStringLiteral("Genres"), genresEdit);
    leftForm->addRow(QStringLiteral("Keywords"), keywordsEdit);

    rightForm->addRow(QStringLiteral("Year"), yearSpin);
    rightForm->addRow(QStringLiteral("Rating"), ratingSpin);
    rightForm->addRow(QStringLiteral("Duration"), durationSpin);
    rightForm->addRow(QStringLiteral("Content rating"), contentRatingEdit);
    rightForm->addRow(QStringLiteral("Country"), countryEdit);
    rightForm->addRow(QStringLiteral("Language"), languageEdit);
    rightForm->addRow(QStringLiteral("Votes"), votesSpin);
    rightForm->addRow(QStringLiteral("IMDb link"), linkEdit);

    columns->addLayout(leftForm, 1);
    columns->addLayout(rightForm, 1);
    formOuter->addLayout(columns);
    formOuter->addStretch();

    formScroll->setWidget(formHolder);

    // ===== right side = scrolling form on top, buttons ALWAYS visible underneath =====
    QWidget* rightSide = new QWidget(this);
    rightSide->setObjectName("transparent");
    QVBoxLayout* rightLayout = new QVBoxLayout(rightSide);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(10);
    rightLayout->addWidget(formScroll, 1);

    statusLabel = new QLabel(rightSide);
    statusLabel->setWordWrap(true);
    rightLayout->addWidget(statusLabel);

    QHBoxLayout* buttons = new QHBoxLayout();
    buttons->setSpacing(8);
    addButton = new QPushButton(QStringLiteral("ADD AS NEW MOVIE"), rightSide);
    addButton->setProperty("role", "primary");
    saveChangesButton = new QPushButton(QStringLiteral("Save changes"), rightSide);
    deleteButton = new QPushButton(QStringLiteral("Delete movie"), rightSide);
    QPushButton* clearButton = new QPushButton(QStringLiteral("New / clear form"), rightSide);
    buttons->addWidget(addButton);
    buttons->addWidget(saveChangesButton);
    buttons->addWidget(deleteButton);
    buttons->addWidget(clearButton);
    buttons->addStretch();
    rightLayout->addLayout(buttons);

    QHBoxLayout* diskRow = new QHBoxLayout();
    diskRow->setSpacing(10);
    diskButton = new QPushButton(QStringLiteral("Save catalogue to disk"), rightSide);
    unsavedLabel = new QLabel(rightSide);
    unsavedLabel->setObjectName("muted");
    diskRow->addWidget(diskButton);
    diskRow->addWidget(unsavedLabel, 1);
    rightLayout->addLayout(diskRow);
    body->addWidget(rightSide, 1);

    QPushButton* all[] = { addButton, saveChangesButton, deleteButton, clearButton, diskButton };
    for (int i = 0; i < 5; i++) all[i]->setCursor(Qt::PointingHandCursor);

    connect(filterEdit, &QLineEdit::textChanged, this, &CataloguePage::onFilterChanged);
    connect(list, &QListWidget::currentItemChanged, this, &CataloguePage::onSelectionChanged);
    connect(addButton, &QPushButton::clicked, this, &CataloguePage::onAdd);
    connect(saveChangesButton, &QPushButton::clicked, this, &CataloguePage::onSaveChanges);
    connect(deleteButton, &QPushButton::clicked, this, &CataloguePage::onDelete);
    connect(clearButton, &QPushButton::clicked, this, &CataloguePage::onClearForm);
    connect(diskButton, &QPushButton::clicked, this, &CataloguePage::onSaveToDisk);

    clearForm();
    refreshList();
    updateSaveState();
}

// ---------------------------------------------------------------------------
// The list on the left
// ---------------------------------------------------------------------------
void CataloguePage::refreshList() {
    list->blockSignals(true);          // rebuilding the list must not look like a user click
    list->clear();

    QString filter = filterEdit->text().trimmed();
    ResultList found(sys.getMovieSlotCount());
    if (filter.isEmpty()) sys.getSortedMovies(MovieSortField::TITLE, false, found);
    else sys.searchByTitle(filter.toStdString(), found);
    if (!filter.isEmpty()) sys.sortMovies(found, MovieSortField::TITLE, false);

    int shown = found.count < MAX_LIST_ROWS ? found.count : MAX_LIST_ROWS;
    for (int i = 0; i < shown; i++) {
        const Movie* movie = sys.getMovie(found.ids[i]);
        if (movie == nullptr) continue;
        QListWidgetItem* item = new QListWidgetItem(titleWithYear(*movie), list);
        item->setData(Qt::UserRole, found.ids[i]);
    }
    if (found.count > shown) {
        listInfo->setText(QStringLiteral("Showing the first %1 of %2 movies. Type in the filter to narrow the list.")
                              .arg(shown).arg(found.count));
    } else {
        listInfo->setText(QStringLiteral("%1 movie%2").arg(found.count).arg(plural(found.count)));
    }

    // Keep the current movie highlighted if it is still in the list.
    int row = -1;
    for (int i = 0; i < list->count(); i++) {
        if (list->item(i)->data(Qt::UserRole).toInt() == selectedId) { row = i; break; }
    }
    if (row >= 0) list->setCurrentRow(row);
    list->blockSignals(false);
}

void CataloguePage::onFilterChanged() {
    refreshList();
}

void CataloguePage::selectInList(int movieId) {
    for (int i = 0; i < list->count(); i++) {
        if (list->item(i)->data(Qt::UserRole).toInt() == movieId) {
            list->setCurrentRow(i);
            return;
        }
    }
}

void CataloguePage::onSelectionChanged() {
    QListWidgetItem* item = list->currentItem();
    if (item == nullptr) return;
    int id = item->data(Qt::UserRole).toInt();
    const Movie* movie = sys.getMovie(id);
    if (movie == nullptr) return;
    selectedId = id;
    fillForm(*movie);
    statusLabel->clear();
    updateButtons();
}

// ---------------------------------------------------------------------------
// The form
// ---------------------------------------------------------------------------
void CataloguePage::fillForm(const Movie& movie) {
    titleEdit->setText(qs(movie.title));
    directorEdit->setText(qs(movie.director));
    for (int i = 0; i < MAX_ACTORS; i++) actorEdit[i]->setText(i < movie.actorCount ? qs(movie.actors[i]) : QString());
    QString genres;
    for (int i = 0; i < movie.genreCount; i++) genres += (i > 0 ? QStringLiteral(", ") : QString()) + qs(movie.genres[i]);
    genresEdit->setText(genres);
    yearSpin->setValue(movie.year);
    ratingSpin->setValue(movie.rating);
    durationSpin->setValue(movie.duration);
    contentRatingEdit->setText(qs(movie.contentRating));
    countryEdit->setText(qs(movie.country));
    languageEdit->setText(qs(movie.language));
    votesSpin->setValue(movie.numVotes);
    keywordsEdit->setText(qs(movie.plotKeywords));
    linkEdit->setText(qs(movie.imdbLink));
    formTitle->setText(QStringLiteral("Editing: ") + titleWithYear(movie));
}

void CataloguePage::clearForm() {
    selectedId = -1;
    titleEdit->clear();
    directorEdit->clear();
    for (int i = 0; i < MAX_ACTORS; i++) actorEdit[i]->clear();
    genresEdit->clear();
    yearSpin->setValue(0);
    ratingSpin->setValue(0.0);
    durationSpin->setValue(0);
    contentRatingEdit->clear();
    countryEdit->clear();
    languageEdit->clear();
    votesSpin->setValue(0);
    keywordsEdit->clear();
    linkEdit->clear();
    formTitle->setText(QStringLiteral("New movie"));
    updateButtons();
}

// Copies the form into a Movie. The backend does the full validation
// (title, year, rating, duplicates ...); here we only handle what the form can get wrong.
bool CataloguePage::readForm(Movie& out) {
    out = Movie();
    out.title = titleEdit->text().toStdString();
    out.director = directorEdit->text().toStdString();
    for (int i = 0; i < MAX_ACTORS; i++) out.addActor(actorEdit[i]->text().trimmed().toStdString());

    QStringList genreParts = genresEdit->text().split(QRegularExpression(QStringLiteral("[,|]")), Qt::SkipEmptyParts);
    int genresTyped = 0;
    for (int i = 0; i < genreParts.size(); i++) {
        QString genre = genreParts[i].trimmed();
        if (genre.isEmpty()) continue;
        genresTyped++;
        out.addGenre(genre.toStdString());       // ignores duplicates
    }
    if (genresTyped > MAX_GENRES) {
        showStatus(QStringLiteral("A movie can have at most %1 genres.").arg(MAX_GENRES), false);
        return false;
    }

    out.year = yearSpin->value();
    out.rating = ratingSpin->value();
    out.duration = durationSpin->value();
    out.contentRating = contentRatingEdit->text().toStdString();
    out.country = countryEdit->text().toStdString();
    out.language = languageEdit->text().toStdString();
    out.numVotes = votesSpin->value();
    out.plotKeywords = keywordsEdit->text().toStdString();
    out.imdbLink = linkEdit->text().toStdString();
    return true;
}

void CataloguePage::updateButtons() {
    bool hasSelection = selectedId >= 0;
    saveChangesButton->setEnabled(hasSelection);
    deleteButton->setEnabled(hasSelection);
}

void CataloguePage::showStatus(const QString& text, bool ok) {
    statusLabel->setStyleSheet(ok ? QStringLiteral("color: #46d369;") : QStringLiteral("color: #ff6b6b;"));
    statusLabel->setText(text);
}

void CataloguePage::updateSaveState() {
    unsavedLabel->setText(sys.hasUnsavedChanges()
        ? QStringLiteral("\u25CF Unsaved changes (saved automatically when you close the app)")
        : QStringLiteral("All changes saved."));
}

// ---------------------------------------------------------------------------
// Buttons
// ---------------------------------------------------------------------------
void CataloguePage::onAdd() {
    Movie movie;
    if (!readForm(movie)) return;
    int newId = -1;
    if (!sys.addMovie(movie, newId)) {
        showStatus(qs(sys.getLastMessage()), false);
        return;
    }
    QString message = qs(sys.getLastMessage());
    selectedId = newId;
    refreshList();
    selectInList(newId);
    const Movie* added = sys.getMovie(newId);
    if (added != nullptr) fillForm(*added);
    updateButtons();
    showStatus(message, true);
    updateSaveState();
    emit catalogueChanged();
}

void CataloguePage::onSaveChanges() {
    if (selectedId < 0) return;
    Movie movie;
    if (!readForm(movie)) return;
    if (!sys.updateMovie(selectedId, movie)) {
        showStatus(qs(sys.getLastMessage()), false);
        return;
    }
    QString message = qs(sys.getLastMessage());
    refreshList();
    const Movie* updated = sys.getMovie(selectedId);
    if (updated != nullptr) fillForm(*updated);
    showStatus(message, true);
    updateSaveState();
    emit catalogueChanged();
}

void CataloguePage::onDelete() {
    const Movie* movie = sys.getMovie(selectedId);
    if (movie == nullptr) return;
    QString name = titleWithYear(*movie);
    QMessageBox::StandardButton answer = QMessageBox::question(
        this, QStringLiteral("Delete movie"),
        QStringLiteral("Delete \"%1\"?\n\nIt will also be removed from every user's watchlist, favourites and history. "
                       "This cannot be undone.").arg(name),
        QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
    if (answer != QMessageBox::Yes) return;

    if (!sys.deleteMovie(selectedId)) {
        showStatus(qs(sys.getLastMessage()), false);
        return;
    }
    QString message = qs(sys.getLastMessage());
    clearForm();
    refreshList();
    showStatus(message, true);
    updateSaveState();
    emit catalogueChanged();
}

void CataloguePage::onClearForm() {
    clearForm();
    list->blockSignals(true);
    list->clearSelection();
    list->setCurrentRow(-1);
    list->blockSignals(false);
    statusLabel->clear();
}

void CataloguePage::onSaveToDisk() {
    bool ok = sys.saveCatalogue();
    showStatus(qs(sys.getLastMessage()), ok);
    updateSaveState();
}
