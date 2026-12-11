#pragma once
#include "algorithm.h"
#include <QVector>

class ShellSort : public Algorithm
{
    Q_OBJECT
public:
    explicit ShellSort(QObject* parent = nullptr);

    QString name() const override { return "ShellSort"; }
    QStringList pseudocode() const override;
    void reset() override;
    bool step() override;

private:
    QVector<int> gaps;  // gap sequence, largest first
    int gapIndex = 0;   // index into gaps
    int gap = 0;        // current gap size
    int i = 0;          // current index
    int j = 0;          // inner loop index
    int key = 0;        // current value being inserted
    bool innerActive = false;
    bool finished = false;
};
