#include "sortvisualizer.h"
#include "algorithms/algorithm.h"
#include "algorithms/algorithmregistry.h"
#include "algorithms/bubblesort.h"
#include "soundengine.h"
#include "sorttimer.h"

#include <QPainter>
#include <algorithm>
#include <QRandomGenerator>
#include <QtMath>
#include <QMessageBox>

namespace {
constexpr int kFrameMs = 16;                 // ~60 FPS
constexpr qint64 kMaxStepTimePerFrameNs = 12'000'000; // keep the UI responsive
constexpr int kTopMargin = 8;

const QColor kBackground(30, 32, 40);
const QColor kBar(78, 130, 245);
const QColor kTouched(235, 80, 80);
const QColor kVerified(70, 200, 110);
const QColor kFailed(255, 170, 0);
}

SortVisualizer::SortVisualizer(QWidget *parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_OpaquePaintEvent);   // we paint every pixel ourselves
    setMinimumSize(200, 150);

    timer = new QTimer(this);
    timer->setTimerType(Qt::PreciseTimer);
    timer->setInterval(kFrameMs);
    connect(timer, &QTimer::timeout, this, &SortVisualizer::onTick);

    sound = new SoundEngine(this);

    generateValues(150, InputPreset::Random);
    chooseAlgorithm("BubbleSort");
}

SortVisualizer::~SortVisualizer()
{
    SortTimer::instance().cancel(this);
    if (timer) timer->stop();
}

void SortVisualizer::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    SortTimer::instance().prioritize(this);   // became visible: time it next
}

void SortVisualizer::requestSortTime()
{
    if (!algo) return;
    timingKnown = false;
    sortTimeText = QString::fromUtf8("measuring…");
    emit sortTimeChanged(sortTimeText);
    SortTimer::instance().measure(this, algoKey, baselineValues, [this](SortTiming t) {
        timing = t;
        timingKnown = true;
        sortTimeText = SortTimer::format(t);
        emit sortTimeChanged(sortTimeText);
    }, isVisible());   // what's on screen is timed first
}

QVector<int> SortVisualizer::makeInput(int size, InputPreset preset)
{
    if (size <= 0) size = 150;
    QRandomGenerator *rng = QRandomGenerator::global();

    QVector<int> values(size);
    for (int i = 0; i < size; ++i)
        values[i] = i + 1;

    auto shuffle = [&] {   // Fisher–Yates
        for (int i = size - 1; i > 0; --i)
            qSwap(values[i], values[rng->bounded(i + 1)]);
    };

    switch (preset) {
    case InputPreset::Random:
        shuffle();
        break;
    case InputPreset::NearlySorted: {
        // Sorted, then ~5% of the elements swapped with a close neighbour
        const int swaps = qMax(1, size / 20);
        const int reach = qMax(2, size / 50);
        for (int s = 0; s < swaps && size > 1; ++s) {
            const int i = rng->bounded(size);
            const int j = qBound(0, i + rng->bounded(-reach, reach + 1), size - 1);
            qSwap(values[i], values[j]);
        }
        break;
    }
    case InputPreset::Reversed:
        std::reverse(values.begin(), values.end());
        break;
    case InputPreset::FewUnique: {
        // Only 8 distinct heights, evenly spaced, in random order
        const int distinct = qMin(8, size);
        for (int i = 0; i < size; ++i)
            values[i] = int(qint64(i % distinct + 1) * size / distinct);
        shuffle();
        break;
    }
    case InputPreset::Sorted:
        break;
    }

    return values;
}

void SortVisualizer::generateValues(int size, InputPreset preset)
{
    setInput(makeInput(size, preset));
}

void SortVisualizer::setInput(const QVector<int> &input)
{
    baselineValues = input;
    maxValue = input.isEmpty() ? 1 : qMax(1, *std::max_element(input.cbegin(), input.cend()));
    restart();
    requestSortTime();
}

qint64 SortVisualizer::operations() const
{
    return comparisons() + accesses();
}

qint64 SortVisualizer::comparisons() const
{
    return algo ? algo->comparisons() : 0;
}

qint64 SortVisualizer::accesses() const
{
    return algo ? algo->accesses() : 0;
}

void SortVisualizer::play()
{
    if (!algo || state == State::Running) return;

    // Pressing Play on a finished run replays the same input from the start
    if (state == State::Verifying || state == State::Done)
        restart();

    stepBudget = 0.0;
    frameClock.start();
    setState(State::Running);
    timer->start();
}

