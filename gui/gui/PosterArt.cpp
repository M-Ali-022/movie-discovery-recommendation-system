#include "PosterArt.h"
#include "GuiHelpers.h"
#include "PosterLoader.h"

#include <QLabel>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QTextOption>
#include <QVBoxLayout>

namespace {

struct GenreHue {
    const char* name;
    int hue;
};

// A fixed colour for the common genres; anything else is hashed.
const GenreHue GENRE_HUES[] = {
    {"action", 8},     {"adventure", 28},  {"animation", 188}, {"biography", 38},
    {"comedy", 45},    {"crime", 265},     {"documentary", 150}, {"drama", 215},
    {"family", 165},   {"fantasy", 282},   {"history", 30},    {"horror", 0},
    {"musical", 320},  {"mystery", 250},   {"romance", 335},   {"sci-fi", 195},
    {"sport", 120},    {"thriller", 235},  {"war", 95},        {"western", 22}
};
const int GENRE_HUE_COUNT = sizeof(GENRE_HUES) / sizeof(GENRE_HUES[0]);

int hueForGenre(const QString& genre) {
    QString lower = genre.toLower();
    for (int i = 0; i < GENRE_HUE_COUNT; i++) {
        if (lower == QLatin1String(GENRE_HUES[i].name)) return GENRE_HUES[i].hue;
    }
    return stableHash(lower) % 360;
}

}  // namespace

// ---------------------------------------------------------------------------
// PosterArt
// ---------------------------------------------------------------------------
PosterArt::PosterArt(const QString& movieTitle, const QString& movieGenre, double movieRating,
                     int width, int height, QWidget* parent, const QString& movieImdbId)
    : QWidget(parent), title(movieTitle), genre(movieGenre), imdbId(movieImdbId), rating(movieRating) {
    hue = hueForGenre(genre);
    brightness = stableHash(title) % 40;       // 0..39
    setFixedSize(width, height);

    if (!imdbId.isEmpty()) {
        PosterLoader& loader = PosterLoader::instance();
        QPixmap poster = loader.posterFor(imdbId);       // also starts a download if needed
        if (!poster.isNull()) {
            useRealPoster(poster);
        } else {
            // Not here yet: swap it in when the download finishes.
            connect(&loader, &PosterLoader::posterReady, this, [this](const QString& readyId) {
                if (readyId != imdbId || !realPoster.isNull()) return;
                useRealPoster(PosterLoader::instance().posterFor(imdbId));
            });
        }
    }
}

// Scales the poster to fill the card (cropping the edges a little) once, not on every repaint.
void PosterArt::useRealPoster(const QPixmap& poster) {
    if (poster.isNull()) return;
    QPixmap scaled = poster.scaled(size() * devicePixelRatioF(), Qt::KeepAspectRatioByExpanding,
                                   Qt::SmoothTransformation);
    int x = (scaled.width() - width() * devicePixelRatioF()) / 2;
    int y = (scaled.height() - height() * devicePixelRatioF()) / 2;
    realPoster = scaled.copy(x, y, int(width() * devicePixelRatioF()), int(height() * devicePixelRatioF()));
    realPoster.setDevicePixelRatio(devicePixelRatioF());
    update();
}

void PosterArt::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF area = rect();

    // Rounded corners: everything below is clipped to this shape.
    QPainterPath shape;
    shape.addRoundedRect(area, 12, 12);
    painter.setClipPath(shape);

    const bool hasRealPoster = !realPoster.isNull();
    if (hasRealPoster) {
        painter.drawPixmap(0, 0, realPoster);
    }

    // Background gradient (generated poster).
    if (!hasRealPoster) {
    QLinearGradient background(area.topLeft(), area.bottomRight());
    background.setColorAt(0.0, QColor::fromHsv(hue, 150, 110 + brightness));
    background.setColorAt(1.0, QColor::fromHsv((hue + 25) % 360, 190, 38));
    painter.fillRect(area, background);

    // Soft circle for decoration.
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 255, 255, 20));
    painter.drawEllipse(QPointF(area.width() * 0.82, area.height() * 0.18),
                        area.width() * 0.45, area.width() * 0.45);

    // Dark fade at the bottom so the genre text is readable.
    QLinearGradient shade(0, area.height() * 0.5, 0, area.height());
    shade.setColorAt(0.0, QColor(0, 0, 0, 0));
    shade.setColorAt(1.0, QColor(0, 0, 0, 150));
    painter.fillRect(area, shade);

    // Title: shorter titles get bigger letters.
    QFont titleFont = font();
    titleFont.setBold(true);
    int length = title.length();
    titleFont.setPixelSize(length <= 12 ? 26 : (length <= 22 ? 21 : (length <= 36 ? 17 : 14)));
    painter.setFont(titleFont);
    painter.setPen(Qt::white);
    QTextOption centered(Qt::AlignCenter);
    centered.setWrapMode(QTextOption::WordWrap);
    painter.drawText(area.adjusted(14, 34, -14, -44), title, centered);

    // Genre at the bottom.
    QFont genreFont = font();
    genreFont.setPixelSize(11);
    genreFont.setCapitalization(QFont::AllUppercase);
    genreFont.setLetterSpacing(QFont::AbsoluteSpacing, 1.5);
    painter.setFont(genreFont);
    painter.setPen(QColor(255, 255, 255, 200));
    painter.drawText(QRectF(0, area.height() - 34, area.width(), 22), Qt::AlignCenter, genre);
    }   // end of generated-poster drawing

    // Rating badge in the top-left corner.
    if (rating > 0.0) {
        const QRectF badge(10, 10, 52, 22);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, 150));
        painter.drawRoundedRect(badge, 6, 6);
        QFont badgeFont = font();
        badgeFont.setBold(true);
        badgeFont.setPixelSize(12);
        painter.setFont(badgeFont);
        painter.setPen(QColor("#ffd54f"));
        painter.drawText(badge, Qt::AlignCenter,
                         QStringLiteral("\u2605 ") + QString::number(rating, 'f', 1));
    }
}

// ---------------------------------------------------------------------------
// PosterCard
// ---------------------------------------------------------------------------
PosterCard::PosterCard(int movieId, const QString& title, const QString& genre,
                       double rating, const QString& subtitle, const QString& extraLine,
                       QWidget* parent, const QString& imdbId)
    : QFrame(parent), id(movieId) {
    setObjectName("card");
    setCursor(Qt::PointingHandCursor);
    setFixedWidth(POSTER_WIDTH);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(6);

    layout->addWidget(new PosterArt(title, genre, rating, POSTER_WIDTH, POSTER_HEIGHT, this, imdbId));

    QLabel* titleLabel = new QLabel(title, this);
    titleLabel->setObjectName("cardTitle");
    titleLabel->setWordWrap(true);
    titleLabel->setMaximumHeight(40);
    layout->addWidget(titleLabel);

    QLabel* subtitleLabel = new QLabel(subtitle, this);
    subtitleLabel->setObjectName("muted");
    layout->addWidget(subtitleLabel);

    if (!extraLine.isEmpty()) {
        QLabel* extraLabel = new QLabel(extraLine, this);
        extraLabel->setObjectName("muted");
        extraLabel->setWordWrap(true);
        layout->addWidget(extraLabel);
    }
    layout->addStretch();
}

void PosterCard::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) emit clicked(id);
    QFrame::mousePressEvent(event);
}
