# Movie Discovery & Recommendation System

A desktop application for browsing a catalogue of about 4,900 movies, getting recommendations, finding how two movies are connected, and managing a personal watchlist. The core logic is written in C++17 with **hand-made data structures (no STL containers)**. The interface is built with Qt 6.

> **Course:** Data Structures and Algorithms (CS2003), FAST-NUCES
> **Domain:** Entertainment / movie recommendation (IMDb 5000 dataset)

---

## 1. What it does

| Area | Features |
|---|---|
| **Profiles** | Create and switch between local user profiles. Each profile saves its own watchlist, favourites and viewing history. |
| **Home** | Pick a movie and get recommendations for similar movies. Or get recommendations based on your favourites. |
| **Browse** | Search by title, actor, genre, year or rating range. Sort by rating, year or title (ascending or descending). |
| **Watchlist / Favourites** | Add and remove movies from the movie details window. Each list has its own tab. |
| **Recently Viewed** | The movies you opened most recently, newest first. |
| **Connections** | Choose two movies and see the shortest chain of movies linking them, with the reason for every link (shared actor or genre). |
| **Actors** | Type an actor's name to see their full filmography, oldest first, with career years and average rating. |
| **Catalogue** | Add, edit and delete movies. Every index stays consistent after each change. The catalogue can be saved to disk. |
| **Benchmark** | Times linear search, binary search and the AVL tree on the same lookups, and times Merge Sort on the whole catalogue. |
| **Posters (optional)** | Real movie posters are downloaded once and cached on disk. Without a key, generated posters are used. |

---

## 2. Requirements coverage

The assignment asks for at least one topic from each of four modules. This project implements:

| Module | Implemented | Where it is used |
|---|---|---|
| **Linear structures** | Dynamic array, singly linked list, stack, queue | Dynamic array: `MovieStore`. Linked list: watchlist, favourites, actor and genre lists. Stack: recently viewed, DFS. Queue: BFS. |
| **Hierarchical structures** | AVL tree (self-balancing BST) | Title index, keyed by (title, year). |
| **Graph and network analysis** | Adjacency-list graph, BFS, DFS | Recommendations, shortest connection between two movies, exploring related movies. |
| **Data processing and benchmarking** | Linear search, binary search, Merge Sort (recursive), benchmark | Search and sort in Browse, and the Benchmark tab. |

### Topics not implemented, and why

| Topic | Reason |
|---|---|
| Doubly linked list | Lists are only added to, removed from and read forward. A `prev` pointer would use memory and give nothing in return. |
| Heap / priority queue | Nothing in the system needs "always take the smallest or largest next". Sorting by rating is done with Merge Sort. Recommendation results are kept in a small ordered array. |
| Dijkstra / Bellman-Ford | The movie graph is unweighted: every link counts as one step. BFS already finds shortest paths in an unweighted graph. |
| Prim / Kruskal (MST) | No feature needs the cheapest way to connect all movies, so a spanning tree would have no use. |
| B-Tree | All data is held in memory, so the AVL tree is enough. B-Trees are designed for disk-based indexes. |

---

## 3. Architecture

```
+--------------------------------------------------------------+
|  Qt GUI (gui/)                                               |
|  Login | Home | Browse | Watchlist | Favourites | Recent      |
|  Connections | Actors | Catalogue | Benchmark                 |
+------------------------------+-------------------------------+
                               | calls
+------------------------------v-------------------------------+
|  MovieRecommendationSystem  (one class, the only entry point) |
|  keeps all structures in step: add / edit / delete / save     |
+--+-----------+------------+------------+------------+---------+
   |           |            |            |            |
MovieStore   AVLTree     HashTable     Graph      UserProfile
(owns all    (title      (actor and    (shared    (watchlist,
 Movie        index)      genre ->      actor or   favourites,
 objects)                 movie IDs)    genre)     recent)
                                          |
                          Queue / Stack / LinkedList / MovieAlgorithms
```

**Design rule:** `MovieStore` is the only place that owns `Movie` objects. Every other structure stores only integer movie IDs. This means a movie is never copied, and edits and deletes only have to be applied in one place per index.

### Data structures

| Structure | File | Purpose | Complexity |
|---|---|---|---|
| Dynamic array | `MovieStore` | Stores every movie. ID = array position, so lookup by ID is direct. Deleted slots become empty so other IDs never change. | access O(1) |
| AVL tree | `AVLTree` | Index of movies by (normalised title, year). Rebalances itself with rotations. Supports exact and prefix search. | insert, search, delete O(log n) |
| Hash table (separate chaining) | `HashTable` | Maps an actor name or genre to a linked list of movie IDs. Powers actor filmography and genre search. | average O(1) |
| Graph (adjacency list) | `Graph` | Undirected. Two movies are connected when they share an actor or a genre. Adjacency lists are built only when a movie is visited, because common genres such as Drama connect thousands of movies. | BFS/DFS O(V + E) |
| Singly linked list | `LinkedList` | Watchlist, favourites, and the lists inside the hash table. | add O(1), remove O(n) |
| Stack | `Stack` | Recently viewed (keeps the latest 10) and the iterative DFS. | push, pop O(1) |
| Queue | `Queue` | The BFS frontier. | enqueue, dequeue O(1) |

