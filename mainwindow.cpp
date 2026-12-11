#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "soundengine.h"
#include "codedrawer.h"
#include "raceview.h"
#include "algorithms/algorithmregistry.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSpinBox>
#include <QSlider>
#include <QComboBox>
#include <QCheckBox>
#include <iterator>
#include <QLabel>
#include <QLocale>
#include <QSignalBlocker>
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

    raceView = new RaceView(RaceView::Mode::Duel, this);
    compareView = new RaceView(RaceView::Mode::Grid, this);
    ui->visualizerWidget->addWidget(raceView);
    ui->visualizerWidget->addWidget(compareView);

    // "Winner by" picker next to Sound; both race views share the choice
    winnerByWidget = new QWidget(this);
    auto *winnerLayout = new QHBoxLayout(winnerByWidget);
    winnerLayout->setContentsMargins(12, 0, 0, 0);
    winnerLayout->addWidget(new QLabel("Winner by", winnerByWidget));
    auto *winnerBy = new QComboBox(winnerByWidget);
    winnerBy->setObjectName("winnerByComboBox");
    winnerBy->addItem("Operations", int(RaceView::Metric::Operations));
    winnerBy->addItem("Comparisons", int(RaceView::Metric::Comparisons));
    winnerBy->addItem("Array accesses", int(RaceView::Metric::Accesses));
    winnerBy->addItem("Sort time", int(RaceView::Metric::SortTime));
    winnerBy->setToolTip("What decides the ranking. The animation is always paced by operations\n"
                         "(comparisons + accesses); changing this after a race re-ranks it.");
    winnerLayout->addWidget(winnerBy);
    ui->horizontalLayoutStats->insertWidget(ui->horizontalLayoutStats->indexOf(ui->soundCheckBox) + 1,
                                            winnerByWidget);
    winnerByWidget->hide();
    connect(winnerBy, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, winnerBy] {
        const auto m = RaceView::Metric(winnerBy->currentData().toInt());
        raceView->setMetric(m);
        compareView->setMetric(m);
    });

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
    connect(ui->raceButton, &QPushButton::toggled, this, [this](bool on) {
        setRaceMode(on ? raceView : (activeRace == raceView ? nullptr : activeRace));
    });
    connect(ui->compareButton, &QPushButton::toggled, this, [this](bool on) {
        setRaceMode(on ? compareView : (activeRace == compareView ? nullptr : activeRace));
    });
    const QString checkedStyle = "QPushButton:checked { background-color: #4e6ef2; color: white; font-weight: bold; }";
    ui->raceButton->setStyleSheet(checkedStyle);
    ui->compareButton->setStyleSheet(checkedStyle);

    connect(ui->barsSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onBarsSpinChanged);

    connect(ui->inputComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onInputPresetChanged);

    connect(ui->speedSlider, &QSlider::valueChanged, this, &MainWindow::onSpeedChanged);

    if (SoundEngine::isAvailable()) {
        connect(ui->soundCheckBox, &QCheckBox::toggled, this, &MainWindow::applySound);
    } else {
        ui->soundCheckBox->setEnabled(false);
        ui->soundCheckBox->setToolTip("Sound is unavailable: built without Qt Multimedia");
    }

    connect(visualizer, &SortVisualizer::statsUpdated, this, &MainWindow::updateStatsLabels);
    connect(visualizer, &SortVisualizer::sortTimeChanged, this, &MainWindow::updateSortTime);
    updateSortTime(visualizer->sortTime());
    ui->timeStatWidget->setToolTip("Real time this algorithm needs to sort the input, measured without\n"
                                   "animation (median of several runs). The Speed slider doesn't affect it.");
    connect(visualizer, &SortVisualizer::runningChanged, this, &MainWindow::updateRunningState);
    for (RaceView *race : {raceView, compareView}) {
        connect(race, &RaceView::runningChanged, this, &MainWindow::updateRunningState);
        connect(race, &RaceView::raceFinished, this, [this, race](const QString &summary) {
            if (race == activeRace)   // a hidden view re-ranking must not overwrite the message
                statusBar()->showMessage(summary);
        });
    }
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
    if (activeRace) {
        showHint(QString("Race: %1…").arg(activeRace->title()));
        activeRace->play();
        return;
    }
    showHint(QString("Sorting with %1…").arg(currentAlgorithmButton->text()));
    visualizer->play();
}
void MainWindow::onPauseClicked()
{
    if (activeRace)
        activeRace->pause();
    else
        visualizer->pause();
    statusBar()->showMessage("Paused");
}
void MainWindow::onStepClicked()
{
    if (activeRace) {
        activeRace->stepOnce();
        statusBar()->showMessage("Race — single step (press Play to continue)");
        return;
    }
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
    if (activeRace)
        activeRace->restart();
    else
        visualizer->restart();
    statusBar()->clearMessage();
}

