#ifndef SORTVISUALIZER_H
#define SORTVISUALIZER_H

#include <QWidget>
#include <QVector>
#include <QColor>
#include <QElapsedTimer>
#include <QTimer>
#include <QStringList>
#include <memory>
#include <vector>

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

    // Creates a new input of 'size' bars and resets the run
    void generateValues(int size, InputPreset preset);
    void play();
    void pause();
    void stepOnce();   // pause (if running) and perform exactly one algorithm step
    void restart();
    void setStepsPerSecond(double stepsPerSecond);
    void setSoundEnabled(bool enabled);
    void chooseAlgorithm(const QString &name);

    bool isRunning() const { return state == State::Running; }
    QStringList pseudocode() const;
    double elapsedMs() const;

signals:
    void statsUpdated(double elapsedMs, qint64 comparisons, qint64 accesses);
    void algorithmChanged(const QString &name);
    void runningChanged(bool running);
    void codeLineChanged(int line);   // pseudocode line of the latest step, -1 = none
    // Emitted once the final "is it really sorted?" sweep is done.
    void sortFinished(bool verifiedSorted);

protected:
    void paintEvent(QPaintEvent *event) override;

private slots:
    void onTick(); // called by QTimer once per frame

private:
    enum class State { Idle, Running, Paused, Verifying, Done };

    void attachAlgorithm(std::unique_ptr<Algorithm> alg);
    void resetRun();
    void setState(State s);
    void emitStats();
    void runSteps();
    void startVerification();
    void runVerification();
    void playTouchedTones();

    QVector<int> values;
    QVector<int> baselineValues;   // the shuffled input, used by Restart
    int maxValue = 1;
    std::unique_ptr<Algorithm> algo;
    QTimer *timer = nullptr;
    SoundEngine *sound = nullptr;

    State state = State::Idle;

    // Indices touched by the most recent algorithm step (highlighted red)
    std::vector<int> touched;

    // Speed: algorithm steps per second, spread over ~60 frames per second
    double stepsPerSecond = 3000.0;
    double stepBudget = 0.0;
    QElapsedTimer frameClock;

    // Elapsed (wall-clock) time while running
    QElapsedTimer elapsed;
    double pausedElapsedMs = 0.0;

    // Verification sweep after the algorithm reports completion
    int verifyIndex = 0;      // bars [0, verifyIndex) are verified (green)
    int verifyFailedAt = -1;  // first index found out of order, or -1
};

#endif // SORTVISUALIZER_H
