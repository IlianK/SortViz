#include "raceview.h"
#include "sortvisualizer.h"
#include "algorithms/algorithmregistry.h"

#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPainter>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <limits>

namespace {
const char *kBadgeStyle = "padding: 2px 10px; border-radius: 9px; font-weight: bold; color: white; background: %1;";
const char *kSmallBadgeStyle = "padding: 1px 6px; border-radius: 8px; font-weight: bold; color: white; background: %1;";
const char *kWinColor = "#2f9e5b";
const char *kLoseColor = "#5a6070";
const char *kDoneColor = "#4e6ef2";
const char *kErrorColor = "#d9822b";

// Same order as the sidebar: basic sorts first, then the advanced ones
const QStringList kGridKeys = {
    "SelectionSort", "InsertionSort", "BubbleSort",
    "GnomeSort", "CocktailShakerSort", "ShellSort",
    "QuickSort", "MergeSort", "HeapSort",
    "BitonicSort", "RadixSortLSD", "RadixSortMSD"};
constexpr int kGridColumns = 3;

// Label that shrinks with "…" instead of pushing its neighbours
class ElidedLabel : public QLabel
{
public:
    using QLabel::QLabel;
    QSize minimumSizeHint() const override { return QSize(0, QLabel::minimumSizeHint().height()); }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setPen(palette().color(QPalette::WindowText));
        p.drawText(rect(), Qt::AlignLeft | Qt::AlignVCenter,
                   fontMetrics().elidedText(text(), Qt::ElideRight, width()));
    }
};

// "+0.3%", "+56%": one decimal only where it matters
QString percentMore(double value, double best)
{
    const double more = 100.0 * (value - best) / best;
    return QString("+%1%").arg(more, 0, 'f', more < 10.0 ? 1 : 0);
}

// Word used in badges like "+56% comparisons"
QString metricWord(RaceView::Metric m)
{
    switch (m) {
    case RaceView::Metric::Operations:  return "operations";
    case RaceView::Metric::Comparisons: return "comparisons";
    case RaceView::Metric::Accesses:    return "accesses";
    case RaceView::Metric::SortTime:    return "slower";
    }
    return QString();
}
}

RaceView::RaceView(Mode raceMode, QWidget *parent)
    : QWidget(parent)
    , mode(raceMode)
{
    clock = new QTimer(this);
    clock->setTimerType(Qt::PreciseTimer);
    clock->setInterval(16);
    connect(clock, &QTimer::timeout, this, &RaceView::onClockTick);

    if (mode == Mode::Duel) {
        lanes.resize(2);
        auto *layout = new QHBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(10);
        layout->addWidget(createLane(0, "QuickSort"));
        layout->addWidget(createLane(1, "MergeSort"));
    } else {
        lanes.resize(kGridKeys.size());
        auto *grid = new QGridLayout(this);
        grid->setContentsMargins(0, 0, 0, 0);
        grid->setHorizontalSpacing(10);
        grid->setVerticalSpacing(6);
        for (int i = 0; i < kGridKeys.size(); ++i)
            grid->addWidget(createLane(i, kGridKeys[i]), i / kGridColumns, i % kGridColumns);
        for (int c = 0; c < kGridColumns; ++c)
            grid->setColumnStretch(c, 1);
        for (int r = 0; r < grid->rowCount(); ++r)
            grid->setRowStretch(r, 1);
    }
    setInput(lanes[0].vis->input());
}

