#pragma once
// ============================================================================
//  Sorting.h - Bubble, Insertion, Merge and Quick Sort, written from scratch.
//
//  * No std::sort, no STL algorithms, no heap allocation, no standard library
//    at all -> the SAME file is compiled into the Qt application (native C++)
//    and into WebAssembly for the web preview (Web/sorting_wasm.cpp).
//  * Every algorithm reports each elementary operation (compare, swap, move,
//    pivot choice, merge range, "this index is final") to a Sink. The GUI
//    replays those steps as an animation, so the animation shows exactly what
//    the C++ algorithm did.
//  * Records keep all their fields together while they move, so IDs never get
//    separated from their priority / timestamp.
//
//  Complexity summary
//  ┌────────────────┬──────────┬────────────┬────────────┬──────────────────┐
//  │ Algorithm      │ Best     │ Average    │ Worst      │ Extra space      │
//  ├────────────────┼──────────┼────────────┼────────────┼──────────────────┤
//  │ Bubble Sort    │ O(n)*    │ O(n²)      │ O(n²)      │ O(1)             │
//  │ Insertion Sort │ O(n)     │ O(n²)      │ O(n²)      │ O(1)             │
//  │ Merge Sort     │ O(n logn)│ O(n log n) │ O(n log n) │ O(n)             │
//  │ Quick Sort     │ O(n logn)│ O(n log n) │ O(n²)      │ O(log n) average │
//  └────────────────┴──────────┴────────────┴────────────┴──────────────────┘
//   * with the "no swap in a full pass -> stop" optimisation used below.
//  Bubble, Insertion and Merge are STABLE (equal keys keep their order);
//  Quick Sort (Lomuto partition) is not stable.
// ============================================================================

