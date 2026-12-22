# EscapeX – Interactive Escape Room & Data Structures Visualizer

**EscapeX – The Mystery Laboratory** is a C++17 / Qt 6 Widgets desktop game built for a university
Data Structures course. The player escapes a locked research lab across three rooms. A separate
**Data Structures Lab** shows the same six hand-written structures that run the game.

| Main menu | Game dashboard |
|---|---|
| ![menu](docs/screenshots/01_main_menu.png) | ![game](docs/screenshots/03_game_lab.png) |
| **Sorting Challenge – Quick Sort (pivot, compares, final positions)** | **النسخة العربية (RTL)** |
| ![sorting](docs/screenshots/06_sorting_quick_midway.png) | ![arabic](docs/screenshots/17_ar_game_archive.png) |
| **Visualizer – Binary Search Tree** | **Visualizer – Graph BFS** |
| ![tree](docs/screenshots/13_vis_tree.png) | ![graph](docs/screenshots/15_vis_graph.png) |

More screenshots: [`docs/screenshots/`](docs/screenshots).

## Features

- **Three playable rooms** (Research Laboratory → Archive → Security Control Room) plus an optional Storage room.
- **Three puzzles** (101 / 102 / 103) with clues, hints and helpful feedback on wrong answers.
- **10-minute countdown** driven by `QTimer`. The duration is set in one place: `Game/GameConfig.h`.
- **Undo** (Stack), **Hint Request Queue** (Queue), **Activity history** (Linked List), **puzzles and rooms by ID**
  (Hash Table), **puzzle progression** (Binary Tree), and the **room map with a BFS route** (Graph).
- **The Corrupted Records – Sorting Challenge** (Archive): sort 11 damaged records by **ID, Priority or Timestamp**
  with **Bubble, Insertion, Merge or Quick Sort** (all written from scratch in C++, `Algorithms/Sorting.h`). Only the
  chronological order reveals the safe word, and Puzzle 102 stays locked until the records are recovered.
- **Animated sorting visualizer** – vertical bars, record IDs, colours for compared / swapped / pivot / merging / final
  elements, Start · Pause · Resume · Next Step · Previous Step · Reset · Generate New Records · speed slider, live
  comparisons / swaps / moves and complexity tables. The animation **replays the exact steps recorded by the C++ code**.
- **Full English / العربية support** – language switcher in the header, right-to-left layout, every room, message,
  button, explanation and error translated (Egyptian Arabic, technical terms kept in English), saved between runs.
- **Data Structures Lab** with seven tabs (the six structures + Sorting). Every button runs the real operation, then the structure is redrawn and the
  tab explains what happened and its time complexity.
- Victory and Game Over screens with statistics, plus Play Again / Restart / Main Menu buttons.
- No STL containers stand in for the six structures (`std::stack`, `std::queue`, `std::list`, `std::map`, and
  `std::unordered_map` are not used anywhere).

## Requirements

| Tool | Version |
|---|---|
| Qt | **6.x** (6.5 LTS or newer recommended, 6.3+ works), *Qt Widgets* module |
| Compiler | **MinGW 64-bit** that ships with Qt (Windows) – or GCC/Clang on Linux/macOS |
| CMake | 3.16+ (bundled with Qt Creator) |
| IDE | Qt Creator (recommended) |

No external libraries and no network access are needed at runtime.

## Installing Qt on Windows (MinGW)

1. Download the **Qt Online Installer** from qt.io and sign in with a free Qt account.
2. Choose **Custom installation** and tick:
   - `Qt → Qt 6.x.x → MinGW 64-bit` (MinGW **11.2** or **13.1**, depending on the Qt version)
   - `Qt → Developer and Designer Tools → MinGW 64-bit` (the **same** MinGW version as above)
   - `Developer and Designer Tools → CMake` and `Ninja`
3. Finish the installation. Qt Creator is installed automatically.

> **Do not mix kits.** The kit must say `Desktop Qt 6.x.x MinGW 64-bit`. Don't build with an MSVC kit against the
> MinGW Qt libraries (or the other way round). If you change kits, delete the old `build` folder first.

## Build & run in Qt Creator

