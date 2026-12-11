#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "soundengine.h"
#include "codedrawer.h"
#include <QVBoxLayout>
#include <QSpinBox>
#include <QSlider>
#include <QComboBox>
#include <QCheckBox>
#include <iterator>
#include <QLabel>
#include <QLocale>
#include <QStatusBar>
#include <QtMath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    visualizer = new SortVisualizer(this);
    auto *layout = new QVBoxLayout(ui->pageVisualizer);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(visualizer);
    codeDrawer = new CodeDrawer(ui->pageVisualizer);   // overlays the bars, not in the layout

    ui->visualizerWidget->setCurrentWidget(ui->pageVisualizer);

    connectUi();

    onSpeedChanged(ui->speedSlider->value());
    regenerateInput();
    selectAlgorithmButton(ui->bubbleSortButton);   // matches the visualizer's default
    visualizer->chooseAlgorithm(algorithmKeys.value(ui->bubbleSortButton));
    updateRunningState(false);
}

MainWindow::~MainWindow()
{
    if (visualizer)
        visualizer->pause();  // stop the animation timer cleanly
    delete ui;
}

void MainWindow::connectUi()
{
    connect(ui->playButton,   &QPushButton::clicked, this, &MainWindow::onPlayClicked);
    connect(ui->pauseButton,  &QPushButton::clicked, this, &MainWindow::onPauseClicked);
    connect(ui->stepButton,   &QPushButton::clicked, this, &MainWindow::onStepClicked);
    connect(ui->shuffleButton,&QPushButton::clicked, this, &MainWindow::onShuffleClicked);
    connect(ui->restartButton,&QPushButton::clicked, this, &MainWindow::onRestartClicked);

    connect(ui->barsSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onBarsSpinChanged);

    connect(ui->inputComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onInputPresetChanged);

    connect(ui->speedSlider, &QSlider::valueChanged, this, &MainWindow::onSpeedChanged);

    if (SoundEngine::isAvailable()) {
        connect(ui->soundCheckBox, &QCheckBox::toggled, visualizer, &SortVisualizer::setSoundEnabled);
    } else {
        ui->soundCheckBox->setEnabled(false);
        ui->soundCheckBox->setToolTip("Sound is unavailable: built without Qt Multimedia");
    }

    connect(visualizer, &SortVisualizer::statsUpdated, this, &MainWindow::updateStatsLabels);
    connect(visualizer, &SortVisualizer::runningChanged, this, &MainWindow::updateRunningState);
    connect(visualizer, &SortVisualizer::codeLineChanged, codeDrawer, &CodeDrawer::setCurrentLine);
    connect(visualizer, &SortVisualizer::algorithmChanged, this, [this] {
        codeDrawer->setCode(currentAlgorithmButton ? currentAlgorithmButton->text() : QString(),
                            visualizer->pseudocode());
    });
    connect(visualizer, &SortVisualizer::sortFinished, this, [this](bool ok) {
        const QString name = currentAlgorithmButton ? currentAlgorithmButton->text() : QString();
        if (ok)
            statusBar()->showMessage(QString("%1 finished — result verified sorted ✓").arg(name));
        else
            statusBar()->showMessage(QString("%1 finished — but the result is NOT sorted (highlighted in orange)").arg(name));
    });

    // Button -> algorithm key in AlgorithmRegistry
    algorithmKeys = {
        {ui->selectionSortButton,      "SelectionSort"},
        {ui->insertionSortButton,      "InsertionSort"},
        {ui->bubbleSortButton,         "BubbleSort"},
        {ui->gnomeSortButton,          "GnomeSort"},
        {ui->cocktailShakerSortButton, "CocktailShakerSort"},
        {ui->shellSortButton,          "ShellSort"},
        {ui->quickSortButton,          "QuickSort"},
        {ui->mergeSortButton,          "MergeSort"},
        {ui->heapSortButton,           "HeapSort"},
        {ui->bitonicSortButton,        "BitonicSort"},
        {ui->radixSortLsdButton,       "RadixSortLSD"},
        {ui->radixSortMsdButton,       "RadixSortMSD"},
        {ui->bogoSortButton,           "BogoSort"},
    };
    for (auto it = algorithmKeys.cbegin(); it != algorithmKeys.cend(); ++it)
        connect(it.key(), &QPushButton::clicked, this, &MainWindow::onAlgorithmButtonClicked);
}

