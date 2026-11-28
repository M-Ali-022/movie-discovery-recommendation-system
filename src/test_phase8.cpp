// Phase 8 tests: MovieRecommendationSystem (the class the GUI will use).
// Uses a temporary copy of the dataset so your real data/ folder is never changed.
//
// Build:  g++ -std=c++17 -Wall -Wextra -Isrc <all src/*.cpp except other test_phase files> -o test_phase8
// Run from the project folder (it needs data/movie_metadata.csv).

#include <iostream>
#include <filesystem>
#include "MovieRecommendationSystem.h"
#include "StringUtils.h"

using namespace std;
namespace fs = std::filesystem;

static int passed = 0;
static int failed = 0;

static void check(bool condition, const char* description) {
    if (condition) { passed++; cout << "  PASS: " << description << "\n"; }
    else           { failed++; cout << "  FAIL: " << description << "\n"; }
}

static const char* TEST_DIR = "test_data_phase8";

static bool contains(const ResultList& list, int id) {
    for (int i = 0; i < list.count; i++) if (list.ids[i] == id) return true;
    return false;
}

static bool hasDuplicates(const ResultList& list) {
    for (int i = 0; i < list.count; i++)
        for (int j = i + 1; j < list.count; j++)
            if (list.ids[i] == list.ids[j]) return true;
    return false;
}

static Movie makeMovie(const string& title, int year, double rating) {
    Movie m;
    m.title = title;
    m.year = year;
    m.rating = rating;
    m.duration = 120;
    m.director = "Test Director";
    m.addActor("Zed Testactor");
    m.addActor("Johnny Depp");
    m.addGenre("Action");
    m.addGenre("Sci-Fi");
    return m;
}