1. `git clone https://github.com/utreasd8895-boop/EscapeX.git`
2. Qt Creator → **File → Open File or Project…** → select `EscapeX/CMakeLists.txt`.
3. Select the kit **Desktop Qt 6.x.x MinGW 64-bit** → **Configure Project**.
4. In the bottom-left target selector, choose **EscapeX** and press **Run** (Ctrl+R).
5. To run the tests, select **DataStructureTests** or **GameTests** as the run target, or use
   *Tools → Tests → Run All Tests* (they are registered with CTest).

## Build from the command line

Windows (from the *Qt 6.x MinGW* command prompt that Qt adds to the Start menu):

```bat
cmake -S . -B build -G "Ninja" -DCMAKE_BUILD_TYPE=Release
cmake --build build
build\EscapeX.exe
cd build && ctest --output-on-failure
```

Linux / macOS:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release   # add -DCMAKE_PREFIX_PATH=~/Qt/6.x.x/gcc_64 if needed
cmake --build build -j
./build/EscapeX
cd build && ctest --output-on-failure
```

### CMake options

| Option | Default | Meaning |
|---|---|---|
| `ESCAPEX_BUILD_GUI` | `ON` | Build the Qt application (turn OFF to build only the core + tests without Qt) |
| `ESCAPEX_BUILD_TESTS` | `ON` | Build `DataStructureTests` and `GameTests` |
| `ESCAPEX_BUILD_GUI_SMOKE_TEST` | `OFF` | Build `GuiSmokeTest`, which plays a full session by clicking the real widgets and saves a PNG of every screen |

### Running the .exe outside Qt Creator

If you want to copy the program to another PC, collect the Qt DLLs next to it:

```bat
windeployqt build\EscapeX.exe
```

## Project structure

```
EscapeX/
├── CMakeLists.txt          # EscapeXCore library + EscapeX app + tests
├── main.cpp                # loads the dark theme, shows MainWindow
├── DataStructures/         # Stack, Queue, LinkedList, HashTable, BinaryTree, Graph (header-only templates)
├── Algorithms/Sorting.h    # Bubble / Insertion / Merge / Quick Sort + step recording (no STL, no std::sort)
├── Localization/           # I18n (lookup, placeholders) + Translations.cpp = the ONE English/Arabic dictionary
├── Web/                    # browser preview: sorting_wasm.cpp (C++ -> WebAssembly), template, build_web.py
├── Game/                   # GameConfig, Player, Puzzle, Room, GameManager, PuzzleManager, CorruptedRecords (no Qt)
├── GUI/                    # MainWindow, GameWindow, VisualizerWindow, SortingWidget, DsCanvas, RoomScene, Tr, Theme
├── Resources/              # resources.qrc, styles/dark.qss, styles/rtl.qss, images/icon.png
├── Tests/                  # AllTests (the test main), DataStructureTests, GameTests, SortingTests, GuiSmokeTest
└── docs/                   # ARCHITECTURE, TECHNICAL_REPORT, PRESENTATION, screenshots
```

Architecture and class dependencies: [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)
Technical report (structures, algorithms, complexities): [`docs/TECHNICAL_REPORT.md`](docs/TECHNICAL_REPORT.md)
Presentation outline: [`docs/PRESENTATION.md`](docs/PRESENTATION.md)

## Walkthrough (spoilers – for the demo)

1. **Laboratory**: inspect *Research Desk* and *Computer Terminal* → Puzzle 101: `3, 6, 12, 24, ?` → **48**
   → *Take Laboratory Key* → the Archive door unlocks.
2. **Archive**: inspect *Bookshelves* (shift one letter back) and *Classified Files* → *Open Sorting Challenge* →
   sort by **Timestamp** (any algorithm) → the characters read `SAFE=FTDBQF` → Puzzle 102 → **ESCAPE**
   → *Take Security Access Card* → the Control Room unlocks. (Sorting by ID or Priority works but leaves the message scrambled.)
3. **Control Room**: inspect *Computer Monitors* (drawer code + letters in the password) → Puzzle 103 → **486** → escaped.
4. *Optional*: the Storage room note says the final code has 3 digits.

## Testing

**`AllTests` is the test main of the project** (`Tests/AllTests.cpp`): one console program that runs every suite and
prints, for each of the 23 tested features, the normal cases and the edge cases it covers – 2835 checks in total.
In Qt Creator choose the **AllTests** target (bottom-left) and press Run; the report appears in *Application Output*.
Each suite can still be run on its own (`DataStructureTests`, `SortingTests`, `GameTests`).

| Suite | What it covers |
|---|---|
| `DataStructureTests` (170 checks) | LIFO/FIFO, empty structures and underflow, head/middle/tail deletion, forced hash collisions and their removal, negative keys, BST insert/search/3 traversals/clear, graph connectivity, BFS, disconnected vertices, path reconstruction, 10-vertex limit |
| `SortingTests` (2460+ checks) | all 4 algorithms × 3 keys × sizes 0–40, empty / one / sorted / reversed / all-equal input, duplicates keep their IDs (stability of Bubble/Insertion/Merge), exact best/worst-case comparison counts, replaying the recorded steps reproduces the sorted array |
| `GameTests` (182 checks) | correct and wrong answers, locked rooms and puzzles, duplicate items, Undo (the timer is not rewound and hints are not restored), FIFO hints, victory, game over (countdown stops), full restart |
| `GuiSmokeTest` (21 checks) | plays a full game through the real buttons (including the sorting challenge with a wrong and a right property), victory, game over, the sorting lab tab, switching to Arabic and back while a game is running |

All console suites also pass under AddressSanitizer + UndefinedBehaviorSanitizer (no leaks, no invalid memory access).

## Localization (English / العربية)

* **One dictionary**: `Localization/Translations.cpp` – every row is `{key, English, Arabic}` (432 rows).
* `i18n::t("msg.entered", roomName)` fills `%1 %2 %3` placeholders; lookups go through our own `ds::HashTable`.
* The game logic stores **keys**, not sentences (history, clues, items, undo descriptions), so switching the language
  re-renders everything – even the history written before the switch.
* Qt side: `QApplication::setLayoutDirection(Qt::RightToLeft)`, an extra `rtl.qss` (no letter-spacing for Arabic,
  right-aligned buttons), all pages rebuilt; the running game, its timer and the lab data are kept.
  The choice is saved with `QSettings` (the desktop equivalent of `localStorage`).
* To add or fix a translation, edit only `Translations.cpp` (and run `python3 Web/build_web.py` for the web preview).

## Sorting in C++ – also on the web (WebAssembly)

The four algorithms live in **one header**, `Algorithms/Sorting.h`, that uses no standard library at all. It is
compiled twice:

1. into the Qt application (normal C++),
2. into `Web/sorting.wasm` with `clang++ --target=wasm32` (no Emscripten needed) for the browser preview.

The web page copies the records into WebAssembly memory, calls `sort_records(algorithm, key, n)`, reads back the
recorded steps and only **animates** them – JavaScript never sorts. Rebuild the page with:

```bash
python3 Web/build_web.py        # needs clang++ with the wasm32 target and wasm-ld
```

## Suggested team split (3 students)

| Student | Ownership |
|---|---|
| Esraa Ramadan | `DataStructures/` + `DataStructureTests` + Visualizer tabs Stack/Queue/List |
| zainab Ali | `Game/` + `GameTests` + Visualizer tabs Hash/Tree/Graph |
| Sama Gamal | `GUI/` (menu, dashboard, theme, result screens) + README/report/presentation |

## Design notes and trade-offs

- The GUI is written in C++ code instead of Qt Designer `.ui` files. Code-built layouts are easier to review in Git
  and to explain line by line in the presentation. All layouts are Qt layouts (no hard-coded positions), and the
  window can be resized (minimum 1200×760).
- `std::vector` appears only where `GameManager` returns read-only snapshots to the GUI. All game state lives in the
  manual structures.
- Copying is disabled for every structure, so nodes can never be shared by two objects (no shallow-copy bugs).
  Moving is allowed where it is safe.
- The hash table does not rehash. Its capacity is fixed (7 in the game) because only a few records are stored.
- Persistence (save/load) was left out on purpose to keep the one-week schedule safe.
