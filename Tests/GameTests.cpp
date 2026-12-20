// ============================================================================
//  GameTests.cpp - game-logic tests (no GUI needed)
// ============================================================================

#include <string>

#include "../Game/GameManager.h"
#include "../Localization/I18n.h"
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

// Sorts the challenge records with a real algorithm and submits them.
static ActionResult sortAndSubmit(GameManager& gm, sorting::Algorithm algo, sorting::Key key) {
    std::vector<sorting::Record> recs = gm.getCorruptedRecords();
    std::vector<sorting::Record> temp(recs.size());
    sorting::NullSink sink;
    sorting::sortRecords(algo, recs.data(), static_cast<int>(recs.size()), key, temp.data(), sink);
    return gm.submitSortedRecords(recs, key, algo);
}

// Plays the whole intended route; returns the manager in the won state.
static void playToVictory(GameManager& gm) {
    gm.inspectObject(11);
    CHECK(gm.solvePuzzle(PUZZLE_LAB, "48").success);
    CHECK(gm.collectFromObject(13).success);
    CHECK(gm.moveToRoom(ROOM_ARCHIVE).success);
    CHECK(sortAndSubmit(gm, sorting::Algorithm::Merge, sorting::Key::Timestamp).success);
    CHECK(gm.solvePuzzle(PUZZLE_ARCHIVE, "  escape ").success);   // trimmed + case-insensitive
    CHECK(gm.collectFromObject(23).success);
    CHECK(gm.moveToRoom(ROOM_CONTROL).success);
    CHECK(gm.solvePuzzle(PUZZLE_FINAL, "486").success);
}

static void testStartState() {
    testfw::section("Start of a new game",
                    "player in the Laboratory, 10:00 on the clock, 3 puzzles",
                    "actions before the game started are refused");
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
    testfw::section("Locked rooms and locked puzzles",
                    "Storage is open, BFS neighbours only",
                    "LOCKED door, room without a door, room that does not exist, puzzle of another room");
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
    testfw::section("Puzzles, answers and items",
                    "correct answers (any case, extra spaces), items unlock doors",
                    "WRONG answers with feedback, empty answer, solve twice, take item twice");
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
    CHECK(contains(gm.getInventory(), i18n::t(ITEM_LAB_KEY)));
    CHECK(!gm.collectFromObject(13).success);
    CHECK(gm.getInventory().size() == 1);
    CHECK(gm.isRoomUnlocked(ROOM_ARCHIVE));
    CHECK(!gm.collectFromObject(11).success);   // desk has no item

    CHECK(gm.moveToRoom(ROOM_ARCHIVE).success);
    CHECK(!gm.isPuzzleUnlocked(PUZZLE_ARCHIVE));          // records not recovered yet
    CHECK(!gm.solvePuzzle(PUZZLE_ARCHIVE, "ESCAPE").success);
    CHECK(gm.puzzleLockReason(PUZZLE_ARCHIVE).find("Sorting") != std::string::npos);
    CHECK(sortAndSubmit(gm, sorting::Algorithm::Quick, sorting::Key::Timestamp).success);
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
    testfw::section("Clues",
                    "inspecting an object adds its clue",
                    "same clue twice, object from another room");
    GameManager gm;
    gm.startGame();
    CHECK(gm.inspectObject(11).success);
    CHECK(gm.getClues().size() == 1);
    CHECK(gm.inspectObject(11).success);         // no duplicate clue
    CHECK(gm.getClues().size() == 1);
    CHECK(!gm.inspectObject(21).success);        // object of another room
    CHECK(gm.getCurrentRoomObjects().size() == 4);
}

