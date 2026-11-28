#include "MovieStore.h"
#include "StringUtils.h"

MovieStore::MovieStore() : items(nullptr), count(0), capacity(0) {}

MovieStore::~MovieStore() {
    for (int i = 0; i < count; i++) {
        delete items[i];        // deleting nullptr is safe
    }
    delete[] items;
}

// Make a bigger array, copy the pointers over, free the old array.
// Doubling means adding n movies costs O(n) in total.
void MovieStore::grow() {
    int newCapacity = (capacity == 0) ? 64 : capacity * 2;
    Movie** bigger = new Movie*[newCapacity];
    for (int i = 0; i < count; i++) bigger[i] = items[i];
    for (int i = count; i < newCapacity; i++) bigger[i] = nullptr;
    delete[] items;
    items = bigger;
    capacity = newCapacity;
}

int MovieStore::add(Movie* movie) {
    if (count == capacity) grow();
    movie->id = count;          // ID = position in the array
    items[count] = movie;
    count++;
    return movie->id;
}

Movie* MovieStore::get(int id) const {
    if (id < 0 || id >= count) return nullptr;
    return items[id];
}

bool MovieStore::remove(int id) {
    if (id < 0 || id >= count || items[id] == nullptr) return false;
    delete items[id];
    items[id] = nullptr;
    return true;
}

int MovieStore::size() const { return count; }

int MovieStore::activeCount() const {
    int active = 0;
    for (int i = 0; i < count; i++) {
        if (items[i] != nullptr) active++;
    }
    return active;
}

int MovieStore::findByTitleAndYear(const std::string& title, int year) const {
    for (int i = 0; i < count; i++) {
        if (items[i] == nullptr) continue;
        // compare the cheap number first, the title only if the years match
        if (items[i]->year == year && equalsIgnoreCase(items[i]->title, title)) {
            return i;
        }
    }
    return -1;
}
