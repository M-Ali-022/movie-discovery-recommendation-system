#include "MovieRecommendationSystem.h"
#include "StringUtils.h"
#include "Queue.h"
#include "Stack.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <system_error>

namespace fs = std::filesystem;

// ===========================================================================
// Small private helpers (only visible inside this file)
// ===========================================================================
namespace {

// Titles starting with this text are "deleted slot" placeholders in the saved
// catalogue file (explained in saveCatalogue()).
const char* PLACEHOLDER_PREFIX = "__deleted_slot_";

// Removes spaces at the ends and turns line breaks into spaces, so that one
// movie always stays on ONE line of the CSV file.
std::string cleanText(const std::string& text) {
    std::string result = text;
    for (size_t i = 0; i < result.size(); i++) {
        if (result[i] == '\n' || result[i] == '\r' || result[i] == '\t') result[i] = ' ';
    }
    return trim(result);
}

// Wraps a value in quotes if it contains a comma or a quote (CSV rule).
std::string csvEscape(const std::string& value) {
    bool needsQuotes = false;
    for (size_t i = 0; i < value.size(); i++) {
        if (value[i] == ',' || value[i] == '"') needsQuotes = true;
    }
    if (!needsQuotes) return value;
    std::string result = "\"";
    for (size_t i = 0; i < value.size(); i++) {
        if (value[i] == '"') result += "\"\"";   // a quote inside quotes is doubled
        else result += value[i];
    }
    result += "\"";
    return result;
}

bool startsWith(const std::string& text, const std::string& prefix) {
    return text.size() >= prefix.size() && text.compare(0, prefix.size(), prefix) == 0;
}

// 7.9 -> "7.9"   (one decimal place, no iostream formatting state needed)
std::string ratingText(double rating) {
    int tenths = (int)(rating * 10.0 + 0.5);
    return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10);
}

std::string formatNumber(double value, int decimals) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(decimals) << value;
    return out.str();
}

}  // namespace

// ===========================================================================
// ResultList
// ===========================================================================
ResultList::ResultList(int maxItems)
    : ids(nullptr), count(0), capacity(maxItems > 0 ? maxItems : 1) {
    ids = new int[capacity];
}

ResultList::~ResultList() { delete[] ids; }

void ResultList::clear() { count = 0; }

bool ResultList::add(int movieId) {
    if (count >= capacity) return false;
    ids[count++] = movieId;
    return true;
}

// ===========================================================================
// Construction / start-up
// ===========================================================================
MovieRecommendationSystem::MovieRecommendationSystem()
    : initialized(false), catalogueModified(false),
      titleSorted(nullptr), yearSorted(nullptr), ratingSorted(nullptr),
      sortedCount(0), yearKnownCount(0), ratingKnownCount(0), cachesValid(false) {}

MovieRecommendationSystem::~MovieRecommendationSystem() {
    // Keep the signed-in user's lists safe even if the program closes suddenly.
    if (currentUser.isLoaded()) currentUser.saveProfile();
    releaseSortedCaches();
    // store, titleIndex, lookupIndex and graph free their own memory.
}

std::string MovieRecommendationSystem::usersDirectory() const {
    return (fs::path(dataDirectory) / "users").string();
}
std::string MovieRecommendationSystem::catalogueSavePath() const {
    return (fs::path(dataDirectory) / "catalogue.csv").string();
}
std::string MovieRecommendationSystem::originalDatasetPath() const {
    return (fs::path(dataDirectory) / "movie_metadata.csv").string();
}

const LoadStats& MovieRecommendationSystem::getLoadStats() const { return loadStats; }
const std::string& MovieRecommendationSystem::getLastMessage() const { return lastMessage; }

bool MovieRecommendationSystem::initialize(const std::string& dataDir) {
    if (initialized) {
        lastMessage = "The system is already initialised.";
        return false;
    }
    dataDirectory = dataDir;

    // Prefer the saved catalogue (it contains the user's edits).
    bool loaded = false;
    bool usedSavedFile = false;
    std::ifstream saved(catalogueSavePath().c_str());
    if (saved.is_open()) {
        saved.close();
        loaded = CSVParser::loadMovies(catalogueSavePath(), store, loadStats);
        usedSavedFile = loaded;
    }
    if (!loaded) {
        loadStats = LoadStats();
        loaded = CSVParser::loadMovies(originalDatasetPath(), store, loadStats);
    }
    if (!loaded) {
        lastMessage = "Could not load the movie dataset from '" + dataDirectory + "'.";
        return false;
    }

    if (usedSavedFile) removePlaceholderMovies();
    buildIndexes();

    initialized = true;
    catalogueModified = false;
    lastMessage = "Loaded " + std::to_string(store.activeCount()) + " movies.";
    return true;
}

// Builds the AVL tree, the hash table and the graph from the MovieStore.
void MovieRecommendationSystem::buildIndexes() {
    titleIndex.clear();
    for (int id = 0; id < store.size(); id++) {
        if (store.get(id) != nullptr) titleIndex.insert(id, store);
    }
    lookupIndex.clear();
    lookupIndex.build(store);
    graph.build(store, lookupIndex);
    cachesValid = false;
}

