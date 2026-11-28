#include "Graph.h"
#include "Queue.h"
#include "Stack.h"
#include <climits>

Graph::Graph()
    : store(nullptr), index(nullptr), slotCount(0), activeVertices(0),
      adjacencyHeads(nullptr), adjacencyReady(nullptr), neighborMarks(nullptr),
      markGeneration(0), scratchIds(nullptr) {}

Graph::~Graph() {
    clear();
}

int Graph::build(const MovieStore& movieStore, const HashTable& hashTable) {
    clear();

    store = &movieStore;
    index = &hashTable;
    slotCount = movieStore.size();
    activeVertices = movieStore.activeCount();

    if (slotCount == 0) return 0;

    adjacencyHeads = new AdjNode*[slotCount];
    adjacencyReady = new bool[slotCount];
    neighborMarks = new int[slotCount];
    scratchIds = new int[slotCount];

    for (int i = 0; i < slotCount; i++) {
        adjacencyHeads[i] = nullptr;
        adjacencyReady[i] = false;
        neighborMarks[i] = 0;
        scratchIds[i] = -1;
    }

    return activeVertices;
}

void Graph::clear() {
    releaseAllAdjacency();

    delete[] adjacencyHeads;
    delete[] adjacencyReady;
    delete[] neighborMarks;
    delete[] scratchIds;

    adjacencyHeads = nullptr;
    adjacencyReady = nullptr;
    neighborMarks = nullptr;
    scratchIds = nullptr;

    store = nullptr;
    index = nullptr;
    slotCount = 0;
    activeVertices = 0;
    markGeneration = 0;
}

int Graph::getVertexCount() const {
    return activeVertices;
}

int Graph::getSlotCount() const {
    return slotCount;
}

bool Graph::hasVertex(int movieId) const {
    return store != nullptr && movieId >= 0 && movieId < slotCount &&
           store->get(movieId) != nullptr;
}

void Graph::addNeighbor(int sourceId, int neighborId) {
    if (neighborId == sourceId || !hasVertex(neighborId)) return;

    // A movie can share more than one actor/genre with another movie.
    // The generation mark ensures the neighbor appears only once in this list.
    if (neighborMarks[neighborId] == markGeneration) return;
    neighborMarks[neighborId] = markGeneration;

    AdjNode* node = new AdjNode(neighborId);
    node->next = adjacencyHeads[sourceId];
    adjacencyHeads[sourceId] = node;
}

bool Graph::ensureAdjacency(int movieId) {
    if (!hasVertex(movieId) || index == nullptr || adjacencyHeads == nullptr) {
        return false;
    }
    if (adjacencyReady[movieId]) return true;

    Movie* movie = store->get(movieId);
    if (movie == nullptr) return false;

    // Use a new marker value for this vertex so duplicate connections are skipped.
    if (markGeneration == INT_MAX) {
        for (int i = 0; i < slotCount; i++) neighborMarks[i] = 0;
        markGeneration = 1;
    } else {
        markGeneration++;
        if (markGeneration == 0) markGeneration = 1;
    }

    // Find every movie sharing one of this movie's actors.
    for (int a = 0; a < movie->actorCount; a++) {
        int found = index->findMoviesByActor(movie->actors[a], scratchIds, slotCount);
        for (int i = 0; i < found; i++) {
            addNeighbor(movieId, scratchIds[i]);
        }
    }

    // Find every movie sharing one of this movie's genres.
    for (int g = 0; g < movie->genreCount; g++) {
        int found = index->findMoviesByGenre(movie->genres[g], scratchIds, slotCount);
        for (int i = 0; i < found; i++) {
            addNeighbor(movieId, scratchIds[i]);
        }
    }

    adjacencyReady[movieId] = true;
    return true;
}

void Graph::releaseAdjacency(int movieId) {
    if (movieId < 0 || movieId >= slotCount || adjacencyHeads == nullptr) return;

    AdjNode* current = adjacencyHeads[movieId];
    while (current != nullptr) {
        AdjNode* next = current->next;
        delete current;
        current = next;
    }

    adjacencyHeads[movieId] = nullptr;
    if (adjacencyReady != nullptr) adjacencyReady[movieId] = false;
}

void Graph::releaseAllAdjacency() {
    if (adjacencyHeads == nullptr) return;
    for (int i = 0; i < slotCount; i++) releaseAdjacency(i);
}

int Graph::countSharedActors(const Movie* a, const Movie* b) const {
    if (a == nullptr || b == nullptr) return 0;
    int count = 0;
    for (int i = 0; i < a->actorCount; i++) {
        if (b->hasActor(a->actors[i])) count++;
    }
    return count;
}

int Graph::countSharedGenres(const Movie* a, const Movie* b) const {
    if (a == nullptr || b == nullptr) return 0;
    int count = 0;
    for (int i = 0; i < a->genreCount; i++) {
        if (b->hasGenre(a->genres[i])) count++;
    }
    return count;
}

bool Graph::ranksBefore(const MovieRecommendation& a,
                        const MovieRecommendation& b) const {
    if (a.score != b.score) return a.score > b.score;

    Movie* movieA = store->get(a.movieId);
    Movie* movieB = store->get(b.movieId);
    double ratingA = movieA == nullptr ? 0.0 : movieA->rating;
    double ratingB = movieB == nullptr ? 0.0 : movieB->rating;

    if (ratingA != ratingB) return ratingA > ratingB;
    return a.movieId < b.movieId;
}

