// ============================================================================
//  SortingTests.cpp - tests for Bubble / Insertion / Merge / Quick Sort
// ============================================================================

#include <vector>

#include "../Algorithms/Sorting.h"
#include "../Game/CorruptedRecords.h"
#include "TestFramework.h"

using namespace sorting;

struct VectorSink {
    std::vector<Step> steps;
    void push(const Step& s) { steps.push_back(s); }
};

static const Algorithm kAll[] = {Algorithm::Bubble, Algorithm::Insertion, Algorithm::Merge, Algorithm::Quick};
static const Key kKeys[] = {Key::Id, Key::Priority, Key::Timestamp};

static std::vector<Record> makeRecords(int n, unsigned seed) {
    std::vector<Record> r(static_cast<std::size_t>(n));
    if (n > 0) game::generateRecords(r.data(), n, seed, nullptr);
    return r;
}

// Sorts a copy, checks: sorted, same records, trace replay == result.
static void checkAlgorithm(Algorithm algo, std::vector<Record> data, Key key, bool& allOk) {
    const std::vector<Record> original = data;
    std::vector<Record> temp(data.size() + 1);
    VectorSink sink;
    const int n = static_cast<int>(data.size());
    sortRecords(algo, data.data(), n, key, temp.data(), sink);

    bool ok = isSorted(data.data(), n, key);
    ok = ok && (n == 0 || game::sameRecords(original.data(), data.data(), n));

    // Replaying the recorded animation from the original must give the same array
    std::vector<Record> replay = original;
    for (const Step& s : sink.steps) applyStep(replay.data(), s);
    for (int i = 0; i < n; ++i)
        if (replay[i].id != data[i].id) ok = false;

    // Every index is marked as sorted exactly by the end
    std::vector<int> marked(static_cast<std::size_t>(n), 0);
    for (const Step& s : sink.steps)
        if (s.type == StepType::MarkSorted && s.a >= 0 && s.a < n) marked[s.a] = 1;
    for (int m : marked) ok = ok && m == 1;

    if (!ok) allOk = false;
}

static void testCorrectness() {
    testfw::section("Bubble / Insertion / Merge / Quick Sort",
                    "4 algorithms x 3 keys x arrays of 0..40 records, replaying the recorded steps",
                    "EMPTY array and 1 record included");
    // one check per sorted array: 4 algorithms x 3 keys x 41 sizes x 5 inputs
    for (Algorithm algo : kAll)
        for (Key key : kKeys)
            for (int n = 0; n <= 40; ++n)
                for (unsigned seed = 1; seed <= 5; ++seed) {
                    bool ok = true;
                    checkAlgorithm(algo, makeRecords(n, seed * 31 + n), key, ok);
                    CHECK(ok);
                }
}

static void testEdgeCases() {
    testfw::section("Sorting edge cases",
                    "",
                    "empty, one record, ALREADY SORTED, REVERSED, all values EQUAL");
    for (Algorithm algo : kAll) {
        bool ok = true;
        checkAlgorithm(algo, {}, Key::Id, ok);
        checkAlgorithm(algo, makeRecords(1, 3), Key::Id, ok);

        std::vector<Record> sorted = makeRecords(12, 9);
        std::vector<Record> tmp(12);
        NullSink ns;
        sortRecords(Algorithm::Merge, sorted.data(), 12, Key::Id, tmp.data(), ns);
        checkAlgorithm(algo, sorted, Key::Id, ok);                         // already sorted

        std::vector<Record> reversed(sorted.rbegin(), sorted.rend());
        checkAlgorithm(algo, reversed, Key::Id, ok);                       // reversed

        std::vector<Record> same = makeRecords(15, 4);
        for (Record& r : same) r.priority = 3;                             // all duplicates
        checkAlgorithm(algo, same, Key::Priority, ok);
        CHECK(ok);
    }
}

static void testStability() {
    testfw::section("Duplicates (stability)",
                    "records keep their IDs and fields when they move",
                    "many equal priorities keep their original order (Bubble, Insertion, Merge)");
    std::vector<Record> data = makeRecords(30, 77);   // priorities 1..5 -> many duplicates
    for (Algorithm algo : {Algorithm::Bubble, Algorithm::Insertion, Algorithm::Merge}) {
        std::vector<Record> a = data;
        std::vector<Record> tmp(a.size());
        NullSink ns;
        sortRecords(algo, a.data(), 30, Key::Priority, tmp.data(), ns);
        // among equal priorities, the original relative order must be kept
        bool stable = true;
        for (int i = 1; i < 30; ++i) {
            if (a[i - 1].priority != a[i].priority) continue;
            int posPrev = -1, posCur = -1;
            for (int k = 0; k < 30; ++k) {
                if (data[k].id == a[i - 1].id) posPrev = k;
                if (data[k].id == a[i].id) posCur = k;
            }
            if (posPrev > posCur) stable = false;
        }
        CHECK(stable);
    }
}

