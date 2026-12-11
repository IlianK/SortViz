#pragma once
#include "algorithm.h"

class SelectionSort : public Algorithm
{
    Q_OBJECT
public:
    explicit SelectionSort(QObject* parent = nullptr);

    QString name() const override { return "SelectionSort"; }
    QStringList pseudocode() const override;
    void reset() override;
    bool step() override;

private:
    int i = 0;         // current index being placed
    int j = 0;         // scanning index
    int minIndex = 0;  // current smallest value index
    bool finished = false;
};