namespace sorting {

enum class Key : int { Id = 0, Priority = 1, Timestamp = 2 };
enum class Algorithm : int { Bubble = 0, Insertion = 1, Merge = 2, Quick = 3 };

constexpr int ALGORITHM_COUNT = 4;
constexpr int KEY_COUNT = 3;

// One laboratory record. `fragment` is one character of a hidden message
// (used by the escape-room challenge); it travels with the record.
struct Record {
    int id = 0;
    int priority = 0;
    int timestamp = 0;      // minutes after midnight (e.g. 545 = 09:05)
    int fragment = 0;       // a character code
};

inline int keyOf(const Record& r, Key key) {
    return key == Key::Id ? r.id : (key == Key::Priority ? r.priority : r.timestamp);
}

enum class StepType : int {
    Compare = 0,     // a, b are being compared
    Swap = 1,        // a and b exchanged
    Overwrite = 2,   // index a receives `value` (a "move" / shift / merge write)
    Pivot = 3,       // a is the pivot of the current partition [b .. c]
    MergeRange = 4,  // merging the range [a .. b] (middle = c)
    MarkSorted = 5,  // index a is in its final position
    Range = 6,       // the algorithm now works on [a .. b] (sub-problem)
};

struct Step {
    StepType type = StepType::Compare;
    int a = -1;
    int b = -1;
    int c = -1;
    Record value;
};

struct Stats {
    long comparisons = 0;
    long swaps = 0;
    long moves = 0;  // element writes that are not swaps (shifts, merge copies)
};

// A sink that ignores every step (used when only the result is needed).
struct NullSink {
    void push(const Step&) {}
};

// ----------------------------------------------------------------------------
//  Internal helpers
// ----------------------------------------------------------------------------
namespace detail {

template <typename Sink>
inline void recordStep(Sink& sink, StepType t, int a, int b = -1, int c = -1) {
    Step s;
    s.type = t;
    s.a = a;
    s.b = b;
    s.c = c;
    sink.push(s);
}

template <typename Sink>
inline void recordWrite(Sink& sink, int index, const Record& value) {
    Step s;
    s.type = StepType::Overwrite;
    s.a = index;
    s.value = value;
    sink.push(s);
}

// true when x must come AFTER y (strictly greater key)
inline bool greater(const Record& x, const Record& y, Key key, Stats& st) {
    ++st.comparisons;
    return keyOf(x, key) > keyOf(y, key);
}

template <typename Sink>
inline void swapAt(Record* a, int i, int j, Sink& sink, Stats& st) {
    Record tmp = a[i];
    a[i] = a[j];
    a[j] = tmp;
    ++st.swaps;
    recordStep(sink, StepType::Swap, i, j);
}

} // namespace detail

// ----------------------------------------------------------------------------
//  1) Bubble Sort - repeatedly swap neighbours that are in the wrong order.
//     After pass p the largest p elements are final at the end.
// ----------------------------------------------------------------------------
template <typename Sink>
void bubbleSort(Record* a, int n, Key key, Sink& sink, Stats& st) {
    for (int pass = 0; pass < n - 1; ++pass) {
        bool swapped = false;
        for (int j = 0; j < n - 1 - pass; ++j) {
            detail::recordStep(sink, StepType::Compare, j, j + 1);
            if (detail::greater(a[j], a[j + 1], key, st)) {
                detail::swapAt(a, j, j + 1, sink, st);
                swapped = true;
            }
        }
        detail::recordStep(sink, StepType::MarkSorted, n - 1 - pass);
        if (!swapped) {                  // already sorted -> best case O(n)
            for (int k = n - 2 - pass; k >= 0; --k) detail::recordStep(sink, StepType::MarkSorted, k);
            return;
        }
    }
    if (n > 0) detail::recordStep(sink, StepType::MarkSorted, 0);
}

// ----------------------------------------------------------------------------
//  2) Insertion Sort - take the next record and SHIFT bigger ones right until
//     its place in the sorted prefix is found.
// ----------------------------------------------------------------------------
template <typename Sink>
void insertionSort(Record* a, int n, Key key, Sink& sink, Stats& st) {
    for (int i = 1; i < n; ++i) {
        const Record current = a[i];
        int j = i - 1;
        while (j >= 0) {
            detail::recordStep(sink, StepType::Compare, j, j + 1);
            if (!detail::greater(a[j], current, key, st)) break;
            a[j + 1] = a[j];                         // shift right
            ++st.moves;
            detail::recordWrite(sink, j + 1, a[j + 1]);
            --j;
        }
        if (j + 1 != i) {
            a[j + 1] = current;                      // insert
            ++st.moves;
            detail::recordWrite(sink, j + 1, current);
        }
    }
    for (int k = 0; k < n; ++k) detail::recordStep(sink, StepType::MarkSorted, k);
}

// ----------------------------------------------------------------------------
//  3) Merge Sort - split in halves, sort each half, merge them.
//     `temp` must have room for n records (the O(n) extra space).
// ----------------------------------------------------------------------------
namespace detail {
template <typename Sink>
void mergeSortRec(Record* a, Record* temp, int lo, int hi, Key key, Sink& sink, Stats& st, int n) {
    if (lo >= hi) return;
    const int mid = lo + (hi - lo) / 2;
    recordStep(sink, StepType::Range, lo, hi);
    mergeSortRec(a, temp, lo, mid, key, sink, st, n);
    mergeSortRec(a, temp, mid + 1, hi, key, sink, st, n);

    recordStep(sink, StepType::MergeRange, lo, hi, mid);
    for (int k = lo; k <= hi; ++k) temp[k] = a[k];   // copy both halves

    int i = lo, j = mid + 1, k = lo;
    while (i <= mid && j <= hi) {
        recordStep(sink, StepType::Compare, i, j);
        // take from the right half only when strictly smaller -> stable
        if (greater(temp[i], temp[j], key, st)) a[k] = temp[j++];
        else a[k] = temp[i++];
        ++st.moves;
        recordWrite(sink, k, a[k]);
        ++k;
    }
    while (i <= mid) { a[k] = temp[i++]; ++st.moves; recordWrite(sink, k, a[k]); ++k; }
    while (j <= hi) { a[k] = temp[j++]; ++st.moves; recordWrite(sink, k, a[k]); ++k; }

    if (lo == 0 && hi == n - 1) {
        for (int m = 0; m < n; ++m) recordStep(sink, StepType::MarkSorted, m);
    }
}
} // namespace detail

template <typename Sink>
void mergeSort(Record* a, int n, Key key, Record* temp, Sink& sink, Stats& st) {
    if (n <= 1) {
        if (n == 1) detail::recordStep(sink, StepType::MarkSorted, 0);
        return;
    }
    detail::mergeSortRec(a, temp, 0, n - 1, key, sink, st, n);
}

// ----------------------------------------------------------------------------
//  4) Quick Sort - Lomuto partition, last element as pivot.
//     Records smaller than the pivot move to the left part.
// ----------------------------------------------------------------------------
namespace detail {
template <typename Sink>
void quickSortRec(Record* a, int lo, int hi, Key key, Sink& sink, Stats& st) {
    if (lo > hi) return;
    if (lo == hi) {
        recordStep(sink, StepType::MarkSorted, lo);
        return;
    }
    recordStep(sink, StepType::Range, lo, hi);
    recordStep(sink, StepType::Pivot, hi, lo, hi);
    int store = lo;                                   // next slot for "< pivot"
    for (int j = lo; j < hi; ++j) {
        recordStep(sink, StepType::Compare, j, hi);
        if (greater(a[hi], a[j], key, st)) {          // a[j] < pivot
            if (store != j) swapAt(a, store, j, sink, st);
            ++store;
        }
    }
    if (store != hi) swapAt(a, store, hi, sink, st); // pivot to final place
    recordStep(sink, StepType::MarkSorted, store);
    quickSortRec(a, lo, store - 1, key, sink, st);
    quickSortRec(a, store + 1, hi, key, sink, st);
}
} // namespace detail

template <typename Sink>
void quickSort(Record* a, int n, Key key, Sink& sink, Stats& st) {
    detail::quickSortRec(a, 0, n - 1, key, sink, st);
}

// ----------------------------------------------------------------------------
//  One entry point for every algorithm. `temp` is only used by Merge Sort.
// ----------------------------------------------------------------------------
template <typename Sink>
Stats sortRecords(Algorithm algorithm, Record* a, int n, Key key, Record* temp, Sink& sink) {
    Stats st;
    switch (algorithm) {
    case Algorithm::Bubble: bubbleSort(a, n, key, sink, st); break;
    case Algorithm::Insertion: insertionSort(a, n, key, sink, st); break;
    case Algorithm::Merge: mergeSort(a, n, key, temp, sink, st); break;
    case Algorithm::Quick: quickSort(a, n, key, sink, st); break;
    }
    return st;
}

// true when a[0..n-1] is in non-decreasing order of `key` (duplicates allowed)
inline bool isSorted(const Record* a, int n, Key key) {
    for (int i = 1; i < n; ++i)
        if (keyOf(a[i - 1], key) > keyOf(a[i], key)) return false;
    return true;
}

// Replays steps [0 .. count) on a copy of the initial array. Used by the
// visualizer for "Previous Step" and by the tests to prove that the
// recorded animation really produces the sorted result.
inline void applyStep(Record* a, const Step& s) {
    if (s.type == StepType::Swap) {
        Record t = a[s.a];
        a[s.a] = a[s.b];
        a[s.b] = t;
    } else if (s.type == StepType::Overwrite) {
        a[s.a] = s.value;
    }
}

} // namespace sorting
