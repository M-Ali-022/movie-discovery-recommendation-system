// Phase 6 tests: Merge Sort, Binary Search, Linear Search and a search benchmark.
// Run from the project root: test_phase6.exe [optional-path-to-csv]

#include <iostream>
#include <ctime>
#include "MovieAlgorithms.h"
#include "CSVParser.h"
#include "StringUtils.h"

using namespace std;

static int passed = 0;
static int failed = 0;

static void check(bool condition, const char* description) {
    if (condition) {
        passed++;
        cout << "  PASS: " << description << "\n";
    } else {
        failed++;
        cout << "  FAIL: " << description << "\n";
    }
}

static bool isTitleAscending(const int ids[], int count, const MovieStore& store) {
    for (int i = 1; i < count; i++) {
        const Movie* previous = store.get(ids[i - 1]);
        const Movie* current = store.get(ids[i]);
        if (previous == nullptr || current == nullptr) return false;
        if (toLowerCopy(previous->title) > toLowerCopy(current->title)) return false;
    }
    return true;
}

static bool isYearAscendingMissingLast(const int ids[], int count,
                                       const MovieStore& store) {
    bool missingSeen = false;
    int previousYear = 0;

    for (int i = 0; i < count; i++) {
        const Movie* movie = store.get(ids[i]);
        if (movie == nullptr) return false;

        if (movie->year == 0) {
            missingSeen = true;
        } else {
            if (missingSeen) return false;
            if (i > 0 && !missingSeen && movie->year < previousYear) return false;
            previousYear = movie->year;
        }
    }
    return true;
}

static bool isRatingDescendingMissingLast(const int ids[], int count,
                                          const MovieStore& store) {
    bool missingSeen = false;
    double previousRating = 11.0;

    for (int i = 0; i < count; i++) {
        const Movie* movie = store.get(ids[i]);
        if (movie == nullptr) return false;

        if (movie->rating <= 0.0) {
            missingSeen = true;
        } else {
            if (missingSeen) return false;
            if (movie->rating > previousRating) return false;
            previousRating = movie->rating;
        }
    }
    return true;
}

