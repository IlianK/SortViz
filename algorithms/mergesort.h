#pragma once
#include "algorithm.h"
#include <QVector>

struct MergeRange {
    int left;
    int mid;
    int right;
};

class MergeSort : public Algorithm
{
    Q_OBJECT
public:
    explicit MergeSort(QObject* parent = nullptr);

    QString name() const override { return "MergeSort"; }
    QStringList pseudocode() const override;
    void reset() override;
    bool step() override;

private:
    // All merges of a top-down merge sort in execution order, computed in reset()
    QVector<MergeRange> merges;
    int current = 0;          // index into merges

    // State of the merge in progress
    bool merging = false;
    QVector<int> aux;         // copy of arr[left..right]
    int i = 0, j = 0, k = 0;  // i: left half, j: right half (aux indices), k: write pos
    bool finished = false;

    void planMerges(int left, int right);
};
