#pragma once
#include "algorithm.h"

class GnomeSort : public Algorithm
{
    Q_OBJECT
public:
    explicit GnomeSort(QObject* parent = nullptr);

    QString name() const override { return "GnomeSort"; }
    QStringList pseudocode() const override;
    void reset() override;
    bool step() override;

private:
    int index = 1;
    bool finished = false;
};
