# SortViz

A desktop app (Qt Widgets, C++17) that animates sorting algorithms step by step
and counts their comparisons and array accesses.

## Algorithms

- **Basic:** Selection, Insertion, Bubble, Gnome, Cocktail Shaker, Shell
- **Advanced:** Quick, Merge, Heap, Bitonic, Radix (LSD), Radix (MSD)
- **Other:** Bogo

## Build and run

Requires CMake and Qt 5.15 or Qt 6 (Widgets). Sound is optional and needs
Qt Multimedia; without it the app builds with sound disabled. On Ubuntu / Pop!_OS:

```bash
sudo apt install cmake g++ qtbase5-dev qtmultimedia5-dev libqt5multimedia5-plugins
cmake -S . -B build/Release -DCMAKE_BUILD_TYPE=Release
cmake --build build/Release -j
./build/Release/SortViz
```

Or open `CMakeLists.txt` in Qt Creator.

## Using it

1. Pick an algorithm in the sidebar.
2. Choose the number of bars and the input shape (random, nearly sorted,
   reversed, few unique, sorted).
3. **Play** animates, **Pause** stops, **Step** performs a single step,
   **Restart** replays the same input, **Shuffle** generates a new one.
   The **Speed** slider sets the steps per second, and **Sound** plays a tone
   per step, pitched by the bar's value.

Red bars are the elements touched by the latest step. The **Pseudocode** drawer
(tab on the right edge) shows the algorithm and highlights the line that step
executed; use **Step** or a low speed to follow it. When an algorithm finishes, a green sweep checks that
the result really is sorted.

## Tests

```bash
ctest --test-dir build/Release --output-on-failure
```

Runs every algorithm on many sizes and input shapes and checks the result.

## Adding an algorithm

1. Subclass `Algorithm` (`algorithms/algorithm.h`) and implement `reset()`,
   `step()` and `pseudocode()`. One call to `step()` does one small piece of
   work and sets `m_line` to the pseudocode line it executed. Use `read()`,
   `write()`, `swapValues()` and `greater()` so the stats and highlights stay
   accurate.
2. Register it in `algorithms/algorithmregistry.cpp` and add the files to
   `ALGORITHM_SOURCES` in `CMakeLists.txt`. The tests pick it up automatically.
3. Add a button in `mainwindow.ui` and map it to the key in `MainWindow::connectUi()`.
