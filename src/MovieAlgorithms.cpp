#include "MovieAlgorithms.h"
#include "StringUtils.h"

namespace {

// Returns true when a should appear before b in the requested order.
bool comesBefore(int idA, int idB, const MovieStore& store,
                 MovieSortField field, bool descending) {
    const Movie* a = store.get(idA);
    const Movie* b = store.get(idB);

    // Invalid/deleted IDs are kept at the end, whatever the sort direction.
    if (a == nullptr && b == nullptr) return idA < idB;
    if (a == nullptr) return false;
    if (b == nullptr) return true;

    int primaryComparison = 0;

    if (field == MovieSortField::TITLE) {
        const std::string titleA = toLowerCopy(a->title);
        const std::string titleB = toLowerCopy(b->title);
        if (titleA < titleB) primaryComparison = -1;
        else if (titleA > titleB) primaryComparison = 1;
    } else if (field == MovieSortField::YEAR) {
        // Year 0 means missing. Missing values remain last for both directions.
        if (a->year == 0 && b->year != 0) return false;
        if (a->year != 0 && b->year == 0) return true;
        if (a->year < b->year) primaryComparison = -1;
        else if (a->year > b->year) primaryComparison = 1;
    } else { // MovieSortField::RATING
        // Rating 0 means missing. Missing values remain last for both directions.
        if (a->rating <= 0.0 && b->rating > 0.0) return false;
        if (a->rating > 0.0 && b->rating <= 0.0) return true;
        if (a->rating < b->rating) primaryComparison = -1;
        else if (a->rating > b->rating) primaryComparison = 1;
    }

    if (primaryComparison != 0) {
        return descending ? primaryComparison > 0 : primaryComparison < 0;
    }

    // Deterministic tie-breakers make search ordering predictable.
    const std::string titleA = toLowerCopy(a->title);
    const std::string titleB = toLowerCopy(b->title);
    if (titleA != titleB) return titleA < titleB;

    // Known years before missing years in ties.
    if (a->year == 0 && b->year != 0) return false;
    if (a->year != 0 && b->year == 0) return true;
    if (a->year != b->year) return a->year < b->year;

    return idA < idB;
}

void mergeRuns(int ids[], int temporary[], int left, int middle, int right,
               const MovieStore& store, MovieSortField field, bool descending) {
    int i = left;
    int j = middle + 1;
    int output = left;

    while (i <= middle && j <= right) {
        // Choosing the left item when equal keeps Merge Sort stable.
        if (comesBefore(ids[j], ids[i], store, field, descending)) {
            temporary[output++] = ids[j++];
        } else {
            temporary[output++] = ids[i++];
        }
    }

    while (i <= middle) temporary[output++] = ids[i++];
    while (j <= right) temporary[output++] = ids[j++];

    for (int k = left; k <= right; k++) ids[k] = temporary[k];
}

void mergeSortRecursive(int ids[], int temporary[], int left, int right,
                        const MovieStore& store, MovieSortField field,
                        bool descending) {
    if (left >= right) return;

    int middle = left + (right - left) / 2;
    mergeSortRecursive(ids, temporary, left, middle, store, field, descending);
    mergeSortRecursive(ids, temporary, middle + 1, right, store, field, descending);
    mergeRuns(ids, temporary, left, middle, right, store, field, descending);
}

// A year of 0 means missing and is treated as a value after all known years.
int yearSortKey(const Movie* movie) {
    return movie->year == 0 ? 2147483647 : movie->year;
}

} // namespace

bool MovieAlgorithms::mergeSort(int ids[], int count, const MovieStore& store,
                                MovieSortField field, bool descending) {
    if (count < 0 || (count > 0 && ids == nullptr)) return false;
    if (count <= 1) return true;

    int* temporary = new int[count];
    mergeSortRecursive(ids, temporary, 0, count - 1, store, field, descending);
    delete[] temporary;
    return true;
}

int MovieAlgorithms::binarySearchByTitle(const int sortedIds[], int count,
                                         const MovieStore& store,
                                         const std::string& title) {
    if (sortedIds == nullptr || count <= 0 || title.empty()) return -1;

    const std::string target = toLowerCopy(title);
    int low = 0;
    int high = count;

    // Lower-bound search: find the first title that is not alphabetically
    // before the requested title. The array must be title-ascending sorted.
    while (low < high) {
        int middle = low + (high - low) / 2;
        const Movie* movie = store.get(sortedIds[middle]);
        if (movie == nullptr) {
            high = middle;
            continue;
        }

        if (toLowerCopy(movie->title) < target) low = middle + 1;
        else high = middle;
    }

    if (low >= count) return -1;
    const Movie* found = store.get(sortedIds[low]);
    if (found != nullptr && toLowerCopy(found->title) == target) {
        return sortedIds[low];
    }
    return -1;
}

int MovieAlgorithms::binarySearchByYear(const int sortedIds[], int count,
                                        const MovieStore& store, int year) {
    if (sortedIds == nullptr || count <= 0 || year < 0) return -1;

    const int target = (year == 0) ? 2147483647 : year;
    int low = 0;
    int high = count;

    // Lower-bound search over IDs sorted by year ascending. A missing year
    // (0) is sorted after all known years by mergeSort().
    while (low < high) {
        int middle = low + (high - low) / 2;
        const Movie* movie = store.get(sortedIds[middle]);
        if (movie == nullptr) {
            high = middle;
            continue;
        }

        if (yearSortKey(movie) < target) low = middle + 1;
        else high = middle;
    }

    if (low >= count) return -1;
    const Movie* found = store.get(sortedIds[low]);
    if (found != nullptr && found->year == year) return sortedIds[low];
    return -1;
}

int MovieAlgorithms::linearSearchByTitle(const MovieStore& store,
                                         const std::string& title) {
    if (title.empty()) return -1;

    for (int id = 0; id < store.size(); id++) {
        const Movie* movie = store.get(id);
        if (movie != nullptr && equalsIgnoreCase(movie->title, title)) {
            return id;
        }
    }
    return -1;
}

int MovieAlgorithms::linearSearchByActor(const MovieStore& store,
                                         const std::string& actor,
                                         int results[], int maxResults) {
    if (actor.empty() || results == nullptr || maxResults <= 0) return 0;

    int found = 0;
    for (int id = 0; id < store.size() && found < maxResults; id++) {
        const Movie* movie = store.get(id);
        if (movie != nullptr && movie->hasActor(actor)) {
            results[found++] = id;
        }
    }
    return found;
}

int MovieAlgorithms::linearSearchByGenre(const MovieStore& store,
                                         const std::string& genre,
                                         int results[], int maxResults) {
    if (genre.empty() || results == nullptr || maxResults <= 0) return 0;

    int found = 0;
    for (int id = 0; id < store.size() && found < maxResults; id++) {
        const Movie* movie = store.get(id);
        if (movie != nullptr && movie->hasGenre(genre)) {
            results[found++] = id;
        }
    }
    return found;
}
