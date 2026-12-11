#include "shellsort.h"

ShellSort::ShellSort(QObject* parent)
    : Algorithm(parent)
{
    reset();
}

void ShellSort::reset()
{
    resetStats();
    innerActive = false;
    j = 0;
    key = 0;

    // Ciura's gap sequence, extended by a factor of ~2.25 for large arrays
    const int n = size();
    QVector<int> seq = {1, 4, 10, 23, 57, 132, 301, 701, 1750};
    while (seq.last() < n)
        seq.append(int(seq.last() * 2.25));

    gaps.clear();
    for (int k = seq.size() - 1; k >= 0; --k)
        if (seq[k] < n)
            gaps.append(seq[k]);

    gapIndex = 0;
    gap = gaps.isEmpty() ? 0 : gaps[0];
    i = gap;
    finished = (n < 2);
}

bool ShellSort::step()
{
    if (!arr || finished) return true;

    const int n = size();

    if (!innerActive) {
        if (i >= n) {
            // This gap pass is done; move on to the next smaller gap
            if (++gapIndex >= gaps.size()) {
                finished = true;
                return true;
            }
            gap = gaps[gapIndex];
            i = gap;
        }
        key = read(i);
        j = i - gap;
        innerActive = true;
    }

    // Gapped insertion sort: shift larger elements 'gap' slots to the right
    if (j >= 0) {
        compareTick();
        emit indicesTouched(j, j + gap);
        if (read(j) > key) {
            write(j + gap, read(j));
            j -= gap;
            m_line = 6;
            return false;
        }
    }

    write(j + gap, key);
    m_line = 8;
    ++i;
    innerActive = false;

    if (i >= n && gapIndex + 1 >= gaps.size()) {
        finished = true;
        return true;
    }
    return false;
}

QStringList ShellSort::pseudocode() const
{
    return {
        "shellSort(a):",
        "  for gap in gaps (largest first)",
        "    for i = gap to n-1",
        "      key = a[i]",
        "      j = i - gap",
        "      while j >= 0 and a[j] > key",
        "        a[j+gap] = a[j]",
        "        j = j - gap",
        "      a[j+gap] = key",
    };
}
