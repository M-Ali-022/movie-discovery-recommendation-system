#ifndef USERPROFILE_H
#define USERPROFILE_H

#include <string>
#include "LinkedList.h"
#include "Stack.h"
#include "MovieStore.h"

// Stores one local user's personal movie lists.
// MovieStore remains the owner of Movie objects; this class stores only IDs.
class UserProfile {
private:
    static constexpr int MAX_RECENT = 10;

    std::string username;
    std::string storageDirectory;
    bool loaded;

    LinkedList watchlist;
    LinkedList favourites;
    Stack recentlyViewed;

    static std::string profilePath(const std::string& username,
                                   const std::string& directory);
    void clearLists();

public:
    UserProfile();
    UserProfile(const UserProfile&) = delete;
    UserProfile& operator=(const UserProfile&) = delete;

    // Usernames are 1-24 characters: letters, digits, '_' or '-'.
    static bool isValidUsername(const std::string& name);
    static bool profileExists(const std::string& name,
                              const std::string& directory = "data/users");

    // Create a new, empty profile. Returns false for an invalid or existing name.
    bool createProfile(const std::string& name,
                       const std::string& directory = "data/users");

    // Load a previously saved profile. Invalid/deleted movie IDs are ignored.
    bool loadProfile(const std::string& name, const MovieStore& store,
                     const std::string& directory = "data/users");

    // Save to the directory used when the profile was created or loaded.
    bool saveProfile() const;

    // Signs the user out: empties the in-memory lists and marks no profile as loaded.
    // (Call saveProfile() first if the changes should be kept.)
    void closeProfile();

    bool isLoaded() const;
    const std::string& getUsername() const;

    bool addToWatchlist(int movieId, const MovieStore& store);
    bool removeFromWatchlist(int movieId);
    bool isInWatchlist(int movieId) const;
    const LinkedList& getWatchlist() const;

    bool addToFavourites(int movieId, const MovieStore& store);
    bool removeFromFavourites(int movieId);
    bool isFavourite(int movieId) const;
    const LinkedList& getFavourites() const;

    // Most recently viewed movie is at the top of the stack. Keeps the latest 10.
    bool recordViewed(int movieId, const MovieStore& store);
    const Stack& getRecentlyViewed() const;

    // Removes a movie ID from all three personal collections. Useful when an
    // administrator deletes a movie from MovieStore.
    bool removeMovieReferences(int movieId);
};

#endif
