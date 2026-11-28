#ifndef MOVIERECOMMENDATIONSYSTEM_H
#define MOVIERECOMMENDATIONSYSTEM_H

#include <string>
#include "Movie.h"
#include "MovieStore.h"
#include "AVLTree.h"
#include "HashTable.h"
#include "Graph.h"
#include "UserProfile.h"
#include "MovieAlgorithms.h"
#include "CSVParser.h"

// ---------------------------------------------------------------------------
// ResultList: a small owner of an int array, used to return lists of movie IDs.
// The system never uses STL containers, so this tiny class plays the role of
// "a list of results" and frees its memory automatically (no leaks).
// ---------------------------------------------------------------------------
class ResultList {
public:
    int* ids;        // the movie IDs found so far
    int  count;      // how many IDs are stored
    int  capacity;   // size of the array

    explicit ResultList(int maxItems);
    ~ResultList();
    ResultList(const ResultList&) = delete;
    ResultList& operator=(const ResultList&) = delete;

    void clear();
    bool add(int movieId);   // false if the list is full
};

// One recommended movie plus the reason it was chosen.
struct Recommendation {
    int movieId;
    int sharedActorCount;
    int sharedGenreCount;
    int score;               // actor = 3 points, genre = 1 point
    int becauseOfMovieId;    // which favourite/selected movie it is similar to
};

// ---------------------------------------------------------------------------
// MovieRecommendationSystem
//
// The ONE class the user interface (GUI or console) talks to.
// It owns every data structure and keeps them consistent:
//
//   MovieStore   : owns all Movie objects (ID = array position)
//   AVLTree      : title index (add/search/delete by title + year)
//   HashTable    : actor -> movies and genre -> movies (separate chaining)
//   Graph        : movies connected by shared actors/genres (BFS / DFS)
//   UserProfile  : the signed-in user's watchlist, favourites, history
//   Sorted arrays: title / year / rating ID arrays (Merge Sort) used for
//                  Binary Search
//
// This class has NO printing and NO Qt code. It only returns data, so the same
// class works with a GUI, a console menu, or an automated test.
// ---------------------------------------------------------------------------
class MovieRecommendationSystem {
private:
    // ----- core data structures -----
    MovieStore  store;
    AVLTree     titleIndex;
    HashTable   lookupIndex;
    Graph       graph;
    UserProfile currentUser;

    // ----- bookkeeping -----
    std::string dataDirectory;      // e.g. "data"
    std::string lastMessage;        // human-readable result of the last action
    LoadStats   loadStats;
    bool        initialized;
    bool        catalogueModified;  // true when changes are not yet saved

    // ----- sorted caches (rebuilt lazily after any catalogue change) -----
    int* titleSorted;               // active IDs sorted by title (A-Z)
    int* yearSorted;                // sorted by year; unknown years last
    int* ratingSorted;              // sorted by rating; unknown last
    int  sortedCount;
    int  yearKnownCount;            // how many entries have a known year
    int  ratingKnownCount;          // how many entries have a known rating
    bool cachesValid;

    // ----- private helpers -----
    std::string usersDirectory() const;
    std::string catalogueSavePath() const;
    std::string originalDatasetPath() const;

    void rebuildSortedCaches();
    void releaseSortedCaches();
    int  lowerBoundYear(int year);              // first index with year >= value
    int  lowerBoundRating(double rating);       // first index with rating >= value
    int  upperBoundRating(double rating);       // first index with rating > value

    void buildIndexes();                        // AVL + hash table + graph
    void removePlaceholderMovies();             // see saveCatalogue()
    void cleanOtherProfilesOnDisk();

    bool validateMovie(const Movie& movie, int ignoreId);
    static Movie sanitizeMovie(const Movie& input);

    bool requireUser(const char* action);
    void fillFromList(const LinkedList& list, ResultList& out) const;
    int  searchActorPartial(const std::string& text, ResultList& out);

public:
    MovieRecommendationSystem();
    ~MovieRecommendationSystem();
    MovieRecommendationSystem(const MovieRecommendationSystem&) = delete;
    MovieRecommendationSystem& operator=(const MovieRecommendationSystem&) = delete;

