#pragma once
#include "algorithm.h"

class InsertionSort : public Algorithm
{
    Q_OBJECT
public:
    explicit InsertionSort(QObject* parent = nullptr);

    QString name() const override { return "InsertionSort"; }
    QStringList pseudocode() const override;
    void reset() override;
    bool step() override;

private:
    int i = 1;
    int j = 0;
    int key = 0;
    bool inInnerLoop = false;
    bool finished = false;
};
