#ifndef GUIHELPERS_H
#define GUIHELPERS_H

#include <QByteArray>
#include <QString>
#include <QUrl>
#include <QUrlQuery>
#include <string>
#include "Movie.h"

// Small conversion helpers shared by the GUI classes.
// The backend uses std::string; Qt widgets use QString.

inline QString qs(const std::string& text) { return QString::fromStdString(text); }

// " . " style separator used between facts, e.g. "Sci-Fi . 2017 . 8.7/10"
inline QString bullet() { return QStringLiteral(" \u2022 "); }

inline QString plural(int count) { return count == 1 ? QString() : QStringLiteral("s"); }

inline QString firstGenre(const Movie& movie) {
    return movie.genreCount > 0 ? qs(movie.genres[0]) : QString();
}

// "Avatar (2009)"
inline QString titleWithYear(const Movie& movie) {
    QString text = qs(movie.title);
    if (movie.year > 0) text += QStringLiteral(" (%1)").arg(movie.year);
    return text;
}

// "Sci-Fi . 2017 . 8.7/10" (skips whatever is unknown)
inline QString subtitleFor(const Movie& movie) {
    QString text = firstGenre(movie);
    if (movie.year > 0) {
        if (!text.isEmpty()) text += bullet();
        text += QString::number(movie.year);
    }
    if (movie.rating > 0.0) {
        if (!text.isEmpty()) text += bullet();
        text += QString::number(movie.rating, 'f', 1) + QStringLiteral("/10");
    }
    return text;
}

// Same text every run (Qt's own qHash is re-seeded each run), so a profile or
// genre always gets the same colour.
inline int stableHash(const QString& text) {
    unsigned int hash = 5381;
    const QByteArray bytes = text.toUtf8();
    for (int i = 0; i < bytes.size(); i++) {
        hash = hash * 33u + (unsigned char)bytes[i];
    }
    return (int)(hash % 100000u);
}

// Netflix has no public "is this movie available?" service, so we open Netflix's own
// search page for the title. Netflix then shows the movie, or "no results".
inline QUrl netflixSearchUrl(const QString& title) {
    QUrl url(QStringLiteral("https://www.netflix.com/search"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("q"), title.trimmed());
    url.setQuery(query);
    return url;
}

#endif
