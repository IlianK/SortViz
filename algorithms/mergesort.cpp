#include "mergesort.h"

MergeSort::MergeSort(QObject* parent)
    : Algorithm(parent)
{
    reset();
}

void MergeSort::reset()
{
    resetStats();
    merges.clear();
    aux.clear();
    current = 0;
    merging = false;
    i = j = k = 0;

    const int n = size();
    finished = (n < 2);
    if (!finished)
        planMerges(0, n - 1);
}

void MergeSort::planMerges(int left, int right)
{
    if (left >= right) return;
    const int mid = left + (right - left) / 2;
    planMerges(left, mid);
    planMerges(mid + 1, right);
    merges.append({left, mid, right});
}

bool MergeSort::step()
{
    if (!arr || finished) return true;
    if (current >= merges.size()) { finished = true; return true; }

    const MergeRange r = merges.at(current);

    if (!merging) {
        // Copy the range into the auxiliary buffer
        aux.resize(r.right - r.left + 1);
        for (int t = 0; t < aux.size(); ++t)
            aux[t] = read(r.left + t);
        i = 0;                     // start of left half in aux
        j = r.mid - r.left + 1;    // start of right half in aux
        k = r.left;
        merging = true;
    }

    const int leftEnd = r.mid - r.left;      // last aux index of left half
    const int rightEnd = r.right - r.left;   // last aux index of right half

    // One element per step
    int value;
    if (i <= leftEnd && j <= rightEnd) {
        compareTick();
        emit indicesTouched(r.left + i, r.left + j);
        m_line = 7;
        if (aux[i] <= aux[j])      // <= keeps the sort stable
            value = aux[i++];
        else
            value = aux[j++];
    } else if (i <= leftEnd) {
        value = aux[i++];
        m_line = 8;
    } else {
        value = aux[j++];
        m_line = 8;
    }
    write(k++, value);

    if (k > r.right) {
        merging = false;
        if (++current >= merges.size()) {
            finished = true;
            return true;
        }
    }
    return false;
}

QStringList MergeSort::pseudocode() const
{
    return {
        "mergeSort(a, lo, hi):",
        "  if lo >= hi: return",
        "  mid = (lo + hi) / 2",
        "  mergeSort(a, lo, mid)",
        "  mergeSort(a, mid+1, hi)",
        "  aux = copy of a[lo..hi]",
        "  while both halves of aux have elements",
        "    a[k++] = smaller front element",
        "  copy the rest into a[k..hi]",
    };
}
