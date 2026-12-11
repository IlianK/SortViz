#ifndef SORTTIMER_H
#define SORTTIMER_H

#include <QHash>
#include <QObject>
#include <QString>
#include <QVector>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>

class QThread;

struct SortTiming {
    double ms = 0.0;         // median wall-clock time of one complete sort
    bool timedOut = false;   // gave up after the time limit (e.g. Bogo Sort)
};

// Real time to sort an input: runs flat out on a copy, without animation or sound,
// on one background thread so measurements don't compete; results are cached.
class SortTimer
{
public:
    static SortTimer &instance();
    ~SortTimer();

    // Delivers the timing to 'done' on the receiver's thread. A newer request
    // from the same receiver replaces an older one; 'urgent' jumps the queue.
    void measure(QObject *receiver, const QString &key, const QVector<int> &input,
                 std::function<void(SortTiming)> done, bool urgent = false);
    void cancel(QObject *receiver);
    void prioritize(QObject *receiver);   // move its pending request to the front

    // Synchronous measurement, used by the worker and the tests
    static SortTiming measureNow(const QString &key, const QVector<int> &input,
                                 qint64 limitNs, const std::atomic_bool *abort = nullptr);

    static QString format(const SortTiming &t);   // "183 µs", "12.4 ms", "1.23 s", "> 2 s"

    static constexpr qint64 kLimitNs = 2'000'000'000;   // 2 s

private:
    SortTimer();
    void run();

    struct Job {
        QObject *receiver;
        QString key;
        QVector<int> input;
        std::function<void(SortTiming)> done;
        bool quickPass = true;   // first try with a short limit, so fast sorts aren't stuck behind slow ones
        quint64 seq = 0;
    };
    static QString cacheKey(const QString &key, const QVector<int> &input);
    void dropRequestsLocked(QObject *receiver);   // caller holds 'mutex'
    bool isLatest(QObject *receiver, quint64 seq);

    std::mutex mutex;
    std::condition_variable wake;
    std::deque<Job> queue;
    QObject *runningFor = nullptr;   // receiver of the job being measured
    std::atomic_bool abortRunning{false};
    bool stopping = false;
    QHash<QString, SortTiming> cache;
    QHash<QObject *, quint64> latest;   // newest request per receiver; older results are dropped
    quint64 nextSeq = 0;
    QThread *worker = nullptr;
};

#endif // SORTTIMER_H
