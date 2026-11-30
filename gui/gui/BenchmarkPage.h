#ifndef BENCHMARKPAGE_H
#define BENCHMARKPAGE_H

#include <QWidget>

#include "MovieRecommendationSystem.h"

class QPlainTextEdit;
class QSpinBox;

// Benchmark tab: times Linear Search, Binary Search and the AVL tree on the
// same title lookups, and times Merge Sort on the whole catalogue.
class BenchmarkPage : public QWidget {
    Q_OBJECT
public:
    explicit BenchmarkPage(MovieRecommendationSystem& system, QWidget* parent = nullptr);

private slots:
    void onRunClicked();

private:
    MovieRecommendationSystem& sys;
    QSpinBox* lookupSpin;
    QPlainTextEdit* output;
};

#endif