// A saved catalogue keeps deleted movies as placeholder rows so that every
// remaining movie keeps the SAME ID. That matters because user profiles store
// movie IDs. After loading, we delete the placeholders again.
void MovieRecommendationSystem::removePlaceholderMovies() {
    int removed = 0;
    for (int id = 0; id < store.size(); id++) {
        const Movie* movie = store.get(id);
        if (movie != nullptr && startsWith(movie->title, PLACEHOLDER_PREFIX)) {
            store.remove(id);
            removed++;
        }
    }
    loadStats.moviesLoaded -= removed;
}

// ===========================================================================
// Sorted caches + binary search helpers
// ===========================================================================
void MovieRecommendationSystem::releaseSortedCaches() {
    delete[] titleSorted;
    delete[] yearSorted;
    delete[] ratingSorted;
    titleSorted = yearSorted = ratingSorted = nullptr;
    sortedCount = yearKnownCount = ratingKnownCount = 0;
    cachesValid = false;
}

// Creates three arrays of movie IDs, each sorted with our Merge Sort.
// Binary search needs sorted data, so these are built once and reused until
// the catalogue changes.
void MovieRecommendationSystem::rebuildSortedCaches() {
    if (cachesValid) return;
    releaseSortedCaches();

    int active = store.activeCount();
    sortedCount = active;
    titleSorted  = new int[active > 0 ? active : 1];
    yearSorted   = new int[active > 0 ? active : 1];
    ratingSorted = new int[active > 0 ? active : 1];

    int index = 0;
    for (int id = 0; id < store.size(); id++) {
        if (store.get(id) != nullptr) {
            titleSorted[index] = id;
            yearSorted[index] = id;
            ratingSorted[index] = id;
            index++;
        }
    }
    MovieAlgorithms::mergeSort(titleSorted,  sortedCount, store, MovieSortField::TITLE,  false);
    MovieAlgorithms::mergeSort(yearSorted,   sortedCount, store, MovieSortField::YEAR,   false);
    MovieAlgorithms::mergeSort(ratingSorted, sortedCount, store, MovieSortField::RATING, false);

    // Unknown values are placed LAST by the sort, so the known ones are a prefix.
    yearKnownCount = 0;
    while (yearKnownCount < sortedCount && store.get(yearSorted[yearKnownCount])->year > 0) {
        yearKnownCount++;
    }
    ratingKnownCount = 0;
    while (ratingKnownCount < sortedCount && store.get(ratingSorted[ratingKnownCount])->rating > 0.0) {
        ratingKnownCount++;
    }
    cachesValid = true;
}

// Binary search for the first position whose year is >= the given year.
int MovieRecommendationSystem::lowerBoundYear(int year) {
    int low = 0, high = yearKnownCount;
    while (low < high) {
        int middle = low + (high - low) / 2;
        if (store.get(yearSorted[middle])->year < year) low = middle + 1;
        else high = middle;
    }
    return low;
}

// First position whose rating is >= the given rating.
int MovieRecommendationSystem::lowerBoundRating(double rating) {
    int low = 0, high = ratingKnownCount;
    while (low < high) {
        int middle = low + (high - low) / 2;
        if (store.get(ratingSorted[middle])->rating < rating) low = middle + 1;
        else high = middle;
    }
    return low;
}

// First position whose rating is > the given rating.
int MovieRecommendationSystem::upperBoundRating(double rating) {
    int low = 0, high = ratingKnownCount;
    while (low < high) {
        int middle = low + (high - low) / 2;
        if (store.get(ratingSorted[middle])->rating <= rating) low = middle + 1;
        else high = middle;
    }
    return low;
}

// ===========================================================================
// User profiles
// ===========================================================================
bool MovieRecommendationSystem::requireUser(const char* action) {
    if (currentUser.isLoaded()) return true;
    lastMessage = std::string("Please select or create a profile before you ") + action + ".";
    return false;
}

bool MovieRecommendationSystem::createUser(const std::string& username) {
    std::string name = trim(username);
    if (!UserProfile::isValidUsername(name)) {
        lastMessage = "Usernames may only contain letters, digits, '_' and '-' (max 24 characters).";
        return false;
    }
    if (UserProfile::profileExists(name, usersDirectory())) {
        lastMessage = "A profile named '" + name + "' already exists.";
        return false;
    }
    if (currentUser.isLoaded()) currentUser.saveProfile();   // keep the previous user's data
    if (!currentUser.createProfile(name, usersDirectory())) {
        lastMessage = "Could not create the profile file.";
        return false;
    }
    lastMessage = "Profile '" + name + "' created.";
    return true;
}

bool MovieRecommendationSystem::selectUser(const std::string& username) {
    std::string name = trim(username);
    if (!UserProfile::isValidUsername(name) || !UserProfile::profileExists(name, usersDirectory())) {
        lastMessage = "No profile named '" + name + "' exists.";
        return false;
    }
    if (currentUser.isLoaded()) currentUser.saveProfile();
    if (!currentUser.loadProfile(name, store, usersDirectory())) {
        lastMessage = "The profile file for '" + name + "' could not be read. You are signed out.";
        return false;
    }
    lastMessage = "Welcome back, " + currentUser.getUsername() + "!";
    return true;
}

void MovieRecommendationSystem::signOut() {
    if (currentUser.isLoaded()) currentUser.saveProfile();
    currentUser.closeProfile();
    lastMessage = "Signed out.";
}

bool MovieRecommendationSystem::hasCurrentUser() const { return currentUser.isLoaded(); }

std::string MovieRecommendationSystem::getCurrentUsername() const {
    return currentUser.isLoaded() ? currentUser.getUsername() : "";
}

