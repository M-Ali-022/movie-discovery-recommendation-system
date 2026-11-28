// Phase 3 tests: AVL Tree index for the movie catalogue.
// Run from the project root: test_phase3.exe

#include <iostream>
#include <ctime>
#include "AVLTree.h"
#include "CSVParser.h"

using namespace std;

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

static int addMovie(MovieStore& store, const string& title, int year) {
    Movie* movie = new Movie();
    movie->title = title;
    movie->year = year;
    return store.add(movie);
}

void testBasicAVLOperations() {
    cout << "AVL Tree basic tests\n";

    MovieStore store;
    AVLTree tree;

    // This insertion order forces the tree to perform balancing rotations.
    int idM = addMovie(store, "Movie M", 2000);
    int idC = addMovie(store, "Movie C", 2000);
    int idA = addMovie(store, "Movie A", 2000);
    int idE = addMovie(store, "Movie E", 2000);
    int idD = addMovie(store, "Movie D", 2000);
    int idG = addMovie(store, "Movie G", 2000);
    int idZ = addMovie(store, "Movie Z", 2000);
    int idT = addMovie(store, "Movie T", 2000);

    check(tree.isEmpty(), "new AVL tree is empty");
    check(tree.insert(idM, store), "insert first movie");
    check(tree.insert(idC, store), "insert second movie");
    check(tree.insert(idA, store), "insert third movie and rebalance");
    check(tree.insert(idE, store), "insert fourth movie");
    check(tree.insert(idD, store), "insert fifth movie and rebalance");
    check(tree.insert(idG, store), "insert sixth movie");
    check(tree.insert(idZ, store), "insert seventh movie");
    check(tree.insert(idT, store), "insert eighth movie");

    check(tree.size() == 8, "tree contains eight unique movies");
    check(tree.isBalanced(), "tree remains balanced after insertions");
    check(tree.height() <= 4, "height remains small after balancing");

    check(tree.search("movie a", 2000) == idA,
          "search is case-insensitive");
    check(tree.search("Movie M", 2000) == idM,
          "search returns the correct movie ID");
    check(tree.search("Missing Movie", 2000) == -1,
          "search returns -1 when movie is absent");

    int idM2021 = addMovie(store, "Movie M", 2021);
    check(tree.insert(idM2021, store),
          "same title with a different year can be inserted");
    check(tree.search("Movie M", 2021) == idM2021,
          "search distinguishes movies by year");

    int duplicateId = addMovie(store, "MOVIE M", 2000);
    check(!tree.insert(duplicateId, store),
          "duplicate title and year are rejected");
    check(!tree.insert(-1, store), "invalid movie ID is rejected");

    check(tree.remove("Movie A", 2000), "remove an existing movie index entry");
    check(tree.search("Movie A", 2000) == -1,
          "removed movie can no longer be found in the tree");
    check(!tree.remove("Movie A", 2000), "removing the same entry twice returns false");
    check(tree.isBalanced(), "tree remains balanced after deletion");

    check(tree.remove("Movie M", 2000), "remove another movie entry");
    check(tree.search("Movie M", 2021) == idM2021,
          "same title with another year remains in the tree");
    check(tree.isBalanced(), "tree remains balanced after more deletions");

    tree.clear();
    check(tree.isEmpty() && tree.size() == 0,
          "clear removes all tree nodes");
}

void testRealDataset(const string& csvPath) {
    cout << "\nAVL Tree test with real dataset: " << csvPath << "\n";

    MovieStore store;
    LoadStats stats;
    bool loaded = CSVParser::loadMovies(csvPath, store, stats);
    check(loaded, "real movie dataset opens");
    if (!loaded) return;

    AVLTree tree;
    int inserted = 0;
    clock_t start = clock();

    for (int id = 0; id < store.size(); id++) {
        if (store.get(id) != nullptr && tree.insert(id, store)) {
            inserted++;
        }
    }

    double loadMs = 1000.0 * (clock() - start) / CLOCKS_PER_SEC;

    check(inserted == store.activeCount(),
          "every active movie is indexed exactly once");
    check(tree.size() == store.activeCount(),
          "AVL tree size matches active movie count");
    check(tree.isBalanced(), "AVL tree remains balanced with real dataset");
    check(tree.height() <= 20, "tree height is controlled for 4,000+ movies");

    int avatarId = store.findByTitleAndYear("Avatar", 2009);
    check(avatarId >= 0 && tree.search("AVATAR", 2009) == avatarId,
          "find Avatar (2009) using the AVL tree");

    int halloween1978 = store.findByTitleAndYear("Halloween", 1978);
    check(halloween1978 >= 0 && tree.search("Halloween", 1978) == halloween1978,
          "find Halloween (1978)");

    check(tree.search("This Movie Does Not Exist", 1900) == -1,
          "missing title returns -1");

    cout << "\nAVL dataset summary\n";
    cout << "Movies indexed: " << tree.size() << "\n";
    cout << "Tree height:    " << tree.height() << "\n";
    cout << "Index time:     " << loadMs << " ms\n";
}

int main() {
    testBasicAVLOperations();
    testRealDataset("data/movie_metadata.csv");

    cout << "\n================================\n";
    cout << "Result: " << passed << " passed, " << failed << " failed\n";
    cout << "================================\n";

    return failed == 0 ? 0 : 1;
}
