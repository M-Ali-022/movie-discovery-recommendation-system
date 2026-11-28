#include "HashTable.h"
#include "StringUtils.h"

HashTable::MovieIdNode::MovieIdNode(int id)
    : movieId(id), next(nullptr) {}

HashTable::Entry::Entry(const std::string& normalizedKey)
    : key(normalizedKey), movieIds(nullptr), movieCount(0), next(nullptr) {}

HashTable::HashTable(int numberOfBuckets)
    : actorBuckets(nullptr), genreBuckets(nullptr),
      bucketCount(numberOfBuckets > 0 ? numberOfBuckets : 1),
      actorKeyCount(0), genreKeyCount(0),
      actorMovieLinkCount(0), genreMovieLinkCount(0) {
    actorBuckets = new Entry*[bucketCount];
    genreBuckets = new Entry*[bucketCount];

    for (int i = 0; i < bucketCount; i++) {
        actorBuckets[i] = nullptr;
        genreBuckets[i] = nullptr;
    }
}

HashTable::~HashTable() {
    clear();
    delete[] actorBuckets;
    delete[] genreBuckets;
}

std::string HashTable::makeKey(const std::string& name) {
    return toLowerCopy(trim(name));
}

// djb2 string hash: each character contributes to the final bucket number.
unsigned long HashTable::hashKey(const std::string& normalizedKey, int bucketCount) {
    unsigned long hash = 5381;

    for (unsigned int i = 0; i < normalizedKey.length(); i++) {
        hash = ((hash << 5) + hash) +
               static_cast<unsigned char>(normalizedKey[i]);
    }

    return hash % static_cast<unsigned long>(bucketCount);
}

HashTable::Entry* HashTable::findEntry(Entry** buckets, int bucketCount,
                                      const std::string& normalizedKey) {
    if (normalizedKey.empty() || bucketCount <= 0) return nullptr;

    unsigned long index = hashKey(normalizedKey, bucketCount);
    Entry* current = buckets[index];

    // Search the collision chain in this bucket.
    while (current != nullptr) {
        if (current->key == normalizedKey) return current;
        current = current->next;
    }

    return nullptr;
}

bool HashTable::addAssociation(Entry** buckets, int bucketCount,
                               int& keyCount, int& linkCount,
                               const std::string& name, int movieId) {
    std::string normalizedKey = makeKey(name);
    if (normalizedKey.empty() || movieId < 0) return false;

    unsigned long index = hashKey(normalizedKey, bucketCount);
    Entry* current = buckets[index];

    // If this actor/genre already has an entry, add the movie ID to its list.
    while (current != nullptr) {
        if (current->key == normalizedKey) {
            MovieIdNode* idNode = current->movieIds;
            while (idNode != nullptr) {
                if (idNode->movieId == movieId) return false; // no duplicates
                idNode = idNode->next;
            }

            MovieIdNode* newId = new MovieIdNode(movieId);
            newId->next = current->movieIds;
            current->movieIds = newId;
            current->movieCount++;
            linkCount++;
            return true;
        }
        current = current->next;
    }

    // This is a new actor/genre name, so create a new hash-table entry.
    Entry* newEntry = new Entry(normalizedKey);
    newEntry->movieIds = new MovieIdNode(movieId);
    newEntry->movieCount = 1;

    // Insert at the start of the bucket's collision chain.
    newEntry->next = buckets[index];
    buckets[index] = newEntry;

    keyCount++;
    linkCount++;
    return true;
}

bool HashTable::removeAssociation(Entry** buckets, int bucketCount,
                                  int& keyCount, int& linkCount,
                                  const std::string& name, int movieId) {
    std::string normalizedKey = makeKey(name);
    if (normalizedKey.empty() || movieId < 0) return false;

    unsigned long index = hashKey(normalizedKey, bucketCount);
    Entry* previousEntry = nullptr;
    Entry* currentEntry = buckets[index];

    while (currentEntry != nullptr && currentEntry->key != normalizedKey) {
        previousEntry = currentEntry;
        currentEntry = currentEntry->next;
    }

    if (currentEntry == nullptr) return false;

    MovieIdNode* previousId = nullptr;
    MovieIdNode* currentId = currentEntry->movieIds;

    while (currentId != nullptr && currentId->movieId != movieId) {
        previousId = currentId;
        currentId = currentId->next;
    }

    if (currentId == nullptr) return false;

    // Unlink and delete the matching movie-ID node.
    if (previousId == nullptr) currentEntry->movieIds = currentId->next;
    else previousId->next = currentId->next;

    delete currentId;
    currentEntry->movieCount--;
    linkCount--;

    // If no movies use this actor/genre, delete the Entry as well.
    if (currentEntry->movieCount == 0) {
        if (previousEntry == nullptr) buckets[index] = currentEntry->next;
        else previousEntry->next = currentEntry->next;

        delete currentEntry;
        keyCount--;
    }

    return true;
}

