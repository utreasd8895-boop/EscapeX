// ============================================================================
//  GameTests.cpp - game-logic tests (no GUI needed)
// ============================================================================

#include <string>

#include "../Game/GameManager.h"
#include "TestFramework.h"

using namespace game;

static bool contains(const std::vector<std::string>& v, const std::string& s) {
    for (const auto& x : v)
        if (x == s) return true;
    return false;
}
static bool anyContains(const std::vector<std::string>& v, const std::string& part) {
    for (const auto& x : v)
        if (x.find(part) != std::string::npos) return true;
    return false;
}

// Plays the whole intended route; returns the manager in the won state.
static void playToVictory(GameManager& gm) {
    gm.inspectObject(11);
    CHECK(gm.solvePuzzle(PUZZLE_LAB, "48").success);
    CHECK(gm.collectFromObject(13).success);
    CHECK(gm.moveToRoom(ROOM_ARCHIVE).success);
    CHECK(gm.solvePuzzle(PUZZLE_ARCHIVE, "  escape ").success);   // trimmed + case-insensitive
    CHECK(gm.collectFromObject(23).success);
    CHECK(gm.moveToRoom(ROOM_CONTROL).success);
    CHECK(gm.solvePuzzle(PUZZLE_FINAL, "486").success);
}

static void testStartState() {
    testfw::section("Start state");
    GameManager gm;
    CHECK(!gm.isPlaying());
    CHECK(!gm.moveToRoom(ROOM_STORAGE).success);   // not started yet
    gm.startGame("Tester");
    CHECK(gm.isPlaying());
    CHECK(gm.getCurrentRoomId() == ROOM_LAB);
    CHECK(gm.remainingSeconds() == GAME_DURATION_SECONDS);
    CHECK(gm.totalPuzzles() == 3);
    CHECK(gm.puzzlesSolved() == 0);
    CHECK(gm.getInventory().empty());
    CHECK(gm.getActivityHistory().size() == 2);
    CHECK(gm.getCurrentPuzzleId() == PUZZLE_LAB);
    CHECK(gm.isPuzzleUnlocked(PUZZLE_LAB));
    CHECK(!gm.isPuzzleUnlocked(PUZZLE_ARCHIVE));
    CHECK(gm.getAdjacentRooms().size() == 2);
}

static void testLockedRoomsAndPuzzles() {
    testfw::section("Locked rooms / puzzles");
    GameManager gm;
    gm.startGame();
    ActionResult r = gm.moveToRoom(ROOM_ARCHIVE);
    CHECK(!r.success);
    CHECK(r.message.find("locked") != std::string::npos);
    CHECK(!gm.moveToRoom(ROOM_CONTROL).success);   // not adjacent to the lab
    CHECK(!gm.moveToRoom(999).success);            // missing room
    CHECK(gm.getCurrentRoomId() == ROOM_LAB);

    // Storage is open, but Control Room is still locked from there.
    CHECK(gm.moveToRoom(ROOM_STORAGE).success);
    CHECK(!gm.moveToRoom(ROOM_CONTROL).success);

    // Cannot solve a puzzle that is not unlocked / not in this room
    CHECK(!gm.solvePuzzle(PUZZLE_ARCHIVE, "ESCAPE").success);
    CHECK(!gm.solvePuzzle(PUZZLE_FINAL, "486").success);
    CHECK(!gm.solvePuzzle(PUZZLE_LAB, "48").success);  // we are in Storage
    CHECK(!gm.solvePuzzle(555, "x").success);
}

