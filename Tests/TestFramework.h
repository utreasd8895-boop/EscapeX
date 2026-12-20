#pragma once
// ============================================================================
//  TestFramework.h - tiny self-contained test helper (no external libraries).
//
//  testfw::suite("...")            starts a group of tests (one per file)
//  testfw::section(name, normal, edge)
//                                  starts one tested feature and says which
//                                  NORMAL and which EDGE cases it covers
//  CHECK(expr) / CHECK_THROWS(stmt) record one check each
//
//  Every finished section prints one readable line:
//    [PASS] Stack                         34 checks
//           Normal: ...
//           Edge  : ...
// ============================================================================

#include <iomanip>
#include <iostream>
#include <string>

namespace testfw {

struct State {
    int checks = 0;
    int failures = 0;
    int suiteChecks = 0;
    int suiteFailures = 0;
    int sectionChecks = 0;
    int sectionFailures = 0;
    int sections = 0;
    std::string sectionName;
    std::string normal;
    std::string edge;
    bool open = false;
};

inline State& state() {
    static State s;
    return s;
}

inline void closeSection() {
    State& s = state();
    if (!s.open) return;
    std::cout << (s.sectionFailures == 0 ? "  [PASS] " : "  [FAIL] ") << std::left << std::setw(46)
              << s.sectionName << std::right << std::setw(5) << s.sectionChecks << " checks\n";
    if (!s.normal.empty()) std::cout << "         Normal: " << s.normal << "\n";
    if (!s.edge.empty()) std::cout << "         Edge  : " << s.edge << "\n";
    s.open = false;
}

inline void check(bool condition, const char* expr, const char* file, int line) {
    State& s = state();
    ++s.checks;
    ++s.suiteChecks;
    ++s.sectionChecks;
    if (!condition) {
        ++s.failures;
        ++s.suiteFailures;
        ++s.sectionFailures;
        std::cout << "         !! failed: " << expr << "  (" << file << ":" << line << ")\n";
    }
}

inline void suite(const std::string& name) {
    closeSection();
    State& s = state();
    s.suiteChecks = 0;
    s.suiteFailures = 0;
    std::cout << "\n=== " << name << " " << std::string(name.size() < 60 ? 60 - name.size() : 0, '=') << "\n";
}

inline void section(const std::string& name, const std::string& normal = std::string(),
                    const std::string& edge = std::string()) {
    closeSection();
    State& s = state();
    s.sectionName = name;
    s.normal = normal;
    s.edge = edge;
    s.sectionChecks = 0;
    s.sectionFailures = 0;
    ++s.sections;
    s.open = true;
}

// End of one suite (one test file).
inline int summary(const char* suiteName) {
    closeSection();
    State& s = state();
    std::cout << "  --> " << suiteName << ": " << (s.suiteChecks - s.suiteFailures) << "/" << s.suiteChecks
              << " checks passed\n";
    return s.suiteFailures == 0 ? 0 : 1;
}

// End of the whole run.
inline int finalReport() {
    closeSection();
    State& s = state();
    std::cout << "\n" << std::string(64, '=') << "\n"
              << "  TOTAL: " << (s.checks - s.failures) << "/" << s.checks << " checks passed in " << s.sections
              << " tested features\n"
              << (s.failures == 0 ? "  ALL TESTS PASSED\n" : "  SOME TESTS FAILED\n") << std::string(64, '=') << "\n";
    return s.failures == 0 ? 0 : 1;
}

} // namespace testfw

#define CHECK(expr) ::testfw::check(static_cast<bool>(expr), #expr, __FILE__, __LINE__)

#define CHECK_THROWS(stmt)                                                     \
    do {                                                                       \
        bool thrown_ = false;                                                  \
        try { stmt; } catch (...) { thrown_ = true; }                          \
        ::testfw::check(thrown_, "throws: " #stmt, __FILE__, __LINE__);        \
    } while (0)
