// Correctness tests for every algorithm in AlgorithmRegistry.
// Run with:  ctest --test-dir build/Release --output-on-failure
#include "algorithms/algorithmregistry.h"
#include "sorttimer.h"

#include <QtTest>
#include <QRandomGenerator>
#include <algorithm>

namespace {

enum class Pattern { Random, Sorted, Reversed, Duplicates, AllEqual, Sawtooth };

const char *patternName(Pattern p)
{
    switch (p) {
    case Pattern::Random:     return "random";
    case Pattern::Sorted:     return "sorted";
    case Pattern::Reversed:   return "reversed";
    case Pattern::Duplicates: return "duplicates";
    case Pattern::AllEqual:   return "all-equal";
    case Pattern::Sawtooth:   return "sawtooth";
    }
    return "?";
}

QVector<int> makeInput(int n, Pattern p, quint32 seed)
{
    QRandomGenerator rng(seed);
    QVector<int> v(n);
    for (int i = 0; i < n; ++i) {
        switch (p) {
        case Pattern::Random:
        case Pattern::Sorted:     v[i] = i + 1; break;
        case Pattern::Reversed:   v[i] = n - i; break;
        case Pattern::Duplicates: v[i] = int(rng.bounded(qMax(1, n / 4))) + 1; break;
        case Pattern::AllEqual:   v[i] = 7; break;
        case Pattern::Sawtooth:   v[i] = (i % 13) * 37 + 1; break;
        }
    }
    if (p == Pattern::Random)
        for (int i = n - 1; i > 0; --i)
            std::swap(v[i], v[int(rng.bounded(i + 1))]);
    return v;
}

} // namespace

Q_DECLARE_METATYPE(Pattern)

class TestAlgorithms : public QObject
{
    Q_OBJECT

private slots:
    void registryIsComplete();
    void sortsCorrectly_data();
    void sortsCorrectly();
    void restartResetsState();
    void sortTimerMeasures();
    void sortTimerLimitsAndAborts();
    void sortTimerAsyncCacheAndReplace();
};

void TestAlgorithms::registryIsComplete()
{
    const QStringList keys = AlgorithmRegistry::keys();
    QVERIFY(!keys.isEmpty());
    for (const QString &key : keys) {
        auto alg = AlgorithmRegistry::create(key);
        QVERIFY2(alg, qPrintable(key));
        QCOMPARE(alg->name(), key);
        QVERIFY2(!alg->pseudocode().isEmpty(), qPrintable(key + ": no pseudocode"));
    }
    QVERIFY(!AlgorithmRegistry::create("NoSuchSort"));
}

void TestAlgorithms::sortsCorrectly_data()
{
    QTest::addColumn<QString>("key");
    QTest::addColumn<int>("size");
    QTest::addColumn<Pattern>("pattern");

    const QList<int> sizes = {0, 1, 2, 3, 4, 5, 7, 8, 9, 16, 17, 31, 33, 100, 257, 600};
    const QList<Pattern> patterns = {Pattern::Random, Pattern::Sorted, Pattern::Reversed,
                                     Pattern::Duplicates, Pattern::AllEqual, Pattern::Sawtooth};

    for (const QString &key : AlgorithmRegistry::keys()) {
        for (int n : sizes) {
            if (key == "BogoSort" && n > 6) continue;   // O(n·n!) — keep it tiny
            for (Pattern p : patterns) {
                const QByteArray row = QString("%1/n=%2/%3")
                        .arg(key).arg(n).arg(patternName(p)).toUtf8();
                QTest::newRow(row.constData()) << key << n << p;
            }
        }
    }

    // The largest input the app allows, for the algorithms that can handle it
    const QStringList quadratic = {"BubbleSort", "InsertionSort", "SelectionSort",
                                   "CocktailShakerSort", "GnomeSort", "BogoSort"};
    for (const QString &key : AlgorithmRegistry::keys()) {
        if (quadratic.contains(key)) continue;
        for (Pattern p : {Pattern::Random, Pattern::Reversed, Pattern::Duplicates}) {
            const QByteArray row = QString("%1/n=100000/%2").arg(key, patternName(p)).toUtf8();
            QTest::newRow(row.constData()) << key << 100000 << p;
        }
    }
}

void TestAlgorithms::sortsCorrectly()
{
    QFETCH(QString, key);
    QFETCH(int, size);
    QFETCH(Pattern, pattern);

    const QVector<int> input = makeInput(size, pattern, quint32(size * 31 + int(pattern)));
    QVector<int> expected = input;
    std::sort(expected.begin(), expected.end());

    QVector<int> data = input;
    auto alg = AlgorithmRegistry::create(key);
    QVERIFY(alg);

    // Every highlighted index must be a valid position (or -1 for "none")
    bool badIndex = false;
    connect(alg.get(), &Algorithm::indicesTouched, this, [&](int a, int b) {
        auto ok = [&](int i) { return i == -1 || (i >= 0 && i < size); };
        if (!ok(a) || !ok(b)) badIndex = true;
    });

    alg->attach(&data);

    const qint64 maxSteps = 50'000'000;
    const QStringList code = alg->pseudocode();
    qint64 steps = 0;
    bool done = false;
    int badLine = -2;
    while (!(done = alg->step()) && ++steps < maxSteps) {
        // Every unfinished step must point at a real, non-empty pseudocode line
        const int line = alg->currentLine();
        if (badLine == -2 && (line < 0 || line >= code.size() || code[line].trimmed().isEmpty()))
            badLine = line;
    }

    QVERIFY2(done, "algorithm did not finish");
    QCOMPARE(data, expected);                       // sorted, and a permutation of the input
    QVERIFY2(!badIndex, "indicesTouched reported an out-of-range index");
    QVERIFY2(badLine == -2, qPrintable(QString("step reported invalid pseudocode line %1").arg(badLine)));
    QVERIFY2(alg->step(), "step() must keep returning true once finished");
    QVERIFY(alg->comparisons() >= 0);
    QVERIFY(alg->accesses() >= 0);
}

