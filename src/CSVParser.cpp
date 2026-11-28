#include "CSVParser.h"
#include "StringUtils.h"
#include <fstream>
#include <iostream>

static const int MAX_CSV_FIELDS = 64;   // the real file has 28 columns

// Position of each column we care about (-1 = column not found in this file).
// We look columns up by NAME in the header row, so the parser still works if the
// file's columns are in a different order.
struct ColumnMap {
    int title, director, actor1, actor2, actor3, genres;
    int year, rating, duration, contentRating, country, language;
    int votes, keywords, link;
};

static int findColumn(const std::string headers[], int headerCount, const std::string& name) {
    for (int i = 0; i < headerCount; i++) {
        if (equalsIgnoreCase(headers[i], name)) return i;
    }
    return -1;
}

static ColumnMap buildColumnMap(const std::string headers[], int n) {
    ColumnMap m;
    m.title         = findColumn(headers, n, "movie_title");
    m.director      = findColumn(headers, n, "director_name");
    m.actor1        = findColumn(headers, n, "actor_1_name");
    m.actor2        = findColumn(headers, n, "actor_2_name");
    m.actor3        = findColumn(headers, n, "actor_3_name");
    m.genres        = findColumn(headers, n, "genres");
    m.year          = findColumn(headers, n, "title_year");
    m.rating        = findColumn(headers, n, "imdb_score");
    m.duration      = findColumn(headers, n, "duration");
    m.contentRating = findColumn(headers, n, "content_rating");
    m.country       = findColumn(headers, n, "country");
    m.language      = findColumn(headers, n, "language");
    m.votes         = findColumn(headers, n, "num_voted_users");
    m.keywords      = findColumn(headers, n, "plot_keywords");
    m.link          = findColumn(headers, n, "movie_imdb_link");
    return m;
}

// Returns the trimmed text of one column, or "" if the column does not exist.
static std::string getField(const std::string fields[], int fieldCount, int column) {
    if (column < 0 || column >= fieldCount) return "";
    return trim(fields[column]);
}

LoadStats::LoadStats()
    : rowsRead(0), moviesLoaded(0), duplicatesSkipped(0), invalidRowsSkipped(0),
      missingYear(0), missingRating(0), missingDirector(0) {}

void LoadStats::print() const {
    std::cout << "---------- Load summary ----------\n";
    std::cout << "Rows read:            " << rowsRead << "\n";
    std::cout << "Movies loaded:        " << moviesLoaded << "\n";
    std::cout << "Duplicates skipped:   " << duplicatesSkipped << "\n";
    std::cout << "Invalid rows skipped: " << invalidRowsSkipped << "\n";
    std::cout << "Movies missing year:     " << missingYear << "\n";
    std::cout << "Movies missing rating:   " << missingRating << "\n";
    std::cout << "Movies missing director: " << missingDirector << "\n";
    std::cout << "----------------------------------\n";
}

bool CSVParser::loadMovies(const std::string& filename, MovieStore& store, LoadStats& stats) {
    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        std::cout << "Error: could not open '" << filename << "'.\n";
        return false;
    }

    // ----- 1. header row -----
    std::string line;
    if (!std::getline(file, line)) {
        std::cout << "Error: '" << filename << "' is empty.\n";
        return false;
    }
    // Some editors put an invisible 3-byte marker (BOM) at the very start of the file.
    if (line.size() >= 3 && (unsigned char)line[0] == 0xEF &&
        (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF) {
        line = line.substr(3);
    }

    std::string headers[MAX_CSV_FIELDS];
    int headerCount = splitCSVLine(line, headers, MAX_CSV_FIELDS);
    if (headerCount > MAX_CSV_FIELDS) {
        std::cout << "Error: header row has too many columns.\n";
        return false;
    }
    for (int i = 0; i < headerCount; i++) headers[i] = trim(headers[i]);

    ColumnMap cols = buildColumnMap(headers, headerCount);
    if (cols.title < 0) {
        std::cout << "Error: no 'movie_title' column found. Is this the IMDb 5000 file?\n";
        return false;
    }

    // ----- 2. data rows -----
    std::string fields[MAX_CSV_FIELDS];

    while (std::getline(file, line)) {
        if (trim(line).empty()) continue;          // ignore blank lines
        stats.rowsRead++;

        int fieldCount = splitCSVLine(line, fields, MAX_CSV_FIELDS);
        if (fieldCount != headerCount) {           // damaged row
            stats.invalidRowsSkipped++;
            continue;
        }

        // Build the movie on the stack first; only copy it into the store if it is accepted.
        Movie movie;
        movie.title = getField(fields, fieldCount, cols.title);
        if (movie.title.empty()) {                 // cannot identify a movie without a title
            stats.invalidRowsSkipped++;
            continue;
        }

        movie.director      = getField(fields, fieldCount, cols.director);
        movie.contentRating = getField(fields, fieldCount, cols.contentRating);
        movie.country       = getField(fields, fieldCount, cols.country);
        movie.language      = getField(fields, fieldCount, cols.language);
        movie.plotKeywords  = getField(fields, fieldCount, cols.keywords);
        movie.imdbLink      = getField(fields, fieldCount, cols.link);

        // numbers: a bad or out-of-range value becomes 0 ("missing")
        int year = toIntSafe(getField(fields, fieldCount, cols.year));
        if (year >= 1888 && year <= 2100) movie.year = year;

        double rating = toDoubleSafe(getField(fields, fieldCount, cols.rating));
        if (rating > 0.0 && rating <= 10.0) movie.rating = rating;

        int duration = toIntSafe(getField(fields, fieldCount, cols.duration));
        if (duration > 0 && duration < 1000) movie.duration = duration;

        int votes = toIntSafe(getField(fields, fieldCount, cols.votes));
        if (votes > 0) movie.numVotes = votes;

        // actors (addActor ignores empty names and duplicates)
        movie.addActor(getField(fields, fieldCount, cols.actor1));
        movie.addActor(getField(fields, fieldCount, cols.actor2));
        movie.addActor(getField(fields, fieldCount, cols.actor3));

        // genres arrive as "Action|Adventure|Sci-Fi"
        std::string genreParts[MAX_GENRES + 4];
        int genreCount = splitString(getField(fields, fieldCount, cols.genres), '|',
                                     genreParts, MAX_GENRES + 4);
        for (int i = 0; i < genreCount; i++) movie.addGenre(genreParts[i]);

        // duplicate = same title (any case) AND same year
        if (store.findByTitleAndYear(movie.title, movie.year) != -1) {
            stats.duplicatesSkipped++;
            continue;
        }

        if (movie.year == 0)           stats.missingYear++;
        if (movie.rating == 0.0)       stats.missingRating++;
        if (movie.director.empty())    stats.missingDirector++;

        store.add(new Movie(movie));   // the store now owns this copy
        stats.moviesLoaded++;
    }

    file.close();
    return true;
}
