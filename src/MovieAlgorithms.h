#ifndef MOVIEALGORITHMS_H
#define MOVIEALGORITHMS_H

#include <string>
#include "MovieStore.h"

// Fields supported by the manual Merge Sort implementation.
enum class MovieSortField {
    TITLE,
    YEAR,
    RATING
};

// Searching and sorting algorithms for arrays of MovieStore IDs.
// MovieStore remains the owner of Movie objects; these functions only rearrange
// or return integer IDs, never copy or delete Movie records.
class MovieAlgorithms {
public:
    // Stable Merge Sort. The caller supplies an array of valid MovieStore IDs.
    // Returns false if count is positive but ids is nullptr.
    // Missing years/ratings and invalid IDs are placed after known values.
    // The descending flag reverses the selected field, but missing values remain last.
    static bool mergeSort(int ids[], int count, const MovieStore& store,
                          MovieSortField field, bool descending = false);

    // Binary search requires the ID array to be sorted in ASCENDING order by
    // the matching field using mergeSort(). Returns one matching movie ID, or -1.
    // For a repeated title/year, any one matching ID may be returned.
    static int binarySearchByTitle(const int sortedIds[], int count,
                                   const MovieStore& store,
                                   const std::string& title);
    static int binarySearchByYear(const int sortedIds[], int count,
                                  const MovieStore& store, int year);

    // Linear search scans the original MovieStore and does not require sorting.
    // Title matching is exact and case-insensitive. Returns the first match or -1.
    static int linearSearchByTitle(const MovieStore& store,
                                   const std::string& title);

    // Finds all movies containing the actor/genre, up to maxResults.
    // Results are written into the caller's array; returns the number written.
    static int linearSearchByActor(const MovieStore& store,
                                   const std::string& actor,
                                   int results[], int maxResults);
    static int linearSearchByGenre(const MovieStore& store,
                                   const std::string& genre,
                                   int results[], int maxResults);
};

#endif
