#include "radixsort_msd.h"

RadixSortMSD::RadixSortMSD(QObject* parent)
    : Algorithm(parent)
{
    reset();
}

void RadixSortMSD::reset()
{
    resetStats();
    stack.clear();
    buckets = QVector<QVector<int>>(kBase);
    active = false;
    finished = (size() < 2);
    if (finished) return;

    int maxValue = 0;
    for (int v : *arr) maxValue = qMax(maxValue, v);

    // Exponent of the most significant digit
    int exp = 1;
    while (maxValue / exp >= kBase)
        exp *= kBase;

    stack.push({0, size() - 1, exp});
}

// After a range is collected, recurse into every bucket with > 1 element
// using the next (less significant) digit.
void RadixSortMSD::finishRange()
{
    active = false;
    if (cur.exp > 1) {
        int start = cur.left;
        // Push in reverse so bucket 0 is processed first (left to right)
        QVector<RadixRange> sub;
        for (int b = 0; b < kBase; ++b) {
            const int count = buckets[b].size();
            if (count > 1)
                sub.append({start, start + count - 1, cur.exp / kBase});
            start += count;
        }
        for (int s = sub.size() - 1; s >= 0; --s)
            stack.push(sub[s]);
    }
    for (auto &b : buckets) b.clear();
}

bool RadixSortMSD::step()
{
    if (!arr || finished) return true;

    if (!active) {
        if (stack.isEmpty()) { finished = true; return true; }
        cur = stack.pop();
        active = true;
        distributing = true;
        i = cur.left;
    }

    if (distributing) {
        const int value = read(i);
        buckets[(value / cur.exp) % kBase].append(value);
        emit indicesTouched(i, -1);
        m_line = 3;
        if (++i > cur.right) {
            distributing = false;
            i = cur.left;
            bucket = 0;
            bucketPos = 0;
        }
        return false;
    }

    // Collect back one element per step
    while (bucketPos >= buckets[bucket].size()) {
        ++bucket;
        bucketPos = 0;
    }
    write(i++, buckets[bucket][bucketPos++]);
    m_line = 4;

    if (i > cur.right) {
        finishRange();
        if (stack.isEmpty()) { finished = true; return true; }
    }
    return false;
}

QStringList RadixSortMSD::pseudocode() const
{
    return {
        "radixSortMSD(a, lo, hi, exp):",
        "  if hi <= lo or exp == 0: return",
        "  for i = lo to hi",
        "    bucket[(a[i] / exp) mod 10].append(a[i])",
        "  write buckets 0..9 back into a[lo..hi]",
        "  for each bucket with more than one element",
        "    radixSortMSD(a, start, end, exp / 10)",
    };
}