int HashTable::findAssociations(Entry** buckets, int bucketCount,
                                const std::string& name,
                                int movieIds[], int maxResults) {
    std::string normalizedKey = makeKey(name);
    if (normalizedKey.empty() || movieIds == nullptr || maxResults <= 0) return 0;

    Entry* entry = findEntry(buckets, bucketCount, normalizedKey);
    if (entry == nullptr) return 0;

    int copied = 0;
    MovieIdNode* current = entry->movieIds;

    while (current != nullptr && copied < maxResults) {
        movieIds[copied++] = current->movieId;
        current = current->next;
    }

    return copied;
}

void HashTable::deleteIndex(Entry** buckets, int bucketCount) {
    if (buckets == nullptr) return;

    for (int i = 0; i < bucketCount; i++) {
        Entry* currentEntry = buckets[i];

        while (currentEntry != nullptr) {
            Entry* nextEntry = currentEntry->next;

            MovieIdNode* currentId = currentEntry->movieIds;
            while (currentId != nullptr) {
                MovieIdNode* nextId = currentId->next;
                delete currentId;
                currentId = nextId;
            }

            delete currentEntry;
            currentEntry = nextEntry;
        }

        buckets[i] = nullptr;
    }
}

int HashTable::build(const MovieStore& store) {
    clear();

    int moviesProcessed = 0;
    for (int id = 0; id < store.size(); id++) {
        if (store.get(id) == nullptr) continue;
        insertMovie(id, store);
        moviesProcessed++;
    }

    return moviesProcessed;
}

bool HashTable::insertMovie(int movieId, const MovieStore& store) {
    Movie* movie = store.get(movieId);
    if (movie == nullptr) return false;

    for (int i = 0; i < movie->actorCount; i++) {
        addAssociation(actorBuckets, bucketCount, actorKeyCount,
                       actorMovieLinkCount, movie->actors[i], movieId);
    }

    for (int i = 0; i < movie->genreCount; i++) {
        addAssociation(genreBuckets, bucketCount, genreKeyCount,
                       genreMovieLinkCount, movie->genres[i], movieId);
    }

    return true;
}

bool HashTable::removeMovie(int movieId, const MovieStore& store) {
    Movie* movie = store.get(movieId);
    if (movie == nullptr) return false;

    bool removedAny = false;

    for (int i = 0; i < movie->actorCount; i++) {
        if (removeAssociation(actorBuckets, bucketCount, actorKeyCount,
                              actorMovieLinkCount, movie->actors[i], movieId)) {
            removedAny = true;
        }
    }

    for (int i = 0; i < movie->genreCount; i++) {
        if (removeAssociation(genreBuckets, bucketCount, genreKeyCount,
                              genreMovieLinkCount, movie->genres[i], movieId)) {
            removedAny = true;
        }
    }

    return removedAny;
}

int HashTable::findMoviesByActor(const std::string& actor,
                                int movieIds[], int maxResults) const {
    return findAssociations(actorBuckets, bucketCount, actor, movieIds, maxResults);
}

int HashTable::findMoviesByGenre(const std::string& genre,
                                int movieIds[], int maxResults) const {
    return findAssociations(genreBuckets, bucketCount, genre, movieIds, maxResults);
}

bool HashTable::hasActor(const std::string& actor) const {
    return findEntry(actorBuckets, bucketCount, makeKey(actor)) != nullptr;
}

bool HashTable::hasGenre(const std::string& genre) const {
    return findEntry(genreBuckets, bucketCount, makeKey(genre)) != nullptr;
}

int HashTable::uniqueActorCount() const { return actorKeyCount; }
int HashTable::uniqueGenreCount() const { return genreKeyCount; }
int HashTable::actorMovieLinkCountValue() const { return actorMovieLinkCount; }
int HashTable::genreMovieLinkCountValue() const { return genreMovieLinkCount; }
int HashTable::getBucketCount() const { return bucketCount; }

void HashTable::clear() {
    deleteIndex(actorBuckets, bucketCount);
    deleteIndex(genreBuckets, bucketCount);

    actorKeyCount = 0;
    genreKeyCount = 0;
    actorMovieLinkCount = 0;
    genreMovieLinkCount = 0;
}
