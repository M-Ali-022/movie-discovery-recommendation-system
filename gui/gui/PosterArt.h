#ifndef POSTERART_H
#define POSTERART_H

#include <QFrame>
#include <QPixmap>
#include <QString>
#include <QWidget>

// Size of every poster in the grid.
const int POSTER_WIDTH = 190;
const int POSTER_HEIGHT = 285;

// The IMDb dataset has no poster images, so each movie gets a generated
// "poster": a gradient whose colour depends on the genre, with the title on it.
class PosterArt : public QWidget {
public:
    // imdbId (optional): when given, the real poster is used as soon as it is available.
    PosterArt(const QString& title, const QString& genre, double rating,
              int width, int height, QWidget* parent = nullptr,
              const QString& imdbId = QString());

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void useRealPoster(const QPixmap& poster);

    QString title;
    QString genre;
    QString imdbId;
    QPixmap realPoster;      // the downloaded poster, already scaled to the card size
    double rating;
    int hue;          // 0-359, chosen from the genre
    int brightness;   // small per-title variation so same-genre posters differ
};

// A clickable card: poster on top, title and details underneath.
class PosterCard : public QFrame {
    Q_OBJECT
public:
    PosterCard(int movieId, const QString& title, const QString& genre,
               double rating, const QString& subtitle, const QString& extraLine,
               QWidget* parent = nullptr, const QString& imdbId = QString());

signals:
    void clicked(int movieId);

protected:
    void mousePressEvent(QMouseEvent* event) override;

private:
    int id;
};

#endif