int MovieRecommendationSystem::listUsers(std::string names[], int maxNames) const {
    int count = 0;
    std::error_code error;
    fs::directory_iterator iterator(usersDirectory(), error);
    if (error) return 0;
    for (const fs::directory_entry& entry : iterator) {
        if (count >= maxNames) break;
        if (entry.path().extension() != ".profile") continue;
        std::string name = entry.path().stem().string();
        if (!UserProfile::isValidUsername(name)) continue;
        // insertion sort keeps the names alphabetical
        int position = count;
        while (position > 0 && names[position - 1] > name) {
            names[position] = names[position - 1];
            position--;
        }
        names[position] = name;
        count++;
    }
    return count;
}

// ===========================================================================
// Catalogue access
// ===========================================================================
const Movie* MovieRecommendationSystem::getMovie(int movieId) const { return store.get(movieId); }
int MovieRecommendationSystem::getMovieCount() const { return store.activeCount(); }
int MovieRecommendationSystem::getMovieSlotCount() const { return store.size(); }

const Movie* MovieRecommendationSystem::openMovie(int movieId) {
    const Movie* movie = store.get(movieId);
    if (movie == nullptr) {
        lastMessage = "That movie does not exist.";
        return nullptr;
    }
    if (currentUser.isLoaded()) {
        currentUser.recordViewed(movieId, store);
        currentUser.saveProfile();
    }
    return movie;
}

// ===========================================================================
// Searching
// ===========================================================================

// "Contains" search over the whole store. The data is not sorted by the text
// being searched, so this is a Linear Search use case.
int MovieRecommendationSystem::searchByTitle(const std::string& text, ResultList& out) {
    out.clear();
    std::string query = toLowerCopy(trim(text));
    if (query.empty()) {
        lastMessage = "Please type part of a title.";
        return 0;
    }
    for (int id = 0; id < store.size(); id++) {
        const Movie* movie = store.get(id);
        if (movie == nullptr) continue;
        if (toLowerCopy(movie->title).find(query) != std::string::npos) {
            if (!out.add(id)) break;
        }
    }
    MovieAlgorithms::mergeSort(out.ids, out.count, store, MovieSortField::TITLE, false);
    lastMessage = std::to_string(out.count) + " movie(s) match the title.";
    return out.count;
}

// Exact actor name -> hash table (O(1) on average). If nothing matches exactly
// we fall back to a partial-name scan so "depp" still finds Johnny Depp.
int MovieRecommendationSystem::searchByActor(const std::string& actor, ResultList& out) {
    getActorFilmography(actor, out);
    if (out.count == 0 && !trim(actor).empty()) searchActorPartial(actor, out);
    lastMessage = std::to_string(out.count) + " movie(s) found for actor.";
    return out.count;
}

int MovieRecommendationSystem::searchActorPartial(const std::string& text, ResultList& out) {
    out.clear();
    std::string query = toLowerCopy(trim(text));
    if (query.empty()) return 0;
    for (int id = 0; id < store.size(); id++) {
        const Movie* movie = store.get(id);
        if (movie == nullptr) continue;
        for (int a = 0; a < movie->actorCount; a++) {
            if (toLowerCopy(movie->actors[a]).find(query) != std::string::npos) {
                out.add(id);
                break;
            }
        }
    }
    MovieAlgorithms::mergeSort(out.ids, out.count, store, MovieSortField::YEAR, false);
    return out.count;
}

int MovieRecommendationSystem::searchByGenre(const std::string& genre, ResultList& out) {
    out.clear();
    std::string name = trim(genre);
    if (name.empty()) {
        lastMessage = "Please choose a genre.";
        return 0;
    }
    out.count = lookupIndex.findMoviesByGenre(name, out.ids, out.capacity);
    // Best rated first is the most useful order when browsing a genre.
    MovieAlgorithms::mergeSort(out.ids, out.count, store, MovieSortField::RATING, true);
    lastMessage = std::to_string(out.count) + " movie(s) in this genre.";
    return out.count;
}

// Binary search on the year-sorted array: find where the year starts, then
// walk forward while the year still matches.
int MovieRecommendationSystem::searchByYear(int year, ResultList& out) {
    out.clear();
    rebuildSortedCaches();
    int position = lowerBoundYear(year);
    while (position < yearKnownCount && store.get(yearSorted[position])->year == year) {
        if (!out.add(yearSorted[position])) break;
        position++;
    }
    MovieAlgorithms::mergeSort(out.ids, out.count, store, MovieSortField::RATING, true);
    lastMessage = std::to_string(out.count) + " movie(s) released in " + std::to_string(year) + ".";
    return out.count;
}

// Binary search on the rating-sorted array for the first rating >= min and the
// first rating > max. Everything between is in range. Highest rating first.
int MovieRecommendationSystem::searchByRatingRange(double minRating, double maxRating, ResultList& out) {
    out.clear();
    rebuildSortedCaches();
    if (minRating > maxRating) {
        double swap = minRating;
        minRating = maxRating;
        maxRating = swap;
    }
    const double tolerance = 1e-9;   // protects against tiny decimal rounding
    int start = lowerBoundRating(minRating - tolerance);
    int end = upperBoundRating(maxRating + tolerance);
    for (int i = end - 1; i >= start; i--) {
        if (!out.add(ratingSorted[i])) break;
    }
    lastMessage = std::to_string(out.count) + " movie(s) between " + ratingText(minRating) +
                  " and " + ratingText(maxRating) + ".";
    return out.count;
}

