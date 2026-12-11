#include "heapsort.h"

HeapSort::HeapSort(QObject* parent)
    : Algorithm(parent)
{
    reset();
}

void HeapSort::reset()
{
    resetStats();
    heapSize = size();
    buildIndex = heapSize / 2 - 1;   // last node that has a child
    building = true;
    siftActive = false;
    siftRoot = 0;
    finished = (heapSize < 2);
}

void HeapSort::siftStep()
{
    const int left = 2 * siftRoot + 1;
    if (left >= heapSize) { siftActive = false; m_line = 8; return; }

    m_line = 10;
    int largest = siftRoot;
    if (greater(left, largest))
        largest = left;

    const int right = left + 1;
    if (right < heapSize && greater(right, largest))
        largest = right;

    if (largest != siftRoot) {
        swapValues(siftRoot, largest);
        m_line = 11;
        siftRoot = largest;     // keep sifting down next step
    } else {
        siftActive = false;     // heap property restored
        m_line = 12;
    }
}

bool HeapSort::step()
{
    if (!arr || finished) return true;

    if (!siftActive) {
        if (building && buildIndex >= 0) {
            // Phase 1: build a max heap bottom-up
            siftRoot = buildIndex--;
            siftActive = true;
        } else {
            building = false;
            if (heapSize <= 1) {
                finished = true;
                return true;
            }
            // Phase 2: move the max (root) to the end, shrink heap, re-heapify
            swapValues(0, heapSize - 1);
            m_line = 4;
            --heapSize;
            siftRoot = 0;
            siftActive = true;
            return false;
        }
    }

    siftStep();
    return false;
}

QStringList HeapSort::pseudocode() const
{
    return {
        "heapSort(a):",
        "  for i = n/2-1 down to 0",
        "    siftDown(a, i, n)",
        "  for end = n-1 down to 1",
        "    swap a[0], a[end]",
        "    siftDown(a, 0, end)",
        "",
        "siftDown(a, root, size):",
        "  while root has a child",
        "    c = larger child of root",
        "    if a[c] > a[root]",
        "      swap a[root], a[c]; root = c",
        "    else return",
    };
}