QWidget *RaceView::createLane(int index, const QString &key)
{
    Lane &lane = lanes[index];
    auto *box = new QWidget(this);
    if (mode == Mode::Grid)
        box->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);   // equal columns
    auto *v = new QVBoxLayout(box);
    v->setContentsMargins(0, 0, 0, 0);
    v->setSpacing(mode == Mode::Grid ? 2 : 4);

    auto *header = new QHBoxLayout;
    header->setSpacing(8);
    if (mode == Mode::Duel) {
        lane.combo = new QComboBox(box);
        for (const QString &k : AlgorithmRegistry::keys())
            if (k != "BogoSort")   // practically never finishes, so a race would never end
                lane.combo->addItem(AlgorithmRegistry::displayName(k), k);
        lane.combo->setCurrentIndex(lane.combo->findData(key));
        header->addWidget(lane.combo);
    } else {
        // Short title ("Cocktail Shaker") so small lanes don't overflow
        const QString full = AlgorithmRegistry::displayName(key);
        lane.name = new ElidedLabel(QString(full).replace(" Sort", ""), box);
        lane.name->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        lane.name->setToolTip(full);
        QFont f = lane.name->font();
        f.setBold(true);
        lane.name->setFont(f);
        header->addWidget(lane.name, 1);
    }
    header->addStretch();

    lane.stats = new QLabel(box);
    lane.time = new QLabel(box);
    lane.time->setToolTip("Real time to sort this input without animation");
    lane.badge = new QLabel(box);
    lane.badge->hide();

    if (mode == Mode::Duel) {
        header->addWidget(lane.time);
        header->addWidget(lane.badge);
        v->addLayout(header);
        v->addWidget(lane.stats);
    } else {
        // Compact: name and badge, then operations and sort time in small grey text
        header->addWidget(lane.badge);
        v->addLayout(header);
        auto *info = new QHBoxLayout;
        for (QLabel *l : {lane.stats, lane.time}) {
            QFont f = l->font();
            f.setPointSizeF(f.pointSizeF() * 0.9);
            l->setFont(f);
            l->setStyleSheet("color: #a0a6b4;");
        }
        info->addWidget(lane.stats);
        info->addStretch();
        info->addWidget(lane.time);
        v->addLayout(info);
    }

    lane.vis = new SortVisualizer(box);
    lane.vis->setPaceByOperations(true);
    lane.vis->setExternalClock(true);
    lane.vis->chooseAlgorithm(key);
    v->addWidget(lane.vis, 1);

    connect(lane.vis, &SortVisualizer::sortTimeChanged, this, [this, index](const QString &text) {
        lanes[index].time->setText("Sort time: " + text);
        if (metric == Metric::SortTime && allFinished())
            announceResult();   // the result was waiting for this timing
    });
    lane.time->setText("Sort time: " + lane.vis->sortTime());
    connect(lane.vis, &SortVisualizer::statsUpdated, this, [this, index](qint64 c, qint64 a) {
        lanes[index].comparisons = c;
        lanes[index].accesses = a;
        updateStatsText(index);
    });
    connect(lane.vis, &SortVisualizer::sortFinished, this, [this, index](bool ok) { onLaneFinished(index, ok); });
    connect(lane.vis, &SortVisualizer::runningChanged, this, [this] { emit runningChanged(isRunning()); });
    if (lane.combo) {
        connect(lane.combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, index] {
            lanes[index].vis->chooseAlgorithm(lanes[index].combo->currentData().toString());
            restart();   // a fair race needs both lanes to start together
        });
    }
    return box;
}

void RaceView::updateStatsText(int index)
{
    const Lane &l = lanes[index];
    const QLocale loc;
    if (mode == Mode::Duel) {
        l.stats->setText(QString("Operations: %1   (%2 comparisons, %3 accesses)")
                             .arg(loc.toString(l.comparisons + l.accesses),
                                  loc.toString(l.comparisons), loc.toString(l.accesses)));
        return;
    }
    // Grid: show the count that decides the race (operations when ranking by time)
    switch (metric) {
    case Metric::Comparisons: l.stats->setText(loc.toString(l.comparisons) + " comparisons"); break;
    case Metric::Accesses:    l.stats->setText(loc.toString(l.accesses) + " accesses"); break;
    default:                  l.stats->setText(loc.toString(l.comparisons + l.accesses) + " ops"); break;
    }
}

void RaceView::setMetric(Metric m)
{
    metric = m;
    for (int i = 0; i < lanes.size(); ++i)
        updateStatsText(i);
    if (allFinished())
        announceResult();   // re-rank the finished race
}

double RaceView::metricValue(const Lane &l) const
{
    switch (metric) {
    case Metric::Operations:  return double(l.comparisons + l.accesses);
    case Metric::Comparisons: return double(l.comparisons);
    case Metric::Accesses:    return double(l.accesses);
    case Metric::SortTime: {
        const SortTiming t = l.vis->sortTiming();
        return t.timedOut ? std::numeric_limits<double>::infinity() : t.ms;
    }
    }
    return 0.0;
}

QString RaceView::metricText(const Lane &l) const
{
    if (metric == Metric::SortTime)
        return SortTimer::format(l.vis->sortTiming());
    return QLocale().toString(qint64(metricValue(l)));
}

QString RaceView::laneName(const Lane &lane) const
{
    return lane.combo ? lane.combo->currentText() : lane.name->toolTip();
}

void RaceView::setInput(const QVector<int> &input)
{
    for (Lane &l : lanes)
        l.vis->setInput(input);
    clearResults();
}

void RaceView::play()
{
    if (allFinished())
        restart();   // replay the same race
    for (Lane &l : lanes)
        if (!l.vis->isFinished())
            l.vis->play();
    frameClock.start();
    clock->start();
}

void RaceView::pause()
{
    clock->stop();
    for (Lane &l : lanes)
        l.vis->pause();
}

void RaceView::onClockTick()
{
    const double dtMs = qMin<double>(frameClock.restart(), 100.0);
    const double budget = stepsPerSecond * SortVisualizer::kOperationsPerStep * dtMs / 1000.0 * loadScale;

    QElapsedTimer work;
    work.start();
    bool anyRunning = false;
    for (Lane &l : lanes) {
        if (!l.vis->isRunning()) continue;
        l.vis->advance(budget);
        anyRunning = true;
    }
    if (!anyRunning) {
        clock->stop();
        return;
    }

    // Keep the UI responsive by slowing every lane by the same factor
    const qint64 ms = work.elapsed();
    if (ms > 12)
        loadScale = qMax(0.01, loadScale * 0.8);
    else if (ms < 8 && loadScale < 1.0)
        loadScale = qMin(1.0, loadScale * 1.1);
}

