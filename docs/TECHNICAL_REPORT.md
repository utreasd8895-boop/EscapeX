# EscapeX – Technical Report

## 1. Overview

EscapeX is a Qt 6 Widgets desktop application written in C++17. It has two parts:

1. **The game** – an escape room with three main rooms, three puzzles, a 10-minute countdown, Undo and hints.
2. **The Data Structures Lab** – six interactive tabs that show the structures the game uses, running on the same classes.

All six structures are implemented by hand in `DataStructures/` (namespace `ds`) as header-only templates.
None of them wraps an STL container.

## 2. Memory-management rules (all structures)

| Rule | How it is applied |
|---|---|
| Every `new` has a matching `delete` | `clear()` frees every node; the destructor calls `clear()` (HashTable also does `delete[] buckets`) |
| No shallow copies | the copy constructor and copy assignment are `= delete` |
| Safe moves | the move constructor and move assignment take over the pointers and leave the source empty (`Stack`, `Queue`, `LinkedList`) |
| No dangling pointers | removing a node always relinks its neighbours first; `Queue` resets `rearNode`, `LinkedList` moves `tail` back |
| Underflow is reported | `pop()`, `peek()`, `dequeue()` and `front()` on an empty structure throw `std::underflow_error`; the GUI checks `isEmpty()` before calling them |
| const-correctness | every read-only method is `const`; there are `const` overloads of `search()`, `peek()` and `findIf()` |

The test suites were also built with `-fsanitize=address,undefined`. No leaks or invalid accesses were reported.

## 3. The six data structures

### 3.1 Stack – `ds::Stack<T>`
*Design:* singly linked nodes, a `topNode` pointer and a `count`.
*Operations:* `push` creates a node that points to the old top, then moves `topNode` to it. `pop` saves the top value,
moves `topNode` to the next node and deletes the old one.

| push | pop | peek | clear | space |
|---|---|---|---|---|
| O(1) | O(1) | O(1) | O(n) | O(n) |

*In the game:* `Stack<Action>` is the **Undo system**. Each reversible action (moving to a room, collecting an item,
discovering a clue) is pushed with what is needed to reverse it: the previous room, the item name or the clue text.
Undo pops the last action and restores that state (LIFO). The timer and consumed hints are never restored, and solved
puzzles stay solved.

### 3.2 Queue – `ds::Queue<T>`
*Design:* singly linked nodes, `frontNode` and `rearNode` pointers, and a `count`.
`enqueue` links the new node after the rear. `dequeue` removes the front, and if the queue becomes empty, `rearNode`
is reset to `nullptr`.

| enqueue | dequeue | front | clear |
|---|---|---|---|
| O(1) | O(1) | O(1) | O(n) |

*In the game:* `Queue<HintRequest>` is the **Hint Request Queue** (puzzle ID + description). Requests are answered
oldest first (FIFO), and the player can see every pending request. The same class is used inside `Graph::BFS`.

### 3.3 Linked List – `ds::LinkedList<T>`
*Design:* singly linked, with `head`, `tail` and `count`.
`deleteValue` walks with `prev`/`cur`. It handles deleting the head (move `head`), the tail (move `tail` back to
`prev`), a middle node, and the last remaining node.

| insertAtBeginning | insertAtEnd | search | deleteValue | display |
|---|---|---|---|---|
| O(1) | O(1) (tail pointer) | O(n) | O(n) | O(n) |

*In the game:* the **activity history** (each entry is time-stamped), the player's **inventory** and **clues**, each room's
**objects**, and the **revealed hints**. Tree traversals and BFS results are also returned as linked lists.

### 3.4 Hash Table – `ds::HashTable<V>`
*Design:* a dynamically allocated array of `Entry*` buckets. **Separate chaining** is done with manually linked `Entry`
nodes. Keys are integers and values are generic.
*Hash function:* `h(k) = ((k mod m) + m) mod m`. The extra `+ m` keeps negative keys inside the array.
`insert` updates the value if the key already exists, otherwise it links a new entry at the head of the chain.
`remove` unlinks the entry from the head, middle or tail of its chain.

