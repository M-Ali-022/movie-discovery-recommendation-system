#include "LoginPage.h"
#include "GuiHelpers.h"

#include <QColor>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

LoginPage::LoginPage(MovieRecommendationSystem& system, QWidget* parent)
    : QWidget(parent), sys(system) {
    QVBoxLayout* outer = new QVBoxLayout(this);
    outer->setContentsMargins(24, 24, 24, 24);
    outer->setSpacing(14);
    outer->addStretch(1);

    QLabel* brand = new QLabel(QStringLiteral("MOVIE DISCOVERY"), this);
    brand->setObjectName("brand");
    QFont brandFont = brand->font();
    brandFont.setLetterSpacing(QFont::AbsoluteSpacing, 4);
    brand->setFont(brandFont);
    brand->setAlignment(Qt::AlignCenter);
    outer->addWidget(brand);

    QLabel* heading = new QLabel(QStringLiteral("Who's watching?"), this);
    heading->setObjectName("heading");
    heading->setAlignment(Qt::AlignCenter);
    outer->addWidget(heading);

    QLabel* subtitle = new QLabel(QStringLiteral("Choose a profile to open your watchlist and favourites."), this);
    subtitle->setObjectName("subtitle");
    subtitle->setAlignment(Qt::AlignCenter);
    outer->addWidget(subtitle);

    tilesHolder = new QWidget(this);
    tilesHolder->setObjectName("transparent");
    tilesGrid = new QGridLayout(tilesHolder);
    tilesGrid->setHorizontalSpacing(26);
    tilesGrid->setVerticalSpacing(18);
    tilesGrid->setAlignment(Qt::AlignCenter);
    outer->addWidget(tilesHolder, 0, Qt::AlignHCenter);

    // Panel for creating a new profile.
    QFrame* panel = new QFrame(this);
    panel->setObjectName("panel");
    panel->setFixedWidth(480);
    QVBoxLayout* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(16, 16, 16, 16);
    panelLayout->setSpacing(10);

    QLabel* createLabel = new QLabel(QStringLiteral("Create a new profile"), panel);
    createLabel->setObjectName("sectionTitle");
    panelLayout->addWidget(createLabel);

    QHBoxLayout* row = new QHBoxLayout();
    nameEdit = new QLineEdit(panel);
    nameEdit->setPlaceholderText(QStringLiteral("Username (letters, digits, _ or -)"));
    nameEdit->setMaxLength(24);
    QPushButton* createButton = new QPushButton(QStringLiteral("CREATE"), panel);
    createButton->setProperty("role", "primary");
    createButton->setCursor(Qt::PointingHandCursor);
    row->addWidget(nameEdit, 1);
    row->addWidget(createButton);
    panelLayout->addLayout(row);

    messageLabel = new QLabel(panel);
    messageLabel->setObjectName("error");
    messageLabel->setWordWrap(true);
    panelLayout->addWidget(messageLabel);

    outer->addWidget(panel, 0, Qt::AlignHCenter);
    outer->addStretch(2);

    connect(createButton, &QPushButton::clicked, this, &LoginPage::createProfile);
    connect(nameEdit, &QLineEdit::returnPressed, this, &LoginPage::createProfile);

    refresh();
}

void LoginPage::refresh() {
    // Remove the old tiles.
    while (QLayoutItem* item = tilesGrid->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    messageLabel->clear();

    std::string names[24];
    int count = sys.listUsers(names, 24);
    if (count == 0) {
        QLabel* none = new QLabel(QStringLiteral("No profiles yet. Create one below."), tilesHolder);
        none->setObjectName("subtitle");
        tilesGrid->addWidget(none, 0, 0);
        return;
    }

    for (int i = 0; i < count; i++) {
        QString name = qs(names[i]);

        QWidget* tile = new QWidget(tilesHolder);
        tile->setObjectName("transparent");
        QVBoxLayout* tileLayout = new QVBoxLayout(tile);
        tileLayout->setContentsMargins(0, 0, 0, 0);
        tileLayout->setSpacing(8);

        QPushButton* avatar = new QPushButton(name.left(1).toUpper(), tile);
        avatar->setFixedSize(96, 96);
        avatar->setCursor(Qt::PointingHandCursor);
        QString colour = QColor::fromHsv(stableHash(name) % 360, 150, 200).name();
        avatar->setStyleSheet(QStringLiteral(
            "QPushButton { background-color: %1; border-radius: 48px; font-size: 38px;"
            " font-weight: 700; padding: 0; }"
            "QPushButton:hover { border: 3px solid #ffffff; }").arg(colour));

        QLabel* label = new QLabel(name, tile);
        label->setAlignment(Qt::AlignCenter);

        tileLayout->addWidget(avatar, 0, Qt::AlignHCenter);
        tileLayout->addWidget(label);
        tilesGrid->addWidget(tile, i / 6, i % 6);

        connect(avatar, &QPushButton::clicked, this, [this, name]() { chooseProfile(name); });
    }
}

void LoginPage::chooseProfile(const QString& name) {
    if (sys.selectUser(name.toStdString())) {
        messageLabel->clear();
        emit profileChosen();
    } else {
        messageLabel->setText(qs(sys.getLastMessage()));
    }
}

void LoginPage::createProfile() {
    QString name = nameEdit->text().trimmed();
    if (sys.createUser(name.toStdString())) {
        nameEdit->clear();
        messageLabel->clear();
        emit profileChosen();
    } else {
        messageLabel->setText(qs(sys.getLastMessage()));
    }
}