void MainWindow::setRaceMode(RaceView *race)
{
    visualizer->pause();
    raceView->pause();
    compareView->pause();
    activeRace = race;
    const bool on = race != nullptr;

    // Only one of Race / Compare all can be active
    const QSignalBlocker b1(ui->raceButton), b2(ui->compareButton);
    ui->raceButton->setChecked(race == raceView);
    ui->compareButton->setChecked(race == compareView);

    // The race starts from the input currently on screen
    if (on)
        race->setInput(visualizer->input());
    ui->visualizerWidget->setCurrentWidget(on ? static_cast<QWidget *>(race) : ui->pageVisualizer);

    // Each lane has its own picker and stats, so the race gets the full width
    ui->sidebarScrollArea->setVisible(!on);
    ui->sidebarTitleLabel->setVisible(!on);
    ui->timeStatWidget->setVisible(!on);
    ui->comparisonWidget->setVisible(!on);
    ui->accessWidget->setVisible(!on);

    if (SoundEngine::isAvailable())
        ui->soundCheckBox->setEnabled(race != compareView);   // no sound with 12 lanes
    applySound();
    winnerByWidget->setVisible(on);

    updateRunningState(false);
    if (race == raceView)
        showHint("Race mode — pick an algorithm per lane and press Play");
    else if (race == compareView)
        showHint("Compare all — press Play to race every algorithm on the same input");
    else
        showHint();
}

// Heads-up when an O(n^2) sort is on screen and the input is large
QString MainWindow::slowHint() const
{
    static const QStringList quadratic = {"SelectionSort", "InsertionSort", "BubbleSort",
                                          "GnomeSort", "CocktailShakerSort", "BogoSort"};
    const int n = ui->barsSpinBox->value();
    if (n <= 20000) return QString();

    const QStringList keys = activeRace ? activeRace->algorithmKeys()
                                        : QStringList{algorithmKeys.value(currentAlgorithmButton)};
    QStringList slow;
    for (const QString &k : keys)
        if (quadratic.contains(k) && !slow.contains(AlgorithmRegistry::displayName(k)))
            slow << AlgorithmRegistry::displayName(k);
    if (slow.isEmpty()) return QString();

    const QString bars = QLocale().toString(n);
    if (activeRace == compareView)
        return QString("Heads-up: the O(n²) sorts take minutes to hours at %1 bars, "
                       "so the ranking appears only once they finish").arg(bars);
    return QString("Heads-up: %1 %2 O(n²) and takes minutes to hours at %3 bars")
        .arg(slow.join(" and "), slow.size() > 1 ? "are" : "is", bars);
}

// Only the view on screen plays sound, so hidden views don't hold audio streams open
void MainWindow::applySound()
{
    const bool on = ui->soundCheckBox->isChecked();
    visualizer->setSoundEnabled(on && !activeRace);
    raceView->setSoundEnabled(on && activeRace == raceView);
}

// Shows 'message', or the slow-sort heads-up when there is one
void MainWindow::showHint(const QString &message)
{
    const QString hint = slowHint();
    if (hint.isEmpty() && message.isEmpty())
        statusBar()->clearMessage();
    else
        statusBar()->showMessage(message.isEmpty() ? hint
                                 : hint.isEmpty() ? message
                                                  : message + "  ·  " + hint);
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
    raceView->setInput(visualizer->input());   // all modes share the same input
    compareView->setInput(visualizer->input());
    showHint();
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
    raceView->setStepsPerSecond(stepsPerSecond);
    compareView->setStepsPerSecond(stepsPerSecond);
    ui->speedSlider->setToolTip(QString("Animation speed: %1 steps/s")
                                    .arg(QLocale().toString(qRound64(stepsPerSecond))));
}

void MainWindow::onAlgorithmButtonClicked()
{
    auto *button = qobject_cast<QPushButton*>(sender());
    if (!button || !algorithmKeys.contains(button)) return;

    selectAlgorithmButton(button);

    visualizer->chooseAlgorithm(algorithmKeys.value(button));
    showHint();
}

void MainWindow::selectAlgorithmButton(QPushButton *button)
{
    if (currentAlgorithmButton) currentAlgorithmButton->setStyleSheet("");

    button->setStyleSheet("background-color: #4e6ef2; color: white; font-weight: bold;");
    currentAlgorithmButton = button;
}

void MainWindow::updateSortTime(const QString &text)
{
    ui->timeValueLabel->setText(QString("Sort time: %1").arg(text));
}

void MainWindow::updateStatsLabels(qint64 comparisons, qint64 accesses)
{
    const QLocale locale;
    ui->comparisonValueLabel->setText(QString("Comparisons: %1").arg(locale.toString(comparisons)));
    ui->accessValueLabel->setText(QString("Array Accesses: %1").arg(locale.toString(accesses)));
}

void MainWindow::updateRunningState(bool running)
{
    ui->playButton->setEnabled(!running);
    ui->pauseButton->setEnabled(running);
}
