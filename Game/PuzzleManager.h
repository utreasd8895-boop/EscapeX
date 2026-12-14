#pragma once
// ============================================================================
//  PuzzleManager.h - stores puzzles in a HashTable (O(1) lookup by ID) and
//  their progression in a BinaryTree:
//
//                    101 Laboratory Code
//                   /                   \   (left / right child)
//       102 Archive Cipher        103 Final Security Code
//
//  A puzzle is UNLOCKED when it is the root or its parent puzzle is solved.
//  (103 additionally needs the Control Room, which the Access Card from 102
//  opens - that physical rule belongs to GameManager / the room graph.)
// ============================================================================

#include <string>
#include <vector>

#include "../DataStructures/BinaryTree.h"
#include "../DataStructures/HashTable.h"
#include "Puzzle.h"

namespace game {

class PuzzleManager {
public:
    PuzzleManager();

    void loadDefaultPuzzles();          // builds 101/102/103 + progression tree
    void clearAll();

    bool addPuzzle(const Puzzle& puzzle);
    Puzzle* getPuzzle(int id);
    const Puzzle* getPuzzle(int id) const;

    bool setRootPuzzle(int id);
    bool connectProgression(int parentId, int childId, bool asLeftChild);

    bool isUnlocked(int id) const;
    bool isSolved(int id) const;
    bool markSolved(int id);
    void resetProgress();

    int solvedCount() const;
    int totalCount() const;
    std::vector<int> puzzleIdsInOrder() const;   // pre-order of the tree
    int puzzleForRoom(int roomId) const;         // 0 if none
    std::string prerequisiteText(int id) const;  // "Solve Puzzle 101 first"

    const ds::HashTable<Puzzle>& table() const { return puzzles; }
    const ds::BinaryTree<int>& progression() const { return tree; }

private:
    ds::HashTable<Puzzle> puzzles{7};
    ds::BinaryTree<int> tree;
};

} // namespace game
