#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include "MovieRecommendationSystem.h"

class QLabel;
class QStackedWidget;
class QTabWidget;
class LoginPage;
class HomePage;
class BrowsePage;
class ListPage;
class ConnectionPage;
class ActorPage;
class CataloguePage;
class BenchmarkPage;

// The application window. Two pages: the profile chooser, and the main
// application with tabs.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(MovieRecommendationSystem& system, QWidget* parent = nullptr);

protected:
    void closeEvent(QCloseEvent* event) override;

private slots:
    void onProfileChosen();
    void onSwitchProfile();
    void onSaveClicked();
    void openMovie(int movieId);
    void onSimilarRequested(int movieId);
    void onCatalogueChanged();
    void onTabChanged();

private:
    void refreshPersonalPages();     // watchlist, favourites, recently viewed

    MovieRecommendationSystem& sys;
    QStackedWidget* pages;
    LoginPage* loginPage;
    QWidget* appPage;
    QLabel* userPill;
    QTabWidget* tabs;
    HomePage* homePage;
    BrowsePage* browsePage;
    ListPage* watchlistPage;
    ListPage* favouritesPage;
    ListPage* recentPage;
    ConnectionPage* connectionPage;
    ActorPage* actorPage;
    CataloguePage* cataloguePage;
    BenchmarkPage* benchmarkPage;
};

#endif
