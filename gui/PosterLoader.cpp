#include "PosterLoader.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QTextStream>
#include <QUrl>
#include <QUrlQuery>

static const int MAX_AT_ONCE = 4;        // downloads in flight at the same time

PosterLoader& PosterLoader::instance() {
    static PosterLoader loader;
    return loader;
}

PosterLoader::PosterLoader()
    : network(new QNetworkAccessManager(this)),
      apiBaseUrl(QStringLiteral("https://www.omdbapi.com/")),
      active(0), quotaReached(false) {
    // Testing hook: lets a local stand-in server replace the real service.
    QByteArray override = qgetenv("OMDB_BASE_URL");
    if (!override.isEmpty()) apiBaseUrl = QString::fromUtf8(override);
}

QString PosterLoader::imdbIdFromLink(const QString& link) {
    static const QRegularExpression pattern(QStringLiteral("tt\\d{6,10}"));
    QRegularExpressionMatch match = pattern.match(link);
    return match.hasMatch() ? match.captured(0) : QString();
}

// Accepts a plain key, or a whole pasted link like "http://www.omdbapi.com/?i=tt1&apikey=abcd1234".
static QString cleanKey(QString text) {
    text = text.trimmed();
    int at = text.indexOf(QStringLiteral("apikey="), 0, Qt::CaseInsensitive);
    if (at >= 0) text = text.mid(at + 7);
    int end = text.indexOf(QRegularExpression(QStringLiteral("[&\\s\"'~]")));
    if (end >= 0) text = text.left(end);
    return text.trimmed();
}

void PosterLoader::setDataDirectory(const QString& dataDirectory) {
    dataDir = dataDirectory;
    QDir().mkpath(posterFolder());

    // The key comes from the OMDB_API_KEY variable, or from data/omdb_key.txt
    // (first non-empty line; Notepad's invisible start marker and UTF-16 are handled).
    apiKey = cleanKey(QString::fromUtf8(qgetenv("OMDB_API_KEY")));
    keyFilePath = dataDir + QStringLiteral("/omdb_key.txt");
    keyFileFound = QFile::exists(keyFilePath);
    if (apiKey.isEmpty() && keyFileFound) {
        QFile keyFile(keyFilePath);
        if (keyFile.open(QIODevice::ReadOnly)) {
            QTextStream in(&keyFile);
            in.setAutoDetectUnicode(true);
            QString all = in.readAll();
            all.remove(QChar(0xFEFF));
            const QStringList lines = all.split(QLatin1Char('\n'));
            for (int i = 0; i < lines.size() && apiKey.isEmpty(); i++) apiKey = cleanKey(lines[i]);
        }
    }
}

bool PosterLoader::downloadsEnabled() const { return !apiKey.isEmpty(); }

QString PosterLoader::statusText() const {
    if (apiKey.isEmpty()) {
        if (keyFileFound) return QStringLiteral("Posters: generated art - the key file is empty: ") + keyFilePath;
        return QStringLiteral("Posters: generated art - key file not found, expected at ") + keyFilePath;
    }
    if (!lastError.isEmpty()) return QStringLiteral("Posters: ") + lastError + QStringLiteral(" (using saved/generated posters)");
    return QStringLiteral("Posters: downloading and saving to data/posters");
}

QString PosterLoader::posterFolder() const { return dataDir + QStringLiteral("/posters"); }
QString PosterLoader::filePathFor(const QString& imdbId) const { return posterFolder() + QLatin1Char('/') + imdbId + QStringLiteral(".jpg"); }
QString PosterLoader::missingMarkerPath(const QString& imdbId) const { return posterFolder() + QLatin1Char('/') + imdbId + QStringLiteral(".none"); }

QPixmap PosterLoader::loadFromDisk(const QString& imdbId) {
    const QString candidates[2] = { filePathFor(imdbId),
                                    posterFolder() + QLatin1Char('/') + imdbId + QStringLiteral(".png") };
    for (int i = 0; i < 2; i++) {
        if (!QFile::exists(candidates[i])) continue;
        QPixmap pixmap(candidates[i]);
        if (!pixmap.isNull()) return pixmap;
    }
    return QPixmap();
}

