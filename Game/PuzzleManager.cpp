#include "PuzzleManager.h"

#include "GameConfig.h"

namespace game {

PuzzleManager::PuzzleManager() = default;

void PuzzleManager::loadDefaultPuzzles() {
    clearAll();

    // Texts are translation keys (see Localization/Translations.cpp).
    addPuzzle(Puzzle(PUZZLE_LAB, "puzzle.101.title", "puzzle.101.desc", "48", "puzzle.101.hint",
                     ROOM_LAB, ITEM_LAB_KEY, true));
    addPuzzle(Puzzle(PUZZLE_ARCHIVE, "puzzle.102.title", "puzzle.102.desc", "ESCAPE", "puzzle.102.hint",
                     ROOM_ARCHIVE, ITEM_ACCESS_CARD, false));
    addPuzzle(Puzzle(PUZZLE_FINAL, "puzzle.103.title", "puzzle.103.desc", "486", "puzzle.103.hint",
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
        return i18n::t("lock.solveFirst", std::to_string(parent));
    }
    return std::string();
}

} // namespace game
