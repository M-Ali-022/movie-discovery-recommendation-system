#ifndef MOVIESTORE_H
#define MOVIESTORE_H

#include <string>
#include "Movie.h"

// MovieStore owns EVERY Movie object in the program, in a dynamic array of pointers.
// A movie's ID is its position in this array, so get(id) is instant (O(1)).
// All other structures (AVL tree, hash table, graph, watchlists) keep only IDs.
//
// When a movie is deleted its slot becomes nullptr, so other movies keep their IDs.
class MovieStore {
private:
    Movie** items;     // array of pointers to Movie
    int count;         // slots used (including deleted ones)
    int capacity;      // slots available
    void grow();       // doubles the capacity

public:
    MovieStore();
    ~MovieStore();     // deletes every movie
    MovieStore(const MovieStore&) = delete;
    MovieStore& operator=(const MovieStore&) = delete;

    int  add(Movie* movie);          // store takes ownership; returns the new ID
    Movie* get(int id) const;        // nullptr if the ID is invalid or the movie was deleted
    bool remove(int id);             // deletes the movie and leaves an empty slot
    int  size() const;               // number of slots (the highest ID + 1)
    int  activeCount() const;        // number of movies that still exist

    // Returns the ID of a movie with this title (any letter case) and year, or -1.
    // Used to detect duplicate rows. Phase 3's AVL tree will make this faster.
    int findByTitleAndYear(const std::string& title, int year) const;
};

#endif
