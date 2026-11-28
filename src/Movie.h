#ifndef MOVIE_H
#define MOVIE_H

#include <string>

// The IMDb 5000 dataset lists at most 3 actors per movie,
// and genres rarely exceed 8, so fixed-size arrays are enough here.
const int MAX_ACTORS = 3;
const int MAX_GENRES = 8;

// Movie: one record from the catalogue.
// Every other data structure in the project stores a movie's ID (or a pointer
// to it) instead of copying the whole record.
class Movie {
public:
    int id;                          // unique ID, assigned when the movie is loaded
    std::string title;
    std::string director;
    std::string actors[MAX_ACTORS];
    int actorCount;
    std::string genres[MAX_GENRES];
    int genreCount;
    double rating;                   // IMDb score, 0 means "missing"
    int year;                        // release year, 0 means "missing"
    int duration;                    // minutes, 0 means "missing"
    std::string contentRating;       // e.g. PG-13
    std::string country;
    std::string language;
    int numVotes;                    // number of IMDb voters, 0 means "missing"
    std::string plotKeywords;        // raw text, e.g. "avatar|future|marine"
    std::string imdbLink;

    Movie();

    // Both return false if the value is empty, a duplicate, or the array is full.
    bool addActor(const std::string& name);
    bool addGenre(const std::string& name);

    // Case-insensitive checks, used later by search and by the graph.
    bool hasActor(const std::string& name) const;
    bool hasGenre(const std::string& name) const;

    void displaySummary() const;     // one line, used in lists
    void displayDetails() const;     // full record
};

#endif