### Algorithms

| Algorithm | File | Used for | Complexity |
|---|---|---|---|
| Merge Sort (recursive) | `MovieAlgorithms` | Sorting results by title, year or rating, in either direction. | O(n log n) |
| Binary search | `MovieAlgorithms` | Searching a sorted array of IDs. | O(log n) |
| Linear search | `MovieAlgorithms` | Baseline for the benchmark and unsorted data. | O(n) |
| BFS for recommendations | `Graph` | Finds related movies. Score = shared actors x 3 + shared genres. | O(V + E) |
| BFS for connections | `Graph` | Shortest chain between two movies. BFS explores one level at a time, so the first path found is the shortest. | O(V + E) |
| DFS (iterative, with a stack) | `Graph` | Exploring everything reachable from a movie. | O(V + E) |

---

## 4. Project structure

```
project_DS/
|-- src/                     Core logic (no GUI code)
|   |-- Movie.*              Movie record
|   |-- MovieStore.*         Owns all movies (dynamic array)
|   |-- AVLTree.*            Title index
|   |-- HashTable.*          Actor and genre index
|   |-- Graph.*              Relationship graph, BFS, DFS
|   |-- LinkedList.*  Stack.*  Queue.*
|   |-- MovieAlgorithms.*    Merge Sort, binary and linear search
|   |-- UserProfile.*        Per-user lists, saved to disk
|   |-- CSVParser.*  StringUtils.*
|   |-- MovieRecommendationSystem.*   Single entry point used by the GUI
|   `-- test_phase1.cpp ... test_phase8.cpp   Test programs
|-- gui/                     Qt 6 interface
|-- data/
|   `-- movie_metadata.csv   IMDb 5000 movie dataset
`-- .vscode/tasks.json       Build tasks for the test programs
```

---

## 5. Build and run

### Requirements
- Windows with **MSYS2 (UCRT64)**
- Packages: `pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-qt6-base`

### Build and start the application
Open the **MSYS2 UCRT64** shell, then:

```bash
cd /c/path/to/project_DS/gui
cmake -G Ninja -S . -B build
cmake --build build
./build/MovieGUI.exe
```

The program finds the `data/` folder automatically by searching upward from the executable.

### Real posters (optional)
1. Get a free API key at https://www.omdbapi.com/apikey.aspx
2. Save it as a single line in `data/omdb_key.txt` (this file is ignored by Git).
3. Run the app. Posters are downloaded the first time a movie is shown and saved in `data/posters/`. After that they load from disk, even offline.

Without a key, the application works normally and shows generated posters.

---

## 6. Testing

Each development phase has its own test program in `src/`. Phase 8 tests the whole system (122 checks); phase 1 tests the linear structures (40 checks).

```bash
# from the project root, in the MSYS2 UCRT64 shell
g++ -std=c++17 -Wall -Wextra -Isrc \
    src/AVLTree.cpp src/CSVParser.cpp src/Graph.cpp src/HashTable.cpp \
    src/LinkedList.cpp src/Movie.cpp src/MovieAlgorithms.cpp \
    src/MovieRecommendationSystem.cpp src/MovieStore.cpp src/Queue.cpp \
    src/Stack.cpp src/StringUtils.cpp src/UserProfile.cpp \
    src/test_phase8.cpp -o test_phase8.exe
./test_phase8.exe
```

The other phases can be built with the tasks in `.vscode/tasks.json` (Terminal > Run Task in VS Code).

---

## 7. Benchmark

The **Benchmark** tab runs the same title lookups with three methods and times Merge Sort on the whole catalogue. Numbers depend on the computer, so run it a few times. On a typical run with 200 lookups, binary search and the AVL tree were roughly 8 to 10 times faster than linear search, which matches O(log n) against O(n).

---

## 8. Group members

| Name | Roll number | Responsible for |
|---|---|---|
| _Member 1_ | _xx-xxxx_ | _e.g. AVL tree, hash table_ |
| _Member 2_ | _xx-xxxx_ | _e.g. graph, BFS/DFS, recommendations_ |
| _Member 3_ | _xx-xxxx_ | _e.g. sorting, searching, benchmark_ |
| _Member 4_ | _xx-xxxx_ | _e.g. user profiles, GUI_ |

---

## 9. Data source

Movie data comes from the public **IMDb 5000 Movie Dataset** (`movie_metadata.csv`). Posters, when enabled, are fetched from the OMDb API and cached locally. They are not stored in this repository.
