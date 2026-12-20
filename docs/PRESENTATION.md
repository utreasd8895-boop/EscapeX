# EscapeX – Presentation Outline (≈ 12–15 minutes)

| # | Slide | Content | Speaker | Time |
|---|---|---|---|---|
| 1 | Title | EscapeX – The Mystery Laboratory · team names · course | A | 0:30 |
| 2 | The idea | Escape room + data structures visualizer; "every structure runs the game" | A | 1:00 |
| 3 | Architecture | 3 layers diagram (DataStructures → Game → GUI), `EscapeXCore` library, no STL replacements | B | 1:30 |
| 4 | Stack & Queue | Undo (LIFO) and Hint Queue (FIFO); node diagrams, O(1) operations | A | 1:30 |
| 5 | Linked List & Hash Table | Activity history / inventory; puzzles by ID, `h(k)=k mod m`, separate chaining, collision example 3/10/17 | B | 1:30 |
| 6 | Binary Tree & Graph | Progression tree 101→(102,103); room map as adjacency matrix; BFS with our Queue + path reconstruction | C | 1:30 |
| 6b | Sorting | Corrupted Records story; Bubble / Insertion / Merge / Quick table (best/avg/worst/space); step recording; C++ → WebAssembly | C | 1:30 |
| 6c | Arabic version | One dictionary, keys instead of sentences, RTL switch live during a running game | A | 0:45 |
| 7 | **Live demo – game** | Full play-through (see script below) | C | 3:00 |
| 8 | **Live demo – visualizer** | One operation per tab | A + B | 2:30 |
| 9 | Testing & memory safety | 170 + 137 checks, GUI smoke test, AddressSanitizer clean | B | 1:00 |
| 10 | Challenges & trade-offs | No rehash, unbalanced BST, no persistence, code-built UI | C | 0:45 |
| 11 | Q&A | – | all | – |

## Live demo script – game (3 min)

1. Main Menu → **Start Game**. Point at the countdown and the empty inventory.
2. Inspect **Research Desk** → a clue appears in *Collected clues*.
3. **Request Hint** → it appears in *Hint queue*; **Process Next** → the hint is shown (FIFO).
4. Type `12` → wrong-answer feedback. Type `48` → solved, the *progression tree* label turns green.
5. **Take Laboratory Key** → *Archive* changes from `[LOCKED]` to *Go to Archive*.
6. Go to the Archive → press **Undo** → back in the Laboratory (Stack), timer not rewound. Go again.
7. Inspect Bookshelves + Classified Files → **Open Sorting Challenge**:
   - sort by **Priority** with Insertion Sort → sorted, but the letters are scrambled (explain duplicates / stability);
   - **Reset**, choose **Quick Sort** + **Timestamp**, pause mid-way to show the purple pivot, step back with
     *Previous Step*, resume → `SAFE=FTDBQF`.
   - answer `escape` (lower case accepted) → take the card.
   - press **العربية** in the header: everything (even the history) switches to Arabic, right-to-left, timer keeps running.
8. Go to the Control Room → inspect Monitors → answer `486` → **Victory** screen with statistics.

## Live demo script – visualizer (2.5 min)

* **Stack:** push Key, Card, Clue → pop → peek (TOP marker).
* **Queue:** enqueue three hints → dequeue (FRONT moves).
* **Linked List:** insert 4 values → search a middle value → delete the head.
* **Hash Table:** *Load collision sample* → search 17 → show the chain in bucket 3.
* **Binary Tree:** *Sample tree* → Inorder (sorted numbers) → search 65 (highlighted path).
* **Graph:** *Load room map* → BFS from 1 to 3 → BFS from 1 to 5 (unreachable).
* **Sorting:** same records with Bubble then Merge – compare the comparison counters (O(n²) vs O(n log n)).

## Likely questions – prepared answers

* *Why an adjacency matrix?* Max 10 rooms: O(1) edge check, simple to draw; BFS becomes O(V²), which is fine for small V.
* *Why separate chaining?* Simple deletion, no clustering, and the chains reuse the linked-node idea.
* *How does Undo avoid inconsistent states?* LIFO order: an item can only be returned after every later move has been undone.
* *What prevents memory leaks?* Destructors call `clear()`, copying is deleted, and ASan reports zero leaks.
* *Where is BFS used in the game?* The "shortest route to the exit room" under the doors list.
* *Is the web version really C++?* Yes for sorting: `Sorting.h` is compiled to WebAssembly; JavaScript only animates the recorded steps.
* *Why is Quick Sort O(n²) on sorted input?* The last element is the pivot, so every partition is 0 / n-1.
