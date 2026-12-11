#ifndef RACEVIEW_H
#define RACEVIEW_H

#include <QElapsedTimer>
#include <QWidget>
#include <QVector>

class QComboBox;
class QLabel;
class QTimer;
class SortVisualizer;

// Algorithms racing on the same input. Every lane spends the same number of
// operations (comparisons + array accesses) per second.
class RaceView : public QWidget
{
    Q_OBJECT
public:
    enum class Mode {
        Duel,   // two lanes, each with an algorithm picker
        Grid    // every algorithm (except Bogo Sort) in a compact 3-column grid
    };

    // What decides the winner. Lanes are always paced by operations.
    enum class Metric { Operations, Comparisons, Accesses, SortTime };

    explicit RaceView(Mode mode, QWidget *parent = nullptr);
    void setMetric(Metric metric);

    void setInput(const QVector<int> &input);
    void play();
    void pause();
    void stepOnce();
    void restart();
    void setStepsPerSecond(double stepsPerSecond);
    void setSoundEnabled(bool enabled);   // ignored in Grid mode: 12 lanes would just be noise

    bool isRunning() const;
    QString title() const;   // e.g. "Quick Sort vs Merge Sort"
    QStringList algorithmKeys() const;

signals:
    void runningChanged(bool running);
    void raceFinished(const QString &summary);

private:
    struct Lane {
        QComboBox *combo = nullptr;   // Duel only
        QLabel *name = nullptr;       // Grid only
        QLabel *stats = nullptr;
        QLabel *time = nullptr;       // real sort time
        QLabel *badge = nullptr;
        SortVisualizer *vis = nullptr;
        qint64 comparisons = 0;  // latest counts
        qint64 accesses = 0;
        bool finished = false;
        bool verified = false;
    };
    Mode mode;
    Metric metric = Metric::Operations;
    QVector<Lane> lanes;

    // One clock for all lanes: each tick gives every lane the same budget
    QTimer *clock = nullptr;
    QElapsedTimer frameClock;
    double stepsPerSecond = 3000.0;
    double loadScale = 1.0;   // < 1 when the machine can't keep up: slows all lanes equally
    void onClockTick();

    QWidget *createLane(int index, const QString &key);
    QString laneName(const Lane &lane) const;
    double metricValue(const Lane &lane) const;   // lower is better, inf = timed out
    QString metricText(const Lane &lane) const;
    void updateStatsText(int index);
    void onLaneFinished(int index, bool verified);
    void announceResult();
    void clearResults();
    void setBadge(Lane &lane, const QString &text, const char *color);
    bool allFinished() const;
};

#endif // RACEVIEW_H