void SortVisualizer::pause()
{
    if (state != State::Running) return;
    timer->stop();
    setState(State::Paused);
    emitStats();
}

void SortVisualizer::stepOnce()
{
    if (!algo) return;
    if (state == State::Running)
        pause();
    if (state == State::Verifying || state == State::Done)
        return;   // nothing left to step

    touched.clear();
    const bool done = algo->step();
    playTouchedTones();
    if (done)
        startVerification();
    else
        setState(State::Paused);

    emitStats();
    update();
}

void SortVisualizer::restart()
{
    values = baselineValues;
    if (algo)
        algo->attach(&values);   // attach() also resets the algorithm
    resetRun();
}

void SortVisualizer::resetRun()
{
    if (timer) timer->stop();
    stepBudget = 0.0;
    touched.clear();
    verifyIndex = 0;
    verifyFailedAt = -1;
    setState(State::Idle);
    emitStats();
    update();
}

void SortVisualizer::setState(State s)
{
    const bool wasRunning = (state == State::Running);
    state = s;
    if (wasRunning != (state == State::Running))
        emit runningChanged(state == State::Running);
}

void SortVisualizer::setSoundEnabled(bool enabled)
{
    sound->setEnabled(enabled);
}

// One tone per distinct bar touched by the latest step (at most two)
void SortVisualizer::playTouchedTones()
{
    int played = -1;
    for (int i : touched) {
        if (i < 0 || i >= values.size() || i == played) continue;
        sound->playValue(values[i], maxValue);
        if (played >= 0) break;
        played = i;
    }
}

void SortVisualizer::setStepsPerSecond(double sps)
{
    stepsPerSecond = qMax(1.0, sps);
}

void SortVisualizer::chooseAlgorithm(const QString &name)
{
    algoKey = name.trimmed();
    std::unique_ptr<Algorithm> next = AlgorithmRegistry::create(algoKey);
    if (!next) {
        algoKey = "BubbleSort";
        QMessageBox::warning(this,
                             "Unknown Algorithm",
                             QString("The algorithm \"%1\" is not available.\n"
                                     "Falling back to BubbleSort.").arg(name));
        next = std::make_unique<BubbleSort>();
    }

    attachAlgorithm(std::move(next));
    emit algorithmChanged(algo->name());
}

void SortVisualizer::attachAlgorithm(std::unique_ptr<Algorithm> alg)
{
    algo = std::move(alg);
    connect(algo.get(), &Algorithm::indicesTouched, this, [this](int a, int b) {
        if (a >= 0) touched.push_back(a);
        if (b >= 0) touched.push_back(b);
    });

    // Every algorithm starts from the same shuffled input, so runs can be compared
    restart();
    requestSortTime();
}

void SortVisualizer::onTick()
{
    if (state == State::Running)
        runSteps();
    else if (state == State::Verifying)
        runVerification();
    else
        timer->stop();
}

void SortVisualizer::runSteps()
{
    if (!algo || externalClock) return;

    // Budget since the last frame, in steps or (when racing) in operations
    const double dtMs = qMin<double>(frameClock.restart(), 100.0);
    const double rate = paceByOperations ? stepsPerSecond * kOperationsPerStep : stepsPerSecond;
    stepBudget += rate * dtMs / 1000.0;
    spendBudget(true);
}

void SortVisualizer::advance(double budget)
{
    if (!algo || state != State::Running) return;
    stepBudget += budget;
    spendBudget(false);   // the race clock keeps the frame time in check
}

void SortVisualizer::stepBy(double budget)
{
    if (!algo) return;
    if (state == State::Running)
        pause();
    if (isFinished()) return;
    setState(State::Paused);
    stepBudget = budget;
    spendBudget(false);
}

void SortVisualizer::spendBudget(bool limitFrameTime)
{
    if (stepBudget < 1.0) return;

    QElapsedTimer frameWork;
    frameWork.start();

    bool done = false;
    for (qint64 s = 1; stepBudget >= 1.0; ++s) {
        touched.clear();             // only highlight the latest step
        const qint64 before = operations();
        done = algo->step();
        // Steps that only move internal state (no comparison or access) are free
        stepBudget -= paceByOperations ? double(operations() - before) : 1.0;
        if (done) break;
        if (limitFrameTime && (s & 63) == 0 && frameWork.nsecsElapsed() > kMaxStepTimePerFrameNs) {
            stepBudget = 0.0;        // can't keep up: drop the backlog
            break;
        }
    }

    playTouchedTones();

    if (done)
        startVerification();

    emitStats();
    update();
}

