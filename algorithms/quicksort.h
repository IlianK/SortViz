#pragma once
#include "algorithm.h"
#include <QStack>

struct QuickRange {
    int low;
    int high;
    int i;          // boundary of the "< pivot" region
    int j;          // scanning index
    int pivot;      // pivot value (read when partitioning starts)
    bool started;
};

class QuickSort : public Algorithm
{
    Q_OBJECT
public:
    explicit QuickSort(QObject* parent = nullptr);

    QString name() const override { return "QuickSort"; }
    QStringList pseudocode() const override;
    void reset() override;
    bool step() override;

private:
    QStack<QuickRange> stack;
    bool finished = false;

    void pushRange(int low, int high);
};
