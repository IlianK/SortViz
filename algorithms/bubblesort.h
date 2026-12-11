#pragma once
#include "algorithm.h"

class BubbleSort : public Algorithm
{
    Q_OBJECT
public:
    explicit BubbleSort(QObject* parent = nullptr);

    QString name() const override { return "BubbleSort"; }
    QStringList pseudocode() const override;
    void reset() override;
    bool step() override;

private:
    int i = 0;              // number of completed passes
    int j = 0;              // position inside the current pass
    bool swappedInPass = false;
    bool finished = false;
};