int main() {
    // ---- set up a throw-away data folder ----
    fs::remove_all(TEST_DIR);
    fs::create_directories(TEST_DIR);
    fs::copy_file("data/movie_metadata.csv", string(TEST_DIR) + "/movie_metadata.csv");

    cout << "=== Start-up ===\n";
    int totalMovies = 0;
    int avatarId = -1;
    int depp1 = -1;
    {
        MovieRecommendationSystem sys;
        check(sys.initialize(TEST_DIR), "initialize loads the dataset");
        check(!sys.initialize(TEST_DIR), "second initialize is refused");
        totalMovies = sys.getMovieCount();
        check(totalMovies > 4000, "more than 4000 movies loaded");

        ResultList all(sys.getMovieSlotCount());
        sys.getAllMovies(all);
        check(all.count == totalMovies, "getAllMovies returns every movie");

        cout << "\n=== Users ===\n";
        check(!sys.hasCurrentUser(), "no user is signed in at first");
        check(!sys.addToWatchlist(0), "watchlist needs a signed-in user");
        check(!sys.createUser("bad name!"), "invalid username rejected");
        check(!sys.createUser(""), "empty username rejected");
        check(sys.createUser("alice"), "create profile 'alice'");
        check(sys.getCurrentUsername() == "alice", "alice is signed in");
        check(!sys.createUser("alice"), "duplicate profile rejected");
        check(sys.createUser("bob"), "create profile 'bob'");
        check(!sys.selectUser("nobody"), "selecting an unknown profile fails");
        check(sys.getCurrentUsername() == "bob", "failed select keeps current user");
        string names[10];
        int userCount = sys.listUsers(names, 10);
        check(userCount == 2 && names[0] == "alice" && names[1] == "bob", "listUsers returns both profiles A-Z");
        check(sys.selectUser("alice"), "select alice");

        cout << "\n=== Searching ===\n";
        ResultList results(sys.getMovieSlotCount());
        sys.searchByTitle("avatar", results);
        check(results.count >= 1, "title search finds 'avatar'");
        avatarId = results.count > 0 ? results.ids[0] : -1;
        check(avatarId >= 0 && sys.getMovie(avatarId) != nullptr, "found movie ID is valid");
        sys.searchByTitle("AVATAR", results);
        check(results.count >= 1, "title search ignores letter case");
        sys.searchByTitle("zzzzqqqq", results);
        check(results.count == 0, "title search with no match returns nothing");
        sys.searchByTitle("   ", results);
        check(results.count == 0, "blank title search returns nothing");

        // Cross-check the hash table against a plain brute-force scan.
        sys.searchByActor("Johnny Depp", results);
        int brute = 0;
        for (int id = 0; id < sys.getMovieSlotCount(); id++) {
            const Movie* m = sys.getMovie(id);
            if (m != nullptr && m->hasActor("Johnny Depp")) brute++;
        }
        check(results.count == brute && brute > 5, "actor search (hash table) matches brute force");
        check(!hasDuplicates(results), "actor results have no duplicates");
        depp1 = results.count > 0 ? results.ids[0] : -1;
        int previousYear = 0;
        bool oldestFirst = true;
        for (int i = 0; i < results.count; i++) {
            int y = sys.getMovie(results.ids[i])->year;
            if (y != 0 && y < previousYear) oldestFirst = false;
            if (y != 0) previousYear = y;
        }
        check(oldestFirst, "actor filmography is ordered oldest first");
        sys.searchByActor("depp", results);
        check(results.count > 5, "partial actor name 'depp' falls back to a scan");

        sys.searchByGenre("sci-fi", results);
        brute = 0;
        for (int id = 0; id < sys.getMovieSlotCount(); id++) {
            const Movie* m = sys.getMovie(id);
            if (m != nullptr && m->hasGenre("Sci-Fi")) brute++;
        }
        check(results.count == brute && brute > 50, "genre search matches brute force");

        sys.searchByYear(2009, results);
        brute = 0;
        for (int id = 0; id < sys.getMovieSlotCount(); id++) {
            const Movie* m = sys.getMovie(id);
            if (m != nullptr && m->year == 2009) brute++;
        }
        bool allYear = true;
        for (int i = 0; i < results.count; i++) if (sys.getMovie(results.ids[i])->year != 2009) allYear = false;
        check(results.count == brute && brute > 50 && allYear, "year search (binary search) matches brute force");
        sys.searchByYear(1700, results);
        check(results.count == 0, "year with no movies returns nothing");

        sys.searchByRatingRange(8.5, 10.0, results);
        brute = 0;
        for (int id = 0; id < sys.getMovieSlotCount(); id++) {
            const Movie* m = sys.getMovie(id);
            if (m != nullptr && m->rating >= 8.5 && m->rating <= 10.0) brute++;
        }
        bool inRange = true, descending = true;
        for (int i = 0; i < results.count; i++) {
            double r = sys.getMovie(results.ids[i])->rating;
            if (r < 8.5 || r > 10.0) inRange = false;
            if (i > 0 && r > sys.getMovie(results.ids[i - 1])->rating) descending = false;
        }
        check(results.count == brute && brute > 10 && inRange, "rating range search matches brute force");
        check(descending, "rating range results are highest first");
        int forward = sys.searchByRatingRange(7.0, 7.5, results);
        int swapped = sys.searchByRatingRange(7.5, 7.0, results);
        check(forward == swapped && forward > 0, "reversed rating range is handled");

        check(sys.findMovieByTitle("avatar") >= 0, "binary search finds exact title");
        check(sys.findMovieByTitle("AVATAR", 2009) >= 0, "AVL search finds title + year");
        check(sys.findMovieByTitle("avatar", 1900) == -1, "AVL search rejects wrong year");
        check(sys.findMovieByTitle("not a real movie") == -1, "unknown exact title returns -1");

        cout << "\n=== Sorting & genres ===\n";
        sys.getSortedMovies(MovieSortField::RATING, true, results);
        bool sortedByRating = true;
        for (int i = 1; i < results.count; i++) {
            double a = sys.getMovie(results.ids[i - 1])->rating, b = sys.getMovie(results.ids[i])->rating;
            if (b > 0 && a < b) sortedByRating = false;
        }
        check(results.count == totalMovies && sortedByRating, "sort by rating (descending)");
        sys.getSortedMovies(MovieSortField::TITLE, false, results);
        bool sortedByTitle = true;
        for (int i = 1; i < results.count; i++) {
            if (toLowerCopy(sys.getMovie(results.ids[i - 1])->title) > toLowerCopy(sys.getMovie(results.ids[i])->title)) sortedByTitle = false;
        }
        check(sortedByTitle, "sort by title (A-Z)");
        sys.searchByGenre("action", results);
        sys.sortMovies(results, MovieSortField::YEAR, false);
        bool sortedByYear = results.count > 1;
        for (int i = 1; i < results.count; i++) {
            int a = sys.getMovie(results.ids[i - 1])->year, b = sys.getMovie(results.ids[i])->year;
            if (b != 0 && a > b) sortedByYear = false;
        }
        check(sortedByYear, "sortMovies re-orders an existing result list");
        string genres[100];
        int genreCount = sys.listGenres(genres, 100);
        bool genresSorted = true;
        for (int i = 1; i < genreCount; i++) if (toLowerCopy(genres[i - 1]) >= toLowerCopy(genres[i])) genresSorted = false;
        check(genreCount > 10 && genresSorted, "listGenres returns distinct genres A-Z");

        cout << "\n=== Watchlist / favourites / history ===\n";
        check(sys.addToWatchlist(avatarId), "add to watchlist");
        check(!sys.addToWatchlist(avatarId), "duplicate watchlist entry rejected");
        check(sys.isInWatchlist(avatarId), "isInWatchlist is true");
        check(!sys.addToWatchlist(99999999), "invalid movie ID rejected");
        check(sys.addToFavourites(avatarId), "add to favourites");
        check(!sys.addToFavourites(avatarId), "duplicate favourite rejected");
        check(sys.addToFavourites(depp1), "add a second favourite");
        check(sys.removeFromFavourites(depp1), "remove favourite");
        check(!sys.removeFromFavourites(depp1), "removing a missing favourite fails");
        check(sys.isInWatchlist(avatarId) && sys.isFavourite(avatarId), "lists are independent");
        check(sys.openMovie(avatarId) != nullptr, "openMovie returns the movie");
        sys.openMovie(depp1);
        sys.getRecentlyViewed(results);
        check(results.count == 2 && results.ids[0] == depp1 && results.ids[1] == avatarId, "recently viewed is newest first");
        check(sys.openMovie(-5) == nullptr, "openMovie rejects bad ID");

        sys.selectUser("bob");
        sys.getWatchlist(results);
        check(results.count == 0, "bob does not see alice's watchlist");
        sys.selectUser("alice");

        cout << "\n=== Recommendations ===\n";
        Recommendation recs[15];
        int n = sys.getRecommendations(avatarId, recs, 15);
        bool noSelf = true, scoresDescending = true, noDuplicates = true;
        for (int i = 0; i < n; i++) {
            if (recs[i].movieId == avatarId) noSelf = false;
            if (i > 0 && recs[i].score > recs[i - 1].score) scoresDescending = false;
            for (int j = i + 1; j < n; j++) if (recs[i].movieId == recs[j].movieId) noDuplicates = false;
        }
        check(n == 15, "15 recommendations returned");
        check(noSelf, "the selected movie is not recommended");
        check(noDuplicates, "no duplicate recommendations");
        check(scoresDescending, "recommendations are best first");
        check(recs[0].score == recs[0].sharedActorCount * 3 + recs[0].sharedGenreCount, "score = 3*actors + genres");
        check(!sys.describeConnection(avatarId, recs[0].movieId).empty(), "recommendation has a readable reason");
        check(sys.getRecommendations(-1, recs, 15) == 0, "recommendations for a bad ID return nothing");

        n = sys.getRecommendationsFromFavourites(recs, 10);
        bool noFavouriteInList = true;
        for (int i = 0; i < n; i++) if (sys.isFavourite(recs[i].movieId)) noFavouriteInList = false;
        check(n > 0 && n <= 10, "favourites-based recommendations returned");
        check(noFavouriteInList, "favourites are never recommended");
        sys.selectUser("bob");
        check(sys.getRecommendationsFromFavourites(recs, 10) == 0, "no favourites -> no favourite-based recommendations");
        sys.selectUser("alice");

        cout << "\n=== Connections & actors ===\n";
        ResultList path(sys.getMovieSlotCount());
        int someOther = results.count > 0 ? results.ids[0] : avatarId;
        int length = sys.findConnection(avatarId, recs[0].movieId, path);
        check(length >= 2 && path.ids[0] == avatarId && path.ids[length - 1] == recs[0].movieId, "path starts and ends correctly");
        bool hopsExplained = true;
        for (int i = 0; i + 1 < length; i++) if (sys.describeConnection(path.ids[i], path.ids[i + 1]).empty()) hopsExplained = false;
        check(hopsExplained, "every hop has a shared actor/genre explanation");
        check(sys.findConnection(avatarId, avatarId, path) == 1, "a movie connected to itself is a path of 1");
        check(sys.findConnection(avatarId, -3, path) == 0, "connection with a bad ID returns nothing");
        (void)someOther;

        ResultList costars(sys.getMovieSlotCount());
        int c = sys.getCoStarMovies(avatarId, costars);
        bool costarOk = c > 0 && !contains(costars, avatarId) && !hasDuplicates(costars);
        const Movie* avatar = sys.getMovie(avatarId);
        for (int i = 0; i < costars.count && costarOk; i++) {
            const Movie* other = sys.getMovie(costars.ids[i]);
            bool shares = false;
            for (int a = 0; a < avatar->actorCount; a++) if (other->hasActor(avatar->actors[a])) shares = true;
            if (!shares) costarOk = false;
        }
        check(costarOk, "co-star movies share an actor, exclude the movie itself, have no duplicates");

        ResultList visited(100);
        int dfsCount = sys.exploreFrom(avatarId, visited);
        check(dfsCount == 100 && visited.ids[0] == avatarId && !hasDuplicates(visited), "DFS exploration visits distinct movies");

        cout << "\n=== Catalogue management ===\n";
        Movie bad;
        int newId = -1;
        check(!sys.addMovie(bad, newId), "movie without a title rejected");
        Movie badYear = makeMovie("Year Test", 1500, 5.0);
        check(!sys.addMovie(badYear, newId), "invalid year rejected");
        Movie badRating = makeMovie("Rating Test", 2020, 11.0);
        check(!sys.addMovie(badRating, newId), "invalid rating rejected");
        Movie newMovie = makeMovie("Zebra Test Movie, The \"Remix\"", 2030, 9.9);
        check(sys.addMovie(newMovie, newId) && newId >= totalMovies, "add movie gets a NEW ID");
        int ignoredId = -1;
        check(!sys.addMovie(newMovie, ignoredId) && ignoredId == -1, "duplicate title + year rejected");
        check(sys.getMovieCount() == totalMovies + 1, "movie count increased");
        check(sys.findMovieByTitle("zebra test movie, the \"remix\"", 2030) == newId, "added movie found in AVL tree");
        sys.searchByActor("zed testactor", results);
        check(results.count == 1 && results.ids[0] == newId, "added movie found in hash table");
        sys.searchByYear(2030, results);
        check(results.count == 1, "added movie found by year (sorted cache refreshed)");
        check(sys.getRecommendations(newId, recs, 5) > 0, "added movie appears in the graph");
        check(sys.hasUnsavedChanges(), "unsaved changes are tracked");

        // update
        Movie updated = makeMovie("Aardvark Updated", 2031, 8.0);
        updated.actorCount = 0;
        updated.addActor("Newname Actor");
        check(sys.updateMovie(newId, updated), "update movie");
        check(sys.findMovieByTitle("Aardvark Updated", 2031) == newId, "new title is searchable");
        check(sys.findMovieByTitle("Zebra Test Movie, The \"Remix\"", 2030) == -1, "old title is gone from the AVL tree");
        sys.searchByActor("zed testactor", results);
        check(results.count == 0, "old actor no longer maps to the movie");
        sys.searchByActor("newname actor", results);
        check(results.count == 1, "new actor maps to the movie");
        Movie clash = makeMovie("Avatar", 2009, 5.0);
        check(!sys.updateMovie(newId, clash), "update that creates a duplicate is rejected");
        check(sys.findMovieByTitle("Aardvark Updated", 2031) == newId, "rejected update changes nothing");
        check(!sys.updateMovie(-1, updated), "update of a bad ID fails");

        // delete + cascade
        check(sys.addToWatchlist(newId) && sys.addToFavourites(newId), "put the new movie in alice's lists");
        sys.openMovie(newId);
        sys.selectUser("bob");
        sys.addToWatchlist(newId);                      // bob's file also references it
        sys.selectUser("alice");
        check(sys.deleteMovie(newId), "delete movie");
        check(sys.getMovie(newId) == nullptr, "record is gone");
        check(sys.findMovieByTitle("Aardvark Updated", 2031) == -1, "gone from the AVL tree");
        sys.searchByActor("newname actor", results);
        check(results.count == 0, "gone from the hash table");
        sys.searchByGenre("action", results);
        check(!contains(results, newId), "gone from genre results");
        check(!sys.isInWatchlist(newId) && !sys.isFavourite(newId), "removed from alice's lists");
        sys.getRecentlyViewed(results);
        check(!contains(results, newId), "removed from alice's history");
        check(sys.getRecommendations(newId, recs, 5) == 0, "deleted movie has no recommendations");
        check(sys.findConnection(avatarId, newId, path) == 0, "deleted movie is not in the graph");
        check(sys.getMovieCount() == totalMovies, "movie count back to the original");
        check(!sys.deleteMovie(newId), "deleting twice fails");
        sys.selectUser("bob");
        sys.getWatchlist(results);
        check(!contains(results, newId) && results.count == 0, "removed from bob's saved profile too");
        sys.selectUser("alice");

        // delete an ORIGINAL movie in the middle, so IDs after it must stay stable
        const Movie* beforeDeleteNeighbour = sys.getMovie(avatarId);
        string avatarTitle = beforeDeleteNeighbour->title;
        int victim = depp1;
        string victimTitle = sys.getMovie(victim)->title;
        check(sys.deleteMovie(victim), "delete an original catalogue movie");

        cout << "\n=== Saving ===\n";
        check(sys.saveAll(), "saveAll succeeds");
        check(!sys.hasUnsavedChanges(), "no unsaved changes after saving");
        check(fs::exists(string(TEST_DIR) + "/catalogue.csv"), "catalogue.csv was written");

        cout << "\n=== Benchmark ===\n";
        string report = sys.runBenchmark(50);
        check(report.find("Linear") != string::npos && report.find("Binary") != string::npos &&
              report.find("AVL") != string::npos && report.find("Merge Sort") != string::npos,
              "benchmark report mentions every algorithm");
        cout << report << "\n";

        // remember facts for the reload test
        check(avatarTitle.size() > 0 && victimTitle.size() > 0, "remembered titles for reload test");
    }

    cout << "\n=== Reload from saved files (fresh object) ===\n";
    {
        MovieRecommendationSystem sys;
        check(sys.initialize(TEST_DIR), "initialize from the saved catalogue");
        check(sys.getMovieCount() == totalMovies - 1, "deleted original movie stays deleted");
        check(sys.getMovieSlotCount() >= totalMovies, "slots are preserved so IDs stay stable");
        check(sys.getMovie(depp1) == nullptr, "deleted slot is empty after reload");
        const Movie* avatar = sys.getMovie(avatarId);
        check(avatar != nullptr && toLowerCopy(avatar->title).find("avatar") != string::npos, "Avatar still has the same ID");
        check(sys.getLoadStats().moviesLoaded == totalMovies - 1, "load statistics ignore placeholder rows");
        check(sys.selectUser("alice"), "alice's profile loads");
        ResultList list(sys.getMovieSlotCount());
        sys.getWatchlist(list);
        check(list.count == 1 && list.ids[0] == avatarId, "alice's watchlist survived a restart");
        sys.getFavourites(list);
        check(list.count == 1 && list.ids[0] == avatarId, "alice's favourites survived a restart");
        sys.getRecentlyViewed(list);
        check(list.count >= 1, "alice's history survived a restart");
        check(sys.findMovieByTitle("avatar") == avatarId, "AVL/binary search work after reload");

        // a title containing a comma and quotes must survive CSV round-trip
        Movie tricky = makeMovie("Comma, \"Quote\" Test", 2040, 7.7);
        int id = -1;
        check(sys.addMovie(tricky, id), "add a movie with comma and quotes in the title");
        check(sys.saveCatalogue(), "save again");
    }
    {
        MovieRecommendationSystem sys;
        sys.initialize(TEST_DIR);
        check(sys.findMovieByTitle("Comma, \"Quote\" Test", 2040) >= 0, "quoted title survives save + reload");
        sys.signOut();
        check(!sys.hasCurrentUser(), "signOut clears the current user");
    }

    fs::remove_all(TEST_DIR);
    cout << "\n================================\n";
    cout << "Result: " << passed << " passed, " << failed << " failed\n";
    cout << "================================\n";
    return failed == 0 ? 0 : 1;
}
