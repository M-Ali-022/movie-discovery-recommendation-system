#ifndef POSTERLOADER_H
#define POSTERLOADER_H

#include <QHash>
#include <QObject>
#include <QPixmap>
#include <QQueue>
#include <QSet>
#include <QString>

class QNetworkAccessManager;
class QNetworkReply;

// Finds real movie posters.
//
// The dataset has no images, only IMDb links, so posters are looked up by
// IMDb ID (e.g. "tt0499549") on the OMDb web service and saved in data/posters/.
// Each poster is downloaded ONCE; after that it loads straight from disk.
//
// Three ways a poster can appear (all optional):
//   1. a file data/posters/<imdbId>.jpg (or .png) that you placed there yourself
//   2. a poster downloaded earlier
//   3. a new download, when data/omdb_key.txt holds a free OMDb API key
// With none of these, the generated gradient poster is used.
class PosterLoader : public QObject {
    Q_OBJECT
public:
    static PosterLoader& instance();

    // Call once at start-up with the project's data folder.
    void setDataDirectory(const QString& dataDirectory);

    // "tt0499549" from a link like "http://www.imdb.com/title/tt0499549/?ref_=...".
    // Returns an empty string if the link has no IMDb ID.
    static QString imdbIdFromLink(const QString& link);

    // The poster if it is already available (memory or disk), otherwise a null pixmap.
    // A null result also starts a background download when that is possible.
    QPixmap posterFor(const QString& imdbId);

    bool downloadsEnabled() const;       // true when an API key was found
    QString statusText() const;          // short description for the status bar

signals:
    void posterReady(const QString& imdbId);
    void statusChanged();                // the status text changed (e.g. an error from the service)

private:
    PosterLoader();

    void enqueue(const QString& imdbId);
    void pump();
    void startLookup(const QString& imdbId);
    void onLookupFinished(const QString& imdbId, QNetworkReply* reply);
    void startImageDownload(const QString& imdbId, const QString& imageUrl);
    void onImageFinished(const QString& imdbId, QNetworkReply* reply);
    void finishOne();
    void markMissing(const QString& imdbId);

    QString posterFolder() const;
    QString filePathFor(const QString& imdbId) const;
    QString missingMarkerPath(const QString& imdbId) const;
    QPixmap loadFromDisk(const QString& imdbId);

    QNetworkAccessManager* network;
    QString dataDir;
    QString apiKey;
    QString keyFilePath;
    bool keyFileFound = false;
    QString apiBaseUrl;

    QHash<QString, QPixmap> memory;      // posters already loaded
    QSet<QString> unavailable;           // no poster exists / lookup failed this session
    QSet<QString> pending;               // queued or in flight
    QQueue<QString> waiting;             // queued, not started yet
    int active;                          // downloads in flight right now
    QString lastError;                   // last error message from the service
    bool quotaReached;                   // the service said "limit reached": stop asking
};

#endif
