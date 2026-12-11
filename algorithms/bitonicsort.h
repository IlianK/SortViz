#pragma once
#include "algorithm.h"
#include <QVector>

// One comparator of the sorting network: order arr[i], arr[j] (i < j).
struct BitonicComparator {
    int i;
    int j;
    bool ascending;
};

class BitonicSort : public Algorithm
{
    Q_OBJECT
public:
    explicit BitonicSort(QObject* parent = nullptr);

    QString name() const override { return "BitonicSort"; }
    QStringList pseudocode() const override;
    void reset() override;
    bool step() override;

private:
    // The network is data-independent, so all comparators are generated in reset()
    QVector<BitonicComparator> network;
    int current = 0;
    bool finished = false;

    void buildSort(int low, int count, bool ascending);
    void buildMerge(int low, int count, bool ascending);
};
