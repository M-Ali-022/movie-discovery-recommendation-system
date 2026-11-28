#include "BenchmarkPage.h"
#include "GuiHelpers.h"

#include <QApplication>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

BenchmarkPage::BenchmarkPage(MovieRecommendationSystem& system, QWidget* parent)
    : QWidget(parent), sys(system) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 20, 24, 12);
    layout->setSpacing(12);

    QLabel* heading = new QLabel(QStringLiteral("Performance comparison"), this);
    heading->setObjectName("heading");
    layout->addWidget(heading);

    QLabel* subtitle = new QLabel(
        QStringLiteral("The same title lookups are run with three different methods, and Merge Sort is timed "
                       "on the whole catalogue. Run it a few times: small differences between runs are normal."), this);
    subtitle->setObjectName("subtitle");
    subtitle->setWordWrap(true);
    layout->addWidget(subtitle);

    QFrame* panel = new QFrame(this);
    panel->setObjectName("panel");
    QHBoxLayout* panelLayout = new QHBoxLayout(panel);
    panelLayout->setContentsMargins(16, 14, 16, 14);
    panelLayout->setSpacing(10);

    panelLayout->addWidget(new QLabel(QStringLiteral("Number of lookups"), panel));
    lookupSpin = new QSpinBox(panel);
    lookupSpin->setRange(10, 2000);
    lookupSpin->setSingleStep(50);
    lookupSpin->setValue(200);
    panelLayout->addWidget(lookupSpin);
    panelLayout->addStretch();

    QPushButton* runButton = new QPushButton(QStringLiteral("RUN BENCHMARK"), panel);
    runButton->setProperty("role", "primary");
    runButton->setMinimumHeight(40);
    runButton->setCursor(Qt::PointingHandCursor);
    panelLayout->addWidget(runButton);
    layout->addWidget(panel);

    output = new QPlainTextEdit(this);
    output->setReadOnly(true);
    QFont mono(QStringLiteral("Consolas"));
    mono.setStyleHint(QFont::Monospace);
    mono.setPointSize(10);
    output->setFont(mono);
    output->setLineWrapMode(QPlainTextEdit::NoWrap);
    output->setPlaceholderText(QStringLiteral("Press RUN BENCHMARK to see the results here."));
    layout->addWidget(output, 1);

    QLabel* note = new QLabel(
        QStringLiteral("Linear search checks movies one by one: O(n).  Binary search halves a sorted array each step: O(log n).  "
                       "The AVL tree stays balanced, so it is also O(log n).  Merge Sort is O(n log n)."), this);
    note->setObjectName("muted");
    note->setWordWrap(true);
    layout->addWidget(note);

    connect(runButton, &QPushButton::clicked, this, &BenchmarkPage::onRunClicked);
}

void BenchmarkPage::onRunClicked() {
    QApplication::setOverrideCursor(Qt::WaitCursor);
    std::string report = sys.runBenchmark(lookupSpin->value());
    QApplication::restoreOverrideCursor();
    output->setPlainText(qs(report));
}
