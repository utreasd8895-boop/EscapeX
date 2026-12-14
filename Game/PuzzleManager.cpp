#include "PuzzleManager.h"

#include "GameConfig.h"

namespace game {

PuzzleManager::PuzzleManager() = default;

void PuzzleManager::loadDefaultPuzzles() {
    clearAll();

    addPuzzle(Puzzle(
        PUZZLE_LAB, "Puzzle 101 - Laboratory Code",
        "The desk drawer is sealed by a digital lock. The researcher left a number "
        "sequence on the whiteboard: 3, 6, 12, 24, ?\n"
        "Enter the missing number to open the drawer.",
        "48",
        "Each number is exactly double the previous one: 24 x 2 = ?",
        ROOM_LAB, ITEM_LAB_KEY, true));

    addPuzzle(Puzzle(
        PUZZLE_ARCHIVE, "Puzzle 102 - Archive Cipher",
        "The safe shows an encrypted word: FTDBQF\n"
        "A bookmark on the shelf explains the cipher. Decode the word and type it "
        "to open the safe.",
        "ESCAPE",
        "Move every letter ONE step back in the alphabet: F->E, T->S, D->C ...",
        ROOM_ARCHIVE, ITEM_ACCESS_CARD, false));

    addPuzzle(Puzzle(
        PUZZLE_FINAL, "Puzzle 103 - Final Security Code",
        "The exit keypad asks for the final security code.\n"
        "The monitors explain how the code is built from what you found in the "
        "Laboratory and the Archive.",
        "486",
        "Write the Laboratory drawer code (48) and then the number of letters in "
        "the Archive password (ESCAPE has 6).",
        ROOM_CONTROL, std::string(), true));

    // Progression tree (exactly as in the project brief)
    setRootPuzzle(PUZZLE_LAB);
    connectProgression(PUZZLE_LAB, PUZZLE_ARCHIVE, true);
    connectProgression(PUZZLE_LAB, PUZZLE_FINAL, false);
}

void PuzzleManager::clearAll() {
    puzzles.clear();
    tree.clear();
}

bool PuzzleManager::addPuzzle(const Puzzle& puzzle) {
    return puzzles.insert(puzzle.getId(), puzzle);
}

Puzzle* PuzzleManager::getPuzzle(int id) { return puzzles.search(id); }
const Puzzle* PuzzleManager::getPuzzle(int id) const { return puzzles.search(id); }

bool PuzzleManager::setRootPuzzle(int id) {
    if (!puzzles.contains(id)) return false;
    return tree.setRoot(id);
}

bool PuzzleManager::connectProgression(int parentId, int childId, bool asLeftChild) {
    if (!puzzles.contains(parentId) || !puzzles.contains(childId)) return false;
    return asLeftChild ? tree.addLeft(parentId, childId) : tree.addRight(parentId, childId);
}

bool PuzzleManager::isUnlocked(int id) const {
    if (!puzzles.contains(id) || !tree.contains(id)) return false;
    if (tree.isRoot(id)) return true;
    int parent = 0;
    return tree.parentOf(id, parent) && isSolved(parent);
}

bool PuzzleManager::isSolved(int id) const {
    const Puzzle* p = puzzles.search(id);
    return p != nullptr && p->isSolved();
}

bool PuzzleManager::markSolved(int id) {
    Puzzle* p = puzzles.search(id);
    if (p == nullptr || p->isSolved()) return false;
    p->markSolved();
    return true;
}

void PuzzleManager::resetProgress() {
    puzzles.forEachMutable([](int, Puzzle& p) { p.reset(); });
}

int PuzzleManager::solvedCount() const {
    int n = 0;
    puzzles.forEach([&n](int, const Puzzle& p) {
        if (p.isSolved()) ++n;
    });
    return n;
}

int PuzzleManager::totalCount() const { return static_cast<int>(puzzles.size()); }

std::vector<int> PuzzleManager::puzzleIdsInOrder() const {
    std::vector<int> ids;
    tree.preorder([&ids](int id) { ids.push_back(id); });
    return ids;
}

int PuzzleManager::puzzleForRoom(int roomId) const {
    int found = 0;
    puzzles.forEach([&](int id, const Puzzle& p) {
        if (p.getRoomId() == roomId) found = id;
    });
    return found;
}

std::string PuzzleManager::prerequisiteText(int id) const {
    int parent = 0;
    if (tree.parentOf(id, parent) && !isSolved(parent)) {
        return "Solve Puzzle " + std::to_string(parent) + " first.";
    }
    return std::string();
}

} // namespace game
