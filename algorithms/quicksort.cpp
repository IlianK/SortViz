#include "quicksort.h"

QuickSort::QuickSort(QObject* parent)
    : Algorithm(parent)
{
    reset();
}

void QuickSort::reset()
{
    stack.clear();
    resetStats();
    finished = (size() < 2);
    if (!finished)
        pushRange(0, size() - 1);
}

void QuickSort::pushRange(int low, int high)
{
    if (low < high)
        stack.push({low, high, low, low, 0, false});
}

bool QuickSort::step()
{
    if (!arr || finished) return true;
    if (stack.isEmpty()) { finished = true; return true; }

    QuickRange &r = stack.top();

    if (!r.started) {
        // Median-of-three pivot, moved to 'high' (avoids O(n²) on sorted input)
        const int mid = r.low + (r.high - r.low) / 2;
        if (greater(r.low, mid))  swapValues(r.low, mid);
        if (greater(r.low, r.high)) swapValues(r.low, r.high);
        if (greater(r.high, mid)) swapValues(r.high, mid);
        r.pivot = read(r.high);
        r.started = true;
        m_line = 2;
        return false;
    }

    // Lomuto partition, one comparison per step
    if (r.j < r.high) {
        compareTick();
        emit indicesTouched(r.j, r.high);
        m_line = 5;
        if (read(r.j) < r.pivot) {
            m_line = 6;
            if (r.i != r.j)
                swapValues(r.i, r.j);
            ++r.i;
        }
        ++r.j;
        return false;
    }

    // Put the pivot into its final position and recurse on both sides
    const QuickRange done = stack.pop();
    const int p = done.i;
    m_line = 7;
    if (p != done.high)
        swapValues(p, done.high);

    // Push the larger side first so the stack depth stays O(log n)
    if (p - done.low > done.high - p) {
        pushRange(done.low, p - 1);
        pushRange(p + 1, done.high);
    } else {
        pushRange(p + 1, done.high);
        pushRange(done.low, p - 1);
    }

    if (stack.isEmpty()) { finished = true; return true; }
    return false;
}

QStringList QuickSort::pseudocode() const
{
    return {
        "quickSort(a, lo, hi):",
        "  if lo >= hi: return",
        "  pivot = medianOfThree(lo, mid, hi)",
        "  i = lo",
        "  for j = lo to hi-1",
        "    if a[j] < pivot",
        "      swap a[i], a[j]; i = i + 1",
        "  swap a[i], a[hi]",
        "  quickSort(a, lo, i-1)",
        "  quickSort(a, i+1, hi)",
    };
}