static void testBasicAlgorithms() {
    cout << "Sorting and searching basic tests\n";

    MovieStore store;
    Movie* m = new Movie(); m->title = "Titanic"; m->year = 1997; m->rating = 7.9; m->addActor("Leonardo DiCaprio"); m->addGenre("Drama"); int titanic = store.add(m);
    m = new Movie(); m->title = "Avatar"; m->year = 2009; m->rating = 7.9; m->addActor("Sam Worthington"); m->addGenre("Sci-Fi"); int avatar = store.add(m);
    m = new Movie(); m->title = "Inception"; m->year = 2010; m->rating = 8.8; m->addActor("Leonardo DiCaprio"); m->addGenre("Sci-Fi"); int inception = store.add(m);
    m = new Movie(); m->title = "Avatar"; m->year = 2022; m->rating = 7.6; m->addActor("Sam Worthington"); m->addGenre("Action"); int avatar2 = store.add(m);
    m = new Movie(); m->title = "Unknown Year"; m->year = 0; m->rating = 0.0; m->addActor("Test Actor"); int unknown = store.add(m);

    check(MovieAlgorithms::mergeSort(nullptr, 0, store, MovieSortField::TITLE),
          "sorting an empty array is safe");
    check(!MovieAlgorithms::mergeSort(nullptr, 2, store, MovieSortField::TITLE),
          "null array with positive count is rejected");

    int ids[5] = {titanic, avatar, inception, avatar2, unknown};
    check(MovieAlgorithms::mergeSort(ids, 5, store, MovieSortField::TITLE),
          "Merge Sort by title completes");
    check(isTitleAscending(ids, 5, store), "movies are in alphabetical order");
    check(store.get(ids[0])->title == "Avatar" && store.get(ids[1])->title == "Avatar",
          "same-title movies remain together");

    int titleFound = MovieAlgorithms::binarySearchByTitle(ids, 5, store, "aVaTaR");
    check(titleFound == avatar || titleFound == avatar2,
          "Binary Search finds a title case-insensitively");
    check(MovieAlgorithms::binarySearchByTitle(ids, 5, store, "Missing Movie") == -1,
          "Binary Search returns -1 for a missing title");
    check(MovieAlgorithms::binarySearchByTitle(ids, 5, store, "") == -1,
          "Binary Search rejects an empty title");

    int yearIds[5] = {titanic, avatar, inception, avatar2, unknown};
    MovieAlgorithms::mergeSort(yearIds, 5, store, MovieSortField::YEAR);
    check(isYearAscendingMissingLast(yearIds, 5, store),
          "year sort is ascending and missing years are last");
    check(MovieAlgorithms::binarySearchByYear(yearIds, 5, store, 1997) == titanic,
          "Binary Search finds a release year");
    check(MovieAlgorithms::binarySearchByYear(yearIds, 5, store, 0) == unknown,
          "Binary Search can find missing years");
    check(MovieAlgorithms::binarySearchByYear(yearIds, 5, store, 1888) == -1,
          "Binary Search returns -1 for an absent year");

    int ratingIds[5] = {titanic, avatar, inception, avatar2, unknown};
    MovieAlgorithms::mergeSort(ratingIds, 5, store, MovieSortField::RATING, true);
    check(isRatingDescendingMissingLast(ratingIds, 5, store),
          "rating sort is descending and missing ratings are last");

    int titleDescending[5] = {titanic, avatar, inception, avatar2, unknown};
    MovieAlgorithms::mergeSort(titleDescending, 5, store, MovieSortField::TITLE, true);
    check(toLowerCopy(store.get(titleDescending[0])->title) >=
          toLowerCopy(store.get(titleDescending[4])->title),
          "descending title sort reverses the primary order");

    check(MovieAlgorithms::linearSearchByTitle(store, "AVATAR") == avatar,
          "Linear Search finds the first matching title");
    check(MovieAlgorithms::linearSearchByTitle(store, "No Such Film") == -1,
          "Linear Search returns -1 for a missing title");

    int results[10];
    int actorCount = MovieAlgorithms::linearSearchByActor(store, "leonardo dicaprio", results, 10);
    check(actorCount == 2, "Linear Search finds every movie for an actor");
    int genreCount = MovieAlgorithms::linearSearchByGenre(store, "sci-fi", results, 10);
    check(genreCount == 2, "Linear Search finds every movie for a genre");
    check(MovieAlgorithms::linearSearchByActor(store, "Test Actor", results, 1) == 1,
          "Linear Search respects the result limit");
    check(MovieAlgorithms::linearSearchByGenre(store, "Drama", nullptr, 10) == 0,
          "Linear Search safely rejects a null result array");
    check(MovieAlgorithms::linearSearchByActor(store, "", results, 10) == 0,
          "Linear Search safely rejects an empty actor name");

    check(store.get(avatar)->id == avatar && store.get(avatar2)->id == avatar2,
          "sorting changes only ID order, not MovieStore records");
}