int Graph::getRecommendations(int movieId,
                              MovieRecommendation results[],
                              int maxResults) {
    if (!hasVertex(movieId) || results == nullptr || maxResults <= 0) return 0;
    if (!ensureAdjacency(movieId)) return 0;

    Movie* selected = store->get(movieId);
    int resultCount = 0;

    for (AdjNode* node = adjacencyHeads[movieId]; node != nullptr; node = node->next) {
        Movie* candidateMovie = store->get(node->movieId);
        if (candidateMovie == nullptr) continue;

        MovieRecommendation candidate;
        candidate.movieId = node->movieId;
        candidate.sharedActorCount = countSharedActors(selected, candidateMovie);
        candidate.sharedGenreCount = countSharedGenres(selected, candidateMovie);
        candidate.score = candidate.sharedActorCount * 3 + candidate.sharedGenreCount;

        // Keep only the best maxResults entries in descending score order.
        int position = 0;
        while (position < resultCount && !ranksBefore(candidate, results[position])) {
            position++;
        }

        if (position >= maxResults) continue;

        int last = resultCount < maxResults ? resultCount : maxResults - 1;
        for (int i = last; i > position; i--) {
            results[i] = results[i - 1];
        }
        results[position] = candidate;
        if (resultCount < maxResults) resultCount++;
    }

    releaseAdjacency(movieId);
    return resultCount;
}

int Graph::shortestPath(int startId, int endId, int path[], int maxPath) {
    if (!hasVertex(startId) || !hasVertex(endId) || path == nullptr || maxPath <= 0) {
        return 0;
    }

    if (startId == endId) {
        path[0] = startId;
        return 1;
    }

    bool* visited = new bool[slotCount];
    int* parent = new int[slotCount];
    for (int i = 0; i < slotCount; i++) {
        visited[i] = false;
        parent[i] = -1;
    }

    Queue frontier;
    visited[startId] = true;
    frontier.enqueue(startId);
    bool found = false;
    int currentId = -1;

    // BFS explores one level at a time, so the first path found is shortest.
    while (frontier.dequeue(currentId)) {
        if (currentId == endId) {
            found = true;
            break;
        }

        if (!ensureAdjacency(currentId)) continue;

        for (AdjNode* node = adjacencyHeads[currentId]; node != nullptr; node = node->next) {
            int neighborId = node->movieId;
            if (!visited[neighborId]) {
                visited[neighborId] = true;
                parent[neighborId] = currentId;
                frontier.enqueue(neighborId);

                if (neighborId == endId) {
                    found = true;
                    break;
                }
            }
        }

        releaseAdjacency(currentId);
        if (found) break;
    }

    int pathLength = 0;
    if (found) {
        int* reversePath = new int[slotCount];
        int walk = endId;
        while (walk != -1 && pathLength < slotCount) {
            reversePath[pathLength++] = walk;
            if (walk == startId) break;
            walk = parent[walk];
        }

        if (pathLength == 0 || reversePath[pathLength - 1] != startId || pathLength > maxPath) {
            pathLength = 0;
        } else {
            for (int i = 0; i < pathLength; i++) {
                path[i] = reversePath[pathLength - 1 - i];
            }
        }
        delete[] reversePath;
    }

    delete[] visited;
    delete[] parent;
    return pathLength;
}

int Graph::depthFirstTraversal(int startId, int visitOrder[], int maxResults) {
    if (!hasVertex(startId) || visitOrder == nullptr || maxResults <= 0) return 0;

    bool* visited = new bool[slotCount];
    for (int i = 0; i < slotCount; i++) visited[i] = false;

    Stack pending;
    pending.push(startId);
    visited[startId] = true;  // mark when pushed, preventing duplicate stack entries

    int visitedCount = 0;
    int currentId = -1;

    while (pending.pop(currentId)) {
        visitOrder[visitedCount++] = currentId;
        if (visitedCount >= maxResults) break;

        if (!ensureAdjacency(currentId)) continue;

        // Push every not-yet-seen neighbor. Stack makes this a depth-first traversal.
        for (AdjNode* node = adjacencyHeads[currentId]; node != nullptr; node = node->next) {
            int neighborId = node->movieId;
            if (!visited[neighborId]) {
                visited[neighborId] = true;
                pending.push(neighborId);
            }
        }

        releaseAdjacency(currentId);
    }

    delete[] visited;
    return visitedCount;
}

std::string Graph::describeConnection(int firstMovieId, int secondMovieId) const {
    if (!hasVertex(firstMovieId) || !hasVertex(secondMovieId) ||
        firstMovieId == secondMovieId) return "";

    Movie* first = store->get(firstMovieId);
    Movie* second = store->get(secondMovieId);
    std::string actorText;
    std::string genreText;

    for (int i = 0; i < first->actorCount; i++) {
        if (second->hasActor(first->actors[i])) {
            if (!actorText.empty()) actorText += ", ";
            actorText += first->actors[i];
        }
    }

    for (int i = 0; i < first->genreCount; i++) {
        if (second->hasGenre(first->genres[i])) {
            if (!genreText.empty()) genreText += ", ";
            genreText += first->genres[i];
        }
    }

    if (actorText.empty() && genreText.empty()) return "";

    std::string description;
    if (!actorText.empty()) description += "Shared actor(s): " + actorText;
    if (!genreText.empty()) {
        if (!description.empty()) description += " | ";
        description += "Shared genre(s): " + genreText;
    }
    return description;
}
