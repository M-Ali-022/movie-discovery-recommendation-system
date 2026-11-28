#ifndef STRINGUTILS_H
#define STRINGUTILS_H

#include <string>

// Small text helpers shared by the whole project.

// Removes spaces/tabs/newlines from both ends. Also removes the invisible
// "non-breaking space" that the IMDb file adds after every movie title.
std::string trim(const std::string& text);

std::string toLowerCopy(const std::string& text);
bool equalsIgnoreCase(const std::string& a, const std::string& b);

// Splits ONE csv line into fields. Understands "quoted, fields" and "" inside quotes.
// Returns how many fields the line really has. Only the first maxFields are stored,
// so if the return value > maxFields the line is too long (caller should reject it).
int splitCSVLine(const std::string& line, std::string fields[], int maxFields);

// Splits text such as "Action|Sci-Fi" at a delimiter. Each part is trimmed and
// empty parts are skipped. Returns the number of parts stored (at most maxParts).
int splitString(const std::string& text, char delimiter, std::string parts[], int maxParts);

// Safe number conversion: returns 0 for empty or invalid text instead of crashing.
// Accepts "2009" and also "2009.0".
int toIntSafe(const std::string& text);
double toDoubleSafe(const std::string& text);

#endif
