#include "bogosort.h"
#include <QRandomGenerator>

BogoSort::BogoSort(QObject* parent)
    : Algorithm(parent)
{
    reset();
}

void BogoSort::reset()
{
    finished = false;
    resetStats();
}

// Stops at the first out-of-order pair.
bool BogoSort::isSorted()
{
    for (int i = 1; i < size(); ++i)
        if (greater(i - 1, i))
            return false;
    return true;
}

bool BogoSort::step()
{
    if (!arr || finished) return true;

    m_line = 1;
    if (isSorted()) {
        finished = true;
        return true;
    }

    // Fisher–Yates shuffle
    m_line = 2;
    for (int i = size() - 1; i > 0; --i) {
        const int j = QRandomGenerator::global()->bounded(i + 1);
        swapValues(i, j);
    }
    return false;
}

QStringList BogoSort::pseudocode() const
{
    return {
        "bogoSort(a):",
        "  while not isSorted(a)",
        "    shuffle(a)",
    };
}
