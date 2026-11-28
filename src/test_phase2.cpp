
// Phase 2 tests: StringUtils, MovieStore, CSVParser.
// Usage: test_phase2.exe [path-to-csv]

#include <iostream>
#include <ctime>
#include "StringUtils.h"
#include "MovieStore.h"
#include "CSVParser.h"

using namespace std;

static int passed = 0, failed = 0;

static void check(bool condition, const char* name) {
    if (condition) {
        passed++;
        cout << "  PASS: " << name << "\n";
    } else {
        failed++;
        cout << "  FAIL: " << name << "\n";
    }
}

void testStringUtils() {
    cout << "StringUtils tests\n";

    check(trim("  hello \t\r\n") == "hello",
          "trim removes spaces/tabs/newlines");

    check(trim(string("Avatar") + "\xC2\xA0") == "Avatar",
          "trim removes UTF-8 non-breaking space");

    check(trim(string("Avatar") + "\xC3\x82\xC2\xA0") == "Avatar",
          "trim removes mis-decoded characters");

    check(trim("   ") == "", "trim of only spaces is empty");

    string f[10];

    int n = splitCSVLine("a,b,,d", f, 10);
    check(n == 4 && f[0] == "a" && f[2] == "" && f[3] == "d",
          "split keeps empty fields");

    n = splitCSVLine("x,\"Lock, Stock\",y", f, 10);
    check(n == 3 && f[1] == "Lock, Stock",
          "split keeps commas inside quotes");

    n = splitCSVLine("\"say \"\"hi\"\"\",z", f, 10);
    check(n == 2 && f[0] == "say \"hi\"",
          "split handles doubled quotes");

    n = splitCSVLine("a,b,", f, 10);
    check(n == 3 && f[2] == "",
          "trailing comma gives an empty last field");

    string p[5];
    n = splitString("Action|Sci-Fi||Drama", '|', p, 5);
    check(n == 3 && p[1] == "Sci-Fi" && p[2] == "Drama",
          "splitString skips empty parts");

    check(toIntSafe("2009") == 2009, "toIntSafe plain number");
    check(toIntSafe("2009.0") == 2009, "toIntSafe accepts decimal year");
    check(toIntSafe("abc") == 0, "toIntSafe bad input gives 0");
    check(toDoubleSafe("7.9") == 7.9, "toDoubleSafe works");

    check(equalsIgnoreCase("Tom Hanks", "tom HANKS"),
          "equalsIgnoreCase matches");

    check(!equalsIgnoreCase("Tom", "Tomm"),
          "equalsIgnoreCase different length");
}

void testMovieStore() {
    cout << "\nMovieStore tests\n";

    MovieStore store;

    for (int i = 0; i < 200; i++) {
        Movie* m = new Movie();
        m->title = "Movie";
        m->year = 1900 + i;
        store.add(m);
    }

    check(store.size() == 200, "200 movies added (array grew)");

    check(store.get(150) != nullptr && store.get(150)->id == 150,
          "ID equals position");

    check(store.get(-1) == nullptr && store.get(500) == nullptr,
          "invalid ID gives nullptr");

    check(store.findByTitleAndYear("MOVIE", 1950) == 50,
          "findByTitleAndYear ignores case");

    check(store.remove(50), "remove existing movie");
    check(!store.remove(50), "remove again returns false");

    check(store.get(50) == nullptr && store.get(51) != nullptr,
          "other IDs unchanged after delete");

    check(store.activeCount() == 199, "activeCount is 199");
}

void testRealFile(const string& path) {
    cout << "\nCSVParser tests on: " << path << "\n";

    MovieStore store;
    LoadStats stats;

    clock_t start = clock();

    bool ok = CSVParser::loadMovies(path, store, stats);

    double ms = 1000.0 * (clock() - start) / CLOCKS_PER_SEC;

    check(ok, "CSV file opened and loaded");

    if (!ok) {
        return;
    }

    stats.print();

    cout << "\nLoad time: " << ms << " ms\n";

    check(store.size() > 0, "movies were loaded into MovieStore");

    check(store.activeCount() > 0, "active movies exist");

    cout << "\nFirst 5 loaded movies:\n";

    for (int i = 0; i < 5 && i < store.size(); i++) {
        if (store.get(i) != nullptr) {
            store.get(i)->displaySummary();
        }
    }

    check(!CSVParser::loadMovies("no_such_file.csv", store, stats),
          "missing file returns false");
}

int main(int argc, char* argv[]) {
    testStringUtils();
    testMovieStore();

    string csvPath;

    if (argc > 1) {
        csvPath = argv[1];
    } else {
        csvPath = "data/movie_metadata.csv";
    }

    testRealFile(csvPath);

    cout << "\n================================\n";
    cout << "Result: " << passed << " passed, "
         << failed << " failed\n";
    cout << "================================\n";

    return failed == 0 ? 0 : 1;
}
