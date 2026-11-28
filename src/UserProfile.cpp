#include "UserProfile.h"
#include "StringUtils.h"

#include <cctype>
#include <fstream>
#include <filesystem>
#include <system_error>

namespace fs = std::filesystem;

UserProfile::UserProfile() : loaded(false) {}

std::string UserProfile::profilePath(const std::string& name,
                                     const std::string& directory) {
    // isValidUsername() is checked by all public functions before this is used.
    return (fs::path(directory) / (toLowerCopy(name) + ".profile")).string();
}

void UserProfile::clearLists() {
    watchlist.clear();
    favourites.clear();
    recentlyViewed.clear();
}

bool UserProfile::isValidUsername(const std::string& name) {
    if (name.empty() || name.size() > 24) return false;

    for (unsigned char ch : name) {
        if (!std::isalnum(ch) && ch != '_' && ch != '-') return false;
    }
    return true;
}

bool UserProfile::profileExists(const std::string& name,
                                const std::string& directory) {
    if (!isValidUsername(name)) return false;
    std::error_code error;
    return fs::is_regular_file(profilePath(name, directory), error) && !error;
}

bool UserProfile::createProfile(const std::string& name,
                                const std::string& directory) {
    if (!isValidUsername(name) || profileExists(name, directory)) return false;

    clearLists();
    username = name;
    storageDirectory = directory;
    loaded = true;

    if (!saveProfile()) {
        loaded = false;
        username.clear();
        return false;
    }
    return true;
}

bool UserProfile::loadProfile(const std::string& name, const MovieStore& store,
                              const std::string& directory) {
    if (!isValidUsername(name) || !profileExists(name, directory)) return false;

    clearLists();
    loaded = false;

    std::ifstream input(profilePath(name, directory));
    if (!input.is_open()) return false;

    std::string token;
    std::string savedUsername;

    if (!(input >> token) || token != "MOVIE_PROFILE_V1") return false;
    if (!(input >> token >> savedUsername) || token != "username") return false;
    if (!equalsIgnoreCase(savedUsername, name)) return false;

    int watchCount = 0;
    int favouriteCount = 0;
    int recentCount = 0;

    if (!(input >> token >> watchCount) || token != "watchlist" ||
        watchCount < 0 || watchCount > store.size()) return false;

    int* watchIds = (watchCount > 0) ? new int[watchCount] : nullptr;
    for (int i = 0; i < watchCount; i++) {
        if (!(input >> watchIds[i])) {
            delete[] watchIds;
            return false;
        }
    }

    if (!(input >> token >> favouriteCount) || token != "favourites" ||
        favouriteCount < 0 || favouriteCount > store.size()) {
        delete[] watchIds;
        return false;
    }

    int* favouriteIds = (favouriteCount > 0) ? new int[favouriteCount] : nullptr;
    for (int i = 0; i < favouriteCount; i++) {
        if (!(input >> favouriteIds[i])) {
            delete[] watchIds;
            delete[] favouriteIds;
            return false;
        }
    }

    if (!(input >> token >> recentCount) || token != "recent" ||
        recentCount < 0 || recentCount > MAX_RECENT) {
        delete[] watchIds;
        delete[] favouriteIds;
        return false;
    }

    int* recentIds = (recentCount > 0) ? new int[recentCount] : nullptr;
    for (int i = 0; i < recentCount; i++) {
        if (!(input >> recentIds[i])) {
            delete[] watchIds;
            delete[] favouriteIds;
            delete[] recentIds;
            return false;
        }
    }

    // Build the member lists only after the complete file has been read.
    for (int i = 0; i < watchCount; i++) {
        if (store.get(watchIds[i]) != nullptr) watchlist.addUnique(watchIds[i]);
    }
    for (int i = 0; i < favouriteCount; i++) {
        if (store.get(favouriteIds[i]) != nullptr) favourites.addUnique(favouriteIds[i]);
    }

    // The file stores history from newest (stack top) to oldest. Push in reverse
    // so the same order is restored in the Stack.
    for (int i = recentCount - 1; i >= 0; i--) {
        if (store.get(recentIds[i]) != nullptr) recentlyViewed.push(recentIds[i]);
    }

    delete[] watchIds;
    delete[] favouriteIds;
    delete[] recentIds;

    username = savedUsername;
    storageDirectory = directory;
    loaded = true;
    return true;
}

