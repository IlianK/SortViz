#include "selectionsort.h"

SelectionSort::SelectionSort(QObject* parent)
    : Algorithm(parent)
{
    reset();
}

void SelectionSort::reset()
{
    i = 0;
    j = 1;
    minIndex = 0;
    finished = false;
    resetStats();
}

bool SelectionSort::step()
{
    if (!arr || finished) return true;

    const int n = size();
    if (n < 2) { finished = true; return true; }

    // Compare arr[j] with current minimum
    m_line = 4;
    if (greater(minIndex, j)) {
        minIndex = j;
        m_line = 5;
    }

    ++j;

    // End of inner loop: swap min into place
    if (j >= n) {
        m_line = 6;
        if (minIndex != i)
            swapValues(i, minIndex);

        ++i;
        if (i >= n - 1) {
            finished = true;
            return true;
        }
        minIndex = i;
        j = i + 1;
    }
    return false;
}

QStringList SelectionSort::pseudocode() const
{
    return {
        "selectionSort(a):",
        "  for i = 0 to n-2",
        "    min = i",
        "    for j = i+1 to n-1",
        "      if a[j] < a[min]",
        "        min = j",
        "    swap a[i], a[min]",
    };
}
