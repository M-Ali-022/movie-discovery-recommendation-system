#ifndef MOVIEPICKER_H
#define MOVIEPICKER_H

#include <QComboBox>

#include "MovieRecommendationSystem.h"

// An editable drop-down listing every movie A-Z ("Avatar (2009)").
// Type to filter, or open the list. Used by the Connections tab.
class MoviePicker : public QComboBox {
    Q_OBJECT
public:
    explicit MoviePicker(QWidget* parent = nullptr);

    // Refills the list from the catalogue (Merge Sort, A-Z).
    void reload(MovieRecommendationSystem& system);

    // ID of the movie whose text is in the box, or -1 if the text matches nothing.
    int selectedMovieId() const;

    // Selects this movie. Returns false if it is not in the list.
    bool selectMovie(int movieId);
};

#endif
