# EscapeX – Architecture

## Layers

```
┌──────────────────────────────────────────────────────────────┐
│ GUI (Qt 6 Widgets)                                           │
│  MainWindow ── QStackedWidget                                │
│    ├─ Main Menu        ├─ GameWindow  (dashboard)            │
│    ├─ Instructions     ├─ ResultPage  (victory / game over)  │
│    └─ VisualizerWindow (6 tabs, each with a DsCanvas)        │
│  RoomScene, DsCanvas  = custom-painted widgets               │
└───────────────▲──────────────────────────▲───────────────────┘
                │ public methods only       │ same classes
┌───────────────┴──────────────┐            │
│ Game logic (pure C++17)      │            │
│  GameManager  (controller)   │            │
│  PuzzleManager, Player,      │            │
│  Room, Puzzle, GameConfig    │            │
└───────────────▲──────────────┘            │
                │                           │
┌───────────────┴───────────────────────────┴──────────────────┐
│ DataStructures (header-only templates, namespace ds)         │
│  Stack  Queue  LinkedList  HashTable  BinaryTree  Graph      │
└──────────────────────────────────────────────────────────────┘
```

* Dependencies only point **downwards**. Data structures know nothing about
  the game; the game knows nothing about Qt; the GUI never touches nodes or
  pointers – it calls `GameManager` methods and reads snapshots.
* `EscapeXCore` (CMake static library) = data structures + game logic. Both the
  Qt application and the console tests link to it, so the game can be tested
  without a GUI.

## Where each data structure is used

| Structure | Internal design | Game usage | Visualizer tab |
|---|---|---|---|
| `ds::Stack<T>` | singly linked nodes, `topNode`, size | `Stack<Action>` → **Undo** (move, collect item, discover clue) | Stack (vertical, TOP marked) |
| `ds::Queue<T>` | singly linked nodes, `frontNode`/`rearNode`, size | `Queue<HintRequest>` → **Hint Request Queue** (FIFO); also inside `Graph::BFS` | Queue (horizontal, FRONT/REAR) |
| `ds::LinkedList<T>` | singly linked, `head`/`tail`, size | **Activity history**, inventory, clues, room objects, revealed hints, traversal results | Linked List (nodes + arrows) |
| `ds::HashTable<V>` | array of bucket pointers, separate chaining, `h(k)=k mod capacity` | **Puzzles by ID** (101/102/103) in `PuzzleManager`, **rooms by ID** in `GameManager` | Hash Table (buckets + chains) |
| `ds::BinaryTree<T>` / `ds::BinarySearchTree<T>` | manual nodes, root, left/right, recursive traversals | **Puzzle progression tree** 101 → (102, 103) | BST (insert/search/traversals) |
| `ds::Graph` | adjacency matrix, max 10 vertices, int IDs | **Physical room map** (Lab–Archive–Control–Storage), door adjacency, BFS route | Graph (BFS order + path) |

## Game rules mapped to classes

* `GameManager::moveToRoom` – Graph `isConnected` (door exists) + Room `isUnlocked`.
* `GameManager::solvePuzzle` – HashTable lookup → BinaryTree progression check
  (`PuzzleManager::isUnlocked`: root, or parent solved) → location check →
  normalized answer comparison.
* `collectFromObject` – item goes to the Player inventory (LinkedList, no
  duplicates); Laboratory Key unlocks the Archive, Access Card unlocks the
  Control Room.
* `requestHint` / `processNextHint` – Queue enqueue / dequeue (FIFO).
* `undoLastAction` – Stack pop. Timer and consumed hints are never restored.
* `tick()` – called by a `QTimer` every second; stops after victory/defeat.

## Sorting and localization

* `Algorithms/Sorting.h` – Bubble / Insertion / Merge / Quick Sort, freestanding C++ that records every step.
  Used by `GameManager::submitSortedRecords` (verification), the Qt `SortingWidget`, and `Web/sorting_wasm.cpp`.
* `Localization/` – one English/Arabic dictionary used by the game logic, the Qt GUI and the web preview.

## Progression tree vs room graph

```
Progression (BinaryTree)            Physical map (Graph)
        101                      Laboratory ──── Archive
       /   \                         │              │
     102   103                    Storage ────── Control Room
```

The tree says *which puzzles are available*; the graph says *which rooms
touch each other*. Puzzle 103 is unlocked by the tree after 101, but its room
can only be entered with the Access Card from Puzzle 102.

## Puzzle solutions (consistent chain)

| Puzzle | Clues | Answer |
|---|---|---|
| (Sorting challenge) | classified file: "the word is split across the records, in the order they were written" | sort by **Timestamp** → `SAFE=FTDBQF` |
| 101 Laboratory Code | desk paper `3, 6, 12, 24, ?` + terminal "doubling sequence" | `48` |
| 102 Archive Cipher | bookmark "one step back" + file `FTDBQF` | `ESCAPE` |
| 103 Final Security Code | monitor "drawer code + letters in archive password", storage note "3 digits" | `486` |