static void testPuzzlesAndItems() {
    testfw::section("Puzzles, answers and items");
    GameManager gm;
    gm.startGame();

    // Drawer locked before the puzzle
    CHECK(!gm.collectFromObject(13).success);

    // Wrong answers give helpful feedback
    ActionResult wrong = gm.solvePuzzle(PUZZLE_LAB, "abc");
    CHECK(!wrong.success);
    CHECK(wrong.message.find("digits") != std::string::npos);
    wrong = gm.solvePuzzle(PUZZLE_LAB, "36");
    CHECK(!wrong.success);
    CHECK(!gm.solvePuzzle(PUZZLE_LAB, "   ").success);
    CHECK(gm.wrongAnswers() == 2);

    CHECK(gm.solvePuzzle(PUZZLE_LAB, " 48 ").success);
    CHECK(gm.puzzlesSolved() == 1);
    CHECK(!gm.solvePuzzle(PUZZLE_LAB, "48").success);  // already solved

    // Collect once only
    CHECK(gm.collectFromObject(13).success);
    CHECK(contains(gm.getInventory(), ITEM_LAB_KEY));
    CHECK(!gm.collectFromObject(13).success);
    CHECK(gm.getInventory().size() == 1);
    CHECK(gm.isRoomUnlocked(ROOM_ARCHIVE));
    CHECK(!gm.collectFromObject(11).success);   // desk has no item

    CHECK(gm.moveToRoom(ROOM_ARCHIVE).success);
    CHECK(gm.isPuzzleUnlocked(PUZZLE_ARCHIVE));
    CHECK(!gm.solvePuzzle(PUZZLE_ARCHIVE, "SECRET").success);
    CHECK(gm.solvePuzzle(PUZZLE_ARCHIVE, "Escape").success);
    CHECK(gm.collectFromObject(23).success);
    CHECK(gm.isRoomUnlocked(ROOM_CONTROL));
    CHECK(gm.moveToRoom(ROOM_CONTROL).success);
    CHECK(gm.isPuzzleUnlocked(PUZZLE_FINAL));
    CHECK(!gm.solvePuzzle(PUZZLE_FINAL, "4861").success);
    CHECK(gm.solvePuzzle(PUZZLE_FINAL, "486").success);
    CHECK(gm.hasWon());

    CHECK(anyContains(gm.getActivityHistory(), "Solved Puzzle 101"));
    CHECK(anyContains(gm.getActivityHistory(), "Entered the Security Control Room"));
}

static void testClues() {
    testfw::section("Clues");
    GameManager gm;
    gm.startGame();
    CHECK(gm.inspectObject(11).success);
    CHECK(gm.getClues().size() == 1);
    CHECK(gm.inspectObject(11).success);         // no duplicate clue
    CHECK(gm.getClues().size() == 1);
    CHECK(!gm.inspectObject(21).success);        // object of another room
    CHECK(gm.getCurrentRoomObjects().size() == 4);
}

static void testUndo() {
    testfw::section("Undo (Stack)");
    GameManager gm;
    gm.startGame();
    CHECK(!gm.canUndo());
    CHECK(!gm.undoLastAction().success);

    gm.inspectObject(11);                         // clue
    CHECK(gm.canUndo());
    CHECK(gm.undoLastAction().success);
    CHECK(gm.getClues().empty());

    gm.solvePuzzle(PUZZLE_LAB, "48");             // not reversible
    gm.collectFromObject(13);                     // reversible
    gm.moveToRoom(ROOM_ARCHIVE);                  // reversible
    CHECK(gm.undoDepth() == 2);
    CHECK(gm.nextUndoDescription().find("Archive") != std::string::npos);

    const int before = gm.remainingSeconds();
    gm.tick();
    CHECK(gm.undoLastAction().success);           // back to lab
    CHECK(gm.getCurrentRoomId() == ROOM_LAB);
    CHECK(gm.remainingSeconds() == before - 1);   // timer NOT rewound

    CHECK(gm.undoLastAction().success);           // key returned, door locked
    CHECK(gm.getInventory().empty());
    CHECK(!gm.isRoomUnlocked(ROOM_ARCHIVE));
    CHECK(gm.puzzlesSolved() == 1);               // puzzle stays solved

    CHECK(gm.collectFromObject(13).success);      // can take it again
    CHECK(gm.isRoomUnlocked(ROOM_ARCHIVE));
}

