#include "bubblesort.h"

BubbleSort::BubbleSort(QObject* parent)
    : Algorithm(parent)
{
    reset();
}

void BubbleSort::reset()
{
    i = 0;
    j = 0;
    swappedInPass = false;
    finished = false;
    resetStats();
}

bool BubbleSort::step()
{
    if (!arr || finished) return true;

    const int n = size();
    if (n < 2) { finished = true; return true; }

    m_line = 4;
    if (greater(j, j + 1)) {
        swapValues(j, j + 1);
        swappedInPass = true;
        m_line = 5;
    }

    ++j;

    // End of one inner pass: the largest remaining element is now in place
    if (j >= n - i - 1) {
        // No swap during a whole pass -> the array is already sorted
        if (!swappedInPass) { m_line = 7; finished = true; return true; }
        j = 0;
        ++i;
        swappedInPass = false;
    }

    if (i >= n - 1) {
        finished = true;
        return true;
    }
    return false;
}

QStringList BubbleSort::pseudocode() const
{
    return {
        "bubbleSort(a):",
        "  for i = 0 to n-2",
        "    swapped = false",
        "    for j = 0 to n-i-2",
        "      if a[j] > a[j+1]",
        "        swap a[j], a[j+1]",
        "        swapped = true",
        "    if not swapped: return",
    };
}