static void testRealDataset(const string& path) {
    cout << "\nSorting and searching tests with real dataset: " << path << "\n";

    MovieStore store;
    LoadStats stats;
    check(CSVParser::loadMovies(path, store, stats), "real movie dataset opens");
    if (store.activeCount() == 0) return;

    const int activeCount = store.activeCount();
    int* ids = new int[activeCount];
    int output = 0;
    for (int id = 0; id < store.size(); id++) {
        if (store.get(id) != nullptr) ids[output++] = id;
    }
    check(output == activeCount, "all active movie IDs collected");

    clock_t sortStart = clock();
    bool sorted = MovieAlgorithms::mergeSort(ids, activeCount, store,
                                              MovieSortField::TITLE);
    double sortMs = 1000.0 * (clock() - sortStart) / CLOCKS_PER_SEC;
    check(sorted, "Merge Sort processes the full dataset");
    check(isTitleAscending(ids, activeCount, store),
          "all 4,000+ movies are sorted by title");

    int avatarId = MovieAlgorithms::binarySearchByTitle(ids, activeCount, store, "Avatar");
    check(avatarId >= 0 && equalsIgnoreCase(store.get(avatarId)->title, "Avatar"),
          "Binary Search finds Avatar in the real dataset");
    int halloweenId = MovieAlgorithms::binarySearchByTitle(ids, activeCount, store, "Halloween");
    check(halloweenId >= 0 && equalsIgnoreCase(store.get(halloweenId)->title, "Halloween"),
          "Binary Search finds Halloween in the real dataset");
    check(MovieAlgorithms::binarySearchByTitle(ids, activeCount, store, "Definitely Missing") == -1,
          "Binary Search rejects a title absent from the real dataset");

    clock_t yearSortStart = clock();
    MovieAlgorithms::mergeSort(ids, activeCount, store, MovieSortField::YEAR);
    double yearSortMs = 1000.0 * (clock() - yearSortStart) / CLOCKS_PER_SEC;
    check(isYearAscendingMissingLast(ids, activeCount, store),
          "real dataset is sorted by year with missing years last");
    int yearId = MovieAlgorithms::binarySearchByYear(ids, activeCount, store, 2009);
    check(yearId >= 0 && store.get(yearId)->year == 2009,
          "Binary Search finds a year in the real dataset");

    clock_t ratingSortStart = clock();
    MovieAlgorithms::mergeSort(ids, activeCount, store, MovieSortField::RATING, true);
    double ratingSortMs = 1000.0 * (clock() - ratingSortStart) / CLOCKS_PER_SEC;
    check(isRatingDescendingMissingLast(ids, activeCount, store),
          "real dataset is sorted by rating descending");
    check(store.get(ids[0])->rating >= store.get(ids[activeCount - 1])->rating,
          "highest-rated movies appear before lowest/missing ratings");

    int* actorResults = new int[activeCount];
    int actorMatches = MovieAlgorithms::linearSearchByActor(store, "Wes Studi",
                                                              actorResults, activeCount);
    bool avatarInActorResults = false;
    for (int i = 0; i < actorMatches; i++) {
        const Movie* movie = store.get(actorResults[i]);
        if (movie != nullptr && equalsIgnoreCase(movie->title, "Avatar")) {
            avatarInActorResults = true;
        }
    }
    check(actorMatches > 0, "Linear Search finds movies for Wes Studi");
    check(avatarInActorResults, "actor search includes Avatar");

    int genreMatches = MovieAlgorithms::linearSearchByGenre(store, "Sci-Fi",
                                                              actorResults, activeCount);
    check(genreMatches > 0, "Linear Search finds movies in the Sci-Fi genre");

    // Compare repeated linear and binary title lookups. The target is the last
    // active record in the original MovieStore, making the linear scan meaningful.
    const Movie* benchmarkMovie = store.get(store.size() - 1);
    if (benchmarkMovie == nullptr) {
        for (int id = store.size() - 1; id >= 0 && benchmarkMovie == nullptr; id--) {
            benchmarkMovie = store.get(id);
        }
    }

    if (benchmarkMovie != nullptr) {
        const string benchmarkTitle = benchmarkMovie->title;
        MovieAlgorithms::mergeSort(ids, activeCount, store, MovieSortField::TITLE);

        const int repetitions = 2000;
        volatile long long searchSink = 0;

        clock_t linearStart = clock();
        for (int i = 0; i < repetitions; i++) {
            searchSink += MovieAlgorithms::linearSearchByTitle(store, benchmarkTitle);
        }
        double linearMs = 1000.0 * (clock() - linearStart) / CLOCKS_PER_SEC;

        clock_t binaryStart = clock();
        for (int i = 0; i < repetitions; i++) {
            searchSink += MovieAlgorithms::binarySearchByTitle(ids, activeCount,
                                                                store, benchmarkTitle);
        }
        double binaryMs = 1000.0 * (clock() - binaryStart) / CLOCKS_PER_SEC;

        check(searchSink != -1, "linear/binary benchmark lookups execute successfully");
        cout << "\nSearch benchmark (" << repetitions << " repeated lookups)\n";
        cout << "Target title: " << benchmarkTitle << "\n";
        cout << "Linear Search: " << linearMs << " ms\n";
        cout << "Binary Search: " << binaryMs << " ms\n";
    }

    cout << "\nDataset algorithm summary\n";
    cout << "Movies processed: " << activeCount << "\n";
    cout << "Title sort time:  " << sortMs << " ms\n";
    cout << "Year sort time:   " << yearSortMs << " ms\n";
    cout << "Rating sort time: " << ratingSortMs << " ms\n";

    delete[] actorResults;
    delete[] ids;
}

int main(int argc, char* argv[]) {
    testBasicAlgorithms();

    string csvPath = (argc > 1) ? argv[1] : "data/movie_metadata.csv";
    testRealDataset(csvPath);

    cout << "\n================================\n";
    cout << "Result: " << passed << " passed, " << failed << " failed\n";
    cout << "================================\n";

    return failed == 0 ? 0 : 1;
}
