// Movie Discovery & Recommendation System - Qt GUI entry point.
//
// Start-up order:
//   1. find the data/ folder (it holds movie_metadata.csv)
//   2. load the movies and build the AVL tree, hash table and graph
//   3. open the window

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QMessageBox>

#include "MainWindow.h"
#include "MovieRecommendationSystem.h"
#include "PosterLoader.h"
#include "Theme.h"

// Looks for data/ next to the program, then in each parent folder
// (the program normally sits in gui/build/, the data in the project root).
static QString findDataDirectory() {
    QDir dir(QCoreApplication::applicationDirPath());
    for (int level = 0; level < 6; level++) {
        QString candidate = dir.filePath(QStringLiteral("data"));
        if (QFile::exists(candidate + QStringLiteral("/movie_metadata.csv")) ||
            QFile::exists(candidate + QStringLiteral("/catalogue.csv"))) {
            return candidate;
        }
        if (!dir.cdUp()) break;
    }
    QString fromWorkingDirectory = QDir::currentPath() + QStringLiteral("/data");
    if (QFile::exists(fromWorkingDirectory + QStringLiteral("/movie_metadata.csv"))) {
        return fromWorkingDirectory;
    }
    return QString();
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Movie Discovery"));
    app.setStyleSheet(Theme::styleSheet());

    QString dataDirectory = findDataDirectory();
    if (dataDirectory.isEmpty()) {
        QMessageBox::critical(nullptr, QStringLiteral("Movie data not found"),
            QStringLiteral("Could not find data/movie_metadata.csv.\n\n"
                           "Keep the gui folder inside the project folder, next to the data folder."));
        return 1;
    }

    PosterLoader::instance().setDataDirectory(dataDirectory);   // real posters (optional)

    MovieRecommendationSystem system;
    if (!system.initialize(dataDirectory.toStdString())) {
        QMessageBox::critical(nullptr, QStringLiteral("Could not load movies"),
                              QString::fromStdString(system.getLastMessage()));
        return 1;
    }

    MainWindow window(system);
    window.show();
    return app.exec();
}
