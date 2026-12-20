// ============================================================================
//  sorting_wasm.cpp - exposes Algorithms/Sorting.h (the SAME C++ code the Qt
//  application uses) to the browser as a WebAssembly module.
//
//  Build (see Web/build_web.py):
//    clang++ --target=wasm32 -O2 -nostdlib -fno-exceptions -fno-rtti \
//            -Wl,--no-entry -o sorting.wasm sorting_wasm.cpp
//
//  JavaScript writes records into records_ptr(), calls sort_records(), then
//  reads the recorded steps from steps_ptr() and animates them. JavaScript
//  never sorts anything itself.
// ============================================================================

#include "../Algorithms/Sorting.h"

using namespace sorting;

// No C library in a freestanding wasm build: the compiler may still emit
// calls to memcpy / memset for struct copies, so we provide them.
extern "C" {
void* memcpy(void* dst, const void* src, unsigned long n) {
    unsigned char* d = static_cast<unsigned char*>(dst);
    const unsigned char* s = static_cast<const unsigned char*>(src);
    while (n--) *d++ = *s++;
    return dst;
}
void* memset(void* dst, int value, unsigned long n) {
    unsigned char* d = static_cast<unsigned char*>(dst);
    while (n--) *d++ = static_cast<unsigned char>(value);
    return dst;
}
}

namespace {
constexpr int MAX_RECORDS = 64;
constexpr int MAX_STEPS = 20000;

Record gRecords[MAX_RECORDS];
Record gTemp[MAX_RECORDS];
// Raw storage (Step has default member values, so a normal array would be
// written into the .wasm file - this keeps the module tiny).
alignas(Step) unsigned char gStepBytes[MAX_STEPS * sizeof(Step)];
Step* const gSteps = reinterpret_cast<Step*>(gStepBytes);
int gStepCount = 0;
Stats gStats;

struct BufferSink {
    void push(const Step& s) {
        if (gStepCount < MAX_STEPS) gSteps[gStepCount++] = s;
    }
};
} // namespace

#define WASM_EXPORT(name) extern "C" __attribute__((export_name(#name)))

WASM_EXPORT(records_ptr) Record* records_ptr() { return gRecords; }
WASM_EXPORT(steps_ptr) Step* steps_ptr() { return gSteps; }
WASM_EXPORT(max_records) int max_records() { return MAX_RECORDS; }
WASM_EXPORT(record_size) int record_size() { return static_cast<int>(sizeof(Record)); }
WASM_EXPORT(step_size) int step_size() { return static_cast<int>(sizeof(Step)); }

// Sorts gRecords[0..n) in place and records every step. Returns the step count.
WASM_EXPORT(sort_records) int sort_records(int algorithm, int key, int n) {
    if (n < 0) n = 0;
    if (n > MAX_RECORDS) n = MAX_RECORDS;
    gStepCount = 0;
    BufferSink sink;
    gStats = sortRecords(static_cast<Algorithm>(algorithm), gRecords, n, static_cast<Key>(key), gTemp, sink);
    return gStepCount;
}

WASM_EXPORT(stat_comparisons) int stat_comparisons() { return static_cast<int>(gStats.comparisons); }
WASM_EXPORT(stat_swaps) int stat_swaps() { return static_cast<int>(gStats.swaps); }
WASM_EXPORT(stat_moves) int stat_moves() { return static_cast<int>(gStats.moves); }
WASM_EXPORT(records_sorted) int records_sorted(int key, int n) { return isSorted(gRecords, n, static_cast<Key>(key)) ? 1 : 0; }
