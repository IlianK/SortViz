#pragma once
#include "algorithm.h"

class BogoSort : public Algorithm
{
    Q_OBJECT
public:
    explicit BogoSort(QObject* parent = nullptr);

    QString name() const override { return "BogoSort"; }
    QStringList pseudocode() const override;
    void reset() override;
    bool step() override;

private:
    bool finished = false;
    bool isSorted();
};
