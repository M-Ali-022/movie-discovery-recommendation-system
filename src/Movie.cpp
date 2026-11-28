#include "Movie.h"
#include <iostream>
#include <iomanip>
#include "StringUtils.h"

Movie::Movie()
    : id(-1), actorCount(0), genreCount(0),
      rating(0.0), year(0), duration(0), numVotes(0) {}

bool Movie::hasActor(const std::string& name) const {
    std::string target = toLowerCopy(name);
    for (int i = 0; i < actorCount; i++) {
        if (toLowerCopy(actors[i]) == target) return true;
    }
    return false;
}

bool Movie::hasGenre(const std::string& name) const {
    std::string target = toLowerCopy(name);
    for (int i = 0; i < genreCount; i++) {
        if (toLowerCopy(genres[i]) == target) return true;
    }
    return false;
}

bool Movie::addActor(const std::string& name) {
    if (name.empty()) return false;          // missing field in the CSV
    if (actorCount >= MAX_ACTORS) return false;
    if (hasActor(name)) return false;        // avoid duplicates
    actors[actorCount++] = name;
    return true;
}

bool Movie::addGenre(const std::string& name) {
    if (name.empty()) return false;
    if (genreCount >= MAX_GENRES) return false;
    if (hasGenre(name)) return false;
    genres[genreCount++] = name;
    return true;
}

void Movie::displaySummary() const {
    std::cout << "[" << id << "] " << title;
    if (year > 0) std::cout << " (" << year << ")";
    else          std::cout << " (year unknown)";

    std::cout << " | Rating: ";
    if (rating > 0) {
        std::cout << std::fixed << std::setprecision(1) << rating;
        std::cout.unsetf(std::ios::fixed);   // restore default formatting
        std::cout << std::setprecision(6);
    } else {
        std::cout << "N/A";
    }
    std::cout << "\n";
}

void Movie::displayDetails() const {
    std::cout << "----------------------------------------\n";
    std::cout << "ID:        " << id << "\n";
    std::cout << "Title:     " << title << "\n";
    std::cout << "Year:      "; if (year > 0) std::cout << year; else std::cout << "Unknown"; std::cout << "\n";
    std::cout << "Rating:    "; if (rating > 0) std::cout << rating; else std::cout << "N/A"; std::cout << "\n";
    std::cout << "Duration:  "; if (duration > 0) std::cout << duration << " min"; else std::cout << "Unknown"; std::cout << "\n";
    std::cout << "Director:  " << (director.empty() ? "Unknown" : director) << "\n";

    std::cout << "Actors:    ";
    if (actorCount == 0) std::cout << "Unknown";
    for (int i = 0; i < actorCount; i++) {
        if (i > 0) std::cout << ", ";
        std::cout << actors[i];
    }
    std::cout << "\n";

    std::cout << "Genres:    ";
    if (genreCount == 0) std::cout << "Unknown";
    for (int i = 0; i < genreCount; i++) {
        if (i > 0) std::cout << ", ";
        std::cout << genres[i];
    }
    std::cout << "\n";

    std::cout << "Rated:     " << (contentRating.empty() ? "Unknown" : contentRating) << "\n";
    std::cout << "Country:   " << (country.empty() ? "Unknown" : country) << "\n";
    std::cout << "Language:  " << (language.empty() ? "Unknown" : language) << "\n";
    std::cout << "Votes:     "; if (numVotes > 0) std::cout << numVotes; else std::cout << "Unknown"; std::cout << "\n";
    if (!plotKeywords.empty()) std::cout << "Keywords:  " << plotKeywords << "\n";
    if (!imdbLink.empty())     std::cout << "IMDb:      " << imdbLink << "\n";
    std::cout << "----------------------------------------\n";
}
