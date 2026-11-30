#include "MainWindow.h"
#include "ActorPage.h"
#include "BenchmarkPage.h"
#include "BrowsePage.h"
#include "CataloguePage.h"
#include "ConnectionPage.h"
#include "GuiHelpers.h"
#include "HomePage.h"
#include "ListPage.h"
#include "LoginPage.h"
#include "MovieDetailsDialog.h"
#include "PosterLoader.h"

#include <QCloseEvent>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTabWidget>
#include <QVBoxLayout>

MainWindow::MainWindow(MovieRecommendationSystem& system, QWidget* parent)
    : QMainWindow(parent), sys(system) {
    setWindowTitle(QStringLiteral("Movie Discovery & Recommendation System"));
    resize(1180, 800);
    setMinimumSize(760, 560);

    pages = new QStackedWidget(this);
    setCentralWidget(pages);

    // ----- page 0: choose a profile -----
    loginPage = new LoginPage(sys, pages);
    pages->addWidget(loginPage);

    // ----- page 1: the application -----
    appPage = new QWidget(pages);
    QVBoxLayout* appLayout = new QVBoxLayout(appPage);
    appLayout->setContentsMargins(0, 0, 0, 0);
    appLayout->setSpacing(0);

    QWidget* header = new QWidget(appPage);
    QHBoxLayout* headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(24, 14, 24, 6);
    headerLayout->setSpacing(10);

    QLabel* brand = new QLabel(QStringLiteral("MOVIE DISCOVERY"), header);
    brand->setObjectName("brand");
    QFont brandFont = brand->font();
    brandFont.setLetterSpacing(QFont::AbsoluteSpacing, 3);
    brand->setFont(brandFont);
    headerLayout->addWidget(brand);
    headerLayout->addStretch();

    userPill = new QLabel(header);
    userPill->setObjectName("pill");
    headerLayout->addWidget(userPill);

    QPushButton* saveButton = new QPushButton(QStringLiteral("Save"), header);
    QPushButton* switchButton = new QPushButton(QStringLiteral("Switch profile"), header);
    saveButton->setCursor(Qt::PointingHandCursor);
    switchButton->setCursor(Qt::PointingHandCursor);
    headerLayout->addWidget(saveButton);
    headerLayout->addWidget(switchButton);
    appLayout->addWidget(header);

    tabs = new QTabWidget(appPage);
    tabs->setDocumentMode(true);
    homePage = new HomePage(sys, tabs);
    browsePage = new BrowsePage(sys, tabs);
    watchlistPage = new ListPage(sys, ListPage::Watchlist, tabs);
    favouritesPage = new ListPage(sys, ListPage::Favourites, tabs);
    recentPage = new ListPage(sys, ListPage::RecentlyViewed, tabs);
    connectionPage = new ConnectionPage(sys, tabs);
    actorPage = new ActorPage(sys, tabs);
    cataloguePage = new CataloguePage(sys, tabs);
    benchmarkPage = new BenchmarkPage(sys, tabs);
    tabs->addTab(homePage, QStringLiteral("Home"));
    tabs->addTab(browsePage, QStringLiteral("Browse"));
    tabs->addTab(watchlistPage, QStringLiteral("Watchlist"));
    tabs->addTab(favouritesPage, QStringLiteral("Favourites"));
    tabs->addTab(recentPage, QStringLiteral("Recently Viewed"));
    tabs->addTab(connectionPage, QStringLiteral("Connections"));
    tabs->addTab(actorPage, QStringLiteral("Actors"));
    tabs->addTab(cataloguePage, QStringLiteral("Catalogue"));
    tabs->addTab(benchmarkPage, QStringLiteral("Benchmark"));
    appLayout->addWidget(tabs, 1);

    pages->addWidget(appPage);
    pages->setCurrentWidget(loginPage);

    connect(loginPage, &LoginPage::profileChosen, this, &MainWindow::onProfileChosen);
    connect(switchButton, &QPushButton::clicked, this, &MainWindow::onSwitchProfile);
    connect(saveButton, &QPushButton::clicked, this, &MainWindow::onSaveClicked);
    connect(homePage, &HomePage::movieClicked, this, &MainWindow::openMovie);
    connect(browsePage, &BrowsePage::movieClicked, this, &MainWindow::openMovie);
    connect(watchlistPage, &ListPage::movieClicked, this, &MainWindow::openMovie);
    connect(favouritesPage, &ListPage::movieClicked, this, &MainWindow::openMovie);
    connect(recentPage, &ListPage::movieClicked, this, &MainWindow::openMovie);
    connect(connectionPage, &ConnectionPage::movieClicked, this, &MainWindow::openMovie);
    connect(actorPage, &ActorPage::movieClicked, this, &MainWindow::openMovie);
    connect(cataloguePage, &CataloguePage::catalogueChanged, this, &MainWindow::onCatalogueChanged);
    connect(tabs, &QTabWidget::currentChanged, this, &MainWindow::onTabChanged);

    // Small permanent note in the status bar: where posters come from.
    QLabel* posterNote = new QLabel(PosterLoader::instance().statusText(), this);
    posterNote->setObjectName("muted");
    statusBar()->addPermanentWidget(posterNote);
    connect(&PosterLoader::instance(), &PosterLoader::statusChanged, posterNote, [posterNote]() {
        posterNote->setText(PosterLoader::instance().statusText());
    });
}

// The three personal tabs always show the signed-in user's CURRENT lists.
void MainWindow::refreshPersonalPages() {
    watchlistPage->refresh();
    favouritesPage->refresh();
    recentPage->refresh();
}

void MainWindow::onTabChanged() {
    refreshPersonalPages();
    cataloguePage->updateSaveState();
}

// A movie was added, edited or deleted: every screen that shows movies must update.
void MainWindow::onCatalogueChanged() {
    homePage->reloadMovieList();
    homePage->resetResults();
    browsePage->reloadGenres();
    browsePage->reloadSuggestions();
    browsePage->showEverything();
    connectionPage->reloadMovieList();
    connectionPage->clearResult();
    actorPage->reloadActors();
    actorPage->clearResult();
    refreshPersonalPages();
}

void MainWindow::onProfileChosen() {
    userPill->setText(QStringLiteral("\u25CF ") + qs(sys.getCurrentUsername()));
    homePage->resetResults();
    connectionPage->clearResult();
    refreshPersonalPages();
    cataloguePage->updateSaveState();
    tabs->setCurrentWidget(homePage);
    pages->setCurrentWidget(appPage);
    statusBar()->showMessage(qs(sys.getLastMessage()), 4000);
}

void MainWindow::onSwitchProfile() {
    sys.saveAll();
    sys.signOut();
    loginPage->refresh();
    pages->setCurrentWidget(loginPage);
}

void MainWindow::onSaveClicked() {
    sys.saveAll();
    cataloguePage->updateSaveState();
    statusBar()->showMessage(qs(sys.getLastMessage()), 4000);
}

void MainWindow::openMovie(int movieId) {
    MovieDetailsDialog dialog(sys, movieId, this);
    connect(&dialog, &MovieDetailsDialog::similarRequested, this, &MainWindow::onSimilarRequested);
    dialog.exec();
    refreshPersonalPages();     // the movie may have been added/removed, and is now in "recently viewed"
}

void MainWindow::onSimilarRequested(int movieId) {
    tabs->setCurrentWidget(homePage);
    homePage->recommendFor(movieId);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    sys.saveAll();      // watchlist, favourites, history and any catalogue edits
    event->accept();
}
