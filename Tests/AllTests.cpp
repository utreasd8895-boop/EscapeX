// ============================================================================
//  AllTests.cpp - THE test main of EscapeX.
//
//  Runs every test of the project in one console program and prints, for
//  each tested feature, which NORMAL cases and which EDGE cases it covers:
//
//    PART 1  the six manual data structures
//            (Stack, Queue, Linked List, Hash Table, Binary Tree, Graph)
//    PART 2  the four sorting algorithms
//            (Bubble, Insertion, Merge, Quick Sort)
//    PART 3  the escape-room game logic that uses them
//            (rooms, puzzles, undo, hints, sorting challenge, timer, languages)
//
//  Run it from Qt Creator (choose the "AllTests" target, then Run) or from a
//  terminal:  build\AllTests.exe
// ============================================================================

#include <iostream>

#include "TestFramework.h"

int runDataStructureTests();
int runSortingTests();
int runGameTests();

int main() {
    std::cout << "================================================================\n"
                 "  EscapeX - The Mystery Laboratory : complete test run\n"
                 "  Normal cases + edge cases for every data structure,\n"
                 "  every sorting algorithm and every game rule\n"
                 "================================================================\n";

    runDataStructureTests();
    runSortingTests();
    runGameTests();

    return testfw::finalReport();
}
