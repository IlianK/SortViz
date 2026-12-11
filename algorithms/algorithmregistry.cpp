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
#include <utility>
#include <vector>

namespace {
using Factory = std::function<std::unique_ptr<Algorithm>()>;

template <class T>
std::pair<QString, Factory> entry(const char *key)
{
    return {QString::fromLatin1(key), [] { return std::make_unique<T>(); }};
}

const std::vector<std::pair<QString, Factory>> &registry()
{
    static const std::vector<std::pair<QString, Factory>> list = {
        entry<BubbleSort>("BubbleSort"),
        entry<InsertionSort>("InsertionSort"),
        entry<SelectionSort>("SelectionSort"),
        entry<CocktailShakerSort>("CocktailShakerSort"),
        entry<GnomeSort>("GnomeSort"),
        entry<ShellSort>("ShellSort"),
        entry<QuickSort>("QuickSort"),
        entry<MergeSort>("MergeSort"),
        entry<HeapSort>("HeapSort"),
        entry<BitonicSort>("BitonicSort"),
        entry<BogoSort>("BogoSort"),
        entry<RadixSortLSD>("RadixSortLSD"),
        entry<RadixSortMSD>("RadixSortMSD"),
    };
    return list;
}
}

QStringList AlgorithmRegistry::keys()
{
    QStringList result;
    for (const auto &e : registry())
        result << e.first;
    return result;
}

std::unique_ptr<Algorithm> AlgorithmRegistry::create(const QString &key)
{
    for (const auto &e : registry())
        if (e.first == key)
            return e.second();
    return nullptr;
}
