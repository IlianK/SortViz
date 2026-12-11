#include "radixsort_lsd.h"

RadixSortLSD::RadixSortLSD(QObject* parent)
    : Algorithm(parent)
{
    reset();
}

void RadixSortLSD::reset()
{
    resetStats();
    exp = 1;
    i = 0;
    distributing = true;
    bucket = 0;
    bucketPos = 0;
    buckets = QVector<QVector<int>>(kBase);

    maxValue = 0;
    if (arr)
        for (int v : *arr) maxValue = qMax(maxValue, v);
    finished = (size() < 2);
}

bool RadixSortLSD::step()
{
    if (!arr || finished) return true;
    const int n = size();

    if (distributing) {
        // Put arr[i] into the bucket of its current digit (stable)
        const int value = read(i);
        buckets[(value / exp) % kBase].append(value);
        emit indicesTouched(i, -1);
        m_line = 3;
        if (++i >= n) {
            distributing = false;
            i = 0;
            bucket = 0;
            bucketPos = 0;
        }
        return false;
    }

    // Collect: write buckets 0..9 back in order, one element per step
    while (bucketPos >= buckets[bucket].size()) {
        ++bucket;
        bucketPos = 0;
    }
    write(i++, buckets[bucket][bucketPos++]);
    m_line = 7;

    if (i >= n) {
        // Next digit, or done once every digit of maxValue was processed
        if (maxValue / exp < kBase) {
            finished = true;
            return true;
        }
        exp *= kBase;
        for (auto &b : buckets) b.clear();
        distributing = true;
        i = 0;
    }
    return false;
}

QStringList RadixSortLSD::pseudocode() const
{
    return {
        "radixSortLSD(a):",
        "  for exp = 1, 10, 100, ... while exp <= max",
        "    for each x in a",
        "      bucket[(x / exp) mod 10].append(x)",
        "    k = 0",
        "    for d = 0 to 9",
        "      for each x in bucket[d]",
        "        a[k++] = x",
    };
}
