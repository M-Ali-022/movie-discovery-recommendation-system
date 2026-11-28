#include <iostream>
#include <filesystem>
#include "UserProfile.h"
#include "CSVParser.h"

using namespace std;
namespace fs = std::filesystem;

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

static int stackTop(const Stack& stack) {
    int value = -1;
    return stack.peek(value) ? value : -1;
}

static void addTestMovies(MovieStore& store, int count) {
    for (int i = 0; i < count; i++) {
        Movie* movie = new Movie();
        movie->title = "Test Movie " + to_string(i);
        movie->year = 2000 + i;
        store.add(movie);
    }
}

int main() {
    const string testDirectory = "data/phase7_test_users";
    std::error_code cleanupError;
    fs::remove_all(testDirectory, cleanupError);

    cout << "UserProfile basic tests\n";
    MovieStore store;
    addTestMovies(store, 15);

    UserProfile emptyProfile;
    check(!emptyProfile.isLoaded(), "new profile object is not active");
    check(UserProfile::isValidUsername("Ali_01"), "valid username accepted");
    check(!UserProfile::isValidUsername(""), "empty username rejected");
    check(!UserProfile::isValidUsername("ali user"), "username with spaces rejected");
    check(!UserProfile::isValidUsername("../admin"), "path characters rejected");

    UserProfile ali;
    check(ali.createProfile("Ali_01", testDirectory), "new profile is created");
    check(ali.isLoaded() && ali.getUsername() == "Ali_01", "created profile becomes active");
    check(UserProfile::profileExists("ali_01", testDirectory), "profile file exists (case-insensitive name)");
    check(!ali.createProfile("Ali_01", testDirectory), "duplicate profile name is rejected");

    check(ali.addToWatchlist(0, store), "valid movie added to watchlist");
    check(!ali.addToWatchlist(0, store), "duplicate watchlist movie rejected");
    check(!ali.addToWatchlist(99, store), "invalid movie ID rejected from watchlist");
    check(ali.isInWatchlist(0) && ali.getWatchlist().size() == 1, "watchlist lookup works");
    check(ali.addToWatchlist(1, store), "second movie added to watchlist");
    check(ali.removeFromWatchlist(0), "movie removed from watchlist");
    check(!ali.removeFromWatchlist(0), "removing missing watchlist movie returns false");
    check(!ali.isInWatchlist(0) && ali.isInWatchlist(1), "watchlist contains expected remaining movie");

    check(ali.addToFavourites(0, store), "movie added to favourites independently");
    check(!ali.addToFavourites(0, store), "duplicate favourite rejected");
    check(ali.isFavourite(0) && !ali.isInWatchlist(0), "favourites remain separate from watchlist");
    check(ali.removeFromFavourites(0), "movie removed from favourites");
    check(!ali.isFavourite(0), "removed favourite no longer appears");
    check(ali.addToFavourites(4, store), "another movie added to favourites for persistence test");

    check(ali.recordViewed(0, store), "recently viewed movie recorded");
    check(ali.recordViewed(1, store), "second recently viewed movie recorded");
    check(stackTop(ali.getRecentlyViewed()) == 1, "most recently viewed movie is at stack top");
    check(!ali.recordViewed(99, store), "invalid movie cannot enter recently viewed history");

    // Add more than ten views; only the ten newest should remain.
    for (int i = 2; i < 14; i++) ali.recordViewed(i, store);
    check(ali.getRecentlyViewed().size() == 10, "recent history is limited to ten movies");
    check(stackTop(ali.getRecentlyViewed()) == 13, "newest movie remains at history top");

    check(ali.saveProfile(), "profile and personal lists saved to file");

    cout << "\nUserProfile persistence and isolation tests\n";
    UserProfile reloadedAli;
    check(reloadedAli.loadProfile("ALI_01", store, testDirectory), "existing profile loads by username");
    check(reloadedAli.getUsername() == "Ali_01", "saved display username is preserved");
    check(reloadedAli.getWatchlist().size() == 1 && reloadedAli.isInWatchlist(1),
          "watchlist survives save and reload");
    check(!reloadedAli.isFavourite(0), "removed favourite stays removed after reload");
    check(reloadedAli.isFavourite(4), "favourites survive save and reload");
    check(reloadedAli.getRecentlyViewed().size() == 10, "recent history survives save and reload");
    check(stackTop(reloadedAli.getRecentlyViewed()) == 13, "recent history order survives reload");

    UserProfile sara;
    check(sara.createProfile("Sara", testDirectory), "second user profile is created");
    check(sara.addToWatchlist(2, store), "second user adds a movie to own watchlist");
    check(sara.addToFavourites(3, store), "second user adds a movie to own favourites");
    check(!sara.isInWatchlist(1) && !sara.isFavourite(0), "users cannot see each other's saved lists");

    check(reloadedAli.removeMovieReferences(1), "catalogue deletion removes movie from personal lists");
    check(!reloadedAli.isInWatchlist(1), "deleted movie removed from watchlist");
    check(reloadedAli.removeMovieReferences(13), "catalogue deletion removes movie from recent history");
    check(stackTop(reloadedAli.getRecentlyViewed()) == 12, "history order preserved after reference removal");
    check(reloadedAli.saveProfile(), "updated profile saves after removing movie references");

    check(!reloadedAli.loadProfile("UnknownUser", store, testDirectory), "missing user profile cannot be loaded");

    cout << "\nUserProfile test with real movie dataset\n";
    MovieStore realStore;
    LoadStats stats;
    bool csvLoaded = CSVParser::loadMovies("data/movie_metadata.csv", realStore, stats);
    check(csvLoaded, "real movie dataset opens for profile integration test");

    if (csvLoaded && realStore.activeCount() > 100) {
        UserProfile realUser;
        check(realUser.createProfile("DatasetUser", testDirectory), "profile created with real dataset available");
        check(realUser.addToWatchlist(0, realStore), "real dataset movie added to watchlist");
        check(realUser.addToFavourites(1, realStore), "real dataset movie added to favourites");
        check(realUser.recordViewed(2, realStore), "real dataset movie added to recent history");
        check(realUser.saveProfile(), "real dataset profile saved");

        // Delete movie ID 1, then reload. Stale references should be ignored.
        realStore.remove(1);
        UserProfile realReloaded;
        check(realReloaded.loadProfile("DatasetUser", realStore, testDirectory), "real dataset profile reloads");
        check(realReloaded.isInWatchlist(0), "valid real movie reference is restored");
        check(!realReloaded.isFavourite(1), "deleted movie reference is ignored during reload");
        check(stackTop(realReloaded.getRecentlyViewed()) == 2, "real dataset recent history is restored");
    }

    cout << "\n================================\n";
    cout << "Result: " << passed << " passed, " << failed << " failed\n";
    cout << "================================\n";

    fs::remove_all(testDirectory, cleanupError);
    return failed == 0 ? 0 : 1;
}