| insert | search | remove | worst case | display |
|---|---|---|---|---|
| O(1) average | O(1) average | O(1) average | O(n) (all keys in one chain) | O(n + m) |

*In the game:* `PuzzleManager` stores **puzzles by ID** (101, 102, 103) and `GameManager` stores **rooms by ID**.
Every puzzle lookup (when a puzzle is displayed, solved or hinted) is a hash-table search.

### 3.5 Binary Tree – `ds::BinaryTree<T>` and `ds::BinarySearchTree<T>`
*Design:* manually allocated nodes, a `root` pointer and `left`/`right` child pointers.
**Pre-order, in-order and post-order traversals are recursive.** `clear()` deletes nodes in post-order.
`BinaryTree` builds a tree explicitly (`setRoot`, `addLeft`, `addRight`). `BinarySearchTree` inherits from it and adds
the ordered `insert`/`search`, and hides manual placement so the BST order can't be broken.

| BST insert/search | balanced | degenerate | traversals | clear |
|---|---|---|---|---|
| O(h) | O(log n) | O(n) | O(n) | O(n) |

*In the game:* the **puzzle-progression tree**:

```
        101  (root – always unlocked)
       /   \
     102   103      unlocked when their parent is solved
```

`PuzzleManager::isUnlocked(id)` is true when `id` is the root or its parent (`parentOf`) is solved.
*In the visualizer:* a BST of integers, with the search path and traversal order highlighted.

### 3.6 Graph – `ds::Graph`
*Design:* an **adjacency matrix** `bool adj[10][10]` with integer vertex IDs mapped to matrix indices. It is undirected,
and self-loops and duplicate edges are rejected.
*BFS:* uses **`ds::Queue<int>`** and a `visited[]` array. A `parent[]` array records which vertex discovered each vertex,
so `shortestPath` can rebuild the path by walking back from the goal and calling `insertAtBeginning` on a LinkedList.

| addVertex | addEdge / isConnected | BFS | space |
|---|---|---|---|
| O(V) | O(V) | O(V²) – every dequeued vertex scans a full matrix row | O(V²) |

*In the game:* the **physical room map**. `moveToRoom` only allows moving through an existing edge (`isConnected`)
into an unlocked room. The dashboard shows the BFS shortest route to the Control Room.

```
Laboratory ──── Archive
     │             │
  Storage ────── Control Room
```

## 3.7 Sorting algorithms – `Algorithms/Sorting.h`

All four algorithms work on an array of `Record {id, priority, timestamp, fragment}` and compare only the selected
key, so a record's fields always move together (IDs are never separated from their values).

| Algorithm | Best | Average | Worst | Extra space | Stable | Idea |
|---|---|---|---|---|---|---|
| Bubble Sort | O(n) (no swap in a pass → stop) | O(n²) | O(n²) | O(1) | yes | swap wrong neighbours; the largest bubbles to the end |
| Insertion Sort | O(n) (already sorted) | O(n²) | O(n²) | O(1) | yes | shift bigger records right, insert into the gap |
| Merge Sort | O(n log n) | O(n log n) | O(n log n) | O(n) temp array | yes | split in halves, merge sorted halves |
| Quick Sort (Lomuto, last pivot) | O(n log n) | O(n log n) | O(n²) (sorted input) | O(log n) average recursion | no | partition around a pivot, recurse |

*Duplicates*: keys are compared with `>` only, so equal keys never swap in Bubble/Insertion and Merge takes from the
left half on ties → stable. Quick Sort handles duplicates correctly but may reorder them.

*Step recording*: every operation is reported to a `Sink` as a `Step` (Compare, Swap, Overwrite = move, Pivot,
MergeRange, Range, MarkSorted). The Qt `SortingWidget` and the web page replay those steps; "Previous Step" replays
steps 0..k-1 from the initial array. `SortingTests` proves that replaying the steps reproduces the sorted result.

*The challenge*: 11 records hide the characters of `SAFE=FTDBQF`, one per record, in the order they were written.
Sorting by Timestamp restores that order; ID and Priority (with duplicates) leave it scrambled. `GameManager::
submitSortedRecords` verifies (1) the same records, (2) non-decreasing order of the chosen key, (3) the key itself.
Puzzle 102 stays locked until this succeeds.