// Every lane gets the same small operation budget, so stepping stays fair
void RaceView::stepOnce()
{
    clock->stop();
    for (Lane &l : lanes)
        l.vis->stepBy(SortVisualizer::kOperationsPerStep);
}

void RaceView::restart()
{
    clock->stop();
    loadScale = 1.0;
    for (Lane &l : lanes)
        l.vis->restart();
    clearResults();
}

void RaceView::setStepsPerSecond(double sps)
{
    stepsPerSecond = qMax(1.0, sps);
    loadScale = 1.0;
}

void RaceView::setSoundEnabled(bool enabled)
{
    if (mode == Mode::Grid) return;
    for (Lane &l : lanes)
        l.vis->setSoundEnabled(enabled);
}

bool RaceView::isRunning() const
{
    for (const Lane &l : lanes)
        if (l.vis->isRunning())
            return true;
    return false;
}

QStringList RaceView::algorithmKeys() const
{
    if (mode == Mode::Grid)
        return kGridKeys;
    QStringList keys;
    for (const Lane &l : lanes)
        keys << l.combo->currentData().toString();
    return keys;
}

QString RaceView::title() const
{
    if (mode == Mode::Grid)
        return QString("all %1 algorithms").arg(lanes.size());
    return laneName(lanes[0]) + " vs " + laneName(lanes[1]);
}

bool RaceView::allFinished() const
{
    for (const Lane &l : lanes)
        if (!l.finished)
            return false;
    return true;
}

void RaceView::clearResults()
{
    for (Lane &l : lanes) {
        l.finished = false;
        l.verified = false;
        l.badge->hide();
    }
}

void RaceView::setBadge(Lane &lane, const QString &text, const char *color)
{
    // Style first, so the size fits the text
    lane.badge->setStyleSheet(QString(mode == Mode::Grid ? kSmallBadgeStyle : kBadgeStyle).arg(color));
    lane.badge->setText(text);
    lane.badge->setMinimumWidth(lane.badge->sizeHint().width());
    lane.badge->show();
}

void RaceView::onLaneFinished(int index, bool verified)
{
    Lane &lane = lanes[index];
    lane.finished = true;
    lane.verified = verified;
    if (verified)
        setBadge(lane, mode == Mode::Grid ? "✓" : "Finished", kDoneColor);
    else
        setBadge(lane, "Not sorted!", kErrorColor);
    if (allFinished())
        announceResult();
}

// Rank correctly sorted lanes by the chosen metric, lower is better (equal values share a rank)
void RaceView::announceResult()
{
    if (metric == Metric::SortTime)
        for (const Lane &l : lanes)
            if (l.verified && !l.vis->hasSortTiming())
                return;   // called again once the timing arrives

    QVector<Lane *> ranked;
    for (Lane &l : lanes)
        if (l.verified) ranked << &l;
    if (ranked.isEmpty()) return;
    std::stable_sort(ranked.begin(), ranked.end(),
                     [this](const Lane *a, const Lane *b) { return metricValue(*a) < metricValue(*b); });

    const double best = metricValue(*ranked.first());
    int winners = 0;
    for (const Lane *l : ranked)
        if (metricValue(*l) == best) ++winners;

    QStringList parts;
    for (Lane *l : ranked) {
        const double value = metricValue(*l);
        const int rank = 1 + int(std::count_if(ranked.cbegin(), ranked.cend(),
                                               [&](const Lane *o) { return metricValue(*o) < value; }));
        // How far behind: percent, or the plain difference when the best is 0 (Radix: 0 comparisons)
        QString behind;
        if (std::isinf(value))
            behind = metricText(*l);
        else if (best > 0)
            behind = percentMore(value, best);
        else
            behind = "+" + QLocale().toString(qint64(value));

        if (mode == Mode::Grid) {
            setBadge(*l, rank == 1 ? "#1" : QString("#%1 %2").arg(rank).arg(behind),
                     rank == 1 ? kWinColor : kLoseColor);
        } else if (rank == 1) {
            setBadge(*l, winners > 1 ? "Tie" : "Winner", kWinColor);
        } else {
            setBadge(*l, std::isinf(value) ? behind : behind + " " + metricWord(metric), kLoseColor);
        }
        parts << QString("%1: %2").arg(laneName(*l), metricText(*l));
    }

    const QString what = metric == Metric::Operations  ? "operations"
                       : metric == Metric::Comparisons ? "comparisons"
                       : metric == Metric::Accesses    ? "array accesses"
                                                       : "sort time";
    const QString unit = metric == Metric::SortTime ? QString() : " " + what;
    QStringList winnerNames;
    for (const Lane *l : ranked)
        if (metricValue(*l) == best) winnerNames << laneName(*l);
    QString lead = winners > 1
        ? QString("Tie: %1").arg(winnerNames.join(" and "))
        : winnerNames.first() + " wins";
    if (mode == Mode::Grid)
        lead += QString(" with %1%2, %3 is last with %4%2")
                    .arg(metricText(*ranked.first()), unit, laneName(*ranked.last()), metricText(*ranked.last()));
    emit raceFinished(mode == Mode::Grid ? lead
                                         : QString("%1 — %2: %3").arg(lead, what, parts.join(", ")));
}
