#include "CorruptedRecords.h"

namespace game {

namespace {
// Small deterministic pseudo-random generator (LCG), so a seed always
// produces the same records (useful for tests and for comparing algorithms).
struct Lcg {
    unsigned int state;
    explicit Lcg(unsigned int seed) : state(seed ? seed : 1u) {}
    unsigned int next() {
        state = state * 1664525u + 1013904223u;
        return state >> 8;
    }
    int range(int lo, int hi) { return lo + static_cast<int>(next() % static_cast<unsigned int>(hi - lo + 1)); }
};
} // namespace

void generateRecords(sorting::Record* out, int n, unsigned int seed, const char* message) {
    Lcg rng(seed);
    int time = 8 * 60 + rng.range(0, 30);                  // around 08:00
    for (int i = 0; i < n; ++i) {
        sorting::Record r;
        // unique 3-digit IDs
        bool unique = false;
        while (!unique) {
            r.id = rng.range(100, 999);
            unique = true;
            for (int k = 0; k < i; ++k)
                if (out[k].id == r.id) unique = false;
        }
        r.priority = rng.range(1, 5);                      // duplicates on purpose
        time += rng.range(4, 35);
        r.timestamp = time;                                // strictly increasing
        r.fragment = message ? static_cast<unsigned char>(message[i]) : 0;
        out[i] = r;
    }
    // Fisher-Yates shuffle (our own, no std::shuffle)
    for (int i = n - 1; i > 0; --i) {
        const int j = rng.range(0, i);
        const sorting::Record t = out[i];
        out[i] = out[j];
        out[j] = t;
    }
    // Never hand out an already time-sorted list.
    if (n > 1 && sorting::isSorted(out, n, sorting::Key::Timestamp)) {
        const sorting::Record t = out[0];
        out[0] = out[n - 1];
        out[n - 1] = t;
    }
}

std::string readFragments(const sorting::Record* records, int n) {
    std::string s;
    for (int i = 0; i < n; ++i) s += records[i].fragment ? static_cast<char>(records[i].fragment) : '?';
    return s;
}

bool sameRecords(const sorting::Record* a, const sorting::Record* b, int n) {
    for (int i = 0; i < n; ++i) {
        int matches = 0;
        for (int j = 0; j < n; ++j) {
            if (a[i].id == b[j].id) {
                if (a[i].priority != b[j].priority || a[i].timestamp != b[j].timestamp ||
                    a[i].fragment != b[j].fragment)
                    return false;
                ++matches;
            }
        }
        if (matches != 1) return false;
    }
    return true;
}

std::string formatTimestamp(int minutes) {
    const int h = (minutes / 60) % 24;
    const int m = minutes % 60;
    std::string s;
    if (h < 10) s += "0";
    s += std::to_string(h) + ":";
    if (m < 10) s += "0";
    s += std::to_string(m);
    return s;
}

} // namespace game
