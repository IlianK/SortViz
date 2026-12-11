#include "gnomesort.h"

GnomeSort::GnomeSort(QObject* parent)
    : Algorithm(parent)
{
    reset();
}

void GnomeSort::reset()
{
    index = 1;
    finished = false;
    resetStats();
}

bool GnomeSort::step()
{
    if (!arr || finished) return true;

    const int n = size();
    if (index >= n) { finished = true; return true; }

    if (!greater(index - 1, index)) {
        // In order: move forward
        ++index;
        m_line = 4;
    } else {
        // Out of order: swap and step back
        swapValues(index - 1, index);
        m_line = 6;
        if (index > 1)
            --index;
        else
            ++index;
    }

    if (index >= n)
        finished = true;
    return finished;
}

QStringList GnomeSort::pseudocode() const
{
    return {
        "gnomeSort(a):",
        "  pos = 1",
        "  while pos < n",
        "    if a[pos-1] <= a[pos]",
        "      pos = pos + 1",
        "    else",
        "      swap a[pos-1], a[pos]",
        "      pos = pos > 1 ? pos - 1 : pos + 1",
    };
}
