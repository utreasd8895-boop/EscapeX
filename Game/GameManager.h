#pragma once
// ============================================================================
//  GameManager.h - the central controller of EscapeX.
//
//  Uses all six manual data structures:
//    Stack<Action>           -> Undo system
//    Queue<HintRequest>      -> Hint Request Queue (FIFO)
//    LinkedList<std::string> -> Activity history (+ inventory/clues in Player)
//    HashTable<Room>         -> Rooms by ID   (PuzzleManager: puzzles by ID)
//    BinaryTree<int>         -> Puzzle progression (inside PuzzleManager)
//    Graph                   -> Physical room map + BFS route finding
//
//  The GUI only calls the public methods below; it never touches nodes.
//  This class has no Qt dependency so it can be tested without a GUI.
// ============================================================================

#include <string>
#include <vector>

#include "../DataStructures/Graph.h"
#include "../DataStructures/HashTable.h"
#include "../DataStructures/LinkedList.h"
#include "../DataStructures/Queue.h"
#include "../DataStructures/Stack.h"
#include "GameConfig.h"
#include "Player.h"
#include "PuzzleManager.h"
#include "Room.h"

namespace game {

enum class ActionType { Move, CollectItem, DiscoverClue };

// One reversible action, pushed on the Undo stack.
struct Action {
    ActionType type = ActionType::Move;
    int previousRoom = 0;     // Move: room to go back to
    int objectId = 0;         // related object / room ID
    std::string data;         // item name or clue text
    std::string description;  // human readable
};

// One hint request, waiting in the Hint Queue.
struct HintRequest {
    int puzzleId = 0;
    std::string description;
};

// Returned by every player command.
struct ActionResult {
    bool success = false;
    std::string message;
};

// Read-only description of a room object for the GUI.
struct ObjectView {
    int id = 0;
    std::string name;
    bool hasClue = false;
    bool clueFound = false;
    bool hasItem = false;
    bool itemAvailable = false;  // puzzle solved and item not yet taken
    bool itemTaken = false;
    std::string item;
};

class GameManager {
public:
    GameManager();
    ~GameManager() = default;
    GameManager(const GameManager&) = delete;
    GameManager& operator=(const GameManager&) = delete;

    // ---- lifecycle ----------------------------------------------------------
    void startGame(const std::string& playerName = "Agent");
    void restartGame();                 // full reset, same as a new game
    void tick();                        // call once per second (QTimer)
    void setRemainingSeconds(int seconds);  // testing / debugging helper

    // ---- rooms & navigation (Graph + HashTable) -----------------------------
    ActionResult moveToRoom(int roomId);
    const Room* getCurrentRoom() const;
    const Room* getRoom(int roomId) const;
    int getCurrentRoomId() const { return player.getCurrentRoom(); }
    bool isRoomUnlocked(int roomId) const;
    std::vector<int> getAdjacentRooms() const;
    std::vector<std::string> getRouteTo(int roomId) const;   // BFS shortest route
    std::vector<int> getAllRoomIds() const;

    // ---- objects -------------------------------------------------------------
    ActionResult inspectObject(int objectId);
    ActionResult collectFromObject(int objectId);
    std::vector<ObjectView> getCurrentRoomObjects() const;

    // ---- puzzles (HashTable + BinaryTree) -----------------------------------
    int getCurrentPuzzleId() const;     // puzzle located in the current room (0 = none)
    const Puzzle* getPuzzle(int puzzleId) const;
    bool isPuzzleUnlocked(int puzzleId) const;   // progression + location
    std::string puzzleLockReason(int puzzleId) const;
    ActionResult solvePuzzle(int puzzleId, const std::string& answer);

    // ---- hints (Queue) -------------------------------------------------------
    ActionResult requestHint(int puzzleId);
    ActionResult processNextHint();
    std::vector<std::string> getPendingHints() const;
    std::vector<std::string> getRevealedHints() const;
    int pendingHintCount() const { return static_cast<int>(hintQueue.size()); }

    // ---- undo (Stack) --------------------------------------------------------
    ActionResult undoLastAction();
    bool canUndo() const { return !undoStack.isEmpty(); }
    std::string nextUndoDescription() const;
    int undoDepth() const { return static_cast<int>(undoStack.size()); }

    // ---- state snapshots for the GUI ----------------------------------------
    std::vector<std::string> getInventory() const;
    std::vector<std::string> getClues() const;
    std::vector<std::string> getActivityHistory() const;
    std::string getPlayerName() const { return player.getName(); }

    bool hasWon() const { return player.getStatus() == GameStatus::Won; }
    bool isGameOver() const { return player.getStatus() == GameStatus::Lost; }
    bool isPlaying() const { return player.getStatus() == GameStatus::Playing; }
    GameStatus getStatus() const { return player.getStatus(); }

    int remainingSeconds() const { return remaining; }
    int elapsedSeconds() const { return GAME_DURATION_SECONDS - remaining; }
    int totalSeconds() const { return GAME_DURATION_SECONDS; }
    int puzzlesSolved() const { return puzzleManager.solvedCount(); }
    int totalPuzzles() const { return puzzleManager.totalCount(); }
    int hintsUsed() const { return hintsUsedCount; }
    int wrongAnswers() const { return wrongAnswerCount; }

    // Read-only access to the structures (for explanations / visualizer).
    const ds::Graph& roomGraph() const { return roomMap; }
    const PuzzleManager& puzzles() const { return puzzleManager; }

    static std::string formatTime(int seconds);

private:
    void buildWorld();
    void log(const std::string& text);
    ActionResult notPlaying() const;
    std::string roomName(int roomId) const;
    Room* roomById(int roomId) { return rooms.search(roomId); }
    // Item -> room it unlocks (0 = none)
    static int roomUnlockedBy(const std::string& item);

    Player player;
    PuzzleManager puzzleManager;
    ds::HashTable<Room> rooms{7};
    ds::Graph roomMap;
    ds::Stack<Action> undoStack;
    ds::Queue<HintRequest> hintQueue;
    ds::LinkedList<std::string> history;
    ds::LinkedList<std::string> revealedHints;

    int remaining = GAME_DURATION_SECONDS;
    int hintsUsedCount = 0;
    int wrongAnswerCount = 0;
};

} // namespace game
