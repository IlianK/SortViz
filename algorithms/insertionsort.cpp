#include "insertionsort.h"

InsertionSort::InsertionSort(QObject* parent)
    : Algorithm(parent)
{
    reset();
}

void InsertionSort::reset()
{
    i = 1;
    j = 0;
    key = 0;
    inInnerLoop = false;
    finished = false;
    resetStats();
}

bool InsertionSort::step()
{
    if (!arr || finished) return true;

    const int n = size();
    if (n < 2) { finished = true; return true; }

    if (!inInnerLoop) {
        key = read(i);
        j = i - 1;
        inInnerLoop = true;
    }

    bool shift = false;
    if (j >= 0) {
        compareTick();
        emit indicesTouched(j, j + 1);
        shift = read(j) > key;
    }

    if (shift) {
        // Move the larger element one slot to the right
        write(j + 1, read(j));
        --j;
        m_line = 5;
    } else {
        // Found the slot for key
        write(j + 1, key);
        inInnerLoop = false;
        m_line = 7;
        ++i;
    }

    if (i >= n) {
        finished = true;
        return true;
    }
    return false;
}

QStringList InsertionSort::pseudocode() const
{
    return {
        "insertionSort(a):",
        "  for i = 1 to n-1",
        "    key = a[i]",
        "    j = i - 1",
        "    while j >= 0 and a[j] > key",
        "      a[j+1] = a[j]",
        "      j = j - 1",
        "    a[j+1] = key",
    };
}