static void testSortingChallenge() {
    testfw::section("Sorting challenge (Corrupted Records)",
                    "all 4 algorithms sorting by Timestamp reveal SAFE=FTDBQF",
                    "UNSORTED or TAMPERED records rejected, wrong property keeps message scrambled, wrong room, solve twice");
    GameManager gm;
    gm.startGame();
    // Not in the Archive yet
    CHECK(!sortAndSubmit(gm, sorting::Algorithm::Bubble, sorting::Key::Timestamp).success);
    gm.solvePuzzle(PUZZLE_LAB, "48");
    gm.collectFromObject(13);
    gm.moveToRoom(ROOM_ARCHIVE);

    std::vector<sorting::Record> recs = gm.getCorruptedRecords();
    CHECK(static_cast<int>(recs.size()) == RECORD_COUNT);
    CHECK(!sorting::isSorted(recs.data(), RECORD_COUNT, sorting::Key::Timestamp));   // really shuffled

    // Unsorted submission is rejected
    ActionResult r = gm.submitSortedRecords(recs, sorting::Key::Timestamp, sorting::Algorithm::Bubble);
    CHECK(!r.success);
    CHECK(r.message.find("not in order") != std::string::npos);

    // Tampered records are rejected
    std::vector<sorting::Record> fake = recs;
    fake[0].priority = 99;
    CHECK(!gm.submitSortedRecords(fake, sorting::Key::Id, sorting::Algorithm::Bubble).success);

    // Correctly sorted, but by the wrong property -> message still scrambled
    r = sortAndSubmit(gm, sorting::Algorithm::Insertion, sorting::Key::Priority);
    CHECK(!r.success);
    CHECK(r.message.find("scrambled") != std::string::npos);
    CHECK(!gm.isSortingChallengeSolved());
    r = sortAndSubmit(gm, sorting::Algorithm::Bubble, sorting::Key::Id);
    CHECK(!r.success);

    // Every algorithm recovers the message when sorting by Timestamp
    for (int a = 0; a < sorting::ALGORITHM_COUNT; ++a) {
        GameManager g2;
        g2.startGame();
        g2.solvePuzzle(PUZZLE_LAB, "48");
        g2.collectFromObject(13);
        g2.moveToRoom(ROOM_ARCHIVE);
        ActionResult ok = sortAndSubmit(g2, static_cast<sorting::Algorithm>(a), sorting::Key::Timestamp);
        CHECK(ok.success);
        CHECK(ok.message.find("SAFE=FTDBQF") != std::string::npos);
        CHECK(g2.isSortingChallengeSolved());
        CHECK(anyContains(g2.getClues(), "FTDBQF"));
    }

    // New records keep the hidden message (it is tied to the timestamps)
    gm.regenerateCorruptedRecords(777u);
    CHECK(sortAndSubmit(gm, sorting::Algorithm::Merge, sorting::Key::Timestamp).success);
    CHECK(!sortAndSubmit(gm, sorting::Algorithm::Merge, sorting::Key::Timestamp).success);   // already done
    CHECK(gm.getCurrentRoomObjects().size() == 4);
}

static void testLanguage() {
    testfw::section("English / Arabic",
                    "rooms, history and messages switch language",
                    "every dictionary row has both languages, missing key, placeholders");
    GameManager gm;
    gm.startGame();
    i18n::setLanguage(i18n::Language::Arabic);
    CHECK(i18n::isRightToLeft());
    CHECK(gm.getCurrentRoom()->getName() == "معمل الأبحاث");
    // history was logged in English but is shown in Arabic now
    CHECK(anyContains(gm.getActivityHistory(), "بدأتي اللعبة"));
    ActionResult r = gm.moveToRoom(ROOM_ARCHIVE);
    CHECK(r.message.find("مقفول") != std::string::npos);
    i18n::setLanguage(i18n::Language::English);
    CHECK(gm.getCurrentRoom()->getName() == "Research Laboratory");
    CHECK(anyContains(gm.getActivityHistory(), "Started the game."));
    // Every dictionary row has both languages and a unique key
    bool complete = true;
    bool unique = true;
    for (int i = 0; i < i18n::entryCount(); ++i) {
        if (!*i18n::englishAt(i) || !*i18n::arabicAt(i)) complete = false;
        for (int j = i + 1; j < i18n::entryCount(); ++j)
            if (std::string(i18n::keyAt(i)) == i18n::keyAt(j)) unique = false;
    }
    CHECK(complete);
    CHECK(unique);
    CHECK(i18n::t("missing.key") == "missing.key");
    CHECK(i18n::t("msg.noDoor", "A", "B") == "There is no direct door from the A to the B.");
}

static void testUndo() {
    testfw::section("Undo (Stack)",
                    "undo a move, a collected item (door locks again), a clue",
                    "nothing to undo, timer NOT rewound, solved puzzle stays solved");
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
    testfw::section("Hints (Queue)",
                    "requests answered oldest first (FIFO)",
                    "EMPTY queue, duplicate request, hint for a solved puzzle, undo does not restore hints");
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
    testfw::section("Victory, Game Over and Restart",
                    "full play-through to victory, restart resets everything",
                    "TIME RUNS OUT at 00:00, countdown stops, no actions after the end");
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
    testfw::section("Room map and BFS route",
                    "shortest route Laboratory -> Archive -> Control Room",
                    "time formatting 10:05");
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

// Called by Tests/AllTests.cpp (the main that runs every test).
int runGameTests() {
    testfw::suite("PART 3 - Game logic (escape room rules)");
    testStartState();
    testLockedRoomsAndPuzzles();
    testPuzzlesAndItems();
    testClues();
    testSortingChallenge();
    testLanguage();
    testUndo();
    testHints();
    testVictoryAndGameOver();
    testRouteAndStructures();
    return testfw::summary("GameTests");
}

#ifndef ESCAPEX_ALL_TESTS
// Stand-alone executable: run only this file's tests.
int main() {
    const int result = runGameTests();
    testfw::finalReport();
    return result;
}
#endif