int MovieRecommendationSystem::findMovieByTitle(const std::string& title, int year) {
    std::string name = trim(title);
    if (name.empty()) return -1;
    if (year > 0) return titleIndex.search(name, year);          // AVL tree
    rebuildSortedCaches();
    return MovieAlgorithms::binarySearchByTitle(titleSorted, sortedCount, store, name);  // binary search
}

// ===========================================================================
// Browsing / sorting
// ===========================================================================
int MovieRecommendationSystem::getAllMovies(ResultList& out) {
    out.clear();
    for (int id = 0; id < store.size(); id++) {
        if (store.get(id) != nullptr && !out.add(id)) break;
    }
    return out.count;
}

int MovieRecommendationSystem::getSortedMovies(MovieSortField field, bool descending, ResultList& out) {
    getAllMovies(out);
    MovieAlgorithms::mergeSort(out.ids, out.count, store, field, descending);
    return out.count;
}

void MovieRecommendationSystem::sortMovies(ResultList& list, MovieSortField field, bool descending) {
    MovieAlgorithms::mergeSort(list.ids, list.count, store, field, descending);
}

int MovieRecommendationSystem::listGenres(std::string genres[], int maxGenres) const {
    int count = 0;
    for (int id = 0; id < store.size(); id++) {
        const Movie* movie = store.get(id);
        if (movie == nullptr) continue;
        for (int g = 0; g < movie->genreCount; g++) {
            const std::string& genre = movie->genres[g];
            bool known = false;
            for (int i = 0; i < count; i++) {
                if (equalsIgnoreCase(genres[i], genre)) { known = true; break; }
            }
            if (known || count >= maxGenres) continue;
            int position = count;                          // insertion keeps A-Z order
            while (position > 0 && toLowerCopy(genres[position - 1]) > toLowerCopy(genre)) {
                genres[position] = genres[position - 1];
                position--;
            }
            genres[position] = genre;
            count++;
        }
    }
    return count;
}

// ===========================================================================
// Actor filmography
// ===========================================================================
int MovieRecommendationSystem::getActorFilmography(const std::string& actor, ResultList& out) {
    out.clear();
    std::string name = trim(actor);
    if (name.empty()) {
        lastMessage = "Please type an actor name.";
        return 0;
    }
    out.count = lookupIndex.findMoviesByActor(name, out.ids, out.capacity);
    MovieAlgorithms::mergeSort(out.ids, out.count, store, MovieSortField::YEAR, false);
    return out.count;
}

// Movies (other than this one) that feature any actor of the selected movie.
int MovieRecommendationSystem::getCoStarMovies(int movieId, ResultList& out) {
    out.clear();
    const Movie* movie = store.get(movieId);
    if (movie == nullptr) {
        lastMessage = "That movie does not exist.";
        return 0;
    }
    int slots = store.size();
    bool* alreadyAdded = new bool[slots];
    int* found = new int[slots];
    for (int i = 0; i < slots; i++) alreadyAdded[i] = false;
    alreadyAdded[movieId] = true;                         // never list the movie itself

    for (int a = 0; a < movie->actorCount; a++) {
        int n = lookupIndex.findMoviesByActor(movie->actors[a], found, slots);
        for (int i = 0; i < n; i++) {
            if (!alreadyAdded[found[i]]) {
                alreadyAdded[found[i]] = true;
                out.add(found[i]);
            }
        }
    }
    delete[] alreadyAdded;
    delete[] found;
    MovieAlgorithms::mergeSort(out.ids, out.count, store, MovieSortField::RATING, true);
    lastMessage = std::to_string(out.count) + " movie(s) share an actor with this movie.";
    return out.count;
}

// ===========================================================================
// Watchlist / favourites / recently viewed
// Every change is saved straight away, so nothing is lost if the app closes.
// ===========================================================================
void MovieRecommendationSystem::fillFromList(const LinkedList& list, ResultList& out) const {
    out.clear();
    for (const ListNode* node = list.getHead(); node != nullptr; node = node->next) {
        if (store.get(node->data) != nullptr && !out.add(node->data)) break;
    }
}

bool MovieRecommendationSystem::addToWatchlist(int movieId) {
    if (!requireUser("add to a watchlist")) return false;
    if (store.get(movieId) == nullptr) { lastMessage = "That movie does not exist."; return false; }
    if (currentUser.isInWatchlist(movieId)) { lastMessage = "Already in your watchlist."; return false; }
    currentUser.addToWatchlist(movieId, store);
    currentUser.saveProfile();
    lastMessage = "Added to your watchlist.";
    return true;
}

bool MovieRecommendationSystem::removeFromWatchlist(int movieId) {
    if (!requireUser("change a watchlist")) return false;
    if (!currentUser.removeFromWatchlist(movieId)) { lastMessage = "That movie is not in your watchlist."; return false; }
    currentUser.saveProfile();
    lastMessage = "Removed from your watchlist.";
    return true;
}

bool MovieRecommendationSystem::isInWatchlist(int movieId) const { return currentUser.isInWatchlist(movieId); }

int MovieRecommendationSystem::getWatchlist(ResultList& out) const {
    fillFromList(currentUser.getWatchlist(), out);
    return out.count;
}

