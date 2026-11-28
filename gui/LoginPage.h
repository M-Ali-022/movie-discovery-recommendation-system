#ifndef LOGINPAGE_H
#define LOGINPAGE_H

#include <QWidget>

#include "MovieRecommendationSystem.h"

class QGridLayout;
class QLabel;
class QLineEdit;

// "Who's watching?" screen: pick an existing profile or create a new one.
class LoginPage : public QWidget {
    Q_OBJECT
public:
    explicit LoginPage(MovieRecommendationSystem& system, QWidget* parent = nullptr);
    void refresh();   // rebuilds the profile buttons from the files on disk

signals:
    void profileChosen();

private slots:
    void createProfile();

private:
    void chooseProfile(const QString& name);

    MovieRecommendationSystem& sys;
    QWidget* tilesHolder;
    QGridLayout* tilesGrid;
    QLineEdit* nameEdit;
    QLabel* messageLabel;
};

#endif
