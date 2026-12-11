#include "bitonicsort.h"

BitonicSort::BitonicSort(QObject* parent)
    : Algorithm(parent)
{
    reset();
}

void BitonicSort::reset()
{
    resetStats();
    network.clear();
    current = 0;
    const int n = size();
    finished = (n < 2);
    if (!finished)
        buildSort(0, n, true);
}

// Variant of bitonic sort that works for any n, not only powers of two
// (H. W. Lang, "Bitonic sorting network for n not a power of 2").
void BitonicSort::buildSort(int low, int count, bool ascending)
{
    if (count <= 1) return;
    const int half = count / 2;
    buildSort(low, half, !ascending);
    buildSort(low + half, count - half, ascending);
    buildMerge(low, count, ascending);
}

void BitonicSort::buildMerge(int low, int count, bool ascending)
{
    if (count <= 1) return;
    // Greatest power of two strictly less than count
    int m = 1;
    while (m * 2 < count) m *= 2;

    for (int i = low; i < low + count - m; ++i)
        network.append({i, i + m, ascending});

    buildMerge(low, m, ascending);
    buildMerge(low + m, count - m, ascending);
}

bool BitonicSort::step()
{
    if (!arr || finished) return true;
    if (current >= network.size()) { finished = true; return true; }

    const BitonicComparator c = network.at(current++);
    m_line = 10;
    const bool outOfOrder = c.ascending ? greater(c.i, c.j) : greater(c.j, c.i);
    if (outOfOrder)
        swapValues(c.i, c.j);

    if (current >= network.size()) { finished = true; return true; }
    return false;
}

QStringList BitonicSort::pseudocode() const
{
    return {
        "bitonicSort(a, lo, n, up):",
        "  if n <= 1: return",
        "  bitonicSort(a, lo, n/2, not up)",
        "  bitonicSort(a, lo+n/2, n-n/2, up)",
        "  bitonicMerge(a, lo, n, up)",
        "",
        "bitonicMerge(a, lo, n, up):",
        "  if n <= 1: return",
        "  m = largest power of 2 below n",
        "  for i = lo to lo+n-m-1",
        "    compareAndSwap(a, i, i+m, up)",
        "  bitonicMerge(a, lo, m, up)",
        "  bitonicMerge(a, lo+m, n-m, up)",
    };
}
