// Phase 5 tests: undirected movie graph, recommendations, BFS and DFS.
// Run from the project root. Default dataset: data/movie_metadata.csv
// Usage: test_phase5.exe [path-to-csv]

#include <iostream>
#include <string>
#include "Graph.h"
#include "CSVParser.h"
#include "HashTable.h"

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

static Movie* makeMovie(const string& title, const string& actor,
                        const string& genre, double rating) {
    Movie* movie = new Movie();
    movie->title = title;
    movie->rating = rating;
    movie->addActor(actor);
    movie->addGenre(genre);
    return movie;
}

static void testBasicGraph() {
    cout << "Graph basic tests\n";

    MovieStore store;
    int alpha = store.add(makeMovie("Alpha", "Actor One", "Action", 8.0));
    int beta = store.add(makeMovie("Beta", "Actor One", "Drama", 7.0));
    int gamma = store.add(makeMovie("Gamma", "Actor Two", "Drama", 9.0));
    int isolated = store.add(makeMovie("Isolated", "Actor Four", "Comedy", 6.0));

    HashTable index;
    check(index.build(store) == 4, "actor and genre indexes built for four movies");

    Graph graph;
    check(graph.getVertexCount() == 0, "new graph starts empty");
    check(graph.build(store, index) == 4, "graph builds four active movie vertices");
    check(graph.getVertexCount() == 4, "vertex count is correct");
    check(graph.hasVertex(alpha) && !graph.hasVertex(99), "valid and invalid vertices are identified");

    MovieRecommendation recommendations[5];
    int recCount = graph.getRecommendations(alpha, recommendations, 5);
    check(recCount == 1, "recommendations find the movie sharing an actor");
    check(recCount == 0 || recommendations[0].movieId == beta,
          "recommendation returns the expected movie ID");
    check(recCount == 0 || recommendations[0].sharedActorCount == 1,
          "recommendation reports shared actor count");
    check(recCount == 0 || recommendations[0].sharedGenreCount == 0,
          "recommendation reports shared genre count");
    check(recCount == 0 || recommendations[0].score == 3,
          "shared actor receives the higher recommendation weight");
    check(recCount == 0 || recommendations[0].movieId != alpha,
          "selected movie is not recommended to itself");

    int path[10];
    int pathLength = graph.shortestPath(alpha, gamma, path, 10);
    check(pathLength == 3, "BFS finds the two-edge shortest connection path");
    check(pathLength != 3 || (path[0] == alpha && path[1] == beta && path[2] == gamma),
          "BFS returns the path in start-to-end order");
    check(pathLength != 3 || !graph.describeConnection(path[0], path[1]).empty(),
          "first path step explains its shared actor");
    check(pathLength != 3 || !graph.describeConnection(path[1], path[2]).empty(),
          "second path step explains its shared genre");

    check(graph.shortestPath(alpha, isolated, path, 10) == 0,
          "BFS returns no path for a disconnected movie");
    check(graph.shortestPath(alpha, alpha, path, 10) == 1 && path[0] == alpha,
          "shortest path from a movie to itself contains one vertex");
    check(graph.shortestPath(alpha, gamma, path, 2) == 0,
          "BFS handles an output path buffer that is too small");
    check(graph.shortestPath(-1, gamma, path, 10) == 0,
          "BFS rejects an invalid starting movie ID");

    string actorExplanation = graph.describeConnection(alpha, beta);
    string genreExplanation = graph.describeConnection(beta, gamma);
    check(actorExplanation.find("Actor One") != string::npos,
          "connection explanation names the shared actor");
    check(genreExplanation.find("Drama") != string::npos,
          "connection explanation names the shared genre");
    check(graph.describeConnection(alpha, isolated).empty(),
          "unconnected movies have no direct connection explanation");

    int order[10];
    int dfsCount = graph.depthFirstTraversal(alpha, order, 10);
    check(dfsCount == 3, "DFS visits the three movies in the connected component");
    check(dfsCount > 0 && order[0] == alpha, "DFS begins with the selected movie");

    bool sawBeta = false;
    bool sawGamma = false;
    bool sawIsolated = false;
    for (int i = 0; i < dfsCount; i++) {
        if (order[i] == beta) sawBeta = true;
        if (order[i] == gamma) sawGamma = true;
        if (order[i] == isolated) sawIsolated = true;
    }
    check(sawBeta && sawGamma && !sawIsolated,
          "DFS follows connections and does not enter a disconnected component");
    check(graph.depthFirstTraversal(alpha, order, 2) == 2,
          "DFS respects the requested visit limit");
    check(graph.depthFirstTraversal(-1, order, 10) == 0,
          "DFS rejects an invalid starting movie ID");

    graph.clear();
    check(graph.getVertexCount() == 0, "clear removes all graph vertices");
}