void MainWindow::onPlayClicked()
{
    statusBar()->showMessage(QString("Sorting with %1…").arg(currentAlgorithmButton->text()));
    visualizer->play();
}
void MainWindow::onPauseClicked()
{
    visualizer->pause();
    statusBar()->showMessage("Paused");
}
void MainWindow::onStepClicked()
{
    visualizer->stepOnce();
    if (!visualizer->isRunning())
        statusBar()->showMessage(QString("%1 — single step (press Play to continue)")
                                     .arg(currentAlgorithmButton->text()));
}
void MainWindow::onShuffleClicked()
{
    regenerateInput();
}
void MainWindow::onRestartClicked()
{
    visualizer->restart();
    statusBar()->clearMessage();
}

void MainWindow::onBarsSpinChanged(int value)
{
    Q_UNUSED(value);
    regenerateInput();
}

void MainWindow::onInputPresetChanged(int)
{
    regenerateInput();
}

void MainWindow::regenerateInput()
{
    visualizer->generateValues(ui->barsSpinBox->value(), currentPreset());
    statusBar()->clearMessage();
}

// Order matches the items of inputComboBox in mainwindow.ui
SortVisualizer::InputPreset MainWindow::currentPreset() const
{
    using P = SortVisualizer::InputPreset;
    static const P presets[] = {P::Random, P::NearlySorted, P::Reversed, P::FewUnique, P::Sorted};
    const int i = ui->inputComboBox->currentIndex();
    return (i >= 0 && i < int(std::size(presets))) ? presets[i] : P::Random;
}

// Speed slider: 0..100 mapped exponentially to 5 .. 500'000 steps per second
void MainWindow::onSpeedChanged(int value)
{
    const double t = value / 100.0;
    const double stepsPerSecond = 5.0 * qPow(100000.0, t);
    visualizer->setStepsPerSecond(stepsPerSecond);
    ui->speedSlider->setToolTip(QString("Animation speed: %1 steps/s")
                                    .arg(QLocale().toString(qRound64(stepsPerSecond))));
}

void MainWindow::onAlgorithmButtonClicked()
{
    auto *button = qobject_cast<QPushButton*>(sender());
    if (!button || !algorithmKeys.contains(button)) return;

    selectAlgorithmButton(button);

    visualizer->chooseAlgorithm(algorithmKeys.value(button));
    statusBar()->clearMessage();
}

void MainWindow::selectAlgorithmButton(QPushButton *button)
{
    if (currentAlgorithmButton) currentAlgorithmButton->setStyleSheet("");

    button->setStyleSheet("background-color: #4e6ef2; color: white; font-weight: bold;");
    currentAlgorithmButton = button;
}

void MainWindow::updateStatsLabels(double elapsedMs, qint64 comparisons, qint64 accesses)
{
    const QLocale locale;
    const QString time = elapsedMs < 1000.0
        ? QString("%1 ms").arg(elapsedMs, 0, 'f', 0)
        : QString("%1 s").arg(elapsedMs / 1000.0, 0, 'f', 2);
    ui->timeValueLabel->setText(QString("Time: %1").arg(time));
    ui->comparisonValueLabel->setText(QString("Comparisons: %1").arg(locale.toString(comparisons)));
    ui->accessValueLabel->setText(QString("Array Accesses: %1").arg(locale.toString(accesses)));
}

void MainWindow::updateRunningState(bool running)
{
    ui->playButton->setEnabled(!running);
    ui->pauseButton->setEnabled(running);
}
