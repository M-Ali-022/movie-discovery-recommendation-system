#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <string>
#include "MovieStore.h"

// Hash Table index for movie actors and genres.
// The table stores movie IDs, not duplicate Movie objects.
// Separate chaining handles collisions:
//   bucket -> Entry -> linked list of movie IDs
class HashTable {
private:
    struct MovieIdNode {
        int movieId;
        MovieIdNode* next;

        explicit MovieIdNode(int id);
    };

    struct Entry {
        std::string key;       // normalized actor or genre name
        MovieIdNode* movieIds;
        int movieCount;
        Entry* next;           // next key in the same bucket (collision chain)

        explicit Entry(const std::string& normalizedKey);
    };

    Entry** actorBuckets;
    Entry** genreBuckets;
    int bucketCount;

    int actorKeyCount;          // number of distinct actor names
    int genreKeyCount;          // number of distinct genre names
    int actorMovieLinkCount;    // actor-to-movie associations
    int genreMovieLinkCount;    // genre-to-movie associations

    static std::string makeKey(const std::string& name);
    static unsigned long hashKey(const std::string& normalizedKey, int bucketCount);

    static Entry* findEntry(Entry** buckets, int bucketCount,
                            const std::string& normalizedKey);

    static bool addAssociation(Entry** buckets, int bucketCount,
                               int& keyCount, int& linkCount,
                               const std::string& name, int movieId);

    static bool removeAssociation(Entry** buckets, int bucketCount,
                                  int& keyCount, int& linkCount,
                                  const std::string& name, int movieId);

    static int findAssociations(Entry** buckets, int bucketCount,
                                const std::string& name,
                                int movieIds[], int maxResults);

    static void deleteIndex(Entry** buckets, int bucketCount);

public:
    // A smaller bucket count can be supplied in tests to force collisions.
    // The project dataset uses the default 2053 buckets.
    explicit HashTable(int numberOfBuckets = 2053);
    ~HashTable();

    // The table owns its entries and linked-list nodes, so copying is disabled.
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // Build both indexes from every active movie in MovieStore.
    // Returns the number of active movie records processed.
    int build(const MovieStore& store);

    // Add all actors and genres belonging to an existing movie.
    // Returns false only when the movie ID is invalid/deleted.
    // Calling this more than once does not create duplicate movie-ID links.
    bool insertMovie(int movieId, const MovieStore& store);

    // Remove this movie ID from its actor and genre lists.
    // Call this BEFORE deleting the Movie from MovieStore.
    // Returns true if at least one association was removed.
    bool removeMovie(int movieId, const MovieStore& store);

    // Copy up to maxResults matching movie IDs into the supplied array.
    // Returns the number of IDs copied. Results are not sorted.
    int findMoviesByActor(const std::string& actor,
                          int movieIds[], int maxResults) const;
    int findMoviesByGenre(const std::string& genre,
                          int movieIds[], int maxResults) const;

    bool hasActor(const std::string& actor) const;
    bool hasGenre(const std::string& genre) const;

    int uniqueActorCount() const;
    int uniqueGenreCount() const;
    int actorMovieLinkCountValue() const;
    int genreMovieLinkCountValue() const;
    int getBucketCount() const;

    // Deletes all index entries but keeps the allocated bucket arrays.
    void clear();
};

#endif