void SortVisualizer::startVerification()
{
    touched.clear();
    verifyIndex = 0;
    verifyFailedAt = -1;
    setState(State::Verifying);
    if (!timer->isActive())
        timer->start();   // the sweep is animated by onTick()
}

void SortVisualizer::runVerification()
{
    // Sweep left-to-right in ~0.5 s, checking every adjacent pair
    const int n = values.size();
    const int perFrame = qMax(1, n / 30);
    const int end = qMin(n, verifyIndex + perFrame);

    for (; verifyIndex < end; ++verifyIndex) {
        if (verifyIndex > 0 && values[verifyIndex - 1] > values[verifyIndex]) {
            verifyFailedAt = verifyIndex;
            break;
        }
    }
    if (verifyFailedAt < 0 && verifyIndex > 0)
        sound->playValue(values[verifyIndex - 1], maxValue);   // rising sweep

    if (verifyFailedAt >= 0 || verifyIndex >= n) {
        timer->stop();
        setState(State::Done);
        emit sortFinished(verifyFailedAt < 0);
    }
    update();
}

QStringList SortVisualizer::pseudocode() const
{
    return algo ? algo->pseudocode() : QStringList();
}

void SortVisualizer::emitStats()
{
    emit codeLineChanged(algo ? algo->currentLine() : -1);
    emit statsUpdated(algo ? algo->comparisons() : 0,
                      algo ? algo->accesses() : 0);
}

void SortVisualizer::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), kBackground);

    const int n = values.size();
    if (n == 0) return;

    const int w = width();
    const int h = height();
    const int usableH = qMax(1, h - kTopMargin);

    // Bar i covers [i*w/n, (i+1)*w/n), at least 1px wide
    const qreal pxPerBar = qreal(w) / n;
    const int gap = pxPerBar >= 4.0 ? 1 : 0;

    auto barRect = [&](int i) {
        const int x0 = int(i * pxPerBar);
        const int x1 = qMax(x0 + 1, int((i + 1) * pxPerBar));
        const int bh = qMax(1, int(qint64(values[i]) * usableH / maxValue));
        return QRect(x0, h - bh, qMax(1, x1 - x0 - gap), bh);
    };

    // Highlights are at least 3px wide so they stay visible with thin bars
    auto highlightRect = [&](int i) {
        QRect r = barRect(i);
        if (r.width() < 3) {
            const int cx = r.center().x();
            r.setLeft(cx - 1);
            r.setRight(cx + 1);
        }
        return r;
    };

    const bool verifying = (state == State::Verifying || state == State::Done);
    if (n <= w) {
        for (int i = 0; i < n; ++i)
            p.fillRect(barRect(i), verifying && i < verifyIndex ? kVerified : kBar);
    } else {
        // More bars than pixels: one line per column showing its tallest bar (same look, w draws instead of n).
        // Bar i lands in column i*w/n, so column x holds bars [ceil(x*n/w), ceil((x+1)*n/w))
        auto firstBar = [&](int x) { return int((qint64(x) * n + w - 1) / w); };
        for (int x = 0; x < w; ++x) {
            const int i0 = firstBar(x);
            const int i1 = qMin(n, firstBar(x + 1));
            if (i0 >= i1) continue;
            int tallest = values[i0];
            for (int i = i0 + 1; i < i1; ++i)
                tallest = qMax(tallest, values[i]);
            const int bh = qMax(1, int(qint64(tallest) * usableH / maxValue));
            p.fillRect(x, h - bh, 1, bh, verifying && i0 < verifyIndex ? kVerified : kBar);
        }
    }

    // Highlights are drawn last so they stay visible when bars overlap
    for (int i : touched)
        if (i >= 0 && i < n)
            p.fillRect(highlightRect(i), kTouched);

    if (verifyFailedAt >= 0 && verifyFailedAt < n) {
        p.fillRect(highlightRect(verifyFailedAt - 1), kFailed);
        p.fillRect(highlightRect(verifyFailedAt), kFailed);
    }
}
