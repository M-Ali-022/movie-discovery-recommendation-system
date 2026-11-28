// Phase 4 tests: HashTable actor and genre indexes.
// Run from the project root:
//   test_phase4.exe [optional-path-to-csv]

#include <iostream>
#include <ctime>
#include "HashTable.h"
#include "CSVParser.h"

using namespace std;

static int passed = 0;
static int failed = 0;

static void check(bool condition, const char* name) {
    if (condition) {
        passed++;
        cout << "  PASS: " << name << "\n";
    } else {
        failed++;
        cout << "  FAIL: " << name << "\n";
    }
}

static bool containsId(const int ids[], int count, int target) {
    for (int i = 0; i < count; i++) {
        if (ids[i] == target) return true;
    }
    return false;
}

static void testBasicHashTable() {
    cout << "HashTable basic tests\n";

    MovieStore store;

    Movie* first = new Movie();
    first->title = "The Matrix";
    first->year = 1999;
    first->addActor("Keanu Reeves");
    first->addActor("Carrie-Anne Moss");
    first->addGenre("Action");
    first->addGenre("Sci-Fi");
    int firstId = store.add(first);

    Movie* second = new Movie();
    second->title = "John Wick";
    second->year = 2014;
    second->addActor("Keanu Reeves");
    second->addActor("Willem Dafoe");
    second->addGenre("Action");
    second->addGenre("Thriller");
    int secondId = store.add(second);

    // One bucket forces every distinct actor/genre key to collide.
    HashTable table(1);

    check(table.uniqueActorCount() == 0 && table.uniqueGenreCount() == 0,
          "new hash table starts empty");

    int results[20];
    check(table.findMoviesByActor("Keanu Reeves", results, 20) == 0,
          "search in an empty table returns no results");

    check(!table.insertMovie(99, store), "invalid movie ID is rejected");
    check(table.insertMovie(firstId, store), "first movie is indexed");
    check(table.insertMovie(secondId, store), "second movie is indexed");

    int keanuCount = table.findMoviesByActor("Keanu Reeves", results, 20);
    check(keanuCount == 2 && containsId(results, keanuCount, firstId) &&
          containsId(results, keanuCount, secondId),
          "one actor correctly maps to multiple movies");

    int carrieCount = table.findMoviesByActor("CARRIE-ANNE MOSS", results, 20);
    check(carrieCount == 1 && results[0] == firstId,
          "actor lookup is case-insensitive");

    int actionCount = table.findMoviesByGenre("action", results, 20);
    check(actionCount == 2 && containsId(results, actionCount, firstId) &&
          containsId(results, actionCount, secondId),
          "one genre correctly maps to multiple movies");

    int sciFiCount = table.findMoviesByGenre("SCI-FI", results, 20);
    check(sciFiCount == 1 && results[0] == firstId,
          "genre lookup is case-insensitive");

    check(table.hasActor("willem dafoe") && table.hasGenre("thriller"),
          "hasActor and hasGenre find existing keys");
    check(!table.hasActor("Unknown Actor") && !table.hasGenre("Unknown Genre"),
          "hasActor and hasGenre reject missing keys");

    check(table.getBucketCount() == 1,
          "test table keeps one bucket to force collisions");
    check(table.uniqueActorCount() == 3 && table.uniqueGenreCount() == 3,
          "separate chaining preserves different keys in the same bucket");

    int linksBeforeDuplicate = table.actorMovieLinkCountValue();
    check(table.insertMovie(firstId, store), "re-indexing a valid movie is safe");
    check(table.actorMovieLinkCountValue() == linksBeforeDuplicate,
          "duplicate movie-ID links are not added");

    check(table.findMoviesByActor("Keanu Reeves", results, 1) == 1,
          "result limit is respected");
    check(table.findMoviesByActor("   ", results, 20) == 0,
          "empty search key returns no results");

    check(table.removeMovie(firstId, store), "remove movie associations");
    keanuCount = table.findMoviesByActor("Keanu Reeves", results, 20);
    check(keanuCount == 1 && results[0] == secondId,
          "removing one movie keeps another movie under the same actor");
    check(!table.hasActor("Carrie-Anne Moss") && !table.hasGenre("Sci-Fi"),
          "unused actor and genre entries are deleted");
    check(!table.removeMovie(firstId, store),
          "removing the same movie associations twice returns false");

    table.clear();
    check(table.uniqueActorCount() == 0 && table.uniqueGenreCount() == 0 &&
          table.actorMovieLinkCountValue() == 0 &&
          table.genreMovieLinkCountValue() == 0,
          "clear removes all actor and genre entries");
}

