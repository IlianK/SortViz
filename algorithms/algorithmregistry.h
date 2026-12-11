#pragma once
#include "algorithm.h"
#include <QStringList>
#include <memory>

// Central list of all algorithms. Add a new algorithm here and it is
// available to the visualizer and automatically covered by the tests.
namespace AlgorithmRegistry {

// Keys of all registered algorithms, e.g. "BubbleSort".
QStringList keys();

// Creates the algorithm for 'key', or nullptr if the key is unknown.
std::unique_ptr<Algorithm> create(const QString &key);

// Human-readable name, e.g. "Bubble Sort" for "BubbleSort".
QString displayName(const QString &key);

}
