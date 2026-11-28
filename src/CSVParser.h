#ifndef CSVPARSER_H
#define CSVPARSER_H

#include <string>
#include "MovieStore.h"

// Counters filled in while loading, printed as a summary afterwards.
struct LoadStats {
    int rowsRead;
    int moviesLoaded;
    int duplicatesSkipped;
    int invalidRowsSkipped;   // wrong number of fields, or no title
    int missingYear;
    int missingRating;
    int missingDirector;

    LoadStats();
    void print() const;
};

// Reads the IMDb 5000 CSV and fills a MovieStore with Movie objects.
class CSVParser {
public:
    // Returns false only if the file cannot be opened or has no usable header.
    static bool loadMovies(const std::string& filename, MovieStore& store, LoadStats& stats);
};

#endif
