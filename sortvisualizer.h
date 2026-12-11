#ifndef SORTVISUALIZER_H
#define SORTVISUALIZER_H

#include <QWidget>
#include <QVector>
#include <QColor>
#include <QElapsedTimer>
#include <QString>
#include <QTimer>
#include <QStringList>
#include <memory>
#include <vector>
#include "sorttimer.h"

class Algorithm;
class SoundEngine;

class SortVisualizer : public QWidget
{
    Q_OBJECT
public:
    // Shape of the generated input
    enum class InputPreset { Random, NearlySorted, Reversed, FewUnique, Sorted };

    explicit SortVisualizer(QWidget *parent = nullptr);
    ~SortVisualizer() override;

    static QVector<int> makeInput(int size, InputPreset preset);

    // Creates a new input of 'size' bars and resets the run
    void generateValues(int size, InputPreset preset);
    void setInput(const QVector<int> &input);
    QVector<int> input() const { return baselineValues; }
    void play();
    void pause();
    void stepOnce();   // pause (if running) and perform exactly one algorithm step
    void restart();
    void setStepsPerSecond(double stepsPerSecond);
    void setSoundEnabled(bool enabled);
    void chooseAlgorithm(const QString &name);

    bool isRunning() const { return state == State::Running; }
    bool isFinished() const { return state == State::Verifying || state == State::Done; }
    qint64 operations() const;   // comparisons + array accesses so far
    qint64 comparisons() const;
    qint64 accesses() const;

    // Pace by operations instead of steps, so different algorithms race fairly
    void setPaceByOperations(bool on) { paceByOperations = on; }
    static constexpr double kOperationsPerStep = 4.0;   // operation pacing: ~4 operations per step

    // Let an outside clock drive the steps (a race gives all lanes the same budget)
    void setExternalClock(bool on) { externalClock = on; }
    void advance(double budget);   // spend 'budget' steps/operations now, if running
    void stepBy(double budget);    // manual step of a fixed budget, then pause
    QStringList pseudocode() const;
    QString sortTime() const { return sortTimeText; }   // real sort time, see SortTimer
    bool hasSortTiming() const { return timingKnown; }
    SortTiming sortTiming() const { return timing; }

signals:
    void statsUpdated(qint64 comparisons, qint64 accesses);
    // Real time to sort the input without animation; "measuring…" until known
    void sortTimeChanged(const QString &text);
    void algorithmChanged(const QString &name);
    void runningChanged(bool running);
    void codeLineChanged(int line);   // pseudocode line of the latest step, -1 = none
    // Emitted once the final "is it really sorted?" sweep is done.
    void sortFinished(bool verifiedSorted);

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;

private slots:
    void onTick(); // called by QTimer once per frame

private:
    enum class State { Idle, Running, Paused, Verifying, Done };

    void attachAlgorithm(std::unique_ptr<Algorithm> alg);
    void resetRun();
    void setState(State s);
    void emitStats();
    void runSteps();
    void spendBudget(bool limitFrameTime);
    void startVerification();
    void runVerification();
    void playTouchedTones();
    void requestSortTime();

    QVector<int> values;
    QVector<int> baselineValues;   // the shuffled input, used by Restart
    int maxValue = 1;
    std::unique_ptr<Algorithm> algo;
    QString algoKey;
    QString sortTimeText;
    SortTiming timing;
    bool timingKnown = false;
    QTimer *timer = nullptr;
    SoundEngine *sound = nullptr;

    State state = State::Idle;

    // Indices touched by the most recent algorithm step (highlighted red)
    std::vector<int> touched;

    // Speed: algorithm steps per second, spread over ~60 frames per second
    double stepsPerSecond = 3000.0;
    double stepBudget = 0.0;
    bool paceByOperations = false;
    bool externalClock = false;
    QElapsedTimer frameClock;

    // Verification sweep after the algorithm reports completion
    int verifyIndex = 0;      // bars [0, verifyIndex) are verified (green)
    int verifyFailedAt = -1;  // first index found out of order, or -1
};

#endif // SORTVISUALIZER_H