static void testCounters() {
    testfw::section("Comparisons / swaps / moves (complexity)",
                    "Merge Sort <= n log n comparisons",
                    "BEST case O(n) on sorted input, WORST case n(n-1)/2 for reversed / Quick on sorted");
    std::vector<Record> sorted = makeRecords(20, 5);
    std::vector<Record> tmp(20);
    NullSink ns;
    sortRecords(Algorithm::Merge, sorted.data(), 20, Key::Id, tmp.data(), ns);

    // Best cases: already sorted input
    std::vector<Record> a = sorted;
    Stats st = sortRecords(Algorithm::Bubble, a.data(), 20, Key::Id, tmp.data(), ns);
    CHECK(st.comparisons == 19);         // one pass, O(n)
    CHECK(st.swaps == 0);
    a = sorted;
    st = sortRecords(Algorithm::Insertion, a.data(), 20, Key::Id, tmp.data(), ns);
    CHECK(st.comparisons == 19);         // O(n)
    CHECK(st.moves == 0);

    // Worst case for Bubble: reversed -> n(n-1)/2 comparisons and swaps
    std::vector<Record> rev(sorted.rbegin(), sorted.rend());
    a = rev;
    st = sortRecords(Algorithm::Bubble, a.data(), 20, Key::Id, tmp.data(), ns);
    CHECK(st.comparisons == 190);
    CHECK(st.swaps == 190);

    // Merge sort never needs more than n*log2(n) comparisons (20 * 5 = 100)
    a = rev;
    st = sortRecords(Algorithm::Merge, a.data(), 20, Key::Id, tmp.data(), ns);
    CHECK(st.comparisons <= 100);
    CHECK(st.swaps == 0);
    CHECK(st.moves > 0);

    // Quick sort on sorted input with last pivot = worst case n(n-1)/2
    a = sorted;
    st = sortRecords(Algorithm::Quick, a.data(), 20, Key::Id, tmp.data(), ns);
    CHECK(st.comparisons == 190);
}

static void testTraceContent() {
    testfw::section("Recorded animation steps",
                    "Quick Sort records pivots, Merge Sort records merge ranges",
                    "Merge Sort never swaps");
    std::vector<Record> a = makeRecords(10, 11);
    std::vector<Record> tmp(10);
    VectorSink q, m;
    std::vector<Record> b = a;
    sortRecords(Algorithm::Quick, a.data(), 10, Key::Timestamp, tmp.data(), q);
    sortRecords(Algorithm::Merge, b.data(), 10, Key::Timestamp, tmp.data(), m);
    bool quickHasPivot = false, mergeHasRange = false, mergeHasSwap = false;
    for (const Step& s : q.steps) quickHasPivot |= s.type == StepType::Pivot;
    for (const Step& s : m.steps) {
        mergeHasRange |= s.type == StepType::MergeRange;
        mergeHasSwap |= s.type == StepType::Swap;
    }
    CHECK(quickHasPivot);
    CHECK(mergeHasRange);
    CHECK(!mergeHasSwap);          // merge sort moves, it does not swap
}

static void testChallengeData() {
    testfw::section("Challenge records",
                    "sorting by Timestamp reads SAFE=FTDBQF",
                    "generated records are never already sorted");
    Record r[game::RECORD_COUNT];
    game::generateRecords(r, game::RECORD_COUNT, 123u, game::RECORDS_MESSAGE);
    CHECK(!isSorted(r, game::RECORD_COUNT, Key::Timestamp));
    Record tmp[game::RECORD_COUNT];
    NullSink ns;
    sortRecords(Algorithm::Quick, r, game::RECORD_COUNT, Key::Timestamp, tmp, ns);
    CHECK(game::readFragments(r, game::RECORD_COUNT) == "SAFE=FTDBQF");
    CHECK(game::formatTimestamp(545) == "09:05");
}

// Called by Tests/AllTests.cpp (the main that runs every test).
int runSortingTests() {
    testfw::suite("PART 2 - Sorting algorithms");
    testCorrectness();
    testEdgeCases();
    testStability();
    testCounters();
    testTraceContent();
    testChallengeData();
    return testfw::summary("SortingTests");
}

#ifndef ESCAPEX_ALL_TESTS
// Stand-alone executable: run only this file's tests.
int main() {
    const int result = runSortingTests();
    testfw::finalReport();
    return result;
}
#endif
