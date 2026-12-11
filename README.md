# SortViz

A desktop app (Qt Widgets, C++17) that animates sorting algorithms step by step.
It measures how long each algorithm really takes, counts comparisons and array
accesses, shows each algorithm's pseudocode with the current line highlighted,
and lets algorithms race each other on the same input.

![Quick Sort in the single view, with the pseudocode drawer open](docs/images/single-view.png)

## Features

- 13 algorithms, animated one small step at a time
- Five input shapes and 50–100,000 bars
- Play, pause, single step, restart and shuffle, with adjustable speed
- Real sort time, independent of the animation speed
- Live comparison and array access counts
- Pseudocode drawer that follows the running algorithm line by line
- Optional sound, pitched by the value of each touched bar
- **Race:** two algorithms side by side
- **Compare all:** all algorithms at once in a small grid, ranked at the end
- Fair races: every lane gets the same work budget from one shared clock
- Choose what wins a race: operations, comparisons, array accesses or sort time
- A final green sweep that verifies the result is really sorted
- Runs on Qt 5.15 and Qt 6, on Linux with X11 or Wayland

## Algorithms

- **Basic:** Selection, Insertion, Bubble, Gnome, Cocktail Shaker, Shell
- **Advanced:** Quick, Merge, Heap, Bitonic, Radix (LSD), Radix (MSD)
- **Other:** Bogo (single view only, since it practically never finishes)

## Build and run

Requires CMake and Qt 5.15 or Qt 6 (Widgets); tested with Qt 5.15 and Qt 6.4.
CMake uses Qt 6 when it is installed, otherwise Qt 5. Sound is optional and
needs Qt Multimedia; without it the app builds with sound disabled.
On Ubuntu / Pop!_OS, install one of:

```bash
sudo apt install cmake g++ qt6-base-dev qt6-multimedia-dev
```

```bash
sudo apt install cmake g++ qtbase5-dev qtmultimedia5-dev libqt5multimedia5-plugins
```

Then build and run:

```bash
cmake -S . -B build/Release -DCMAKE_BUILD_TYPE=Release
cmake --build build/Release -j
./build/Release/SortViz
```

Or open `CMakeLists.txt` in Qt Creator.

On a Wayland desktop the Qt 5 build runs through XWayland, which avoids
harmless but noisy Qt warnings. Use `./build/Release/SortViz -platform wayland`
to run natively.

## Using it

### Single view

1. Pick an algorithm in the sidebar.
2. Set the number of bars and the input shape: random, nearly sorted,
   reversed, few unique or sorted.
3. Use the toolbar:

| Control | What it does |
|---|---|
| **Play** / **Pause** | Start or stop the animation |
| **Step** | Perform exactly one step |
| **Restart** | Replay the same input from the start |
| **Shuffle** | Generate a new input of the chosen shape |
| **Speed** | Animation speed, from 5 to 500,000 steps per second |
| **Sound** | Play a short tone per step, pitched by the bar's value (only the view on screen plays) |
| **Race** | Two algorithms side by side (see below) |
| **Compare all** | All algorithms in a grid (see below) |

Red bars are the elements touched by the latest step. The stats row shows the
sort time, comparisons and array accesses. When the algorithm finishes, a green
sweep checks that the result really is sorted.

### Large inputs

Up to 100,000 bars. With more bars than pixels, each pixel column shows its
tallest bar, so the animation stays smooth. The fast sorts finish 100,000 bars
in seconds; the O(n²) sorts take minutes to hours above ~20,000 bars, and the
status bar warns when one of them is in use.

### Sort time

The real time the algorithm needs for the current input, measured in the
background at full speed without drawing or sound (median of several runs).
It does not depend on the Speed slider and is re-measured whenever the input
or algorithm changes, so after **Shuffle** it already shows the time for the
run you are about to watch. Results are cached; after 2 seconds the measurement
stops and shows "> 2 s". The times are for SortViz's step-by-step
implementations, so they are slower than `std::sort`, but comparable between
algorithms.

### Pseudocode

The **Pseudocode** tab on the right edge slides a drawer over the bars (without
resizing them). It highlights the line the latest step executed; use **Step**
or a low speed to follow along.

### Race and Compare all

**Race** shows two algorithms side by side on the same input, each picked from
its lane's dropdown. **Compare all** races all 12 (without Bogo Sort) in a 3×4
grid, basic sorts on top. Click the button again to return to the single view.

![Compare all after a race: every algorithm ranked by operations](docs/images/compare-all.png)

Lanes are paced by *operations* (comparisons + array accesses), since steps
differ in size between algorithms. One shared clock gives every lane the same
operation budget per frame; if the computer can't keep up, the whole race
slows down evenly. **Step** advances every lane by the same few operations.
All toolbar controls apply to every lane. In Race each lane plays its own
sound; Compare all is silent.

When all lanes are done, they are ranked and the status bar shows the result.
**Winner by** (next to Sound) chooses the ranking, lower is better:
**Operations** (default), **Comparisons**, **Array accesses** or **Sort time**.
Changing it re-ranks a finished race. Badges show how far behind each lane is,
e.g. `+56%`, or the plain difference when the best value is 0 (Radix sorts make
no comparisons). The animation always runs by operations, so with another
choice the finishing order can differ from the ranking.

## Tests

```bash
ctest --test-dir build/Release --output-on-failure
```

Runs every algorithm on many sizes and input shapes and checks that the
result is sorted, that only valid indices are touched, and that every step
reports a valid pseudocode line, up to the 100,000-bar maximum for the fast
sorts. Also checks the sort timer: plausible times, the time limit, cancelling,
caching, replacing outdated requests and dropping results that arrive late.

## Project layout

| Path | Contents |
|---|---|
| `algorithms/` | One class per algorithm, plus `AlgorithmRegistry` |
| `sortvisualizer.*` | Bar drawing, animation timing, stats, sound triggers |
| `raceview.*` | Race and Compare all lanes, shared race clock and ranking |
| `sorttimer.*` | Background measurement of the real sort time, with a cache |
| `codeview.*`, `codedrawer.*` | Pseudocode panel and its sliding drawer |
| `soundengine.*` | Tone generator (only built with Qt Multimedia) |
| `mainwindow.*` | Toolbar, sidebar and switching between views |
| `tests/` | Qt Test suite run by ctest |
| `docs/images/` | Screenshots used in this README |

## Adding an algorithm

1. Subclass `Algorithm` (`algorithms/algorithm.h`) and implement `reset()`,
   `step()` and `pseudocode()`. One call to `step()` does one small piece of
   work and sets `m_line` to the pseudocode line it executed. Use `read()`,
   `write()`, `swapValues()` and `greater()` so the stats and highlights stay
   accurate.
2. Register it with a key and display name in
   `algorithms/algorithmregistry.cpp`, e.g.
   `entry<BubbleSort>("BubbleSort", "Bubble Sort")`, and add the files to
   `ALGORITHM_SOURCES` in `CMakeLists.txt`. The tests and the Race dropdowns
   pick it up automatically.
3. Add a button in `mainwindow.ui` and map it to the key in
   `MainWindow::connectUi()`.
4. To include it in **Compare all**, add its key to `kGridKeys` in
   `raceview.cpp`. The grid has 3 columns, so a 13th algorithm starts a fifth row.

## License

SortViz is free software, licensed under the
[GNU General Public License v3.0](LICENSE). You may use, change and share it;
if you distribute a program based on it, that program must also be released
under the GPLv3 with its source code.
