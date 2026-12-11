#pragma once
#include "algorithm.h"
#include <QVector>

class RadixSortLSD : public Algorithm
{
    Q_OBJECT
public:
    explicit RadixSortLSD(QObject* parent = nullptr);

    QString name() const override { return "RadixSortLSD"; }
    QStringList pseudocode() const override;
    void reset() override;
    bool step() override;

private:
    static constexpr int kBase = 10;

    int exp = 1;              // current digit exponent (1, 10, 100, ...)
    int maxValue = 0;
    int i = 0;                // distribute: read index / collect: write index
    bool distributing = true; // false = collecting buckets back
    int bucket = 0;           // collect: current bucket
    int bucketPos = 0;        // collect: position inside current bucket
    bool finished = false;
    QVector<QVector<int>> buckets;
};
