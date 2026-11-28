#ifndef GRAPH_H
#define GRAPH_H

#include <string>
#include "MovieStore.h"
#include "HashTable.h"

// One recommendation returned by Graph::getRecommendations().
// The Movie itself remains owned by MovieStore; this structure only stores its ID
// and the attributes it shares with the selected movie.
struct MovieRecommendation {
    int movieId;
    int sharedActorCount;
    int sharedGenreCount;
    int score;
};

// Undirected movie relationship graph.
// Two movies are connected when they share at least one actor OR genre.
//
// The graph uses adjacency lists, but creates each list only when an algorithm
// visits that movie. This is intentional: common genres such as Drama connect
// thousands of movies, so building every edge up front would use a lot of memory.
// Each temporary adjacency list is released after that vertex has been processed.
// The HashTable provides the actor/genre-to-movie IDs used to create the lists.
class Graph {
private:
    struct AdjNode {
        int movieId;
        AdjNode* next;
        explicit AdjNode(int id) : movieId(id), next(nullptr) {}
    };

    const MovieStore* store;       // non-owning; MovieStore owns all Movie objects
    const HashTable* index;        // non-owning; actor/genre lookup index

    int slotCount;                 // includes empty/deleted MovieStore slots
    int activeVertices;

    AdjNode** adjacencyHeads;      // one linked adjacency list per movie ID
    bool* adjacencyReady;          // true while that vertex's list is materialized
    int* neighborMarks;            // prevents duplicate neighbors while building a list
    int markGeneration;
    int* scratchIds;               // reused buffer for HashTable search results

    bool ensureAdjacency(int movieId);
    void addNeighbor(int sourceId, int neighborId);
    void releaseAdjacency(int movieId);
    void releaseAllAdjacency();

    int countSharedActors(const Movie* a, const Movie* b) const;
    int countSharedGenres(const Movie* a, const Movie* b) const;
    bool ranksBefore(const MovieRecommendation& a,
                     const MovieRecommendation& b) const;

public:
    Graph();
    ~Graph();

    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    // Prepare the graph's vertices and connect it to the existing indexes.
    // Adjacency lists are generated lazily as BFS/DFS/recommendations need them.
    // Returns the number of active movies (vertices).
    int build(const MovieStore& movieStore, const HashTable& hashTable);

    // Release graph memory and disconnect from MovieStore/HashTable.
    void clear();

    int getVertexCount() const;  // active movie count
    int getSlotCount() const;    // MovieStore slots, including deleted IDs
    bool hasVertex(int movieId) const;

    // Return up to maxResults similar movies, best score first.
    // Score = 3 points per shared actor + 1 point per shared genre.
    // This weights a shared actor as a more specific connection than a broad genre.
    int getRecommendations(int movieId,
                           MovieRecommendation results[],
                           int maxResults);

    // Find an unweighted shortest path using BFS.
    // Writes movie IDs from startId to endId into path[].
    // Returns the number of IDs, or 0 if no path exists / the buffer is too small.
    int shortestPath(int startId, int endId, int path[], int maxPath);

    // Iterative DFS using the project's manually implemented Stack.
    // Returns the number of visited movie IDs written to visitOrder[].
    // maxResults can limit the traversal (useful for large datasets).
    int depthFirstTraversal(int startId, int visitOrder[], int maxResults);

    // Explain the direct relationship between two movies, e.g. shared actors/genres.
    // Returns an empty string when the IDs are invalid or no direct connection exists.
    std::string describeConnection(int firstMovieId, int secondMovieId) const;
};

#endif
