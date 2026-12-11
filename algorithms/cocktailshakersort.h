#pragma once
#include "algorithm.h"

class CocktailShakerSort : public Algorithm
{
    Q_OBJECT
public:
    explicit CocktailShakerSort(QObject* parent = nullptr);

    QString name() const override { return "CocktailShakerSort"; }
    QStringList pseudocode() const override;
    void reset() override;
    bool step() override;

private:
    int left = 0;       // left boundary
    int right = 0;      // right boundary
    int i = 0;          // current index
    bool forward = true;// direction flag
    bool swapped = false;// any swap in the current pass
    bool finished = false;
};
