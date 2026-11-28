#include "MoviePicker.h"
#include "GuiHelpers.h"

#include <QCompleter>
#include <QLineEdit>

MoviePicker::MoviePicker(QWidget* parent) : QComboBox(parent) {
    setEditable(true);
    setInsertPolicy(QComboBox::NoInsert);
    setMaxVisibleItems(12);
    QCompleter* completer = new QCompleter(model(), this);
    completer->setFilterMode(Qt::MatchContains);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    setCompleter(completer);
}

void MoviePicker::reload(MovieRecommendationSystem& sys) {
    clear();
    ResultList all(sys.getMovieSlotCount());
    sys.getSortedMovies(MovieSortField::TITLE, false, all);
    for (int i = 0; i < all.count; i++) {
        const Movie* movie = sys.getMovie(all.ids[i]);
        if (movie != nullptr) addItem(titleWithYear(*movie), all.ids[i]);
    }
    setCurrentIndex(-1);
    lineEdit()->setPlaceholderText(QStringLiteral("Type or choose a movie..."));
}

int MoviePicker::selectedMovieId() const {
    int index = findText(currentText().trimmed(), Qt::MatchFixedString);   // not case-sensitive
    return index < 0 ? -1 : itemData(index).toInt();
}

bool MoviePicker::selectMovie(int movieId) {
    int index = findData(movieId);
    if (index < 0) return false;
    setCurrentIndex(index);
    return true;
}