bool MovieRecommendationSystem::addToFavourites(int movieId) {
    if (!requireUser("add to favourites")) return false;
    if (store.get(movieId) == nullptr) { lastMessage = "That movie does not exist."; return false; }
    if (currentUser.isFavourite(movieId)) { lastMessage = "Already in your favourites."; return false; }
    currentUser.addToFavourites(movieId, store);
    currentUser.saveProfile();
    lastMessage = "Added to your favourites.";
    return true;
}

bool MovieRecommendationSystem::removeFromFavourites(int movieId) {
    if (!requireUser("change favourites")) return false;
    if (!currentUser.removeFromFavourites(movieId)) { lastMessage = "That movie is not in your favourites."; return false; }
    currentUser.saveProfile();
    lastMessage = "Removed from your favourites.";
    return true;
}

bool MovieRecommendationSystem::isFavourite(int movieId) const { return currentUser.isFavourite(movieId); }

int MovieRecommendationSystem::getFavourites(ResultList& out) const {
    fillFromList(currentUser.getFavourites(), out);
    return out.count;
}

// The history is a Stack: the top is the most recently viewed movie.
int MovieRecommendationSystem::getRecentlyViewed(ResultList& out) const {
    out.clear();
    for (const StackNode* node = currentUser.getRecentlyViewed().getTop(); node != nullptr; node = node->next) {
        if (store.get(node->data) != nullptr && !out.add(node->data)) break;
    }
    return out.count;
}

// ===========================================================================
// Recommendations and connections
// ===========================================================================

// Similar movies = neighbours of the selected movie in the graph.
// The Graph already skips the movie itself and never lists a neighbour twice.
int MovieRecommendationSystem::getRecommendations(int movieId, Recommendation results[], int maxResults) {
    if (maxResults <= 0 || store.get(movieId) == nullptr) {
        lastMessage = "That movie does not exist.";
        return 0;
    }
    MovieRecommendation* raw = new MovieRecommendation[maxResults];
    int found = graph.getRecommendations(movieId, raw, maxResults);
    for (int i = 0; i < found; i++) {
        results[i].movieId = raw[i].movieId;
        results[i].sharedActorCount = raw[i].sharedActorCount;
        results[i].sharedGenreCount = raw[i].sharedGenreCount;
        results[i].score = raw[i].score;
        results[i].becauseOfMovieId = movieId;
    }
    delete[] raw;
    lastMessage = std::to_string(found) + " similar movie(s) found.";
    return found;
}

// Uses every favourite as a starting point. Each favourite "votes" for its
// best matches; scores are added up so a movie similar to SEVERAL favourites
// rises to the top. Favourites themselves are never recommended.
int MovieRecommendationSystem::getRecommendationsFromFavourites(Recommendation results[], int maxResults) {
    if (!requireUser("get recommendations from favourites")) return 0;
    if (maxResults <= 0) return 0;
    if (currentUser.getFavourites().isEmpty()) {
        lastMessage = "Add some favourite movies first, then recommendations will appear here.";
        return 0;
    }

    const int PER_FAVOURITE = 40;                  // matches requested from each favourite
    int slots = store.size();
    int* totalScore  = new int[slots];
    int* actorTotal  = new int[slots];
    int* genreTotal  = new int[slots];
    int* becauseOf   = new int[slots];
    int* bestVote    = new int[slots];
    bool* used       = new bool[slots];
    for (int i = 0; i < slots; i++) {
        totalScore[i] = actorTotal[i] = genreTotal[i] = bestVote[i] = 0;
        becauseOf[i] = -1;
        used[i] = false;
    }

    MovieRecommendation* batch = new MovieRecommendation[PER_FAVOURITE];
    for (const ListNode* fav = currentUser.getFavourites().getHead(); fav != nullptr; fav = fav->next) {
        int found = graph.getRecommendations(fav->data, batch, PER_FAVOURITE);
        for (int i = 0; i < found; i++) {
            int candidate = batch[i].movieId;
            if (currentUser.isFavourite(candidate)) continue;
            totalScore[candidate] += batch[i].score;
            actorTotal[candidate] += batch[i].sharedActorCount;
            genreTotal[candidate] += batch[i].sharedGenreCount;
            if (batch[i].score > bestVote[candidate]) {       // remember the strongest reason
                bestVote[candidate] = batch[i].score;
                becauseOf[candidate] = fav->data;
            }
        }
    }
    delete[] batch;

    // Pick the best `maxResults` candidates: highest score, then rating, then ID.
    int count = 0;
    while (count < maxResults) {
        int best = -1;
        for (int id = 0; id < slots; id++) {
            if (used[id] || totalScore[id] <= 0) continue;
            if (best == -1 || totalScore[id] > totalScore[best]) { best = id; continue; }
            if (totalScore[id] == totalScore[best]) {
                const Movie* a = store.get(id);
                const Movie* b = store.get(best);
                if (a != nullptr && b != nullptr && a->rating > b->rating) best = id;
            }
        }
        if (best == -1) break;
        used[best] = true;
        results[count].movieId = best;
        results[count].sharedActorCount = actorTotal[best];
        results[count].sharedGenreCount = genreTotal[best];
        results[count].score = totalScore[best];
        results[count].becauseOfMovieId = becauseOf[best];
        count++;
    }

    delete[] totalScore; delete[] actorTotal; delete[] genreTotal;
    delete[] becauseOf;  delete[] bestVote;   delete[] used;
    lastMessage = std::to_string(count) + " recommendation(s) based on your favourites.";
    return count;
}

