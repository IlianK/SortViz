#include "sorttimer.h"
#include "algorithms/algorithm.h"
#include "algorithms/algorithmregistry.h"

#include <QCryptographicHash>
#include <QElapsedTimer>
#include <QThread>
#include <algorithm>
#include <vector>

namespace {
constexpr int kMaxRuns = 7;              // repeat quick sorts for a stable median
constexpr qint64 kRepeatBudgetNs = 50'000'000;
constexpr int kMaxCacheEntries = 256;
constexpr qint64 kQuickPassNs = 100'000'000;   // 100 ms
}

SortTimer &SortTimer::instance()
{
    static SortTimer timer;
    return timer;
}

SortTimer::SortTimer()
{
    worker = QThread::create([this] { run(); });
    worker->start(QThread::LowPriority);
}

SortTimer::~SortTimer()
{
    {
        std::lock_guard<std::mutex> lock(mutex);
        stopping = true;
        queue.clear();
        abortRunning = true;
    }
    wake.notify_all();
    worker->wait();
    delete worker;
}

QString SortTimer::cacheKey(const QString &key, const QVector<int> &input)
{
    const QByteArray bytes(reinterpret_cast<const char *>(input.constData()),
                           int(input.size() * sizeof(int)));
    return key + ':' + QCryptographicHash::hash(bytes, QCryptographicHash::Sha1).toHex();
}

void SortTimer::measure(QObject *receiver, const QString &key, const QVector<int> &input,
                        std::function<void(SortTiming)> done, bool urgent)
{
    const QString id = cacheKey(key, input);
    SortTiming cached;
    {
        std::lock_guard<std::mutex> lock(mutex);
        dropRequestsLocked(receiver);   // a newer request replaces older ones
        const quint64 seq = ++nextSeq;
        latest.insert(receiver, seq);
        const auto hit = cache.constFind(id);
        if (hit == cache.cend()) {
            Job job{receiver, key, input, std::move(done)};
            job.seq = seq;
            if (urgent)
                queue.push_front(std::move(job));
            else
                queue.push_back(std::move(job));
            wake.notify_one();
            return;
        }
        cached = *hit;
    }
    done(cached);
}

void SortTimer::cancel(QObject *receiver)
{
    std::lock_guard<std::mutex> lock(mutex);
    dropRequestsLocked(receiver);
    latest.remove(receiver);
}

bool SortTimer::isLatest(QObject *receiver, quint64 seq)
{
    std::lock_guard<std::mutex> lock(mutex);
    return latest.value(receiver) == seq;
}

void SortTimer::prioritize(QObject *receiver)
{
    std::lock_guard<std::mutex> lock(mutex);
    const auto it = std::find_if(queue.begin(), queue.end(),
                                 [&](const Job &j) { return j.receiver == receiver; });
    if (it == queue.end() || it == queue.begin()) return;
    Job job = std::move(*it);
    queue.erase(it);
    queue.push_front(std::move(job));
}

void SortTimer::dropRequestsLocked(QObject *receiver)
{
    queue.erase(std::remove_if(queue.begin(), queue.end(),
                               [&](const Job &j) { return j.receiver == receiver; }),
                queue.end());
    if (runningFor == receiver) {
        abortRunning = true;
        runningFor = nullptr;   // its result must never be delivered
    }
}

void SortTimer::run()
{
    for (;;) {
        Job job;
        {
            std::unique_lock<std::mutex> lock(mutex);
            wake.wait(lock, [this] { return stopping || !queue.empty(); });
            if (stopping) return;
            job = std::move(queue.front());
            queue.pop_front();
            runningFor = job.receiver;
            abortRunning = false;
        }

        const qint64 limit = job.quickPass ? kQuickPassNs : kLimitNs;
        const SortTiming t = measureNow(job.key, job.input, limit, &abortRunning);

        std::lock_guard<std::mutex> lock(mutex);
        const bool aborted = abortRunning || runningFor != job.receiver;
        runningFor = nullptr;
        if (aborted || stopping) continue;
        if (t.timedOut && job.quickPass) {
            // Slow: try again with the full limit after everything else waiting
            job.quickPass = false;
            queue.push_back(std::move(job));
            continue;
        }
        if (cache.size() >= kMaxCacheEntries) cache.clear();
        cache.insert(cacheKey(job.key, job.input), t);
        // Posted while holding the lock, so cancel() in a destructor can't race it
        // A result can still be on its way when a newer request arrives: drop it then
        auto done = std::move(job.done);
        QObject *receiver = job.receiver;
        const quint64 seq = job.seq;
        QMetaObject::invokeMethod(receiver, [this, receiver, seq, done, t] {
            if (isLatest(receiver, seq))
                done(t);
        }, Qt::QueuedConnection);
    }
}

SortTiming SortTimer::measureNow(const QString &key, const QVector<int> &input,
                                 qint64 limitNs, const std::atomic_bool *abort)
{
    SortTiming result;
    std::unique_ptr<Algorithm> algo = AlgorithmRegistry::create(key);
    if (!algo) return result;
    algo->blockSignals(true);   // no highlight bookkeeping while timing

    std::vector<qint64> runs;
    qint64 total = 0;
    QElapsedTimer clock;
    while (int(runs.size()) < kMaxRuns && (runs.empty() || total < kRepeatBudgetNs)) {
        QVector<int> data = input;   // copying is not part of the sort
        data.detach();
        clock.start();
        algo->attach(&data);         // includes setup, e.g. Merge Sort's merge plan
        for (qint64 i = 1; !algo->step(); ++i) {
            if ((i & 4095) == 0) {
                if (abort && *abort) return result;
                if (clock.nsecsElapsed() > limitNs) {
                    result.timedOut = true;
                    result.ms = limitNs / 1e6;
                    return result;
                }
            }
        }
        const qint64 ns = clock.nsecsElapsed();
        runs.push_back(ns);
        total += ns;
    }
    std::nth_element(runs.begin(), runs.begin() + runs.size() / 2, runs.end());
    result.ms = runs[runs.size() / 2] / 1e6;
    return result;
}

QString SortTimer::format(const SortTiming &t)
{
    if (t.timedOut)
        return QString("> %1 s").arg(t.ms / 1000.0, 0, 'f', 0);
    if (t.ms < 1.0)
        return QString("%1 µs").arg(t.ms * 1000.0, 0, 'f', 0);
    if (t.ms < 1000.0)
        return QString("%1 ms").arg(t.ms, 0, 'f', t.ms < 100.0 ? 1 : 0);
    return QString("%1 s").arg(t.ms / 1000.0, 0, 'f', 2);
}
