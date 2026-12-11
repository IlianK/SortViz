#include "cocktailshakersort.h"

CocktailShakerSort::CocktailShakerSort(QObject* parent)
    : Algorithm(parent)
{
    reset();
}

void CocktailShakerSort::reset()
{
    left = 0;
    right = size() - 1;
    i = left;
    forward = true;
    swapped = false;
    finished = false;
    resetStats();
}

bool CocktailShakerSort::step()
{
    if (!arr || finished) return true;
    if (left >= right) { finished = true; return true; }

    if (forward) {
        // Forward pass: bubble the largest element to 'right'
        m_line = 4;
        if (greater(i, i + 1)) {
            swapValues(i, i + 1);
            swapped = true;
        }
        if (++i >= right) {
            --right;
            forward = false;
            m_line = 5;
            if (!swapped || left >= right) { m_line = 9; finished = true; return true; }
            swapped = false;
            i = right;
        }
    } else {
        // Backward pass: bubble the smallest element to 'left'
        m_line = 7;
        if (greater(i - 1, i)) {
            swapValues(i - 1, i);
            swapped = true;
        }
        if (--i <= left) {
            ++left;
            forward = true;
            m_line = 8;
            if (!swapped || left >= right) { m_line = 9; finished = true; return true; }
            swapped = false;
            i = left;
        }
    }
    return false;
}

QStringList CocktailShakerSort::pseudocode() const
{
    return {
        "cocktailShakerSort(a):",
        "  left = 0, right = n-1",
        "  repeat",
        "    for i = left to right-1",
        "      if a[i] > a[i+1]: swap a[i], a[i+1]",
        "    right = right - 1",
        "    for i = right down to left+1",
        "      if a[i-1] > a[i]: swap a[i-1], a[i]",
        "    left = left + 1",
        "  until no swaps",
    };
}