void TestAlgorithms::restartResetsState()
{
    // Mirrors the visualizer's Restart: run partway, restore the input, reset, run again.
    const int n = 64;
    for (const QString &key : AlgorithmRegistry::keys()) {
        if (key == "BogoSort") continue;
        const QVector<int> input = makeInput(n, Pattern::Random, 1234);
        QVector<int> expected = input;
        std::sort(expected.begin(), expected.end());

        QVector<int> data = input;
        auto alg = AlgorithmRegistry::create(key);
        alg->attach(&data);
        for (int i = 0; i < 100 && !alg->step(); ++i) {}

        data = input;
        alg->attach(&data);
        QVERIFY2(alg->comparisons() == 0 && alg->accesses() == 0, qPrintable(key + ": stats not reset"));

        bool done = false;
        for (int i = 0; i < 1'000'000 && !done; ++i)
            done = alg->step();
        QVERIFY2(done, qPrintable(key));
        QVERIFY2(data == expected, qPrintable(key + ": wrong result after restart"));
    }
}

void TestAlgorithms::sortTimerMeasures()
{
    const QVector<int> input = makeInput(2000, Pattern::Random, 7);
    const SortTiming quick = SortTimer::measureNow("QuickSort", input, SortTimer::kLimitNs);
    const SortTiming bubble = SortTimer::measureNow("BubbleSort", input, SortTimer::kLimitNs);
    QVERIFY(!quick.timedOut && quick.ms > 0.0);
    QVERIFY(!bubble.timedOut);
    QVERIFY2(bubble.ms > 5 * quick.ms, qPrintable(QString("bubble %1 ms, quick %2 ms").arg(bubble.ms).arg(quick.ms)));

    QCOMPARE(SortTimer::format({0.183, false}), QString::fromUtf8("183 µs"));
    QCOMPARE(SortTimer::format({12.44, false}), QString("12.4 ms"));
    QCOMPARE(SortTimer::format({1234.0, false}), QString("1.23 s"));
    QCOMPARE(SortTimer::format({2000.0, true}), QString("> 2 s"));
}

void TestAlgorithms::sortTimerLimitsAndAborts()
{
    const QVector<int> input = makeInput(14, Pattern::Reversed, 1);
    QElapsedTimer clock;
    clock.start();
    const SortTiming bogo = SortTimer::measureNow("BogoSort", input, 50'000'000);
    QVERIFY(bogo.timedOut);
    QVERIFY(clock.elapsed() < 1000);

    std::atomic_bool abort{true};
    clock.restart();
    const SortTiming aborted = SortTimer::measureNow("BogoSort", input, SortTimer::kLimitNs, &abort);
    QVERIFY(!aborted.timedOut);
    QVERIFY(clock.elapsed() < 100);
}

void TestAlgorithms::sortTimerAsyncCacheAndReplace()
{
    QObject receiver;
    const QVector<int> slow = makeInput(3000, Pattern::Reversed, 3);
    const QVector<int> fast = makeInput(500, Pattern::Random, 4);

    // A newer request replaces the older one: only the second answer arrives
    QStringList answers;
    SortTimer::instance().measure(&receiver, "InsertionSort", slow, [&](SortTiming) { answers << "slow"; });
    SortTimer::instance().measure(&receiver, "MergeSort", fast, [&](SortTiming) { answers << "fast"; });
    QTRY_COMPARE_WITH_TIMEOUT(answers, QStringList{"fast"}, 5000);
    QTest::qWait(200);
    QCOMPARE(answers, QStringList{"fast"});

    // The same request again is answered from the cache, synchronously
    bool immediate = false;
    SortTimer::instance().measure(&receiver, "MergeSort", fast, [&](SortTiming) { immediate = true; });
    QVERIFY(immediate);

    // A result already posted is dropped when a newer request came in meanwhile
    QStringList late;
    SortTimer::instance().measure(&receiver, "QuickSort", makeInput(300, Pattern::Random, 5),
                                  [&](SortTiming) { late << "old"; });
    QThread::msleep(300);   // finished and posted, but not yet delivered
    SortTimer::instance().measure(&receiver, "HeapSort", makeInput(400, Pattern::Random, 6),
                                  [&](SortTiming) { late << "new"; });
    QTRY_COMPARE_WITH_TIMEOUT(late, QStringList{"new"}, 5000);
    QTest::qWait(100);
    QCOMPARE(late, QStringList{"new"});

    // Cancelled requests never call back
    bool called = false;
    SortTimer::instance().measure(&receiver, "SelectionSort", slow, [&](SortTiming) { called = true; });
    SortTimer::instance().cancel(&receiver);
    QTest::qWait(300);
    QVERIFY(!called);
}

QTEST_GUILESS_MAIN(TestAlgorithms)
#include "tst_algorithms.moc"
