#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QHash>
#include "sortvisualizer.h"

class CodeDrawer;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onPlayClicked();
    void onPauseClicked();
    void onStepClicked();
    void onShuffleClicked();
    void onRestartClicked();

    void onAlgorithmButtonClicked();

    void onBarsSpinChanged(int value);
    void onInputPresetChanged(int index);

    void onSpeedChanged(int value);

private:
    Ui::MainWindow *ui = nullptr;
    SortVisualizer *visualizer = nullptr;
    CodeDrawer *codeDrawer = nullptr;

    QHash<QPushButton*, QString> algorithmKeys;  // button -> algorithm factory key
    QPushButton *currentAlgorithmButton = nullptr;

    void connectUi();
    void regenerateInput();
    SortVisualizer::InputPreset currentPreset() const;
    void selectAlgorithmButton(QPushButton *button);
    void updateStatsLabels(double elapsedMs, qint64 comparisons, qint64 accesses);
    void updateRunningState(bool running);
};

#endif // MAINWINDOW_H