static void testRealDataset(const string& path) {
    cout << "\nGraph test with real dataset: " << path << "\n";

    MovieStore store;
    LoadStats stats;
    check(CSVParser::loadMovies(path, store, stats), "real movie dataset opens");

    if (store.activeCount() == 0) {
        cout << "Dataset unavailable; skipping real-dataset graph checks.\n";
        return;
    }

    HashTable index;
    int indexed = index.build(store);
    check(indexed == store.activeCount(), "hash indexes cover every active movie");

    Graph graph;
    int vertices = graph.build(store, index);
    check(vertices == store.activeCount(), "graph contains every active movie as a vertex");
    check(graph.getSlotCount() == store.size(), "graph retains MovieStore ID positions");

    int avatarId = store.findByTitleAndYear("Avatar", 2009);
    int piratesId = store.findByTitleAndYear("Pirates of the Caribbean: At World's End", 2007);
    check(avatarId != -1 && graph.hasVertex(avatarId), "Avatar (2009) exists as a graph vertex");

    MovieRecommendation recommendations[10];
    int recommendationCount = graph.getRecommendations(avatarId, recommendations, 10);
    check(recommendationCount > 0, "real dataset produces movie recommendations");

    bool validRecommendations = true;
    bool hasDuplicates = false;
    for (int i = 0; i < recommendationCount; i++) {
        if (recommendations[i].movieId == avatarId || store.get(recommendations[i].movieId) == nullptr ||
            recommendations[i].score <= 0) {
            validRecommendations = false;
        }
        for (int j = i + 1; j < recommendationCount; j++) {
            if (recommendations[i].movieId == recommendations[j].movieId) hasDuplicates = true;
        }
        if (i > 0 && recommendations[i - 1].score < recommendations[i].score) {
            validRecommendations = false;
        }
    }
    check(validRecommendations, "recommendations are valid and sorted by score");
    check(!hasDuplicates, "recommendations contain no duplicate movie IDs");

    if (recommendationCount > 0) {
        string explanation = graph.describeConnection(avatarId, recommendations[0].movieId);
        check(!explanation.empty(), "top recommendation has an explainable shared attribute");
    } else {
        check(false, "top recommendation has an explainable shared attribute");
    }

    int pathCapacity = store.size() > 0 ? store.size() : 1;
    int* pathBuffer = new int[pathCapacity];
    int pathLength = 0;
    if (avatarId != -1 && piratesId != -1) {
        pathLength = graph.shortestPath(avatarId, piratesId, pathBuffer, pathCapacity);
    }
    check(pathLength >= 2, "BFS finds a connection path between Avatar and Pirates");

    bool pathExplained = pathLength >= 2;
    for (int i = 0; i + 1 < pathLength; i++) {
        if (graph.describeConnection(pathBuffer[i], pathBuffer[i + 1]).empty()) pathExplained = false;
    }
    delete[] pathBuffer;
    check(pathExplained, "every movie-to-movie step in the path has a shared-attribute explanation");

    int visitOrder[50];
    int dfsCount = graph.depthFirstTraversal(avatarId, visitOrder, 50);
    check(dfsCount == 50, "DFS traverses a connected portion of the real graph");

    bool allValid = true;
    for (int i = 0; i < dfsCount; i++) {
        if (store.get(visitOrder[i]) == nullptr) allValid = false;
        for (int j = i + 1; j < dfsCount; j++) {
            if (visitOrder[i] == visitOrder[j]) allValid = false;
        }
    }
    check(allValid, "real-dataset DFS returns valid, unique movie IDs");

    cout << "\nGraph dataset summary\n";
    cout << "Movies (vertices):       " << graph.getVertexCount() << "\n";
    cout << "Avatar recommendations: " << recommendationCount << " (top 10 limit)\n";
    cout << "Avatar-to-Pirates path:  " << pathLength << " movie(s)\n";
    cout << "DFS sample visited:     " << dfsCount << " movie(s)\n";

    if (recommendationCount > 0) {
        cout << "\nTop recommendations for Avatar:\n";
        for (int i = 0; i < recommendationCount && i < 5; i++) {
            Movie* movie = store.get(recommendations[i].movieId);
            if (movie != nullptr) {
                cout << "  ";
                movie->displaySummary();
                cout << "     Shared actors: " << recommendations[i].sharedActorCount
                     << ", shared genres: " << recommendations[i].sharedGenreCount
                     << ", score: " << recommendations[i].score << "\n";
            }
        }
    }
}

int main(int argc, char* argv[]) {
    testBasicGraph();

    string path = argc > 1 ? argv[1] : "data/movie_metadata.csv";
    testRealDataset(path);

    cout << "\n================================\n";
    cout << "Result: " << passed << " passed, " << failed << " failed\n";
    cout << "================================\n";

    return failed == 0 ? 0 : 1;
}