// Breadth-first search finds the shortest chain of "shares an actor/genre" links.
int MovieRecommendationSystem::findConnection(int firstMovieId, int secondMovieId, ResultList& path) {
    path.clear();
    if (store.get(firstMovieId) == nullptr || store.get(secondMovieId) == nullptr) {
        lastMessage = "Please choose two existing movies.";
        return 0;
    }
    int* buffer = new int[store.size()];
    int length = graph.shortestPath(firstMovieId, secondMovieId, buffer, store.size());
    for (int i = 0; i < length; i++) path.add(buffer[i]);
    delete[] buffer;
    if (length == 0) lastMessage = "No connection was found between these movies.";
    else if (length == 1) lastMessage = "Those are the same movie.";
    else lastMessage = "Connected through " + std::to_string(length - 2) + " movie(s) in between.";
    return path.count;
}

std::string MovieRecommendationSystem::describeConnection(int firstMovieId, int secondMovieId) const {
    return graph.describeConnection(firstMovieId, secondMovieId);
}

int MovieRecommendationSystem::exploreFrom(int movieId, ResultList& out) {
    out.clear();
    if (store.get(movieId) == nullptr) return 0;
    out.count = graph.depthFirstTraversal(movieId, out.ids, out.capacity);
    return out.count;
}

// ===========================================================================
// Catalogue management
// ===========================================================================

// Makes a clean copy of user-supplied movie data (trimmed, one line per field,
// no duplicate actors/genres).
Movie MovieRecommendationSystem::sanitizeMovie(const Movie& input) {
    Movie cleaned;
    cleaned.title         = cleanText(input.title);
    cleaned.director      = cleanText(input.director);
    cleaned.contentRating = cleanText(input.contentRating);
    cleaned.country       = cleanText(input.country);
    cleaned.language      = cleanText(input.language);
    cleaned.plotKeywords  = cleanText(input.plotKeywords);
    cleaned.imdbLink      = cleanText(input.imdbLink);
    cleaned.year          = input.year;
    cleaned.rating        = input.rating;
    cleaned.duration      = input.duration;
    cleaned.numVotes      = input.numVotes;
    for (int i = 0; i < input.actorCount && i < MAX_ACTORS; i++) cleaned.addActor(cleanText(input.actors[i]));
    for (int i = 0; i < input.genreCount && i < MAX_GENRES; i++) cleaned.addGenre(cleanText(input.genres[i]));
    return cleaned;
}

bool MovieRecommendationSystem::validateMovie(const Movie& movie, int ignoreId) {
    if (movie.title.empty()) { lastMessage = "A movie needs a title."; return false; }
    if (movie.title.size() > 200) { lastMessage = "The title is too long (max 200 characters)."; return false; }
    if (startsWith(movie.title, PLACEHOLDER_PREFIX)) { lastMessage = "That title is reserved. Please choose another."; return false; }
    if (movie.year != 0 && (movie.year < 1888 || movie.year > 2100)) { lastMessage = "The year must be between 1888 and 2100 (or empty)."; return false; }
    if (movie.rating < 0.0 || movie.rating > 10.0) { lastMessage = "The rating must be between 0 and 10."; return false; }
    if (movie.duration < 0 || movie.duration > 999) { lastMessage = "The duration must be between 0 and 999 minutes."; return false; }
    if (movie.numVotes < 0) { lastMessage = "The number of votes cannot be negative."; return false; }
    int existing = store.findByTitleAndYear(movie.title, movie.year);
    if (existing != -1 && existing != ignoreId) {
        lastMessage = "A movie with this title and year already exists.";
        return false;
    }
    return true;
}

bool MovieRecommendationSystem::addMovie(const Movie& movie, int& newMovieId) {
    newMovieId = -1;
    Movie cleaned = sanitizeMovie(movie);
    if (!validateMovie(cleaned, -1)) return false;

    newMovieId = store.add(new Movie(cleaned));       // the store now owns it
    titleIndex.insert(newMovieId, store);             // AVL tree
    lookupIndex.insertMovie(newMovieId, store);       // hash table (actors + genres)
    graph.build(store, lookupIndex);                  // graph needs the new vertex count
    cachesValid = false;
    catalogueModified = true;
    lastMessage = "Added '" + cleaned.title + "' to the catalogue.";
    return true;
}

// Update = take the movie OUT of the indexes (using its OLD title/actors/genres),
// change the record, then put it back IN with the NEW values.
bool MovieRecommendationSystem::updateMovie(int movieId, const Movie& newDetails) {
    Movie* existing = store.get(movieId);
    if (existing == nullptr) { lastMessage = "That movie does not exist."; return false; }
    Movie cleaned = sanitizeMovie(newDetails);
    if (!validateMovie(cleaned, movieId)) return false;

    titleIndex.remove(existing->title, existing->year);
    lookupIndex.removeMovie(movieId, store);

    *existing = cleaned;
    existing->id = movieId;                           // the ID never changes

    titleIndex.insert(movieId, store);
    lookupIndex.insertMovie(movieId, store);
    // The graph stores no permanent edges (it asks the hash table on demand),
    // so it automatically sees the new actors/genres.
    cachesValid = false;
    catalogueModified = true;
    lastMessage = "Updated '" + cleaned.title + "'.";
    return true;
}

