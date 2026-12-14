#pragma once
// Tiny self-contained test helper (no external libraries needed).

#include <iostream>
#include <string>

namespace testfw {

inline int& failures() { static int f = 0; return f; }
inline int& checks() { static int c = 0; return c; }

inline void check(bool condition, const char* expr, const char* file, int line) {
    ++checks();
    if (!condition) {
        ++failures();
        std::cerr << "  [FAIL] " << file << ":" << line << "  " << expr << "\n";
    }
}

inline void section(const std::string& name) { std::cout << "== " << name << "\n"; }

inline int summary(const char* suite) {
    std::cout << "\n" << suite << ": " << (checks() - failures()) << "/" << checks()
              << " checks passed\n";
    if (failures() == 0) std::cout << "ALL TESTS PASSED\n";
    return failures() == 0 ? 0 : 1;
}

} // namespace testfw

#define CHECK(expr) ::testfw::check(static_cast<bool>(expr), #expr, __FILE__, __LINE__)

#define CHECK_THROWS(stmt)                                        \
    do {                                                          \
        bool thrown_ = false;                                     \
        try { stmt; } catch (...) { thrown_ = true; }             \
        ::testfw::check(thrown_, "throws: " #stmt, __FILE__, __LINE__); \
    } while (0)