QPixmap PosterLoader::posterFor(const QString& imdbId) {
    if (imdbId.isEmpty() || dataDir.isEmpty()) return QPixmap();

    QHash<QString, QPixmap>::const_iterator found = memory.constFind(imdbId);
    if (found != memory.constEnd()) return found.value();

    QPixmap fromDisk = loadFromDisk(imdbId);
    if (!fromDisk.isNull()) {
        memory.insert(imdbId, fromDisk);
        return fromDisk;
    }
    enqueue(imdbId);
    return QPixmap();
}

// ---------------------------------------------------------------------------
// Download queue
// ---------------------------------------------------------------------------
void PosterLoader::enqueue(const QString& imdbId) {
    if (apiKey.isEmpty() || quotaReached) return;
    if (pending.contains(imdbId) || unavailable.contains(imdbId)) return;
    if (QFile::exists(missingMarkerPath(imdbId))) {      // asked before: this movie has no poster
        unavailable.insert(imdbId);
        return;
    }
    pending.insert(imdbId);
    waiting.enqueue(imdbId);
    pump();
}

void PosterLoader::pump() {
    while (active < MAX_AT_ONCE && !waiting.isEmpty() && !quotaReached) {
        QString imdbId = waiting.dequeue();
        active++;
        startLookup(imdbId);
    }
}

void PosterLoader::finishOne() {
    active--;
    pump();
}

void PosterLoader::markMissing(const QString& imdbId) {
    unavailable.insert(imdbId);
    QFile marker(missingMarkerPath(imdbId));
    if (marker.open(QIODevice::WriteOnly)) marker.close();
}

// Step 1: ask the service for this movie's poster address.
void PosterLoader::startLookup(const QString& imdbId) {
    QUrl url(apiBaseUrl);
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("i"), imdbId);
    query.addQueryItem(QStringLiteral("apikey"), apiKey);
    url.setQuery(query);

    QNetworkRequest request(url);
    request.setTransferTimeout(15000);
    QNetworkReply* reply = network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, imdbId, reply]() { onLookupFinished(imdbId, reply); });
}

void PosterLoader::onLookupFinished(const QString& imdbId, QNetworkReply* reply) {
    reply->deleteLater();
    QJsonObject answer = QJsonDocument::fromJson(reply->readAll()).object();

    if (answer.isEmpty()) {                    // network problem: try again on a later run
        pending.remove(imdbId);
        unavailable.insert(imdbId);
        finishOne();
        return;
    }
    if (answer.value(QStringLiteral("Response")).toString() != QLatin1String("True")) {
        QString error = answer.value(QStringLiteral("Error")).toString();
        pending.remove(imdbId);
        if (error.contains(QStringLiteral("limit"), Qt::CaseInsensitive) ||
            error.contains(QStringLiteral("invalid API key"), Qt::CaseInsensitive)) {
            lastError = error;
            emit statusChanged();
            quotaReached = true;               // stop asking; do not mark the movie as poster-less
            waiting.clear();
            pending.clear();
        } else {
            markMissing(imdbId);               // e.g. "Incorrect IMDb ID."
        }
        finishOne();
        return;
    }

    QString posterUrl = answer.value(QStringLiteral("Poster")).toString();
    if (!posterUrl.startsWith(QStringLiteral("http"))) {      // "N/A": no poster for this movie
        pending.remove(imdbId);
        markMissing(imdbId);
        finishOne();
        return;
    }
    startImageDownload(imdbId, posterUrl);
}

// Step 2: download the picture itself.
void PosterLoader::startImageDownload(const QString& imdbId, const QString& imageUrl) {
    QNetworkRequest request{QUrl(imageUrl)};
    request.setTransferTimeout(20000);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply* reply = network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, imdbId, reply]() { onImageFinished(imdbId, reply); });
}

void PosterLoader::onImageFinished(const QString& imdbId, QNetworkReply* reply) {
    reply->deleteLater();
    QByteArray bytes = reply->readAll();
    pending.remove(imdbId);

    QPixmap pixmap;
    if (reply->error() == QNetworkReply::NoError && pixmap.loadFromData(bytes)) {
        QFile file(filePathFor(imdbId));
        if (file.open(QIODevice::WriteOnly)) {
            file.write(bytes);
            file.close();
        }
        memory.insert(imdbId, pixmap);
        emit posterReady(imdbId);
    } else {
        unavailable.insert(imdbId);            // retried on the next run
    }
    finishOne();
}