static void testRealDataset(const string& csvPath) {
    cout << "\nHashTable test with real dataset: " << csvPath << "\n";

    MovieStore store;
    LoadStats stats;
    bool opened = CSVParser::loadMovies(csvPath, store, stats);
    check(opened, "real movie dataset opens");
    if (!opened) return;

    HashTable table;
    clock_t start = clock();
    int moviesProcessed = table.build(store);
    double elapsedMs = 1000.0 * (clock() - start) / CLOCKS_PER_SEC;

    check(moviesProcessed == store.activeCount(),
          "every active movie was processed");
    check(table.uniqueActorCount() > 0 && table.uniqueGenreCount() > 0,
          "actor and genre keys were created");

    // Work out the expected number of actor/movie and genre/movie links.
    int expectedActorLinks = 0;
    int expectedGenreLinks = 0;

    for (int id = 0; id < store.size(); id++) {
        Movie* movie = store.get(id);
        if (movie == nullptr) continue;
        expectedActorLinks += movie->actorCount;
        expectedGenreLinks += movie->genreCount;
    }

    check(table.actorMovieLinkCountValue() == expectedActorLinks,
          "all actor-to-movie links are indexed exactly once");
    check(table.genreMovieLinkCountValue() == expectedGenreLinks,
          "all genre-to-movie links are indexed exactly once");

    // Verify that every movie can be found under each of its own actors and genres.
    int results[6000];
    bool allActorsFound = true;
    bool allGenresFound = true;

    for (int id = 0; id < store.size(); id++) {
        Movie* movie = store.get(id);
        if (movie == nullptr) continue;

        for (int a = 0; a < movie->actorCount; a++) {
            int count = table.findMoviesByActor(movie->actors[a], results, 6000);
            if (!containsId(results, count, id)) allActorsFound = false;
        }

        for (int g = 0; g < movie->genreCount; g++) {
            int count = table.findMoviesByGenre(movie->genres[g], results, 6000);
            if (!containsId(results, count, id)) allGenresFound = false;
        }
    }

    check(allActorsFound, "every movie is retrievable through each of its actors");
    check(allGenresFound, "every movie is retrievable through each of its genres");

    // Test a real actor and genre taken from the first loaded movie.
    Movie* firstMovie = store.get(0);
    if (firstMovie != nullptr && firstMovie->actorCount > 0) {
        int count = table.findMoviesByActor(firstMovie->actors[0], results, 6000);
        check(count > 0 && containsId(results, count, firstMovie->id),
              "real actor lookup returns the expected movie");
    } else {
        check(false, "first movie has an actor for the lookup test");
    }

    if (firstMovie != nullptr && firstMovie->genreCount > 0) {
        int count = table.findMoviesByGenre(firstMovie->genres[0], results, 6000);
        check(count > 0 && containsId(results, count, firstMovie->id),
              "real genre lookup returns the expected movie");
    } else {
        check(false, "first movie has a genre for the lookup test");
    }

    cout << "\nHash Table dataset summary\n";
    cout << "Movies processed:       " << moviesProcessed << "\n";
    cout << "Unique actors:          " << table.uniqueActorCount() << "\n";
    cout << "Unique genres:          " << table.uniqueGenreCount() << "\n";
    cout << "Actor/movie links:      " << table.actorMovieLinkCountValue() << "\n";
    cout << "Genre/movie links:      " << table.genreMovieLinkCountValue() << "\n";
    cout << "Buckets per index:      " << table.getBucketCount() << "\n";
    cout << "Index build time:       " << elapsedMs << " ms\n";
}

int main(int argc, char* argv[]) {
    testBasicHashTable();

    string csvPath = (argc > 1) ? argv[1] : "data/movie_metadata.csv";
    testRealDataset(csvPath);

    cout << "\n================================\n";
    cout << "Result: " << passed << " passed, " << failed << " failed\n";
    cout << "================================\n";

    return failed == 0 ? 0 : 1;
}
