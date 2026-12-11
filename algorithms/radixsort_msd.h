#pragma once
#include "algorithm.h"
#include <QStack>
#include <QVector>

struct RadixRange {
    int left;
    int right;
    int exp;
};

class RadixSortMSD : public Algorithm
{
    Q_OBJECT
public:
    explicit RadixSortMSD(QObject* parent = nullptr);

    QString name() const override { return "RadixSortMSD"; }
    QStringList pseudocode() const override;
    void reset() override;
    bool step() override;

private:
    static constexpr int kBase = 10;

    QStack<RadixRange> stack;
    QVector<QVector<int>> buckets;

    // State of the range currently being processed
    bool active = false;
    RadixRange cur{0, 0, 0};
    bool distributing = true;
    int i = 0;                // distribute: read index / collect: write index
    int bucket = 0;
    int bucketPos = 0;
    bool finished = false;

    void finishRange();
};