// Deleting must clean EVERY place that mentions the movie.
bool MovieRecommendationSystem::deleteMovie(int movieId) {
    Movie* movie = store.get(movieId);
    if (movie == nullptr) { lastMessage = "That movie does not exist."; return false; }
    std::string title = movie->title;

    titleIndex.remove(movie->title, movie->year);     // 1. AVL tree
    lookupIndex.removeMovie(movieId, store);          // 2. hash table (needs the movie still alive)
    if (currentUser.isLoaded()) {                     // 3. current user's lists + history
        currentUser.removeMovieReferences(movieId);
        currentUser.saveProfile();
    }
    store.remove(movieId);                            // 4. the record itself (slot stays empty)
    graph.build(store, lookupIndex);                  // 5. graph vertex count
    cleanOtherProfilesOnDisk();                       // 6. other users' saved files
    cachesValid = false;
    catalogueModified = true;
    lastMessage = "Deleted '" + title + "' from the catalogue.";
    return true;
}

// Loading a profile skips movies that no longer exist; saving it writes the
// cleaned lists back. Doing that for every profile file removes dead references.
void MovieRecommendationSystem::cleanOtherProfilesOnDisk() {
    const int MAX_PROFILES = 500;
    std::string* names = new std::string[MAX_PROFILES];
    int count = listUsers(names, MAX_PROFILES);
    for (int i = 0; i < count; i++) {
        if (currentUser.isLoaded() && equalsIgnoreCase(names[i], currentUser.getUsername())) continue;
        UserProfile other;
        if (other.loadProfile(names[i], store, usersDirectory())) other.saveProfile();
    }
    delete[] names;
}

// Saves the catalogue as an IMDb-style CSV that our own parser can read back.
//
// IMPORTANT: deleted movies are written as placeholder rows instead of being
// skipped. If we skipped them, every later movie would get a smaller ID after
// reloading and every user's watchlist/favourites would point to the WRONG
// movies. Placeholders keep all IDs stable; initialize() removes them again.
bool MovieRecommendationSystem::saveCatalogue() {
    std::error_code error;
    fs::create_directories(dataDirectory, error);
    if (error) { lastMessage = "Could not create the data folder."; return false; }

    std::string finalPath = catalogueSavePath();
    std::string tempPath = finalPath + ".tmp";       // write to a temp file first
    std::ofstream out(tempPath.c_str(), std::ios::trunc);
    if (!out.is_open()) { lastMessage = "Could not write the catalogue file."; return false; }

    out << "movie_title,director_name,actor_1_name,actor_2_name,actor_3_name,genres,"
           "title_year,imdb_score,duration,content_rating,country,language,"
           "num_voted_users,plot_keywords,movie_imdb_link\n";

    for (int id = 0; id < store.size(); id++) {
        const Movie* m = store.get(id);
        if (m == nullptr) {
            out << PLACEHOLDER_PREFIX << id << "__,,,,,,,,,,,,,,\n";
            continue;
        }
        std::string genres;
        for (int g = 0; g < m->genreCount; g++) {
            if (g > 0) genres += "|";
            genres += m->genres[g];
        }
        out << csvEscape(m->title) << ',' << csvEscape(m->director) << ','
            << csvEscape(m->actorCount > 0 ? m->actors[0] : "") << ','
            << csvEscape(m->actorCount > 1 ? m->actors[1] : "") << ','
            << csvEscape(m->actorCount > 2 ? m->actors[2] : "") << ','
            << csvEscape(genres) << ','
            << (m->year > 0 ? std::to_string(m->year) : "") << ','
            << (m->rating > 0.0 ? ratingText(m->rating) : "") << ','
            << (m->duration > 0 ? std::to_string(m->duration) : "") << ','
            << csvEscape(m->contentRating) << ',' << csvEscape(m->country) << ','
            << csvEscape(m->language) << ','
            << (m->numVotes > 0 ? std::to_string(m->numVotes) : "") << ','
            << csvEscape(m->plotKeywords) << ',' << csvEscape(m->imdbLink) << '\n';
    }
    out.close();
    if (out.fail()) { lastMessage = "Writing the catalogue failed."; return false; }

    fs::rename(tempPath, finalPath, error);          // replace the old file in one step
    if (error) {
        fs::remove(finalPath, error);
        error.clear();
        fs::rename(tempPath, finalPath, error);
        if (error) { lastMessage = "Could not replace the catalogue file."; return false; }
    }
    catalogueModified = false;
    lastMessage = "Catalogue saved.";
    return true;
}

bool MovieRecommendationSystem::saveAll() {
    bool ok = true;
    if (catalogueModified) ok = saveCatalogue();
    if (currentUser.isLoaded() && !currentUser.saveProfile()) {
        lastMessage = "Could not save the profile.";
        ok = false;
    }
    if (ok) lastMessage = "All data saved.";
    return ok;
}

bool MovieRecommendationSystem::hasUnsavedChanges() const { return catalogueModified; }