static void testHints() {
    testfw::section("Hints (Queue)");
    GameManager gm;
    gm.startGame();
    CHECK(!gm.processNextHint().success);         // empty queue
    CHECK(gm.requestHint(PUZZLE_LAB).success);
    CHECK(!gm.requestHint(PUZZLE_LAB).success);   // duplicate pending
    CHECK(gm.requestHint(PUZZLE_ARCHIVE).success);
    CHECK(gm.pendingHintCount() == 2);
    CHECK(gm.getPendingHints().front().find("101") != std::string::npos);

    ActionResult h = gm.processNextHint();        // FIFO -> 101 first
    CHECK(h.success);
    CHECK(h.message.find("double") != std::string::npos);
    CHECK(gm.hintsUsed() == 1);
    CHECK(gm.getRevealedHints().size() == 1);
    CHECK(gm.pendingHintCount() == 1);

    gm.processNextHint();                         // 102
    CHECK(gm.hintsUsed() == 2);

    // Undo never restores consumed hints
    gm.inspectObject(11);
    gm.undoLastAction();
    CHECK(gm.hintsUsed() == 2);
    CHECK(gm.getRevealedHints().size() == 2);

    gm.solvePuzzle(PUZZLE_LAB, "48");
    CHECK(!gm.requestHint(PUZZLE_LAB).success);   // solved puzzle
}

static void testVictoryAndGameOver() {
    testfw::section("Victory / Game Over / Restart");
    GameManager gm;
    gm.startGame();
    playToVictory(gm);
    CHECK(gm.hasWon());
    CHECK(!gm.isPlaying());
    CHECK(gm.puzzlesSolved() == 3);
    const int frozen = gm.remainingSeconds();
    gm.tick();
    CHECK(gm.remainingSeconds() == frozen);       // countdown stopped
    CHECK(!gm.moveToRoom(ROOM_ARCHIVE).success);  // no actions after victory

    // Game over
    GameManager over;
    over.startGame();
    over.setRemainingSeconds(3);
    over.tick();
    over.tick();
    CHECK(over.isPlaying());
    over.tick();
    CHECK(over.isGameOver());
    CHECK(over.remainingSeconds() == 0);
    over.tick();
    CHECK(over.remainingSeconds() == 0);
    CHECK(!over.solvePuzzle(PUZZLE_LAB, "48").success);
    CHECK(!over.requestHint(PUZZLE_LAB).success);
    CHECK(!over.undoLastAction().success);

    // Full time-out from the real duration
    GameManager timeout;
    timeout.startGame();
    for (int i = 0; i < GAME_DURATION_SECONDS; ++i) timeout.tick();
    CHECK(timeout.isGameOver());

    // Restart resets everything
    gm.restartGame();
    CHECK(gm.isPlaying());
    CHECK(gm.puzzlesSolved() == 0);
    CHECK(gm.getInventory().empty());
    CHECK(gm.getClues().empty());
    CHECK(!gm.canUndo());
    CHECK(gm.pendingHintCount() == 0);
    CHECK(gm.hintsUsed() == 0);
    CHECK(gm.wrongAnswers() == 0);
    CHECK(gm.getCurrentRoomId() == ROOM_LAB);
    CHECK(!gm.isRoomUnlocked(ROOM_ARCHIVE));
    CHECK(!gm.isRoomUnlocked(ROOM_CONTROL));
    CHECK(gm.remainingSeconds() == GAME_DURATION_SECONDS);
    playToVictory(gm);                            // fully playable again
    CHECK(gm.hasWon());
}

static void testRouteAndStructures() {
    testfw::section("Room graph / BFS route");
    GameManager gm;
    gm.startGame();
    std::vector<std::string> route = gm.getRouteTo(ROOM_CONTROL);
    CHECK(route.size() == 3);
    CHECK(route.front() == "Research Laboratory");
    CHECK(route.back() == "Security Control Room");
    CHECK(gm.roomGraph().vertexCount() == 4);
    CHECK(gm.roomGraph().edgeCount() == 4);
    CHECK(gm.puzzles().progression().size() == 3);
    CHECK(gm.puzzles().puzzleIdsInOrder().front() == PUZZLE_LAB);
    CHECK(GameManager::formatTime(605) == "10:05");
}

int main() {
    testStartState();
    testLockedRoomsAndPuzzles();
    testPuzzlesAndItems();
    testClues();
    testUndo();
    testHints();
    testVictoryAndGameOver();
    testRouteAndStructures();
    return testfw::summary("GameTests");
}
