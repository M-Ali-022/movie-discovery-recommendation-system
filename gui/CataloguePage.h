#ifndef CATALOGUEPAGE_H
#define CATALOGUEPAGE_H

#include <QWidget>

#include "MovieRecommendationSystem.h"

class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;

// Catalogue tab: add a movie, edit a movie, delete a movie, save the catalogue.
// Every change goes through MovieRecommendationSystem, which keeps the AVL tree,
// hash table, graph and the users' lists consistent.
class CataloguePage : public QWidget {
    Q_OBJECT
public:
    explicit CataloguePage(MovieRecommendationSystem& system, QWidget* parent = nullptr);

    void refreshList();          // re-read the movie list (keeps the filter text)
    void updateSaveState();      // refresh the "unsaved changes" label

signals:
    void catalogueChanged();     // a movie was added, edited or deleted

private slots:
    void onFilterChanged();
    void onSelectionChanged();
    void onAdd();
    void onSaveChanges();
    void onDelete();
    void onClearForm();
    void onSaveToDisk();

private:
    bool readForm(Movie& out);                 // false (and shows a message) if the form is invalid
    void fillForm(const Movie& movie);
    void clearForm();
    void selectInList(int movieId);
    void updateButtons();
    void showStatus(const QString& text, bool ok);

    MovieRecommendationSystem& sys;
    int selectedId;                            // -1 = nothing selected (the form is for a NEW movie)

    QLineEdit* filterEdit;
    QListWidget* list;
    QLabel* listInfo;
    QLabel* formTitle;

    QLineEdit* titleEdit;
    QLineEdit* directorEdit;
    QLineEdit* actorEdit[MAX_ACTORS];
    QLineEdit* genresEdit;
    QSpinBox* yearSpin;
    QDoubleSpinBox* ratingSpin;
    QSpinBox* durationSpin;
    QLineEdit* contentRatingEdit;
    QLineEdit* countryEdit;
    QLineEdit* languageEdit;
    QSpinBox* votesSpin;
    QLineEdit* keywordsEdit;
    QLineEdit* linkEdit;

    QPushButton* addButton;
    QPushButton* saveChangesButton;
    QPushButton* deleteButton;
    QPushButton* diskButton;
    QLabel* statusLabel;
    QLabel* unsavedLabel;
};

#endif
