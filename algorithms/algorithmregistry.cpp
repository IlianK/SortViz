#include "algorithmregistry.h"
#include "bubblesort.h"
#include "insertionsort.h"
#include "selectionsort.h"
#include "cocktailshakersort.h"
#include "gnomesort.h"
#include "shellsort.h"
#include "quicksort.h"
#include "mergesort.h"
#include "heapsort.h"
#include "bitonicsort.h"
#include "bogosort.h"
#include "radixsort_lsd.h"
#include "radixsort_msd.h"

#include <functional>
#include <vector>

namespace {
using Factory = std::function<std::unique_ptr<Algorithm>()>;

struct Entry {
    QString key;
    QString displayName;
    Factory create;
};

template <class T>
Entry entry(const char *key, const char *displayName)
{
    return {QString::fromLatin1(key), QString::fromLatin1(displayName),
            [] { return std::make_unique<T>(); }};
}

const std::vector<Entry> &registry()
{
    static const std::vector<Entry> list = {
        entry<BubbleSort>("BubbleSort", "Bubble Sort"),
        entry<InsertionSort>("InsertionSort", "Insertion Sort"),
        entry<SelectionSort>("SelectionSort", "Selection Sort"),
        entry<CocktailShakerSort>("CocktailShakerSort", "Cocktail Shaker Sort"),
        entry<GnomeSort>("GnomeSort", "Gnome Sort"),
        entry<ShellSort>("ShellSort", "Shell Sort"),
        entry<QuickSort>("QuickSort", "Quick Sort"),
        entry<MergeSort>("MergeSort", "Merge Sort"),
        entry<HeapSort>("HeapSort", "Heap Sort"),
        entry<BitonicSort>("BitonicSort", "Bitonic Sort"),
        entry<BogoSort>("BogoSort", "Bogo Sort"),
        entry<RadixSortLSD>("RadixSortLSD", "Radix Sort (LSD)"),
        entry<RadixSortMSD>("RadixSortMSD", "Radix Sort (MSD)"),
    };
    return list;
}
}

QStringList AlgorithmRegistry::keys()
{
    QStringList result;
    for (const auto &e : registry())
        result << e.key;
    return result;
}

std::unique_ptr<Algorithm> AlgorithmRegistry::create(const QString &key)
{
    for (const auto &e : registry())
        if (e.key == key)
            return e.create();
    return nullptr;
}

QString AlgorithmRegistry::displayName(const QString &key)
{
    for (const auto &e : registry())
        if (e.key == key)
            return e.displayName;
    return key;
}
