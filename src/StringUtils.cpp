#include "StringUtils.h"
#include <cstdlib>

static bool isPlainSpace(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

std::string trim(const std::string& text) {
    size_t start = 0;
    size_t end = text.size();

    // leading whitespace
    while (start < end && isPlainSpace(text[start])) start++;

    // trailing whitespace; loop because several kinds can be stacked
    bool removedSomething = true;
    while (end > start && removedSomething) {
        removedSomething = false;
        unsigned char last = (unsigned char)text[end - 1];
        unsigned char beforeLast = (end - start >= 2) ? (unsigned char)text[end - 2] : 0;

        if (isPlainSpace((char)last)) {
            end -= 1; removedSomething = true;
        } else if (beforeLast == 0xC2 && last == 0xA0) {
            end -= 2; removedSomething = true;   // UTF-8 non-breaking space
        } else if (beforeLast == 0xC3 && last == 0x82) {
            end -= 2; removedSomething = true;   // "Â" left behind by a wrong decoding
        } else if (last == 0xA0) {
            end -= 1; removedSomething = true;   // non-breaking space in Latin-1 files
        }
    }
    return text.substr(start, end - start);
}

std::string toLowerCopy(const std::string& text) {
    std::string result = text;
    for (size_t i = 0; i < result.size(); i++) {
        char c = result[i];
        if (c >= 'A' && c <= 'Z') result[i] = (char)(c - 'A' + 'a');
    }
    return result;
}

bool equalsIgnoreCase(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;     // quick exit, no copying needed
    for (size_t i = 0; i < a.size(); i++) {
        char x = a[i], y = b[i];
        if (x >= 'A' && x <= 'Z') x = (char)(x - 'A' + 'a');
        if (y >= 'A' && y <= 'Z') y = (char)(y - 'A' + 'a');
        if (x != y) return false;
    }
    return true;
}

// Walk the line one character at a time and remember whether we are inside quotes.
// A comma only separates fields when we are NOT inside quotes.
int splitCSVLine(const std::string& line, std::string fields[], int maxFields) {
    int count = 0;
    std::string current;
    bool insideQuotes = false;

    for (size_t i = 0; i < line.size(); i++) {
        char c = line[i];

        if (insideQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current += '"';          // "" inside quotes means one real quote
                    i++;
                } else {
                    insideQuotes = false;    // closing quote
                }
            } else {
                current += c;
            }
        } else {
            if (c == '"') {
                insideQuotes = true;         // opening quote
            } else if (c == ',') {
                if (count < maxFields) fields[count] = current;
                count++;
                current.clear();
            } else {
                current += c;
            }
        }
    }
    // the last field has no comma after it
    if (count < maxFields) fields[count] = current;
    count++;
    return count;
}

int splitString(const std::string& text, char delimiter, std::string parts[], int maxParts) {
    int count = 0;
    std::string current;
    for (size_t i = 0; i <= text.size(); i++) {
        if (i == text.size() || text[i] == delimiter) {
            std::string piece = trim(current);
            if (!piece.empty() && count < maxParts) {
                parts[count++] = piece;
            }
            current.clear();
        } else {
            current += text[i];
        }
    }
    return count;
}

double toDoubleSafe(const std::string& text) {
    std::string t = trim(text);
    if (t.empty()) return 0.0;
    char* endPtr = nullptr;
    double value = std::strtod(t.c_str(), &endPtr);
    if (*endPtr != '\0') return 0.0;     // leftover characters => not a clean number
    return value;
}

int toIntSafe(const std::string& text) {
    return (int)toDoubleSafe(text);
}