*Integration with the web*: `Sorting.h` is freestanding C++ (no STL, no allocation), so `Web/sorting_wasm.cpp`
compiles it with `clang++ --target=wasm32 -nostdlib` into a 6.5 KB WebAssembly module. JavaScript only writes the
records into WASM memory, calls `sort_records`, and animates the returned steps.

## 3.8 Localization

`Localization/Translations.cpp` is the single dictionary (key, English, Arabic). `i18n::t()` finds the row through
a `ds::HashTable<int>` (FNV-1a hash of the key → row index) and fills `%1..%3`. The game stores keys instead of
finished sentences, so the history, clues, items and undo descriptions are shown in whatever language is active.
The Qt app switches `layoutDirection` to RTL, appends `rtl.qss`, rebuilds its pages and saves the choice in
`QSettings`; the web page sets `<html dir="rtl">` and saves the choice in `localStorage`, using the same keys.

## 4. Game architecture

* `GameManager` is the only class the GUI talks to (`startGame`, `moveToRoom`, `inspectObject`, `collectFromObject`,
  `solvePuzzle`, `requestHint`, `processNextHint`, `undoLastAction`, `tick`, `getInventory`, `getActivityHistory`,
  `hasWon`, `isGameOver` …). Every command returns an `ActionResult {success, message}`, which the GUI shows as it is.
* `GameManager` has no Qt dependency, so `GameTests` covers the whole game without a window.
* The GUI (`GameWindow`) owns a `QTimer` with a 1-second interval that calls `GameManager::tick()`. When `tick()`
  reaches zero, or when Puzzle 103 is solved, the status changes and the timer is stopped.

### Rule enforcement

| Rule | Where |
|---|---|
| Cannot enter a locked room | `moveToRoom` → `Room::isUnlocked()` |
| Cannot solve a locked puzzle | `solvePuzzle` → `PuzzleManager::isUnlocked` (tree) + the player must be in the puzzle's room |
| No duplicate items | `Player::collectItem` → `LinkedList::contains` |
| Solved puzzles can't be solved again | `solvePuzzle` checks `isSolved()` |
| Helpful wrong-answer feedback | digits-only check, length check, "close – re-read your clues" |
| Hints through the queue | `requestHint` enqueues (no duplicate pending request); `processNextHint` dequeues |
| Undo only for supported actions | only `Move`, `CollectItem` and `DiscoverClue` are pushed |
| Countdown stops after victory/defeat | `tick()` does nothing unless the status is `Playing` |
| Restart resets everything | `startGame()` rebuilds the world and clears every structure and counter |

## 5. Puzzle design (logically consistent)

| Puzzle | Clues | Answer |
|---|---|---|
| 101 Laboratory Code | desk paper `3, 6, 12, 24, ?`; terminal: "next number of a doubling sequence" | **48** |
| 102 Archive Cipher | bookmark: "shift every letter one step back"; sorting the corrupted records by Timestamp reveals `FTDBQF` | **ESCAPE** |
| 103 Final Security Code | monitor: "drawer code followed by number of letters of the archive password"; storage note: "3 digits" | **486** |

Answers are compared after trimming spaces and converting to lower case.

## 6. Testing summary

* `DataStructureTests`: 170 checks – all six structures, including edge cases (empty structures, underflow, deleting
  the head/middle/tail, forced collisions, negative keys, a disconnected vertex, the 10-vertex limit).
* `SortingTests`: 27 checks over thousands of generated arrays – section 3.7.
* `GameTests`: 182 checks – every rule in section 4, the sorting challenge and both languages.
* `GuiSmokeTest`: clicks through a full game and the six visualizer tabs, and renders every screen.

## 7. Limitations / future work

* The hash table has a fixed capacity (no rehashing).
* The BST is not self-balancing (a sorted insertion order produces a degenerate O(n) tree; the visualizer shows this).
* There is no save/load. It was left out on purpose to keep the one-week deadline safe.
