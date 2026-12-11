#pragma once
#include "algorithm.h"

class HeapSort : public Algorithm
{
    Q_OBJECT
public:
    explicit HeapSort(QObject* parent = nullptr);

    QString name() const override { return "HeapSort"; }
    QStringList pseudocode() const override;
    void reset() override;
    bool step() override;

private:
    int heapSize = 0;        // current heap size during extraction
    int buildIndex = 0;      // next node to sift down while building the heap
    bool building = true;    // true = building heap, false = extracting max
    bool siftActive = false; // a sift-down is in progress
    int siftRoot = 0;        // current node of the sift-down
    bool finished = false;

    // One level of percolate-down (heapify) from siftRoot
    void siftStep();
};