    // ===== Start-up =====
    // Loads the catalogue (data/catalogue.csv if saved earlier, otherwise the
    // original data/movie_metadata.csv) and builds all indexes.
    bool initialize(const std::string& dataDir = "data");
    const LoadStats& getLoadStats() const;
    const std::string& getLastMessage() const;

    // ===== User profiles =====
    bool createUser(const std::string& username);
    bool selectUser(const std::string& username);
    void signOut();
    bool hasCurrentUser() const;
    std::string getCurrentUsername() const;
    // Fills names[] (sorted A-Z) with up to maxNames saved profiles.
    int  listUsers(std::string names[], int maxNames) const;

    // ===== Catalogue access =====
    const Movie* getMovie(int movieId) const;       // nullptr if invalid/deleted
    int  getMovieCount() const;                     // movies that exist
    int  getMovieSlotCount() const;                 // size to use for ResultList
    // Returns the movie and records it in the user's recently-viewed stack.
    const Movie* openMovie(int movieId);

    // ===== Searching (all clear `out` first and return out.count) =====
    int  searchByTitle(const std::string& text, ResultList& out);      // contains, any case
    int  searchByActor(const std::string& actor, ResultList& out);     // hash table, then partial
    int  searchByGenre(const std::string& genre, ResultList& out);     // hash table
    int  searchByYear(int year, ResultList& out);                      // binary search
    int  searchByRatingRange(double minRating, double maxRating, ResultList& out); // binary search
    // Exact lookup. With a year it uses the AVL tree; without one it uses
    // binary search on the sorted title array. Returns -1 if not found.
    int  findMovieByTitle(const std::string& title, int year = 0);

    // ===== Browsing / sorting =====
    int  getAllMovies(ResultList& out);
    int  getSortedMovies(MovieSortField field, bool descending, ResultList& out);
    // Re-orders an existing result list with Merge Sort (used by the Browse screen).
    void sortMovies(ResultList& list, MovieSortField field, bool descending);
    int  listGenres(std::string genres[], int maxGenres) const;        // distinct, A-Z

    // ===== Actor filmography =====
    int  getActorFilmography(const std::string& actor, ResultList& out);   // oldest first
    int  getCoStarMovies(int movieId, ResultList& out);   // other movies sharing an actor

    // ===== Watchlist =====
    bool addToWatchlist(int movieId);
    bool removeFromWatchlist(int movieId);
    bool isInWatchlist(int movieId) const;
    int  getWatchlist(ResultList& out) const;

    // ===== Favourites =====
    bool addToFavourites(int movieId);
    bool removeFromFavourites(int movieId);
    bool isFavourite(int movieId) const;
    int  getFavourites(ResultList& out) const;

    // ===== Recently viewed (newest first) =====
    int  getRecentlyViewed(ResultList& out) const;

    // ===== Recommendations and connections (Graph + BFS) =====
    int  getRecommendations(int movieId, Recommendation results[], int maxResults);
    int  getRecommendationsFromFavourites(Recommendation results[], int maxResults);
    // Shortest path (BFS). Fills path with movie IDs from first to second.
    // Returns the number of movies in the path, or 0 if none exists.
    int  findConnection(int firstMovieId, int secondMovieId, ResultList& path);
    // Text such as "Shared actor(s): X | Shared genre(s): Y" for two linked movies.
    std::string describeConnection(int firstMovieId, int secondMovieId) const;
    // Depth-first exploration (iterative, Stack based). Returns IDs visited.
    int  exploreFrom(int movieId, ResultList& out);

    // ===== Catalogue management =====
    bool addMovie(const Movie& movie, int& newMovieId);
    bool updateMovie(int movieId, const Movie& newDetails);
    bool deleteMovie(int movieId);
    bool saveCatalogue();
    bool saveAll();                         // catalogue (if changed) + current profile
    bool hasUnsavedChanges() const;

    // ===== Performance comparison =====
    // Returns a multi-line report: Linear vs Binary vs AVL search, and Merge Sort times.
    std::string runBenchmark(int lookupCount = 200);

    // ===== Text for display (GUI-friendly replacements for cout) =====
    static std::string summaryText(const Movie& movie);   // "Avatar (2009) | 7.9"
    static std::string detailsText(const Movie& movie);   // multi-line full record
};

#endif