bool UserProfile::saveProfile() const {
    if (!loaded || !isValidUsername(username)) return false;

    std::error_code error;
    fs::create_directories(storageDirectory, error);
    if (error) return false;

    std::ofstream output(profilePath(username, storageDirectory), std::ios::trunc);
    if (!output.is_open()) return false;

    output << "MOVIE_PROFILE_V1\n";
    output << "username " << username << "\n";

    output << "watchlist " << watchlist.size() << "\n";
    for (const ListNode* node = watchlist.getHead(); node != nullptr; node = node->next) {
        output << node->data << "\n";
    }

    output << "favourites " << favourites.size() << "\n";
    for (const ListNode* node = favourites.getHead(); node != nullptr; node = node->next) {
        output << node->data << "\n";
    }

    output << "recent " << recentlyViewed.size() << "\n";
    for (const StackNode* node = recentlyViewed.getTop(); node != nullptr; node = node->next) {
        output << node->data << "\n";
    }

    return output.good();
}

void UserProfile::closeProfile() {
    clearLists();
    username.clear();
    loaded = false;
}

bool UserProfile::isLoaded() const { return loaded; }
const std::string& UserProfile::getUsername() const { return username; }

bool UserProfile::addToWatchlist(int movieId, const MovieStore& store) {
    if (!loaded || store.get(movieId) == nullptr) return false;
    return watchlist.addUnique(movieId);
}

bool UserProfile::removeFromWatchlist(int movieId) {
    return loaded && watchlist.remove(movieId);
}

bool UserProfile::isInWatchlist(int movieId) const {
    return loaded && watchlist.contains(movieId);
}

const LinkedList& UserProfile::getWatchlist() const { return watchlist; }

bool UserProfile::addToFavourites(int movieId, const MovieStore& store) {
    if (!loaded || store.get(movieId) == nullptr) return false;
    return favourites.addUnique(movieId);
}

bool UserProfile::removeFromFavourites(int movieId) {
    return loaded && favourites.remove(movieId);
}

bool UserProfile::isFavourite(int movieId) const {
    return loaded && favourites.contains(movieId);
}

const LinkedList& UserProfile::getFavourites() const { return favourites; }

bool UserProfile::recordViewed(int movieId, const MovieStore& store) {
    if (!loaded || store.get(movieId) == nullptr) return false;

    const int oldCount = recentlyViewed.size();
    int* oldValues = (oldCount > 0) ? new int[oldCount] : nullptr;
    int value = -1;
    int index = 0;
    while (recentlyViewed.pop(value)) oldValues[index++] = value;

    // Retain at most the nine most recent old entries, then add this view.
    int keep = oldCount;
    if (keep > MAX_RECENT - 1) keep = MAX_RECENT - 1;
    for (int i = keep - 1; i >= 0; i--) recentlyViewed.push(oldValues[i]);
    recentlyViewed.push(movieId);

    delete[] oldValues;
    return true;
}

const Stack& UserProfile::getRecentlyViewed() const { return recentlyViewed; }

bool UserProfile::removeMovieReferences(int movieId) {
    if (!loaded) return false;

    bool changed = watchlist.remove(movieId);
    if (favourites.remove(movieId)) changed = true;

    const int oldCount = recentlyViewed.size();
    if (oldCount > 0) {
        int* oldValues = new int[oldCount];
        int value = -1;
        int index = 0;
        while (recentlyViewed.pop(value)) {
            if (value == movieId) changed = true;
            else oldValues[index++] = value;
        }
        for (int i = index - 1; i >= 0; i--) recentlyViewed.push(oldValues[i]);
        delete[] oldValues;
    }

    return changed;
}