// ===========================================================================
// Benchmark: Linear Search vs Binary Search vs AVL search, plus Merge Sort
// ===========================================================================
std::string MovieRecommendationSystem::runBenchmark(int lookupCount) {
    rebuildSortedCaches();
    if (sortedCount == 0) return "The catalogue is empty.";
    if (lookupCount < 1) lookupCount = 1;
    if (lookupCount > sortedCount) lookupCount = sortedCount;

    // Pick titles spread evenly through the catalogue as the things to look up.
    int* targets = new int[lookupCount];
    int stride = sortedCount / lookupCount;
    for (int i = 0; i < lookupCount; i++) targets[i] = titleSorted[i * stride];

    typedef std::chrono::steady_clock Clock;
    long long sink = 0;   // stops the compiler from optimising the searches away

    Clock::time_point start = Clock::now();
    for (int i = 0; i < lookupCount; i++) sink += MovieAlgorithms::linearSearchByTitle(store, store.get(targets[i])->title);
    double linearMs = std::chrono::duration<double, std::milli>(Clock::now() - start).count();

    start = Clock::now();
    for (int i = 0; i < lookupCount; i++) sink += MovieAlgorithms::binarySearchByTitle(titleSorted, sortedCount, store, store.get(targets[i])->title);
    double binaryMs = std::chrono::duration<double, std::milli>(Clock::now() - start).count();

    start = Clock::now();
    for (int i = 0; i < lookupCount; i++) {
        const Movie* m = store.get(targets[i]);
        sink += titleIndex.search(m->title, m->year);
    }
    double avlMs = std::chrono::duration<double, std::milli>(Clock::now() - start).count();

    // Merge Sort on a fresh copy of all IDs for each field.
    int* copy = new int[sortedCount];
    double sortMs[3];
    MovieSortField fields[3] = { MovieSortField::TITLE, MovieSortField::YEAR, MovieSortField::RATING };
    for (int f = 0; f < 3; f++) {
        // Fill with the IDs in a scrambled (unsorted) order so the sort has real work to do.
        for (int i = 0; i < sortedCount; i++) copy[i] = titleSorted[(int)(((long long)i * 7919) % sortedCount)];
        start = Clock::now();
        MovieAlgorithms::mergeSort(copy, sortedCount, store, fields[f], false);
        sortMs[f] = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    }
    delete[] copy;
    delete[] targets;

    std::string report;
    report += "PERFORMANCE COMPARISON (" + std::to_string(sortedCount) + " movies)\n\n";
    report += "Searching by title - " + std::to_string(lookupCount) + " lookups\n";
    report += "  Linear Search (unsorted, O(n))      : " + formatNumber(linearMs, 3) + " ms total, " +
              formatNumber(linearMs * 1000.0 / lookupCount, 2) + " us per lookup\n";
    report += "  Binary Search (sorted array, O(log n)): " + formatNumber(binaryMs, 3) + " ms total, " +
              formatNumber(binaryMs * 1000.0 / lookupCount, 2) + " us per lookup\n";
    report += "  AVL Tree      (balanced tree, O(log n)): " + formatNumber(avlMs, 3) + " ms total, " +
              formatNumber(avlMs * 1000.0 / lookupCount, 2) + " us per lookup\n\n";
    report += "Merge Sort of all movies (O(n log n))\n";
    report += "  by title : " + formatNumber(sortMs[0], 3) + " ms\n";
    report += "  by year  : " + formatNumber(sortMs[1], 3) + " ms\n";
    report += "  by rating: " + formatNumber(sortMs[2], 3) + " ms\n";
    if (linearMs > 0.0 && binaryMs > 0.0) {
        report += "\nBinary search was about " + formatNumber(linearMs / binaryMs, 0) + "x faster than linear search.\n";
    }
    if (sink == 123456789LL) report += " ";   // never true; keeps `sink` used
    return report;
}

// ===========================================================================
// Text for display
// ===========================================================================
std::string MovieRecommendationSystem::summaryText(const Movie& movie) {
    std::string text = movie.title;
    text += movie.year > 0 ? " (" + std::to_string(movie.year) + ")" : " (year unknown)";
    text += " | " + (movie.rating > 0.0 ? ratingText(movie.rating) : std::string("N/A"));
    return text;
}

std::string MovieRecommendationSystem::detailsText(const Movie& movie) {
    std::string actors, genres;
    for (int i = 0; i < movie.actorCount; i++) actors += (i > 0 ? ", " : "") + movie.actors[i];
    for (int i = 0; i < movie.genreCount; i++) genres += (i > 0 ? ", " : "") + movie.genres[i];

    std::string text;
    text += "Title:     " + movie.title + "\n";
    text += "Year:      " + (movie.year > 0 ? std::to_string(movie.year) : std::string("Unknown")) + "\n";
    text += "Rating:    " + (movie.rating > 0.0 ? ratingText(movie.rating) + " / 10" : std::string("N/A")) + "\n";
    text += "Duration:  " + (movie.duration > 0 ? std::to_string(movie.duration) + " min" : std::string("Unknown")) + "\n";
    text += "Director:  " + (movie.director.empty() ? std::string("Unknown") : movie.director) + "\n";
    text += "Actors:    " + (actors.empty() ? std::string("Unknown") : actors) + "\n";
    text += "Genres:    " + (genres.empty() ? std::string("Unknown") : genres) + "\n";
    text += "Rated:     " + (movie.contentRating.empty() ? std::string("Unknown") : movie.contentRating) + "\n";
    text += "Country:   " + (movie.country.empty() ? std::string("Unknown") : movie.country) + "\n";
    text += "Language:  " + (movie.language.empty() ? std::string("Unknown") : movie.language) + "\n";
    text += "Votes:     " + (movie.numVotes > 0 ? std::to_string(movie.numVotes) : std::string("Unknown")) + "\n";
    if (!movie.plotKeywords.empty()) text += "Keywords:  " + movie.plotKeywords + "\n";
    if (!movie.imdbLink.empty())     text += "IMDb:      " + movie.imdbLink + "\n";
    return text;
}
